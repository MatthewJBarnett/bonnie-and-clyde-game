// ABCVehicle: who simulates, moves over the network, history and dormancy.
#include "BCVehicle.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "BCVehicleHullComponent.h"
#include "BCVehicleMovementComponent.h"
#include "BCVehicleSubsystem.h"
#include "BCVehicleUserComponent.h"
#include "ChaosVehicleWheel.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	constexpr int32 HistorySize = 48;
	constexpr int32 MaxSamples = 32;

	int8 BCToHundredths(float Value)
	{
		return static_cast<int8>(FMath::RoundToInt32(FMath::Clamp(Value, -1.f, 1.f) * 100.f));
	}

	TAutoConsoleVariable<int32> CVarCarsWatch(TEXT("bc.Cars.Watch"), 0, TEXT("1: writes for each car that becomes real how far its body went up and down in its first two seconds. Over 3 cm is a warning."), ECVF_Default);

	/** What a wheel can stand on. Not other cars and people: the picture of the traffic is still in the same place when its real car is made, and its box passed for a floor of 60 cm. */
	bool FindWheelFloor(const UWorld* World, const FVector& At, double Above, double Below, const AActor* Without, FVector& OutFloor)
	{
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCWheelFloor), false, Without);
		FCollisionResponseParams Stops;
		Stops.CollisionResponse.SetResponse(ECC_Vehicle, ECR_Ignore);
		Stops.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
		Stops.CollisionResponse.SetResponse(ECC_PhysicsBody, ECR_Ignore);
		FHitResult Hit;
		if (!World || !World->LineTraceSingleByChannel(Hit, At + FVector(0.0, 0.0, Above), At - FVector(0.0, 0.0, Below), ECC_WorldStatic, Query, Stops) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.7)
		{
			return false;
		}
		OutFloor = Hit.ImpactPoint;
		return true;
	}

	/** Whether what was found under a car is the land or something on it, and not a net below. Whoever is down in a tunnel or a cellar has another floor. */
	bool IsStreet(const UWorld* World, const FVector& Car, const FVector& Floor)
	{
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		if (!Map || !Map->IsReady())
		{
			return true;
		}
		const double Land = Map->GetGroundHeight(Car.X, Car.Y);
		return Car.Z < Land - 100.0 || Floor.Z > Land - 150.0;
	}
}

uint32 ABCVehicle::ClockMs() const
{
	return static_cast<uint32>(GetWorld()->GetTimeSeconds() * 1000.0);
}

bool ABCVehicle::IsLocallyDriven() const
{
	if (Seats.IsEmpty() || Seats[0].Phase != EBCSeatPhase::Seated || !IsValid(Seats[0].Occupant))
	{
		return false;
	}
	const APlayerController* Player = Cast<APlayerController>(Seats[0].Occupant->GetController());
	return Player && Player->IsLocalController();
}

bool ABCVehicle::HasRemoteHumanDriver() const
{
	if (Seats.IsEmpty() || Seats[0].Phase != EBCSeatPhase::Seated || !IsValid(Seats[0].Occupant))
	{
		return false;
	}
	const APlayerController* Player = Cast<APlayerController>(Seats[0].Occupant->GetController());
	return Player && !Player->IsLocalController();
}

bool ABCVehicle::HasOccupants() const
{
	return Seats.ContainsByPredicate([](const FBCSeatState& Seat) { return Seat.Occupant != nullptr; });
}

bool ABCVehicle::WantsPhysicsWhileParked() const
{
	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	if (!Service)
	{
		return true;
	}
	const FVector Here = GetActorLocation();
	if (!Service->IsPlayerWithin(Here, UBCVehicleSettings::Get().FreezeDistance))
	{
		return false;
	}
	if (Mode == EBCVehicleMode::Frozen)
	{
		// Never let go of a car whose road has not streamed in: it would fall out of the world.
		if (!bSettled || Service->IsThreatened(*this))
		{
			return HasGround();
		}
		return false;
	}
	// Once awake for two seconds at least: a car that passes in a bend would switch it on and off.
	return RestTimer < 3.f || ModeTimer < 2.f || Service->IsThreatened(*this);
}

bool ABCVehicle::HasFloor() const
{
	// Something solid is not enough: the net under the town is solid too, and a car let go there falls through the street first.
	FVector Floor;
	return BCGroundRescue::IsSolid(GetWorld(), GetActorLocation(), 120.0, 400.0, this, &Floor) && IsStreet(GetWorld(), GetActorLocation(), Floor);
}

bool ABCVehicle::HasGround() const
{
	if (!HasFloor())
	{
		return false;
	}
	// The land is there everywhere. A car driven by the computer far from everybody makes do with it, or it would never arrive.
	return (HasOccupants() && !HasPlayer()) || BCGroundRescue::IsLoaded(GetWorld(), GetActorLocation());
}

bool ABCVehicle::HasPlayer() const
{
	return Seats.ContainsByPredicate([](const FBCSeatState& Seat) { return Seat.Occupant && Seat.Occupant->IsPlayerControlled(); });
}

void ABCVehicle::RaiseOntoGround()
{
	FVector Place;
	FQuat Turn;
	if (!HasStood())
	{
		StandOnWheels();
		return;
	}
	if (GetActorUpVector().Z < 0.8 || !FindRest(Place, Turn))
	{
		return;
	}
	// The road can come later than the car and lie a few centimetres over the land on which it was put. Let go inside the road it would jump.
	// Whatever came to rest by itself may lean on something: that one is only lifted, never let down.
	const double Off = Place.Z - GetActorLocation().Z;
	if (bPlaced ? FMath::Abs(Off) > 4.0 : Off > 4.0 && HasWheelsInGround())
	{
		UE_LOG(LogBCVehicles, Log, TEXT("The ground under %s has changed since it was put there: %.0f cm."), *Look.Model.ToString(), Off);
		StandOnWheels();
	}
}

