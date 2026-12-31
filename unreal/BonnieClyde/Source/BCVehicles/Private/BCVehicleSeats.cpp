// ABCVehicle: getting in and out, keys and wires.
#include "BCVehicle.h"
#include "BCTestMap.h"
#include "BCFall.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "BCEventSubsystem.h"
#include "BCVehicleHullComponent.h"
#include "BCVehicleSubsystem.h"
#include "BCVehicleUserComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#if UE_WITH_IRIS
#include "Net/Iris/ReplicationSystem/ReplicationSystemUtil.h"
#endif

namespace
{
	EBCSeatPose PoseFor(const FBCVehicleSpec& Spec, EBCSeatRole Role)
	{
		if (Spec.bBike)
		{
			return EBCSeatPose::Motorcycle;
		}
		switch (Role)
		{
		case EBCSeatRole::Driver: return EBCSeatPose::Drive;
		case EBCSeatRole::RunningBoard: return EBCSeatPose::Stand;
		default: return EBCSeatPose::Passenger;
		}
	}

	/** The clips of getting in and out, in seconds: when the hand pulls the door shut, and when it pushes it open. */
	constexpr float EnterClipLength = 1.5f;
	constexpr float LeaveClipLength = 1.2f;
	constexpr float DoorPull = 1.15f;
	constexpr float DoorPush = 0.15f;

	/** For the two front seats: the seat beside this one, when it has a door of its own. Else -1. */
	int32 SeatBeside(const FBCVehicleSpec& Spec, int32 Seat)
	{
		const int32 Other = 1 - Seat;
		const bool bFront = (Seat == 0 || Seat == 1) && Spec.Seats.IsValidIndex(Other);
		return bFront && BCVehicles::IsDoor(Spec.Seats[Seat].Door) && BCVehicles::IsDoor(Spec.Seats[Other].Door) && Spec.Seats[Seat].Door != Spec.Seats[Other].Door ? Other : INDEX_NONE;
	}

	/** Doors that this seat may have left open: its own, and the one beside it unless somebody uses that. */
	uint32 DoorsBehind(const FBCVehicleSpec& Spec, const TArray<FBCSeatState>& Seats, int32 Seat)
	{
		const EBCPart Own = Spec.Seats[Seat].Door;
		uint32 Bits = Own != EBCPart::Body ? BCVehicles::Bit(Own) : 0u;
		const int32 Other = SeatBeside(Spec, Seat);
		if (Other != INDEX_NONE && Seats.IsValidIndex(Other) && Seats[Other].Phase != EBCSeatPhase::Entering && Seats[Other].Phase != EBCSeatPhase::Leaving)
		{
			Bits |= BCVehicles::Bit(Spec.Seats[Other].Door);
		}
		return Bits;
	}

	bool IsHuman(const APawn* Pawn)
	{
		return Pawn && Pawn->IsPlayerControlled();
	}
}

float ABCVehicle::ServerNow() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return static_cast<float>(State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds());
}

float ABCVehicle::StyleMod(const APawn* Pawn, FName Key)
{
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	const float Mod = Person ? Person->GetStyleMod(Key) : 1.f;
	return Mod > 0.f ? Mod : 1.f;
}

int32 ABCVehicle::GetNumSeats() const
{
	return Seats.Num();
}

EBCSeatRole ABCVehicle::GetSeatRole(int32 Seat) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	return Spec.Seats.IsValidIndex(Seat) ? Spec.Seats[Seat].Role : EBCSeatRole::Passenger;
}

EBCSeatPhase ABCVehicle::GetSeatPhase(int32 Seat) const
{
	return Seats.IsValidIndex(Seat) ? Seats[Seat].Phase : EBCSeatPhase::Free;
}

APawn* ABCVehicle::GetOccupant(int32 Seat) const
{
	return Seats.IsValidIndex(Seat) && IsValid(Seats[Seat].Occupant) ? Seats[Seat].Occupant.Get() : nullptr;
}

int32 ABCVehicle::FindSeatOf(const APawn* Pawn) const
{
	return Pawn ? Seats.IndexOfByPredicate([Pawn](const FBCSeatState& Seat) { return Seat.Occupant == Pawn; }) : INDEX_NONE;
}

int32 ABCVehicle::FindFreeSeat(bool bDriver) const
{
	const int32 First = bDriver ? 0 : 1;
	const int32 Last = bDriver ? FMath::Min(1, Seats.Num()) : Seats.Num();
	for (int32 i = First; i < Last; ++i)
	{
		if (Seats[i].Occupant == nullptr && Seats[i].Phase == EBCSeatPhase::Free)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 ABCVehicle::FindSeatNear(const FVector& Location, bool bWantDriver) const
{
	const bool bNoBoards = BCTestMap::IsLeftOut(GetWorld(), TEXT("running_board"));
	int32 Best = INDEX_NONE;
	float BestDistance = TNumericLimits<float>::Max();
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		// The wheel of a computer driver can be taken by force.
		const bool bTakeOver = i == 0 && bWantDriver && Seats[i].Occupant && !IsHuman(Seats[i].Occupant);
		if ((Seats[i].Phase != EBCSeatPhase::Free && !bTakeOver) || (GetSeatRole(i) == EBCSeatRole::RunningBoard && bNoBoards))
		{
			continue;
		}
		float Distance = static_cast<float>(FVector::Dist2D(GetDoorTransform(i).GetLocation(), Location));
		if (i == 0 && bWantDriver)
		{
			// Around the front of the car is a short walk.
			Distance -= 330.f;
		}
		else if (GetSeatRole(i) == EBCSeatRole::RunningBoard)
		{
			Distance += 160.f;
		}
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = i;
		}
	}
	return Best;
}

FTransform ABCVehicle::GetSeatTransform(int32 Seat) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	if (!Spec.Seats.IsValidIndex(Seat))
	{
		return GetActorTransform();
	}
	const FBCSeatSpec& S = Spec.Seats[Seat];
	return FTransform(FRotator(0.0, S.Yaw, 0.0), S.Hip) * GetActorTransform();
}

