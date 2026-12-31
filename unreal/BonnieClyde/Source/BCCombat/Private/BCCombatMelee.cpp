// UBCCombatComponent: blows, guard, takedowns, grabs, and the help a gamepad player gets with aiming.

#include "BCAbilitySystemComponent.h"
#include "BCBallistics.h"
#include "BCCombatAbilities.h"
#include "BCCombatComponent.h"
#include "BCFeel.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatSubsystem.h"
#include "BCCombatTags.h"
#include "BCCombatWorldComponent.h"
#include "BCDestructible.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Net/Core/PushModel/PushModel.h"

namespace
{
	/** A raised guard this fresh turns a blow back on its owner. */
	constexpr double GParryWindow = 0.22;
	constexpr float GChokeSeconds = 3.f;

	/** What the hands do with whatever they hold: a gun becomes a club. */
	FBCWeaponDef BCBlowOf(const FBCWeaponDef& Held)
	{
		if (Held.IsMelee())
		{
			return Held;
		}
		FBCWeaponDef Blow = FBCWeapons::Get(FBCWeapons::Fists);
		if (Held.IsGun())
		{
			Blow.Id = Held.Id;
			Blow.Damage = Held.bLong ? 30.f : 21.f;
			Blow.Reach = Held.bLong ? 145.f : 130.f;
			Blow.Rate = Held.bLong ? 0.85f : 0.6f;
			Blow.WindUp = Held.bLong ? 0.26f : 0.19f;
			Blow.Stagger = 0.6f;
			Blow.Push = 2.4f;
			Blow.bNonLethal = true;
		}
		return Blow;
	}
}

bool UBCCombatComponent::BeginMelee(bool bHeavy)
{
	const double Time = Now();
	if (!CanAct() || GetVehicle() || Time < NextSwing - (IsLocal() ? 0.0 : 0.15))
	{
		return false;
	}
	if (GrapplePartner && !bIsHeld)
	{
		bChoking = true;
		NextSwing = Time + 0.5;
		SetAction(EBCCombatAction::GrappleChoke, GChokeSeconds, 0, true);
		return true;
	}
	const FBCWeaponDef Blow = BCBlowOf(GetWeapon());
	CancelReload();
	Combo = !bHeavy && Time - LastSwing < 1.15 ? (Combo + 1) % 3 : 0;
	LastSwing = Time;
	const float Slow = bHeavy ? 1.55f : Combo == 2 ? 1.2f : 1.f;
	NextSwing = Time + Blow.Rate * Slow;
	if (IsServer())
	{
		HitTime = Time + Blow.WindUp * Slow;
		bHeavySwing = bHeavy;
		SwingStep = Combo;
	}
	SetAction(bHeavy ? EBCCombatAction::MeleeHeavy : EBCCombatAction::MeleeSwing, Blow.Rate * Slow, static_cast<uint8>(Combo), true);
	return true;
}

void UBCCombatComponent::TickMelee()
{
	if (HitTime > 0.0 && Now() >= HitTime)
	{
		HitTime = 0.0;
		if (CanAct())
		{
			ResolveMelee();
		}
	}
}

