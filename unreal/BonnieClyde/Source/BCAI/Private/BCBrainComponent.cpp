#include "BCBrainComponent.h"

#include "BCAISettings.h"
#include "BCBarks.h"
#include "BCCrowdSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGangSubsystem.h"
#include "BCLaneGraph.h"
#include "BCMindSubsystem.h"
#include "BCNPCActs.h"
#include "BCNPCCharacter.h"
#include "BCNPCController.h"
#include "BCPair.h"
#include "BCPeopleSubsystem.h"
#include "BCPerceptionSubsystem.h"
#include "BCTestMap.h"
#include "BCVoiceLines.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "SmartObjectRequestTypes.h"
#include "SmartObjectSubsystem.h"

// ---- who decides what

TConstArrayView<FBCDecisionRow> UBCBrainComponent::GetTable(EBCAIRole InRole)
{
	using F = EBCFact;
	using B = EBCAIBehavior;
	static const FBCDecisionRow Civilian[] = {
		{F::Down, B::Down}, {F::Held, B::Held}, {F::Commanded, B::MoveTo}, {F::Surrendering, B::Surrender}, {F::WillFight, B::Combat}, {F::Riding, B::Ride},
		{F::Cowering, B::Cower}, {F::Phoning, B::Phone}, {F::Panicked, B::Flee}, {F::Talking, B::Talk}, {F::Curious, B::Gawk}, {F::HasSeat, B::Sit}, {F::HasPost, B::Work}, {F::Always, B::Stroll}};
	static const FBCDecisionRow Clerk[] = {
		{F::Down, B::Down}, {F::Held, B::Held}, {F::Commanded, B::MoveTo}, {F::Surrendering, B::Surrender}, {F::WillFight, B::Combat},
		{F::Phoning, B::Phone}, {F::Cowering, B::Cower}, {F::Panicked, B::Flee}, {F::Talking, B::Talk}, {F::Always, B::Work}};
	static const FBCDecisionRow Guard[] = {
		{F::Down, B::Down}, {F::Held, B::Held}, {F::Commanded, B::MoveTo}, {F::Surrendering, B::Surrender}, {F::WillFight, B::Combat}, {F::Riding, B::Ride},
		{F::Panicked, B::Flee}, {F::Alerted, B::Investigate}, {F::Talking, B::Talk}, {F::Always, B::Guard}};
	static const FBCDecisionRow Police[] = {
		{F::Down, B::Down}, {F::Held, B::Held}, {F::Commanded, B::MoveTo}, {F::Surrendering, B::Surrender}, {F::WillFight, B::Combat}, {F::CanArrest, B::Arrest}, {F::Riding, B::Ride},
		{F::Alerted, B::Investigate}, {F::Talking, B::Talk}, {F::Always, B::Guard}};
	static const FBCDecisionRow Companion[] = {
		{F::Down, B::Down}, {F::Held, B::Held}, {F::Commanded, B::MoveTo}, {F::Surrendering, B::Surrender}, {F::Riding, B::Ride}, {F::FriendDown, B::Revive}, {F::WillFight, B::Combat},
		{F::Talking, B::Talk}, {F::Ordered, B::Guard}, {F::Always, B::Follow}};
	switch (InRole)
	{
	case EBCAIRole::Clerk: return Clerk;
	case EBCAIRole::Guard:
	case EBCAIRole::Gunman: return Guard;
	case EBCAIRole::Police: return Police;
	case EBCAIRole::Companion: return Companion;
	default: return Civilian;
	}
}

FString UBCBrainComponent::GetTreeName(EBCAIRole InRole)
{
	switch (InRole)
	{
	case EBCAIRole::Clerk: return TEXT("ST_Clerk");
	case EBCAIRole::Guard: return TEXT("ST_Guard");
	case EBCAIRole::Police: return TEXT("ST_Police");
	case EBCAIRole::Gunman: return TEXT("ST_Gunman");
	case EBCAIRole::Companion: return TEXT("ST_Companion");
	default: return TEXT("ST_Civilian");
	}
}

UBCBrainComponent::UBCBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

ABCNPCController* UBCBrainComponent::GetMind() const
{
	return Cast<ABCNPCController>(GetOwner());
}

IBCCombatantInterface* UBCBrainComponent::GetCombatant() const
{
	return Person.IsValid() ? Person->GetCombatant() : nullptr;
}

float UBCBrainComponent::Now() const
{
	return static_cast<float>(GetWorld()->GetTimeSeconds());
}

float UBCBrainComponent::DistanceTo(const FVector& Point) const
{
	return Person.IsValid() ? static_cast<float>(FVector::Dist2D(Person->GetActorLocation(), Point)) : 0.f;
}

void UBCBrainComponent::SetPerson(ABCNPCCharacter* InPerson)
{
	if (!InPerson)
	{
		bOnChair = false;
		RiseAge = -1.f;
		LeaveSeat();
		if (CommandDone)
		{
			TFunction<void(bool)> Done = MoveTemp(CommandDone);
			CommandDone = nullptr;
			Done(false);
		}
	}
	Person = InPerson;
}

void UBCBrainComponent::Start(const FBCAISpawn& Spawn)
{
	if (!Person.IsValid())
	{
		return;
	}
	const uint32 Seed = static_cast<uint32>(Person->GetIdentity().Seed);
	Role = Spawn.Role;
	const bool bTrained = Role == EBCAIRole::Police || Role == EBCAIRole::Guard || Role == EBCAIRole::Gunman;
	Bravery = Spawn.Bravery >= 0.f ? Spawn.Bravery : FMath::Clamp((Role == EBCAIRole::Companion ? 0.8f : bTrained ? 0.62f : 0.32f) + BCAI::HashRange(Seed, 81, -0.18f, 0.18f), 0.f, 1.f);
	Skill = Spawn.Skill >= 0.f ? Spawn.Skill : FMath::Clamp((Spawn.Faction == EBCAIFaction::Ranger ? 0.75f : Role == EBCAIRole::Companion ? 0.6f : bTrained ? 0.45f : 0.22f) + BCAI::HashRange(Seed, 82, -0.1f, 0.1f), 0.f, 1.f);
	Nosiness = BCAI::Hash01(Seed, 83);
	Sympathy = BCAI::HashRange(Seed, 84, -0.3f, 0.3f);
	HomeRadius = Spawn.HomeRadius;
	Home = Person->GetActorLocation();
	HomeYaw = static_cast<float>(Person->GetActorRotation().Yaw);
	NextSmallLife = Now() + FMath::FRandRange(4.f, 25.f);
	NextSeatSearch = Now() + FMath::FRandRange(5.f, 60.f);
	Robber = nullptr;
	TellAt = 0.f;
	RunAt = 0.f;
	ThrowSince = 0.f;
	bToldGun = false;
	bStarted = true;
	bHasTree = GetMind() && GetMind()->StartTree(GetTreeName(Role));
	GatherFacts();
	if (!bHasTree)
	{
		BeginBehavior(Choose());
	}
	if (Spawn.Enemy)
	{
		Provoke(Spawn.Enemy);
	}
}

// ---- the loop

void UBCBrainComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Person.IsValid() || !bStarted)
	{
		return;
	}
	TickRise(DeltaTime);
	if (Person->IsFallen())
	{
		if (!bWasFallen)
		{
			bWasFallen = true;
			Halt();
			ClearFacing();
			DodgeUntil = 0.f;
			DiveAge = -1.f;
			Person->ShowAct(NAME_None);
		}
		return;
	}
	bWasFallen = false;
	if (WantedSpeed > 0.f)
	{
		// Whoever is hit while running slows down in that moment, and not with the next decision; and is quick again as soon as it is over.
		SetSpeed(WantedSpeed);
	}
	if (TickDive(DeltaTime))
	{
		return;
	}
	ThinkTimer -= DeltaTime;
	ThinkElapsed += DeltaTime;
	if (ThinkTimer <= 0.f)
	{
		Think(ThinkElapsed);
		ThinkElapsed = 0.f;
		const float Pause = Current == EBCAIBehavior::Combat || (Effective() == EBCAIBehavior::Talk && BehaviorTime < 0.5f) ? 0.12f : IsCalm() ? 0.35f : 0.2f;
		ThinkTimer = Pause * FMath::FRandRange(0.85f, 1.15f);
	}
	if (!Person.IsValid())
	{
		return;
	}
	const bool bWaits = Now() < DodgeFrom;
	const bool bDodges = Now() < DodgeUntil && !bWaits && !Person->GetRide() && !Person->GetHeldBy();
	// Walking along with the crowd and jumping aside are steered in every frame. A calm person who does neither only has to think now and then.
	SetComponentTickInterval(IsCalm() && !bDodges && !bWaits && RiseAge < 0.f && Effective() != EBCAIBehavior::Stroll ? 0.1f : 0.f);
	if (bDodges)
	{
		SetSpeed(DodgeSpeed);
		Person->AddMovementInput(DodgeDirection, 1.f);
	}
	else if (Effective() == EBCAIBehavior::Stroll)
	{
		TickStroll(DeltaTime);
	}
}

void UBCBrainComponent::Think(float DeltaTime)
{
	GatherFacts();
	Person->SetOrdered(bCommanded);
	const EBCAIBehavior Choice = Choose();
	const EBCAIBehavior Wanted = TalksSeated(Choice) ? Current : Choice;
	if (Wanted != Current)
	{
		if (bHasTree)
		{
			// The tree looks at the same facts and may, in the hands of a designer, choose something else.
			GetMind()->SendRethink();
		}
		else
		{
			BeginBehavior(Wanted);
		}
	}
	BehaviorTime += DeltaTime;
	StageTime += DeltaTime;
	if (RiseAge >= 0.f)
	{
		// First out of the chair.
		StageTime = 0.f;
		return;
	}
	NoticeBump();
	NoticeFollower(DeltaTime);
	if (TellAt > 0.f && Now() > TellAt)
	{
		TellAt = 0.f;
		if (Robber.IsValid() && Person->IsAliveAndUp())
		{
			// With the hands down, so that they count as a witness: the law asks who saw it, the victim too.
			GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->ReportCrime(TEXT("mugging"), Robber.Get(), Person.Get(), Person->GetActorLocation(), 0.6f);
		}
	}
	TickBehavior(DeltaTime);
}

void UBCBrainComponent::GatherFacts()
{
	const auto Set = [this](EBCFact Fact, bool bTrue)
	{
		const uint32 Bit = 1u << static_cast<uint8>(Fact);
		Facts = bTrue ? Facts | Bit : Facts & ~Bit;
	};
	const float Time = Now();
	const EBCCondition Condition = Person->GetCondition();
	if (Enemy.IsValid())
	{
		const IBCCombatantInterface* Theirs = IBCCombatantInterface::Get(Enemy.Get());
		const EBCCondition Other = Theirs ? Theirs->GetCondition() : EBCCondition::Able;
		if (Other != EBCCondition::Able)
		{
			if (Other == EBCCondition::Dead && Current == EBCAIBehavior::Combat)
			{
				Say(TEXT("kill"), 0.35f);
			}
			ArrestTarget = Other == EBCCondition::Dead ? nullptr : Enemy.Get();
			if (Other == EBCCondition::Surrendered || Role == EBCAIRole::Police)
			{
				// Settled. Whoever comes out of jail is not shot at for the old fight.
				Grudges.Remove(TWeakObjectPtr<const AActor>(Enemy.Get()));
			}
			Enemy = nullptr;
			FindEnemy();
		}
	}
	const bool bArmed = !Person->GetWeaponId().IsNone();
	Set(EBCFact::Down, Condition == EBCCondition::Down || Condition == EBCCondition::KnockedOut || Condition == EBCCondition::Dead);
	const IBCCombatantInterface* Mine = GetCombatant();
	// Taken as a hostage, or in the grip of somebody who wrestles.
	Set(EBCFact::Held, Person->GetHeldBy() != nullptr || (Mine && Mine->IsBeingHeld()));
	Set(EBCFact::Commanded, bCommanded);
	Set(EBCFact::Riding, Person->GetRide() != nullptr);
	Set(EBCFact::Surrendering, bSurrendering);
	Set(EBCFact::WillFight, Enemy.IsValid() && (Role != EBCAIRole::Civilian && Role != EBCAIRole::Clerk ? true : bArmed || Bravery > 0.5f) && !(Role == EBCAIRole::Companion && Order == EBCAIOrder::StandDown));
	if (bQuiet && Time >= CowerUntil)
	{
		// They lie still as long as there is a gun about, and not for the rest of their lives.
		bQuiet = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->CountGunsNear(Person->GetActorLocation(), 2000.f) > 0;
		CowerUntil = bQuiet ? Time + 5.f : CowerUntil;
	}
	Set(EBCFact::Cowering, Time < CowerUntil);
	Set(EBCFact::Phoning, bPhoning);
	Set(EBCFact::Panicked, Time < PanicUntil);
	Set(EBCFact::Alerted, Time < AlertUntil);
	Set(EBCFact::Curious, Time < GawkUntil);
	Set(EBCFact::Talking, Time < TalkUntil && TalkPartner.IsValid());
	Set(EBCFact::CanArrest, ArrestTarget.IsValid());
	Set(EBCFact::Ordered, Order == EBCAIOrder::Hold || Order == EBCAIOrder::WatchCrowd || Order == EBCAIOrder::CoverMe);
	Set(EBCFact::HasSeat, bHasSeat);
	Set(EBCFact::HasPost, Role == EBCAIRole::Clerk || (Role == EBCAIRole::Civilian && Person->GetCrowdPerson() == INDEX_NONE && HomeRadius <= 0.f));
	Set(EBCFact::Always, true);

	FriendInNeed = nullptr;
	if (Role == EBCAIRole::Companion)
	{
		// The leader first, then anyone of the gang who is bleeding close by.
		TArray<AActor*> Friends;
		if (Leader.IsValid())
		{
			Friends.Add(Leader.Get());
		}
		TArray<ABCNPCCharacter*> Near;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNear(Person->GetActorLocation(), 3000.f, Near);
		for (ABCNPCCharacter* Other : Near)
		{
			if (Other != Person.Get() && Other->IsGang())
			{
				Friends.Add(Other);
			}
		}
		for (AActor* Friend : Friends)
		{
			const IBCCombatantInterface* Theirs = IBCCombatantInterface::Get(Friend);
			if (Theirs && Theirs->GetCondition() == EBCCondition::Down && DistanceTo(Friend->GetActorLocation()) < 4500.f)
			{
				FriendInNeed = Cast<APawn>(Friend);
				break;
			}
		}
	}
	Set(EBCFact::FriendDown, FriendInNeed.IsValid());
}