FTransform ABCVehicle::GetDoorTransform(int32 Seat) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	FVector Local(0.0, -Spec.Chassis.Max.Y - 70.0, 0.0);
	float Yaw = 90.f;
	if (Spec.Seats.IsValidIndex(Seat))
	{
		const FBCSeatSpec& S = Spec.Seats[Seat];
		if (S.Door == EBCPart::Trunk && Spec.Class != TEXT("fast") && Spec.Class != TEXT("luxury") && Spec.Class != TEXT("common"))
		{
			Local = FVector(Spec.Chassis.Min.X - 75.0, 0.0, 0.0);
			Yaw = 0.f;
		}
		else
		{
			Local = FVector(FMath::Clamp(S.Hip.X + 12.0, Spec.Chassis.Min.X + 30.0, Spec.Chassis.Max.X), S.Side * (Spec.Chassis.Max.Y + 62.0), 0.0);
			Yaw = -90.f * S.Side;
		}
	}
	// Level ground beside the car, also when it leans.
	const FVector World = GetActorTransform().TransformPosition(Local);
	return FTransform(FRotator(0.0, GetActorRotation().Yaw + Yaw, 0.0), World);
}

bool ABCVehicle::GetFireArc(int32 Seat, float& OutYaw, float& OutHalfAngle) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	OutYaw = 0.f;
	OutHalfAngle = 180.f;
	if (!Spec.Seats.IsValidIndex(Seat))
	{
		return false;
	}
	const FBCSeatSpec& S = Spec.Seats[Seat];
	const float Side = 90.f * S.Side;
	if (S.Role == EBCSeatRole::RunningBoard)
	{
		OutYaw = Side;
		OutHalfAngle = 125.f;
		return true;
	}
	if (S.Role == EBCSeatRole::Cargo || (Spec.bOpenTop && S.Role != EBCSeatRole::Driver))
	{
		return true;
	}
	if (Spec.Class == TEXT("bank"))
	{
		// Gun ports.
		OutYaw = Side;
		OutHalfAngle = 28.f;
		return Seat != 0;
	}
	if (S.Door == EBCPart::Trunk)
	{
		OutYaw = 180.f;
		OutHalfAngle = 35.f;
		return true;
	}
	OutYaw = Side;
	OutHalfAngle = S.Role == EBCSeatRole::Driver ? (Spec.bOpenTop ? 110.f : 72.f) : 86.f;
	return true;
}

bool ABCVehicle::HasHighSeat() const
{
	return GetSpec().bHighSeat;
}

bool ABCVehicle::GetSteeringWheel(FTransform& OutHub, float& OutRadius, float& OutDegrees) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	if (Spec.bBike || Spec.bHorse)
	{
		return false;
	}
	const double Tilt = FMath::DegreesToRadians(static_cast<double>(Spec.SteerTilt));
	const FVector Hub = Spec.SteerHub.IsZero() ? Spec.Seats[0].Hip + FVector(41.0, 0.0, 25.0) : Spec.SteerHub;
	OutHub = FTransform(FRotationMatrix::MakeFromYZ(FVector::RightVector, FVector(FMath::Cos(Tilt), 0.0, FMath::Sin(Tilt))).ToQuat(), Hub) * GetActorTransform();
	OutRadius = Spec.SteerRim;
	OutDegrees = ShownSteer * WheelTurns;
	return true;
}

FTransform ABCVehicle::GetWheelGrip(bool bLeft) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FVector Hip = Spec.Seats[0].Hip;
	// The rim turns about twice as fast as the shown wheel angle; the hands shuffle, so a third of that is enough for them.
	const float Turn = ShownSteer * 38.f;
	FVector Local;
	if (Spec.bBike)
	{
		const FVector Bar = FVector(10.0, bLeft ? -37.0 : 37.0, 100.0);
		Local = FRotator(0.0, Turn * 0.5f, 0.0).RotateVector(Bar - FVector(50.0, 0.0, 0.0)) + FVector(50.0, 0.0, 0.0);
	}
	else
	{
		// The hub is where the wheel of the model is, see BCVehicleFit.inl.
		const FVector Hub = Spec.SteerHub.IsZero() ? Hip + FVector(41.0, 0.0, 25.0) : Spec.SteerHub;
		const float Tilt = FMath::DegreesToRadians(Spec.SteerTilt);
		// Hands a little above the middle of the rim, whose upper edge leans away from the driver. Seen by him a turn to the right goes clockwise.
		const float Angle = FMath::DegreesToRadians((bLeft ? 170.f : 10.f) - Turn);
		Local = Hub + (FVector(FMath::Cos(Tilt), 0.0, FMath::Sin(Tilt)) * FMath::Sin(Angle) + FVector(0.0, FMath::Cos(Angle), 0.0)) * Spec.SteerRim;
	}
	return FTransform(FRotator(-20.0, 0.0, bLeft ? -60.0 : 60.0), Local) * GetActorTransform();
}

// ---------------------------------------------------------------------------------------------------------------- server

void ABCVehicle::SetPhase(int32 Seat, EBCSeatPhase Phase)
{
	Seats[Seat].Phase = Phase;
	Seats[Seat].Since = ServerNow();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, Seats, this);
	WakeNet();
	FollowRiders();
	ForceNetUpdate();
}

void ABCVehicle::FollowRiders()
{
	// Players are relevant to each other everywhere, and somebody who sits in a car that does not exist on a guest's machine would stay
	// behind in the road there. Iris cannot see further than 1.5 km, so the car goes wherever its riders go: it is sent as their dependent.
	TArray<TWeakObjectPtr<APawn>> Now;
	for (const FBCSeatState& Item : Seats)
	{
		if (IsValid(Item.Occupant) && Item.Occupant->bAlwaysRelevant)
		{
			Now.AddUnique(TWeakObjectPtr<APawn>(Item.Occupant.Get()));
		}
	}
#if UE_WITH_IRIS
	for (const TWeakObjectPtr<APawn>& Rider : Riders)
	{
		if (Rider.IsValid() && !Now.Contains(Rider))
		{
			UE::Net::FReplicationSystemUtil::RemoveDependentActor(Rider.Get(), this);
		}
	}
	for (const TWeakObjectPtr<APawn>& Rider : Now)
	{
		if (!Riders.Contains(Rider))
		{
			UE::Net::FReplicationSystemUtil::AddDependentActor(Rider.Get(), this);
		}
	}
#endif
	// As far as the distance filter goes, for the moment in which a rider gets out.
	SetNetCullDistanceSquared(FMath::Square(Now.Num() > 0 ? 150000.f : UBCVehicleSettings::Get().CullDistance));
	Riders = MoveTemp(Now);
}