bool ABCVehicle::HasWheelsInGround() const
{
	// On its belly over a hump the wheels hang in the air, and it stays as it lies. Inside a road that came later two of them at least are under it.
	const FBCVehicleSpec& Spec = GetSpec();
	int32 Under = 0;
	for (int32 i = 0; i < FMath::Min(Spec.NumWheels(), 4); ++i)
	{
		const float Radius = Spec.Radius(i) * (((Condition.Flat >> i) & 1) != 0 ? 0.82f : 1.f);
		const FVector Sole = GetActorTransform().TransformPosition(FVector(Spec.Wheels[i])) - FVector(0.0, 0.0, Radius);
		FVector Ground;
		Under += FindWheelFloor(GetWorld(), Sole, 70.0, 0.0, this, Ground) && Ground.Z > Sole.Z + 4.0 ? 1 : 0;
	}
	return Under >= 2;
}

bool ABCVehicle::IsStoodOn() const
{
	const FBCVehicleSpec& Spec = GetSpec();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCVehicleStoodOn), false, this);
	TArray<AActor*> Aboard;
	GetAttachedActors(Aboard, true, true);
	Query.AddIgnoredActors(Aboard);
	const FVector Half = Spec.Chassis.GetExtent();
	const FVector Middle(Spec.Chassis.GetCenter().X, Spec.Chassis.GetCenter().Y, Spec.Cabin.Max.Z * 0.5 + 50.0);
	return GetWorld()->OverlapAnyTestByObjectType(GetActorTransform().TransformPosition(Middle), GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(FVector(Half.X, Half.Y, Spec.Cabin.Max.Z * 0.5 + 50.0)), Query);
}

bool ABCVehicle::FindRest(FVector& OutPlace, FQuat& OutTurn) const
{
	const FBCVehicleSpec& Spec = GetSpec();
	const FVector Here = GetActorLocation();
	const int32 Count = FMath::Min(Spec.NumWheels(), 4);
	FVector Floor;
	if (Count < 2)
	{
		return false;
	}
	// Close by first, or the roof of a shed would be the ground. A car that has never stood is looked after further up and down: it must not fall even half a metre.
	if (!FindWheelFloor(GetWorld(), Here, 60.0, 100.0, this, Floor)
		&& (HasStood() || !(FindWheelFloor(GetWorld(), Here, 60.0, 400.0, this, Floor) || FindWheelFloor(GetWorld(), Here, 150.0, 400.0, this, Floor)) || !IsStreet(GetWorld(), Here, Floor)))
	{
		return false;
	}
	const FQuat Level = FRotator(0.0, GetActorRotation().Yaw, 0.0).Quaternion();
	FVector Stand[4];
	FVector Middle = FVector::ZeroVector;
	FVector LocalMiddle = FVector::ZeroVector;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Flat(Spec.Wheels[i].X, Spec.Wheels[i].Y, 0.0);
		Stand[i] = FVector(Here.X, Here.Y, Floor.Z) + Level.RotateVector(Flat);
		// Kerbs and slopes count, walls and holes do not.
		const double Most = 20.0 + 0.15 * FMath::Abs(Flat.X);
		FVector Ground;
		if (FindWheelFloor(GetWorld(), Stand[i], Most, Most, this, Ground))
		{
			Stand[i].Z = Ground.Z;
		}
		// The springs are made so that at rest the hub is where it is in the model. That is not always one radius above the origin, and never with a flat tyre (FlatRadius).
		const float Radius = Spec.Radius(i) * (((Condition.Flat >> i) & 1) != 0 ? 0.82f : 1.f);
		Stand[i].Z += Radius - Spec.Wheels[i].Z;
		Middle += Stand[i] / Count;
		LocalMiddle += Flat / Count;
	}
	const FVector Ahead = Count == 4 ? Stand[0] + Stand[1] - Stand[2] - Stand[3] : Stand[0] - Stand[1];
	const FVector Aside = Count == 4 ? Stand[1] + Stand[3] - Stand[0] - Stand[2] : Level.GetAxisY();
	OutTurn = FRotationMatrix::MakeFromXY(Ahead, Aside).ToQuat();
	OutPlace = FVector(Here.X, Here.Y, (Middle - OutTurn.RotateVector(LocalMiddle)).Z);
	return true;
}

bool ABCVehicle::StandOnWheels()
{
	FVector Place;
	FQuat Turn;
	// One that lies on its side stays so. One that has never stood was only given a slanting place.
	if ((HasStood() && GetActorUpVector().Z < 0.8) || !FindRest(Place, Turn))
	{
		return false;
	}
	// A correction under the eyes of somebody glides.
	const bool bGlides = bErrorShown || HasStood();
	const FTransform Before = VisualRoot->GetComponentTransform();
	SetActorLocationAndRotation(Place, Turn, false, nullptr, ETeleportType::TeleportPhysics);
	if (bGlides)
	{
		HideJump(Before);
	}
	StoodAt = GetActorLocation();
	bPlaced = true;
	// Guests see it where it stands, also when it goes to sleep at once.
	WakeNet();
	FillMove(NetState);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
	return true;
}