EBCAIBehavior UBCBrainComponent::Choose() const
{
	for (const FBCDecisionRow& Row : GetTable(Role))
	{
		if (HasFact(Row.Fact))
		{
			return Row.Behavior;
		}
	}
	return EBCAIBehavior::Idle;
}

EBCAIBehavior UBCBrainComponent::Effective() const
{
	return Current == EBCAIBehavior::MoveTo && bCommanded ? CommandType : Current;
}

bool UBCBrainComponent::IsCalm() const
{
	switch (Current)
	{
	case EBCAIBehavior::Idle:
	case EBCAIBehavior::Stroll:
	case EBCAIBehavior::Work:
	case EBCAIBehavior::Sit:
	case EBCAIBehavior::Talk:
	case EBCAIBehavior::Gawk:
	case EBCAIBehavior::Guard:
	case EBCAIBehavior::Follow:
		return true;
	default:
		return false;
	}
}

void UBCBrainComponent::EndBehavior(EBCAIBehavior Old)
{
	switch (Old)
	{
	case EBCAIBehavior::Combat:
		EndCombat();
		break;
	case EBCAIBehavior::Sit:
		LeaveSeat();
		break;
	case EBCAIBehavior::Cower:
		Person->UnCrouch();
		break;
	case EBCAIBehavior::Gawk:
		if (Person->GetAct() == TEXT("know_him"))
		{
			// Back to the broom, or to nothing.
			Person->ShowAct(ActBefore);
		}
		break;
	case EBCAIBehavior::Revive:
		if (IBCCharacterInterface* Friend = Cast<IBCCharacterInterface>(FriendInNeed.Get()))
		{
			Friend->SetRevivedBy(Person.Get(), false);
		}
		Person->UnCrouch();
		break;
	default:
		break;
	}
}

void UBCBrainComponent::StopThrow()
{
	if (ThrowSince > 0.f)
	{
		ThrowSince = 0.f;
		Person->StopThrow();
	}
}

void UBCBrainComponent::BeginBehavior(EBCAIBehavior Next)
{
	if (!Person.IsValid())
	{
		return;
	}
	// Hit, or frightened away, before the money was in the hand.
	StopThrow();
	EndBehavior(Current);
	Halt();
	ClearFacing();
	if (bSeatFear)
	{
		bSeatFear = false;
		Person->ShowAct(NAME_None);
		bGetsUp = Next != EBCAIBehavior::Sit;
	}
	if (LeanUntil > 0.f)
	{
		LeanUntil = 0.f;
		Person->ShowAct(NAME_None);
	}
	Current = Next;
	BehaviorTime = 0.f;
	Stage = 0;
	StageTime = 0.f;
	Person->SetBehavior(Effective());

	switch (Effective())
	{
	case EBCAIBehavior::Flee:
		Say(TEXT("flee"), 0.9f);
		break;
	case EBCAIBehavior::Cower:
		Person->Crouch();
		Say(TEXT("cower"), 0.9f);
		break;
	case EBCAIBehavior::Phone:
		Say(TEXT("phone"), 0.8f);
		break;
	case EBCAIBehavior::Gawk:
		Say(TEXT("gawk"), 0.5f);
		break;
	case EBCAIBehavior::Combat:
		StartCombat();
		break;
	default:
		break;
	}
}

void UBCBrainComponent::TickBehavior(float DeltaTime)
{
	switch (Effective())
	{
	case EBCAIBehavior::Work: TickWork(DeltaTime); break;
	case EBCAIBehavior::Sit: TickSit(DeltaTime); break;
	case EBCAIBehavior::Talk: TickTalk(DeltaTime); break;
	case EBCAIBehavior::Gawk:
	case EBCAIBehavior::Watch: TickGawk(DeltaTime); break;
	case EBCAIBehavior::Flee: TickFlee(DeltaTime); break;
	case EBCAIBehavior::Phone: TickPhone(DeltaTime); break;
	case EBCAIBehavior::Surrender: TickSurrender(DeltaTime); break;
	case EBCAIBehavior::Guard: TickGuard(DeltaTime); break;
	case EBCAIBehavior::Investigate: TickInvestigate(DeltaTime); break;
	case EBCAIBehavior::Follow: TickFollow(DeltaTime); break;
	case EBCAIBehavior::Ride: TickRide(DeltaTime); break;
	case EBCAIBehavior::Revive: TickRevive(DeltaTime); break;
	case EBCAIBehavior::Arrest: TickArrest(DeltaTime); break;
	case EBCAIBehavior::MoveTo: TickMoveTo(DeltaTime); break;
	case EBCAIBehavior::Combat: TickCombat(DeltaTime); break;
	case EBCAIBehavior::Stroll:
	case EBCAIBehavior::Idle: SmallLife(); break;
	default: break;
	}
}

// ---- moving

void UBCBrainComponent::SetSpeed(float Speed)
{
	WantedSpeed = Speed;
	const IBCCombatantInterface* Combatant = GetCombatant();
	Person->GetCharacterMovement()->MaxWalkSpeed = Speed * (Combatant ? FMath::Clamp(Combatant->GetMoveScale(), 0.2f, 1.f) : 1.f);
}

bool UBCBrainComponent::Go(const FVector& Where, float Speed, float Accept)
{
	ABCNPCController* Mind = GetMind();
	if (!Mind || Person->GetRide() || Person->GetHeldBy())
	{
		return false;
	}
	const EBCAIBehavior Doing = Effective();
	if (Doing != EBCAIBehavior::Combat && Doing != EBCAIBehavior::Arrest)
	{
		// Look where you walk. Fighters look at the enemy instead.
		ClearFacing();
	}
	SetSpeed(Speed);
	EPathFollowingRequestResult::Type Result = Mind->MoveToLocation(Where, Accept, true, true, true, true, nullptr, true);
	if (Result == EPathFollowingRequestResult::Failed)
	{
		// The ground here has no navigation yet: walk straight at it, stepping over kerbs and sliding along walls.
		Result = Mind->MoveToLocation(Where, Accept, true, false, false, true, nullptr, true);
	}
	bMoving = Result == EPathFollowingRequestResult::RequestSuccessful;
	bArrived = Result == EPathFollowingRequestResult::AlreadyAtGoal;
	return Result != EPathFollowingRequestResult::Failed;
}

void UBCBrainComponent::OnMoveDone(bool bSuccess)
{
	bMoving = false;
	bArrived = bSuccess;
}

void UBCBrainComponent::Halt()
{
	if (ABCNPCController* Mind = GetMind())
	{
		Mind->StopMovement();
	}
	bMoving = false;
	bArrived = false;
}

void UBCBrainComponent::FaceActor(const AActor* Other)
{
	if (ABCNPCController* Mind = GetMind())
	{
		Mind->SetFocus(const_cast<AActor*>(Other), EAIFocusPriority::Gameplay);
	}
	Person->GetCharacterMovement()->bOrientRotationToMovement = false;
	Person->GetCharacterMovement()->bUseControllerDesiredRotation = true;
}

void UBCBrainComponent::FacePoint(const FVector& Point)
{
	if (ABCNPCController* Mind = GetMind())
	{
		Mind->SetFocalPoint(Point, EAIFocusPriority::Gameplay);
	}
	Person->GetCharacterMovement()->bOrientRotationToMovement = false;
	Person->GetCharacterMovement()->bUseControllerDesiredRotation = true;
}

void UBCBrainComponent::ClearFacing()
{
	if (ABCNPCController* Mind = GetMind())
	{
		Mind->ClearFocus(EAIFocusPriority::Gameplay);
	}
	Person->GetCharacterMovement()->bOrientRotationToMovement = true;
	Person->GetCharacterMovement()->bUseControllerDesiredRotation = false;
	Person->SetAimingPose(false);
}

void UBCBrainComponent::TurnTo(float Yaw, float DeltaTime)
{
	if (DeltaTime > 0.08f)
	{
		// Called a few times a second: leave the turning to character movement, which runs every frame.
		FacePoint(Person->GetActorLocation() + FRotator(0.0, Yaw, 0.0).Vector() * 400.0);
		return;
	}
	const FRotator Rotation = Person->GetActorRotation();
	Person->SetActorRotation(FRotator(0.0, FMath::FInterpTo(Rotation.Yaw, Rotation.Yaw + FMath::FindDeltaAngleDegrees(Rotation.Yaw, static_cast<double>(Yaw)), DeltaTime, 5.f), 0.0));
}

bool UBCBrainComponent::Say(FName Event, float Chance, const TMap<FString, FString>& Words)
{
	static const TSet<FName> Idle = { TEXT("idle"), TEXT("greet"), TEXT("greet_night"), TEXT("greet_warm"), TEXT("rain"), TEXT("storm"), TEXT("cold"), TEXT("heat"), TEXT("fog"), TEXT("dust"), TEXT("preach"), TEXT("vendor"),
		TEXT("beg"), TEXT("sale"), TEXT("cheer"), TEXT("kill"), TEXT("calm") };
	static const TSet<FName> Fear = { TEXT("flee"), TEXT("cower"), TEXT("phone"), TEXT("body"), TEXT("nearmiss") };
	static const TSet<FName> Remark = { TEXT("gawk"), TEXT("bump"), TEXT("horn"), TEXT("mask"), TEXT("followed") };
	if (!Person.IsValid() || (Idle.Contains(Event) && Now() < ShockedUntil))
	{
		// Whoever has just seen somebody die has nothing to chat about.
		return false;
	}
	const bool bCivilian = Person->GetFaction() == EBCAIFaction::Civilian;
	const EBCVoiceRank Rank = Idle.Contains(Event) ? EBCVoiceRank::Talk : bCivilian && Fear.Contains(Event) ? EBCVoiceRank::Fear : bCivilian && Remark.Contains(Event) ? EBCVoiceRank::Call : EBCVoiceRank::Direct;
	// Asked before the line is chosen: a line that nobody hears is not used up.
	if (FMath::FRand() >= Chance || !GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->MayAsk(Person.Get(), Rank))
	{
		return false;
	}
	if (Rank == EBCVoiceRank::Fear && (Event == TEXT("flee") || Event == TEXT("cower")) && FMath::FRand() < 0.35f)
	{
		return Person->SayAs(Rank, FString());
	}
	FString Line = BCBarks::Pick(Person.Get(), Event, Words);
	if (bCivilian && Rank < EBCVoiceRank::Direct && BCTestMap::IsTownGame(GetWorld()) && !BCVoiceLines::FindKind(Line, Person->GetVoiceKind()))
	{
		// Not recorded yet (assets-src/audio/sixth-lines.mjs): the nearest thing that is.
		const FName Instead = Event == TEXT("phone") ? FName(TEXT("flee")) : Event == TEXT("body") ? FName(TEXT("gawk")) : FName();
		Line = Instead.IsNone() ? FString() : BCBarks::Pick(Person.Get(), Instead, Words);
	}
	return (!Line.IsEmpty() || Rank == EBCVoiceRank::Fear) && Person->SayAs(Rank, Line);
}

// ---- calm life

