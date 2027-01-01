// ABCVehicle: getting in and out, keys and wires.
#include "BCVehicle.h"
#include "BCCarClips.h"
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

	/** From here the last step to the door point is part of the clip. */
	constexpr double AtDoor = 28.0;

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
			const FBCDoorSpec* Door = Spec.FindDoor(S.Door);
			Local = FVector(FMath::Clamp(Door ? Door->StandX(S.Hip.X) : S.Hip.X + 12.0, Spec.Chassis.Min.X + 30.0, Spec.Chassis.Max.X), S.Side * (Door ? Door->StandY(Spec.Chassis.Max.Y) : Spec.Chassis.Max.Y + 62.0), 0.0);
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

	if (!MayTake(Pawn, Seat))
	{
		return false;
	}
	IBCCharacterInterface* Walker = Cast<IBCCharacterInterface>(Pawn);
	if (Walker)
	{
		for (const FComer& Comer : Comers)
		{
			if (Comer.Pawn == Pawn && Comer.Seat == Seat && Walker->GetCarAhead() == this)
			{
				// On the way already.
				return true;
			}
		}
		// A driver is pulled out by his own door. To an empty seat one also slides across.
		const bool bAcross = Seats[Seat].Phase == EBCSeatPhase::Free && GoesAcross(Seat, Local);
		FVector Door = GetActorTransform().InverseTransformPosition(GetDoorTransform(Seat).GetLocation());
		Door.Y *= bAcross ? -1.0 : 1.0;
		if (FVector::Dist2D(Door, Local) > AtDoor)
		{
			Comers.RemoveAll([Pawn](const FComer& Comer) { return Comer.Pawn == Pawn; });
			FComer& Comer = Comers.AddDefaulted_GetRef();
			Comer.Pawn = Pawn;
			Comer.Seat = Seat;
			Comer.Door = Door;
			// Round the car is further than straight on. Whoever is not there by then was held up by something.
			const bool bRound = Door.Y * Local.Y < 0.0;
			Comer.Most = 1.5f + static_cast<float>(FVector::Dist2D(Door, Local) + (bRound ? 450.0 : 0.0)) / 100.f;
			Walker->WalkToCar(this, Seat, BCCarClips::Sided(BCCarClips::GetIn.Name, Door.Y < 0.0));
			// Awake for whoever comes: a car at the kerb looks only ten times a second.
			PushCondition();
			return true;
		}
	}
	return BeginEnter(Pawn, Seat);
}

bool ABCVehicle::MayTake(const APawn* Pawn, int32 Seat) const
{
	if (!Seats.IsValidIndex(Seat))
	{
		return false;
	}
	if (Seats[Seat].Phase == EBCSeatPhase::Free)
	{
		return true;
	}
	const APawn* Victim = GetOccupant(Seat);
	if (!Victim || Victim == Pawn || IsHuman(Victim) || GetSeatRole(Seat) != EBCSeatRole::Driver || Seats[Seat].Phase == EBCSeatPhase::Entering)
	{
		return false;
	}
	const IBCCharacterInterface* VictimPerson = Cast<IBCCharacterInterface>(Victim);
	if (VictimPerson && VictimPerson->IsPlayerSide())
	{
		const int32 Free = FindFreeSeat(false);
		return Free != INDEX_NONE && Free != Seat && Seats[Seat].Phase == EBCSeatPhase::Seated;
	}
	return true;
}

bool ABCVehicle::GoesAcross(int32 Seat, const FVector& Local) const
{
	// From the other side of the car: in by the near door and across the empty seat, instead of through the metal.
	const FBCVehicleSpec& Spec = GetSpec();
	const int32 Beside = SeatBeside(Spec, Seat);
	return Beside != INDEX_NONE && Seats[Beside].Phase == EBCSeatPhase::Free && Local.Y * Spec.Seats[Seat].Side < -20.0;
}