void UBCCombatComponent::ResolveMelee()
{
	UBCCombatSubsystem* World = Sub();
	UBCCombatWorldComponent* State = UBCCombatWorldComponent::Find(GetWorld());
	if (!World || !State)
	{
		return;
	}
	const FBCWeaponDef Blow = BCBlowOf(GetWeapon());
	const FVector From = GetShoulder();
	const FVector Ahead = GetOwner()->GetActorForwardVector();

	// A remote player swings at where they saw people: one round trip ago.
	double Time = -1.0;
	const APlayerController* Player = GetOwningPlayer();
	if (Player && !IsLocal() && Player->PlayerState)
	{
		Time = World->GetServerTime() - FMath::Clamp(Player->PlayerState->GetPingInMilliseconds() * 0.001, 0.0, UBCCombatSubsystem::MaxRewind);
	}

	TArray<UBCCombatComponent*> Near;
	World->GatherPeople(GetOwner()->GetActorLocation(), Blow.Reach + 350.f, Near);
	UBCCombatComponent* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	FVector BestPoint = FVector::ZeroVector;
	for (UBCCombatComponent* Person : Near)
	{
		if (Person == this || Person->GetCondition() == EBCCondition::Dead || Person->GetVehicle() || (IsPlayerSide() && Person->IsPlayerSide() && (!State->IsFriendlyFire() || !GetOwningPlayer())))
		{
			continue;
		}
		const FVector Chest = World->GetChest(Person, Time);
		const FVector Offset = Chest - From;
		const float Gap = static_cast<float>(Offset.Size2D()) - 26.f;
		if (Gap > Blow.Reach + 12.f || FMath::Abs(Offset.Z) > 130.0)
		{
			continue;
		}
		const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(FVector::DotProduct(Offset.GetSafeNormal2D(), Ahead)), -1.f, 1.f)));
		if (Gap > 25.f && Angle > Blow.ArcDegrees + 14.f)
		{
			continue;
		}
		const float Score = Gap + Angle * 1.2f + (Person->GetCondition() == EBCCondition::Able ? 0.f : 90.f);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Person;
			BestPoint = Chest;
		}
	}

	static const FName MeleeDamage(TEXT("meleeDamage"));
	FBCDamageInfo Info;
	Info.Kind = Blow.bNonLethal ? EBCDamageKind::Blunt : EBCDamageKind::Blade;
	Info.Weapon = Blow.Id;
	Info.Instigator = GetOwner();
	Info.bNonLethal = Blow.bNonLethal;
	Info.Direction = Ahead;
	Info.Amount = Blow.Damage * CastMod(MeleeDamage) * (bHeavySwing ? 1.7f : SwingStep == 2 ? 1.45f : 1.f + 0.1f * SwingStep);

	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	FHitResult Solid;
	FVector Point;
	const FVector Reach = Best ? BestPoint : From + Ahead * (Blow.Reach + 20.0);
	const bool bBlocked = World->TraceSolid(From, Reach, -1.0, Ignore, Solid, Point);
	if (bBlocked)
	{
		// The window, crate, door or car in front takes it.
		AActor* Target = Solid.GetActor();
		if (Target && !Target->IsA<ACharacter>())
		{
			if (!Target->IsA<ABCDestructible>())
			{
				if (ABCDestructible* Thing = ABCDestructible::FromHit(Solid.GetComponent(), Solid.Item, Solid.ImpactPoint))
				{
					Target = Thing;
				}
			}
			Info.Location = Solid.ImpactPoint;
			Info.Normal = Solid.ImpactNormal;
			Info.Component = Solid.GetComponent();
			State->DealDamage(Target, Info);
			if (UPrimitiveComponent* Component = Solid.GetComponent())
			{
				if (Component->IsSimulatingPhysics())
				{
					Component->AddImpulseAtLocation(Ahead * Blow.Push * 6000.0, Solid.ImpactPoint, NAME_None);
				}
			}
		}
		if (!Cast<ABCDestructible>(Target) || !Best)
		{
			return;
		}
	}
	if (!Best)
	{
		return;
	}

	AActor* Victim = Best->GetOwner();
	const FVector Toward = (Victim->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
	const bool bBehind = FVector::DotProduct(Victim->GetActorForwardVector(), Toward) > 0.45;
	Info.Location = BestPoint;
	Info.Direction = Toward.IsNearlyZero() ? Ahead : Toward;
	Info.Normal = -Info.Direction;

	if (bBehind && bHeavySwing && !Best->IsPlayerSide() && Best->CanAct() && !Best->HasBit(BCStateBit::Aiming))
	{
		// They never knew anyone was there.
		SetAction(EBCCombatAction::Takedown, 1.f, 0, false);
		Info.Amount = 1000.f;
		Best->ReceiveDamage(Info);
		return;
	}
	if (Best->IsBlocking() && Best->CanAct() && !bBehind)
	{
		if (Best->Now() - Best->BlockStart < GParryWindow)
		{
			Best->SetAction(EBCCombatAction::Parry, 0.5f, 0, false);
			StaggerUntil = Now() + 0.9;
			SetWoundBit(BCStateBit::Staggered, true);
			SetAction(EBCCombatAction::Stagger, 0.9f, 0, false);
			return;
		}
		Info.Amount *= bHeavySwing ? 0.5f : 0.2f;
	}
	else
	{
		const float Daze = Blow.Stagger * (bHeavySwing || SwingStep == 2 ? 1.5f : 0.7f) * (Best->IsPlayerSide() ? 0.4f : 1.f);
		Best->StaggerUntil = FMath::Max(Best->StaggerUntil, Now() + Daze);
		Best->SetWoundBit(BCStateBit::Staggered, true);
		Best->SetAction(EBCCombatAction::Stagger, Daze, 0, false);
	}
	Best->ReceiveDamage(Info);
	// Players predict their own movement, so only the others are pushed about.
	if (ACharacter* Person = Best->GetPerson())
	{
		if (!Best->GetOwningPlayer() && Best->GetCondition() == EBCCondition::Able && !Best->IsBeingHeld())
		{
			Person->LaunchCharacter(Info.Direction * Blow.Push * 100.0, false, false);
		}
	}
}