bool ABCVehicle::CanUse(const APawn* Pawn) const
{
	if (!HasAuthority() || !IsValid(Pawn) || Pawn == this)
	{
		return false;
	}
	const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Pawn);
	return !Fighter || (Fighter->GetCondition() == EBCCondition::Able && !Fighter->IsBeingHeld());
}

FString ABCVehicle::WhyShut(const APawn* Pawn) const
{
	if (!CanUse(Pawn) || FindSeatOf(Pawn) != INDEX_NONE)
	{
		return FString();
	}
	if (!bModelReady)
	{
		return TEXT("This car isn't ready yet. Try again in a moment.");
	}
	if (IsWrecked() || Condition.Has(BCVehicleFlag::Burning))
	{
		return IsWrecked() ? TEXT("This car is wrecked.") : TEXT("This car is on fire.");
	}
	if (GetVelocity().Size() > 320.0)
	{
		return TEXT("The car is moving too fast.");
	}
	if (GetActorUpVector().Z < 0.5)
	{
		return TEXT("The car is lying on its side, and you can't turn it over.");
	}
	if (FindSeatNear(Pawn->GetActorLocation(), false) == INDEX_NONE)
	{
		return TEXT("There's no free seat in this car.");
	}
	return TEXT("You can't get in from here. Go closer to a door.");
}

bool ABCVehicle::TryEnter(APawn* Pawn, int32 Seat)
{
	const FBCVehicleSpec& Spec = GetSpec();
	if (!CanUse(Pawn) || !bModelReady || IsWrecked() || Condition.Has(BCVehicleFlag::Burning) || !Seats.IsValidIndex(Seat) || FindSeatOf(Pawn) != INDEX_NONE)
	{
		return false;
	}
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	if ((Person && Person->GetSeat().Vehicle != nullptr) || UBCVehicleSubsystem::FindVehicleOf(Pawn) != nullptr)
	{
		return false;
	}

	const EBCSeatRole Role = GetSeatRole(Seat);
	const float Speed = static_cast<float>(GetVelocity().Size());
	const float Reach = UBCVehicleSettings::Get().ReachDistance;
	const FVector At = Pawn->GetActorLocation();
	const FVector Local = GetActorTransform().InverseTransformPosition(At);
	const FVector Nearest = Spec.Chassis.GetClosestPointTo(Local);
	if (FVector::Dist2D(Local, Nearest) > Reach || FMath::Abs(Local.Z) > 320.0 || Speed > (Role == EBCSeatRole::RunningBoard || Role == EBCSeatRole::Cargo ? 550.f : 320.f))
	{
		return false;
	}

	if (GetActorUpVector().Z < 0.5)
	{
		// Lying on its side or roof: heave it back onto its wheels first. A partner who has stayed inside comes up with it; anybody else first has to get out.
		bool bStranger = false;
		for (int32 i = 0; i < Seats.Num(); ++i)
		{
			const IBCCharacterInterface* Inside = Cast<IBCCharacterInterface>(GetOccupant(i));
			bStranger |= GetOccupant(i) && !(Inside && Inside->IsPlayerSide());
		}
		if (bStranger || Speed > 60.f || Spec.Mass > 2400.f)
		{
			return false;
		}
		FBCVehicleMove Upright = NetState;
		Upright.Location = GetActorLocation() + FVector(0, 0, 60);
		Upright.SetRotation(FRotator(0.0, GetActorRotation().Yaw, 0.0).Quaternion());
		Upright.Velocity = FVector_NetQuantize(ForceInitToZero);
		Upright.SetSpin(FVector::ZeroVector);
		Upright.Time = FMath::Max(1u, ClockMs());
		Upright.Epoch++;
		NetState = Upright;
		bSettled = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
		WakeNet();
		SnapTo(NetState, true);
		SetMode(EBCVehicleMode::Simulate);
		return true;
	}

	if (Seats[Seat].Phase != EBCSeatPhase::Free)
	{
		APawn* Victim = GetOccupant(Seat);
		if (!Victim || IsHuman(Victim) || Role != EBCSeatRole::Driver)
		{
			return false;
		}
		// Partners and gang move over; anybody else is pulled out.
		const IBCCharacterInterface* VictimPerson = Cast<IBCCharacterInterface>(Victim);
		const bool bFriend = VictimPerson && VictimPerson->IsPlayerSide();
		if (bFriend)
		{
			const int32 Free = FindFreeSeat(false);
			if (Free == INDEX_NONE || Free == Seat || Seats[Seat].Phase != EBCSeatPhase::Seated)
			{
				return false;
			}
			ClearSeat(Seat, false);
			SitDown(Free, Victim);
		}
		else
		{
			// Out through the near door, past the thief who stands there, and down on the road.
			Puller = Pawn;
			JackedAt = GetWorld()->GetTimeSeconds();
			TryExit(Victim, true);
			Puller = nullptr;
			if (IBCAIPerson* Driver = Cast<IBCAIPerson>(Victim); Driver && Driver->IsAliveAndUp())
			{
				const FVector Away = (Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
				Driver->KnockDownAt((Away * 2.3 + FVector(0.0, 0.0, 0.6)) * 70.0, 1.1f, FVector::ZeroVector, EBCFallHow::Plain);
				const IBCCombatantInterface* Thief = IBCCombatantInterface::Get(Pawn);
				const bool bGun = Thief && !Thief->IsHolstered();
				Driver->SayOneOf(bGun ? TArray<FString>{ TEXT("Don't shoot! Take the car!"), TEXT("All right! I'm getting out!"), TEXT("Take it! Just let me go!") } : TArray<FString>{ TEXT("Hey! That's my car!"), TEXT("Take it! Just let me go!") }, true);
			}
			Announce(TEXT("BC.Event.Vehicle.Carjacked"), Pawn, this);
			if (IBCAIService* People = IBCAIService::Get(this))
			{
				// Without this the driver stood up beside the door and strolled off, and nobody in the street turned round.
				FBCAIStimulus Fright;
				Fright.Type = EBCAIStimulus::Crime;
				Fright.Crime = TEXT("car_theft");
				Fright.Position = At;
				Fright.Severity = 0.8f;
				Fright.Source = Pawn;
				People->ReportStimulus(Fright);
			}
		}
		if (IBCLawInterface* Law = bFriend ? nullptr : IBCLawInterface::Get(this))
		{
			FBCCrimeReport Report;
			Report.Crime = TEXT("car_theft");
			Report.Offender = Pawn;
			Report.Victim = Victim;
			Report.Location = At;
			Report.Severity = 1.4f;
			Law->ReportCrime(Report);
		}
	}

	const FBCSeatSpec& SeatSpec = Spec.Seats[Seat];
	const bool bInside = Role == EBCSeatRole::Driver || Role == EBCSeatRole::Passenger;
	if (bInside && Condition.Has(BCVehicleFlag::Locked) && !Spec.bOpenTop && !HasOccupants())
	{
		BreakGlass(SeatSpec.Side < 0 ? 2 : 3, true);
		SetFlag(BCVehicleFlag::Locked, false);
		Announce(TEXT("BC.Event.Vehicle.BrokeIn"), Pawn, this);
	}
	// From the other side of the car: in by the near door and across the empty seat, instead of through the metal.
	const int32 Beside = SeatBeside(Spec, Seat);
	const bool bAcross = Beside != INDEX_NONE && Seats[Beside].Phase == EBCSeatPhase::Free && Local.Y * SeatSpec.Side < -20.0;
	const EBCPart DoorPart = bAcross ? Spec.Seats[Beside].Door : SeatSpec.Door;
	if (DoorPart != EBCPart::Body)
	{
		Condition.Open |= BCVehicles::Bit(DoorPart);
	}
	PushCondition();

	Seats[Seat].Occupant = Pawn;
	SetPhase(Seat, EBCSeatPhase::Entering);
	if (IBCCharacterInterface* Actor = Cast<IBCCharacterInterface>(Pawn))
	{
		const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
		const FName Clip(*(Settings.EnterClip.ToString() + ((SeatSpec.Side < 0) != bAcross ? TEXT("_l") : TEXT("_r"))));
		Actor->SetMovementLocked(TEXT("vehicle"), true);
		// Played faster than it was made, so that it ends when the seat is taken.
		Actor->PlayWarpedClip(Clip, GetSeatTransform(Seat), EnterClipLength / FMath::Max(0.3f, Settings.EnterSeconds));
	}
	if (Mode == EBCVehicleMode::Frozen && HasGround())
	{
		SetMode(EBCVehicleMode::Simulate);
	}
	return true;
}

void ABCVehicle::SitDown(int32 Seat, APawn* Pawn)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FBCSeatSpec& SeatSpec = Spec.Seats[Seat];
	Seats[Seat].Occupant = Pawn;
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		FBCSeat Chair;
		Chair.Vehicle = this;
		// The part that hides corrections, so that nobody slides about in the cabin.
		Chair.Attach = VisualRoot;
		Chair.Offset = SeatSpec.Hip;
		Chair.Index = static_cast<uint8>(Seat);
		Chair.Pose = PoseFor(Spec, SeatSpec.Role);
		Person->SetMovementLocked(TEXT("vehicle"), false);
		Person->EnterSeat(Chair);
	}
	else if (Pawn->GetAttachParentActor() != this)
	{
		// A plain pawn: attachment replicates by itself.
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			Character->GetCharacterMovement()->StopMovementImmediately();
			Character->GetCharacterMovement()->DisableMovement();
		}
		Pawn->SetActorEnableCollision(false);
		Pawn->AttachToComponent(VisualRoot, FAttachmentTransformRules::KeepWorldTransform);
		Pawn->SetActorRelativeLocation(SeatSpec.Hip);
		Pawn->SetActorRelativeRotation(FRotator(0.0, SeatSpec.Yaw, 0.0));
	}

	if (SeatSpec.Door != EBCPart::Body)
	{
		Condition.Open &= ~BCVehicles::Bit(SeatSpec.Door);
		PushCondition();
	}
	SetPhase(Seat, EBCSeatPhase::Seated);
	Announce(TEXT("BC.Event.Vehicle.Entered"), Pawn, this, NAME_None, static_cast<float>(Seat));
	if (Seat == 0)
	{
		TakeWheel(Pawn);
	}
}