bool UBCBrainComponent::FindWall()
{
	const FVector Chest = Person->GetActorLocation() + FVector(0.0, 0.0, 35.0);
	const double First = FMath::FRandRange(0.f, 360.f);
	for (int32 Side = 0; Side < 5; ++Side)
	{
		const FVector Way = FRotator(0.0, First + Side * 72.0, 0.0).Vector();
		FHitResult Wall;
		FHitResult Knees;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLean), false, Person.Get());
		if (!GetWorld()->LineTraceSingleByChannel(Wall, Chest, Chest + Way * 450.0, ECC_WorldStatic, Query) || FMath::Abs(Wall.ImpactNormal.Z) > 0.1 || Wall.Distance < 40.f)
		{
			continue;
		}
		// Straight at the wall and all the way down: no window, no rail.
		const FVector Low = Wall.ImpactPoint + Wall.ImpactNormal * 40.0 - FVector(0.0, 0.0, 85.0);
		if (!GetWorld()->LineTraceSingleByChannel(Knees, Low, Low - Wall.ImpactNormal * 55.0, ECC_WorldStatic, Query) || FVector::DotProduct(Knees.ImpactNormal, Wall.ImpactNormal) < 0.95)
		{
			continue;
		}
		const FVector Spot = Wall.ImpactPoint + Wall.ImpactNormal * 33.0 - FVector(0.0, 0.0, 35.0);
		if (Go(Spot, 120.f, 8.f))
		{
			LeanYaw = static_cast<float>(Wall.ImpactNormal.Rotation().Yaw);
			LeanUntil = Now() + FMath::FRandRange(45.f, 130.f);
			return true;
		}
	}
	return false;
}

void UBCBrainComponent::NoticeBump()
{
	MakeRoom();
	if (Now() < NextGrumble || bCommanded || !IsCalm() || Person->GetRide() || (Role != EBCAIRole::Civilian && Role != EBCAIRole::Clerk))
	{
		return;
	}
	FBCAIPlayer Player;
	if (!GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Person->GetActorLocation(), Player) || Player.Vehicle || !Player.Character)
	{
		return;
	}
	// Two bodies are 68 cm apart when they touch. Whoever is pushed says so, not whoever is passed.
	const FVector Way = Person->GetActorLocation() - Player.Position;
	if (Way.SizeSquared2D() < FMath::Square(84.0) && FMath::Abs(Way.Z) < 90.0 && FVector::DotProduct(Player.Velocity, Way.GetSafeNormal2D()) > 60.0 && Say(TEXT("bump")))
	{
		NextGrumble = Now() + FMath::FRandRange(20.f, 40.f);
	}
}

void UBCBrainComponent::NoticeFollower(float DeltaTime)
{
	if (Role != EBCAIRole::Civilian || bCommanded || !IsCalm() || bOnChair || Person->GetRide() || Now() < NextFollower || Person->GetVelocity().SizeSquared2D() < FMath::Square(60.0))
	{
		FollowedFor = FMath::Max(0.f, FollowedFor - DeltaTime);
		return;
	}
	FBCAIPlayer Player;
	const bool bNear = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Person->GetActorLocation(), Player) && !Player.Vehicle && !Player.bDown;
	const FVector Back = bNear ? Player.Position - Person->GetActorLocation() : FVector::ZeroVector;
	const bool bBehind = bNear && Back.SizeSquared2D() < FMath::Square(600.0) && FVector::DotProduct(Back.GetSafeNormal2D(), Person->GetActorForwardVector()) < -0.5 && Player.Velocity.SizeSquared2D() > FMath::Square(60.0);
	FollowedFor = bBehind ? FollowedFor + DeltaTime : FMath::Max(0.f, FollowedFor - 2.f * DeltaTime);
	if (FollowedFor > 9.f)
	{
		// Somebody has been walking behind them for nine seconds: they stop, look round and ask.
		FollowedFor = 0.f;
		NextFollower = Now() + 60.f;
		if (!Say(TEXT("followed")))
		{
			// The words for this are not recorded yet, these are.
			Person->SayAs(EBCVoiceRank::Call, TEXT("Hello. Are you looking for somebody?"));
		}
		AlertPosition = Player.Position;
		GawkUntil = Now() + 3.f;
	}
}

void UBCBrainComponent::MakeRoom()
{
	if (Now() < DodgeUntil + 0.4f || bCommanded || !IsCalm() || bOnChair || RiseAge >= 0.f || Person->GetRide() || Person->GetHeldBy() || Person->GetCharacterMovement()->MovementMode != MOVE_Walking)
	{
		return;
	}
	FBCAIPlayer Player;
	if (!GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Person->GetActorLocation(), Player) || Player.Vehicle)
	{
		return;
	}
	// Who is stopped by a body has no speed, only the wish to go on.
	const ACharacter* Pusher = Cast<ACharacter>(Player.Character);
	const UCharacterMovementComponent* Legs = Pusher ? Pusher->GetCharacterMovement() : nullptr;
	const FVector Here = Person->GetActorLocation();
	const FVector Way = Here - Player.Position;
	const FVector Wish = Legs ? Legs->GetCurrentAcceleration().GetSafeNormal2D() : FVector::ZeroVector;
	if (Way.SizeSquared2D() > FMath::Square(86.0) || FMath::Abs(Way.Z) > 90.0 || FVector::DotProduct(Wish, Way.GetSafeNormal2D()) < 0.55)
	{
		return;
	}
	// A step to the side on which they already are; where a wall is, to the other; in a doorway back through it.
	const FVector Side(-Wish.Y, Wish.X, 0.0);
	const double Sign = FVector::DotProduct(Way, Side) >= 0.0 ? 1.0 : -1.0;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCMakeRoom), false, Person.Get());
	for (const FVector& Where : { Side * Sign, Side * -Sign, Wish })
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Here, Here + Where * 105.0, ECC_Pawn, Params))
		{
			DodgeDirection = Where;
			DodgeSpeed = 140.f;
			DodgeFrom = 0.f;
			bDives = false;
			DodgeUntil = Now() + 0.6f;
			return;
		}
	}
}

void UBCBrainComponent::OnSold()
{
	// Not at every loaf: a player who buys six things hears it once or twice.
	if (Now() > NextSale && !bCommanded && IsCalm() && Say(TEXT("sale"), 0.8f))
	{
		NextSale = Now() + FMath::FRandRange(25.f, 45.f);
	}
}

void UBCBrainComponent::SmallLife()
{
	if (Now() > GawkUntil && Person->GetAct() == TEXT("know_him"))
	{
		// Something else came between.
		Person->ShowAct(ActBefore);
	}
	if (LeanUntil > 0.f)
	{
		if (Now() > LeanUntil)
		{
			LeanUntil = 0.f;
			Person->ShowAct(NAME_None);
		}
		else if (!bMoving && !bArrived)
		{
			// Something stood in the way: nobody leans on air.
			LeanUntil = 0.f;
		}
		else if (!bMoving)
		{
			TurnTo(LeanYaw, 0.1f);
			Person->ShowAct(TEXT("lean"));
		}
		return;
	}
	if (Current == EBCAIBehavior::Idle && !bCommanded)
	{
		const FName Act = Person->GetAct();
		if (!Act.IsNone() && !bHasSeat && Now() > NextWish)
		{
			// What is done sitting wants a chair.
			NextWish = Now() + 12.f;
			const FBCActForm* Form = BCNPCActs::Find(Act);
			if (Form && !*Form->Stand && *Form->Sit)
			{
				FindSeat(true);
				return;
			}
		}
		else if (Act.IsNone() && Role == EBCAIRole::Civilian && !Person->IsFemale() && Now() > NextLean)
		{
			const bool bFirst = NextLean <= 0.f;
			NextLean = Now() + FMath::FRandRange(50.f, 260.f);
			if (!bFirst && Person->GetCrowdPerson() == INDEX_NONE && FindWall())
			{
				return;
			}
		}
	}
	if (Now() < NextSmallLife)
	{
		if (Now() > NextSeatSearch)
		{
			NextSeatSearch = Now() + FMath::FRandRange(40.f, 120.f);
			FindSeat();
		}
		return;
	}
	NextSmallLife = Now() + FMath::FRandRange(12.f, 40.f);
	FBCAIPlayer Player;
	if (GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Person->GetActorLocation(), Player) && DistanceTo(Player.Position) < 800.f && !Player.Vehicle)
	{
		const float Hour = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->GetHour();
		if (Person->GetSpawn().Trade == TEXT("vendor"))
		{
			if (Now() > NextHello && Say(TEXT("vendor"), 0.7f))
			{
				NextHello = Now() + FMath::FRandRange(50.f, 110.f);
			}
		}
		else if (Person->GetSpawn().Look == TEXT("hobo"))
		{
			if (Now() > NextHello && Say(TEXT("beg"), 0.7f))
			{
				NextHello = Now() + FMath::FRandRange(90.f, 180.f);
			}
		}
		else if (Person->GetSpawn().Look == TEXT("preacher"))
		{
			if (Now() > NextHello && Say(TEXT("preach"), 0.7f))
			{
				NextHello = Now() + FMath::FRandRange(60.f, 120.f);
			}
		}
		else
		{
			// One word to somebody who comes by, about the weather if there is any, then quiet for some minutes.
			const FName Sky = BCBarks::Look(Person.Get()).Weather;
			const FName About = Sky == TEXT("duststorm") ? FName(TEXT("dust")) : Sky == TEXT("snow") ? FName(TEXT("cold")) : Sky;
			const FName Hello = Hour > 20.f || Hour < 5.f ? TEXT("greet_night") : TEXT("greet");
			if (Now() > NextHello && Say(!About.IsNone() && FMath::FRand() < 0.4f ? About : Hello, 0.35f))
			{
				NextHello = Now() + FMath::FRandRange(240.f, 420.f);
			}
		}
	}
}

