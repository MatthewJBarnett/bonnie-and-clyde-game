#include "BCLawOfficerController.h"

#include "BCLawCustody.h"
#include "BCLawDirector.h"
#include "BCLawOfficer.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"

ABCLawOfficerController::ABCLawOfficerController()
{
	PrimaryActorTick.bCanEverTick = true;
	bWantsPlayerState = false;
	bSetControlRotationFromPawnOrientation = false;
	Flank = FMath::RandRange(-1, 1);
	FireIn = FMath::FRandRange(0.6f, 1.6f);
}

// ---- Legs

bool ABCLawOfficerController::AtGoal() const
{
	return !bHasGoal || !GetPawn() || FVector::Dist2D(GetPawn()->GetActorLocation(), Goal) < GoalRadius + 25.0;
}

void ABCLawOfficerController::Halt()
{
	if (bHasGoal)
	{
		bHasGoal = false;
		bDirect = false;
		StopMovement();
	}
}

void ABCLawOfficerController::GoTo(const FVector& Where, bool bRun, float Acceptance)
{
	ACharacter* Body = Cast<ACharacter>(GetPawn());
	const ABCLawOfficer* Me = Cast<ABCLawOfficer>(Body);
	if (!Me)
	{
		return;
	}
	Body->GetCharacterMovement()->MaxWalkSpeed = bRun ? BCLawTables::GetAgency(Me->Agency).RunSpeed * 100.f : 170.f;
	if (bHasGoal && RepathIn > 0.f && FVector::DistSquared2D(Where, Goal) < FMath::Square(120.0))
	{
		return;
	}
	Goal = Where;
	GoalRadius = Acceptance;
	bHasGoal = true;
	RepathIn = 0.6f;
	const EPathFollowingRequestResult::Type Result = MoveToLocation(Where, Acceptance, false, true, true, true, nullptr, true);
	bDirect = Result == EPathFollowingRequestResult::Failed;
}

void ABCLawOfficerController::Shout(ABCLawOfficer& Me, const TArray<FString>& Lines, float Gap)
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time - LastShout > Gap && Lines.Num() > 0)
	{
		LastShout = Time + FMath::FRandRange(0.0, 2.0);
		Me.Say(Lines[FMath::RandHelper(Lines.Num())]);
	}
}

// ---- Head

void ABCLawOfficerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ABCLawOfficer* Me = Cast<ABCLawOfficer>(GetPawn());
	if (!Law)
	{
		Law = GetWorld()->GetSubsystem<UBCLawSubsystem>();
	}
	if (!Me || !Law || !Law->IsReady() || !Me->IsUp())
	{
		return;
	}
	RepathIn -= DeltaSeconds;
	WanderIn -= DeltaSeconds;
	Me->Stun = FMath::Max(0.f, Me->Stun - DeltaSeconds);
	FBCLawUnit* Unit = Law->Director().FindUnit(Me->UnitId);
	if (!Unit)
	{
		return;
	}
	const FBCAgencySpec& Spec = BCLawTables::GetAgency(Me->Agency);
	FBCOutlaw* Target = Law->IsSuppressed() ? nullptr : Law->TargetFor(Me->GetActorLocation(), Unit->Region, !Unit->IsLocal(), true);

	if (Me->GetCar())
	{
		// The driver drives. The others lean out and fire.
		Halt();
		Me->SetPose(EBCOfficerPose::Easy);
		if (Target && Target->bLethal && Target->bSeen && Me->SeatIndex != 0)
		{
			Me->SetPose(EBCOfficerPose::Aiming);
			SetControlRotation((Target->Pawn->GetActorLocation() - Me->GetActorLocation()).Rotation());
			Gunfire(*Me, *Target, DeltaSeconds);
		}
		return;
	}

	if (bHasGoal && bDirect)
	{
		const FVector To = Goal - Me->GetActorLocation();
		if (To.Size2D() > GoalRadius)
		{
			Me->AddMovementInput(To.GetSafeNormal2D());
		}
		else
		{
			bHasGoal = false;
		}
	}
	if (bHasGoal && AtGoal())
	{
		bHasGoal = false;
	}

	if (Me->Pose == EBCOfficerPose::HandsUp)
	{
		Halt();
		return;
	}
	if (!Me->bBroke && !Me->bWithdrawn && Spec.Nerve > 0.f && Me->Health < Me->MaxHealth * Spec.Nerve)
	{
		Me->bBroke = true;
		if (FMath::FRand() < 0.55f && (!Target || Target->Shown < 4.f))
		{
			Shout(*Me, { TEXT("Don't shoot! I got a family!"), TEXT("I'm done! Take the car!"), TEXT("It ain't worth it. I quit.") }, 0.f);
			Me->SetPose(EBCOfficerPose::HandsUp);
			Halt();
			return;
		}
		Me->bWithdrawn = true;
	}
	if (Me->Stun > 0.f)
	{
		Halt();
		return;
	}
	if (Me->bWithdrawn)
	{
		Me->SetPose(EBCOfficerPose::Fleeing);
		Me->UnCrouch();
		if (!bHasGoal)
		{
			const FVector From = Target ? Target->Pawn->GetActorLocation() : Me->GetActorLocation() - Me->GetActorForwardVector() * 100.0;
			const FVector Away = (Me->GetActorLocation() - From).GetSafeNormal2D().RotateAngleAxis(FMath::FRandRange(-30.0, 30.0), FVector::UpVector);
			GoTo(Me->GetActorLocation() + Away * 3000.0, true, 200.f);
			SetControlRotation(Away.Rotation());
		}
		return;
	}
	if (bLurking)
	{
		Halt();
		Me->Crouch();
		Me->SetPose(EBCOfficerPose::Alert);
		return;
	}
	if (bBoarding)
	{
		Board(*Me, *Unit);
		return;
	}
	if (!Target || Unit->State == EBCUnitState::Leave)
	{
		OffDuty(*Me, *Unit, DeltaSeconds);
		return;
	}
	if (!Target->bSeen)
	{
		if (Unit->State == EBCUnitState::Hold || Unit->State == EBCUnitState::Stakeout)
		{
			OffDuty(*Me, *Unit, DeltaSeconds);
		}
		else
		{
			Search(*Me, *Target, DeltaSeconds);
		}
		return;
	}
	bCheckedLast = false;
	const FBCLawBody Body = UBCLawSubsystem::BodyOf(*Target);
	if (Body.bDown || Target->bGaveUp || !Target->bLethal)
	{
		Arrest(*Me, *Target, DeltaSeconds);
	}
	else
	{
		Fight(*Me, *Unit, *Target, DeltaSeconds);
	}
}

void ABCLawOfficerController::OffDuty(ABCLawOfficer& Me, FBCLawUnit& Unit, float DeltaSeconds)
{
	Me.SetPose(Unit.State == EBCUnitState::Hold ? EBCOfficerPose::Alert : EBCOfficerPose::Easy);
	Me.UnCrouch();
	if (Unit.State == EBCUnitState::Leave)
	{
		// Left without a car: they walk off, each his own way.
		if (LeaveDirection.IsNearlyZero())
		{
			LeaveDirection = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
		}
		if (!bHasGoal)
		{
			GoTo(Me.GetActorLocation() + LeaveDirection * 2500.0, false, 150.f);
		}
		SetControlRotation(LeaveDirection.Rotation());
		return;
	}
	const int32 Place = FMath::Max(0, Unit.Men.IndexOfByPredicate([&Me](const TWeakObjectPtr<ABCLawOfficer>& Man) { return Man.Get() == &Me; }));
	const FRotator Post(0.0, Unit.PostYaw, 0.0);
	const FVector Side = FRotationMatrix(Post).GetUnitAxis(EAxis::Y);
	if (Unit.State == EBCUnitState::Investigate)
	{
		if (!bHasGoal && WanderIn <= 0.f)
		{
			WanderIn = FMath::FRandRange(3.f, 8.f);
			const FVector Step = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(300.0, 1800.0);
			GoTo(Unit.Post + Step, false, 80.f);
			SetControlRotation(Step.Rotation());
			Shout(Me, { TEXT("Anybody see which way they went?"), TEXT("Check round the back."), TEXT("You there, what happened here?") }, 12.f);
		}
		return;
	}
	const FVector Stand = Unit.Post + Side * ((Place - 0.5) * 160.0);
	if (Unit.State == EBCUnitState::Hold && FVector::Dist2D(Me.GetActorLocation(), Stand) > 120.0)
	{
		GoTo(Stand, false, 50.f);
	}
	else if (Unit.State == EBCUnitState::Hold)
	{
		Halt();
		SetControlRotation(Post);
	}
}