void ABCVehicle::OwnerSees(APawn* Thief) const
{
	// A car at the curb belongs to somebody in the street: the nearest who sees it calls out. Nobody near, and nobody knows.
	IBCAIService* People = GetGameTimeSinceCreation() > 0.f ? IBCAIService::Get(this) : nullptr;
	if (!People || OwnerKind != TEXT("civilian") || GetWorld()->GetTimeSeconds() - JackedAt < 5.0 || GetVelocity().SizeSquared() > FMath::Square(100.0))
	{
		return;
	}
	TArray<AActor*> Seen;
	People->GetWitnesses(GetActorLocation(), 2000.f, Thief, Seen);
	IBCAIPerson* Whose = nullptr;
	double Best = TNumericLimits<double>::Max();
	for (AActor* One : Seen)
	{
		IBCAIPerson* Person = Cast<IBCAIPerson>(One);
		const double Away = One ? FVector::DistSquared(One->GetActorLocation(), GetActorLocation()) : 0.0;
		const EBCAIBehavior Doing = Person ? Person->GetBehavior() : EBCAIBehavior::Dead;
		if (Person && Away < Best && Person->GetAIRole() == EBCAIRole::Civilian && Person->IsAliveAndUp() && Doing != EBCAIBehavior::Flee && Doing != EBCAIBehavior::Phone && Doing != EBCAIBehavior::Cower && Doing != EBCAIBehavior::Surrender)
		{
			Best = Away;
			Whose = Person;
		}
	}
	if (!Whose)
	{
		return;
	}
	Whose->Say(TEXT("Hey! That's my car!"));
	FBCAIStimulus Alarm;
	Alarm.Type = EBCAIStimulus::Crime;
	Alarm.Crime = TEXT("car_theft");
	Alarm.Position = GetActorLocation();
	Alarm.Severity = 0.3f;
	Alarm.Radius = 2000.f;
	Alarm.Source = Thief;
	People->ReportStimulus(Alarm);
}