// ---------------------------------------------------------------- grabs

bool UBCCombatComponent::PressGrapple()
{
	if (!CanAct() || GetVehicle())
	{
		return false;
	}
	if (!IsServer())
	{
		ActionEvent.Broadcast(GrapplePartner ? EBCCombatAction::GrappleShove : EBCCombatAction::GrappleStart, GetEquipped(), 0.4f, 0);
		return true;
	}
	if (GrapplePartner)
	{
		ReleaseGrapple(true);
		return true;
	}
	UBCCombatSubsystem* World = Sub();
	const ACharacter* Self = GetPerson();
	if (!World || !Self || Now() < NextSwing - 0.15 || (FBCWeapons::Get(Equipped).Hands > 1 && !IsHolstered() && FBCWeapons::Get(Equipped).IsGun()))
	{
		return false;
	}
	NextSwing = Now() + 0.5;
	SetAction(EBCCombatAction::GrappleStart, 0.4f, 0, true);
	TArray<UBCCombatComponent*> Near;
	World->GatherPeople(Self->GetActorLocation(), 175.f, Near);
	UBCCombatComponent* Best = nullptr;
	double BestScore = 0.35;
	for (UBCCombatComponent* Person : Near)
	{
		// Partners are never grabbed, nor anybody a player steers, nor a hostage somebody already holds.
		if (Person == this || Person->IsPlayerSide() || Person->GetOwningPlayer() || Person->GetVehicle() || Person->IsBeingHeld() || !Person->GetPerson() || Person->GetPerson()->GetAttachParentActor()
			|| (Person->GetCondition() != EBCCondition::Able && Person->GetCondition() != EBCCondition::Surrendered))
		{
			continue;
		}
		const FVector Toward = (Person->GetOwner()->GetActorLocation() - Self->GetActorLocation()).GetSafeNormal2D();
		const double Score = FVector::DotProduct(Toward, Self->GetActorForwardVector());
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Person;
		}
	}
	if (!Best)
	{
		return true;
	}
	ACharacter* Victim = Best->GetPerson();
	const FVector Toward = (Victim->GetActorLocation() - Self->GetActorLocation()).GetSafeNormal2D();
	const bool bBehind = FVector::DotProduct(Victim->GetActorForwardVector(), Toward) > 0.2;
	const bool bDazed = Best->HasBit(BCStateBit::Staggered) || Best->HasBit(BCStateBit::Gassed) || Best->GetCondition() == EBCCondition::Surrendered;
	if (!bBehind && !bDazed && FMath::FRand() < 0.45f)
	{
		// Seen coming: they tear loose and we stand there with open arms.
		Best->SetAction(EBCCombatAction::GrappleShove, 0.5f, 0, false);
		StaggerUntil = Now() + 0.5;
		SetWoundBit(BCStateBit::Staggered, true);
		return true;
	}
	if (Best->GetCondition() == EBCCondition::Surrendered)
	{
		Best->EndSurrender();
	}
	GrapplePartner = Victim;
	Best->GrapplePartner = GetOwner();
	Best->bIsHeld = true;
	Best->CancelReload();
	Best->HitTime = 0.0;
	Choke = 0.f;
	bChoking = false;
	GrabbedAt = Now();
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, GrapplePartner, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, GrapplePartner, Best);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, bIsHeld, Best);
	if (Victim->GetCharacterMovement())
	{
		Victim->GetCharacterMovement()->StopMovementImmediately();
		Victim->GetCharacterMovement()->DisableMovement();
	}
	Victim->SetActorRotation(Self->GetActorRotation());
	Victim->AttachToActor(GetOwner(), FAttachmentTransformRules::KeepWorldTransform);
	Victim->SetActorRelativeLocation(FVector(38.0, 0.0, 0.0));
	Best->SetAction(EBCCombatAction::Held, 1.f, 0, false);
	UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_Grappled, GetOwner(), Victim, Victim->GetActorLocation(), NAME_None, 0.f);
	return true;
}

