// ABCCharacter: what somebody can still do while bleeding, and being dragged away by a friend.
#include "BCCharacter.h"

#include "BCAppearanceComponent.h"
#include "BCCharacterMovement.h"
#include "BCCharacterTags.h"
#include "BCEventSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	/** Each second with a hand on the wound gives back this much of a second. */
	constexpr float WoundGain = 0.5f;
	/** And no more than this in one bleeding. */
	constexpr float WoundGainMost = 20.f;
	constexpr float CallPause = 2.5f;
	constexpr float PointSeconds = 4.f;
	/** Between the two people while one drags the other. */
	constexpr double DragLength = 88.0;
	constexpr double DragBreaks = 260.0;
	constexpr float DragSpeedShare = 0.36f;
	const FName DragSource(TEXT("drag"));

	const TCHAR* const HelpLines[] = { TEXT("I'm hit! Over here!"), TEXT("Don't leave me here!"), TEXT("Get me up, I can still go!"), TEXT("I'm bleeding bad!") };
	const TCHAR* const PointLines[] = { TEXT("There! Over there!"), TEXT("That one! Watch him!"), TEXT("Look out, there!") };
}

void ABCCharacter::ResetHelpless()
{
	if (!HasAuthority())
	{
		return;
	}
	if (ABCCharacter* Friend = Cast<ABCCharacter>(Helpless.Dragger))
	{
		SetDraggedBy(Friend, false);
	}
	const uint8 Calls = Helpless.Calls;
	Helpless = FBCHelplessRep();
	// Counts on, or the first call of the next time would look like an old one.
	Helpless.Calls = Calls;
	WoundGained = 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
}

void ABCCharacter::TickHelpless(float DeltaSeconds)
{
	if (Condition == EBCCondition::Down && Helpless.Dragger)
	{
		FollowDragger(DeltaSeconds);
	}
	if (HasAuthority() && bWasDragged && !Helpless.Dragger)
	{
		// Let go, or the friend left the game.
		bWasDragged = false;
		BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = false;
	}
	if (HasAuthority() && bWasDragging && !Dragging)
	{
		bWasDragging = false;
		SetSpeedScale(DragSource, 1.f);
	}
	if (!HasAuthority() || Condition != EBCCondition::Down)
	{
		return;
	}
	const float Now = GetServerTime();
	if (Helpless.bPressing && !Down.Reviver && WoundGained < WoundGainMost)
	{
		const float Gain = DeltaSeconds * WoundGain;
		WoundGained += Gain;
		PendingGain += Gain;
		if (PendingGain > 0.25f)
		{
			// In steps, so that it does not cost a packet every frame
			Down.End += PendingGain;
			PendingGain = 0.f;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Down, this);
		}
	}
	if (Helpless.PointUntil > 0.f && Now > Helpless.PointUntil)
	{
		Helpless.PointUntil = 0.f;
		Helpless.PointTarget = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
	}
	if (bPlayerSide && !IsPlayerControlled() && !Down.Reviver && Now > Helpless.CallTime + 8.f)
	{
		// A partner run by the computer makes himself heard too.
		CallOut();
	}
	if (Helpless.Dragger)
	{
		const ABCCharacter* Friend = Cast<ABCCharacter>(Helpless.Dragger);
		const bool bGoesOn = Friend && Friend->CanAct() && Friend->GetHoldStance() != EBCHoldStance::LongGun && Friend->GetHoldStance() != EBCHoldStance::Carry
			&& !Friend->IsInCover() && !Down.Reviver && !GetAttachParentActor() && FVector::DistSquared(Friend->GetActorLocation(), GetActorLocation()) < FMath::Square(DragBreaks);
		if (!bGoesOn)
		{
			SetDraggedBy(Helpless.Dragger, false);
		}
	}
}

void ABCCharacter::PressWound(bool bPress)
{
	if (HasAuthority() && Condition == EBCCondition::Down && Helpless.bPressing != bPress)
	{
		Helpless.bPressing = bPress;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
	}
}

