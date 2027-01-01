#include "BCPartnerController.h"

#include "BCCharacter.h"
#include "BCEventSubsystem.h"
#include "BCSight.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

ABCPartnerController::ABCPartnerController()
{
	PrimaryActorTick.bCanEverTick = true;
	bWantsPlayerState = false;
	bSetControlRotationFromPawnOrientation = false;
}

void ABCPartnerController::BeginPlay()
{
	Super::BeginPlay();
	const FGameplayTag Combat = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Combat"), false);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && Combat.IsValid())
	{
		FightHandle = Events->Listen(Combat, FBCEventDelegate::FDelegate::CreateUObject(this, &ABCPartnerController::OnFight));
	}
}

void ABCPartnerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const FGameplayTag Combat = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Combat"), false);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && Combat.IsValid() && FightHandle.IsValid())
	{
		Events->StopListening(Combat, FightHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void ABCPartnerController::SetLeader(APawn* NewLeader)
{
	Leader = NewLeader;
	Order = EBCPartnerOrder::Follow;
}

void ABCPartnerController::GiveOrder(EBCPartnerOrder NewOrder, const FVector& Place)
{
	Order = NewOrder;
	OrderPlace = Place;
	if (ABCCharacter* Me = Cast<ABCCharacter>(GetPawn()))
	{
		Me->SetWantsCover(false);
		if (NewOrder == EBCPartnerOrder::Wait)
		{
			OrderPlace = Me->GetActorLocation();
		}
	}
}

ABCCharacter* ABCPartnerController::GetLeaderCharacter() const
{
	return Cast<ABCCharacter>(Leader.Get());
}

void ABCPartnerController::OnFight(const FBCEvent& Event)
{
	// Whoever hurts one of us, and whoever our leader fights.
	const ABCCharacter* Victim = Cast<ABCCharacter>(Event.Target);
	const ABCCharacter* Attacker = Cast<ABCCharacter>(Event.Instigator);
	// Words, a drawn gun or a raised one are not a fight yet: an officer who says "hands up" is not shot by the partner.
	const FName What = Event.Id.GetTagName();
	const bool bBlow = What == TEXT("BC.Event.Combat.Damage") || What == TEXT("BC.Event.Combat.NearMiss") || What == TEXT("BC.Event.Combat.Grappled") || What == TEXT("BC.Event.Combat.Down") || What == TEXT("BC.Event.Combat.KnockedOut");
	const bool bOursHurt = bBlow && Victim && Victim->IsPlayerSide();
	const bool bOursAttacks = Attacker && Attacker->IsPlayerSide();
	if (bOursHurt && Event.Instigator && !bOursAttacks && Cast<APawn>(Event.Instigator))
	{
		Enemy = Event.Instigator;
		EnemyTime = 18.f;
	}
	else if (const IBCAIPerson* Shooter = Cast<IBCAIPerson>(Event.Instigator); Shooter && !bOursHurt && What == TEXT("BC.Event.Combat.Shot"))
	{
		// Shot at and missed counts as well.
		const ABCCharacter* Aimed = Cast<ABCCharacter>(Shooter->GetEnemyActor());
		if (Aimed && Aimed->IsPlayerSide() && EnemyTime < 6.f)
		{
			Enemy = Event.Instigator;
			EnemyTime = 10.f;
		}
	}
	else if (bOursAttacks && !bOursHurt && Order == EBCPartnerOrder::Fight && IBCCombatantInterface::Get(Event.Target))
	{
		Enemy = Event.Target;
		EnemyTime = 12.f;
	}
}

void ABCPartnerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	ABCCharacter* Me = Cast<ABCCharacter>(GetPawn());
	if (!Me)
	{
		return;
	}
	EnemyTime = FMath::Max(0.f, EnemyTime - DeltaTime);
	PathTimer -= DeltaTime;
	ThinkTimer -= DeltaTime;
	if (ThinkTimer <= 0.f)
	{
		ThinkTimer = 0.15f;
		Think();
	}

	if (bSteering && Me->CanAct())
	{
		const FVector To = Destination - Me->GetActorLocation();
		if (To.SizeSquared2D() < FMath::Square(StopDistance))
		{
			Halt();
			return;
		}
		// Corner after corner; without a path, straight on.
		while (Path.IsValidIndex(PathIndex) && FVector::DistSquaredXY(Path[PathIndex], Me->GetActorLocation()) < FMath::Square(55.0))
		{
			++PathIndex;
		}
		const FVector Next = Path.IsValidIndex(PathIndex) ? Path[PathIndex] : Destination;
		// The last steps at a walk, unless the leader is running: somebody who runs up and stops dead every time is a dog.
		const ABCCharacter* Boss = GetLeaderCharacter();
		const bool bHurry = Me->GetBCMovement()->bWantsSprint || !Boss || Boss->GetVelocity().SizeSquared2D() > FMath::Square(200.0);
		const float Pace = bHurry ? 1.f : FMath::GetMappedRangeValueClamped(FVector2f(130.f, 420.f), FVector2f(0.4f, 1.f), static_cast<float>(To.Size2D()));
		Me->AddMovementInput((Next - Me->GetActorLocation()).GetSafeNormal2D(), Pace);
		// Not getting anywhere: over it, or round it.
		const float Moved = static_cast<float>(FVector::DistXY(Me->GetActorLocation(), LastSpot));
		LastSpot = Me->GetActorLocation();
		StuckTime = Moved < 40.f * Pace * DeltaTime ? StuckTime + DeltaTime : FMath::Max(0.f, StuckTime - DeltaTime * 2.f);
		if (StuckTime > 0.5f)
		{
			HopTimer -= DeltaTime;
			// Over what can be climbed at once; a jump on the spot only when nothing else has helped, and never onto a car.
			if (HopTimer <= 0.f && !bNoHops && (Me->GetBCMovement()->CanTraverse() || StuckTime > 2.2f))
			{
				HopTimer = 0.6f;
				Me->TraverseOrJump();
			}
			if (StuckTime > 1.2f)
			{
				Me->AddMovementInput(Me->GetActorRightVector(), FMath::Sin(static_cast<float>(GetWorld()->GetTimeSeconds()) * 1.7f) > 0.f ? 1.f : -1.f);
			}
			TrappedTime += DeltaTime;
			if (StuckTime > 3.f)
			{
				StuckTime = 0.f;
				PathTimer = 0.f;
			}
		}
	}
}

void ABCPartnerController::Think()
{
	ABCCharacter* Me = Cast<ABCCharacter>(GetPawn());
	if (!Me || Me->GetCondition() != EBCCondition::Able || Me->IsHeldForGround())
	{
		Halt();
		return;
	}
	ABCCharacter* Boss = GetLeaderCharacter();
	if (!Boss)
	{
		Halt();
		HandleEnemy(*Me);
		return;
	}

	bNoHops = false;
	if (HandleFriendDown(*Me) || HandleCar(*Me))
	{
		return;
	}
	const bool bFighting = HandleEnemy(*Me);

	// As quiet as the leader
	UBCCharacterMovement* Movement = Me->GetBCMovement();
	if (!Movement->IsBCMode(EBCMoveMode::Cover))
	{
		// Without cover nobody stands upright before a gun.
		const bool bUnderFire = bFighting && !bSteering && Boss->GetVelocity().SizeSquared2D() < FMath::Square(250.0) && Enemy.IsValid() && FVector::DistSquared(Enemy->GetActorLocation(), Me->GetActorLocation()) > FMath::Square(500.0);
		Movement->bWantsToCrouch = bUnderFire || (Boss->bIsCrouched && !bFighting);
	}

	const float Distance = static_cast<float>(FVector::Distance(Me->GetActorLocation(), Boss->GetActorLocation()));
	switch (Order)
	{
	case EBCPartnerOrder::Wait:
	case EBCPartnerOrder::GoTo:
		if (FVector::DistSquaredXY(Me->GetActorLocation(), OrderPlace) > FMath::Square(180.0))
		{
			GoTo(OrderPlace, 100.f);
			SetPace(static_cast<float>(FVector::DistXY(Me->GetActorLocation(), OrderPlace)));
		}
		else
		{
			Halt();
		}
		break;
	case EBCPartnerOrder::TakeCover:
		Halt();
		if (!Me->IsInCover() && Movement->CanTakeCover())
		{
			Me->SetWantsCover(true);
		}
		break;
	default:
	{
		if (MakeRoom(*Me, *Boss))
		{
			break;
		}
		// Whoever runs from the police is not left alone by a partner who stays and shoots.
		const bool bLeaves = Distance > 500.f && Boss->GetVelocity().SizeSquared2D() > FMath::Square(250.0);
		if (bFighting && !bLeaves && Distance < 1800.f)
		{
			Halt();
			if (!Me->IsInCover() && Movement->CanTakeCover())
			{
				Me->SetWantsCover(true);
			}
			break;
		}
		// Left far behind and out of everybody's sight: be there already.
		TrappedTime = Distance < 500.f ? 0.f : TrappedTime;
		LostTime = (Distance > 7000.f || TrappedTime > 5.f) && !Boss->GetSeat().Vehicle ? LostTime + 0.15f : 0.f;
		if (LostTime > 6.f)
		{
			// Neither the going nor the coming before the eyes of any player.
			FVector Behind = Boss->GetActorLocation() - Boss->GetActorForwardVector() * 1200.0;
			FNavLocation Ground;
			const UNavigationSystemV1* Ways = UNavigationSystemV1::GetCurrent(GetWorld());
			// On the ground, and not inside a house or a wall.
			const bool bGround = Ways && Ways->ProjectPointToNavigation(Behind, Ground, FVector(250.0, 250.0, 300.0));
			Behind = bGround ? Ground.Location + FVector(0.0, 0.0, 95.0) : Behind;
			const FVector Hips(0.0, 0.0, 92.0);
			BCSight::FAsk Ask;
			Ask.Ignore = Me;
			Ask.Around = 500.0;
			if (!BCSight::IsSeen(GetWorld(), Me->GetActorLocation() - Hips, Ask) && !BCSight::IsSeen(GetWorld(), Behind - Hips, Ask))
			{
				LostTime = TrappedTime = 0.f;
				Me->TeleportCharacter(Behind, Boss->GetActorRotation());
				break;
			}
		}
		if (Distance > (bSteering ? 260.f : 380.f))
		{
			Me->SetWantsCover(false);
			GoTo(PlaceBeside(*Me, *Boss), 90.f);
			SetPace(Distance);
		}
		else
		{
			Halt();
			// Not with the back to the person they are with, but no soldier either: after a moment, and only then.
			StandTime = Boss->GetVelocity().SizeSquared2D() < 100.0 && Me->GetVelocity().SizeSquared2D() < 100.0 ? StandTime + 0.15f : 0.f;
			if (StandTime > TurnAfter && !bFighting)
			{
				StandTime = 0.f;
				TurnAfter = FMath::FRandRange(5.f, 14.f);
				const FVector ToBoss = (Boss->GetActorLocation() - Me->GetActorLocation()).GetSafeNormal2D();
				const bool bAtWall = !IsFree(Me->GetActorLocation(), Me->GetActorLocation() + Me->GetActorForwardVector() * 140.0);
				if (bAtWall)
				{
					// Nobody looks at a wall from a hand's breadth.
					Me->TurnTowards(Boss->GetActorLocation());
				}
				else if (FVector::DotProduct(ToBoss, Me->GetActorForwardVector()) < -0.1)
				{
					// Half to them, half to what they look at
					Me->TurnTowards(Me->GetActorLocation() + (ToBoss + Boss->GetActorForwardVector() * 0.8) * 300.0);
				}
			}
		}
		break;
	}
	}
}

bool ABCPartnerController::IsFree(const FVector& From, const FVector& To) const
{
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCPartnerWay), false, GetPawn());
	Query.AddIgnoredActor(Leader.Get());
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Query);
}

