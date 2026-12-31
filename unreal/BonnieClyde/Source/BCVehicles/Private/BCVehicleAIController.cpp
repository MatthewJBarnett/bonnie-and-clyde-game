#include "BCVehicleAIController.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "BCEventSubsystem.h"
#include "BCVehicle.h"
#include "BCVehicleSubsystem.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

ABCVehicleAIController::ABCVehicleAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.04f;
	bWantsPlayerState = false;
	bAttachToPawn = false;
	bSetControlRotationFromPawnOrientation = false;
}

ABCVehicle* ABCVehicleAIController::GetCar() const
{
	return Cast<ABCVehicle>(GetPawn());
}

void ABCVehicleAIController::OnUnPossess()
{
	bDriving = false;
	Super::OnUnPossess();
}

bool ABCVehicleAIController::DriveTo(const FVector& Destination, float InSpeed, bool bInAggressive)
{
	const ABCVehicle* Car = GetCar();
	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	if (!Car || !Service)
	{
		return false;
	}
	TArray<FVector> Route;
	const bool bNear = FVector::DistSquared2D(Destination, Car->GetActorLocation()) < FMath::Square(2800.0);
	if (bNear || !Service->FindRoute(Car->GetActorLocation(), Destination, Route))
	{
		Route = { Car->GetActorLocation() };
	}
	Route.Add(Destination);
	DriveAlong(Route, InSpeed, bInAggressive, false);
	return true;
}

void ABCVehicleAIController::DriveAlong(const TArray<FVector>& InPath, float InSpeed, bool bInAggressive, bool bInLoop)
{
	Target = nullptr;
	Speed = FMath::Clamp(InSpeed, 150.f, 4500.f);
	bAggressive = bInAggressive;
	bLoop = bInLoop;
	Source = InPath;
	SetPath(Source, bInLoop || bInAggressive ? 60.f : 185.f);
	bDriving = Path.Num() >= 2;
	Attempts = 0;
	StuckTimer = ReverseTimer = WaitTimer = 0.f;
}

void ABCVehicleAIController::Chase(AActor* InTarget, float InSpeed)
{
	if (InTarget && DriveTo(InTarget->GetActorLocation(), InSpeed, true))
	{
		Target = InTarget;
		PlanTimer = 1.3f;
	}
}

void ABCVehicleAIController::StopDriving(bool bArrived)
{
	ABCVehicle* Car = GetCar();
	if (Car)
	{
		Car->SetAIControls(0.f, 1.f, 0.f, true);
	}
	if (!bDriving)
	{
		return;
	}
	bDriving = false;
	Path.Reset();
	if (UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>())
	{
		FBCEvent Event;
		Event.Id = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Vehicle.Arrived"), false);
		Event.Target = Car;
		Event.Instigator = Car ? Car->GetOccupant(0) : nullptr;
		Event.Position = Car ? Car->GetActorLocation() : FVector::ZeroVector;
		Event.Amount = bArrived ? 1.f : 0.f;
		if (Event.Id.IsValid())
		{
			Events->Broadcast(Event);
		}
	}
}