void ABCVehicle::WatchStart()
{
	if (CVarCarsWatch.GetValueOnGameThread() == 0 || WatchedFrom < 0.0 || !HasAuthority())
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Here = GetActorLocation();
	FVector Floor;
	if (FindWheelFloor(GetWorld(), Here, 60.0, 300.0, this, Floor))
	{
		const double Height = Here.Z - Floor.Z;
		WatchedHeight = WatchedFrom > 0.0 ? FVector2D(FMath::Min(WatchedHeight.X, Height), FMath::Max(WatchedHeight.Y, Height)) : FVector2D(Height, Height);
		WatchedFrom = WatchedFrom > 0.0 ? WatchedFrom : Now;
	}
	if (WatchedFrom > 0.0 && Now - WatchedFrom > 2.0)
	{
		// Over the ground under its middle, so a driven one may show the crown of the road or a kerb.
		const double Went = WatchedHeight.Y - WatchedHeight.X;
		const FString Words = FString::Printf(TEXT("CARS WATCH %s: %s, %s, went up and down by %.1f cm in two seconds, %.1f to %.1f over the ground"), Went > 3.0 ? TEXT("NO") : TEXT("yes"),
			*Look.Model.ToString(), HasOccupants() ? TEXT("driven") : TEXT("empty"), Went, WatchedHeight.X, WatchedHeight.Y);
		if (Went > 3.0)
		{
			UE_LOG(LogBCVehicles, Warning, TEXT("%s"), *Words);
		}
		else
		{
			UE_LOG(LogBCVehicles, Display, TEXT("%s"), *Words);
		}
		WatchedFrom = -1.0;
	}
}

void ABCVehicle::MindTheGap(float DeltaSeconds, FBCDriveInput& Input, bool bComputer)
{
	const FVector Here = GetActorLocation();
	const FVector Velocity = GetVelocity();
	const double Speed = Velocity.Size2D();
	const float Way = GetForwardSpeed() < -100.f || (Speed < 100.0 && Input.Throttle < 0.f) ? -1.f : 1.f;
	GapTimer -= DeltaSeconds;
	if (GapTimer <= 0.f)
	{
		GapTimer = bComputer ? 0.5f : 0.25f;
		bGap = BCGroundRescue::FindGap(GetWorld(), Here, Speed > 100.0 ? Velocity : GetActorForwardVector() * Way, this, bComputer, GapAt);
	}
	GapFor = bGap ? GapFor + DeltaSeconds : 0.f;
	if (!bGap)
	{
		return;
	}
	if (bComputer && Speed < 150.0)
	{
		// Waits, however long. Without this the driver would back out and try again.
		Input.Throttle = 0.f;
		Input.Brake = 1.f;
		return;
	}
	// What a gentle stop of 4 m/s2 allows, ending eight metres before the gap. When the piece does not come, it goes on at a walk.
	const double Free = FMath::Max(0.0, FVector::Dist2D(GapAt, Here) - 800.0);
	const double Allowed = FMath::Max(FMath::Sqrt(2.0 * 400.0 * Free), GapFor > 12.f && !bComputer ? 300.0 : 0.0);
	const float Room = static_cast<float>(FMath::Clamp((Allowed - Speed) / 300.0, 0.0, 1.0));
	if (Input.Throttle * Way > 0.f)
	{
		Input.Throttle *= Room;
	}
	Input.Brake = FMath::Max(Input.Brake, static_cast<float>(FMath::Clamp((Speed - Allowed) / 400.0, 0.0, 0.7)));
}

void ABCVehicle::RightItself(float DeltaSeconds)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const bool bOver = !Spec.bBike && !IsWrecked() && GetActorUpVector().Z < 0.5 && GetVelocity().SizeSquared() < FMath::Square(150.0);
	OverFor = bOver ? OverFor + DeltaSeconds : 0.f;
	if (OverFor < 1.2f)
	{
		return;
	}
	OverFor = 0.f;
	const FVector Middle = GetActorTransform().TransformPosition(Spec.Chassis.GetCenter());
	FVector Floor;
	if (!BCGroundRescue::IsSolid(GetWorld(), Middle, 100.0, 400.0, this, &Floor))
	{
		return;
	}
	FVector Ahead = GetActorForwardVector().GetSafeNormal2D();
	if (Ahead.IsNearlyZero())
	{
		Ahead = -GetActorUpVector().GetSafeNormal2D();
	}
	const FTransform Before = VisualRoot->GetComponentTransform();
	SetActorLocationAndRotation(Floor - Ahead * Spec.Chassis.GetCenter().X + FVector(0.0, 0.0, 15.0), Ahead.ToOrientationQuat(), false, nullptr, ETeleportType::TeleportPhysics);
	Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
	Hull->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	bCrashValid = false;
	// What one sees rolls over in a third of a second.
	HideJump(Before);
}

void ABCVehicle::PushAside(const FVector& Velocity)
{
	if (!HasAuthority() || HasOccupants())
	{
		return;
	}
	ShoveUntil = GetWorld()->GetTimeSeconds() + 1.5;
	UpdateMode();
	if (Mode == EBCVehicleMode::Simulate)
	{
		Hull->SetPhysicsLinearVelocity(Velocity);
	}
}

void ABCVehicle::SetUnseen(bool bUnseen)
{
	if (HasAuthority() && (bUnseen || bWaitsUnseen))
	{
		for (const FBCSeatState& Seat : Seats)
		{
			if (IsValid(Seat.Occupant) && !Seat.Occupant->IsPlayerControlled() && Seat.Occupant->IsHidden() != bUnseen)
			{
				Seat.Occupant->SetActorHiddenInGame(bUnseen);
			}
		}
	}
	if (bUnseen == bWaitsUnseen)
	{
		return;
	}
	bWaitsUnseen = bUnseen;
	SetActorEnableCollision(!bUnseen);
	if (HasAuthority())
	{
		SetActorHiddenInGame(bUnseen);
	}
}