void UBCCombatComponent::TickGrapple(float DeltaTime)
{
	if (!GrapplePartner || bIsHeld)
	{
		return;
	}
	UBCCombatComponent* Held = GrapplePartner->FindComponentByClass<UBCCombatComponent>();
	// Nobody is carried into a car at arm's length.
	if (!Held || !CanAct() || GetVehicle() || !Held->bIsHeld || Held->GetCondition() != EBCCondition::Able)
	{
		ReleaseGrapple(false);
		return;
	}
	if (bChoking)
	{
		Choke += DeltaTime / GChokeSeconds;
		if (Choke >= 1.f)
		{
			ReleaseGrapple(false);
			Held->KnockOut(FMath::FRandRange(25.f, 45.f), GetOwner());
		}
		return;
	}
	// An armed man at someone's ear is obeyed; bare hands lose their grip after a while.
	const FBCWeaponDef& Weapon = FBCWeapons::Get(Equipped);
	const bool bArmed = !IsHolstered() && (Weapon.IsGun() || Weapon.Id == FName(TEXT("knife")));
	if (!bArmed && Now() - GrabbedAt > 6.0)
	{
		Held->SetAction(EBCCombatAction::GrappleShove, 0.5f, 0, false);
		StaggerUntil = Now() + 0.6;
		SetWoundBit(BCStateBit::Staggered, true);
		SetAction(EBCCombatAction::Stagger, 0.6f, 0, false);
		ReleaseGrapple(false);
	}
}

void UBCCombatComponent::ReleaseGrapple(bool bShove)
{
	if (!GrapplePartner || bIsHeld)
	{
		return;
	}
	AActor* Partner = GrapplePartner;
	GrapplePartner = nullptr;
	bChoking = false;
	Choke = 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, GrapplePartner, this);
	SetAction(bShove ? EBCCombatAction::GrappleShove : EBCCombatAction::GrappleEnd, 0.4f, 0, true);
	UBCCombatComponent* Held = IsValid(Partner) ? Partner->FindComponentByClass<UBCCombatComponent>() : nullptr;
	if (!Held)
	{
		return;
	}
	Held->GrapplePartner = nullptr;
	Held->bIsHeld = false;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, GrapplePartner, Held);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, bIsHeld, Held);
	ACharacter* Victim = Held->GetPerson();
	if (!Victim)
	{
		return;
	}
	Victim->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Victim->SetActorRotation(FRotator(0.0, Victim->GetActorRotation().Yaw, 0.0));
	if (Victim->GetCharacterMovement() && Held->GetCondition() != EBCCondition::Dead)
	{
		Victim->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		if (bShove)
		{
			Victim->LaunchCharacter(GetOwner()->GetActorForwardVector() * 420.0 + FVector(0.0, 0.0, 90.0), true, true);
			Held->StaggerUntil = Now() + 1.2;
			Held->SetWoundBit(BCStateBit::Staggered, true);
			Held->SetAction(EBCCombatAction::Stagger, 1.2f, 0, false);
		}
	}
}