void ABCVehicle::TickComers(float DeltaSeconds)
{
	for (int32 Index = Comers.Num() - 1; Index >= 0; --Index)
	{
		FComer& Comer = Comers[Index];
		APawn* Pawn = Comer.Pawn.Get();
		IBCCharacterInterface* Walker = Cast<IBCCharacterInterface>(Pawn);
		if (!Walker || Walker->GetCarAhead() != this)
		{
			Comers.RemoveAt(Index);
			continue;
		}
		const float Step = FMath::Min(DeltaSeconds, BCCarClips::LongestStep);
		Comer.For += Step;
		// Against a bumper or a wall nobody walks on for eight seconds under fire.
		Comer.Held = Pawn->GetVelocity().SizeSquared2D() < FMath::Square(25.0) ? Comer.Held + Step : 0.f;
		const int32 Seat = Comer.Seat;
		const double Off = FVector::Dist2D(GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation()), Comer.Door);
		const bool bThere = Off < AtDoor;
		const bool bGone = !CanUse(Pawn) || !MayTake(Pawn, Seat) || IsWrecked() || Condition.Has(BCVehicleFlag::Burning)
			|| GetVelocity().Size() > (GetSeatRole(Seat) == EBCSeatRole::RunningBoard || GetSeatRole(Seat) == EBCSeatRole::Cargo ? 550.0 : 320.0) || GetActorUpVector().Z < 0.5 || Walker->GetSeat().Vehicle != nullptr;
		if (!bThere && !bGone && Comer.For < Comer.Most && Comer.Held < 0.8f)
		{
			continue;
		}
		Comers.RemoveAt(Index);
		Walker->StopWalkToCar();
		// Held up two steps from the door, by a post or a friend: the clip glides there. From further away nobody does.
		const bool bSits = !bGone && (bThere || Off < 130.0) && BeginEnter(Pawn, Seat);
		if (bSits || !IsHuman(Pawn))
		{
			continue;
		}
		if (CanUse(Pawn) && !MayTake(Pawn, Seat))
		{
			// Somebody was quicker. The next seat, if there is one.
			const int32 Next = FindSeatNear(Pawn->GetActorLocation(), false);
			if (Next != INDEX_NONE && Next != Seat && TryEnter(Pawn, Next))
			{
				break;
			}
		}
		UBCVehicleUserComponent* User = Pawn->GetController() ? Pawn->GetController()->FindComponentByClass<UBCVehicleUserComponent>() : nullptr;
		const FString Why = WhyShut(Pawn);
		if (User && !Why.IsEmpty())
		{
			User->ClientRefused(Why);
		}
		// The list may have changed.
		break;
	}
}

bool ABCVehicle::BreakOff(APawn* Pawn)
{
	const int32 Comer = HasAuthority() ? Comers.IndexOfByPredicate([Pawn](const FComer& Item) { return Item.Pawn == Pawn; }) : INDEX_NONE;
	if (Comer != INDEX_NONE)
	{
		Comers.RemoveAt(Comer);
		if (IBCCharacterInterface* Walker = Cast<IBCCharacterInterface>(Pawn))
		{
			Walker->StopWalkToCar();
		}
		return true;
	}
	const int32 Seat = HasAuthority() ? FindSeatOf(Pawn) : INDEX_NONE;
	if (Seat == INDEX_NONE || Seats[Seat].Phase != EBCSeatPhase::Entering)
	{
		return false;
	}
	const FShow& Show = ShowOf(Seat);
	const bool bDrags = Show.Move == EMove::DragShut || Show.Move == EMove::DragOpen;
	// With one leg in the car it goes on: the body would jump back to the door.
	const bool bMay = bDrags || (!bDraggedOut && (Show.Move == EMove::InShut || Show.Move == EMove::InOpen) && Show.Clip && Show.Time < Show.Clip->Free);
	if (!bMay || !TryExit(Pawn, true))
	{
		return false;
	}
	if (Seats[Seat].Phase == EBCSeatPhase::Leaving)
	{
		// Nobody was in it: free at once, or a second try within the second would end in the seat beside.
		FShow& After = ShowOf(Seat);
		After.Move = EMove::None;
		After.ShutAt = GetWorld()->GetTimeSeconds() + 0.5;
		SetPhase(Seat, EBCSeatPhase::Free);
	}
	return true;
}

ABCVehicle::FShow& ABCVehicle::ShowOf(int32 Seat)
{
	// Made together with the seats, see ApplyModel, so that nothing here moves them.
	static FShow Nobody;
	return Shows.IsValidIndex(Seat) ? Shows[Seat] : Nobody;
}