void ABCVehicle::UpdateMode()
{
	const double Now = GetWorld()->GetTimeSeconds();
	ModeTimer += GetWorld()->GetDeltaSeconds();
	EBCVehicleMode Want = EBCVehicleMode::Simulate;

	if (HasAuthority() && Mode == EBCVehicleMode::Frozen && !HasStood() && HasGround())
	{
		// New, or put somewhere else: at once as it stands at rest. It used to fall the last hand's breadth and rock on its springs. Where that cannot be, physics lets it down.
		bSettled = StandOnWheels();
	}
	if (HasAuthority() && Mode == EBCVehicleMode::Frozen)
	{
		// No ground yet: then it is not there yet either, instead of hanging in the air. Also not for the feet, and not the driver of the computer in it.
		SetUnseen(!HasStood() && !HasPlayer() && !HasGround());
		const double Seconds = GetWorld()->GetTimeSeconds();
		if (Seconds > RestCheckAt && HasStood())
		{
			RestCheckAt = Seconds + FMath::FRandRange(0.8, 1.2);
			const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
			if (Service && Service->IsPlayerWithin(GetActorLocation(), 20000.f) && HasGround() && !IsStoodOn())
			{
				// The road came after the car. Set right while it sleeps, or it jumps when somebody touches it.
				RaiseOntoGround();
			}
		}
	}
	else
	{
		// The server hides it, and a guest must not walk into it either.
		SetUnseen(!HasAuthority() && IsHidden());
	}
	if (HasAuthority())
	{
		if (HasRemoteHumanDriver())
		{
			const bool bHeard = bMovesThisEpoch && Now - LastMoveTime < UBCVehicleSettings::Get().DriverTimeout;
			Want = bHeard ? EBCVehicleMode::Follow : EBCVehicleMode::Simulate;
			if (!bHeard && Mode == EBCVehicleMode::Follow)
			{
				// The line went quiet: carry on from the last known place. The new epoch makes the driver take over from there.
				bMovesThisEpoch = false;
				NetState.Epoch++;
				MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
			}
		}
		else if (!HasOccupants() && Now >= ShoveUntil && !WantsPhysicsWhileParked())
		{
			Want = EBCVehicleMode::Frozen;
		}
	}
	else if (!IsLocallyDriven())
	{
		// A car without a human driver that our own car is about to hit gets real physics here for a moment, so that it gives way at once.
		const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
		const APawn* Driver = GetOccupant(0);
		const bool bHumanDriver = Driver && Driver->IsPlayerControlled();
		const bool bShove = !bHumanDriver && Service && (Service->IsThreatened(*this) || Now < ShoveUntil) && !(Mode == EBCVehicleMode::Simulate && ModeTimer > 3.f);
		Want = bShove ? EBCVehicleMode::Simulate : EBCVehicleMode::Follow;
	}

	// Somebody may already sit in a car whose road has not streamed in, on the server or on the machine of the driver.
	bool bWait = false;
	if (Want == EBCVehicleMode::Simulate && Mode != EBCVehicleMode::Simulate)
	{
		const bool bStands = Mode == EBCVehicleMode::Frozen || (!HasAuthority() && FollowVelocity.SizeSquared() < 2500.0);
		// Also a guest's car that this computer takes over because the line went quiet.
		bWait = bStands ? !HasGround() : !BCGroundRescue::IsLoaded(GetWorld(), GetActorLocation());
	}
	GroundWait = bWait ? GroundWait + GetWorld()->GetDeltaSeconds() : 0.f;
	// Only a player is not kept for ever, and only where the land itself is there. Nobody else is ever let go before the ground.
	if (bWait && (GroundWait < 6.f || !HasPlayer() || !HasFloor()))
	{
		Want = HasAuthority() ? EBCVehicleMode::Frozen : Mode;
	}

	if (Want != Mode)
	{
		SetMode(Want);
		if (Want == EBCVehicleMode::Simulate && !HasAuthority() && IsLocallyDriven())
		{
			LocalEpoch = NetState.Epoch;
			bEpochKnown = true;
			SnapTo(NetState, true);
		}
	}
	else if (Mode == EBCVehicleMode::Simulate && !HasAuthority() && IsLocallyDriven() && !bEpochKnown)
	{
		// We were shoving this car and are now its driver.
		LocalEpoch = NetState.Epoch;
		bEpochKnown = true;
		SnapTo(NetState, true);
	}
	if (!IsLocallyDriven())
	{
		bEpochKnown = false;
	}
}

void ABCVehicle::SetMode(EBCVehicleMode NewMode)
{
	if (NewMode == Mode)
	{
		return;
	}
	if (Mode == EBCVehicleMode::Frozen && NewMode == EBCVehicleMode::Simulate && HasAuthority())
	{
		RaiseOntoGround();
	}
	const FVector Velocity = GetVelocity();
	const FVector Spin = Mode == EBCVehicleMode::Simulate ? Hull->GetPhysicsAngularVelocityInRadians() : FollowSpin;
	Mode = NewMode;
	ModeTimer = 0.f;
	bCrashValid = false;

	if (NewMode == EBCVehicleMode::Simulate)
	{
		bPlaced = false;
		Hull->SetSimulatePhysics(true);
		Movement->SetSimulated(true);
		Hull->SetPhysicsLinearVelocity(Velocity);
		Hull->SetPhysicsAngularVelocityInRadians(Spin);
	}
	else
	{
		if (NewMode == EBCVehicleMode::Frozen)
		{
			StoodAt = GetActorLocation();
		}
		Movement->SetSimulated(false);
		Hull->SetSimulatePhysics(false);
		FollowVelocity = NewMode == EBCVehicleMode::Follow ? Velocity : FVector::ZeroVector;
		FollowSpin = NewMode == EBCVehicleMode::Follow ? Spin : FVector::ZeroVector;
		Track.Reset();
		bClockSet = false;
		if (NewMode == EBCVehicleMode::Follow && NetState.Time != 0)
		{
			PushSample(NetState);
		}
	}
	ShellLow->ComponentVelocity = Velocity;
	ShellCabin->ComponentVelocity = Velocity;
}

