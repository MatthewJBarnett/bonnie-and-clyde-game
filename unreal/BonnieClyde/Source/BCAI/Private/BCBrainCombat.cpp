// The fighting half of UBCBrainComponent: hold, take cover, flank, press, fall back, hunt, give up.
#include "BCBrainComponent.h"

#include "BCAISettings.h"
#include "BCEventSubsystem.h"
#include "BCGangSubsystem.h"
#include "BCNPCCharacter.h"
#include "BCNPCController.h"
#include "BCPeopleSubsystem.h"
#include "BCPerceptionSubsystem.h"
#include "Engine/World.h"
#include "Interfaces/BCCharacterInterface.h"
#include "NavigationSystem.h"

namespace
{
	const FBCAIGun Unarmed = {1.f, 1, 1, 8.f, 1, 160.f, 120.f, 0.f, 0.f, false};

	const FBCAIGun& GunOf(const ABCNPCCharacter* Person)
	{
		const FBCAIGun* Gun = BCAI::FindGun(Person->GetWeaponId());
		return Gun ? *Gun : Unarmed;
	}

	/** An officer and an armed guard know each other, whoever a stray bullet came from. */
	bool AreColleagues(const EBCAIFaction A, const EBCAIFaction B)
	{
		const auto IsLaw = [](const EBCAIFaction One) { return One == EBCAIFaction::Police || One == EBCAIFaction::Ranger; };
		return (A == EBCAIFaction::Guard && IsLaw(B)) || (B == EBCAIFaction::Guard && IsLaw(A));
	}
}

bool UBCBrainComponent::IsEnemy(const AActor* Other) const
{
	if (!Other || !Person.IsValid() || Other == Person.Get())
	{
		return false;
	}
	const IBCCombatantInterface* Theirs = IBCCombatantInterface::Get(Other);
	if (Theirs && Theirs->GetCondition() != EBCCondition::Able)
	{
		return false;
	}
	if (const IBCAIPerson* Mind = Cast<IBCAIPerson>(Other))
	{
		// Whoever has given up or is held is no target any more.
		if (Mind->GetBehavior() == EBCAIBehavior::Surrender || Mind->GetBehavior() == EBCAIBehavior::Held || AreColleagues(Person->GetFaction(), Mind->GetFaction()))
		{
			return false;
		}
	}
	if (Grudges.Contains(Other))
	{
		return true;
	}
	const EBCAIFaction Mine = Person->GetFaction();
	const bool bCrew = UBCPeopleSubsystem::IsCrew(Other);
	const bool bMineIsLaw = Mine == EBCAIFaction::Police || Mine == EBCAIFaction::Ranger;
	if (Mine == EBCAIFaction::Gang)
	{
		if (bCrew)
		{
			return false;
		}
		// The gang shoots at whoever is fighting the gang, and at the law once it is after them.
		if (const ABCNPCCharacter* Person2 = Cast<ABCNPCCharacter>(Other))
		{
			const UBCBrainComponent* Brain = Person2->GetBrain();
			return Brain && Brain->Current == EBCAIBehavior::Combat && UBCPeopleSubsystem::IsCrew(Brain->GetEnemy());
		}
		const IBCLawWitnessInterface* Lawman = Cast<IBCLawWitnessInterface>(Other);
		const UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
		return Lawman && Lawman->IsLawman() && Perception->GetHeat(Person.Get()) >= 1.f && Perception->OfficeKnows(Other->GetActorLocation(), Person.Get());
	}
	if (bCrew)
	{
		const UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
		// Stars are what somebody has reported. This officer acts on them when his own office has heard, or when he saw it himself.
		return bMineIsLaw && Perception->GetHeat(Other) >= 1.f && Perception->MayPoliceFireAt(Other) && (SawCrimeOf.Contains(Other) || Perception->OfficeKnows(Person->GetActorLocation(), Other));
	}
	if (const ABCNPCCharacter* Person2 = Cast<ABCNPCCharacter>(Other))
	{
		return bMineIsLaw && Person2->GetFaction() == EBCAIFaction::Criminal && Person2->GetBehavior() == EBCAIBehavior::Combat;
	}
	return false;
}