void ABCLawOfficerController::Search(ABCLawOfficer& Me, FBCOutlaw& Target, float DeltaSeconds)
{
	Me.SetPose(EBCOfficerPose::Alert);
	Me.UnCrouch();
	Shout(Me, { TEXT("Where in blazes did they go?"), TEXT("Spread out. They can't be far."), TEXT("Check them sheds."), TEXT("Work the ditch, both sides.") }, 14.f);
	if (bHasGoal)
	{
		SetControlRotation(FRotator(0.0, (Goal - Me.GetActorLocation()).Rotation().Yaw + FMath::Sin(GetWorld()->GetTimeSeconds() * 1.3) * 35.0, 0.0));
		return;
	}
	if (WanderIn > 0.f)
	{
		return;
	}
	WanderIn = FMath::FRandRange(0.6f, 2.2f);
	if (!bCheckedLast && FVector::Dist2D(Target.LastSeen, Me.GetActorLocation()) < 14000.0)
	{
		bCheckedLast = true;
		GoTo(Target.LastSeen + FVector(FMath::FRandRange(-300.0, 300.0), FMath::FRandRange(-300.0, 300.0), 0.0), true, 200.f);
		return;
	}
	const bool bNearZone = FVector::Dist2D(Target.ZoneCentre, Me.GetActorLocation()) < 7000.0;
	const FVector Middle = bNearZone ? Target.ZoneCentre : Me.GetActorLocation();
	const double Radius = FMath::Min(Target.ZoneRadius, 45.f) * 100.0 * FMath::Sqrt(FMath::FRand());
	const FVector Step = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * Radius;
	GoTo(FVector(Middle.X + Step.X, Middle.Y + Step.Y, Me.GetActorLocation().Z), FMath::FRand() < 0.35f, 150.f);
}

void ABCLawOfficerController::Board(ABCLawOfficer& Me, FBCLawUnit& Unit)
{
	AActor* Car = Unit.Car.Get();
	const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
	if (!Vehicle)
	{
		bBoarding = false;
		return;
	}
	Me.SetPose(EBCOfficerPose::Easy);
	Me.UnCrouch();
	// The driver's seat first, whoever gets there.
	int32 Seat = Vehicle->GetVehicleDriver() ? FMath::Max(1, Me.SeatIndex) : 0;
	TArray<APawn*> Occupants;
	Vehicle->GetVehicleOccupants(Occupants);
	const FVector Door = Car->GetActorLocation() + Car->GetActorRightVector() * (Seat % 2 == 0 ? -140.0 : 140.0);
	if (FVector::Dist2D(Me.GetActorLocation(), Door) > 150.0 && FVector::Dist2D(Me.GetActorLocation(), Car->GetActorLocation()) > 230.0)
	{
		GoTo(Door, true, 60.f);
		SetControlRotation((Door - Me.GetActorLocation()).GetSafeNormal2D().Rotation());
		return;
	}
	Halt();
	const int32 Seats = Vehicle->GetSeatCount();
	for (int32 Try = 0; Try < Seats && !Me.GetCar(); ++Try)
	{
		Me.EnterCar(Car, Seat);
		Seat = (Seat + 1) % FMath::Max(1, Seats);
	}
	if (Me.GetCar())
	{
		bBoarding = false;
		bTriedCar = false;
		if (Me.SeatIndex == 0 && !BCLawTables::GetAgency(Me.Agency).bPlainCar && Unit.State != EBCUnitState::Leave)
		{
			if (IBCLawVehicleInterface* Siren = BCLaw::Find<IBCLawVehicleInterface>(Car))
			{
				Siren->SetSiren(true);
			}
		}
	}
}