FVector ABCPartnerController::PlaceBeside(const ABCCharacter& Me, const ABCCharacter& Boss) const
{
	const FVector From = Boss.GetActorLocation();
	// The camera hangs behind the right shoulder: on the left nobody stands before it, not even in a room.
	const FVector Behind = Boss.GetActorForwardVector() * -90.0;
	const FVector Side = Boss.GetActorRightVector() * 230.0;
	for (const FVector& Way : { Behind - Side, Behind + Side })
	{
		if (IsFree(From, From + Way * 1.15))
		{
			return From + Way;
		}
	}
	return From - Boss.GetActorForwardVector() * 240.0;
}

int32 ABCPartnerController::ChooseSeat(const ABCCharacter& Me, const IBCVehicleInterface& Car) const
{
	int32 Best = INDEX_NONE;
	double BestCost = TNumericLimits<double>::Max();
	for (int32 Seat = 1; Seat < Car.GetNumSeats(); ++Seat)
	{
		const EBCSeatRole Role = Car.GetSeatRole(Seat);
		if (Car.GetSeatPhase(Seat) != EBCSeatPhase::Free || Role == EBCSeatRole::Driver || Role == EBCSeatRole::RunningBoard)
		{
			continue;
		}
		const double Cost = FVector::Dist2D(Car.GetDoorTransform(Seat).GetLocation(), Me.GetActorLocation()) - (Seat == 1 ? 400.0 : 0.0) + (Role == EBCSeatRole::Cargo ? 600.0 : 0.0);
		if (Cost < BestCost)
		{
			BestCost = Cost;
			Best = Seat;
		}
	}
	return Best;
}