void ABCCharacter::CallOut()
{
	const float Now = GetServerTime();
	if (!HasAuthority() || Condition != EBCCondition::Down || (Helpless.CallTime > 0.f && Now < Helpless.CallTime + CallPause))
	{
		return;
	}
	++Helpless.Calls;
	Helpless.CallTime = Now;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		// Whoever is near hears it as well.
		FBCAIStimulus Cry;
		Cry.Type = EBCAIStimulus::Noise;
		Cry.Position = GetActorLocation();
		Cry.Radius = 2200.f;
		Cry.Severity = 0.7f;
		Cry.Source = this;
		People->ReportStimulus(Cry);
	}
	ShowCall();
}

void ABCCharacter::PointOut(const FVector& Direction)
{
	const FVector Way = Direction.GetSafeNormal();
	const float Now = GetServerTime();
	if (!HasAuthority() || Condition != EBCCondition::Down || Way.IsNearlyZero() || (Helpless.PointUntil > 0.f && Now < Helpless.PointUntil - PointSeconds + 1.f))
	{
		return;
	}
	const FVector Eyes = GetPawnViewLocation();
	AActor* Best = nullptr;
	double BestDot = 0.97;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - Eyes;
		const double Dot = FVector::DotProduct(To.GetSafeNormal(), Way);
		const IBCCharacterInterface* Friend = Cast<IBCCharacterInterface>(*It);
		if (*It == this || Dot < BestDot || To.SizeSquared() > FMath::Square(9000.0) || (Friend && Friend->IsPlayerSide()))
		{
			continue;
		}
		FHitResult Wall;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCPoint), false, this);
		Params.AddIgnoredActor(*It);
		if (!GetWorld()->LineTraceSingleByChannel(Wall, Eyes, It->GetActorLocation(), ECC_Visibility, Params))
		{
			BestDot = Dot;
			Best = *It;
		}
	}
	FVector Place = Eyes + Way * 6000.0;
	if (Best)
	{
		Place = Best->GetActorLocation();
	}
	else
	{
		FHitResult Ground;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCPoint), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Ground, Eyes, Place, ECC_Visibility, Params))
		{
			Place = Ground.ImpactPoint;
		}
	}
	Helpless.PointTarget = Best;
	Helpless.PointAt = Place;
	Helpless.PointUntil = Now + PointSeconds;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
	ShowPoint();
}

void ABCCharacter::OnRep_Helpless(const FBCHelplessRep& Old)
{
	// Somebody who joins now hears nothing from before.
	const float Now = GetServerTime();
	if (Helpless.Calls != Old.Calls && Now - Helpless.CallTime < 1.5f)
	{
		ShowCall();
	}
	if (Helpless.PointUntil > Old.PointUntil && Helpless.PointUntil - Now > PointSeconds - 1.5f)
	{
		ShowPoint();
	}
	if (Helpless.Dragger != Old.Dragger && GetLocalRole() == ROLE_AutonomousProxy)
	{
		BCMovement->StopMovementImmediately();
	}
}

void ABCCharacter::ShowCall()
{
	const int32 Line = Helpless.Calls % static_cast<int32>(UE_ARRAY_COUNT(HelpLines));
	if (UBCAudioServiceBase* Audio = GetNetMode() == NM_DedicatedServer ? nullptr : UBCAudioServiceBase::Get(this))
	{
		Audio->Speak(this, HelpLines[Line], Look.CastId);
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCharacterTags::Call, this, nullptr, GetActorLocation(), Look.CastId, 1.f);
	}
}

void ABCCharacter::ShowPoint()
{
	if (UBCAudioServiceBase* Audio = GetNetMode() == NM_DedicatedServer ? nullptr : UBCAudioServiceBase::Get(this))
	{
		Audio->Speak(this, PointLines[FMath::Abs(FMath::FloorToInt(Helpless.PointUntil)) % static_cast<int32>(UE_ARRAY_COUNT(PointLines))], Look.CastId);
	}
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(BCCharacterTags::Point, this, Helpless.PointTarget, FVector(Helpless.PointAt), Look.CastId, PointSeconds);
	}
}