void ABCVehicle::HideJump(const FTransform& Before)
{
	const FTransform Relative = Before.GetRelativeTransform(GetActorTransform());
	if (Relative.GetLocation().SizeSquared() > FMath::Square(400.0))
	{
		return;
	}
	ErrorOffset = Relative.GetLocation();
	ErrorRotation = Relative.GetRotation();
	bErrorShown = true;
	VisualRoot->SetRelativeLocationAndRotation(ErrorOffset, ErrorRotation);
}

void ABCVehicle::SnapTo(const FBCVehicleMove& Move, bool bSmooth)
{
	const FTransform Before = VisualRoot->GetComponentTransform();
	SetActorLocationAndRotation(FVector(Move.Location), Move.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
	FollowVelocity = FVector(Move.Velocity);
	FollowSpin = Move.GetSpin();
	if (Mode == EBCVehicleMode::Simulate)
	{
		Hull->SetPhysicsLinearVelocity(FollowVelocity);
		Hull->SetPhysicsAngularVelocityInRadians(FollowSpin);
	}
	bCrashValid = false;
	if (bSmooth)
	{
		HideJump(Before);
	}
}

void ABCVehicle::TickSimulate(float DeltaSeconds)
{
	const FBCVehicleSpec& Spec = GetSpec();
	const double Now = GetWorld()->GetTimeSeconds();
	const APawn* Driver = GetOccupant(0);
	const bool bLocal = IsLocallyDriven();

	FBCDriveInput Input;
	// Nobody at the wheel: a standing car is braked, a rolling one runs on until it finds something.
	Input.bHandbrake = FMath::Abs(GetForwardSpeed()) < 250.f;
	Input.Brake = Input.bHandbrake ? 0.f : 0.12f;
	if (bLocal)
	{
		Input = DriverInput;
		MindTheGap(DeltaSeconds, Input, false);
	}
	else if (HasAuthority() && Driver && GetSeatPhase(0) == EBCSeatPhase::Seated)
	{
		if (HasRemoteHumanDriver())
		{
			// Waiting for the driver's machine: roll on, wheels straight.
			Input.bHandbrake = false;
			Input.Brake = Now - LastMoveTime > 3.0 ? 0.5f : 0.f;
		}
		else if (Now - ComputerInputTime < 1.0)
		{
			Input = ComputerInput;
			MindTheGap(DeltaSeconds, Input, true);
		}
	}
	else if (!HasAuthority() && NetState.Throttle != 0)
	{
		Input.bHandbrake = false;
		Input.Throttle = NetState.Throttle / 100.f;
		Input.Steer = NetState.Steer / 100.f;
	}
	const IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Driver);
	if (Fighter && Fighter->GetCondition() != EBCCondition::Able && GetSeatPhase(0) == EBCSeatPhase::Seated)
	{
		// Slumped over the wheel.
		Input = FBCDriveInput();
		Input.Throttle = Fighter->GetCondition() == EBCCondition::Dead ? 0.2f : 0.f;
		Input.Steer = 0.12f;
	}
	else if (bLocal)
	{
		RightItself(DeltaSeconds);
	}

	const bool bEngine = Condition.Has(BCVehicleFlag::Engine) && !IsWrecked() && Condition.Fuel > 0;
	const bool bBoost = Condition.Has(BCVehicleFlag::Boosted);
	const float Hot = Condition.Heat / 255.f;
	float Power = bEngine ? 0.35f + 0.65f * Condition.Engine / 255.f : 0.f;
	Power *= Hot > 0.85f ? FMath::GetMappedRangeValueClamped(FVector2f(0.85f, 1.f), FVector2f(1.f, 0.45f), Hot) : 1.f;
	Power *= FMath::Square(StyleMod(Driver, TEXT("vehicleSpeed"))) * (bBoost ? static_cast<float>(BoostFactors.X) : 1.f);
	if (!bEngine)
	{
		// Without an engine a negative throttle is only the brake pedal.
		Input.Brake = FMath::Max(Input.Brake, -Input.Throttle);
		Input.Throttle = 0.f;
	}
	Movement->SetGripFactors(StyleMod(Driver, TEXT("vehicleGrip")) * (bBoost ? static_cast<float>(BoostFactors.Y) : 1.f) * IceGrip, WetnessNow);
	Movement->SetPower(Power);
	Movement->SetDrive(Input.Throttle, Input.Brake, Input.Steer, Input.bHandbrake, bLocal);
	Movement->TickRoad(DeltaSeconds);

	UChaosVehicleWheel* Front = Movement->Wheels.IsValidIndex(0) ? Movement->Wheels[0].Get() : nullptr;
	ShownSteer = Front ? FMath::Clamp(Front->GetSteerAngle() / FMath::Max(1.f, Spec.SteerDegrees), -1.f, 1.f) : Input.Steer;
	ShownThrottle = Input.Throttle;
	ShownRpm = bEngine ? FMath::Clamp(Movement->GetRpm() / Spec.MaxRpm, Spec.IdleRpm / Spec.MaxRpm, 1.f) : 0.f;
	ShownGear = Movement->GetCurrentGear();
	ShownSkid = Movement->GetSkid();
	ShownSurface = BCVehicles::SurfaceIndex(Movement->GetSurface());

	const FVector Velocity = GetVelocity();
	ShellLow->ComponentVelocity = Velocity;
	ShellCabin->ComponentVelocity = Velocity;

	if (!HasAuthority() && !bLocal)
	{
		// Shoved: hold on to our own version while it still moves, then return to the server's.
		if (Velocity.SizeSquared() > FMath::Square(40.0))
		{
			ShoveUntil = Now + 0.5;
		}
		return;
	}
	Publish(DeltaSeconds);
}