void ABCPartnerController::StepTo(const FVector& Place)
{
	Destination = Place;
	StopDistance = 40.f;
	bSteering = true;
	Path.Reset();
	PathIndex = 1;
}

bool ABCPartnerController::MakeRoom(const ABCCharacter& Me, const ABCCharacter& Boss)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < RoomUntil && bSteering)
	{
		return true;
	}
	const FVector Between = Me.GetActorLocation() - Boss.GetActorLocation();
	const double Distance = Between.Size2D();
	if (Me.IsInCover() || FMath::Abs(Between.Z) > 150.0 || Distance > 2500.0)
	{
		return false;
	}
	const FVector Away = Distance > 5.0 ? Between.GetSafeNormal2D() : -Boss.GetActorRightVector();
	const FVector Going = Boss.GetVelocity().GetSafeNormal2D();
	FVector Eye;
	FVector Aim;
	Boss.GetAimRay(Eye, Aim);
	const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(&Boss);
	const bool bBeforeGun = Arms && Arms->IsAimingWeapon() && FVector::DotProduct(Aim.GetSafeNormal2D(), Away) > FMath::Clamp(1.0 - 60.0 / FMath::Max(Distance, 100.0), 0.75, 0.995);
	const bool bInTheWay = Boss.GetVelocity().SizeSquared2D() > FMath::Square(80.0) && Distance < 300.0 && FVector::DotProduct(Going, Away) > 0.75;
	// The heels of somebody who walks ahead are no reason to stop.
	const bool bOneBody = Distance < 140.0 && Boss.GetVelocity().SizeSquared2D() < FMath::Square(80.0);
	if (!bBeforeGun && !bInTheWay && !bOneBody)
	{
		return false;
	}
	const FVector Line = bBeforeGun ? Aim.GetSafeNormal2D() : bInTheWay ? Going : Away;
	const FVector Across(-Line.Y, Line.X, 0.0);
	const double Side = FVector::DotProduct(Away, Across) >= 0.0 ? 1.0 : -1.0;
	const FVector Here = Me.GetActorLocation();
	const TArray<FVector, TInlineAllocator<3>> Ways = bBeforeGun || bInTheWay ? TArray<FVector, TInlineAllocator<3>>{ Across * Side * 190.0, Across * Side * -260.0, Line * 260.0 }
		: TArray<FVector, TInlineAllocator<3>>{ Away * (240.0 - Distance), Across * 200.0, Across * -200.0 };
	for (const FVector& Way : Ways)
	{
		if (IsFree(Here, Here + Way * 1.25))
		{
			StepTo(Here + Way);
			RoomUntil = Now + 1.4;
			return true;
		}
	}
	// A narrow place: the crew can walk through each other (ABCCharacter::LetFriendsPass).
	return false;
}