bool ABCVehicle::BeginEnter(APawn* Pawn, int32 Seat)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const EBCSeatRole Kind = GetSeatRole(Seat);
	const FVector At = Pawn->GetActorLocation();
	const FVector Local = GetActorTransform().InverseTransformPosition(At);
	bool bDrags = false;
	if (Seats[Seat].Phase != EBCSeatPhase::Free)
	{
		APawn* Victim = GetOccupant(Seat);
		if (!MayTake(Pawn, Seat) || !Victim)
		{
			return false;
		}
		// Partners and gang move over; anybody else is pulled out.
		const IBCCharacterInterface* VictimPerson = Cast<IBCCharacterInterface>(Victim);
		const bool bFriend = VictimPerson && VictimPerson->IsPlayerSide();
		IBCCharacterInterface* Hands = Cast<IBCCharacterInterface>(Pawn);
		IBCAIPerson* AtWheel = Cast<IBCAIPerson>(Victim);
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
			JackedAt = GetWorld()->GetTimeSeconds();
			const bool bLeft = Spec.Seats[Seat].Side < 0;
			const bool bPair = Hands && AtWheel && Hands->HasClip(BCCarClips::Sided(BCCarClips::Thief, bLeft)) && AtWheel->HasClip(BCCarClips::Sided(BCCarClips::Driver, bLeft));
			// Seen from the grip to the fall: TickEntering. The dead, and whoever has nowhere to go, are out at once as before.
			const bool bSeen = Hands && AtWheel && AtWheel->IsAliveAndUp() && Victim->GetAttachParentActor() == this && Seats[Seat].Phase == EBCSeatPhase::Seated && FindDragStand(Pawn, bPair);
			if (bSeen)
			{
				bDrags = true;
				Dragged = Victim;
				bDraggedOut = bGripped = false;
				bDragPair = bPair;
				ClearSeat(Seat, false);
			}
			else
			{
				Puller = Pawn;
				TryExit(Victim, true);
				Puller = nullptr;
			}
			if (IBCAIPerson* Driver = AtWheel; Driver && Driver->IsAliveAndUp())
			{
				if (!bSeen)
				{
					const FVector Away = (Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
					Driver->KnockDownAt((Away * 2.3 + FVector(0.0, 0.0, 0.6)) * 70.0, 1.1f, FVector::ZeroVector, EBCFallHow::Plain);
				}
				const IBCCombatantInterface* Thief = IBCCombatantInterface::Get(Pawn);
				const bool bGun = Thief && !Thief->IsHolstered();
				Driver->SayOneOf(bGun ? TArray<FString>{ TEXT("Don't shoot! Take the car!"), TEXT("All right! I'm getting out!"), TEXT("Take it! Just let me go!") } : TArray<FString>{ TEXT("Hey! That's my car!"), TEXT("Take it! Just let me go!") }, true);
			}
			Announce(TEXT("BC.Event.Vehicle.Carjacked"), Pawn, this);
			if (IBCAIService* People = bSeen ? nullptr : IBCAIService::Get(this))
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
	const bool bInside = Kind == EBCSeatRole::Driver || Kind == EBCSeatRole::Passenger;
	FShow& Show = ShowOf(Seat);
	Show = FShow();
	Show.bGlass = bInside && Condition.Has(BCVehicleFlag::Locked) && !Spec.bOpenTop && !HasOccupants() && !bDrags;
	Show.bAcross = !bDrags && GoesAcross(Seat, Local);
	Show.bLeftSide = (SeatSpec.Side < 0) != Show.bAcross;

	Seats[Seat].Occupant = Pawn;
	SetPhase(Seat, EBCSeatPhase::Entering);
	PushCondition();
	if (IBCCharacterInterface* Actor = Cast<IBCCharacterInterface>(Pawn))
	{
		Actor->SetMovementLocked(TEXT("vehicle"), true);
		Show.Rate = Actor->GetHaste();
		if (bDrags)
		{
			Show.Move = EMove::DragShut;
			if (bDragPair)
			{
				Actor->PlayCarClip(BCCarClips::Sided(BCCarClips::Thief, Show.bLeftSide), GetSeatTransform(Seat), Show.Rate, 0.f);
				PullOut(Show.Rate, BCCarClips::Drag.Falls, true);
			}
			else
			{
				// A hand goes in for him.
				Actor->PlayReach(TEXT("reach"), false, GetSeatTransform(Seat).GetLocation() + FVector(0.0, 0.0, 30.0));
			}
		}
		else
		{
			BeginClip(Seat, Pawn, false);
		}
	}
	else
	{
		// Townspeople sit in it now, and the picture of them comes after, see ABCNPCCharacter::BeginRideShow.
		Show.Move = EMove::Wait;
		Show.Wait = Cast<IBCAIPerson>(Pawn) ? 0.f : UBCVehicleSettings::Get().EnterSeconds;
		OpenDoor(Seat);
	}
	if (Mode == EBCVehicleMode::Frozen && HasGround())
	{
		SetMode(EBCVehicleMode::Simulate);
	}
	return true;
}

void ABCVehicle::BeginClip(int32 Seat, APawn* Pawn, bool bDoorOpen)
{
	IBCCharacterInterface* Actor = Cast<IBCCharacterInterface>(Pawn);
	if (!Actor)
	{
		return;
	}
	FShow& Show = ShowOf(Seat);
	const float Haste = Actor->GetHaste();
	if (!BCCarClips::Fits(GetSeatRole(Seat), GetDoorTransform(Seat).GetLocation(), GetSeatTransform(Seat).GetLocation()))
	{
		// Onto a saddle or a truck bed: they sit now, and the body comes after (ABCCharacter::GetSeatSlip).
		Show.Move = EMove::Wait;
		Show.Clip = nullptr;
		Show.Time = 0.f;
		Show.Wait = 0.1f;
		OpenDoor(Seat);
		return;
	}
	const FName New = BCCarClips::Sided(BCCarClips::GetIn.Name, Show.bLeftSide);
	const bool bNew = Actor->HasClip(New);
	Show.Clip = bNew ? &BCCarClips::GetIn : &BCCarClips::OldIn;
	Show.Rate = Show.Clip->Pace * Haste;
	Show.Time = bNew ? (bDoorOpen ? Show.Clip->Free : 0.f) : (bDoorOpen ? 0.f : -BCCarClips::DoorFirst * Show.Rate);
	Show.Move = bDoorOpen ? EMove::InOpen : EMove::InShut;
	if (!bNew && !bDoorOpen)
	{
		// The old clip begins beside an open door.
		OpenDoor(Seat);
		Show.Move = EMove::InOpen;
	}
	Actor->PlayCarClip(bNew ? New : BCCarClips::Sided(BCCarClips::OldIn.Name, Show.bLeftSide), GetSeatTransform(Seat), Show.Rate, Show.Time);
}

void ABCVehicle::OpenDoor(int32 Seat)
{
	const FBCVehicleSpec& Spec = GetSpec();
	FShow& Show = ShowOf(Seat);
	if (Show.bGlass)
	{
		Show.bGlass = false;
		BreakGlass(Show.bLeftSide ? 2 : 3, true);
		SetFlag(BCVehicleFlag::Locked, false);
		Announce(TEXT("BC.Event.Vehicle.BrokeIn"), GetOccupant(Seat), this);
	}
	const int32 Beside = Show.bAcross ? SeatBeside(Spec, Seat) : INDEX_NONE;
	const EBCPart DoorPart = Spec.Seats[Beside != INDEX_NONE ? Beside : Seat].Door;
	if (DoorPart != EBCPart::Body && !IsWrecked() && (Condition.Open & BCVehicles::Bit(DoorPart)) == 0)
	{
		Condition.Open |= BCVehicles::Bit(DoorPart);
		PushCondition();
	}
}

void ABCVehicle::ShutDoors(int32 Seat)
{
	const uint32 Bits = DoorsBehind(GetSpec(), Seats, Seat);
	if ((Condition.Open & Bits) != 0)
	{
		Condition.Open &= ~Bits;
		PushCondition();
	}
}

void ABCVehicle::SwingDoor(int32 Seat, float OpenIn, float ShutIn)
{
	if (HasAuthority() && Seats.IsValidIndex(Seat) && !IsWrecked() && GetSpec().Seats[Seat].Door != EBCPart::Body)
	{
		FShow& Show = ShowOf(Seat);
		const double Now = GetWorld()->GetTimeSeconds();
		Show.OpenAt = Now + FMath::Max(0.01f, OpenIn);
		Show.ShutAt = FMath::Max(Show.OpenAt + 0.4, Now + ShutIn);
		// Awake, or it would look only ten times a second.
		QuietFor = 0.f;
		SetActorTickInterval(0.f);
	}
}

// ---------------------------------------------------------------- the driver who is pulled out

bool ABCVehicle::FindDragStand(const APawn* Thief, bool bPair)
{
	// In the clip both share the door point. Without it he comes down one step behind the thief.
	const FTransform Door = GetDoorTransform(0);
	FVector Place = Door.GetLocation();
	if (!bPair)
	{
		Place -= GetActorForwardVector().GetSafeNormal2D() * 78.0;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCVehicleDrag), false, this);
	Params.AddIgnoredActor(Thief);
	Params.AddIgnoredActor(GetOccupant(0));
	FHitResult Ground;
	const FVector Top(Place.X, Place.Y, GetActorLocation().Z + 180.0);
	if (!GetWorld()->LineTraceSingleByChannel(Ground, Top, Top - FVector(0.0, 0.0, 520.0), ECC_Pawn, Params) || Ground.bStartPenetrating)
	{
		return false;
	}
	const FVector Stand = Ground.ImpactPoint + FVector(0.0, 0.0, 94.0);
	if (GetWorld()->OverlapBlockingTestByChannel(Stand, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30.f, 86.f), Params))
	{
		return false;
	}
	DragStand = FTransform(FRotator(0.0, Door.Rotator().Yaw + 180.0, 0.0), Stand);
	return true;
}