bool ABCCharacter::GetPointing(FVector& OutPlace) const
{
	if (Condition != EBCCondition::Down || Helpless.PointUntil <= GetServerTime())
	{
		return false;
	}
	OutPlace = Helpless.PointTarget ? Helpless.PointTarget->GetActorLocation() : FVector(Helpless.PointAt);
	return true;
}

void ABCCharacter::TossToFriend(const FVector& Direction)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (!HasAuthority() || Condition != EBCCondition::Down || Now < NextToss)
	{
		return;
	}
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FVector Way = Direction.GetSafeNormal2D();
	ABCCharacter* Friend = nullptr;
	double Best = 1.0e9;
	for (TActorIterator<ABCCharacter> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - GetActorLocation();
		const double Distance = To.Size2D();
		// Nearer ones and those looked at come first.
		const double Score = Distance * (1.6 - FVector::DotProduct(To.GetSafeNormal2D(), Way));
		if (*It != this && It->IsPlayerSide() && It->GetCondition() == EBCCondition::Able && Distance < 1100.0 && FMath::Abs(To.Z) < 400.0 && Score < Best)
		{
			Best = Score;
			Friend = *It;
		}
	}
	if (!Friend)
	{
		if (Things)
		{
			Things->Notify(this, NSLOCTEXT("BCCharacter", "TossNobody", "Nobody is near enough to catch it"), true);
		}
		return;
	}

	// The sack first: it is what everybody bleeds for.
	TArray<AActor*> Carried;
	if (Things)
	{
		Things->GetCarried(this, Carried);
	}
	for (int32 Index = Carried.Num() - 1; Index >= 0; --Index)
	{
		if (IBCBagInterface* Bag = BCInteract::Find<IBCBagInterface>(Carried[Index]))
		{
			// So that it lands at the feet of the friend after about 0.7 s
			const FVector To = Friend->GetActorLocation() - GetActorLocation();
			const float Flight = 0.7f;
			Bag->DropBag(FVector(To.X, To.Y, 0.0).GetClampedToMaxSize(800.0) / Flight + FVector(0.0, 0.0, 0.5 * 980.0 * Flight + To.Z / Flight));
			NextToss = Now + 1.0;
			Things->Notify(Friend, NSLOCTEXT("BCCharacter", "TossSack", "A sack is thrown to you"), false);
			return;
		}
	}

	IBCCombatantInterface* Mine = GetCombatant();
	IBCCombatantInterface* Theirs = Friend->GetCombatant();
	if (!Mine || !Theirs)
	{
		return;
	}
	TArray<FBCLoadoutEntry> Have;
	TArray<FBCLoadoutEntry> Need;
	Mine->GetLoadout(Have);
	Theirs->GetLoadout(Need);
	FBCLoadoutEntry* Give = nullptr;
	for (FBCLoadoutEntry& Entry : Have)
	{
		const bool bUseful = Entry.Reserve > 0 && Need.ContainsByPredicate([&Entry](const FBCLoadoutEntry& Other) { return Other.Weapon == Entry.Weapon; });
		if (bUseful && (!Give || Entry.Weapon == Theirs->GetEquipped()))
		{
			Give = &Entry;
		}
	}
	if (!Give)
	{
		if (Things)
		{
			Things->Notify(this, NSLOCTEXT("BCCharacter", "TossNothing", "You have nothing that they can use"), true);
		}
		return;
	}
	// All of the loose rounds: they are of no use down here.
	const int32 Rounds = Give->Reserve;
	const FName Weapon = Give->Weapon;
	Theirs->GiveAmmo(Weapon, Rounds);
	Mine->GiveAmmo(Weapon, -Rounds);
	NextToss = Now + 1.0;
	if (Things)
	{
		Things->Notify(Friend, FText::Format(NSLOCTEXT("BCCharacter", "TossRounds", "{0} rounds are thrown to you"), FText::AsNumber(Rounds)), false);
	}
}