void ABCPartnerController::SetPace(float Distance)
{
	if (ABCCharacter* Me = Cast<ABCCharacter>(GetPawn()))
	{
		UBCCharacterMovement* Movement = Me->GetBCMovement();
		Movement->bWantsAim = false;
		const ABCCharacter* Boss = GetLeaderCharacter();
		Movement->bWantsSprint = Distance > 900.f || (Boss && Boss->IsSprintingNow() && Distance > 300.f);
	}
}

void ABCPartnerController::GoTo(const FVector& Place, float StopAt)
{
	Destination = Place;
	StopDistance = StopAt;
	bSteering = true;
	if (PathTimer <= 0.f)
	{
		PathTimer = 0.6f;
		Path.Reset();
		PathIndex = 1;
		// The path is walked with ordinary movement input, so that sprinting, cover and climbing work as they do for a player.
		const UNavigationPath* Found = GetPawn() ? UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), GetPawn()->GetActorLocation(), Place, GetPawn()) : nullptr;
		if (Found && Found->IsValid())
		{
			Path = Found->PathPoints;
		}
	}
}

void ABCPartnerController::Halt()
{
	if (bSteering)
	{
		bSteering = false;
		Path.Reset();
	}
	StuckTime = 0.f;
	if (ABCCharacter* Me = Cast<ABCCharacter>(GetPawn()))
	{
		Me->GetBCMovement()->bWantsSprint = false;
	}
}