bool UBCBrainComponent::IsAnotherFighting() const
{
	TArray<ABCNPCCharacter*> Near;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Person->GetActorLocation(), 6000.f, Near);
	for (const ABCNPCCharacter* Other : Near)
	{
		if (Other != Person.Get() && (Other->GetAIRole() == EBCAIRole::Civilian || Other->GetAIRole() == EBCAIRole::Clerk) && Other->GetEnemyActor() && UBCPeopleSubsystem::IsCrew(Other->GetEnemyActor()))
		{
			return true;
		}
	}
	return false;
}

void UBCBrainComponent::MakePeace()
{
	Enemy = nullptr;
	bSeesEnemy = false;
	Grudges.Reset();
}

void UBCBrainComponent::Provoke(AActor* Attacker)
{
	if (!Attacker || !Person.IsValid() || Attacker == Person.Get() || Person->GetHeldBy())
	{
		return;
	}
	if (Role == EBCAIRole::Companion && UBCPeopleSubsystem::IsCrew(Attacker))
	{
		return;
	}
	const IBCAIPerson* Mind = Cast<IBCAIPerson>(Attacker);
	if (Mind && AreColleagues(Person->GetFaction(), Mind->GetFaction()))
	{
		return;
	}
	Grudges.Add(Attacker);
	bSurrendering = false;
	bQuiet = false;
	if (!Enemy.IsValid() || !bSeesEnemy)
	{
		Enemy = Attacker;
		bSeesEnemy = false;
		SeenFor = 0.f;
	}
	if (Enemy.Get() == Attacker)
	{
		LastSeen = Attacker->GetActorLocation();
		LastSeenTime = Now();
	}
	ThinkTimer = FMath::Min(ThinkTimer, 0.05f);
}

void UBCBrainComponent::HearOf(AActor* Attacker, const FVector& Where)
{
	if (!Enemy.IsValid() && Role != EBCAIRole::Civilian && Role != EBCAIRole::Clerk && Order != EBCAIOrder::StandDown)
	{
		Provoke(Attacker);
	}
	if (Enemy.Get() == Attacker && !bSeesEnemy)
	{
		LastSeen = Where;
		LastSeenTime = Now();
	}
}

bool UBCBrainComponent::FindEnemy()
{
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	TArray<AActor*> Candidates;
	Perception->GetFighters(Person->GetActorLocation(), 7000.f, Candidates);
	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AActor* Other : Candidates)
	{
		if (!IsEnemy(Other) || !Perception->CanSee(Person.Get(), Other, 9000.f * Perception->GetVisibility(Person->GetActorLocation()), -0.2f))
		{
			continue;
		}
		// Close ones first, but do not change target at every step.
		const float Score = DistanceTo(Other->GetActorLocation()) - (Other == Enemy.Get() ? 700.f : 0.f) + Perception->CountAttackers(Other) * 180.f;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Other;
		}
	}
	if (Best && Best != Enemy.Get())
	{
		Enemy = Best;
		bSeesEnemy = true;
		SeenFor = 0.f;
		LastSeen = Best->GetActorLocation();
		LastSeenTime = Now();
	}
	return Best != nullptr;
}

void UBCBrainComponent::StartCombat()
{
	Tactic = EBCTactic::Think;
	Cover = FBCCoverSpot();
	bCoverAsked = false;
	bPeeking = false;
	bToldLost = false;
	Hunts = 0;
	SeenFor = 0.f;
	ReactAt = Now() + FMath::FRandRange(0.35f, 0.9f) * (1.4f - Skill);
	NextFlankRoll = Now() + FMath::FRandRange(2.f, 5.f);
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->SetHolstered(false);
	}
	bToldGun = false;
	if (Enemy.IsValid() && (Role == EBCAIRole::Civilian || Role == EBCAIRole::Clerk || Role == EBCAIRole::Guard) && BCAI::FindGun(Person->GetWeaponId()) && UBCPeopleSubsystem::IsCrew(Enemy.Get()))
	{
		// A call that one can hear and read, and three seconds to do as they say.
		const IBCAITarget* Theirs = Cast<IBCAITarget>(Enemy.Get());
		bToldGun = Theirs && Theirs->IsGunOut();
		FaceActor(Enemy.Get());
		Person->Say(FString(bToldGun ? TEXT("Drop the gun!") : TEXT("Stop, or I'll shoot!")));
		ReactAt = Now() + 3.f;
	}
	else if (Enemy.IsValid())
	{
		FaceActor(Enemy.Get());
		TMap<FString, FString> Words;
		Words.Add(TEXT("{o}"), GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->GetOutlawName(Enemy.Get()));
		Say(TEXT("spotted"), 0.7f, Words);
	}
}