void ABCVehicle::FillMove(FBCVehicleMove& Out) const
{
	Out.Time = FMath::Max(1u, ClockMs());
	Out.Location = GetActorLocation();
	Out.SetRotation(GetActorQuat());
	Out.Velocity = GetVelocity();
	Out.SetSpin(Mode == EBCVehicleMode::Simulate ? Hull->GetPhysicsAngularVelocityInRadians() : FollowSpin);
	Out.Steer = BCToHundredths(ShownSteer);
	Out.Throttle = BCToHundredths(ShownThrottle);
	const FBCDriveInput& Input = IsLocallyDriven() ? DriverInput : ComputerInput;
	Out.Brake = HasOccupants() ? BCVehicles::ToByte(FMath::Max(Input.Brake, Input.bHandbrake ? 1.f : -Input.Throttle)) : 0;
	Out.Gear = static_cast<int8>(FMath::Clamp(ShownGear, -1, 8));
	Out.Rpm = BCVehicles::ToByte(ShownRpm);
	Out.Skid = BCVehicles::ToByte(ShownSkid);
	Out.Surface = ShownSurface;
	Out.Bits = Input.bHandbrake ? 1 : 0;
}

void ABCVehicle::Publish(float DeltaSeconds)
{
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const APawn* Driver = GetOccupant(0);
	const bool bDriven = Driver != nullptr;
	// Positions are interpolated with their speeds, so half the rate looks the same for a computer driver.
	const float Rate = !bDriven ? 12.f : Driver->IsPlayerControlled() ? Settings.MovesPerSecond : Settings.MovesPerSecond * 0.5f;
	PublishTimer += DeltaSeconds;
	if (PublishTimer < 1.f / FMath::Max(1.f, Rate))
	{
		return;
	}
	PublishTimer = 0.f;

	FBCVehicleMove Move;
	FillMove(Move);
	if (HasAuthority())
	{
		if (!bDriven && GetVelocity().SizeSquared() < 25.0)
		{
			Move.Bits |= 2;
			Move.Velocity = FVector_NetQuantize(ForceInitToZero);
			Move.SetSpin(FVector::ZeroVector);
			if (NetState.IsResting() && FVector::DistSquared(FVector(NetState.Location), FVector(Move.Location)) < 1.0)
			{
				return;
			}
		}
		Move.Epoch = NetState.Epoch;
		NetState = Move;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
	}
	else if (bEpochKnown)
	{
		Move.Epoch = LocalEpoch;
		if (UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld()))
		{
			User->ServerMove(this, Move);
		}
	}
}

void ABCVehicle::OnRep_NetState()
{
	if (HasAuthority() || !HasActorBegunPlay())
	{
		return;
	}
	if (Mode == EBCVehicleMode::Simulate && IsLocallyDriven())
	{
		if (bEpochKnown && NetState.Epoch != LocalEpoch)
		{
			// The server took the car over or put it right.
			LocalEpoch = NetState.Epoch;
			SnapTo(NetState, true);
		}
		return;
	}
	if (Mode == EBCVehicleMode::Follow)
	{
		PushSample(NetState);
	}
}