bool ABCVehicle::IsDark() const
{
	const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this);
	if (!Sky)
	{
		return false;
	}
	// The same as for the pictures of the traffic.
	const FBCWeatherSample Weather = Sky->SampleWeather(GetActorLocation());
	return Sky->IsNight() || FMath::Max(Weather.Dust, Weather.Mist * 0.6f) > 0.4f;
}

void ABCVehicle::TakeWheel(APawn* Pawn)
{
	if (const IBCCharacterInterface* Hand = Cast<IBCCharacterInterface>(Pawn))
	{
		LastDriver = Hand->IsPlayerSide() ? Hand->GetCastId() : FName();
	}
	// A new hand on the wheel: a new epoch, starting from exactly here.
	const uint8 Epoch = NetState.Epoch + 1;
	FillMove(NetState);
	NetState.Epoch = Epoch;
	bMovesThisEpoch = false;
	Strikes = 0;
	LastMoveTime = GetWorld()->GetTimeSeconds();
	Allowance = 600.f;
	ComputerInput = FBCDriveInput();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);

	if (OwnerKind == TEXT("civilian") || OwnerKind == TEXT("police"))
	{
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
		const bool bOutlaw = IsHuman(Pawn) || (Person && Person->IsPlayerSide());
		if (bOutlaw && !Condition.Has(BCVehicleFlag::Stolen))
		{
			UBCVehicleUserComponent* Thief = Pawn->GetController() ? Pawn->GetController()->FindComponentByClass<UBCVehicleUserComponent>() : nullptr;
			if (Thief && (Condition.Has(BCVehicleFlag::Keys) || Condition.Has(BCVehicleFlag::Engine)))
			{
				// Without the key ClientNoKey says it below.
				Thief->ClientNoKey(0.f, true);
			}
			SetFlag(BCVehicleFlag::Stolen, true);
			OwnerSees(Pawn);
			Announce(TEXT("BC.Event.Vehicle.Stolen"), Pawn, this, OwnerKind);
			if (IBCLawInterface* Law = IBCLawInterface::Get(this))
			{
				FBCCrimeReport Report;
				Report.Crime = TEXT("car_theft");
				Report.Offender = Pawn;
				Report.Location = GetActorLocation();
				Report.Severity = OwnerKind == TEXT("police") ? 1.6f : 1.f;
				Law->ReportCrime(Report);
			}
		}
	}


	if (Condition.Has(BCVehicleFlag::Engine) || IsWrecked())
	{
		return;
	}
	const bool bCanStart = Condition.Has(BCVehicleFlag::Keys) || Condition.Has(BCVehicleFlag::HotWired) || GetSpec().bHandCrank;
	if (bCanStart)
	{
		SetEngineOn(true);
		return;
	}
	HotWireSeconds = UBCVehicleSettings::Get().HotWireSeconds / FMath::Max(0.2f, StyleMod(Pawn, TEXT("hotwireSpeed")));
	SetPhase(0, EBCSeatPhase::HotWiring);
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		Person->PlayClip(UBCVehicleSettings::Get().HotWireClip, true, true, 1.f);
	}
	UBCVehicleUserComponent* User = Pawn && Pawn->GetController() ? Pawn->GetController()->FindComponentByClass<UBCVehicleUserComponent>() : nullptr;
	if (User)
	{
		User->ClientNoKey(HotWireSeconds, Condition.Has(BCVehicleFlag::Stolen));
	}
}

void ABCVehicle::FinishHotWire(APawn* Pawn, bool bSuccess)
{
	if (!HasAuthority() || GetOccupant(0) != Pawn || GetSeatPhase(0) != EBCSeatPhase::HotWiring)
	{
		return;
	}
	if (!bSuccess)
	{
		// Start again from the first wire.
		SetPhase(0, EBCSeatPhase::HotWiring);
		return;
	}
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		Person->StopClip(UBCVehicleSettings::Get().HotWireClip);
	}
	SetFlag(BCVehicleFlag::HotWired, true);
	SetPhase(0, EBCSeatPhase::Seated);
	LastMoveTime = GetWorld()->GetTimeSeconds();
	Announce(TEXT("BC.Event.Vehicle.HotWired"), Pawn, this);
	SetEngineOn(true);
}

void ABCVehicle::ClearSeat(int32 Seat, bool bAnimate)
{
	const bool bDriver = Seat == 0;
	Seats[Seat].Occupant = nullptr;
	SetPhase(Seat, bAnimate ? EBCSeatPhase::Leaving : EBCSeatPhase::Free);
	if (bDriver)
	{
		const uint8 Epoch = NetState.Epoch + 1;
		if (Mode == EBCVehicleMode::Follow)
		{
			// Take the car back where its driver last had it.
			SetMode(EBCVehicleMode::Simulate);
			SnapTo(NetState, true);
		}
		ComputerInput = FBCDriveInput();
		FillMove(NetState);
		NetState.Epoch = Epoch;
		bMovesThisEpoch = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
		SetHorn(false);
	}
}