void UBCBrainComponent::EndCombat()
{
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	Perception->StopAttacking(Person.Get());
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->StopAttack();
		if (Role != EBCAIRole::Companion || Perception->GetHeat(Person.Get()) < 1.f)
		{
			Combatant->SetHolstered(true);
		}
	}
	Person->UnCrouch();
	Cover.bValid = false;
}

float UBCBrainComponent::GetNerve() const
{
	const IBCCombatantInterface* Combatant = GetCombatant();
	const float Health = Combatant ? Combatant->GetHealth() / FMath::Max(Combatant->GetMaxHealth(), 1.f) : 1.f;
	const float Pinned = Combatant ? Combatant->GetSuppression() : 0.f;
	const int32 Friends = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->CountAttackers(Enemy.Get());
	return Bravery + Health * 0.6f + FMath::Min(0.3f, Friends * 0.06f) - FightFear - Pinned * 0.25f;
}

void UBCBrainComponent::WatchEnemy(float DeltaTime)
{
	AActor* Target = Enemy.Get();
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	const bool bBefore = bSeesEnemy;
	bSeesEnemy = Perception->CanSee(Person.Get(), Target, 10000.f * Perception->GetVisibility(Person->GetActorLocation()), -1.f);
	if (bSeesEnemy)
	{
		LastSeen = Target->GetActorLocation();
		LastSeenTime = Now();
		bToldLost = false;
		SeenFor = bBefore ? SeenFor + DeltaTime : SeenFor * 0.5f;
		if (!bBefore)
		{
			ReactAt = FMath::Max(ReactAt, Now() + 0.35f * (1.4f - Skill));
			Perception->ShareEnemy(Person.Get(), Target);
		}
	}
	else
	{
		SeenFor = FMath::Max(0.f, SeenFor - DeltaTime * 0.6f);
	}
	FightFear = FMath::Max(0.f, FightFear - DeltaTime * 0.02f);
}

void UBCBrainComponent::Attack()
{
	IBCCombatantInterface* Combatant = GetCombatant();
	AActor* Target = Enemy.Get();
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	if (!Combatant || !Target)
	{
		return;
	}
	const bool bGun = BCAI::FindGun(Person->GetWeaponId()) != nullptr;
	const bool bMayShoot = bSeesEnemy && Now() > ReactAt && Perception->MayShoot(Person.Get(), Target);
	Person->SetAimingPose(bGun && (bSeesEnemy || Now() - LastSeenTime < 4.f));
	if (!bMayShoot || Perception->IsHostageInTheWay(Person.Get(), Target))
	{
		Combatant->StopAttack();
		if (bMayShoot)
		{
			Say(TEXT("hostage"), 0.05f);
		}
		return;
	}
	// The longer the target is in view, the better the aim; hurried shots come first.
	const float Settled = FMath::Clamp(SeenFor / 2.5f, 0.f, 1.f);
	const EBCAttackResult Result = Combatant->AttackTarget(Target, FMath::Clamp(Skill * (0.55f + 0.45f * Settled), 0.f, 1.f), false);
	if (Result == EBCAttackResult::Reloading && Tactic == EBCTactic::InCover)
	{
		bPeeking = false;
		PeekUntil = Now() + 1.2f;
		Say(TEXT("reload"), 0.3f);
	}
	else if ((Result == EBCAttackResult::Blocked || Result == EBCAttackResult::TooFar) && Tactic != EBCTactic::Advance && Tactic != EBCTactic::Flank && Tactic != EBCTactic::Retreat && !Person->GetRide())
	{
		if (SeenFor > 0.8f)
		{
			Tactic = EBCTactic::Open;
			Cover.bValid = false;
		}
	}
}

