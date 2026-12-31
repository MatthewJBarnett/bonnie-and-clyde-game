#include "BCPartnerController.h"

#include "BCCharacter.h"
#include "BCEventSubsystem.h"
#include "BCSight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCAIInterface.h"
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
	const bool bOursHurt = Victim && Victim->IsPlayerSide();
	const bool bOursAttacks = Attacker && Attacker->IsPlayerSide();
	if (bOursHurt && Event.Instigator && !bOursAttacks && Cast<APawn>(Event.Instigator))
	{
		Enemy = Event.Instigator;
		EnemyTime = 18.f;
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
			if (HopTimer <= 0.f)
			{
				HopTimer = 0.45f;
				Me->TraverseOrJump();
			}
			if (StuckTime > 1.2f)
			{
				Me->AddMovementInput(Me->GetActorRightVector(), FMath::Sin(static_cast<float>(GetWorld()->GetTimeSeconds()) * 1.7f) > 0.f ? 1.f : -1.f);
			}
			if (StuckTime > 3.f)
			{
				StuckTime = 0.f;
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

	if (HandleFriendDown(*Me) || HandleCar(*Me))
	{
		return;
	}
	const bool bFighting = HandleEnemy(*Me);

	// As quiet as the leader
	UBCCharacterMovement* Movement = Me->GetBCMovement();
	if (!Movement->IsBCMode(EBCMoveMode::Cover))
	{
		Movement->bWantsToCrouch = Boss->bIsCrouched && !bFighting;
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
		if (bFighting && Distance < 1800.f)
		{
			Halt();
			if (!Me->IsInCover() && Movement->CanTakeCover())
			{
				Me->SetWantsCover(true);
			}
			break;
		}
		// Left far behind and out of everybody's sight: be there already.
		LostTime = Distance > 7000.f && !Boss->GetSeat().Vehicle ? LostTime + 0.15f : 0.f;
		if (LostTime > 6.f)
		{
			// Neither the going nor the coming before the eyes of any player.
			const FVector Behind = Boss->GetActorLocation() - Boss->GetActorForwardVector() * 1200.0;
			const FVector Hips(0.0, 0.0, 92.0);
			BCSight::FAsk Ask;
			Ask.Ignore = Me;
			Ask.Around = 500.0;
			if (!BCSight::IsSeen(GetWorld(), Me->GetActorLocation() - Hips, Ask) && !BCSight::IsSeen(GetWorld(), Behind - Hips, Ask))
			{
				LostTime = 0.f;
				Me->TeleportCharacter(Behind, Boss->GetActorRotation());
				break;
			}
		}
		if (Distance > (bSteering ? 260.f : 380.f))
		{
			Me->SetWantsCover(false);
			// To the leader's right and a little behind, so as not to stand in the way.
			GoTo(Boss->GetActorLocation() - Boss->GetActorForwardVector() * 150.0 + Boss->GetActorRightVector() * 130.0, 110.f);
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
				if (FVector::DotProduct(ToBoss, Me->GetActorForwardVector()) < -0.1)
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
	const int32 Seat = Vehicle ? Vehicle->FindSeatNear(Me.GetActorLocation(), false) : INDEX_NONE;
	if (Seat == INDEX_NONE)
	{
		return false;
	}
	Me.SetWantsCover(false);
	const FVector Door = Vehicle->GetDoorTransform(Seat).GetLocation();
	const double Distance = FVector::DistXY(Door, Me.GetActorLocation());
	if (Distance < 230.0)
	{
		Halt();
		Vehicle->TryEnter(&Me, Seat);
	}
	else if (Distance < 9000.0)
	{
		GoTo(Door, 80.f);
		Me.GetBCMovement()->bWantsSprint = true;
	}
	else if (!BCSight::IsSeen(GetWorld(), Me.GetActorLocation() - FVector(0.0, 0.0, 92.0)) && BossCar->GetVelocity().SizeSquared() < FMath::Square(100.0))
	{
		// The car waits far away: join it rather than run across the county.
		Me.TeleportCharacter(Door, FRotator::ZeroRotator);
	}
	return true;
}

bool ABCPartnerController::HandleEnemy(ABCCharacter& Me)
{
	IBCCombatantInterface* Mine = Me.GetCombatant();
	const IBCCombatantInterface* Theirs = Enemy.IsValid() ? IBCCombatantInterface::Get(Enemy.Get()) : nullptr;
	const EBCCondition Condition = Theirs ? Theirs->GetCondition() : EBCCondition::Dead;
	const IBCAIPerson* Mind = Cast<IBCAIPerson>(Enemy.Get());
	const bool bGaveUp = Mind && (Mind->GetBehavior() == EBCAIBehavior::Surrender || Mind->GetBehavior() == EBCAIBehavior::Held);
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
		return false;
	}
	bAttacking = true;
	SetFocus(Enemy.Get());
	Me.SetGazeTarget(Enemy.Get());
	Me.GetBCMovement()->bWantsAim = !Me.GetSeat().Vehicle && !bSteering;
	const EBCAttackResult Result = Mine->AttackTarget(Enemy.Get(), 0.55f, false);
	if ((Result == EBCAttackResult::TooFar || Result == EBCAttackResult::Blocked) && !Me.GetSeat().Vehicle && Order == EBCPartnerOrder::Fight)
	{
		GoTo(Enemy->GetActorLocation(), 600.f);
		return false;
	}
	return true;
}