bool ABCVehicle::TryExit(APawn* Pawn, bool bForce)
{
	const int32 Seat = HasAuthority() ? FindSeatOf(Pawn) : INDEX_NONE;
	if (Seat == INDEX_NONE)
	{
		return false;
	}
	const EBCSeatPhase Was = Seats[Seat].Phase;
	const FVector Velocity = GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size());
	const FBCVehicleSpec& Spec = GetSpec();

	// The near side first, then the other side, then behind: the first place with room.
	const FTransform Door = GetDoorTransform(Seat);
	const FVector Centre = GetActorLocation();
	FVector Candidates[9] = {
		Door.GetLocation(),
		GetActorTransform().TransformPosition(FVector(Spec.Seats[Seat].Hip.X, -Spec.Seats[Seat].Side * (Spec.Chassis.Max.Y + 65.0), 0.0)),
		GetActorTransform().TransformPosition(FVector(Spec.Chassis.Min.X - 80.0, 0.0, 0.0)),
		GetActorTransform().TransformPosition(FVector(Spec.Chassis.Max.X + 80.0, 0.0, 0.0)),
		// Between a wall and a pole: at the four corners. On the roof only when there is nothing else; under a porch one would be stuck there.
		GetActorTransform().TransformPosition(FVector(Spec.Chassis.Min.X - 50.0, -Spec.Chassis.Max.Y - 65.0, 0.0)),
		GetActorTransform().TransformPosition(FVector(Spec.Chassis.Min.X - 50.0, Spec.Chassis.Max.Y + 65.0, 0.0)),
		GetActorTransform().TransformPosition(FVector(Spec.Chassis.Max.X + 50.0, -Spec.Chassis.Max.Y - 65.0, 0.0)),
		GetActorTransform().TransformPosition(FVector(Spec.Chassis.Max.X + 50.0, Spec.Chassis.Max.Y + 65.0, 0.0)),
		Centre + FVector(0.0, 0.0, 190.0)
	};
	FVector Out = Candidates[8];
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCVehicleExit), false, this);
	Params.AddIgnoredActor(Pawn);
	if (Puller)
	{
		Params.AddIgnoredActor(Puller);
	}
	for (int32 i = 0; i < 8; ++i)
	{
		FHitResult Ground;
		const FVector Top(Candidates[i].X, Candidates[i].Y, Centre.Z + 180.0);
		if (!GetWorld()->LineTraceSingleByChannel(Ground, Top, Top - FVector(0, 0, 520), ECC_Pawn, Params) || Ground.bStartPenetrating)
		{
			continue;
		}
		const FVector Stand = Ground.ImpactPoint + FVector(0, 0, 94);
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByChannel(Wall, GetSeatTransform(Seat).GetLocation() + FVector(0, 0, 25), Stand, ECC_WorldStatic, Params))
		{
			// There is room, but behind a wall or a fence: beside a house one got out into its front room.
			continue;
		}
		if (!GetWorld()->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30.f, 86.f), Params))
		{
			Out = Stand;
			break;
		}
	}

	const EBCPart DoorPart = Spec.Seats[Seat].Door;
	const bool bAnimate = Was != EBCSeatPhase::Entering && !IsWrecked() && Speed < 400.f && !bForce;
	// In no hurry the hand pushes it open a moment later, see TickSeats.
	if (DoorPart != EBCPart::Body && Was != EBCSeatPhase::Entering && !bAnimate)
	{
		Condition.Open |= BCVehicles::Bit(DoorPart);
		PushCondition();
	}
	ClearSeat(Seat, true);

	const FRotator Facing(0.0, Door.Rotator().Yaw + 180.0, 0.0);
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
		Person->StopClip(Settings.HotWireClip);
		Person->SetMovementLocked(TEXT("vehicle"), false);
		if (Was != EBCSeatPhase::Entering)
		{
			Person->LeaveSeat(Out, Facing);
		}
		if (Speed > 380.f)
		{
			// Rolling out of a moving car hurts, and more so on a highway.
			Person->KnockDown(Velocity / 100.0 * 78.0, 1.2f + Speed / 900.f);
			if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
			{
				FBCDamageInfo Fall;
				Fall.Amount = FMath::Max(0.f, Speed / 100.f - 5.f) * 3.2f;
				Fall.Kind = EBCDamageKind::Fall;
				Fall.Weapon = TEXT("fall");
				Fall.Location = Out;
				Fall.Direction = Velocity.GetSafeNormal();
				if (Fall.Amount > 1.f)
				{
					Combat->DealDamage(Pawn, Fall);
				}
			}
		}
		else if (bAnimate)
		{
			const FName Clip(*(Settings.LeaveClip.ToString() + (Spec.Seats[Seat].Side < 0 ? TEXT("_l") : TEXT("_r"))));
			Person->PlayClip(Clip, false, false, LeaveClipLength / FMath::Max(0.3f, Settings.LeaveSeconds));
		}
	}
	else if (Pawn->GetAttachParentActor() == this)
	{
		Pawn->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Pawn->SetActorLocationAndRotation(Out, Facing, false, nullptr, ETeleportType::TeleportPhysics);
		Pawn->SetActorEnableCollision(true);
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		}
	}
	// One of BCAI's people: tell it that it is on foot again. It calls SetSeatOccupant(null), which finds the seat already empty.
	if (IBCAIPerson* Other = Cast<IBCAIPerson>(Pawn))
	{
		Other->SetVehicle(nullptr, 0);
	}
	Announce(TEXT("BC.Event.Vehicle.Exited"), Pawn, this, NAME_None, static_cast<float>(Seat));

	if (Seat == 0 && Condition.Has(BCVehicleFlag::Engine) && Speed < 200.f && !IsHuman(Pawn))
	{
		SetEngineOn(false);
	}
	return true;
}

bool ABCVehicle::TrySwitchSeat(APawn* Pawn, int32 Seat)
{
	const int32 From = HasAuthority() ? FindSeatOf(Pawn) : INDEX_NONE;
	APawn* Asleep = Seat == 0 && From > 0 ? GetOccupant(0) : nullptr;
	const IBCCharacterInterface* Mate = Cast<IBCCharacterInterface>(Asleep);
	const IBCCombatantInterface* Slumped = IBCCombatantInterface::Get(Asleep);
	const bool bNobodyDrives = !IsHuman(Asleep) || (Slumped && Slumped->GetCondition() != EBCCondition::Able);
	if (Mate && Mate->IsPlayerSide() && bNobodyDrives && Seats[0].Phase == EBCSeatPhase::Seated && Seats[From].Phase == EBCSeatPhase::Seated && CanUse(Pawn))
	{
		// Nobody is at home behind the wheel: a friend whose line dropped or who has been shot, or the partner. Change places, also at speed.
		ClearSeat(0, false);
		ClearSeat(From, false);
		SitDown(From, Asleep);
		SitDown(0, Pawn);
		return true;
	}
	if (From == INDEX_NONE || !Seats.IsValidIndex(Seat) || Seat == From || Seats[Seat].Phase != EBCSeatPhase::Free || Seats[From].Phase != EBCSeatPhase::Seated || !CanUse(Pawn))
	{
		return false;
	}
	if (GetSeatRole(Seat) == EBCSeatRole::RunningBoard && BCTestMap::IsLeftOut(GetWorld(), TEXT("running_board")))
	{
		return false;
	}
	// Nobody climbs through the wall of a truck from the bed while it moves. From the running board through the window: up to 65 km/h.
	const bool bBoard = GetSeatRole(From) == EBCSeatRole::RunningBoard || GetSeatRole(Seat) == EBCSeatRole::RunningBoard;
	const bool bFromInside = GetSeatRole(From) == EBCSeatRole::Driver || GetSeatRole(From) == EBCSeatRole::Passenger;
	const bool bToInside = GetSeatRole(Seat) == EBCSeatRole::Driver || GetSeatRole(Seat) == EBCSeatRole::Passenger;
	if (bFromInside != bToInside && GetVelocity().SizeSquared() > FMath::Square(bBoard ? 1800.0 : 900.0))
	{
		return false;
	}
	ClearSeat(From, false);
	SitDown(Seat, Pawn);
	return true;
}