void ABCVehicle::PushSample(const FBCVehicleMove& Move)
{
	if (Track.Num() > 0)
	{
		const FBCVehicleMove& Last = Track.Last();
		if (Last.Epoch != Move.Epoch || ((Last.Bits ^ Move.Bits) & 4) != 0)
		{
			// Another machine's clock from here on. Keep one sample at the shown place so that the car glides over.
			Track.Reset();
			bClockSet = false;
		}
		else if (Move.Time <= Last.Time)
		{
			return;
		}
	}
	const double Target = Move.Time * 0.001 - GetWorld()->GetTimeSeconds();
	if (!bClockSet || FMath::Abs(Target - ClockOffset) > 0.5)
	{
		const FTransform Before = VisualRoot->GetComponentTransform();
		ClockOffset = Target;
		bClockSet = true;
		if (Track.IsEmpty() && Mode == EBCVehicleMode::Follow && FollowVelocity.SizeSquared() < 100.0)
		{
			SetActorLocationAndRotation(FVector(Move.Location), Move.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
			HideJump(Before);
		}
	}
	else
	{
		// Wi-Fi delivers in bunches. The worst of the last seconds counts, and is forgotten slowly.
		Unsteady = FMath::Max(ClockOffset - Target, Unsteady * 0.995);
		// Follows the quickest packets; the interpolation delay covers the slower ones.
		ClockOffset += (Target - ClockOffset) * (Target > ClockOffset ? 0.2 : 0.02);
	}
	if (Track.Num() >= MaxSamples)
	{
		Track.RemoveAt(0);
	}
	Track.Add(Move);
}

void ABCVehicle::TickFollow(float DeltaSeconds)
{
	ShellLow->ComponentVelocity = FollowVelocity;
	ShellCabin->ComponentVelocity = FollowVelocity;
	Hull->ComponentVelocity = FollowVelocity;
	if (Track.IsEmpty())
	{
		return;
	}

	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	// A host looks at the car as well and wants it smooth; a server without a screen wants it fresh.
	const double Least = GetNetMode() == NM_DedicatedServer ? 0.04 : HasAuthority() ? 0.07 : static_cast<double>(Settings.InterpolationDelay);
	// On an uneven line a little later, so that the next place is there in time: one interval between two moves and the unevenness. Slowly, or the car would seem to brake.
	const double Wanted = FMath::Clamp(Unsteady + 0.045, Least, Least + 0.1);
	ShownDelay = ShownDelay < Least ? Least : FMath::FInterpConstantTo(ShownDelay, Wanted, static_cast<double>(DeltaSeconds), 0.04);
	const double Delay = ShownDelay;
	const double Time = GetWorld()->GetTimeSeconds() + ClockOffset - Delay;
	int32 Next = INDEX_NONE;
	for (int32 i = 0; i < Track.Num(); ++i)
	{
		if (Track[i].Time * 0.001 > Time)
		{
			Next = i;
			break;
		}
	}

	FVector Location;
	FQuat Rotation;
	const FBCVehicleMove* Shown = nullptr;
	if (Next == INDEX_NONE)
	{
		// Nothing newer: carry on for a moment, then wait.
		const FBCVehicleMove& Last = Track.Last();
		const double Ahead = FMath::Clamp(Time - Last.Time * 0.001, 0.0, static_cast<double>(Settings.MaxExtrapolation));
		const FVector Velocity(Last.Velocity);
		Location = FVector(Last.Location) + Velocity * Ahead;
		const FVector Spin = Last.GetSpin();
		Rotation = (FQuat(Spin.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector), Spin.Size() * Ahead) * Last.GetRotation()).GetNormalized();
		FollowVelocity = Ahead >= Settings.MaxExtrapolation ? FVector::ZeroVector : Velocity;
		FollowSpin = Spin;
		Shown = &Last;
	}
	else if (Next == 0)
	{
		const FBCVehicleMove& First = Track[0];
		Location = FMath::VInterpTo(GetActorLocation(), FVector(First.Location), DeltaSeconds, 12.f);
		Rotation = FMath::QInterpTo(GetActorQuat(), First.GetRotation(), DeltaSeconds, 12.f);
		FollowVelocity = FVector(First.Velocity);
		FollowSpin = First.GetSpin();
		Shown = &First;
	}
	else
	{
		const FBCVehicleMove& A = Track[Next - 1];
		const FBCVehicleMove& B = Track[Next];
		const double Span = FMath::Max(0.001, (B.Time - A.Time) * 0.001);
		const double Alpha = FMath::Clamp((Time - A.Time * 0.001) / Span, 0.0, 1.0);
		Location = FMath::CubicInterp(FVector(A.Location), FVector(A.Velocity) * Span, FVector(B.Location), FVector(B.Velocity) * Span, Alpha);
		Rotation = FQuat::Slerp(A.GetRotation(), B.GetRotation(), Alpha);
		FollowVelocity = FMath::Lerp(FVector(A.Velocity), FVector(B.Velocity), Alpha);
		FollowSpin = FMath::Lerp(A.GetSpin(), B.GetSpin(), Alpha);
		Shown = &B;
		if (Next > 2)
		{
			Track.RemoveAt(0, Next - 2);
			Shown = &Track[2];
		}
	}

	// A plain move, not a teleport: the kinematic body then has the right speed when it hits something.
	SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::None);

	const float Smooth = FMath::Min(1.f, DeltaSeconds * 14.f);
	ShownSteer = FMath::Lerp(ShownSteer, Shown->Steer / 100.f, Smooth);
	ShownThrottle = FMath::Lerp(ShownThrottle, Shown->Throttle / 100.f, Smooth);
	ShownRpm = FMath::Lerp(ShownRpm, Shown->Rpm / 255.f, Smooth);
	ShownSkid = FMath::Lerp(ShownSkid, Shown->Skid / 255.f, Smooth);
	ShownGear = Shown->Gear;
	ShownSurface = Shown->Surface;
}

bool ABCVehicle::IsMoveAllowed(const FBCVehicleMove& Move, double Now, bool& bOutIgnore)
{
	bOutIgnore = false;
	const FVector From(NetState.Location);
	const FVector To(Move.Location);
	const FVector OldVelocity(NetState.Velocity);
	const FVector NewVelocity(Move.Velocity);
	if (To.ContainsNaN() || NewVelocity.ContainsNaN())
	{
		return false;
	}
	if (bMovesThisEpoch && Move.Time <= NetState.Time)
	{
		bOutIgnore = true;
		return false;
	}

	const FBCVehicleSpec& Spec = GetSpec();
	const APawn* Driver = GetOccupant(0);
	const float Boost = Condition.Has(BCVehicleFlag::Boosted) ? static_cast<float>(BoostFactors.X) : 1.f;
	// Downhill and with a push a car can beat its top speed, but not by much.
	const float MaxSpeed = Spec.TopSpeed * StyleMod(Driver, TEXT("vehicleSpeed")) * FMath::Max(1.f, Boost) * 1.3f + 500.f;
	const float Since = static_cast<float>(FMath::Clamp(Now - LastMoveTime, 0.0, 1.0));

	// Distance is paid from an allowance that fills with the server's own clock, so speeding up the clock of the client buys nothing.
	Allowance = FMath::Min(Allowance + MaxSpeed * Since, MaxSpeed * 0.6f + 300.f);
	const FVector Step = To - From;
	const float Distance = static_cast<float>(Step.Size2D());
	if (Distance > Allowance || FMath::Abs(Step.Z) > 4000.f * Since + 900.f || NewVelocity.Size2D() > MaxSpeed || FMath::Abs(NewVelocity.Z) > 6000.0)
	{
		return false;
	}

	// Speed has to come from the engine, a slope or a shove.
	const float Gain = static_cast<float>(NewVelocity.Size() - OldVelocity.Size());
	const float Seconds = FMath::Clamp(bMovesThisEpoch ? (Move.Time - NetState.Time) * 0.001f : Since, 0.01f, 0.5f);
	const bool bOdd = Gain > 1500.f * Seconds + 420.f;
	const bool bCoasting = !Condition.Has(BCVehicleFlag::Engine) && Gain > 160.f && Step.Z > -0.02 * Distance && OldVelocity.SizeSquared() > 90000.0;
	Strikes = bOdd || bCoasting ? Strikes + 1 : FMath::Max(0, Strikes - 1);
	if (Strikes > 6)
	{
		Strikes = 0;
		return false;
	}

	// Not through walls.
	if (Distance > 20.f)
	{
		const FVector Lift = FVector::UpVector * (Spec.Chassis.Max.Z + 15.0);
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCVehicleMove), false, this);
		if (GetWorld()->SweepSingleByObjectType(Hit, From + Lift, To + Lift, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(18.f), Params) && !Hit.bStartPenetrating)
		{
			return false;
		}
	}
	Allowance -= Distance;
	return true;
}