void UBCBrainComponent::TickStroll(float DeltaTime)
{
	const int32 CrowdPerson = Person->GetCrowdPerson();
	if (CrowdPerson != INDEX_NONE)
	{
		// The crowd plan goes on; walking along with it makes the way back into the crowd invisible.
		UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
		FBCCrowdSample Here;
		if (!Crowd->Evaluate(CrowdPerson, Crowd->GetTime(), Here))
		{
			// The walk is over. Somebody who was held up on the way still goes to a door first instead of vanishing in the street.
			const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
			const int32 Door = Graph->FindNearestDoor(Person->GetActorLocation(), 9000.f);
			GoInsideBy = GoInsideBy > 0.f ? GoInsideBy : Now() + 60.f;
			if (Door == INDEX_NONE || DistanceTo(Graph->GetDoors()[Door].Position) < 260.f || Now() > GoInsideBy)
			{
				bGoneInside = true;
			}
			else if (!bMoving)
			{
				Go(Graph->GetDoors()[Door].Position, 145.f, 150.f);
			}
			return;
		}
		FBCCrowdSample Ahead;
		if (!Crowd->Evaluate(CrowdPerson, Crowd->GetTime() + 0.8f, Ahead))
		{
			Ahead = Here;
		}
		const float Behind = DistanceTo(Here.Position);
		if (Behind > 700.f)
		{
			// Frightened off or shoved away: take a real path back.
			if (!bMoving)
			{
				Go(Ahead.Position, 210.f, 100.f);
			}
			return;
		}
		if (bMoving)
		{
			Halt();
		}
		const FVector Way = (Ahead.Position - Person->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
		const double Length = Way.Size();
		const TArray<FBCStreetSpot>& Spots = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetSpots();
		// A bench keeps the body away from its middle.
		const bool bBench = Spots.IsValidIndex(Here.Spot) && Spots[Here.Spot].Kind == EBCSpotKind::Sit;
		if (Here.Speed <= 0.f && Length < (bBench ? 110.0 : 45.0))
		{
			TurnTo(Here.Yaw, DeltaTime);
			if (Spots.IsValidIndex(Here.Spot))
			{
				const EBCSpotKind Kind = Spots[Here.Spot].Kind;
				if (Kind == EBCSpotKind::Sit)
				{
					// What they do there, the paper, the fan or a nap, is chosen by who they are and the hour.
					SitAt(FTransform(FRotator(0.0, Here.Yaw, 0.0), FVector(Here.Position.X, Here.Position.Y, Person->GetActorLocation().Z - 90.0)), FMath::Max(4.f, Crowd->GetStayLeft(CrowdPerson)));
				}
				else if (Kind == EBCSpotKind::Horse)
				{
					if (GetWorld()->GetTimeSeconds() > NextHorseLook)
					{
						NextHorseLook = GetWorld()->GetTimeSeconds() + 2.0;
						TArray<FOverlapResult> Near;
						FCollisionObjectQueryParams Bodies;
						Bodies.AddObjectTypesToQuery(ECC_Pawn);
						Bodies.AddObjectTypesToQuery(ECC_WorldDynamic);
						Bodies.AddObjectTypesToQuery(ECC_Vehicle);
						GetWorld()->OverlapMultiByObjectType(Near, Person->GetActorLocation() + Person->GetActorForwardVector() * 60.0, FQuat::Identity, Bodies, FCollisionShape::MakeSphere(110.f));
						const bool bHorse = Near.ContainsByPredicate([](const FOverlapResult& Entry) { return Entry.GetActor() && Entry.GetActor()->ActorHasTag(TEXT("Horse")); });
						Person->ShowAct(bHorse ? Spots[Here.Spot].Act : FName());
					}
				}
				else if (Kind == EBCSpotKind::Lean || (Kind == EBCSpotKind::Door && !Person->IsFemale()))
				{
					const float Clock = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->GetHour();
					Person->ShowAct(Kind == EBCSpotKind::Lean ? FName(TEXT("lean")) : Clock < 10.f ? FName(TEXT("sweep")) : FName());
				}
			}
			return;
		}
		if (!Person->GetAct().IsNone())
		{
			Person->ShowAct(NAME_None);
		}
		SetSpeed(FMath::Clamp(static_cast<float>(Length / 0.8), 60.f, 260.f));
		FVector Heading = Way / FMath::Max(Length, 1.0);
		FBCAIPlayer Near;
		if (GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Person->GetActorLocation(), Near) && !Near.Vehicle)
		{
			// Round a player who stands in the way, two steps before they touch, instead of walking on the spot against them.
			const FVector To = (Near.Position - Person->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
			const double Off = To.Size();
			const FVector Side(-Heading.Y, Heading.X, 0.0);
			if (Off > 1.0 && Off < 210.0 && FVector::DotProduct(To / Off, Heading) > 0.35)
			{
				Heading = (Heading + Side * ((FVector::DotProduct(To, Side) > 0.0 ? -1.0 : 1.0) * FMath::GetMappedRangeValueClamped(FVector2D(80.0, 210.0), FVector2D(1.6, 0.35), Off))).GetSafeNormal2D();
			}
		}
		Person->AddMovementInput(Heading, 1.f);
		return;
	}
	// Everybody else keeps within reach of home, or of where they have ended up.
	if (!bMoving && DistanceTo(Home) > HomeRadius + 3000.f)
	{
		Home = Person->GetActorLocation();
	}
	if (bMoving || HomeRadius <= 0.f)
	{
		return;
	}
	if (Stage == 0)
	{
		Stage = 1;
		StageTime = -FMath::FRandRange(1.f, 9.f);
	}
	if (StageTime > 0.f)
	{
		Stage = 0;
		FNavLocation Place;
		const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (Navigation && Navigation->GetRandomReachablePointInRadius(Home, HomeRadius, Place))
		{
			Go(Place.Location, FMath::FRandRange(115.f, 150.f));
		}
		else
		{
			const FVector2D Offset = FMath::RandPointInCircle(HomeRadius);
			Go(Home + FVector(Offset.X, Offset.Y, 0.0), 130.f);
		}
	}
}

void UBCBrainComponent::TickWork(float DeltaTime)
{
	SmallLife();
	if (Stage == 0)
	{
		if (DistanceTo(Home) > 90.f)
		{
			if (!bMoving && !Go(Home, 140.f, 30.f))
			{
				Stage = 1;
			}
			return;
		}
		Stage = 1;
		StageTime = 0.f;
	}
	TurnTo(HomeYaw, DeltaTime);
	if (HomeRadius > 60.f && StageTime > WorkPause)
	{
		// To the shelf or the back of the shop, and back.
		const FVector2D Offset = FMath::RandPointInCircle(HomeRadius);
		Go(Home + FVector(Offset.X, Offset.Y, 0.0), 130.f, 40.f);
		// Not everybody in the shop every fourteen seconds
		WorkPause = FMath::FRandRange(22.f, 75.f);
		Stage = 2;
		StageTime = 0.f;
	}
	if (Stage == 2 && (!bMoving || StageTime > 9.f) && StageTime > 5.f)
	{
		Stage = 0;
	}
}

void UBCBrainComponent::SitAt(const FTransform& Seat, float Seconds)
{
	SeatTransform = Seat;
	SeatFor = Seconds;
	bHasSeat = true;
	ThinkTimer = 0.f;
}

void UBCBrainComponent::FindSeat(bool bWanted)
{
	if (Role != EBCAIRole::Civilian || Person->GetCrowdPerson() != INDEX_NONE || bHasSeat || (Nosiness > 0.6f && !bWanted))
	{
		return;
	}
	const float Reach = FMath::Max(HomeRadius, 900.f);
	if (UBCBuildingService* Buildings = UBCBuildingService::Get(this))
	{
		FBCBuildingMarker Marker;
		if (Buildings->FindNearestMarker(Person->GetActorLocation(), TEXT("seat"), Reach, Marker) && Buildings->ReserveMarker(Marker.Id, Person.Get()))
		{
			SeatMarker = Marker.Id;
			FTransform Place = Marker.Transform;
			Place.AddToTranslation(FVector(0.0, 0.0, -45.0));	// from the seat to the floor
			SitAt(Place, bWanted ? 900.f : 40.f + Nosiness * 100.f);
			return;
		}
	}
	if (USmartObjectSubsystem* Objects = USmartObjectSubsystem::GetCurrent(GetWorld()))
	{
		FSmartObjectRequest Request;
		Request.QueryBox = FBox::BuildAABB(Person->GetActorLocation(), FVector(Reach, Reach, 250.0));
		const FSmartObjectRequestResult Found = Objects->FindSmartObject(Request, FConstStructView());
		const TOptional<FTransform> Place = Found.IsValid() ? Objects->GetSlotTransform(Found) : TOptional<FTransform>();
		if (Place.IsSet())
		{
			SeatClaim = Objects->MarkSlotAsClaimed(Found.SlotHandle, ESmartObjectClaimPriority::Normal, FConstStructView());
			if (SeatClaim.IsValid())
			{
				SitAt(Place.GetValue(), 40.f + Nosiness * 100.f);
			}
		}
	}
}

void UBCBrainComponent::LeaveSeat()
{
	if (!SeatMarker.IsNone())
	{
		if (UBCBuildingService* Buildings = UBCBuildingService::Get(this))
		{
			Buildings->ReleaseMarker(SeatMarker, Person.Get());
		}
		SeatMarker = NAME_None;
	}
	if (SeatClaim.IsValid())
	{
		if (USmartObjectSubsystem* Objects = USmartObjectSubsystem::GetCurrent(GetWorld()))
		{
			Objects->MarkSlotAsFree(SeatClaim);
		}
		SeatClaim.Invalidate();
	}
	bHasSeat = false;
	if (Person.IsValid() && !Person->GetRide() && !Person->GetHeldBy() && Person->GetCharacterMovement()->MovementMode == MOVE_None && Person->IsAliveAndUp())
	{
		if (RiseAge >= 0.f)
		{
			return;
		}
		if (bOnChair)
		{
			// How, is decided when it is known what comes next: TickRise.
			bGetsUp = true;
			return;
		}
		Person->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
}

void UBCBrainComponent::TickSit(float DeltaTime)
{
	const FVector Seat = SeatTransform.GetLocation();
	if (Stage == 0)
	{
		if (DistanceTo(Seat) < 100.f)
		{
			// Onto the chair itself: no walking until they get up again.
			Halt();
			Stage = 1;
			StageTime = 0.f;
			Person->GetCharacterMovement()->SetMovementMode(MOVE_None);
			bOnChair = true;
			Person->SetActorLocationAndRotation(Seat + FVector(0.0, 0.0, 90.0), FRotator(0.0, SeatTransform.Rotator().Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		else if (!bMoving && StageTime < 1.f)
		{
			Go(Seat, 135.f, 60.f);
		}
		else if ((!bMoving && StageTime > 2.f) || StageTime > 25.f)
		{
			LeaveSeat();
		}
		return;
	}
	if (Now() < TalkUntil || TalksSeated(Choose()))
	{
		// Not in the middle of a sentence
		StageTime = FMath::Min(StageTime, FMath::Max(0.f, SeatFor - 3.f));
		return;
	}
	SmallLife();
	if (StageTime > SeatFor)
	{
		LeaveSeat();
	}
}

void UBCBrainComponent::OnTalkedTo(APawn* By)
{
	TalkPartner = By;
	Person->AnswerTo(By);
	TalkUntil = Now() + 7.f;
	Talks = Now() - TalkedAt > 120.f ? 1 : Talks + 1;
	TalkedAt = Now();
	if (Role == EBCAIRole::Police)
	{
		// On his way to the next stop the marshal answered over his shoulder. He stops, turns round, and goes on after some seconds (UBCMarshalSubsystem::Walk).
		DropSoftCommand();
	}
	// They stop with the next frame, not with the next thought.
	ThinkTimer = 0.f;
	SetComponentTickInterval(0.f);
	if (IsCalm() && !bOnChair)
	{
		Halt();
	}
	if (const IBCHearingInterface* Ears = IBCHearingInterface::Get(this); Ears && !Ears->CanHear(Person.Get()))
	{
		static const TCHAR* const Loud[] = { TEXT("I can't hear you! My ears are ringing!"), TEXT("Please speak louder! I can't hear anything!"), TEXT("The noise has hurt my ears! Wait a minute!") };
		Person->Say(FString(Loud[Talks % 3]));
		return;
	}
	if (const ABCPlayerState* Asker = By ? By->GetPlayerState<ABCPlayerState>() : nullptr)
	{
		// Whoever they were talking to before: one conversation at a time, or its page would come back after this one.
		UBCMindSubsystem* Others = GetWorld()->GetSubsystem<UBCMindSubsystem>();
		if (Others && Others->GetTalkPartner(Asker->CastId) && Others->GetTalkPartner(Asker->CastId) != Person.Get())
		{
			Others->EndTalk(Asker->CastId);
		}
		IBCLifePlayerInterface* Residents = IBCLifePlayerInterface::Get(Asker);
		if (Residents && !Residents->GetTalk().Resident.IsNone() && Residents->GetTalk().Person != Person.Get())
		{
			Residents->RequestEndTalk();
		}
	}
	if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
	{
		// Named residents know the player and have their own things to say.
		if (Life->TalkTo(Person.Get(), By))
		{
			return;
		}
	}
	if (UBCMindSubsystem* Minds = GetWorld()->GetSubsystem<UBCMindSubsystem>())
	{
		// Criminals, newcomers, and strangers who are asked twice have a mind of their own.
		if ((Role == EBCAIRole::Civilian || Role == EBCAIRole::Gunman) && Minds->TalkTo(Person.Get(), By, Talks))
		{
			return;
		}
	}
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	TMap<FString, FString> Words;
	Words.Add(TEXT("{o}"), Perception->GetOutlawName(By));
	Words.Add(TEXT("{town}"), Perception->GetTownName(Person->GetActorLocation()));
	const float Warm = GetSympathy();
	const float Heat = Perception->GetHeat(By);
	if (Role != EBCAIRole::Civilian && Role != EBCAIRole::Clerk)
	{
		// With the police behind them nobody talks of shoes and coffee.
		Person->Say(BCBarks::Answer(Person.Get(), Role != EBCAIRole::Companion ? TEXT("greet") : Heat >= 1.f ? TEXT("follow") : TEXT("idle"), Words));
		return;
	}
	// The small game has no fame: nobody there offers a barn or half the price for nothing.
	const bool bTown = BCTestMap::IsLeftOut(GetWorld(), TEXT("strangers"));
	const bool bAfraid = SawCrimeOf.Contains(By) || (HasSeen(By) && Heat >= 1.f);
	FName Event = TEXT("gossip");
	if (bAfraid)
	{
		// They saw the shot, or stood at the till that was robbed. Not "Hello. What would you like?"
		Event = TEXT("greet_cold");
	}
	else if (bTown && Talks > 3)
	{
		Event = TEXT("bye");
		TalkUntil = Now() + 2.5f;
	}
	else if (Warm < 0.3f)
	{
		Event = TEXT("greet_cold");
	}
	else if (Talks == 1)
	{
		Event = !bTown && HasSeen(By) && Warm > 0.55f ? TEXT("greet_warm") : TEXT("greet");
	}
	else if (Talks == 2 && (!bTown || Heat >= 0.5f))
	{
		// Where the police are is news only for somebody they are looking for.
		FVector Where;
		const int32 Lawmen = Perception->CountLaw(Person->GetActorLocation(), 16000.f, Where);
		Words.Add(TEXT("{n}"), Lawmen > 1 ? FString::FromInt(Lawmen) : TEXT("one or two"));
		Words.Add(TEXT("{dir}"), UBCPerceptionSubsystem::GetCompass(Person->GetActorLocation(), Where));
		Event = Lawmen > 0 ? TEXT("tip_law") : TEXT("tip_clear");
	}
	else if (Talks > 6)
	{
		Event = TEXT("bye");
		TalkUntil = Now() + 1.5f;
	}
	Person->Say(BCBarks::Answer(Person.Get(), Event, Words));
}

bool UBCBrainComponent::TalksSeated(EBCAIBehavior Wanted) const
{
	return bOnChair && RiseAge < 0.f && !bGetsUp && Current == EBCAIBehavior::Sit && (Wanted == EBCAIBehavior::Talk || (Wanted == EBCAIBehavior::MoveTo && bCommanded && CommandType == EBCAIBehavior::Talk));
}

void UBCBrainComponent::TickTalk(float DeltaTime)
{
	if (TalkPartner.IsValid())
	{
		// First the head, that is FBCNPCLife::Look. The body comes after, and not at all for somebody who stands nearly before them.
		const FVector Way = (TalkPartner->GetActorLocation() - Person->GetActorLocation()).GetSafeNormal2D();
		if (BehaviorTime > 0.18f && FVector::DotProduct(Way, Person->GetActorForwardVector()) < 0.87)
		{
			FaceActor(TalkPartner.Get());
		}
		if (DistanceTo(TalkPartner->GetActorLocation()) > 450.f)
		{
			TalkUntil = 0.f;
		}
	}
}

void UBCBrainComponent::TickGawk(float DeltaTime)
{
	if (Stage == 0)
	{
		if (CommandFocus.IsValid() && bCommanded)
		{
			FaceActor(CommandFocus.Get());
		}
		else if (Person->GetAct() == TEXT("know_him"))
		{
			// Not a step towards them, and no staring.
			ClearFacing();
			return;
		}
		else
		{
			FacePoint(AlertPosition);
		}
		if (StageTime > 1.4f && Nosiness > 0.6f && !bCommanded && DistanceTo(AlertPosition) > 2500.f)
		{
			// The nosy ones go and see, but not too close.
			Stage = 1;
			ClearFacing();
			const FVector Back = (Person->GetActorLocation() - AlertPosition).GetSafeNormal2D();
			Go(AlertPosition + Back * 1400.0, 160.f, 200.f);
			GawkUntil = Now() + 12.f;
		}
	}
	else if (!bMoving)
	{
		FacePoint(AlertPosition);
	}
}

// ---- fear

void UBCBrainComponent::TickFlee(float DeltaTime)
{
	if (Fright.IsValid())
	{
		FrightPosition = Fright->GetActorLocation();
	}
	const FVector Here = Person->GetActorLocation();
	const float Distance = DistanceTo(FrightPosition);
	const float Speed = 400.f + Bravery * 60.f + Nosiness * 60.f;
	if (Stage == 0)
	{
		Stage = 1;
		StageTime = 0.f;
		// The nearest door that does not lie towards the danger, else simply away.
		const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
		const FVector Away = (Here - FrightPosition).GetSafeNormal2D();
		const int32 Door = Graph && Person->GetCrowdPerson() != INDEX_NONE ? Graph->FindNearestDoor(Here + Away * 1500.0, 4500.f) : INDEX_NONE;
		if (Door != INDEX_NONE && FVector::DotProduct(Graph->GetDoors()[Door].Position - Here, Away) > -200.0 && Go(Graph->GetDoors()[Door].Position, Speed, 120.f))
		{
			Stage = 2;
			return;
		}
	}
	if (Stage == 2)
	{
		if (bArrived || (!bMoving && StageTime > 1.f) || StageTime > 25.f)
		{
			if (Distance > 1200.f && StageTime < 25.f)
			{
				bGoneInside = true;
			}
			else
			{
				Stage = 1;
			}
		}
		return;
	}
	if (!bMoving || StageTime > 5.f)
	{
		StageTime = 0.f;
		if (Distance > 6000.f)
		{
			PanicUntil = FMath::Min(PanicUntil, Now() + 1.5f);
			Say(TEXT("calm"), 0.4f);
			return;
		}
		// Try a fan of directions and take the clearest one.
		const FVector Away = (Here - FrightPosition).GetSafeNormal2D();
		double Best = -1.0e9;
		FVector Goal = Here + Away * 2500.0;
		for (const double Turn : {0.0, 30.0, -30.0, 60.0, -60.0, 90.0, -90.0})
		{
			const FVector Direction = Away.RotateAngleAxis(Turn + FMath::FRandRange(-8.0, 8.0), FVector::UpVector);
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFlee), false, Person.Get());
			const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Here, Here + Direction * 1200.0, ECC_WorldStatic, Params);
			const double Score = (bBlocked ? Hit.Distance : 1200.0) - FMath::Abs(Turn) * 6.0;
			if (Score > Best)
			{
				Best = Score;
				Goal = Here + Direction * FMath::FRandRange(1900.0, 3200.0);
			}
		}
		Go(Goal, Speed, 150.f);
	}
}

bool UBCBrainComponent::RunToPhone(const FVector& Location)
{
	if (!Person->IsAliveAndUp() || Person->GetHeldBy() || bSurrendering || bCommanded || bQuiet || Role == EBCAIRole::Companion)
	{
		return false;
	}
	bPhoning = true;
	PhoneLocation = Location;
	CowerUntil = 0.f;
	return true;
}

void UBCBrainComponent::TickPhone(float DeltaTime)
{
	if (Stage == 0)
	{
		if (!bMoving && StageTime < 1.f)
		{
			if (!Go(PhoneLocation, 440.f, 110.f))
			{
				bPhoning = false;
			}
		}
		else if (!bMoving && DistanceTo(PhoneLocation) < 260.f)
		{
			Stage = 1;
			StageTime = 0.f;
			FacePoint(PhoneLocation);
			Say(TEXT("phone_talk"));
		}
		else if (!bMoving || StageTime > 90.f)
		{
			bPhoning = false;	// No way there.
		}
		return;
	}
	if (StageTime > 9.f)
	{
		// The law module tells us when it has heard enough. Without it the call simply ends.
		if (!IBCLawInterface::Get(this))
		{
			if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
			{
				Events->Broadcast(BCAITags::Report, Fright.Get(), Person.Get(), FrightPosition, TEXT("report"), 1.f);
			}
		}
		bPhoning = false;
		PanicUntil = Now() + 8.f;
	}
}

void UBCBrainComponent::OnWitnessEvent(EBCWitnessEvent Event)
{
	switch (Event)
	{
	case EBCWitnessEvent::Shocked:
		AlertPosition = FrightPosition;
		GawkUntil = Now() + 1.2f;
		break;
	case EBCWitnessEvent::Dialling:
		Say(TEXT("phone_talk"));
		break;
	case EBCWitnessEvent::LineDead:
		Say(TEXT("phone_dead"));
		bPhoning = false;
		PanicUntil = Now() + 12.f;
		break;
	case EBCWitnessEvent::Reported:
		bPhoning = false;
		PanicUntil = Now() + 8.f;
		break;
	case EBCWitnessEvent::Silenced:
		bPhoning = false;
		bQuiet = true;
		CowerUntil = Now() + 60.f;
		break;
	default:
		break;
	}
}

float UBCBrainComponent::GetWitnessNerve() const
{
	return FMath::Clamp(Nosiness * 0.6f + Bravery * 0.4f - (GetSympathy() - 0.5f) * 0.7f, 0.f, 1.f);
}

float UBCBrainComponent::GetSympathy() const
{
	return FMath::Clamp(GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->GetPublicSympathy(Person.IsValid() ? Person->GetActorLocation() : FVector::ZeroVector) + Sympathy, 0.f, 1.f);
}

void UBCBrainComponent::OnThreatened(APawn* By)
{
	if (By)
	{
		DropSoftCommand();
		if (Role == EBCAIRole::Civilian || Role == EBCAIRole::Clerk)
		{
			// Whoever had a gun in the face does not say hello afterwards.
			SawCrimeOf.Add(By);
		}
	}
	if (!By || bCommanded || bSurrendering || Role == EBCAIRole::Companion || Person->GetHeldBy() || !Person->IsAliveAndUp() || Now() < NextThreatRoll || Current == EBCAIBehavior::Combat)
	{
		return;
	}
	NextThreatRoll = Now() + 2.5f;
	if (Role == EBCAIRole::Civilian && !Person->GetRide() && (Person->IsRobbed() || Person->IsChild()))
	{
		// Nothing to be had here: they run.
		Fright = By;
		FrightPosition = By->GetActorLocation();
		PanicUntil = Now() + 14.f;
		ThinkTimer = 0.f;
		return;
	}
	Fright = By;
	FrightPosition = By->GetActorLocation();
	if (Person->GetRide())
	{
		// At the wheel: raise the hands and get out when the car stands still, else keep driving.
		if (Role == EBCAIRole::Civilian && Person->GetRide()->GetVelocity().Size() < 350.0)
		{
			Person->Say(BCBarks::Driver(Person.Get(), TEXT("scared")));
			Person->SetVehicle(nullptr, INDEX_NONE);
			PanicUntil = Now() + 20.f;
			ThinkTimer = 0.f;
		}
		return;
	}
	const bool bArmed = BCAI::FindGun(Person->GetWeaponId()) != nullptr;
	float Fight = 0.f;
	float Run = 0.12f;
	switch (Role)
	{
	case EBCAIRole::Civilian:
	case EBCAIRole::Clerk:
		// Whose own store it is may reach for the gun. In the street nobody shoots because of a gun they see.
		Fight = Role == EBCAIRole::Clerk && bArmed && !IsAnotherFighting() ? Bravery * 0.45f : 0.f;
		Run = Role == EBCAIRole::Clerk ? 0.05f : 0.08f;
		break;
	case EBCAIRole::Guard:
		Fight = 0.25f + Bravery * 0.4f;
		break;
	default:
		Fight = 0.55f + Bravery * 0.4f;
		break;
	}
	// Several guns settle an argument, and some outlaws command a room better than others.
	const IBCAITarget* Target = Cast<IBCAITarget>(By);
	const float Control = Target ? FMath::Max(Target->GetCastMod(TEXT("crowdControl")), 0.2f) : 1.f;
	const int32 Guns = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->CountGunsNear(Person->GetActorLocation(), 1400.f);
	Fight *= (Guns > 1 ? 0.65f : 1.f) / Control;
	Run *= (GetSympathy() > 0.6f ? 0.4f : 1.f) / Control;
	const float Roll = FMath::FRand();
	if (Roll < Fight)
	{
		Provoke(By);
	}
	else if (Roll < Fight + Run && DistanceTo(By->GetActorLocation()) > 350.f)
	{
		PanicUntil = Now() + 14.f;
	}
	else if (Role == EBCAIRole::Civilian && DistanceTo(By->GetActorLocation()) > 800.f && FMath::FRand() < 0.12f)
	{
		CowerUntil = Now() + FMath::FRandRange(8.f, 16.f);
	}
	else
	{
		GiveUp(By);
	}
	ThinkTimer = 0.f;
}

void UBCBrainComponent::GiveUp(AActor* To)
{
	if (bSurrendering)
	{
		return;
	}
	bSurrendering = true;
	CalmSince = Now();
	Fright = To;
	Say(Role == EBCAIRole::Civilian || Role == EBCAIRole::Clerk ? TEXT("plead") : TEXT("surrender"));
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		if (Combatant->GetCondition() == EBCCondition::Able)
		{
			Combatant->Surrender(To);
		}
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCAITags::Surrender, To, Person.Get(), Person->GetActorLocation(), Person->GetPersonId());
	}
}