void ABCVehicle::PullOut(float Rate, float Seconds, bool bClip)
{
	APawn* Victim = Dragged.Get();
	IBCAIPerson* Driver = Cast<IBCAIPerson>(Victim);
	bDraggedOut = true;
	if (Driver && !Driver->BeDragged(DragStand, bClip ? BCCarClips::Sided(BCCarClips::Driver, GetSpec().Seats[0].Side < 0) : FName(), Rate, Seconds / FMath::Max(0.1f, Rate)))
	{
		// Shot in the meantime: no clip any more, only out.
		Driver->SetVehicle(nullptr, INDEX_NONE);
	}
}

void ABCVehicle::ThrowDown(APawn* Thief)
{
	APawn* Victim = Dragged.Get();
	Dragged = nullptr;
	bDraggedOut = false;
	if (!Victim)
	{
		return;
	}
	Announce(TEXT("BC.Event.Vehicle.Exited"), Victim, this, NAME_None, 0.f);
	if (Condition.Has(BCVehicleFlag::Engine) && GetVelocity().Size() < 200.0)
	{
		SetEngineOn(false);
	}
	if (IBCAIPerson* Driver = Cast<IBCAIPerson>(Victim); Driver && Driver->IsAliveAndUp())
	{
		// Away from the car, and behind the thief who stands in the door.
		const FVector Away = (Victim->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		const FVector Back = GetActorForwardVector().GetSafeNormal2D() * -1.0;
		Driver->KnockDownAt((Away * 1.7 + Back * 0.8 + FVector(0.0, 0.0, 0.4)) * 70.0, 1.1f, FVector::ZeroVector, EBCFallHow::Plain);
	}
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		// Without this the driver stood up beside the door and strolled off, and nobody in the street turned round.
		FBCAIStimulus Fright;
		Fright.Type = EBCAIStimulus::Crime;
		Fright.Crime = TEXT("car_theft");
		Fright.Position = Victim->GetActorLocation();
		Fright.Severity = 0.8f;
		Fright.Source = Thief;
		People->ReportStimulus(Fright);
	}
}