void ABCVehicle::EjectAll()
{
	for (int32 i = Seats.Num() - 1; i >= 0; --i)
	{
		if (APawn* Pawn = GetOccupant(i))
		{
			TryExit(Pawn, true);
		}
	}
}

void ABCVehicle::TickBoards()
{
	// Whoever stands outside is thrown off in a long, wild bend: on the outer side only, and never without a warning.
	const double Time = GetWorld()->GetTimeSeconds();
	const double Passed = Time - BoardsAt;
	if (Passed < 0.1)
	{
		return;
	}
	const double Yaw = GetActorRotation().Yaw;
	const double Turn = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(BoardsYaw, Yaw)) / Passed;
	BoardsYaw = Yaw;
	BoardsAt = Time;
	if (Passed > 0.5)
	{
		// Nobody was outside, or the car stood still for a while.
		BoardStrain[0] = BoardStrain[1] = 0.f;
		return;
	}
	// Sideways, in g; to the left when it turns right.
	const double Speed = GetVelocity().Size2D();
	const double Side = Speed > 700.0 ? -Turn * Speed / 981.0 : 0.0;
	for (int32 i = Seats.Num() - 1; i > 0; --i)
	{
		APawn* Person = GetSeatRole(i) == EBCSeatRole::RunningBoard && Seats[i].Phase == EBCSeatPhase::Seated ? GetOccupant(i) : nullptr;
		const int32 Board = GetSpec().Seats[i].Side > 0 ? 1 : 0;
		if (!Person)
		{
			if (GetSeatRole(i) == EBCSeatRole::RunningBoard)
			{
				// Whoever steps on next begins with a firm hold.
				BoardStrain[Board] = 0.f;
			}
			continue;
		}
		const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(Person);
		if (Arms && (Arms->GetCondition() == EBCCondition::Dead || Arms->GetCondition() == EBCCondition::KnockedOut || Arms->GetCondition() == EBCCondition::Down))
		{
			// Nobody holds on to a car who is shot.
			BoardStrain[Board] = 0.f;
			TryExit(Person, true);
			continue;
		}
		const float Pull = static_cast<float>(Side * (Board == 1 ? 1.0 : -1.0)) * (Arms && Arms->IsAimingWeapon() ? 1.25f : 1.f);
		const float Was = BoardStrain[Board];
		BoardStrain[Board] = FMath::Clamp(Was + static_cast<float>(Passed) * (Pull > 0.45f ? Pull / 0.45f : -1.2f), 0.f, 2.f);
		UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
		if (Was < 0.5f && BoardStrain[Board] >= 0.5f && Things && Time > NextBoardWarning)
		{
			NextBoardWarning = Time + 5.0;
			Things->Notify(Person, FText::FromString(TEXT("You're losing your grip on the car!")), true);
			if (const APawn* Driver = GetOccupant(0))
			{
				Things->Notify(Driver, FText::FromString(TEXT("Somebody on the running board is losing their grip. Drive more gently!")), true);
			}
		}
		if (BoardStrain[Board] > 1.5f)
		{
			BoardStrain[Board] = 0.f;
			TryExit(Person, true);
		}
	}
}

void ABCVehicle::TickSeats()
{
	if (Seats.ContainsByPredicate([](const FBCSeatState& Seat) { return Seat.Phase == EBCSeatPhase::Seated; }))
	{
		TickBoards();
	}
	const float Now = ServerNow();
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		FBCSeatState& Seat = Seats[i];
		if (Seat.Phase == EBCSeatPhase::Free)
		{
			continue;
		}
		const float Age = Now - Seat.Since;
		if (Seat.Phase == EBCSeatPhase::Leaving)
		{
			const EBCPart Door = GetSpec().Seats[i].Door;
			if (Age > Settings.LeaveSeconds)
			{
				const uint32 Bits = DoorsBehind(GetSpec(), Seats, i);
				if ((Condition.Open & Bits) != 0)
				{
					Condition.Open &= ~Bits;
					PushCondition();
				}
				SetPhase(i, EBCSeatPhase::Free);
			}
			else if (Age > DoorPush && Door != EBCPart::Body && !IsWrecked() && (Condition.Open & BCVehicles::Bit(Door)) == 0)
			{
				Condition.Open |= BCVehicles::Bit(Door);
				PushCondition();
			}
			continue;
		}
		APawn* Pawn = GetOccupant(i);
		if (!Pawn)
		{
			// Left the game or was removed.
			ClearSeat(i, false);
			continue;
		}
		if (Seat.Phase == EBCSeatPhase::Entering)
		{
			const bool bGone = FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) > 1100.0;
			if (!CanUse(Pawn) || bGone)
			{
				TryExit(Pawn, true);
			}
			else if (Age > Settings.EnterSeconds)
			{
				SitDown(i, Pawn);
			}
			else if (Age > DoorPull * Settings.EnterSeconds / EnterClipLength)
			{
				const uint32 Bits = DoorsBehind(GetSpec(), Seats, i);
				if ((Condition.Open & Bits) != 0)
				{
					Condition.Open &= ~Bits;
					PushCondition();
				}
			}
		}
		else if (Seat.Phase == EBCSeatPhase::HotWiring && Age > HotWireSeconds)
		{
			FinishHotWire(Pawn, true);
		}
	}
}

void ABCVehicle::OnRep_Seats()
{
	// Everything shown reads Seats each frame; only a change of driver needs acting on, and UpdateMode does that.
	if (!IsLocallyDriven())
	{
		bEpochKnown = false;
	}
}

// ---------------------------------------------------------------------------------------------------------------- computer drivers and the law