void UBCBrainComponent::TickRise(float DeltaTime)
{
	constexpr float RiseSeconds = 1.3f;
	// The same in _rise of assets-src/characters/clips.py: from the chair to the place where the feet are.
	constexpr double RiseWay = 55.0;
	UCharacterMovementComponent* Legs = Person->GetCharacterMovement();
	const bool bCannot = !Person->IsAliveAndUp() || Person->IsFallen() || Person->GetRide() || Person->GetHeldBy();
	if (bCannot || (bOnChair && Legs->MovementMode != MOVE_None))
	{
		// Shot, taken as a shield or put somewhere else: that has its own way.
		if (RiseAge >= 0.f || bSeatFear)
		{
			Person->ShowAct(NAME_None);
			if (!bCannot)
			{
				Legs->SetMovementMode(MOVE_Walking);
			}
		}
		bOnChair = bGetsUp = bSeatFear = false;
		RiseAge = -1.f;
		return;
	}
	if (bGetsUp)
	{
		bGetsUp = false;
		if (!bOnChair)
		{
			return;
		}
		const EBCAIBehavior Next = Effective();
		const bool bHands = Next == EBCAIBehavior::Surrender || Next == EBCAIBehavior::Held;
		const bool bDown = Next == EBCAIBehavior::Cower;
		const FVector Here = Person->GetActorLocation();
		const FVector Ahead = Person->GetActorForwardVector();
		// Knees and chest: a table, the row in front, the back of another chair.
		bool bRoom = true;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCRise), false, Person.Get());
		for (const double Height : { -38.0, 0.0, 35.0 })
		{
			FHitResult Hit;
			const FVector From = Here + FVector(0.0, 0.0, Height);
			bRoom = bRoom && !GetWorld()->LineTraceSingleByChannel(Hit, From, From + Ahead * (RiseWay + 32.0), ECC_Visibility, Params);
		}
		FBCAIPlayer Player;
		const bool bClose = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Here, Player) && DistanceTo(Player.Position) < 350.f;
		// With the gun before their nose most get up; across the room nobody wants to be the first.
		if ((bHands || bDown) && (!bRoom || (bHands && FMath::FRand() < (bClose ? 0.3f : 0.65f))))
		{
			bSeatFear = true;
			Person->ShowAct(TEXT("seat_fear"));
			return;
		}
		if (!bRoom)
		{
			// Past the table, as before.
			bOnChair = false;
			Legs->SetMovementMode(MOVE_Walking);
			return;
		}
		const FName Word = bDown ? TEXT("seat_drop") : bHands || Next == EBCAIBehavior::Flee ? TEXT("seat_rise") : TEXT("seat_up");
		const BCNPCActs::FStaged* Staged = BCNPCActs::FindStaged(Word);
		RiseAge = 0.f;
		RiseRate = Staged ? Staged->Rate : 1.f;
		RiseWord = Word;
		RiseFrom = Here;
		RiseTo = Here + Ahead * RiseWay;
		ActBefore = Person->GetAct();
		Person->ShowAct(Word);
	}
	// Whoever gives them another order clears what they show, but not the chair.
	const FName Shows = bSeatFear ? FName(TEXT("seat_fear")) : RiseAge >= 0.f ? RiseWord : FName();
	if (!Shows.IsNone() && Person->GetAct() != Shows)
	{
		Person->ShowAct(Shows);
	}
	if (RiseAge < 0.f)
	{
		return;
	}
	RiseAge += DeltaTime * RiseRate;
	const double Share = FMath::SmoothStep(0.0, 1.0, FMath::Clamp((static_cast<double>(RiseAge) - 0.30) / 0.75, 0.0, 1.0));
	Person->SetActorLocation(FMath::Lerp(RiseFrom, RiseTo, Share));
	if (RiseAge >= RiseSeconds)
	{
		RiseAge = -1.f;
		bOnChair = false;
		Legs->SetMovementMode(MOVE_Walking);
		Person->ShowAct(IsCalm() ? ActBefore : FName());
		ActBefore = NAME_None;
	}
}