void UBCBrainComponent::AskForCover()
{
	if (!bCoverAsked)
	{
		bCoverAsked = true;
		GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->QueueCoverSearch(this);
	}
}

/** Called by the perception subsystem, a few people a frame. */
void UBCBrainComponent::SearchCover()
{
	bCoverAsked = false;
	if (!Person.IsValid() || !Enemy.IsValid() || Current != EBCAIBehavior::Combat || Person->GetRide())
	{
		return;
	}
	const bool bHide = Tactic == EBCTactic::Retreat;
	const FVector Here = Person->GetActorLocation() - FVector(0.0, 0.0, 88.0);
	const FVector EnemyEye = LastSeen + FVector(0.0, 0.0, 50.0);
	const FBCAIGun& Gun = GunOf(Person.Get());
	const double Base = FMath::Atan2(EnemyEye.Y - Here.Y, EnemyEye.X - Here.X);
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCCover), false, Person.Get());
	Params.AddIgnoredActor(Enemy.Get());
	const auto Blocked = [this, &Params, &EnemyEye](const FVector& From)
	{
		return GetWorld()->LineTraceTestByChannel(From, EnemyEye, ECC_WorldStatic, Params);
	};

	FBCCoverSpot Best;
	double BestScore = 0.2;
	const int32 Tries = bHide ? 9 : 12;
	for (int32 Index = 0; Index < Tries; ++Index)
	{
		const double Turn = (Index % 2 ? 1.0 : -1.0) * FMath::DivideAndRoundUp(Index, 2) * (bHide ? 0.35 : 0.5) + FMath::FRandRange(-0.12, 0.12);
		const double Angle = Base + (bHide ? UE_DOUBLE_PI : 0.0) + Turn;
		const double Reach = Index == 0 ? 10.0 : FMath::FRandRange(200.0, bHide ? 1700.0 : 1000.0);
		FVector Place = Here + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Reach;
		FNavLocation OnMesh;
		if (Navigation && Navigation->ProjectPointToNavigation(Place, OnMesh, FVector(120.0, 120.0, 150.0)))
		{
			Place = OnMesh.Location;
		}
		const double ToEnemy = FVector::Dist2D(Place, EnemyEye);
		if (ToEnemy < 500.0 || FMath::Abs(Place.Z - Here.Z) > 220.0 || !Blocked(Place + FVector(0.0, 0.0, 60.0)))
		{
			continue;
		}
		FBCCoverSpot Spot;
		Spot.bValid = true;
		Spot.Position = Place;
		double Score = bHide ? 3.0 : -2.0;	// solid cover without a view is only good for hiding
		if (!Blocked(Place + FVector(0.0, 0.0, 150.0)))
		{
			Spot.bLow = true;
			Score = 3.0;
		}
		else
		{
			const FVector Toward = (EnemyEye - Place).GetSafeNormal2D();
			const FVector Right(-Toward.Y, Toward.X, 0.0);
			for (const int8 Side : {static_cast<int8>(1), static_cast<int8>(-1)})
			{
				if (!Blocked(Place + Right * (95.0 * Side) + FVector(0.0, 0.0, 140.0)))
				{
					Spot.Side = Side;
					Score = 2.6;
					break;
				}
			}
		}
		Score -= Reach * 0.0013 + FMath::Abs(ToEnemy - FMath::Clamp(static_cast<double>(Gun.Preferred), 800.0, 2800.0)) * 0.0005;
		if (HomeRadius > 0.f)
		{
			Score -= FMath::Max(0.0, FVector::Dist2D(Place, Home) - HomeRadius - 1400.0) * 0.004;
		}
		Score -= Perception->IsCoverTaken(Person.Get(), Place) ? 4.0 : 0.0;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Spot;
		}
	}
	if (Best.bValid && Go(Best.Position, FMath::FRandRange(400.f, 490.f), 45.f))
	{
		Cover = Best;
		Tactic = bHide ? EBCTactic::Retreat : EBCTactic::ToCover;
		TacticUntil = FMath::Max(TacticUntil, Now() + 5.f);
		Say(TEXT("cover"), 0.3f);
	}
	else
	{
		NoCoverUntil = Now() + 4.f;
		if (!bHide)
		{
			Tactic = EBCTactic::Open;
		}
	}
}