void ABCVehicle::ReceiveMove(const APawn* From, const FBCVehicleMove& Move)
{
	if (!HasAuthority() || !From || GetOccupant(0) != From || !HasRemoteHumanDriver() || !bModelReady)
	{
		return;
	}
	if (Move.Epoch != NetState.Epoch)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	bool bIgnore = false;
	if (!IsMoveAllowed(Move, Now, bIgnore))
	{
		if (!bIgnore)
		{
			UE_LOG(LogBCVehicles, Verbose, TEXT("%s: move refused"), *GetName());
			Correct();
		}
		return;
	}

	NetState = Move;
	NetState.Steer = FMath::Clamp<int8>(Move.Steer, -100, 100);
	NetState.Throttle = FMath::Clamp<int8>(Move.Throttle, -100, 100);
	NetState.Gear = FMath::Clamp<int8>(Move.Gear, -1, 8);
	NetState.Bits = static_cast<uint8>((Move.Bits & 1) | 4);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
	LastMoveTime = Now;
	bMovesThisEpoch = true;
	if (Mode == EBCVehicleMode::Follow)
	{
		PushSample(NetState);
	}
}

void ABCVehicle::Correct()
{
	NetState.Epoch++;
	NetState.Time = FMath::Max(1u, ClockMs());
	NetState.Bits = 0;
	const FVector Slowed = FVector(NetState.Velocity) * 0.5;
	NetState.Velocity = Slowed;
	NetState.SetSpin(FVector::ZeroVector);
	bMovesThisEpoch = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
	ForceNetUpdate();
	// The server drives on from the last good place until the driver has caught up.
	SetMode(EBCVehicleMode::Simulate);
	SnapTo(NetState, true);
}

void ABCVehicle::Impose(const FVector& Velocity)
{
	NetState.Epoch++;
	NetState.Time = FMath::Max(1u, ClockMs());
	NetState.Bits = 0;
	NetState.Velocity = Velocity;
	bMovesThisEpoch = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
	ForceNetUpdate();
	SetMode(EBCVehicleMode::Simulate);
	SnapTo(NetState, true);
}

void ABCVehicle::RecordHistory()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (History.Num() > 0)
	{
		const FHistory& Last = History[(HistoryHead + History.Num() - 1) % History.Num()];
		const bool bStill = Last.Pose.Equals(GetActorTransform(), 0.1);
		if (Now - Last.Time < 0.014 || (bStill && Now - Last.Time < 0.25))
		{
			return;
		}
	}
	FHistory Entry;
	Entry.Time = Now;
	Entry.Pose = GetActorTransform();
	if (History.Num() < HistorySize)
	{
		History.Add(Entry);
		HistoryHead = 0;
	}
	else
	{
		History[HistoryHead] = Entry;
		HistoryHead = (HistoryHead + 1) % HistorySize;
	}
}

FTransform ABCVehicle::GetTransformAt(double WorldSeconds) const
{
	const FHistory* After = nullptr;
	for (int32 i = History.Num() - 1; i >= 0; --i)
	{
		const FHistory& Entry = History[(HistoryHead + i) % History.Num()];
		if (Entry.Time <= WorldSeconds)
		{
			if (!After)
			{
				return Entry.Pose;
			}
			FTransform Out;
			Out.Blend(Entry.Pose, After->Pose, static_cast<float>((WorldSeconds - Entry.Time) / FMath::Max(0.0001, After->Time - Entry.Time)));
			return Out;
		}
		After = &Entry;
	}
	return After ? After->Pose : GetActorTransform();
}

void ABCVehicle::WakeNet()
{
	RestTimer = FMath::Min(RestTimer, 2.f);
	if (NetDormancy > DORM_Awake)
	{
		SetNetDormancy(DORM_Awake);
	}
}

void ABCVehicle::TickDormancy(float DeltaSeconds)
{
	const bool bNoise = Condition.Has(BCVehicleFlag::Engine | BCVehicleFlag::Horn | BCVehicleFlag::Siren | BCVehicleFlag::Burning | BCVehicleFlag::Cranking);
	const bool bBusySeat = Seats.ContainsByPredicate([](const FBCSeatState& Seat) { return Seat.Phase != EBCSeatPhase::Free; });
	const bool bMoving = Mode != EBCVehicleMode::Frozen && GetVelocity().SizeSquared() > 25.0;
	if (bBusySeat || bMoving)
	{
		RestTimer = 0.f;
		if (NetDormancy > DORM_Awake)
		{
			SetNetDormancy(DORM_Awake);
		}
		return;
	}
	RestTimer += DeltaSeconds;
	if (RestTimer > 2.5f && Mode == EBCVehicleMode::Simulate)
	{
		bSettled = true;
	}
	if (RestTimer > 5.f && !bNoise && NetDormancy == DORM_Awake)
	{
		// The last state is sent before the channel sleeps. Any change wakes it again.
		if (!NetState.IsResting())
		{
			FBCVehicleMove Rest;
			FillMove(Rest);
			Rest.Epoch = NetState.Epoch;
			Rest.Velocity = FVector_NetQuantize(ForceInitToZero);
			Rest.SetSpin(FVector::ZeroVector);
			Rest.Bits |= 2;
			NetState = Rest;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCVehicle, NetState, this);
		}
		SetNetDormancy(DORM_DormantAll);
	}
}