void ABCVehicle::LetDriverGo()
{
	APawn* Victim = Dragged.Get();
	IBCAIPerson* Driver = Cast<IBCAIPerson>(Victim);
	if (!Driver)
	{
		Dragged = nullptr;
		return;
	}
	// He may have been out of the seat for a moment already, in the clip; until the grip he sinks back into it.
	if (IsWrecked() || IsActorBeingDestroyed() || bGripped || !Driver->IsAliveAndUp() || Seats[0].Occupant != nullptr)
	{
		if (!bDraggedOut)
		{
			PullOut(1.f, 0.4f, false);
		}
		ThrowDown(nullptr);
		return;
	}
	Dragged = nullptr;
	const bool bWasOut = bDraggedOut;
	bDraggedOut = false;
	if (bWasOut)
	{
		Driver->SetVehicle(this, 0);
	}
	else
	{
		SetSeatOccupant(0, Victim);
	}
	SwingDoor(0, 0.f, 0.5f);
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		// Nobody waits for a second try.
		People->DriveTo(this, GetActorLocation() + GetActorForwardVector() * 30000.0, nullptr, 1300.f, false);
	}
}

void ABCVehicle::TickEntering(int32 Seat, APawn* Pawn, float Step)
{
	FShow& Show = ShowOf(Seat);
	const float Before = Show.Time;
	Show.Time += Step * Show.Rate;
	const BCCarClips::FDrag& Drag = bDragPair ? BCCarClips::Drag : BCCarClips::PlainDrag;
	const float T = Show.Time;
	// Each case goes on by one step at most, however long the frame was.
	switch (Show.Move)
	{
	case EMove::DragShut:
		if (T > Drag.Opens)
		{
			OpenDoor(Seat);
			Show.Move = EMove::DragOpen;
		}
		break;
	case EMove::DragOpen:
		if (T > Drag.Grip)
		{
			if (!bDraggedOut)
			{
				PullOut(Show.Rate, Drag.Falls - Drag.Grip, false);
			}
			bGripped = true;
			Show.Move = EMove::DragPulled;
		}
		break;
	case EMove::DragPulled:
		if (T > Drag.Falls)
		{
			Show.Move = EMove::DragDown;
			ThrowDown(Pawn);
		}
		break;
	case EMove::DragDown:
		if (T > Drag.Ends)
		{
			BeginClip(Seat, Pawn, true);
		}
		break;
	case EMove::InShut:
		if (Show.Clip && T > Show.Clip->Opens)
		{
			OpenDoor(Seat);
			Show.Move = EMove::InOpen;
		}
		break;
	case EMove::InOpen:
		if (Show.Clip && T > Show.Clip->Shuts)
		{
			ShutDoors(Seat);
			Show.Move = EMove::InClosed;
		}
		break;
	case EMove::InClosed:
		if (Show.Clip && T > Show.Clip->Ends)
		{
			SitDown(Seat, Pawn);
		}
		break;
	default:
		// Without a clip. Never in the frame in which it began.
		if (Before > 0.f && T > Show.Wait)
		{
			SitDown(Seat, Pawn);
		}
		break;
	}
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
	else if (IBCAIPerson* Other = Cast<IBCAIPerson>(Pawn))
	{
		// One of BCAI's people: attached by themselves, and they know that they sit.
		Other->SetVehicle(this, Seat);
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

	FShow& Show = ShowOf(Seat);
	const bool bLater = Show.ShutAt > 0.0 || Show.Move == EMove::Wait;
	if (bLater && Show.ShutAt <= 0.0)
	{
		// The body is still on its way.
		SwingDoor(Seat, 0.f, 0.7f);
	}
	Show.Move = EMove::None;
	Show.Clip = nullptr;
	if (SeatSpec.Door != EBCPart::Body && !bLater)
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
	const IBCCharacterInterface* Crew = Cast<IBCCharacterInterface>(Pawn);
	if (Condition.Has(BCVehicleFlag::Siren) && (IsHuman(Pawn) || (Crew && Crew->IsPlayerSide())))
	{
		// The police switched it on for their chase, and with them gone nobody would ever switch it off.
		SetSiren(false);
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
	{
		FShow& Show = ShowOf(Seat);
		Show = FShow();
		Show.Move = bAnimate ? EMove::OutShut : EMove::OutOpen;
	}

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
		else
		{
			for (const FBCCarClip* Clip : { &BCCarClips::GetIn, &BCCarClips::OldIn })
			{
				Person->StopClip(BCCarClips::Sided(Clip->Name, true));
				Person->StopClip(BCCarClips::Sided(Clip->Name, false));
			}
			Person->StopClip(BCCarClips::Sided(BCCarClips::Thief, true));
			Person->StopClip(BCCarClips::Sided(BCCarClips::Thief, false));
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
			const bool bLeft = Spec.Seats[Seat].Side < 0;
			const FName New = BCCarClips::Sided(BCCarClips::GetOut.Name, bLeft);
			const bool bNew = Person->HasClip(New);
			FShow& Show = ShowOf(Seat);
			Show.Clip = bNew ? &BCCarClips::GetOut : &BCCarClips::OldOut;
			Show.Rate = Show.Clip->Pace * Person->GetHaste();
			Person->PlayClip(bNew ? New : BCCarClips::Sided(BCCarClips::OldOut.Name, bLeft), false, false, Show.Rate);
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

	if (Seat == 0 && Dragged.IsValid() && Dragged != Pawn)
	{
		LetDriverGo();
	}
	else if (Seat == 0 && Condition.Has(BCVehicleFlag::Engine) && Speed < 200.f && !IsHuman(Pawn))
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

void ABCVehicle::TickSeats(float DeltaSeconds)
{
	if (Seats.ContainsByPredicate([](const FBCSeatState& Seat) { return Seat.Phase == EBCSeatPhase::Seated; }))
	{
		TickBoards();
	}
	if (Comers.Num() > 0)
	{
		TickComers(DeltaSeconds);
	}
	const float Now = ServerNow();
	const float Step = FMath::Min(DeltaSeconds, BCCarClips::LongestStep);
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		FBCSeatState& Seat = Seats[i];
		FShow& Show = ShowOf(i);
		if (Show.ShutAt > 0.0)
		{
			// For townspeople, who are in or out already while the picture of them still moves.
			const double Clock = GetWorld()->GetTimeSeconds();
			if (Show.OpenAt > 0.0 && Clock >= Show.OpenAt)
			{
				Show.OpenAt = 0.0;
				OpenDoor(i);
			}
			else if (Show.OpenAt <= 0.0 && Clock >= Show.ShutAt)
			{
				Show.ShutAt = 0.0;
				ShutDoors(i);
			}
		}
		if (Seat.Phase == EBCSeatPhase::Free)
		{
			continue;
		}
		const float Age = Now - Seat.Since;
		if (Seat.Phase == EBCSeatPhase::Leaving)
		{
			Show.Time += Step * Show.Rate;
			if (Show.Move == EMove::OutShut)
			{
				if (Show.Time > (Show.Clip ? Show.Clip->Opens : 0.f))
				{
					Show.Move = EMove::OutOpen;
					OpenDoor(i);
				}
			}
			else if (Show.Time > (Show.Clip ? Show.Clip->Shuts : Settings.LeaveSeconds))
			{
				Show.Move = EMove::None;
				ShutDoors(i);
				SetPhase(i, EBCSeatPhase::Free);
			}
			continue;
		}
		APawn* Pawn = GetOccupant(i);
		if (!Pawn)
		{
			// Left the game or was removed.
			ClearSeat(i, false);
			if (i == 0 && Dragged.IsValid())
			{
				LetDriverGo();
			}
			continue;
		}
		if (Seat.Phase == EBCSeatPhase::Entering)
		{
			const bool bGone = FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) > 1100.0;
			if (!CanUse(Pawn) || bGone)
			{
				TryExit(Pawn, true);
			}
			else
			{
				TickEntering(i, Pawn, Step);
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
	const APawn* AtWheel = Comers.Num() > 0 ? GetOccupant(0) : nullptr;
	const IBCCharacterInterface* Crew = Cast<IBCCharacterInterface>(AtWheel);
	if (AtWheel && !(Crew && Crew->IsPlayerSide()) && Comers.ContainsByPredicate([](const FComer& Comer) { return Comer.Seat == 0; }))
	{
		// Somebody comes for the wheel: the driver stares at them with his foot on the brake. Else he would be gone before anybody is at the door.
		ComputerInput.Throttle = 0.f;
		ComputerInput.Brake = 1.f;
	}
	if (GetVelocity().SizeSquared() < FMath::Square(200.0) && Shows.ContainsByPredicate([](const FShow& Show) { return Show.ShutAt > 0.0; }))
	{
		// Nobody drives off with a door open and one leg in the street.
		ComputerInput.Throttle = 0.f;
		ComputerInput.Brake = 1.f;
	}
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
	if (!Pawn && Seat == 0 && Dragged.IsValid() && Seats[0].Occupant != Dragged.Get())
	{
		// That is the driver who is being pulled out. The seat belongs to the thief already.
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