bool UBCBrainComponent::StartFlank()
{
	const FVector Here = Person->GetActorLocation();
	const double Base = FMath::Atan2(Here.Y - LastSeen.Y, Here.X - LastSeen.X);
	const double Side = FMath::RandBool() ? 1.0 : -1.0;
	const double Distance = FMath::Clamp(DistanceTo(LastSeen) * 0.8, 800.0, 1800.0);
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	for (const double Turn : {1.35, 1.9, 1.0})
	{
		const double Angle = Base + Side * Turn;
		const FVector Place = LastSeen + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Distance;
		FNavLocation OnMesh;
		if (Navigation && Navigation->ProjectPointToNavigation(Place, OnMesh, FVector(250.0, 250.0, 250.0)) && Go(OnMesh.Location, 470.f, 110.f))
		{
			Tactic = EBCTactic::Flank;
			TacticUntil = Now() + 11.f;
			Say(TEXT("flank"));
			return true;
		}
	}
	return false;
}

void UBCBrainComponent::StartRetreat()
{
	Tactic = EBCTactic::Retreat;
	TacticUntil = Now() + FMath::FRandRange(7.f, 12.f);
	RetreatAgain = TacticUntil + 14.f;
	Cover.bValid = false;
	bCoverAsked = false;
	Say(TEXT("retreat"));
	AskForCover();
}