// ---------------------------------------------------------------- aim assist

FRotator UBCCombatComponent::ApplyAimAssist(const FRotator& Look, float DeltaSeconds)
{
	const UBCCombatSubsystem* World = Sub();
	const APlayerController* Player = GetOwningPlayer();
	const FBCWeaponDef Weapon = GetWeapon();
	if (!World || !Player || !Player->IsLocalController() || !Weapon.IsGun() || IsHolstered() || !CanAct())
	{
		AssistTarget = nullptr;
		return Look;
	}
	// Asked every frame while the player aims with a stick: a pause means that the gun has just come up.
	AssistSince = Now() - AssistAsked > 0.2 ? Now() : AssistSince;
	AssistAsked = Now();
	FVector Eye;
	FRotator View;
	Player->GetPlayerViewPoint(Eye, View);
	const FVector Ahead = View.Vector();
	const bool bAimed = HasBit(BCStateBit::Aiming);
	const float Cone = bAimed ? 6.f : 3.f;

	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	const UBCCombatComponent* Best = nullptr;
	FVector BestPoint = FVector::ZeroVector;
	float BestAngle = Cone;
	for (const TWeakObjectPtr<UBCCombatComponent>& Weak : World->GetPeople())
	{
		const UBCCombatComponent* Person = Weak.Get();
		// Only people who are a danger: nobody is helped to shoot bystanders or those who gave up.
		if (!Person || Person == this || Ignore.Contains(Person->GetOwner()) || Person->GetCondition() != EBCCondition::Able || Person->IsHolstered())
		{
			continue;
		}
		const FVector Chest = World->GetChest(Person, -1.0);
		const FVector Offset = Chest - Eye;
		const double Distance = Offset.Size();
		if (Distance < 100.0 || Distance > FMath::Min(Weapon.FalloffHalf, 9000.f))
		{
			continue;
		}
		const float Angle = static_cast<float>(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Offset / Distance, Ahead), -1.0, 1.0))));
		if (Angle >= BestAngle)
		{
			continue;
		}
		FHitResult Wall;
		FVector Point;
		if (World->TraceSolid(Eye, Chest, -1.0, Ignore, Wall, Point))
		{
			continue;
		}
		BestAngle = Angle;
		Best = Person;
		BestPoint = Chest;
	}
	if (!Best)
	{
		AssistTarget = nullptr;
		return Look;
	}

	const float Close = 1.f - BestAngle / Cone;
	// Looking around slows down near a target,
	FRotator Result = Look * (1.f - (bAimed ? 0.6f : 0.3f) * Close);
	// and while the player is already moving the stick or walking, the view leans towards it.
	const bool bActive = !Look.IsNearlyZero(0.001f) || GetOwner()->GetVelocity().SizeSquared2D() > 2500.0;
	// The gun comes up onto somebody who is nearly in the middle; after a quarter of a second only a gentle hand stays.
	const bool bNew = Now() - AssistSince < 0.25;
	if (bAimed && (bActive || bNew))
	{
		const FRotator Off = ((BestPoint - Eye).Rotation() - View).GetNormalized();
		const float Pull = (bNew ? 30.f : 10.f * Close) * DeltaSeconds;
		Result.Yaw += FMath::Clamp(static_cast<float>(Off.Yaw), -Pull, Pull);
		Result.Pitch += FMath::Clamp(static_cast<float>(Off.Pitch), -Pull * 0.6f, Pull * 0.6f);
	}
	AssistTarget = Best->GetOwner();
	// 50 on the settings page is what is worked out above, 100 twice as much, 0 nothing.
	const UBCUIServiceBase* UI = UBCUIServiceBase::Get(Player);
	const float Wanted = BCFeel::Get(BCFeel::AimAssist) * FMath::Clamp((UI ? UI->GetSetting(TEXT("input.aim_assist"), 50.f) : 50.f) / 50.f, 0.f, 2.f);
	return Look + (Result - Look) * Wanted;
}