void ABCVehicleAIController::SetPath(const TArray<FVector>& Points, float Lane)
{
	Path.Reset();
	Index = 0;
	TArray<FVector> Line;
	for (const FVector& Point : Points)
	{
		if (Line.IsEmpty() || FVector::DistSquared2D(Line.Last(), Point) > 2500.0)
		{
			Line.Add(Point);
		}
	}
	if (Line.Num() < 2)
	{
		return;
	}
	if (bLoop)
	{
		Line.Add(Line[0]);
	}

	// Into the right-hand lane, except where the drive starts and ends.
	TArray<FVector> Shifted;
	for (int32 i = 0; i < Line.Num(); ++i)
	{
		const FVector Along = (Line[FMath::Min(i + 1, Line.Num() - 1)] - Line[FMath::Max(i - 1, 0)]).GetSafeNormal2D();
		const bool bEnd = !bLoop && (i == 0 || i == Line.Num() - 1);
		Shifted.Add(Line[i] + FVector(-Along.Y, Along.X, 0.0) * (bEnd ? 0.f : Lane));
	}

	const ABCVehicle* Driven = Cast<ABCVehicle>(GetPawn());
	const float Grip = Driven ? FMath::Min(1.f, Driven->GetSpec().Grip) : 1.f;
	const float Slowing = Driven ? FMath::Min(330.f, Driven->GetSpec().Braking * 80.f) : 330.f;

	// A smooth curve through the points, one sample every five metres or so.
	TArray<FVector> Fine;
	for (int32 i = 0; i + 1 < Shifted.Num(); ++i)
	{
		const FVector P1 = Shifted[i];
		const FVector P2 = Shifted[i + 1];
		const FVector P0 = i > 0 ? Shifted[i - 1] : P1;
		const FVector P3 = i + 2 < Shifted.Num() ? Shifted[i + 2] : P2;
		const double Length = FVector::Dist(P1, P2);
		const int32 Steps = FMath::Clamp(FMath::RoundToInt32(Length / 500.0), 1, 200);
		// Long straights keep short tangents, or the curve would swing wide at their ends.
		const double Limit = FMath::Min(1.0, 1400.0 / FMath::Max(1.0, Length));
		const FVector T1 = ((P2 - P0) * 0.5).GetClampedToMaxSize(Length) * Limit;
		const FVector T2 = ((P3 - P1) * 0.5).GetClampedToMaxSize(Length) * Limit;
		for (int32 s = 0; s < Steps; ++s)
		{
			const double T = static_cast<double>(s) / Steps;
			Fine.Add(Limit < 0.999 ? FMath::Lerp(P1, P2, T) : FMath::CubicInterp(P1, T1, P2, T2, T));
		}
	}
	Fine.Add(Shifted.Last());

	for (int32 i = 0; i < Fine.Num(); ++i)
	{
		FPoint Point;
		Point.Location = Fine[i];
		Point.Step = i + 1 < Fine.Num() ? static_cast<float>(FVector::Dist(Fine[i], Fine[i + 1])) : 0.f;
		Point.Speed = 6000.f;
		if (i > 0 && i + 1 < Fine.Num())
		{
			const FVector In = (Fine[i] - Fine[i - 1]).GetSafeNormal2D();
			const FVector Out = (Fine[i + 1] - Fine[i]).GetSafeNormal2D();
			const double Turn = FMath::Acos(FMath::Clamp(FVector::DotProduct(In, Out), -1.0, 1.0));
			const double Span = FMath::Max(100.0, (FVector::Dist(Fine[i - 1], Fine[i]) + FVector::Dist(Fine[i], Fine[i + 1])) * 0.5);
			const double Curve = Turn / Span;
			if (Curve > 0.00002)
			{
				// What the tyres of the time hold sideways on a dirt road: a little over 0.4 g.
				Point.Speed = static_cast<float>(FMath::Sqrt((bAggressive ? 620.0 : 430.0) * Grip / Curve));
			}
		}
		Path.Add(Point);
	}
	// Backwards, so that braking begins in time.
	for (int32 i = Path.Num() - 2; i >= 0; --i)
	{
		Path[i].Speed = FMath::Min(Path[i].Speed, FMath::Sqrt(FMath::Square(Path[i + 1].Speed) + 2.f * Slowing * Path[i].Step));
	}
}

void ABCVehicleAIController::Advance(const FVector& Here)
{
	double Best = TNumericLimits<double>::Max();
	const int32 First = FMath::Max(0, Index - 2);
	const int32 Last = FMath::Min(Path.Num(), Index + 16);
	for (int32 i = First; i < Last; ++i)
	{
		const double Distance = FVector::DistSquared2D(Path[i].Location, Here);
		if (Distance < Best)
		{
			Best = Distance;
			Index = i;
		}
	}
}