void UBCBrainComponent::TickCombat(float DeltaTime)
{
	if (Now() > NextEnemySearch)
	{
		NextEnemySearch = Now() + FMath::FRandRange(1.2f, 2.2f);
		FindEnemy();
	}
	AActor* Target = Enemy.Get();
	if (!Target)
	{
		return;
	}
	WatchEnemy(DeltaTime);
	const float Distance = DistanceTo(LastSeen);
	const float Stale = Now() - LastSeenTime;
	const FBCAIGun& Gun = GunOf(Person.Get());
	const bool bGun = &Gun != &Unarmed;
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	const FBCAISpawn& Spawn = Person->GetSpawn();

	// Heart fails before the body does.
	if (Role != EBCAIRole::Companion && !Spawn.bEssential)
	{
		const float Nerve = GetNerve();
		const bool bCovered = Perception->IsAimedAt(Person.Get());
		if (Nerve < 0.42f && ((Distance < 1100.f && bSeesEnemy) || bCovered) && FMath::FRand() < DeltaTime * (bCovered ? 0.9f : 0.3f))
		{
			GiveUp(Target);
			return;
		}
		if (Nerve < 0.6f && Tactic != EBCTactic::Retreat && Now() > RetreatAgain && FMath::FRand() < DeltaTime * 0.5f)
		{
			StartRetreat();
			return;
		}
	}
	else if (const IBCCombatantInterface* Combatant = GetCombatant())
	{
		if (Combatant->GetHealth() < Combatant->GetMaxHealth() * 0.28f && Tactic != EBCTactic::Retreat && Now() > RetreatAgain)
		{
			StartRetreat();
			return;
		}
	}
	if (Role == EBCAIRole::Civilian || Role == EBCAIRole::Clerk)
	{
		const IBCAITarget* Theirs = Cast<IBCAITarget>(Target);
		if (UBCPeopleSubsystem::IsCrew(Target) && (Distance > 3000.f || Stale > 4.f || (bToldGun && Theirs && !Theirs->IsGunOut())))
		{
			// They have left, or put the gun away. That was all this person wanted.
			Grudges.Remove(TWeakObjectPtr<const AActor>(Target));
			Enemy = nullptr;
			return;
		}
		const IBCCombatantInterface* Combatant = GetCombatant();
		if (Combatant && Combatant->GetHealth() < Combatant->GetMaxHealth() * 0.5f)
		{
			Fright = Target;
			FrightPosition = LastSeen;
			Enemy = nullptr;
			PanicUntil = Now() + 20.f;
			return;
		}
	}
	// Guards do not chase across the county, and companions stay with their leader.
	const FVector Anchor = Role == EBCAIRole::Companion && Leader.IsValid() ? Leader->GetActorLocation() : Home;
	const float Leash = Role == EBCAIRole::Companion ? (Order == EBCAIOrder::CoverMe ? 5500.f : 3200.f) : Role == EBCAIRole::Guard ? FMath::Max(HomeRadius, 600.f) + 2800.f : 0.f;
	if (Leash > 0.f && DistanceTo(Anchor) > Leash && !(Tactic == EBCTactic::Retreat))
	{
		if (!bMoving || StageTime > 2.f)
		{
			StageTime = 0.f;
			Go(Anchor, 480.f, 500.f);
		}
		Tactic = EBCTactic::Think;
		if (Role == EBCAIRole::Guard && Stale > 6.f)
		{
			Enemy = nullptr;
		}
		Attack();
		return;
	}

	if (!bGun)
	{
		// Fists and knives have one tactic.
		if (Distance > 140.f)
		{
			if (!bMoving || StageTime > 0.5f)
			{
				StageTime = 0.f;
				Go(LastSeen, 460.f, 90.f);
			}
		}
		if (Distance < 260.f)
		{
			Attack();
		}
		if (Stale > 8.f)
		{
			Enemy = nullptr;
		}
		return;
	}

	switch (Tactic)
	{
	case EBCTactic::Think:
	case EBCTactic::Open:
		Person->UnCrouch();
		if (!bSeesEnemy && Stale > 2.5f)
		{
			Tactic = EBCTactic::Hunt;
			break;
		}
		if (Now() > NextFlankRoll)
		{
			NextFlankRoll = Now() + FMath::FRandRange(6.f, 12.f);
			// With three or more on one target, one in three goes round the side.
			if (Bravery > 0.45f && Person->GetWeaponId() != TEXT("rifle") && Perception->CountAttackers(Target) >= 3 && Perception->ClaimFlank(Person.Get(), Target) && StartFlank())
			{
				break;
			}
		}
		if (Now() > NoCoverUntil && !Person->GetRide())
		{
			AskForCover();
		}
		if (!bMoving && StageTime > 1.f)
		{
			// Never stand still in the open: circle at the range the gun likes.
			StageTime = -FMath::FRandRange(0.f, 1.4f);
			const FVector Here = Person->GetActorLocation();
			const double Want = Distance > Gun.Preferred + 700.f ? Distance - FMath::FRandRange(400.0, 800.0) : Distance < Gun.Preferred * 0.45f ? Distance + FMath::FRandRange(300.0, 600.0) : Distance;
			const double Angle = FMath::Atan2(Here.Y - LastSeen.Y, Here.X - LastSeen.X) + FMath::FRandRange(0.12, 0.4) * (FMath::RandBool() ? 1.0 : -1.0);
			Go(LastSeen + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Want, Distance > Gun.Preferred + 700.f ? 360.f : 190.f, 60.f);
		}
		break;

	case EBCTactic::ToCover:
		if (!bMoving || Now() > TacticUntil)
		{
			if (Cover.bValid && DistanceTo(Cover.Position) < 130.f)
			{
				Halt();
				Tactic = EBCTactic::InCover;
				bPeeking = false;
				PeekUntil = Now() + FMath::FRandRange(0.3f, 1.f);
				TacticUntil = Now() + FMath::FRandRange(9.f, 18.f);
			}
			else
			{
				NoCoverUntil = Now() + 3.f;
				Tactic = EBCTactic::Open;
			}
		}
		break;

	case EBCTactic::InCover:
	{
		if (!bSeesEnemy && !bPeeking && Stale > 7.f)
		{
			Tactic = EBCTactic::Hunt;
			Cover.bValid = false;
			break;
		}
		const IBCCombatantInterface* Combatant = GetCombatant();
		const float Pinned = Combatant ? Combatant->GetSuppression() : 0.f;
		if (Now() > PeekUntil)
		{
			bPeeking = !bPeeking;
			PeekUntil = Now() + (bPeeking ? FMath::FRandRange(1.2f, 2.8f) * (1.f - 0.5f * Pinned) : FMath::FRandRange(0.6f, 1.7f) * (1.f + 1.6f * Pinned));
			if (Cover.Side != 0)
			{
				const FVector Toward = (LastSeen - Cover.Position).GetSafeNormal2D();
				const FVector Right(-Toward.Y, Toward.X, 0.0);
				Go(bPeeking ? Cover.Position + Right * (100.0 * Cover.Side) : Cover.Position, 250.f, 22.f);
			}
		}
		if (Cover.bLow && !bPeeking)
		{
			Person->Crouch();
		}
		else
		{
			Person->UnCrouch();
		}
		// Somebody has come round the corner: this is no cover any more. On the step back from a look they still see each other.
		if ((bSeesEnemy && !bPeeking && !bMoving && Cover.Side != 0) || Distance < 450.f)
		{
			Cover.bValid = false;
			Tactic = EBCTactic::Open;
			NoCoverUntil = 0.f;
			break;
		}
		if (Now() > TacticUntil && Bravery > 0.5f)
		{
			TacticUntil = Now() + FMath::FRandRange(10.f, 20.f);
			if (Distance > Gun.Preferred + 400.f)
			{
				Tactic = EBCTactic::Advance;
				TacticUntil = Now() + 4.f;
				Person->UnCrouch();
				const FVector Here = Person->GetActorLocation();
				const double Angle = FMath::Atan2(Here.Y - LastSeen.Y, Here.X - LastSeen.X) + FMath::FRandRange(-0.4, 0.4);
				Go(LastSeen + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * FMath::Max(Gun.Preferred * 0.8f, Distance * 0.65f), 440.f, 100.f);
				Say(TEXT("suppress"));
			}
		}
		break;
	}

	case EBCTactic::Advance:
	case EBCTactic::Flank:
		Person->UnCrouch();
		if (!bMoving || Now() > TacticUntil || Distance < 600.f)
		{
			Tactic = EBCTactic::Open;
			NoCoverUntil = 0.f;
			Perception->ReleaseFlank(Person.Get());
		}
		break;

	case EBCTactic::Retreat:
		if (!bMoving && !Cover.bValid && !bCoverAsked)
		{
			const FVector Away = (Person->GetActorLocation() - LastSeen).GetSafeNormal2D();
			Go(Person->GetActorLocation() + Away * 1400.0, 480.f, 100.f);
		}
		else if (!bMoving)
		{
			Person->Crouch();
		}
		if (Now() > TacticUntil)
		{
			Person->UnCrouch();
			Tactic = EBCTactic::Think;
			Cover.bValid = false;
			if (Role != EBCAIRole::Companion && !Spawn.bEssential && GetNerve() < 0.35f && !bSeesEnemy)
			{
				Fright = Target;
				FrightPosition = LastSeen;
				Enemy = nullptr;
				PanicUntil = Now() + 25.f;
				return;
			}
		}
		break;

	case EBCTactic::Hunt:
		Person->UnCrouch();
		if (bSeesEnemy)
		{
			Halt();
			Hunts = 0;
			Tactic = EBCTactic::Think;
			break;
		}
		if (!bToldLost && Stale > 5.f)
		{
			bToldLost = true;
			Say(TEXT("lost"), 0.7f);
			if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
			{
				Events->Broadcast(BCAITags::Lost, Target, Person.Get(), LastSeen, Person->GetPersonId());
			}
		}
		if (!bMoving)
		{
			if (Hunts == 0)
			{
				++Hunts;
				Go(LastSeen, 290.f, 110.f);
			}
			else if (Hunts++ < 6)
			{
				const FVector2D Offset = FMath::RandPointInCircle(400.f + Hunts * 300.f);
				Go(LastSeen + FVector(Offset.X, Offset.Y, 0.0), 210.f, 90.f);
				Say(TEXT("search"), 0.35f);
			}
			else
			{
				// Lost for good: back to what it was doing, warier than before.
				Hunts = 0;
				Enemy = nullptr;
				Grudges.Reset();
				AlertPosition = LastSeen;
				AlertUntil = Role == EBCAIRole::Companion ? 0.f : Now() + 12.f;
				return;
			}
		}
		break;
	}
	FacePoint(LastSeen);
	if (Tactic != EBCTactic::Hunt && (Tactic != EBCTactic::InCover || bPeeking || !Cover.bLow))
	{
		Attack();
	}
	else if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->StopAttack();
	}
}