void UBCBrainComponent::TickSurrender(float DeltaTime)
{
	FBCAIPlayer Player;
	const bool bPlayer = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindNearestPlayer(Person->GetActorLocation(), Player);
	const float Distance = bPlayer ? DistanceTo(Player.Position) : 1.0e6f;
	if (bPlayer && Distance < 1400.f)
	{
		if (!bSeatFear)
		{
			FaceActor(Player.Character);
		}
		if (Player.bGunOut)
		{
			CalmSince = Now();
		}
	}
	if (ThrowSince <= 0.f && bPlayer && !bSeatFear && Player.bGunOut && Distance < 240.f && Role == EBCAIRole::Civilian && !Person->GetHeldBy() && Now() > NextBackStep)
	{
		// A gun that comes closer: a step or two back, if there is room behind. A bad knee or a good nerve stays.
		NextBackStep = Now() + FMath::FRandRange(3.f, 8.f);
		const FVector Back = (Person->GetActorLocation() - Player.Position).GetSafeNormal2D();
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCBackStep), false, Person.Get());
		if (FMath::FRand() > 0.25f + 0.3f * Bravery && !GetWorld()->LineTraceSingleByChannel(Hit, Person->GetActorLocation(), Person->GetActorLocation() + Back * 130.0, ECC_Visibility, Params))
		{
			BackWay = Back;
			BackUntil = Now() + FMath::FRandRange(0.6f, 1.2f);
			SetSpeed(80.f);
		}
	}
	if (Now() < BackUntil && ThrowSince <= 0.f)
	{
		Person->AddMovementInput(BackWay, 1.f);
	}
	if (Role == EBCAIRole::Civilian && !bCommanded && !bSeatFear && !Person->GetHeldBy())
	{
		APawn* Gunman = Cast<APawn>(Fright.Get());
		if (RunAt > 0.f && Now() > RunAt)
		{
			RunRobbed(Gunman);
			return;
		}
		// Whoever aims, not whoever stands nearest: that may be a friend with empty hands.
		TArray<FBCAIPlayer> Everybody;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Everybody);
		const bool bAtGunpoint = Gunman && DistanceTo(Gunman->GetActorLocation()) < 900.f && Everybody.ContainsByPredicate([Gunman](const FBCAIPlayer& One) { return One.Character == Gunman && One.bGunOut; });
		if (ThrowSince > 0.f)
		{
			if (!bAtGunpoint)
			{
				StopThrow();
			}
			else
			{
				FaceActor(Gunman);
				if (Now() - ThrowSince >= ABCNPCCharacter::WalletInHand)
				{
					// From here on it flies, whatever happens. Then they stand for a second, and run.
					ThrowSince = 0.f;
					RunAt = Person->ThrowWallet(Gunman, true) ? Now() + 1.9f : 0.f;
				}
			}
		}
		else if (RunAt <= 0.f && BehaviorTime > 1.f && bAtGunpoint && !Person->IsRobbed())
		{
			// They turn to whoever aims first. Whoever cannot turn throws all the same.
			FaceActor(Gunman);
			const double Off = FMath::Abs(FMath::FindDeltaAngleDegrees(Person->GetActorRotation().Yaw, (Gunman->GetActorLocation() - Person->GetActorLocation()).Rotation().Yaw));
			if (Off < 25.0 || BehaviorTime > 2.5f)
			{
				if (Person->BeginThrow(Gunman))
				{
					ThrowSince = Now();
				}
				else if (Person->ThrowWallet(Gunman))
				{
					// No key, no menu: the money lies there.
					RunAt = Now() + 1.2f;
				}
			}
		}
	}
	const float Patience = Distance < 1400.f ? 14.f : 6.f;
	if (Now() - CalmSince > Patience && !bCommanded)
	{
		bSurrendering = false;
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->EndSurrender();
		}
		PanicUntil = Now() + 15.f;
	}
}

bool UBCBrainComponent::TakeHostage(APawn* By)
{
	const IBCCombatantInterface* Mine = GetCombatant();
	if (!By || !bSurrendering || Person->GetHeldBy() || (Mine && Mine->IsBeingHeld()))
	{
		return false;
	}
	// Somebody already has them in a grapple.
	if (const IBCCombatantInterface* Combatant = GetCombatant(); Combatant && Combatant->IsBeingHeld())
	{
		return false;
	}
	// One hostage to an outlaw.
	for (const TWeakObjectPtr<ABCNPCCharacter>& Other : GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPeople())
	{
		if (Other.IsValid() && Other->GetHeldBy() == By)
		{
			return false;
		}
	}
	Halt();
	Person->SetHeldBy(By);
	Say(TEXT("hostage"));
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCAITags::Hostage, By, Person.Get(), Person->GetActorLocation(), Person->GetPersonId());
	}
	GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->ReportCrime(TEXT("hostage"), By, Person.Get(), Person->GetActorLocation(), 1.f);
	ThinkTimer = 0.f;
	return true;
}

void UBCBrainComponent::ReleaseHostage(bool bKindly)
{
	APawn* Holder = Person->GetHeldBy();
	if (!Holder)
	{
		return;
	}
	Person->SetHeldBy(nullptr);
	bSurrendering = false;
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->EndSurrender();
	}
	Fright = Holder;
	PanicUntil = Now() + 18.f;
	if (bKindly)
	{
		Say(TEXT("released"));
		Sympathy += 0.2f;
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCAITags::HostageReleased, Holder, Person.Get(), Person->GetActorLocation(), Person->GetPersonId(), bKindly ? 1.f : 0.f);
	}
}

void UBCBrainComponent::SendAway(APawn* By)
{
	bSurrendering = false;
	bQuiet = false;
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->EndSurrender();
	}
	Fright = By;
	PanicUntil = Now() + 20.f;
}

void UBCBrainComponent::RunRobbed(APawn* By)
{
	Robber = By;
	RunAt = 0.f;
	TellAt = Now() + 2.f;
	SendAway(By);
	ThinkTimer = 0.f;
}

void UBCBrainComponent::OrderQuiet(APawn* By)
{
	bSurrendering = false;
	if (IBCCombatantInterface* Combatant = GetCombatant())
	{
		Combatant->EndSurrender();
	}
	Fright = By;
	bQuiet = true;
	CowerUntil = Now() + 45.f;
}

void UBCBrainComponent::SeeCar(const FVector& Aside, float Seconds, bool bSees)
{
	if (Now() < NextCar || !Person.IsValid() || Person->GetRide() || Person->GetHeldBy() || Person->IsFallen() || bOnChair || !Person->IsAliveAndUp())
	{
		return;
	}
	if ((Current == EBCAIBehavior::Flee || !IsCalm()) && Person->GetVelocity().SizeSquared2D() > FMath::Square(180.0))
	{
		// Who runs already keeps running, and does not leap out of the lane like a bird.
		return;
	}
	NextCar = Now() + 2.5f;
	Say(TEXT("nearmiss"), 0.7f);
	const UBCAISettings& Settings = UBCAISettings::Get();
	const FVector2D& Start = bSees ? Settings.CarStartSeen : Settings.CarStartUnseen;
	const float Slow = static_cast<float>(FMath::FRandRange(Start.X, Start.Y));
	CarNoticed = FVector2D(Now(), 0.0);
	if (FMath::FRand() < Settings.CarRooted)
	{
		// Rooted to the spot
		Halt();
		Person->ShowAct(TEXT("car_freeze"));
		DiveAge = 10.f;
		return;
	}
	DodgeDirection = Aside.GetSafeNormal2D();
	DodgeSpeed = static_cast<float>(FMath::FRandRange(Settings.CarEscape.X, Settings.CarEscape.Y));
	DodgeFrom = Now() + Slow;
	CarNoticed.Y = DodgeFrom;
	DodgeUntil = DodgeFrom + Settings.CarEscapeSeconds;
	bDives = Seconds - Slow < 0.8f && FMath::FRand() < 0.65f;
}

bool UBCBrainComponent::TickDive(float DeltaTime)
{
	if (DiveAge >= 10.f)
	{
		// Has not moved: a second and a half of that.
		DiveAge += DeltaTime;
		if (DiveAge > 11.5f)
		{
			DiveAge = -1.f;
			Person->ShowAct(NAME_None);
			PanicUntil = Now() + 5.f;
		}
		return true;
	}
	if (DiveAge < 0.f)
	{
		if (!bDives || Now() < DodgeFrom || Now() > DodgeUntil)
		{
			return false;
		}
		bDives = false;
		DodgeUntil = 0.f;
		DiveAge = 0.f;
		Halt();
		ClearFacing();
		Person->ShowAct(TEXT("car_dive"));
	}
	DiveAge += DeltaTime;
	if (DiveAge < 0.62f)
	{
		SetSpeed(DodgeSpeed);
		Person->AddMovementInput(DodgeDirection, 1.f);
	}
	else if (DiveAge > 3.1f)
	{
		DiveAge = -1.f;
		Person->ShowAct(NAME_None);
		PanicUntil = Now() + 6.f;
		return false;
	}
	else if (DiveAge > 1.15f && Person->GetAct() != TEXT("car_up"))
	{
		Person->ShowAct(TEXT("car_up"));
	}
	return true;
}

void UBCBrainComponent::RecognisedOutlaw(APawn* Outlaw, float Fame, float PublicSympathy)
{
	Seen.Add(Outlaw);
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	TMap<FString, FString> Words;
	Words.Add(TEXT("{o}"), Perception->GetOutlawName(Outlaw));
	Words.Add(TEXT("{town}"), Perception->GetTownName(Person->GetActorLocation()));
	const float Warm = FMath::Clamp(PublicSympathy + Sympathy, 0.f, 1.f);
	AlertPosition = Outlaw->GetActorLocation();
	if (Warm > 0.56f)
	{
		FVector Where;
		const int32 Lawmen = Perception->CountLaw(Person->GetActorLocation(), 13000.f, Where);
		if (Lawmen > 0)
		{
			Words.Add(TEXT("{n}"), Lawmen > 1 ? FString::FromInt(Lawmen) : TEXT("one or two"));
			Words.Add(TEXT("{dir}"), UBCPerceptionSubsystem::GetCompass(Person->GetActorLocation(), Where));
			Say(TEXT("warn"), 1.f, Words);
		}
		else
		{
			Say(TEXT("cheer"), 1.f, Words);
		}
		GawkUntil = Now() + 4.f;
		return;
	}
	Say(TEXT("recognise"), 1.f, Words);
	GawkUntil = Now() + 3.f;
	if ((Current == EBCAIBehavior::Idle || Current == EBCAIBehavior::Stroll || Current == EBCAIBehavior::Talk) && !bCommanded && !bHasSeat && !Person->GetRide())
	{
		// Eyes on the ground, one look, a hand at the collar: they hope that nobody has noticed.
		GawkUntil = Now() + FMath::FRandRange(5.f, 7.5f);
		ActBefore = LeanUntil > 0.f ? FName() : Person->GetAct();
		LeanUntil = 0.f;
		Person->ShowAct(TEXT("know_him"));
	}
	if (Warm < 0.4f && Nosiness > 0.45f)
	{
		Fright = Outlaw;
		FrightPosition = AlertPosition;
		// The law module picks the telephone and, if need be, this person to run to it.
		Perception->ReportCrime(TEXT("recognised"), Outlaw, nullptr, Person->GetActorLocation(), 0.4f + Fame * 0.4f);
	}
}

// ---- hearing and seeing