// ---------------------------------------------------------------- dragged by the collar

void ABCCharacter::SetDraggedBy(APawn* By, bool bDrag)
{
	ABCCharacter* Friend = Cast<ABCCharacter>(By);
	if (!HasAuthority() || !Friend || Friend == this)
	{
		return;
	}
	if (!bDrag)
	{
		if (Helpless.Dragger == By)
		{
			Helpless.Dragger = nullptr;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
			Friend->Dragging = nullptr;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Dragging, Friend);
			// Speed and movement checks go back to normal in TickHelpless.
		}
		return;
	}
	const bool bCan = Condition == EBCCondition::Down && bPlayerSide && Friend->IsPlayerSide() && !Helpless.Dragger && !Down.Reviver && !GetAttachParentActor() && Friend->CanAct() && !Friend->Dragging
		&& Friend->GetHoldStance() != EBCHoldStance::Carry && FVector::DistSquared(Friend->GetActorLocation(), GetActorLocation()) < FMath::Square(220.0);
	if (!bCan)
	{
		return;
	}
	if (Friend->GetHoldStance() == EBCHoldStance::LongGun)
	{
		// One hand is on the collar. A pistol may stay out.
		if (IBCCombatantInterface* Combatant = Friend->GetCombatant())
		{
			Combatant->SetHolstered(true);
			Friend->HoldStance = EBCHoldStance::None;
			MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, HoldStance, Friend);
		}
	}
	PressWound(false);
	Helpless.Dragger = Friend;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Helpless, this);
	Friend->Dragging = this;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCCharacter, Dragging, Friend);
	Friend->SetSpeedScale(DragSource, DragSpeedShare);
	Friend->bWasDragging = true;
	bWasDragged = true;
	// Their own machine draws the same rope; small differences are not worth a jerk.
	BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = true;
}

void ABCCharacter::FollowDragger(float DeltaSeconds)
{
	if (GetLocalRole() == ROLE_SimulatedProxy || bRagdoll || GetAttachParentActor())
	{
		return;
	}
	// A rope of fixed length: nothing happens until it is tight.
	const FVector Hand = Helpless.Dragger->GetActorLocation();
	const FVector Here = GetActorLocation();
	const FVector Apart(Here.X - Hand.X, Here.Y - Hand.Y, 0.0);
	const double Distance = Apart.Size();
	if (Distance < 1.0)
	{
		return;
	}
	const FVector Along = Apart / Distance;
	// The head goes towards the friend. The clip lies on its back with the head behind, the computed pose on its belly with the head ahead.
	const UBCAnimSet* Set = Appearance->GetAnimSet();
	const bool bOnBack = Set && Set->Find(TEXT("down"));
	const float Yaw = static_cast<float>((bOnBack ? Along : -Along).Rotation().Yaw);
	const FRotator Facing(0.f, FMath::FixedTurn(static_cast<float>(GetActorRotation().Yaw), Yaw, 200.f * DeltaSeconds), 0.f);
	if (Distance <= DragLength)
	{
		SetActorRotation(Facing);
		return;
	}
	FVector Goal(Hand.X + Along.X * DragLength, Hand.Y + Along.Y * DragLength, Here.Z);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCDrag), false, this);
	Params.AddIgnoredActor(Helpless.Dragger);
	const UWorld* World = GetWorld();
	FHitResult Hit;
	// Low, where the body is: over a kerb, but not through a wall.
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Low(0.0, 0.0, 45.0 - Half);
	if (World->LineTraceSingleByChannel(Hit, Here + Low, Goal + Low, ECC_WorldStatic, Params))
	{
		return;
	}
	if (World->LineTraceSingleByChannel(Hit, Goal + Low + FVector(0.0, 0.0, 20.0), Goal - FVector(0.0, 0.0, Half + 60.0), ECC_WorldStatic, Params))
	{
		Goal.Z = Hit.ImpactPoint.Z + Half + 2.0;
	}
	SetActorLocationAndRotation(Goal, Facing, false, nullptr, ETeleportType::None);
}