const ABCVehicleAIController::FPoint& ABCVehicleAIController::Ahead(float Distance) const
{
	int32 i = Index;
	while (i < Path.Num() - 1 && Distance > 0.f)
	{
		Distance -= Path[i].Step;
		++i;
	}
	return Path[i];
}

void ABCVehicleAIController::Sense(const ABCVehicle& Car, float CarSpeed)
{
	Gap = 1.0e6f;
	GapSpeed = 0.f;
	bGapPerson = false;
	bGapParked = false;
	const FBCVehicleSpec& Spec = Car.GetSpec();
	const FTransform Pose = Car.GetActorTransform();
	const float Reach = 900.f + FMath::Abs(CarSpeed) * 1.9f;
	const FVector Centre = Pose.TransformPosition(FVector(Spec.Chassis.Max.X + Reach * 0.5, 0.0, 90.0));

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Vehicle);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCDriverSense), false, &Car);
	Params.AddIgnoredActor(Target.Get());
	TArray<FOverlapResult> Found;
	GetWorld()->OverlapMultiByObjectType(Found, Centre, Pose.GetRotation(), Objects, FCollisionShape::MakeBox(FVector(Reach * 0.5, 420.0, 130.0)), Params);

	// The path bends; compare with where the road goes, not with the nose of the car.
	const FVector RoadAt = Ahead(Reach * 0.5f).Location;
	const double Bend = Pose.InverseTransformPosition(RoadAt).Y / FMath::Max(1.0, FMath::Square(Reach * 0.5));
	bool bLeftFree = true;
	bool bRightFree = true;
	double BlockY = 0.0;
	for (const FOverlapResult& Result : Found)
	{
		const AActor* Other = Result.GetActor();
		if (!Other || Other == &Car || Other->GetAttachParentActor() != nullptr)
		{
			continue;
		}
		const FVector Local = Pose.InverseTransformPosition(Other->GetActorLocation());
		if (Local.X < 0.0)
		{
			continue;
		}
		const ABCVehicle* OtherCar = Cast<ABCVehicle>(Other);
		const float HalfWidth = OtherCar ? static_cast<float>(OtherCar->GetSpec().Chassis.Max.Y) : 45.f;
		const float HalfLength = OtherCar ? static_cast<float>(OtherCar->GetSpec().Chassis.Max.X) : 45.f;
		const double Side = Local.Y - Bend * FMath::Square(Local.X);
		const float Free = static_cast<float>(Local.X - Spec.Chassis.Max.X) - HalfLength;
		const double Wide = Spec.Chassis.Max.Y + HalfWidth + 25.0;
		const float Along = static_cast<float>(FVector::DotProduct(Other->GetVelocity(), Pose.GetUnitAxis(EAxis::X)));
		if (FMath::Abs(Side - 320.0) < Wide)
		{
			bRightFree = false;
		}
		if (FMath::Abs(Side + 320.0) < Wide)
		{
			bLeftFree = false;
		}
		if (FMath::Abs(Side) > Wide)
		{
			continue;
		}
		const bool bPerson = Cast<APawn>(Other) != nullptr && !OtherCar;
		if (bPerson && bAggressive)
		{
			continue;
		}
		if (OtherCar && Along < -200.f && FMath::Abs(Side) > Wide * 0.6)
		{
			// Coming the other way in its own lane.
			continue;
		}
		if (Free < Gap)
		{
			Gap = FMath::Max(0.f, Free);
			GapSpeed = FMath::Max(0.f, Along);
			bGapPerson = bPerson;
			bGapParked = !bPerson && FMath::Abs(Along) < 60.f && (!OtherCar || !OtherCar->GetOccupant(0) || OtherCar->IsWrecked());
			BlockY = Side;
		}
	}

	// Round something that stands still, on the side with room.
	if (Gap < Reach && GapSpeed < 150.f && (bGapParked || bAggressive || WaitTimer > (bGapPerson ? 5.f : 2.5f)))
	{
		const bool bGoLeft = bLeftFree && (!bRightFree || BlockY > 0.0);
		ShiftWanted = bGoLeft ? -320.f : bRightFree ? 320.f : ShiftWanted;
		PassTimer = 1.6f;
	}
	else if (PassTimer <= 0.f)
	{
		ShiftWanted = 0.f;
	}
}

void ABCVehicleAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ABCVehicle* Car = GetCar();
	if (!Car || !Car->HasAuthority())
	{
		return;
	}
	if (HornOff > 0.f)
	{
		HornOff -= DeltaSeconds;
		if (HornOff <= 0.f)
		{
			Car->SetHorn(false);
		}
	}
	if (!bDriving)
	{
		return;
	}
	// Pulled from the wheel in one step, the seat is never empty: a player who sits there now drives alone.
	const APawn* Hand = Car->GetOccupant(0);
	if (!Hand || Hand->IsPlayerControlled() || !Car->IsVehicleDriveable())
	{
		StopDriving(false);
		return;
	}
	if (!Car->GetCondition().Has(BCVehicleFlag::Engine))
	{
		Car->SetEngineOn(true);
		Car->SetAIControls(0.f, 1.f, 0.f, true);
		return;
	}

	if (AActor* Prey = Target.Get())
	{
		PlanTimer -= DeltaSeconds;
		if (PlanTimer <= 0.f)
		{
			// A new route is no new start: whoever is stuck stays stuck until they have backed out.
			const float KeepSpeed = Speed;
			const float KeepStuck = StuckTimer;
			const float KeepReverse = ReverseTimer;
			const float KeepWait = WaitTimer;
			const int32 KeepAttempts = Attempts;
			Chase(Prey, KeepSpeed);
			StuckTimer = KeepStuck;
			ReverseTimer = KeepReverse;
			WaitTimer = KeepWait;
			Attempts = KeepAttempts;
		}
	}
	if (Path.Num() < 2)
	{
		StopDriving(false);
		return;
	}

	const FBCVehicleSpec& Spec = Car->GetSpec();
	const FTransform Pose = Car->GetActorTransform();
	const FVector Here = Pose.GetLocation();
	const float Forward = Car->GetForwardSpeed();
	const float Pace = FMath::Abs(Forward);
	Advance(Here);

	const FVector End = Path.Last().Location;
	const float ToEnd = static_cast<float>(FVector::Dist2D(End, Here));
	if (bLoop)
	{
		if (Index >= Path.Num() - 3)
		{
			Index = 0;
		}
	}
	else if (!Target.IsValid() && (ToEnd < 350.f + Pace * 0.15f || (Index >= Path.Num() - 2 && ToEnd < 1400.f && Pose.InverseTransformPosition(End).X < 0.0)))
	{
		StopDriving(true);
		return;
	}

	PassTimer = FMath::Max(0.f, PassTimer - DeltaSeconds);
	SenseTimer -= DeltaSeconds;
	if (SenseTimer <= 0.f)
	{
		SenseTimer = 0.12f;
		Sense(*Car, Forward);
	}

	// Pure pursuit: aim at a point ahead, further away at speed.
	const float Look = FMath::Clamp(420.f + Pace * 0.62f, 500.f, 2400.f);
	const FVector Aim = Ahead(Look).Location;
	const FVector Next = Ahead(Look + 600.f).Location;
	const FVector Along = (Next - Aim).GetSafeNormal2D();
	Shift = FMath::FInterpConstantTo(Shift, ShiftWanted, DeltaSeconds, 240.f);
	const FVector Local = Pose.InverseTransformPosition(Aim + FVector(-Along.Y, Along.X, 0.0) * Shift);
	const float Angle = static_cast<float>(FMath::Atan2(Local.Y, Local.X));
	const float Wanted = FMath::Atan(2.f * Spec.Wheelbase() * FMath::Sin(FMath::Clamp(Angle, -1.5f, 1.5f)) / FMath::Max(300.f, static_cast<float>(Local.Size2D())));

	// The wheel turns less at speed (see the steering curve of the movement component).
	const float Mph = Pace * 0.02237f;
	const float Share = Mph < 12.f ? FMath::Lerp(1.f, 0.8f, Mph / 12.f) : Mph < 25.f ? FMath::Lerp(0.8f, 0.48f, (Mph - 12.f) / 13.f) : Mph < 40.f ? FMath::Lerp(0.48f, 0.3f, (Mph - 25.f) / 15.f) : 0.27f;
	const float Steer = FMath::Clamp(Wanted / (FMath::DegreesToRadians(Spec.SteerDegrees) * Share), -1.f, 1.f);

	const float Wet = Car->GetWetness();
	float Goal = FMath::Min3(Speed, Spec.TopSpeed * 0.96f, Path[FMath::Min(Index + 1, Path.Num() - 1)].Speed * (1.f - 0.25f * Wet));
	if (!bLoop && !Target.IsValid())
	{
		Goal = FMath::Min(Goal, FMath::Sqrt(2.f * 280.f * FMath::Max(0.f, ToEnd - 200.f)) + 130.f);
	}
	if (FMath::Abs(Angle) > 1.6f)
	{
		Goal = FMath::Min(Goal, 480.f);
	}
	bool bHold = false;
	if (Gap < 1.0e5f && FMath::Abs(Shift) < 200.f)
	{
		const float Safe = 240.f + (bAggressive ? 0.25f : 0.6f) * Pace;
		const float Limit = Gap < Safe ? FMath::Max(0.f, GapSpeed - (Safe - Gap) * 0.7f) : FMath::Sqrt(FMath::Square(GapSpeed) + 2.f * FMath::Min(380.f, Spec.Braking * 90.f) * (Gap - Safe));
		if (Limit < Goal)
		{
			Goal = Limit;
			bHold = Goal < 90.f;
		}
	}
	WaitTimer = bHold ? WaitTimer + DeltaSeconds : FMath::Max(0.f, WaitTimer - DeltaSeconds * 2.f);
	HornTimer -= DeltaSeconds;
	if (bHold && WaitTimer > 2.5f && HornTimer <= 0.f)
	{
		HornTimer = FMath::FRandRange(3.f, 8.f);
		HornOff = 0.4f;
		Car->SetHorn(true);
	}

	if (ReverseTimer > 0.f)
	{
		ReverseTimer -= DeltaSeconds;
		Car->SetAIControls(-0.65f, 0.f, ReverseSteer, false);
		return;
	}
	const float Error = Goal - Forward;
	if (bHold && Pace < 60.f)
	{
		Car->SetAIControls(0.f, 1.f, Steer, false);
	}
	else if (Error > 0.f)
	{
		Car->SetAIControls(FMath::Clamp(0.2f + Error * 0.0022f, 0.f, bAggressive ? 1.f : 0.78f), 0.f, Steer, false);
	}
	else
	{
		Car->SetAIControls(0.f, Error < -110.f ? FMath::Clamp(-Error * 0.0014f, 0.f, 1.f) : 0.f, Steer, false);
	}

	// Against something: back out on the opposite lock and try again.
	if (Goal > 200.f && Pace < 70.f && !bHold)
	{
		StuckTimer += DeltaSeconds;
		if (StuckTimer > 1.8f)
		{
			StuckTimer = 0.f;
			ReverseTimer = FMath::FRandRange(1.1f, 1.9f);
			ReverseSteer = FMath::Abs(Angle) > 0.1f ? -FMath::Sign(Angle) : FMath::RandBool() ? 1.f : -1.f;
			if (++Attempts > 9)
			{
				StopDriving(false);
			}
		}
	}
	else if (Pace > 300.f)
	{
		StuckTimer = 0.f;
		Attempts = 0;
	}
}