void UBCBrainComponent::OnStimulus(const FBCAIStimulus& Stimulus, float Distance, bool bSeen)
{
	if (Stimulus.Type == EBCAIStimulus::Gunshot || Stimulus.Type == EBCAIStimulus::Explosion)
	{
		DropSoftCommand();
	}
	if (!bStarted || !Person->IsAliveAndUp() || bCommanded || bSurrendering || bQuiet || Person->GetHeldBy())
	{
		return;
	}
	if (!bSeen && Stimulus.Type != EBCAIStimulus::Body && Stimulus.Type != EBCAIStimulus::Fire)
	{
		// Ringing ears hear no steps, no horn, no glass and no shot round the corner.
		const IBCHearingInterface* Hearing = IBCHearingInterface::Get(this);
		if (Hearing && !Hearing->CanHear(Person.Get()))
		{
			return;
		}
	}
	AActor* Source = Stimulus.Source;
	if (Source && bSeen && (Stimulus.Type == EBCAIStimulus::Gunshot || Stimulus.Type == EBCAIStimulus::Crime || Stimulus.Type == EBCAIStimulus::Explosion))
	{
		SawCrimeOf.Add(Source);
	}
	const bool bGunfire = Stimulus.Type == EBCAIStimulus::Gunshot || Stimulus.Type == EBCAIStimulus::Explosion;
	if (Role != EBCAIRole::Civilian && Role != EBCAIRole::Clerk)
	{
		if (Source && IsEnemy(Source) && Stimulus.Type != EBCAIStimulus::Noise && (bSeen || Distance < 1400.f))
		{
			Provoke(Source);
			return;
		}
		if (Current == EBCAIBehavior::Combat)
		{
			if (Source && Source == Enemy.Get() && !bSeesEnemy)
			{
				LastSeen = Stimulus.Position;
				LastSeenTime = Now();
			}
			return;
		}
		if (Role != EBCAIRole::Companion && Stimulus.Type != EBCAIStimulus::Horn && Current != EBCAIBehavior::Investigate)
		{
			AlertPosition = Stimulus.Position;
			AlertUntil = Now() + 25.f;
			Awareness = FMath::Max(Awareness, 0.5f);
			Say(TEXT("gawk"), 0.7f);
		}
		return;
	}

	if (Stimulus.Type == EBCAIStimulus::Horn)
	{
		// On foot and right in front of it. The rest have learned not to listen.
		if (Role == EBCAIRole::Civilian && Distance < 900.f && IsCalm() && !Person->GetRide() && Now() > NextGrumble && Say(TEXT("horn"), 0.5f))
		{
			NextGrumble = Now() + FMath::FRandRange(45.f, 90.f);
		}
		return;
	}
	const float Radius = FMath::Max(Stimulus.Radius, 1.f);
	const float Fear = Stimulus.Severity * (1.f - Distance / Radius) + (Stimulus.Type == EBCAIStimulus::Explosion ? 0.4f : 0.f);
	FrightPosition = Stimulus.Position;
	Fright = Source;
	if (Stimulus.Type == EBCAIStimulus::Noise)
	{
		if (Distance < 1200.f || FMath::FRand() < 0.25f)
		{
			AlertPosition = Stimulus.Position;
			GawkUntil = Now() + 3.f;
		}
		return;
	}
	if (Stimulus.Type == EBCAIStimulus::Body)
	{
		if (Distance < 1400.f && (bSeen || Distance < 400.f) && IsCalm())
		{
			Say(TEXT("body"), 0.5f);
			PanicUntil = Now() + 12.f;
		}
		return;
	}
	// One of the brave, armed ones joins in: only against a player who is shooting people before their eyes, and only one in a street. StartCombat warns first.
	if (Source && Stimulus.Type == EBCAIStimulus::Gunshot && bSeen && Distance < 1500.f && BCAI::FindGun(Person->GetWeaponId()) && Bravery > 0.55f && GetSympathy() < 0.45f && UBCPeopleSubsystem::IsCrew(Source)
		&& GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->HasShotSomebody(Source, 8.f) && !IsAnotherFighting() && FMath::FRand() < 0.35f)
	{
		Provoke(Source);
		return;
	}
	if (Current == EBCAIBehavior::Flee || Current == EBCAIBehavior::Phone)
	{
		PanicUntil = FMath::Max(PanicUntil, Now() + 10.f);
		if (bGunfire)
		{
			// The next shot, the next cry.
			Say(TEXT("flee"), 0.35f);
		}
		if (Distance < 1800.f && StageTime > 2.f)
		{
			Stage = 1;
			StageTime = 100.f;	// choose a new way at once
		}
		return;
	}
	if (Distance < 900.f && bGunfire && FMath::FRand() < 0.55f - Bravery * 0.35f)
	{
		CowerUntil = Now() + FMath::FRandRange(8.f, 16.f);
	}
	else if (Distance < Radius * 0.55f || Fear > 0.45f)
	{
		PanicUntil = Now() + FMath::FRandRange(12.f, 20.f);
	}
	else
	{
		AlertPosition = Stimulus.Position;
		GawkUntil = Now() + FMath::FRandRange(3.f, 8.f);
	}
	ThinkTimer = FMath::Min(ThinkTimer, FMath::FRandRange(0.05f, 0.35f));
}

void UBCBrainComponent::OnHurt(AActor* By, float Amount, FName With)
{
	if (!bStarted || !Person->IsAliveAndUp())
	{
		return;
	}
	DropSoftCommand();
	FightFear += Amount * 0.004f;
	if (Current == EBCAIBehavior::Combat)
	{
		Say(TEXT("hurt"), 0.35f);
		if (Tactic == EBCTactic::InCover)
		{
			bPeeking = false;
			PeekUntil = Now() + FMath::FRandRange(1.f, 2.4f);
		}
	}
	if (!By || By == Person.Get())
	{
		PanicUntil = Now() + 8.f;
		return;
	}
	if (Role == EBCAIRole::Companion && UBCPeopleSubsystem::IsCrew(By))
	{
		if (UBCGangSubsystem* Gang = GetWorld()->GetSubsystem<UBCGangSubsystem>())
		{
			Gang->AddLoyalty(Person->GetPersonId(), -Amount * 0.25f);
		}
		return;
	}
	const bool bByCar = With == TEXT("vehicle") || With == TEXT("crash");
	const bool bByGun = BCAI::FindGun(With) != nullptr;
	if (bByCar && Role == EBCAIRole::Guard && UBCPeopleSubsystem::IsCrew(By))
	{
		// A bump is no reason to shoot. The police hear of it.
		PanicUntil = Now() + 8.f;
		return;
	}
	if (Role == EBCAIRole::Police && !bByGun && UBCPeopleSubsystem::IsCrew(By))
	{
		const IBCCombatantInterface* Mine = GetCombatant();
		if (!GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->MayPoliceFireAt(By) && (bByCar || !Mine || Mine->GetHealth() > Mine->GetMaxHealth() * 0.5f))
		{
			// Orders and handcuffs first. The law module sends those who take them.
			Person->SayOneOf({ FString(TEXT("Stop! Police!")), FString(TEXT("You're under arrest!")), FString(TEXT("Stay right there!")) }, true);
			return;
		}
	}
	bSurrendering = false;
	if (Role == EBCAIRole::Civilian || Role == EBCAIRole::Clerk)
	{
		AddGrudge();
		Fright = By;
		FrightPosition = By->GetActorLocation();
		// Run over by a car they get away from it. Only a bullet is answered with one, and by one person at a time; a blow by the brave with a blow.
		if (!bByCar && (BCAI::FindGun(Person->GetWeaponId()) ? bByGun && Bravery > 0.3f && !IsAnotherFighting() : Bravery > 0.7f && Amount < 15.f))
		{
			Provoke(By);
		}
		else
		{
			CowerUntil = Bravery < 0.15f ? Now() + 12.f : 0.f;
			PanicUntil = Now() + 18.f;
		}
		return;
	}
	Provoke(By);
	GetWorld()->GetSubsystem<UBCPerceptionSubsystem>()->AlarmSquad(Person.Get(), By);
}

void UBCBrainComponent::OnCondition(EBCCondition Condition, AActor* By)
{
	if (Condition == EBCCondition::Surrendered && !bSurrendering)
	{
		bSurrendering = true;
		CalmSince = Now();
		Fright = By;
	}
	else if (Condition == EBCCondition::Able && bSurrendering && !Person->GetHeldBy())
	{
		bSurrendering = false;
	}
	else if (Condition == EBCCondition::Down)
	{
		Say(TEXT("down"));
		if (Person->IsGang())
		{
			if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
			{
				Events->Broadcast(BCAITags::GangDown, By, Person.Get(), Person->GetActorLocation(), Person->GetPersonId());
			}
		}
	}
	ThinkTimer = 0.f;
}

// ---- standing watch

void UBCBrainComponent::TickGuard(float DeltaTime)
{
	UBCPerceptionSubsystem* Perception = GetWorld()->GetSubsystem<UBCPerceptionSubsystem>();
	const FVector Post = Role == EBCAIRole::Companion ? OrderPosition : Home;
	if (DistanceTo(Post) > FMath::Max(HomeRadius, 150.f) + 80.f)
	{
		if (!bMoving)
		{
			Go(Post, Role == EBCAIRole::Companion ? 330.f : 140.f, 80.f);
		}
	}
	else if (!bMoving)
	{
		if (HomeRadius > 200.f && StageTime > 7.f + Nosiness * 8.f)
		{
			StageTime = 0.f;
			const FVector2D Offset = FMath::RandPointInCircle(HomeRadius);
			Go(Post + FVector(Offset.X, Offset.Y, 0.0), 118.f, 60.f);
		}
		else if (Role != EBCAIRole::Companion && HomeRadius <= 200.f)
		{
			// Now and then a step round, and still in between: a body that turns slowly all the time stands on a turntable.
			const uint32 Turn = static_cast<uint32>(Now() / (11.f + 9.f * Nosiness));
			TurnTo(HomeYaw + BCAI::HashRange(static_cast<uint32>(Person->GetIdentity().Seed), 300u + Turn, -24.f, 24.f), DeltaTime);
		}
	}
	if (Role == EBCAIRole::Companion)
	{
		if (Order == EBCAIOrder::WatchCrowd)
		{
			// Keep the room on the floor: people near this gun stay down.
			if (IBCCombatantInterface* Combatant = GetCombatant())
			{
				Combatant->SetHolstered(false);
			}
			Person->SetAimingPose(true);
			Perception->HoldCrowd(Person.Get(), 1300.f);
		}
		return;
	}

	// Suspicion grows while a trespasser is in view, faster close up, and fades again.
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	const FBCAIPlayer* Suspect = nullptr;
	float Gain = 0.f;
	for (const FBCAIPlayer& Player : Players)
	{
		const float Distance = DistanceTo(Player.Position);
		if (!Player.Character || Player.bDown || Distance > 4200.f)
		{
			continue;
		}
		const IBCAITarget* Target = Cast<IBCAITarget>(Player.Character);
		const float Detection = Target ? Target->GetCastMod(TEXT("detection")) : 1.f;
		const float Visible = (Player.bCrouching ? 0.55f : 1.f) * Perception->GetVisibility(Person->GetActorLocation()) * Detection;
		float Rate = 0.f;
		if (Perception->CanSee(Person.Get(), Player.Character, 800.f + 3400.f * Visible, 0.4f))
		{
			Rate = FMath::Clamp(1.7f * (1.f - Distance / 4600.f) * Visible + (Distance < 600.f ? 1.4f : 0.f), 0.12f, 3.f);
		}
		else if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Player.Character))
		{
			const IBCHearingInterface* Hearing = IBCHearingInterface::Get(this);
			const float Noise = Character->GetNoiseRadius() * 100.f * Perception->GetHearing(Player.Position) * (Hearing ? 1.f - Hearing->GetDeafness(Person.Get()) : 1.f);
			Rate = Distance < Noise ? 0.45f * (1.f - Distance / Noise) : 0.f;
		}
		if (Rate > Gain)
		{
			Gain = Rate;
			Suspect = &Player;
		}
	}
	if (const IBCHearingInterface* Ears = Role != EBCAIRole::Civilian ? IBCHearingInterface::Get(this) : nullptr; Ears && !Ears->CanHear(Person.Get()))
	{
		// Who hears nothing keeps looking over their shoulder.
		Gain *= 1.3f;
	}
	const bool bHostile = Suspect && (IsEnemy(Suspect->Character) || (Suspect->bGunOut && Role != EBCAIRole::Gunman) || Role == EBCAIRole::Gunman);
	const bool bInside = Suspect && HomeRadius > 0.f && FVector::Dist2D(Suspect->Position, Home) < HomeRadius + 500.f;
	Awareness = FMath::Clamp(Awareness + (Suspect && (bHostile || bInside) ? Gain * 0.8f : -0.12f) * DeltaTime, 0.f, 1.f);
	if (Awareness < 1.f || !Suspect)
	{
		return;
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCAITags::Alert, Suspect->Character, Person.Get(), Person->GetActorLocation(), Person->GetPersonId());
	}
	if (bHostile && Role != EBCAIRole::Gunman)
	{
		Provoke(Suspect->Character);
	}
	else if (Now() > NextChallenge)
	{
		// Two warnings, then it is trespass.
		NextChallenge = Now() + 9.f;
		Awareness = 0.45f;
		FaceActor(Suspect->Character);
		Say(TEXT("challenge"));
		if (++Challenges > 2 && bInside)
		{
			Provoke(Suspect->Character);
		}
	}
}