bool ABCPartnerController::HandleFriendDown(ABCCharacter& Me)
{
	if (Patient.IsValid() && !Patient->IsDowned())
	{
		Patient.Reset();
	}
	if (!Patient.IsValid())
	{
		double Best = FMath::Square(6000.0);
		for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
		{
			const double Distance = FVector::DistSquared(It->GetActorLocation(), Me.GetActorLocation());
			if (*It != &Me && It->IsPlayerSide() && It->IsDowned() && !It->GetSeat().Vehicle && Distance < Best)
			{
				Best = Distance;
				Patient = *It;
			}
		}
	}
	if (!Patient.IsValid())
	{
		return false;
	}
	Me.SetWantsCover(false);
	if (FVector::DistSquared(Patient->GetActorLocation(), Me.GetActorLocation()) < FMath::Square(170.0))
	{
		Halt();
		if (Patient->GetReviveFraction() <= 0.f)
		{
			Patient->SetRevivedBy(&Me, true);
		}
	}
	else
	{
		GoTo(Patient->GetActorLocation(), 90.f);
		Me.GetBCMovement()->bWantsSprint = true;
	}
	return true;
}

bool ABCPartnerController::HandleCar(ABCCharacter& Me)
{
	const ABCCharacter* Boss = GetLeaderCharacter();
	AActor* BossCar = Boss ? Boss->GetSeat().Vehicle.Get() : nullptr;
	if (const UBCVehicleServiceBase* Service = Boss && !BossCar ? UBCVehicleServiceBase::Get(GetWorld()) : nullptr)
	{
		// They count as seated only when the door is shut. By then a player has driven off already.
		TArray<APawn*> All;
		Service->GetVehicles(All);
		for (APawn* One : All)
		{
			const IBCVehicleInterface* Car = One && FVector::DistSquared(One->GetActorLocation(), Boss->GetActorLocation()) < FMath::Square(700.0) ? Cast<IBCVehicleInterface>(One) : nullptr;
			const int32 Theirs = Car ? Car->FindSeatOf(Boss) : INDEX_NONE;
			if (Theirs != INDEX_NONE && (Car->GetSeatPhase(Theirs) == EBCSeatPhase::Entering || Car->GetSeatPhase(Theirs) == EBCSeatPhase::HotWiring))
			{
				BossCar = One;
				break;
			}
		}
	}
	AActor* MyCar = Me.GetSeat().Vehicle;
	if (MyCar)
	{
		// Out when the leader is out and the car has stopped.
		if (BossCar != MyCar && MyCar->GetVelocity().SizeSquared() < FMath::Square(150.0))
		{
			if (IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(MyCar))
			{
				Vehicle->TryExit(&Me, false);
			}
		}
		HandleEnemy(Me);
		return true;
	}
	if (!BossCar || Order == EBCPartnerOrder::Wait)
	{
		return false;
	}
	IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(BossCar);
	if (Vehicle && (Vehicle->FindSeatOf(&Me) != INDEX_NONE || Me.GetCarAhead() == BossCar))
	{
		// Getting in, or on the last steps to the door.
		Halt();
		return true;
	}
	const int32 Seat = Vehicle ? ChooseSeat(Me, *Vehicle) : INDEX_NONE;
	if (Seat == INDEX_NONE)
	{
		return false;
	}
	Me.SetWantsCover(false);
	bNoHops = true;
	// Upright and running, not crouched with the gun up as in the fight a moment ago.
	EnemyTime = 0.f;
	HandleEnemy(Me);
	Me.GetBCMovement()->bWantsToCrouch = false;
	const FVector Door = Vehicle->GetDoorTransform(Seat).GetLocation();
	const double Distance = FVector::DistXY(Door, Me.GetActorLocation());
	const FTransform Where = BossCar->GetActorTransform();
	const bool bSameSide = Where.InverseTransformPosition(Door).Y * Where.InverseTransformPosition(Me.GetActorLocation()).Y >= 0.0;
	if (Distance < 230.0 && (bSameSide || Distance < 110.0))
	{
		Halt();
		Vehicle->TryEnter(&Me, Seat);
	}
	else if (BossCar->GetVelocity().SizeSquared() < FMath::Square(350.0) && Distance < 4000.0)
	{
		// Round the car, not through it: first its nearer end, then the side of the door.
		const IBCAIVehicle* Shape = Cast<IBCAIVehicle>(BossCar);
		const FBox Body = Shape ? Shape->GetFootprint() : FBox(FVector(-200.0, -82.0, 0.0), FVector(200.0, 82.0, 170.0));
		const FTransform Frame = BossCar->GetActorTransform();
		const FVector Mine = Frame.InverseTransformPosition(Me.GetActorLocation());
		const FVector Goal = Frame.InverseTransformPosition(Door);
		const bool bOtherSide = Mine.Y * Goal.Y < 0.0 && Mine.X > Body.Min.X - 40.0 && Mine.X < Body.Max.X + 40.0 && FMath::Abs(Mine.Y) < 900.0;
		if (bOtherSide)
		{
			const double End = FMath::Abs(Body.Max.X - Mine.X) + FMath::Abs(Body.Max.X - Goal.X) < FMath::Abs(Mine.X - Body.Min.X) + FMath::Abs(Goal.X - Body.Min.X) ? Body.Max.X + 90.0 : Body.Min.X - 90.0;
			StepTo(Frame.TransformPosition(FVector(End, FMath::Sign(Mine.Y) * (Body.Max.Y + 50.0), Mine.Z)));
		}
		else if (Mine.Y * Goal.Y < 0.0 && FMath::Abs(Mine.X) < Body.Max.X + 300.0 && FMath::Abs(Mine.Y) < 900.0)
		{
			StepTo(Frame.TransformPosition(FVector(Mine.X, FMath::Sign(Goal.Y) * (Body.Max.Y + 60.0), Mine.Z)));
		}
		else
		{
			GoTo(Door, 80.f);
		}
		Me.GetBCMovement()->bWantsSprint = true;
	}
	else
	{
		// The car drives off, or waits far away. Nobody runs after it through the whole town: they stay, and sit in it as soon as nobody sees them go.
		Halt();
		IBCLawVehicleInterface* Seats = Cast<IBCLawVehicleInterface>(BossCar);
		// Two steps from the door as it sets off: they make it. From farther away only when nobody sees them vanish.
		if (Seats && (Distance < 250.0 || !BCSight::IsSeen(GetWorld(), Me.GetActorLocation() - FVector(0.0, 0.0, 92.0))))
		{
			Seats->SeatLawPawn(&Me, Seat);
		}
	}
	return true;
}