void ABCLawOfficerController::Arrest(ABCLawOfficer& Me, FBCOutlaw& Target, float DeltaSeconds)
{
	const APawn* Pawn = Target.Pawn.Get();
	const AActor* Car = UBCLawSubsystem::CarOf(Target);
	const FVector Velocity = Car ? Car->GetVelocity() : Pawn->GetVelocity();
	const double Metres = FVector::Dist(Me.GetActorLocation(), Pawn->GetActorLocation()) / 100.0;
	Me.UnCrouch();
	Me.SetPose(Metres < 22.0 && !Target.bGaveUp ? EBCOfficerPose::Aiming : EBCOfficerPose::Alert);
	SetControlRotation((Pawn->GetActorLocation() - Me.GetActorLocation()).Rotation());
	if (Target.bGaveUp)
	{
		Shout(Me, { TEXT("Easy now. Keep them up."), TEXT("Cuff 'em, nice and slow.") }, 7.f);
	}
	else
	{
		Shout(Me, { TEXT("Halt! Hold it right there!"), TEXT("Sheriff's office! Put your hands up!"), TEXT("Drop it! County law!"), TEXT("You're done running!") }, 7.f);
	}
	const double Reach = Car ? 2.6 : 1.75;
	if (Metres > Reach)
	{
		const double Lead = Car ? 0.0 : FMath::Clamp(Metres / 6.0, 0.0, 1.2);
		GoTo(Pawn->GetActorLocation() + Velocity * Lead, Metres > 5.0, static_cast<float>(Reach * 75.0));
	}
	else
	{
		Halt();
	}
	if (Metres < Reach + 0.5 && Velocity.Size2D() < 170.0)
	{
		Me.SetPose(EBCOfficerPose::Cuffing);
		Law->Custody().Touch(Target, Me, DeltaSeconds);
	}
}

bool ABCLawOfficerController::Gunfire(ABCLawOfficer& Me, FBCOutlaw& Target, float DeltaSeconds)
{
	const double Time = GetWorld()->GetTimeSeconds();
	const double* Seen = Me.Saw.Find(Target.Id);
	const bool bSees = Seen && Time - *Seen < 1.0;
	if (bSees)
	{
		if (Time - LastSaw > 4.0)
		{
			FirstSaw = Time;
		}
		LastSaw = Time;
	}
	const FBCGunSpec& Gun = BCLawTables::GetGun(Me.Weapon);
	const APawn* Pawn = Target.Pawn.Get();
	const FBCLawBody Body = UBCLawSubsystem::BodyOf(Target);
	const double Metres = FVector::Dist(Me.GetActorLocation(), Pawn->GetActorLocation()) / 100.0;
	FireIn -= DeltaSeconds;
	if (!bSees || Metres > Gun.Range || Body.bDown || Target.bGaveUp || Time < Target.SafeUntil)
	{
		BurstLeft = 0;
		return bSees;
	}
	if (FireIn > 0.f)
	{
		return true;
	}
	const AActor* Car = UBCLawSubsystem::CarOf(Target);
	const FVector Velocity = Car ? Car->GetVelocity() : Pawn->GetVelocity();
	const FVector Aim = Pawn->GetActorLocation() + FVector(0.0, 0.0, Car ? 20.0 : Body.bCrouching ? 0.0 : 25.0);
	if (BurstLeft <= 0)
	{
		// Only so many guns speak at one person at a time.
		Target.ShotTimes.RemoveAll([Time](double Shot) { return Time - Shot > 0.7; });
		if (Target.ShotTimes.Num() >= 2 + FMath::CeilToInt32(Target.Shown))
		{
			FireIn = 0.35f;
			return true;
		}
		// Nobody innocent, and none of ours, in the line of fire.
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawLane), true, &Me);
		if (Me.GetCar())
		{
			Query.AddIgnoredActor(Me.GetCar());
		}
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Me.GetMuzzle(), Aim, ECC_Visibility, Query))
		{
			const AActor* First = Hit.GetActor();
			const bool bIsTarget = First == Pawn || (Car && First == Car);
			const bool bLane = bIsTarget || FVector::Dist(Hit.ImpactPoint, Aim) < 240.0;
			const FBCOutlaw* Other = !bIsTarget ? Law->OutlawOf(First) : nullptr;
			const bool bPerson = First && !bIsTarget && Cast<APawn>(First) != nullptr && !(Other && Other->Shown >= 1.f);
			if (!bLane || bPerson)
			{
				++BlockedShots;
				FireIn = 0.3f;
				return true;
			}
		}
		BlockedShots = 0;
		BurstLeft = FMath::RandRange(Gun.BurstMin, Gun.BurstMax);
	}
	const float Moving = FMath::Min(1.6f, static_cast<float>(Velocity.Size() / 100.0) * 0.07f);
	const float Settling = 1.f + 1.7f * FMath::Exp(-static_cast<float>(Time - FirstSaw) / 2.2f);
	float Cone = BCLawTables::GetAgency(Me.Agency).AimCone * (1.f + Moving) * Settling;
	Cone *= Me.GetCar() ? 1.9f : 1.f;
	Cone *= Me.GetVelocity().Size2D() > 100.0 ? 1.6f : 1.f;
	Cone *= Target.bPlayer ? 1.f : 1.5f;
	Cone *= 2.f - FMath::Clamp(Body.Visibility, 0.3f, 1.f);
	Me.Shoot(Aim, Cone / Law->Difficulty());
	Target.ShotTimes.Add(Time);
	--BurstLeft;
	FireIn = BurstLeft > 0 ? Gun.Gap * FMath::FRandRange(0.85f, 1.25f) : FMath::FRandRange(Gun.RestMin, Gun.RestMax) * (Target.Shown >= 4.f ? 0.8f : 1.f);
	return true;
}