void ABCVehicle::SetAIControls(float Throttle, float Brake, float Steering, bool bHandbrake)
{
	ComputerInput.Throttle = FMath::Clamp(Throttle, -1.f, 1.f);
	ComputerInput.Brake = FMath::Clamp(Brake, 0.f, 1.f);
	ComputerInput.Steer = FMath::Clamp(Steering, -1.f, 1.f);
	ComputerInput.bHandbrake = bHandbrake;
	ComputerInputTime = GetWorld()->GetTimeSeconds();
}

void ABCVehicle::SetLawDriveInput(float Throttle, float Steer, float Brake, bool bHandbrake)
{
	SetAIControls(Throttle, Brake, Steer, bHandbrake);
}

void ABCVehicle::SetAppearance(FName Model, int32 PaintSeed)
{
	if (!HasAuthority())
	{
		return;
	}
	FBCVehicleSpawn Spawn;
	Spawn.Model = Model;
	Spawn.Seed = FMath::Max(1, PaintSeed & 0x7fffffff);
	Spawn.Transform = GetActorTransform();
	Spawn.Owner = FBCVehicleSpec::Find(Model).bPolice ? FName(TEXT("police")) : FName(TEXT("civilian"));
	FRandomStream Random(Spawn.Seed);
	Spawn.Fuel = Random.FRandRange(0.25f, 0.95f);
	Spawn.Dirt = Random.FRandRange(0.1f, 0.7f);
	Spawn.Damage = Random.FRand() < 0.12f ? Random.FRandRange(0.1f, 0.45f) : 0.f;
	Spawn.bKeys = Random.FRand() < 0.7f;
	Spawn.bLocked = !Spawn.bKeys && Random.FRand() < 0.6f;
	InitVehicle(Spawn);
}

void ABCVehicle::SetSeatOccupant(int32 Seat, APawn* Pawn)
{
	if (!HasAuthority() || !Seats.IsValidIndex(Seat) || Seats[Seat].Occupant == Pawn)
	{
		return;
	}
	if (!Pawn)
	{
		ClearSeat(Seat, false);
		return;
	}
	const int32 Before = FindSeatOf(Pawn);
	if (Before != INDEX_NONE)
	{
		ClearSeat(Before, false);
	}
	Seats[Seat].Occupant = Pawn;
	SetPhase(Seat, EBCSeatPhase::Seated);
	if (Seat == 0)
	{
		SetFlag(BCVehicleFlag::Keys, true);
		TakeWheel(Pawn);
	}
	if (bModelReady)
	{
		// Traffic gives a new car its speed at once; physics has to be there to take it.
		UpdateMode();
	}
}

bool ABCVehicle::SeatLawPawn(APawn* Pawn, int32 Seat)
{
	if (!HasAuthority() || !IsValid(Pawn) || !Seats.IsValidIndex(Seat) || IsWrecked())
	{
		return false;
	}
	if (Seats[Seat].Occupant == Pawn)
	{
		return true;
	}
	if (Seats[Seat].Phase != EBCSeatPhase::Free || FindSeatOf(Pawn) != INDEX_NONE)
	{
		return false;
	}
	if (Seat == 0)
	{
		SetFlag(BCVehicleFlag::Keys, true);
	}
	SitDown(Seat, Pawn);
	return true;
}

void ABCVehicle::UnseatLawPawn(APawn* Pawn)
{
	TryExit(Pawn, false);
}

APawn* ABCVehicle::GetVehicleDriver() const
{
	return GetOccupant(0);
}

void ABCVehicle::GetVehicleOccupants(TArray<APawn*>& Out) const
{
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		if (APawn* Pawn = GetOccupant(i))
		{
			Out.Add(Pawn);
		}
	}
}

int32 ABCVehicle::GetSeatCount() const
{
	return Seats.Num();
}

bool ABCVehicle::IsVehicleStolen() const
{
	return Condition.Has(BCVehicleFlag::Stolen);
}

bool ABCVehicle::IsVehicleDriveable() const
{
	return !IsWrecked() && !Condition.Has(BCVehicleFlag::Burning) && Condition.Engine > 8 && Condition.Fuel > 0 && FMath::CountBits64(static_cast<uint64>(Condition.Flat)) <= 2 && GetActorUpVector().Z > 0.3;
}

void ABCVehicle::GetVehicleLook(FBCLawLook& OutLook) const
{
	struct FNamedColour
	{
		const TCHAR* Name;
		FLinearColor Colour;
	};
	static const FNamedColour Named[] = {
		{ TEXT("black"), FLinearColor(0.01f, 0.01f, 0.01f) }, { TEXT("grey"), FLinearColor(0.13f, 0.13f, 0.12f) }, { TEXT("cream"), FLinearColor(0.62f, 0.52f, 0.34f) },
		{ TEXT("red"), FLinearColor(0.24f, 0.015f, 0.01f) }, { TEXT("maroon"), FLinearColor(0.07f, 0.01f, 0.012f) }, { TEXT("blue"), FLinearColor(0.02f, 0.035f, 0.09f) },
		{ TEXT("green"), FLinearColor(0.025f, 0.05f, 0.03f) }, { TEXT("brown"), FLinearColor(0.1f, 0.06f, 0.03f) }, { TEXT("tan"), FLinearColor(0.34f, 0.26f, 0.13f) }
	};
	const FLinearColor Mine(Look.Paint);
	float Best = TNumericLimits<float>::Max();
	for (const FNamedColour& Entry : Named)
	{
		// Compared by square root, closer to the eye than light energy.
		const float Distance = FMath::Square(FMath::Sqrt(Mine.R) - FMath::Sqrt(Entry.Colour.R)) + FMath::Square(FMath::Sqrt(Mine.G) - FMath::Sqrt(Entry.Colour.G)) + FMath::Square(FMath::Sqrt(Mine.B) - FMath::Sqrt(Entry.Colour.B));
		if (Distance < Best)
		{
			Best = Distance;
			OutLook.CarColour = FName(Entry.Name);
		}
	}
	OutLook.CarModel = Look.Model;
	// A plate under mud cannot be read.
	OutLook.Plate = Condition.Dirt < 215 && (Condition.Missing & BCVehicles::Bit(EBCPart::Plate)) == 0 ? FName(*Look.Plate) : NAME_None;
}