bool ABCPartnerController::HandleEnemy(ABCCharacter& Me)
{
	IBCCombatantInterface* Mine = Me.GetCombatant();
	const IBCCombatantInterface* Theirs = Enemy.IsValid() ? IBCCombatantInterface::Get(Enemy.Get()) : nullptr;
	const EBCCondition Condition = Theirs ? Theirs->GetCondition() : EBCCondition::Dead;
	const IBCAIPerson* Mind = Cast<IBCAIPerson>(Enemy.Get());
	// Nobody is shot who has given up, hides or runs away. And when the leader puts the hands up or is in handcuffs, the partner does not go on with the war.
	const bool bGaveUp = Mind && (Mind->GetBehavior() == EBCAIBehavior::Surrender || Mind->GetBehavior() == EBCAIBehavior::Held || Mind->GetBehavior() == EBCAIBehavior::Cower || Mind->GetBehavior() == EBCAIBehavior::Flee);
	const ABCCharacter* Boss = GetLeaderCharacter();
	const IBCLawInterface* Law = Boss ? IBCLawInterface::Get(GetWorld()) : nullptr;
	if (Boss && (Boss->GetCondition() == EBCCondition::Surrendered || Boss->GetCondition() == EBCCondition::Dead || (Law && Boss->GetPlayerState() && Law->GetCustody(Boss->GetPlayerState()) != EBCCustody::Free)))
	{
		EnemyTime = 0.f;
	}
	const bool bValid = Mine && Theirs && !bGaveUp && EnemyTime > 0.f && Condition == EBCCondition::Able
		&& FVector::DistSquared(Enemy->GetActorLocation(), Me.GetActorLocation()) < FMath::Square(9000.0);
	if (!bValid)
	{
		if (bAttacking)
		{
			bAttacking = false;
			Me.GetBCMovement()->bWantsAim = false;
			ClearFocus(EAIFocusPriority::Gameplay);
			if (Mine)
			{
				Mine->StopAttack();
			}
			Me.SetGazeTarget(nullptr);
		}
		// A gun in the hand in the middle of the street brings the police. It goes away when the leader's does.
		const IBCCombatantInterface* Arms = Boss ? IBCCombatantInterface::Get(Boss) : nullptr;
		if (Mine && Arms && EnemyTime <= 0.f && !Mine->IsHolstered() && (Arms->IsHolstered() || Boss->GetCondition() != EBCCondition::Able))
		{
			Mine->SetHolstered(true);
		}
		return false;
	}
	bAttacking = true;
	SetFocus(Enemy.Get());
	Me.SetGazeTarget(Enemy.Get());
	Me.GetBCMovement()->bWantsAim = !Me.GetSeat().Vehicle && !bSteering;
	if (FMath::Fmod(GetWorld()->GetTimeSeconds(), 5.5) > 3.0)
	{
		// They help, and the fight stays the player's: a few shots, then a look over the sights.
		return true;
	}
	const EBCAttackResult Result = Mine->AttackTarget(Enemy.Get(), 0.4f, false);
	if ((Result == EBCAttackResult::TooFar || Result == EBCAttackResult::Blocked) && !Me.GetSeat().Vehicle && Order == EBCPartnerOrder::Fight)
	{
		GoTo(Enemy->GetActorLocation(), 600.f);
		return false;
	}
	return true;
}