FVector ABCLawOfficerController::ChoosePosition(ABCLawOfficer& Me, FBCLawUnit& Unit, const FVector& Threat)
{
	const FBCGunSpec& Gun = BCLawTables::GetGun(Me.Weapon);
	const FVector Here = Me.GetActorLocation();
	if (const AActor* Car = Unit.Car.Get())
	{
		const double CarToThreat = FVector::Dist2D(Car->GetActorLocation(), Threat) / 100.0;
		const double ToCar = FVector::Dist2D(Car->GetActorLocation(), Here) / 100.0;
		if (!bTriedCar && CarToThreat > 7.0 && CarToThreat < Gun.Range && (Flank == 0 || ToCar < 9.0))
		{
			// Behind the engine block, shoulder to shoulder.
			bTriedCar = true;
			bBehindCar = true;
			const FVector Away = (Car->GetActorLocation() - Threat).GetSafeNormal2D();
			const FVector Across(-Away.Y, Away.X, 0.0);
			const double Facing = FMath::Abs(FVector::DotProduct(Away, Car->GetActorForwardVector()));
			const double Depth = FMath::Lerp(85.0, 225.0, Facing) + 75.0;
			const int32 Place = FMath::Max(0, Unit.Men.IndexOfByPredicate([&Me](const TWeakObjectPtr<ABCLawOfficer>& Man) { return Man.Get() == &Me; }));
			return Car->GetActorLocation() + Away * Depth + Across * ((Place - (Unit.Men.Num() - 1) * 0.5) * 135.0);
		}
	}
	bBehindCar = false;
	const double Metres = FVector::Dist2D(Here, Threat) / 100.0;
	const double Range = FMath::Clamp(Metres * 0.8, Gun.BestRange * 0.65, Gun.BestRange * 1.25);
	const FVector Out = (Here - Threat).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector).RotateAngleAxis(Flank * FMath::FRandRange(20.0, 46.0), FVector::UpVector);
	return Threat + Out * Range * 100.0;
}

void ABCLawOfficerController::Fight(ABCLawOfficer& Me, FBCLawUnit& Unit, FBCOutlaw& Target, float DeltaSeconds)
{
	const FVector Threat = Target.Pawn->GetActorLocation();
	const double Metres = FVector::Dist(Me.GetActorLocation(), Threat) / 100.0;
	const double Time = GetWorld()->GetTimeSeconds();
	Me.SetPose(EBCOfficerPose::Aiming);
	SetControlRotation((Threat - Me.GetActorLocation()).Rotation());
	Shout(Me, { TEXT("Throw down your guns!"), TEXT("Give it up! You're surrounded!"), TEXT("We aim to take you, standing or not!"), TEXT("Watch the left side!") }, 9.f);
	const bool bSees = Gunfire(Me, Target, DeltaSeconds);
	const FBCGunSpec& Gun = BCLawTables::GetGun(Me.Weapon);
	CoverFor -= DeltaSeconds;
	const bool bLost = !bSees && Time - LastSaw > 2.5;
	if (CoverFor <= 0.f || (bLost && CoverFor < 3.f) || BlockedShots > 2 || Metres > Gun.Range * 0.95)
	{
		BlockedShots = 0;
		CoverFor = FMath::FRandRange(5.f, 9.f);
		const FVector Place = bLost ? Threat + FVector(FMath::FRandRange(-600.0, 600.0), FMath::FRandRange(-600.0, 600.0), 0.0) : ChoosePosition(Me, Unit, Threat);
		RepathIn = 0.f;
		GoTo(Place, true, 50.f);
		Me.UnCrouch();
	}
	else if (!bHasGoal)
	{
		// Up to fire, down to reload.
		if (bBehindCar ? (FireIn > 0.55f || !bSees) : Flank == 0)
		{
			Me.Crouch();
		}
		else
		{
			Me.UnCrouch();
		}
	}
}