void UBCBrainComponent::TickInvestigate(float DeltaTime)
{
	if (Stage == 0)
	{
		Stage = 1;
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->SetHolstered(false);
		}
		Go(AlertPosition, 230.f, 250.f);
		return;
	}
	if (FindEnemy())
	{
		return;
	}
	if (!bMoving && StageTime > 3.f)
	{
		if (++Stage > 5)
		{
			AlertUntil = 0.f;
			Say(TEXT("lost"), 0.4f);
			if (IBCCombatantInterface* Combatant = GetCombatant())
			{
				Combatant->SetHolstered(true);
			}
			return;
		}
		StageTime = 0.f;
		AlertUntil = FMath::Max(AlertUntil, Now() + 8.f);
		const FVector2D Offset = FMath::RandPointInCircle(700.f);
		Go(AlertPosition + FVector(Offset.X, Offset.Y, 0.0), 170.f, 80.f);
	}
}

void UBCBrainComponent::TickArrest(float DeltaTime)
{
	AActor* Outlaw = ArrestTarget.Get();
	const IBCCombatantInterface* Theirs = Outlaw ? IBCCombatantInterface::Get(Outlaw) : nullptr;
	if (!Theirs || Theirs->GetCondition() == EBCCondition::Dead || Theirs->GetCondition() == EBCCondition::Able || BehaviorTime > 40.f)
	{
		ArrestTarget = nullptr;
		return;
	}
	FaceActor(Outlaw);
	Person->SetAimingPose(true);
	if (DistanceTo(Outlaw->GetActorLocation()) > 180.f)
	{
		if (!bMoving)
		{
			Go(Outlaw->GetActorLocation(), 220.f, 130.f);
		}
	}
	else if (Stage == 0)
	{
		Stage = 1;
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(BCAITags::Arrest, Outlaw, Person.Get(), Person->GetActorLocation(), Person->GetPersonId());
		}
	}
}

// ---- gang

void UBCBrainComponent::SetLeader(APawn* InLeader, int32 InSlot)
{
	Leader = InLeader;
	Slot = InSlot;
}

void UBCBrainComponent::SetOrder(EBCAIOrder InOrder, AActor* Target, const FVector& Position)
{
	Order = InOrder;
	OrderTarget = Target;
	OrderPosition = Position.IsNearlyZero() ? Person->GetActorLocation() : Position;
	switch (InOrder)
	{
	case EBCAIOrder::Attack:
		Say(TEXT("attack"));
		if (Target)
		{
			Provoke(Target);
		}
		Order = EBCAIOrder::Follow;
		break;
	case EBCAIOrder::Hold:
	case EBCAIOrder::WatchCrowd:
		Say(InOrder == EBCAIOrder::Hold ? TEXT("hold") : TEXT("robbery"));
		break;
	case EBCAIOrder::CoverMe:
		Say(TEXT("cover_fire"));
		break;
	case EBCAIOrder::StandDown:
		Enemy = nullptr;
		Say(TEXT("follow"));
		break;
	case EBCAIOrder::GetIn:
		Say(TEXT("getin"));
		break;
	case EBCAIOrder::GetOut:
		Person->SetVehicle(nullptr, INDEX_NONE);
		break;
	default:
		Say(TEXT("follow"));
		break;
	}
	ThinkTimer = 0.f;
}

void UBCBrainComponent::TickFollow(float DeltaTime)
{
	APawn* Boss = Leader.Get();
	if (!Boss)
	{
		return;
	}
	const IBCAITarget* Target = Cast<IBCAITarget>(Boss);
	APawn* Car = Target ? Target->GetCurrentVehicle() : nullptr;
	if (Order == EBCAIOrder::GetIn && !Car && OrderTarget.IsValid())
	{
		Car = Cast<APawn>(OrderTarget.Get());
	}
	if (Car && Order != EBCAIOrder::GetOut)
	{
		const IBCAIVehicle* Seats = Cast<IBCAIVehicle>(Car);
		const int32 Seat = Seats ? Seats->FindFreeSeat(false) : INDEX_NONE;
		const float Distance = DistanceTo(Car->GetActorLocation());
		if (Seat != INDEX_NONE && Distance < 340.f && Car->GetVelocity().Size() < 350.0)
		{
			Person->SetVehicle(Car, Seat);
			return;
		}
		if (Seat != INDEX_NONE && Distance < 6000.f)
		{
			if (!bMoving || StageTime > 0.8f)
			{
				StageTime = 0.f;
				Go(Seats->GetSeatTransform(Seat).GetLocation(), 520.f, 130.f);
			}
			return;
		}
	}
	// A loose wedge behind the leader, turned the way the leader goes.
	const double Angle = Slot % 2 ? 140.0 : -140.0;
	const FVector Spot = Boss->GetActorLocation() + FRotator(0.0, Boss->GetActorRotation().Yaw + Angle, 0.0).Vector() * (190.0 + 130.0 * (Slot / 2));
	const float Distance = DistanceTo(Spot);
	if (Distance > 12000.f || (Distance > 5000.f && StageTime > 40.f && !bMoving))
	{
		// Left behind for good reasons or bad ones: come back unseen.
		TArray<FBCAIPlayer> Players;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
		bool bWatched = false;
		const FVector Behind = Boss->GetActorLocation() - Boss->GetActorForwardVector() * 1600.0;
		for (const FBCAIPlayer& Player : Players)
		{
			bWatched |= FVector::DotProduct((Behind - Player.Eye).GetSafeNormal(), Player.AimDirection) > 0.2 && FVector::Dist(Behind, Player.Eye) < 6000.0;
		}
		FNavLocation Place;
		const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		if (!bWatched && !Car && Navigation && Navigation->ProjectPointToNavigation(Behind, Place, FVector(400.0, 400.0, 400.0)))
		{
			Person->SetActorLocation(Place.Location + FVector(0.0, 0.0, 95.0), false, nullptr, ETeleportType::TeleportPhysics);
		}
		return;
	}
	if (Boss->IsA<ACharacter>() && CastChecked<ACharacter>(Boss)->IsCrouched())
	{
		Person->Crouch();
	}
	else
	{
		Person->UnCrouch();
	}
	if (Distance > (bMoving ? 90.f : 260.f))
	{
		if (!bMoving || StageTime > 0.6f)
		{
			StageTime = 0.f;
			const float Pace = static_cast<float>(Boss->GetVelocity().Size2D());
			Go(Spot, FMath::Clamp(FMath::Max(Pace * 1.08f, Distance * 0.75f), 140.f, 600.f), 70.f);
		}
	}
	else if (!bMoving)
	{
		SmallLife();
		if (BehaviorTime > 90.f && FMath::FRand() < 0.004f)
		{
			Say(TEXT("idle"));
		}
	}
}

void UBCBrainComponent::TickRide(float DeltaTime)
{
	APawn* Car = Person->GetRide();
	if (!Car)
	{
		return;
	}
	if (Role == EBCAIRole::Companion)
	{
		const IBCAITarget* Boss = Cast<IBCAITarget>(Leader.Get());
		const bool bBossOut = Boss && !Boss->GetCurrentVehicle() && Order != EBCAIOrder::GetIn;
		if ((bBossOut || Order == EBCAIOrder::GetOut) && Car->GetVelocity().Size() < 250.0)
		{
			if (Order == EBCAIOrder::GetOut)
			{
				Order = EBCAIOrder::Follow;
			}
			Person->SetVehicle(nullptr, INDEX_NONE);
			return;
		}
		if (Boss && Boss->GetCurrentVehicle() && Order == EBCAIOrder::GetIn)
		{
			Order = EBCAIOrder::Follow;
		}
	}
	// Passengers shoot; whoever drives, drives.
	if (Person->GetRideSeat() != 0 && Enemy.IsValid())
	{
		WatchEnemy(DeltaTime);
		if (bSeesEnemy)
		{
			Attack();
		}
		else if (Now() - LastSeenTime > 12.f)
		{
			Enemy = nullptr;
			Person->SetAimingPose(false);
		}
	}
	else if (Role != EBCAIRole::Civilian && Now() > NextEnemySearch)
	{
		NextEnemySearch = Now() + 0.8f;
		FindEnemy();
	}
}

void UBCBrainComponent::TickRevive(float DeltaTime)
{
	APawn* Friend = FriendInNeed.Get();
	if (!Friend)
	{
		return;
	}
	if (DistanceTo(Friend->GetActorLocation()) > 150.f)
	{
		if (!bMoving || StageTime > 1.f)
		{
			StageTime = 0.f;
			Go(Friend->GetActorLocation(), 520.f, 90.f);
		}
		Stage = 0;
		return;
	}
	if (Stage == 0)
	{
		Stage = 1;
		StageTime = 0.f;
		Halt();
		FaceActor(Friend);
		Person->Crouch();
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Friend))
		{
			Character->SetRevivedBy(Person.Get(), true);
		}
	}
	else if (StageTime > 4.5f && !Cast<IBCCharacterInterface>(Friend))
	{
		if (IBCCombatantInterface* Theirs = IBCCombatantInterface::Get(Friend))
		{
			Theirs->Revive(45.f);
		}
		Person->UnCrouch();
		BCPair::StandUp(Friend, Person.Get());
	}
}

// ---- commands

void UBCBrainComponent::CommandMove(const FVector& Destination, bool bRun, TFunction<void(bool)> OnDone)
{
	ReleaseCommand();
	bCommanded = true;
	bCommandRun = bRun;
	CommandType = EBCAIBehavior::MoveTo;
	CommandPosition = Destination;
	CommandDone = MoveTemp(OnDone);
	if (Current == EBCAIBehavior::MoveTo)
	{
		BeginBehavior(EBCAIBehavior::MoveTo);
	}
	ThinkTimer = 0.f;
}

void UBCBrainComponent::CommandBehavior(EBCAIBehavior InBehavior, AActor* Focus)
{
	if (InBehavior == EBCAIBehavior::Combat)
	{
		ReleaseCommand();
		Provoke(Focus);
		return;
	}
	ReleaseCommand();
	bCommanded = true;
	CommandType = InBehavior;
	CommandFocus = Focus;
	if (Focus)
	{
		AlertPosition = Focus->GetActorLocation();
		Fright = Focus;
		TalkPartner = Cast<APawn>(Focus);
	}
	if (InBehavior == EBCAIBehavior::Sit)
	{
		// On the nearest chair, or where they are when there is none.
		FTransform Place(FRotator(0.0, Person->GetActorRotation().Yaw, 0.0), Person->GetActorLocation() - FVector(0.0, 0.0, 90.0));
		FBCBuildingMarker Marker;
		UBCBuildingService* Buildings = UBCBuildingService::Get(this);
		if (Buildings && Buildings->FindNearestMarker(Person->GetActorLocation(), TEXT("seat"), 350.f, Marker) && Buildings->ReserveMarker(Marker.Id, Person.Get()))
		{
			SeatMarker = Marker.Id;
			Place = Marker.Transform;
			Place.AddToTranslation(FVector(0.0, 0.0, -45.0));
		}
		SitAt(Place, 1.0e6f);
	}
	if (InBehavior == EBCAIBehavior::Surrender)
	{
		bSurrendering = true;
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->Surrender(Focus);
		}
	}
	if (Current == EBCAIBehavior::MoveTo)
	{
		BeginBehavior(EBCAIBehavior::MoveTo);
	}
	ThinkTimer = 0.f;
}

void UBCBrainComponent::DropSoftCommand()
{
	if (bCommanded && bSoftCommand)
	{
		ReleaseCommand();
		ThinkTimer = 0.f;
	}
}

void UBCBrainComponent::ReleaseCommand()
{
	if (!bCommanded)
	{
		return;
	}
	bCommanded = false;
	bSoftCommand = false;
	if (CommandType == EBCAIBehavior::Surrender)
	{
		bSurrendering = false;
		if (IBCCombatantInterface* Combatant = GetCombatant())
		{
			Combatant->EndSurrender();
		}
	}
	if (CommandType == EBCAIBehavior::Cower && Person.IsValid())
	{
		Person->UnCrouch();
	}
	if (CommandType == EBCAIBehavior::Sit)
	{
		LeaveSeat();
	}
	Home = Person.IsValid() ? Person->GetActorLocation() : Home;
	CommandFocus = nullptr;
	if (CommandDone)
	{
		TFunction<void(bool)> Done = MoveTemp(CommandDone);
		CommandDone = nullptr;
		Done(false);
	}
}

void UBCBrainComponent::TickMoveTo(float DeltaTime)
{
	const float Distance = DistanceTo(CommandPosition);
	const bool bThere = Distance < 110.f;
	if (!bThere && !bMoving && Stage < 8)
	{
		// A few tries: doors open, people move out of the way.
		if (Stage == 0 || StageTime > 0.7f)
		{
			++Stage;
			StageTime = 0.f;
			Go(CommandPosition, bCommandRun ? 430.f : 145.f, 60.f);
		}
		return;
	}
	if ((bThere || Stage >= 8) && CommandDone)
	{
		TFunction<void(bool)> Done = MoveTemp(CommandDone);
		CommandDone = nullptr;
		Done(bThere);
	}
}
