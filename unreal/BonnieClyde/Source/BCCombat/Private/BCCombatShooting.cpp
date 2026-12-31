// UBCCombatComponent: aiming, firing, hits, recoil, reloading, throwing and shooting by the computer.

#include "BCAbilitySystemComponent.h"
#include "BCCollision.h"
#include "BCCombatAbilities.h"
#include "BCCombatComponent.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatInternal.h"
#include "BCCombatSubsystem.h"
#include "BCCombatTags.h"
#include "BCCombatWorldComponent.h"
#include "BCDestructible.h"
#include "BCFeel.h"
#include "BCThrownItem.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Misc/Guid.h"
#include "TimerManager.h"

namespace
{
	/** Shots that may arrive in one bundle after a hiccup of the line. */
	constexpr double GBurstAllowance = 3.5;
	/** Degrees the server lets a claimed cone be tighter than its own estimate. */
	constexpr float GSpreadTolerance = 0.7f;
}

// ---------------------------------------------------------------- where shots start and go

FVector UBCCombatComponent::GetShoulder() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return (Pawn ? Pawn->GetPawnViewLocation() : GetOwner()->GetActorLocation()) - FVector(0.0, 0.0, 12.0);
}

void UBCCombatComponent::FindCover(FBCCoverInfo& Out) const
{
	Out = FBCCoverInfo();
	const IBCCombatPawnInterface* Pawn = BCPawnSide(GetOwner());
	if (Pawn && Pawn->GetCoverInfo(Out))
	{
		return;
	}
	const ACharacter* Person = GetPerson();
	if (!Person || (!Person->bIsCrouched && !HasBit(BCStateBit::Blind)))
	{
		return;
	}
	// Nobody keeps track of cover for this character: something at waist height right in front will do.
	const FVector Feet = GetFeet();
	const FVector Ahead = GetOwner()->GetActorForwardVector();
	FCollisionQueryParams Params(FName(TEXT("BCCover")), false, GetOwner());
	FHitResult Low;
	if (!GetWorld()->LineTraceSingleByChannel(Low, Feet + FVector(0.0, 0.0, 60.0), Feet + FVector(0.0, 0.0, 60.0) + Ahead * 110.0, ECC_Visibility, Params))
	{
		return;
	}
	FHitResult Unused;
	const auto IsOpen = [&](const FVector& From) { return !GetWorld()->LineTraceSingleByChannel(Unused, From, From + Ahead * 130.0, ECC_Visibility, Params); };
	const FVector Right = GetOwner()->GetActorRightVector();
	Out.bInCover = true;
	Out.Normal = Low.ImpactNormal;
	Out.bLow = IsOpen(Feet + FVector(0.0, 0.0, 140.0));
	Out.bOpenRight = IsOpen(Feet + FVector(0.0, 0.0, 120.0) + Right * 60.0);
	Out.bOpenLeft = IsOpen(Feet + FVector(0.0, 0.0, 120.0) - Right * 60.0);
}

FVector UBCCombatComponent::GetShotOrigin(const FVector& Aim) const
{
	FVector Origin = GetShoulder();
	if (GetVehicle())
	{
		return Origin;
	}
	FBCCoverInfo Cover;
	FindCover(Cover);
	// Shooting away from the cover needs no leaning.
	if (!Cover.bInCover || FVector::DotProduct(Aim, Cover.Normal) > 0.2)
	{
		return Origin;
	}
	const FVector Into = -Cover.Normal.GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Into);
	if (Cover.bLow)
	{
		Origin.Z = FMath::Max(Origin.Z, GetFeet().Z + 138.0);
		Origin += Into * 25.0;
	}
	else if (Cover.bOpenRight && (!Cover.bOpenLeft || FVector::DotProduct(Aim, Right) > 0.0))
	{
		Origin += Right * 52.0 + Into * 25.0;
	}
	else if (Cover.bOpenLeft)
	{
		Origin += Right * -52.0 + Into * 25.0;
	}
	return Origin;
}

void UBCCombatComponent::GatherIgnored(TArray<AActor*>& Out) const
{
	Out.Reset();
	Out.Add(GetOwner());
	if (AActor* Vehicle = GetVehicle())
	{
		Out.Add(Vehicle);
		// Nobody shoots whoever sits beside them.
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Vehicle);
		for (int32 Seat = 0; Seats && Seat < Seats->GetNumSeats(); ++Seat)
		{
			if (APawn* Beside = Seats->GetOccupant(Seat))
			{
				Out.AddUnique(Beside);
			}
		}
	}
	if (GrapplePartner)
	{
		Out.AddUnique(GrapplePartner);
	}
	// Hostages taken through the AI module hang on us as well, in front of the gun.
	TArray<AActor*> Carried;
	GetOwner()->GetAttachedActors(Carried);
	for (AActor* Actor : Carried)
	{
		if (Actor && Actor->IsA<ACharacter>())
		{
			Out.AddUnique(Actor);
		}
	}
	const UBCCombatWorldComponent* State = UBCCombatWorldComponent::Find(GetWorld());
	if (State && State->IsFriendlyFire() && GetOwningPlayer())
	{
		return;
	}
	if (const UBCCombatSubsystem* World = Sub())
	{
		for (const TWeakObjectPtr<UBCCombatComponent>& Weak : World->GetPeople())
		{
			// Partners never block each other's line: in co-op that only causes quarrels.
			if (Weak.IsValid() && Weak.Get() != this && Weak->GetOwner() && IsPlayerSide() && Weak->IsPlayerSide())
			{
				Out.AddUnique(Weak->GetOwner());
			}
		}
	}
}

void UBCCombatComponent::GetLook(FVector& Eye, FVector& Ahead) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Player = GetOwningPlayer();
	Eye = GetShoulder();
	Ahead = Pawn ? Pawn->GetBaseAimRotation().Vector() : GetOwner()->GetActorForwardVector();
	if (Player && Player->IsLocalController())
	{
		FRotator View;
		Player->GetPlayerViewPoint(Eye, View);
		Ahead = View.Vector();
		// Nothing between the camera and the shoulder may be hit.
		Eye += Ahead * FMath::Max(0.0, FVector::DotProduct(GetShoulder() - Eye, Ahead));
	}
	else if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(GetOwner()))
	{
		Person->GetAimRay(Eye, Ahead);
	}
}

FVector UBCCombatComponent::GetAimDirection(FVector& Origin) const
{
	const APlayerController* Player = GetOwningPlayer();
	FVector Eye;
	FVector Ahead;
	GetLook(Eye, Ahead);
	Origin = GetShotOrigin(Ahead);
	const UBCCombatSubsystem* World = Sub();
	if (!World)
	{
		return Ahead;
	}
	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	const FVector Far = Eye + Ahead * 50000.0;
	FHitResult Solid;
	FVector Point = Far;
	World->TraceSolid(Eye, Far, -1.0, Ignore, Solid, Point);
	FBCPersonHit Body;
	if (World->TracePeople(Eye, Point, -1.0, Ignore, Body, true))
	{
		Point = Body.Location;
	}
	// Figures of the crowd stop no trace. Without them the bullet would go from the shoulder to the wall behind, and past whoever stands under the mark.
	FVector Figure;
	const IBCAIService* Crowd = Player ? IBCAIService::Get(this) : nullptr;
	if (Crowd && Crowd->FindCrowdOnRay(Eye, FVector::DistSquared(Eye, Point) > FMath::Square(20000.0) ? Eye + Ahead * 20000.0 : Point, 0.f, Figure))
	{
		Point = Figure;
	}
	bool bPerson = Body.Person != nullptr;
	if (Player && !bPerson && World->TraceNear(Eye, FVector::DistSquared(Eye, Point) < FMath::Square(600.0) ? Point : Eye + Ahead * 600.0, 8.f, Ignore, Body))
	{
		// A few steps away the mark may lie between arm and chest: the person is meant all the same.
		Point = Body.Location;
		bPerson = true;
	}
	const FVector Line = Point - Origin;
	if (bPerson && Line.SizeSquared() > 100.0 && FVector::DotProduct(Line, Ahead) > 0.0)
	{
		// Somebody at arm's length stands under the mark, and half a step beside the line of the shoulder. Straight ahead would go past them.
		return Line.GetSafeNormal();
	}
	// A wall right under the muzzle would turn the gun sideways.
	return Line.SizeSquared() < FMath::Square(90.0) || FVector::DotProduct(Line.GetSafeNormal(), Ahead) < 0.3 ? Ahead : Line.GetSafeNormal();
}

EBCSight UBCCombatComponent::GetSight() const
{
	if (!IsLocal() || !GetOwningPlayer())
	{
		// Only whoever looks along the gun knows.
		return EBCSight::Nothing;
	}
	if (Now() - SightTime > 0.05)
	{
		SightTime = Now();
		Sight = FindSight();
	}
	return Sight;
}

EBCSight UBCCombatComponent::FindSight() const
{
	const UBCCombatSubsystem* World = Sub();
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	if (!World || IsHolstered() || !Weapon.IsGun())
	{
		SparedWho.Reset();
		return EBCSight::Nothing;
	}
	const auto IsUp = [](const FBCPersonHit& Hit) { return Hit.Person && (Hit.Person->GetCondition() == EBCCondition::Able || Hit.Person->GetCondition() == EBCCondition::Surrendered); };
	FVector Origin;
	const FVector Direction = GetAimDirection(Origin);
	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	const FVector Far = Origin + Direction * FMath::Max(12000.0, static_cast<double>(Weapon.Range));
	FHitResult Solid;
	FVector Stop = Far;
	const FVector End = World->TraceSolid(Origin, Far, -1.0, Ignore, Solid, Stop) ? Stop : Far;
	FBCPersonHit Body;
	if (World->TracePeople(Origin, End, -1.0, Ignore, Body))
	{
		if (!IsUp(Body))
		{
			SparedWho.Reset();
			return EBCSight::Nothing;
		}
		AActor* Who = Body.Person->GetOwner();
		const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
		if (IsFriend(Body.Person) || (Missions && Missions->IsGiver(Who)))
		{
			if (SparedWho.Get() != Who || !HasBit(BCStateBit::Aiming))
			{
				SparedWho = Who;
				SparedSince = Now();
			}
			return Now() - SparedSince < 1.0 ? EBCSight::Spared : EBCSight::Person;
		}
		SparedWho.Reset();
		return FVector::Dist(Origin, Body.Location) > Weapon.Range ? EBCSight::Far : EBCSight::Person;
	}
	SparedWho.Reset();
	FVector Figure;
	const IBCAIService* Crowd = IBCAIService::Get(this);
	if (Crowd && Crowd->FindCrowdOnRay(Origin, End, 0.f, Figure))
	{
		return FVector::Dist(Origin, Figure) > Weapon.Range ? EBCSight::Far : EBCSight::Person;
	}
	// Nobody before the gun. Somebody before the eye?
	FVector Eye;
	FVector Ahead;
	GetLook(Eye, Ahead);
	const FVector Horizon = Eye + Ahead * 12000.0;
	Stop = Horizon;
	const FVector Seen = World->TraceSolid(Eye, Horizon, -1.0, Ignore, Solid, Stop) ? Stop : Horizon;
	return World->TracePeople(Eye, Seen, -1.0, Ignore, Body) && IsUp(Body) ? EBCSight::Blocked : EBCSight::Nothing;
}

bool UBCCombatComponent::InFireArc(const FVector& Direction) const
{
	const AActor* Vehicle = GetVehicle();
	const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Vehicle);
	const int32 Seat = Seats ? Seats->FindSeatOf(Cast<APawn>(GetOwner())) : INDEX_NONE;
	if (!Seats || Seat < 0)
	{
		return true;
	}
	float Middle = 0.f;
	float Half = 180.f;
	if (!Seats->GetFireArc(Seat, Middle, Half))
	{
		return false;
	}
	if (GetOwningPlayer())
	{
		// Where the mark is, there it goes, also ahead over the hood. At the wheel only the left side answered, and all other clicks did nothing.
		return true;
	}
	const FVector Local = Vehicle->GetActorTransform().InverseTransformVectorNoScale(Direction);
	return FMath::Abs(FMath::FindDeltaAngleDegrees(Middle, static_cast<float>(Local.Rotation().Yaw))) <= Half + 6.f;
}

float UBCCombatComponent::ComputeSpread(const FBCWeaponDef& Weapon) const
{
	static const FName WeaponSpread(TEXT("weaponSpread"));
	static const FName DriveBy(TEXT("driveByAccuracy"));
	static const FName Shooting(TEXT("skill.shooting"));
	const ACharacter* Person = GetPerson();
	const bool bAimed = HasBit(BCStateBit::Aiming);
	float Stance = bAimed ? 1.f : 2.2f;
	if (Condition == EBCCondition::Down)
	{
		// Flat on the ground, one arm up and a mist before the eyes
		Stance *= 2.8f;
	}
	const AActor* Vehicle = GetVehicle();
	if (Vehicle)
	{
		Stance *= 1.6f + static_cast<float>(FMath::Min(Vehicle->GetVelocity().Size() / 3000.0, 1.0)) * 0.7f;
		Stance /= FMath::Max(0.5f, CastMod(DriveBy));
		if (Weapon.Hands > 1 && !Weapon.bCarHands)
		{
			Stance *= 1.6f;
		}
	}
	else if (Person)
	{
		Stance *= 1.f + static_cast<float>(FMath::Min(Person->GetVelocity().Size2D() / 450.0, 1.4)) * 0.9f;
		if (Person->bIsCrouched)
		{
			Stance *= 0.78f;
		}
		if (Person->GetCharacterMovement() && Person->GetCharacterMovement()->IsFalling())
		{
			Stance *= 2.6f;
		}
	}
	// Shot patterns depend on the choke, not on the nerves.
	const float Steady = Weapon.Pellets > 1 ? FMath::Lerp(1.f, Stance, 0.35f) : Stance;
	float Result = Weapon.Spread * Steady + Bloom * (bAimed ? 0.75f : 1.1f);
	// A guest's shots reach the host closer together or further apart than they were fired, and the last step of the walk a little later. What was a steady first shot
	// there has to be one here, or the bullet leaves a cone three times as wide as the one on the guest's screen.
	const bool bJudges = IsServer() && !IsLocal();
	const double Late = bJudges ? 0.15 : 0.0;
	const float Rested = 0.01f + static_cast<float>(Late) * (Weapon.bAutomatic ? 5.5f : 3.6f) * FMath::Max(0.4f, Weapon.Bloom);
	if (bAimed && Weapon.Pellets == 1 && !Vehicle && GetOwningPlayer() && Bloom <= Rested && Now() - LastShot > FMath::Max(0.45, static_cast<double>(Weapon.Rate)) - Late
		&& GetOwner()->GetVelocity().SizeSquared2D() < FMath::Square(bJudges ? 140.0 : 60.0))
	{
		// Standing still with the gun at the eye: the first bullet goes where the mark is.
		Result *= 0.2f;
	}
	Result *= BCFeel::Get(BCFeel::Spread) * CastMod(WeaponSpread) * (1.12f - 0.04f * FMath::Clamp(CastMod(Shooting, 3.f), 1.f, 5.f));
	if (HasBit(BCStateBit::ArmWound))
	{
		Result *= 1.7f;
	}
	Result *= 1.f + 0.7f * GetSuppression();
	if (HasBit(BCStateBit::Blind))
	{
		Result = Result * 2.4f + 2.f;
	}
	if (HasBit(BCStateBit::Gassed))
	{
		Result = Result * 2.f + 2.5f;
	}
	return FMath::Clamp(Result, 0.02f, 15.f);
}

float UBCCombatComponent::GetSpreadDegrees() const
{
	const FBCWeaponDef Weapon = GetWeapon();
	return Weapon.IsGun() ? ComputeSpread(Weapon) : 0.f;
}

// ---------------------------------------------------------------- the trigger

void UBCCombatComponent::PressTrigger(bool bHeld)
{
	if (!bHeld)
	{
		// A tap shorter than a frame, or a moment before the gun is ready again, still counts.
		bTapWaiting = bTrigger && !bFiredThisPress;
		bTrigger = false;
		return;
	}
	bTrigger = true;
	bTapWaiting = false;
	bFiredThisPress = false;
	TriggerTime = Now();
}

void UBCCombatComponent::TickTrigger()
{
	// One click is kept until the gun can fire again, for a second at most.
	const double Ready = FMath::Max3(EquipReady, NextShot, Reload.bActive ? Reload.End : 0.0);
	bTapWaiting = bTapWaiting && !bFiredThisPress && Now() < FMath::Min(FMath::Max(TriggerTime + 0.25, Ready + 0.1), TriggerTime + 1.0);
	if (!bTrigger && !bTapWaiting)
	{
		return;
	}
	const FBCWeaponDef Weapon = GetWeapon();
	if (!CanShoot() || !Weapon.IsGun())
	{
		return;
	}
	const double Time = Now();
	if (Time < EquipReady || (bFiredThisPress && !Weapon.bAutomatic))
	{
		return;
	}
	if (Reload.bActive)
	{
		if (Weapon.ReloadStyle != EBCReloadStyle::Rounds || GetClip() <= 0)
		{
			return;
		}
		StopReload();
	}
	if (GetSight() == EBCSight::Spared)
	{
		// Not by accident. Whoever means it aims for a second.
		return;
	}
	int32 Limit = 3;
	// A slow frame owes several shots of an automatic; anything older than that is forgotten.
	NextShot = FMath::Max(NextShot, Time - Weapon.Rate * 2.0);
	NextShot = Weapon.bAutomatic && bFiredThisPress ? NextShot : FMath::Max(NextShot, TriggerTime - 0.001);
	while (Time >= NextShot && Limit-- > 0)
	{
		if (GetClip() <= 0)
		{
			bFiredThisPress = true;
			NextShot = Time + 0.32;
			ActionEvent.Broadcast(EBCCombatAction::DryFire, Weapon.Id, 0.2f, 0);
			UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_CombatFX_Action, GetOwner(), nullptr, GetOwner()->GetActorLocation(), Weapon.Id, static_cast<float>(EBCCombatAction::DryFire));
			RequestReload();
			return;
		}
		NextShot += Weapon.Rate;
		bFiredThisPress = true;
		FireLocal();
		if (!Weapon.bAutomatic || !bTrigger)
		{
			return;
		}
	}
}

void UBCCombatComponent::FireLocal()
{
	FVector Origin;
	const FVector Direction = GetAimDirection(Origin);
	if (!InFireArc(Direction))
	{
		return;
	}
	const FBCWeaponDef Weapon = GetWeapon();
	if (FireNow(Origin, Direction, ComputeSpread(Weapon)) && GetOwningPlayer())
	{
		Recoil(Weapon);
	}
	if (GetClip() == 0 && GetReserve() > 0)
	{
		// Out of rounds: load again without being asked, once the hands have settled.
		FTimerHandle Later;
		GetWorld()->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (GetClip() == 0)
			{
				RequestReload();
			}
		}), FMath::Max(0.35f, Weapon.Rate), false);
	}
}

bool UBCCombatComponent::FireNow(const FVector& Origin, const FVector& Direction, float Spread)
{
	const uint8 Index = EquippedIndex();
	const FBCWeaponDef Weapon = Tuned(Index);
	const int32 Slot = FindSlot(Index);
	if (Slot == INDEX_NONE || GetClip() <= 0)
	{
		return false;
	}
	if (static_cast<int16>(NextShotId - AckedShot) < 0)
	{
		// Somebody else counted before us.
		NextShotId = AckedShot;
	}
	++NextShotId;
	if (IsServer())
	{
		--Slots[Slot].Clip;
		AckedShot = NextShotId;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, AckedShot, this);
		MarkSlots();
		Shoot(Weapon, Index, NextShotId, Origin, Direction, Spread, -1.0);
		return true;
	}
	FBCShotRequest Shot;
	Shot.ShotId = NextShotId;
	Shot.Weapon = Index;
	Shot.Flags = (HasBit(BCStateBit::Aiming) ? 1 : 0) | (HasBit(BCStateBit::Blind) ? 2 : 0);
	Shot.Spread = static_cast<uint8>(FMath::Clamp(FMath::CeilToInt(Spread * 16.f), 0, 255));
	Shot.Origin = Origin;
	Shot.Direction = Direction;
	Shot.ViewTime = static_cast<float>(ViewTime());

	Pending.RemoveAll([this](const FPendingShot& Old) { return static_cast<int16>(Old.Id - AckedShot) <= 0; });
	FPendingShot& Waiting = Pending.AddDefaulted_GetRef();
	Waiting.Id = NextShotId;
	Waiting.Weapon = Index;
	ServerFire(Shot);
	// The same cone the server will work with. Where in it the bullets go is a guess; the server decides.
	Shoot(Weapon, Index, NextShotId, Origin, Direction, Shot.Spread / 16.f, -1.0);
	return true;
}

bool UBCCombatComponent::ServerFire_Validate(const FBCShotRequest& Shot)
{
	return !Shot.Origin.ContainsNaN() && !Shot.Direction.ContainsNaN() && FMath::IsFinite(Shot.ViewTime);
}

bool UBCCombatComponent::IsOriginClear(const FVector& Origin) const
{
	const FVector Middle = GetOwner()->GetActorLocation();
	// Straight up first: leaning over low cover is allowed.
	FVector From(Middle.X, Middle.Y, FMath::Max(Origin.Z, Middle.Z));
	FCollisionQueryParams Params(FName(TEXT("BCMuzzle")), false, GetOwner());
	if (const AActor* Vehicle = GetVehicle())
	{
		From = GetShoulder();
		if (FVector::DistSquared(From, Origin) < FMath::Square(300.0))
		{
			// In or next to the car.
			return true;
		}
		// A fast car is metres further on in the shooter's view than here. That stretch of road has to be open.
		Params.AddIgnoredActor(Vehicle);
	}
	FHitResult Wall;
	return !GetWorld()->LineTraceSingleByChannel(Wall, From, Origin, ECC_Visibility, Params) || !Wall.GetActor() || Wall.GetActor()->IsA<APawn>();
}

bool UBCCombatComponent::ServerAcceptShot(const FBCShotRequest& Shot, const FBCWeaponDef& Weapon)
{
	const double Time = Now();
	const int32 Slot = FindSlot(Shot.Weapon);
	if (!CanShoot() || Shot.Weapon != Equipped || Slot == INDEX_NONE || !Weapon.IsGun() || Slots[Slot].Clip <= 0 || Time < EquipReady - 0.2)
	{
		return false;
	}
	if (Reload.bActive)
	{
		if (Weapon.ReloadStyle == EBCReloadStyle::Rounds)
		{
			CancelReload();
		}
		else if (Reload.End - Time < 0.2)
		{
			FinishReload();
		}
		else
		{
			return false;
		}
	}
	// Rate of fire: time earns shots, and a few may be saved up for a bundle that arrives late.
	if (LastBudgetWeapon != Shot.Weapon)
	{
		LastBudgetWeapon = Shot.Weapon;
		ShotBudget = 1.0;
	}
	// Two for a gun that fires one by one: a shot that was lost on the way comes again together with the next.
	ShotBudget = FMath::Min(Weapon.bAutomatic ? GBurstAllowance : 2.2, ShotBudget + (Time - BudgetTime) / Weapon.Rate);
	BudgetTime = Time;
	if (ShotBudget < 0.85)
	{
		return false;
	}
	const FVector Origin = Shot.Origin;
	const AActor* Vehicle = GetVehicle();
	const double Speed = Vehicle ? Vehicle->GetVelocity().Size() : GetOwner()->GetVelocity().Size();
	if (FVector::DistSquared(Origin, GetShoulder()) > FMath::Square(150.0 + Speed * 0.4))
	{
		return false;
	}
	// The muzzle must be on our side of the wall.
	if (!IsOriginClear(Origin))
	{
		return false;
	}
	if (!InFireArc(FVector(Shot.Direction)))
	{
		return false;
	}
	ShotBudget -= 1.0;
	return true;
}

void UBCCombatComponent::ServerFire_Implementation(const FBCShotRequest& Shot)
{
	if (static_cast<int16>(Shot.ShotId - AckedShot) <= 0)
	{
		return;
	}
	// Acknowledged even when refused, so that the owner's count of rounds is put right.
	AckedShot = Shot.ShotId;
	NextShotId = Shot.ShotId;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, AckedShot, this);
	const FBCWeaponDef Weapon = Tuned(Shot.Weapon);
	if (!ServerAcceptShot(Shot, Weapon))
	{
		return;
	}
	--Slots[FindSlot(Shot.Weapon)].Clip;
	MarkSlots();
	const float Spread = FMath::Max(Shot.Spread / 16.f, ComputeSpread(Weapon) * GSpreadTolerance);
	const double Time = FMath::Clamp(static_cast<double>(Shot.ViewTime), ServerNow() - UBCCombatSubsystem::MaxRewind, ServerNow());
	Shoot(Weapon, Shot.Weapon, Shot.ShotId, Shot.Origin, FVector(Shot.Direction).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector), Spread, Time);
}

void UBCCombatComponent::Shoot(const FBCWeaponDef& Weapon, uint8 WeaponIndex, uint16 ShotId, const FVector& Origin, const FVector& Direction, float Spread, double Time)
{
	UBCCombatSubsystem* World = Sub();
	if (!World)
	{
		return;
	}
	LastShot = Now();
	Bloom = FMath::Min(Weapon.BloomMax, Bloom + Weapon.Bloom);

	const bool bServer = IsServer();
	if (bServer)
	{
		if (IBCAIService* People = IBCAIService::Get(this))
		{
			// Passers-by who were only figures in the crowd become somebody who can be hit: all who stand in the line, up to the first wall and a little behind it, not only the nearest one beside it.
			TArray<AActor*> Mine;
			GatherIgnored(Mine);
			FHitResult Wall;
			FVector End = Origin + Direction * FMath::Min(Weapon.Range, 20000.f);
			FVector Stop;
			if (World->TraceSolid(Origin, End, -1.0, Mine, Wall, Stop))
			{
				End = Stop + Direction * 300.0;
			}
			const float Width = FMath::Clamp(static_cast<float>(FVector::Dist(Origin, End)) * FMath::Tan(FMath::DegreesToRadians(Spread)) * 0.5f, 15.f, 60.f);
			for (int32 Count = 0; Count < 3; ++Count)
			{
				APawn* Real = People->PromoteCrowdOnRay(Origin, End, Width);
				if (!Real)
				{
					break;
				}
				World->Equip(Cast<ACharacter>(Real));
			}
			// The same for a passing car and the driver in it.
			const APawn* Car = GetOwningPlayer() ? People->PromoteTrafficOnRay(Origin, End) : nullptr;
			if (const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Car))
			{
				World->Equip(Cast<ACharacter>(Seats->GetOccupant(0)));
			}
		}
	}

	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	// Only the server's bullets count, and it scatters them with a number nobody can know beforehand: a modified client cannot aim against the scatter.
	FRandomStream Random(bServer ? static_cast<int32>(GetTypeHash(FGuid::NewGuid())) : FBCBallistics::ShotSeed(ShotId, WeaponIndex));
	TArray<FBCBulletPath> Paths;
	Paths.SetNum(Weapon.Pellets);
	for (FBCBulletPath& Path : Paths)
	{
		FBCBallistics::Trace(*World, Origin, FBCBallistics::Scatter(Direction, Spread, Random), Weapon, Time, Ignore, Path, GetOwningPlayer() != nullptr);
	}

	if (!bServer)
	{
		// Blood is never guessed: it follows with ClientHit when the server says that somebody was struck.
		for (FBCBulletPath& Path : Paths)
		{
			Path.Hits.RemoveAll([](const FBCBulletHit& Hit) { return Hit.Surface == EBCSurface::Flesh; });
		}
	}

	ActionEvent.Broadcast(EBCCombatAction::Fire, Weapon.Id, Weapon.Rate, 0);
	const FVector Muzzle = GetMuzzle(Weapon, Origin + Direction * 45.0);
	if (UBCCombatFXSubsystem* FX = GetNetMode() != NM_DedicatedServer ? UBCCombatFXSubsystem::Get(this) : nullptr)
	{
		const FVector Carried = GetVehicle() ? GetVehicle()->GetVelocity() : GetOwner()->GetVelocity();
		FX->Muzzle(Muzzle, Direction, Weapon, Carried);
		for (int32 Index = 0; Index < Paths.Num(); ++Index)
		{
			FX->Bullet(Muzzle, Paths[Index], Weapon, Weapon.bAutomatic ? ShotId % 3 == 0 : Index % 3 == 0, IsLocal() && GetOwningPlayer() != nullptr);
		}
		if (Weapon.Casing > 0)
		{
			const FVector Right = FVector::CrossProduct(FVector::UpVector, Direction).GetSafeNormal();
			const FVector Out = Right * FMath::FRandRange(170.f, 270.f) + FVector::UpVector * FMath::FRandRange(110.f, 210.f) - Direction * 40.0 + Carried;
			const int32 Casing = Weapon.Casing;
			const FBCWeaponDef* Fired = &Weapon;
			// A pump or a bolt throws the case out when it is worked, not when it fires.
			FTimerHandle Later;
			GetWorld()->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this, Fired, Muzzle, Direction, Out, Casing]()
			{
				// From where the gun is then, not from where it was when it fired.
				if (UBCCombatFXSubsystem* Late = UBCCombatFXSubsystem::Get(this))
				{
					Late->Casing(GetEject(*Fired, Muzzle, Direction), Out, Casing);
				}
			}), Weapon.bCycled ? Weapon.Rate * 0.35f : 0.02f, false);
		}
	}
	if (!bServer)
	{
		return;
	}

	++ShotEcho.Counter;
	ShotEcho.Weapon = WeaponIndex;
	ShotEcho.End = Weapon.Pellets > 1 ? Origin + Direction * FMath::Min(2000.f, Weapon.Range) : Paths[0].End;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, ShotEcho, this);

	DealHits(Weapon, Paths, Direction);
	NearMisses(Weapon, Origin, Weapon.Pellets > 1 ? Origin + Direction * 2500.0 : Paths[0].End, Time);
	if (Now() >= NextNoise)
	{
		NextNoise = Now() + 0.3;
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_Shot, GetOwner(), nullptr, Muzzle, Weapon.Id, Weapon.Noise);
		if (IBCAIService* People = IBCAIService::Get(this))
		{
			FBCAIStimulus Bang;
			Bang.Type = EBCAIStimulus::Gunshot;
			Bang.Position = Muzzle;
			Bang.Radius = Weapon.Noise * 100.f;
			Bang.Source = GetOwner();
			People->ReportStimulus(Bang);
		}
	}
}

void UBCCombatComponent::DealHits(const FBCWeaponDef& Weapon, const TArray<FBCBulletPath>& Paths, const FVector& Direction)
{
	struct FTally
	{
		TWeakObjectPtr<AActor> Target;
		TWeakObjectPtr<UPrimitiveComponent> Component;
		FBCDamageInfo Info;
	};
	UBCCombatWorldComponent* State = UBCCombatWorldComponent::Find(GetWorld());
	if (!State)
	{
		return;
	}
	TArray<FTally> Tallies;
	for (const FBCBulletPath& Path : Paths)
	{
		for (const FBCBulletHit& Hit : Path.Hits)
		{
			AActor* Target = Hit.Actor.Get();
			if (Hit.bExit || !Target)
			{
				continue;
			}
			UPrimitiveComponent* Component = Hit.Component.Get();
			if (!Hit.Person.IsValid())
			{
				if (ABCThrownItem* Item = Cast<ABCThrownItem>(Target))
				{
					Item->SetOff(GetOwner(), 0.02f);
					continue;
				}
				if (Component && !Target->IsA<ABCDestructible>())
				{
					if (ABCDestructible* Thing = ABCDestructible::FromHit(Component, Hit.Item, Hit.Location))
					{
						Target = Thing;
						Component = nullptr;
					}
				}
				if (Component && Component->IsSimulatingPhysics() && !Target->IsA<APawn>())
				{
					Component->AddImpulseAtLocation(Direction * Weapon.Push * 1500.0 * Hit.Scale, Hit.Location, NAME_None);
				}
			}
			float Amount = Weapon.Damage * Hit.Scale;
			if (Hit.Person.IsValid())
			{
				Amount *= Hit.Part == EBCBodyPart::Head ? (Hit.Person->IsPlayerSide() ? 1.7f : Weapon.HeadMultiplier)
					: Hit.Part == EBCBodyPart::Arm || Hit.Part == EBCBodyPart::Leg ? Weapon.LimbMultiplier : 1.f;
			}
			if (Hit.Person.IsValid() && Hit.Part == EBCBodyPart::Torso && Weapon.Pellets == 1 && GetOwningPlayer() && !Hit.Person->IsPlayerSide())
			{
				// Two bullets in the body are enough, whatever the pistol. Far away they lose their force as before.
				Amount = FMath::Max(Amount, 52.f * Hit.Scale);
			}
			// Everything one trigger pull does to one target counts as one wound. Different parts of a car stay apart.
			FTally* Tally = Tallies.FindByPredicate([&](const FTally& Old) { return Old.Target == Target && (Hit.Person.IsValid() || Old.Component == Component); });
			if (!Tally)
			{
				Tally = &Tallies.AddDefaulted_GetRef();
				Tally->Target = Target;
				Tally->Component = Component;
				Tally->Info.Kind = Weapon.Pellets > 1 ? EBCDamageKind::Pellet : EBCDamageKind::Bullet;
				Tally->Info.Weapon = Weapon.Id;
				Tally->Info.Direction = Direction;
				Tally->Info.Instigator = GetOwner();
				Tally->Info.Component = Component;
				Tally->Info.Location = Hit.Location;
				Tally->Info.Normal = Hit.Normal;
				Tally->Info.Distance = Hit.Distance;
				Tally->Info.Part = Hit.Part;
				Tally->Info.Bone = Hit.Bone;
			}
			else if (Hit.Part == EBCBodyPart::Head)
			{
				Tally->Info.Part = Hit.Part;
				Tally->Info.Bone = Hit.Bone;
				Tally->Info.Location = Hit.Location;
			}
			Tally->Info.Amount += Amount;
		}
	}
	for (const FTally& Tally : Tallies)
	{
		AActor* Target = Tally.Target.Get();
		if (!Target)
		{
			continue;
		}
		if (const ACharacter* Fallen = Cast<ACharacter>(Target))
		{
			// The dead feel nothing, but a bullet moves them.
			USkeletalMeshComponent* Body = Fallen->GetMesh();
			const FName Bone = Body && Body->GetBodyInstance(Tally.Info.Bone) ? Tally.Info.Bone : FName(TEXT("hips"));
			if (Body && Body->IsSimulatingPhysics(Bone))
			{
				Body->AddImpulseAtLocation(Direction * FMath::Max(Weapon.Push, 0.5f) * 2500.0, Tally.Info.Location, Bone);
			}
		}
		const float Dealt = State->DealDamage(Target, Tally.Info);
		if (Dealt > 0.f && GetOwningPlayer() && Target->IsA<APawn>() && !Target->IsA<ACharacter>())
		{
			if (IsLocal())
			{
				ClientHit_Implementation(false, false, true, FVector::ZeroVector);
			}
			else
			{
				ClientHit(false, false, true, FVector::ZeroVector);
			}
		}
		if (ACharacter* Person = Cast<ACharacter>(Target))
		{
			const UBCCombatComponent* Combat = Person->FindComponentByClass<UBCCombatComponent>();
			if (Combat && Combat->GetCondition() == EBCCondition::Dead && Weapon.Push > 2.4f && Tally.Info.Distance < 800.f && Person->GetCharacterMovement())
			{
				Person->LaunchCharacter(Direction.GetSafeNormal2D() * Weapon.Push * 90.0 + FVector(0.0, 0.0, 120.0), true, true);
			}
		}
	}
}

void UBCCombatComponent::NearMisses(const FBCWeaponDef& Weapon, const FVector& From, const FVector& To, double Time)
{
	const UBCCombatSubsystem* World = Sub();
	if (!World)
	{
		return;
	}
	static const FName SuppressionMod(TEXT("suppression"));
	const float Amount = 0.16f * CastMod(SuppressionMod) * (Weapon.IsRifleRound() ? 1.35f : 1.f) * (Weapon.Pellets > 1 ? 1.6f : 1.f);
	for (const TWeakObjectPtr<UBCCombatComponent>& Weak : World->GetPeople())
	{
		UBCCombatComponent* Person = Weak.Get();
		if (!Person || Person == this || IsFriend(Person) || !Person->GetOwner())
		{
			continue;
		}
		if (FMath::PointDistToSegmentSquared(Person->GetOwner()->GetActorLocation(), From, To) < FMath::Square(230.0))
		{
			Person->Suppress(Amount, GetOwner());
		}
	}
}

void UBCCombatComponent::OnRep_Echo()
{
	const uint8 New = ShotEcho.Counter - EchoSeen;
	EchoSeen = ShotEcho.Counter;
	// The first value a newcomer receives is history, not a volley.
	if (Now() - Born < 1.0 || New == 0)
	{
		return;
	}
	const int32 Shots = FMath::Min<int32>(New, 5);
	const float Rate = FBCWeapons::Get(ShotEcho.Weapon).Rate;
	const FBCShotEcho Echo = ShotEcho;
	ShowEcho(Echo, 0);
	for (int32 Index = 1; Index < Shots; ++Index)
	{
		FTimerHandle Later;
		GetWorld()->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this, Echo, Index]() { ShowEcho(Echo, Index); }), FMath::Min(Rate, 0.12f) * Index, false);
	}
}

void UBCCombatComponent::ShowEcho(const FBCShotEcho& Echo, int32 Shots)
{
	const UBCCombatSubsystem* World = Sub();
	const FBCWeaponDef& Weapon = FBCWeapons::Get(Echo.Weapon);
	ActionEvent.Broadcast(EBCCombatAction::Fire, Weapon.Id, Weapon.Rate, 0);
	LastShot = Now();
	UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	if (!World || !FX)
	{
		return;
	}
	const FVector Rough = (FVector(Echo.End) - GetShoulder()).GetSafeNormal(UE_SMALL_NUMBER, GetOwner()->GetActorForwardVector());
	const FVector Muzzle = GetMuzzle(Weapon, GetShoulder() + Rough * 45.0);
	const FVector Direction = (FVector(Echo.End) - Muzzle).GetSafeNormal(UE_SMALL_NUMBER, Rough);
	const FVector Carried = GetVehicle() ? GetVehicle()->GetVelocity() : GetOwner()->GetVelocity();
	FX->Muzzle(Muzzle, Direction, Weapon, Carried);

	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	FRandomStream Random(Echo.Counter * 31 + Shots);
	const int32 Bullets = Weapon.Pellets > 1 ? 5 : 1;
	for (int32 Index = 0; Index < Bullets; ++Index)
	{
		// Only the last shot's end is known; the ones before it went nearly there.
		const float Wander = Weapon.Pellets > 1 ? Weapon.Spread : Shots > 0 ? 0.8f : 0.f;
		FBCBulletPath Path;
		FBCBallistics::Trace(*World, Muzzle, Wander > 0.f ? FBCBallistics::Scatter(Direction, Wander, Random) : Direction, Weapon, -1.0, Ignore, Path);
		// People may stand a little elsewhere on this machine: their blood comes with WoundEcho.
		Path.Hits.RemoveAll([](const FBCBulletHit& Hit) { return Hit.Surface == EBCSurface::Flesh; });
		FX->Bullet(Muzzle, Path, Weapon, Index % 3 == 0 && (!Weapon.bAutomatic || (Echo.Counter + Shots) % 3 == 0), false);
	}
	if (Weapon.Casing > 0)
	{
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Direction).GetSafeNormal();
		const FBCWeaponDef* Fired = &Weapon;
		FTimerHandle Later;
		GetWorld()->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [this, Fired, Muzzle, Direction, Right, Carried]()
		{
			if (UBCCombatFXSubsystem* Late = UBCCombatFXSubsystem::Get(this))
			{
				Late->Casing(GetEject(*Fired, Muzzle, Direction), Right * 220.0 + FVector(0.0, 0.0, 160.0) + Carried, Fired->Casing);
			}
		}), Weapon.bCycled ? Weapon.Rate * 0.35f : 0.02f, false);
	}
}

// ---------------------------------------------------------------- recoil

void UBCCombatComponent::Recoil(const FBCWeaponDef& Weapon)
{
	static const FName Shooting(TEXT("skill.shooting"));
	const ACharacter* Person = GetPerson();
	float Scale = (1.15f - 0.06f * FMath::Clamp(CastMod(Shooting, 3.f), 1.f, 5.f)) * BCFeel::Get(BCFeel::Recoil);
	if (Person && Person->bIsCrouched)
	{
		Scale *= 0.8f;
	}
	if (!HasBit(BCStateBit::Aiming))
	{
		Scale *= 1.2f;
	}
	// The same way every time, so that a hand can learn it: straight up, a sway to both sides, and in a long burst to the right, as a right-handed grip gives way.
	static const float Sway[] = { 0.f, 0.25f, -0.2f, 0.35f, 0.45f, -0.1f, -0.45f, -0.3f, 0.3f, 0.7f, 0.6f, 0.2f, 0.5f, 0.9f, 0.7f, 0.3f };
	BurstShot = Now() - BurstTime < Weapon.Rate + 0.22 ? BurstShot + 1 : 0;
	BurstTime = Now();
	const int32 Beat = BurstShot < UE_ARRAY_COUNT(Sway) ? BurstShot : 8 + BurstShot % 8;
	// After eight rounds the shoulder has found the weight of the gun.
	const float Up = Weapon.KickUp * Scale * FMath::FRandRange(0.93f, 1.07f) * (BurstShot < 8 ? 1.f : 0.6f);
	const float Side = Weapon.KickSide * Scale * (Sway[Beat] + FMath::FRandRange(-0.12f, 0.12f));
	// A third is a jolt of the picture that springs back by itself. The rest moves the gun and has to be held down.
	constexpr float Jolt = 0.35f;
	if (IBCPlayerInterface* Camera = Cast<IBCPlayerInterface>(GetOwningPlayer()))
	{
		Camera->AddCameraRecoil(Up * Jolt, Side * Jolt);
		Camera->AddCameraShake(FMath::Clamp(Weapon.KickUp * 0.09f, 0.04f, 0.4f));
	}
	RecoilWaiting += FVector2D(Up, Side) * (1.f - Jolt);
}

void UBCCombatComponent::TickRecoil(float DeltaTime)
{
	APlayerController* Player = GetOwningPlayer();
	if (!Player || (RecoilWaiting.IsNearlyZero(0.001) && RecoilApplied.IsNearlyZero(0.01)))
	{
		RecoilWaiting = RecoilApplied = FVector2D::ZeroVector;
		bRecoilRuns = false;
		return;
	}
	if (bRecoilRuns)
	{
		// What the player has pulled back by hand does not come back a second time.
		const FRotator Hand = (Player->GetControlRotation() - RecoilLeft).GetNormalized();
		const auto Held = [](double Applied, double Moved) { return Applied * Moved < 0.0 ? FMath::Sign(Applied) * FMath::Max(0.0, FMath::Abs(Applied) - FMath::Abs(Moved)) : Applied; };
		RecoilApplied.X = Held(RecoilApplied.X, Hand.Pitch);
		RecoilApplied.Y = Held(RecoilApplied.Y, Hand.Yaw);
	}
	const FVector2D Kick = RecoilWaiting * (1.0 - FMath::Exp(-DeltaTime * 32.0));
	RecoilWaiting -= Kick;
	RecoilApplied += Kick * 0.6;
	FVector2D Change = Kick;
	if (Now() - LastShot > 0.14)
	{
		const FVector2D Back = RecoilApplied * (1.0 - FMath::Exp(-DeltaTime * 7.0));
		RecoilApplied -= Back;
		Change -= Back;
	}
	FRotator Look = Player->GetControlRotation() + FRotator(Change.X, Change.Y, 0.0);
	// The limit of the camera: above it the kick would pile up unseen.
	Look.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Look.Pitch), -72.0, 68.0);
	Player->SetControlRotation(Look);
	RecoilLeft = Player->GetControlRotation();
	bRecoilRuns = true;
}

// ---------------------------------------------------------------- reloading

float UBCCombatComponent::ReloadSpeed() const
{
	static const FName Shooting(TEXT("skill.shooting"));
	return (IsPlayerSide() ? 1.f + FMath::Clamp(CastMod(Shooting, 3.f), 1.f, 5.f) * 0.035f : 0.9f) * (HasBit(BCStateBit::ArmWound) ? 0.8f : 1.f);
}

bool UBCCombatComponent::IsReloading() const
{
	return Reload.bActive || HasBit(BCStateBit::Reloading);
}

bool UBCCombatComponent::BeginReload()
{
	const uint8 Index = EquippedIndex();
	const FBCWeaponDef Weapon = Tuned(Index);
	const int32 Missing = Weapon.Clip - GetClip();
	const int32 Need = FMath::Min(Missing, GetReserve());
	if (!CanAct() || !Weapon.IsGun() || Reload.bActive || Need <= 0 || FindSlot(Index) == INDEX_NONE || (GrapplePartner && Weapon.Hands > 1))
	{
		return false;
	}
	const float Speed = ReloadSpeed();
	const bool bSingle = Weapon.ReloadStyle == EBCReloadStyle::Rounds;
	float Duration = Weapon.Reload;
	if (bSingle)
	{
		Duration = 0.55f + Need * Weapon.ReloadEach;
	}
	else if (Weapon.ReloadStyle == EBCReloadStyle::Clip)
	{
		Duration = Weapon.Reload * (0.45f + 0.55f * Need / Weapon.Clip);
	}
	Duration /= Speed;
	// The server hears of it half a round trip late and its answer takes as long again: finishing that much sooner makes both ends meet.
	double Head = 0.0;
	const APlayerController* Player = GetOwningPlayer();
	if (IsServer() && !IsLocal() && Player && Player->PlayerState)
	{
		Head = FMath::Clamp(Player->PlayerState->GetPingInMilliseconds() * 0.001, 0.0, 0.2);
	}
	Reload.bActive = true;
	Reload.Weapon = Index;
	Reload.End = Now() + Duration - Head;
	Reload.Each = Weapon.ReloadEach / Speed;
	Reload.NextRound = Now() + (0.3 + Weapon.ReloadEach) / Speed - Head;
	Reload.Left = bSingle ? Need : 0;
	Reload.bCalm = false;
	Reload.Seat = GetVehicle();
	SetAction(EBCCombatAction::Reload, Duration, bSingle ? static_cast<uint8>(FMath::Min(Need, 255)) : 0, true);
	return true;
}

void UBCCombatComponent::CancelReload()
{
	Reload.bActive = false;
}

void UBCCombatComponent::StopReload()
{
	UBCAbilitySystemComponent::StopAbility(GetAbilities(), UBCAbility_Reload::StaticClass());
	CancelReload();
	SetAction(EBCCombatAction::None, 0.f, 0, true);
}

void UBCCombatComponent::FinishReload()
{
	const uint8 Index = Reload.Weapon;
	Reload.bActive = false;
	const int32 Slot = FindSlot(Index);
	if (!IsServer() || Slot == INDEX_NONE || Index != Equipped)
	{
		return;
	}
	const FBCWeaponDef Weapon = Tuned(Index);
	int32& Loose = Reserve[static_cast<int32>(Weapon.Ammo)];
	const int32 Missing = Weapon.Clip - Slots[Slot].Clip;
	const int32 Load = HasEndlessAmmo() ? Missing : FMath::Min(Missing, Loose);
	if (Load > 0)
	{
		Slots[Slot].Clip += Load;
		if (!HasEndlessAmmo())
		{
			Loose -= Load;
		}
		MarkSlots();
	}
}

void UBCCombatComponent::TickReload()
{
	if (!Reload.bActive)
	{
		return;
	}
	const double Time = Now();
	if (Reload.Weapon != EquippedIndex() || Condition != EBCCondition::Able)
	{
		CancelReload();
		return;
	}
	const ACharacter* Person = GetPerson();
	const IBCCharacterInterface* Body = IsPlayerSide() ? Cast<IBCCharacterInterface>(GetOwner()) : nullptr;
	const bool bBusy = Body && (Body->IsSprintingNow() || (Person && Person->GetCharacterMovement() && Person->GetCharacterMovement()->IsFalling()));
	Reload.bCalm |= !bBusy;
	if (Body && ((bBusy && Reload.bCalm) || Reload.Seat.Get() != GetVehicle()))
	{
		StopReload();
		return;
	}
	const bool bSingle = Tuned(Reload.Weapon).ReloadStyle == EBCReloadStyle::Rounds;
	while (bSingle && Reload.Left > 0 && Time >= Reload.NextRound)
	{
		Reload.NextRound += Reload.Each;
		--Reload.Left;
		ActionEvent.Broadcast(EBCCombatAction::ReloadRound, FBCWeapons::Get(Reload.Weapon).Id, Reload.Each, Reload.Left);
		const int32 Slot = FindSlot(Reload.Weapon);
		if (IsServer() && Slot != INDEX_NONE)
		{
			int32& Loose = Reserve[static_cast<int32>(FBCWeapons::Get(Reload.Weapon).Ammo)];
			if (HasEndlessAmmo() || Loose > 0)
			{
				++Slots[Slot].Clip;
				Loose -= HasEndlessAmmo() ? 0 : 1;
				MarkSlots();
			}
		}
	}
	if (Time >= Reload.End)
	{
		if (bSingle)
		{
			CancelReload();
		}
		else
		{
			FinishReload();
		}
		if (IsLocal())
		{
			UBCAbilitySystemComponent::StopAbility(GetAbilities(), UBCAbility_Reload::StaticClass());
		}
	}
}

// ---------------------------------------------------------------- throwing

bool UBCCombatComponent::BeginThrow()
{
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	if (!CanAct() || !Weapon.IsThrown() || GetClip() <= 0 || Now() < EquipReady - (IsLocal() ? 0.0 : 0.2))
	{
		return false;
	}
	bThrowing = true;
	ThrowStart = Now();
	return true;
}

bool UBCCombatComponent::ThrowVelocity(const FVector& Direction, float Power, FVector& Out) const
{
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	if (!Weapon.IsThrown())
	{
		return false;
	}
	Out = Direction * Weapon.ThrowSpeed * FMath::Lerp(0.35f, 1.f, Power) + FVector(0.0, 0.0, 300.0 * FMath::Lerp(0.5f, 1.f, Power));
	Out += GetVehicle() ? GetVehicle()->GetVelocity() : GetOwner()->GetVelocity() * 0.6;
	return true;
}

void UBCCombatComponent::TickThrow()
{
	if (!bThrowing)
	{
		return;
	}
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	const float Held = static_cast<float>(Now() - ThrowStart);
	if (!Weapon.IsThrown() || !CanAct())
	{
		UBCAbilitySystemComponent::StopAbility(GetAbilities(), UBCAbility_Throw::StaticClass());
		return;
	}
	if (Weapon.Damage > 0.f && !Weapon.bImpact && Held > Weapon.Fuse - 0.5f)
	{
		// Nobody holds a lit stick to the end on purpose.
		UBCAbilitySystemComponent::StopAbility(GetAbilities(), UBCAbility_Throw::StaticClass());
		return;
	}
	UBCCombatFXSubsystem* FX = GetOwningPlayer() ? UBCCombatFXSubsystem::Get(this) : nullptr;
	if (!FX || Held < 0.15f)
	{
		return;
	}
	FVector Position;
	const FVector Direction = GetAimDirection(Position);
	FVector Velocity;
	if (!ThrowVelocity(Direction, FMath::Clamp(Held / 0.8f, 0.f, 1.f), Velocity))
	{
		return;
	}
	TArray<FVector> Points;
	FCollisionQueryParams Params(FName(TEXT("BCArc")), false, GetOwner());
	if (const AActor* Vehicle = GetVehicle())
	{
		Params.AddIgnoredActor(Vehicle);
	}
	for (int32 Step = 0; Step < 45; ++Step)
	{
		const FVector Next = Position + Velocity * 0.05;
		Velocity.Z += GetWorld()->GetGravityZ() * 0.05;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Position, Next, BCCollision::Projectile, Params))
		{
			Points.Add(Hit.ImpactPoint);
			break;
		}
		Position = Next;
		if (Step > 1)
		{
			Points.Add(Position);
		}
	}
	FX->SetArc(Points);
}

void UBCCombatComponent::EndThrow(bool bCancelled)
{
	if (!bThrowing)
	{
		return;
	}
	bThrowing = false;
	if (!IsLocal())
	{
		return;
	}
	if (UBCCombatFXSubsystem* FX = GetOwningPlayer() ? UBCCombatFXSubsystem::Get(this) : nullptr)
	{
		FX->SetArc(TArray<FVector>());
	}
	const uint8 Index = EquippedIndex();
	const FBCWeaponDef& Weapon = FBCWeapons::Get(Index);
	if (bCancelled || !Weapon.IsThrown() || GetClip() <= 0 || !CanAct())
	{
		return;
	}
	const float Held = static_cast<float>(Now() - ThrowStart);
	if (static_cast<int16>(NextShotId - AckedShot) < 0)
	{
		NextShotId = AckedShot;
	}
	FVector Origin;
	FBCThrowRequest Request;
	Request.Direction = GetAimDirection(Origin);
	Request.Origin = Origin + FVector(Request.Direction) * 30.0 + FVector(0.0, 0.0, 15.0);
	Request.ThrowId = ++NextShotId;
	Request.Weapon = Index;
	// A quick tap throws with full strength; holding longer than that only aims.
	Request.Power = Held < 0.15f ? 255 : static_cast<uint8>(FMath::Clamp(Held / 0.8f, 0.f, 1.f) * 255.f);
	Request.Cooked = Held;
	if (IsServer())
	{
		ServerThrow_Implementation(Request);
		return;
	}
	FPendingShot& Waiting = Pending.AddDefaulted_GetRef();
	Waiting.Id = Request.ThrowId;
	Waiting.Weapon = Index;
	FVector Velocity;
	if (ThrowVelocity(FVector(Request.Direction), Request.Power / 255.f, Velocity))
	{
		if (ABCThrownItem* Ghost = ABCThrownItem::MakeGhost(GetWorld(), Index, Request.Origin, Velocity, GetOwner()))
		{
			Ghosts.Add(Request.ThrowId, Ghost);
		}
	}
	SetAction(EBCCombatAction::Throw, 0.6f, 0, true);
	ServerThrow(Request);
}

bool UBCCombatComponent::ServerThrow_Validate(const FBCThrowRequest& Request)
{
	return !Request.Origin.ContainsNaN() && !Request.Direction.ContainsNaN() && FMath::IsFinite(Request.Cooked);
}

void UBCCombatComponent::ServerThrow_Implementation(const FBCThrowRequest& Request)
{
	if (static_cast<int16>(Request.ThrowId - AckedShot) <= 0)
	{
		return;
	}
	AckedShot = Request.ThrowId;
	NextShotId = Request.ThrowId;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, AckedShot, this);
	bThrowing = false;
	const int32 Slot = FindSlot(Request.Weapon);
	const FBCWeaponDef& Weapon = FBCWeapons::Get(Request.Weapon);
	const double Speed = GetVehicle() ? GetVehicle()->GetVelocity().Size() : GetOwner()->GetVelocity().Size();
	if (!CanAct() || Request.Weapon != Equipped || !Weapon.IsThrown() || Slot == INDEX_NONE || Slots[Slot].Clip <= 0 || Now() < NextShot - 0.2
		|| FVector::DistSquared(Request.Origin, GetShoulder()) > FMath::Square(200.0 + Speed * 0.4) || !IsOriginClear(Request.Origin))
	{
		return;
	}
	NextShot = Now() + Weapon.Rate;
	FVector Velocity;
	const FVector Direction = FVector(Request.Direction).GetSafeNormal(UE_SMALL_NUMBER, GetOwner()->GetActorForwardVector());
	if (!ThrowVelocity(Direction, Request.Power / 255.f, Velocity))
	{
		return;
	}
	const bool bLit = Weapon.Damage > 0.f && !Weapon.bImpact;
	const float Fuse = FMath::Max(0.25f, Weapon.Fuse - (bLit ? FMath::Clamp(Request.Cooked, 0.f, Weapon.Fuse) : 0.f));
	ABCThrownItem::Throw(GetWorld(), Request.Weapon, Request.Origin, Direction.Rotation(), Velocity, Fuse, GetOwner(), Request.ThrowId);
	SetAction(EBCCombatAction::Throw, 0.6f, 0, true);
	if (!HasEndlessAmmo())
	{
		--Slots[Slot].Clip;
	}
	if (Slots[Slot].Clip <= 0)
	{
		Slots.RemoveAt(Slot);
		MarkSlots();
		EquipBest();
	}
	else
	{
		MarkSlots();
	}
}

ABCThrownItem* UBCCombatComponent::TakeGhost(uint16 ThrowId)
{
	TWeakObjectPtr<ABCThrownItem> Ghost;
	Ghosts.RemoveAndCopyValue(ThrowId, Ghost);
	return Ghost.Get();
}

// ---------------------------------------------------------------- shooting by the computer

EBCAttackResult UBCCombatComponent::AttackTarget(AActor* Target, float Skill, bool bBlind)
{
	UBCCombatSubsystem* World = Sub();
	if (!IsServer() || !World || !IsValid(Target) || !CanAct())
	{
		return EBCAttackResult::Unable;
	}
	const UBCCombatComponent* Victim = Target->FindComponentByClass<UBCCombatComponent>();
	if (Victim && (Victim->GetCondition() == EBCCondition::Dead || Victim->GetCondition() == EBCCondition::Down || Victim->GetCondition() == EBCCondition::KnockedOut))
	{
		StopAttack();
		return EBCAttackResult::Unable;
	}
	Skill = FMath::Clamp(Skill, 0.f, 1.f);
	const double Time = Now();
	if (Ai.Target.Get() != Target)
	{
		Ai = FAiState();
		Ai.Target = Target;
		Ai.Since = Time;
		Ai.Wait = Time + FMath::FRandRange(0.35f, 0.85f);
	}
	Holster(false);
	const uint8 Index = Equipped;
	const FBCWeaponDef Weapon = Tuned(Index);
	const FVector Aim = Victim ? World->GetChest(Victim, -1.0) : Target->GetActorLocation() + FVector(0.0, 0.0, 60.0);
	const float Distance = static_cast<float>((Aim - GetShoulder()).Size());
	const bool bSeated = GetVehicle() != nullptr;

	if (Weapon.IsMelee() || (Distance < 150.f && !bSeated && Victim && !Victim->GetVehicle()))
	{
		const float Reach = FMath::Max(Weapon.Reach, 125.f) + 45.f;
		if (Distance > Reach)
		{
			return EBCAttackResult::TooFar;
		}
		if (Time > Ai.Wait && BeginMelee(FMath::FRand() < 0.2f * Skill))
		{
			Ai.Wait = Time + 0.8 + FMath::FRand() * (1.4 - Skill);
		}
		return EBCAttackResult::Melee;
	}
	SetInputBit(BCStateBit::Aiming, true);
	SetInputBit(BCStateBit::Blind, bBlind);
	if (Reload.bActive)
	{
		return EBCAttackResult::Reloading;
	}
	if (Weapon.IsGun() && GetClip() <= 0)
	{
		return BeginReload() ? EBCAttackResult::Reloading : EBCAttackResult::Unable;
	}
	if (Distance > Weapon.AiRange * 1.3f)
	{
		return EBCAttackResult::TooFar;
	}

	const FVector Rough = (Aim - GetShoulder()).GetSafeNormal();
	const FVector Origin = GetShotOrigin(Rough);
	if (Time > Ai.NextLook)
	{
		Ai.NextLook = Time + FMath::FRandRange(0.16f, 0.24f);
		TArray<AActor*> Ignore;
		Ignore.Add(GetOwner());
		Ignore.Add(Target);
		if (AActor* Mine = GetVehicle())
		{
			Ignore.Add(Mine);
		}
		if (AActor* Theirs = Victim ? Victim->GetVehicle() : nullptr)
		{
			Ignore.Add(Theirs);
		}
		FHitResult Solid;
		FVector Point;
		const bool bWall = World->TraceSolid(Origin, Aim, -1.0, Ignore, Solid, Point) && FBCBallistics::Classify(Solid) != EBCSurface::Glass;
		Ai.bClear = !bWall;
		Ai.bFriendInWay = false;
		if (Ai.bClear)
		{
			FBCPersonHit Between;
			if (World->TracePeople(Origin, Aim, -1.0, Ignore, Between) && Between.Person)
			{
				Ai.bFriendInWay = IsFriend(Between.Person) || !Between.Person->IsPlayerSide();
			}
			Ai.Seen = Time;
		}
		else if (Time - Ai.Seen > 2.5)
		{
			// Losing sight means starting to aim all over again.
			Ai.Since = Time;
		}
	}
	if (!Ai.bClear || Ai.bFriendInWay)
	{
		return EBCAttackResult::Blocked;
	}

	// The aim starts poor, settles while the target stays in view, and suffers from speed, wounds and lead in the air.
	const float Settle = FMath::Clamp(static_cast<float>(Time - Ai.Since) / (1.9f - Skill), 0.f, 1.f);
	const FVector TargetVelocity = Target->GetVelocity();
	float Error = (3.6f - 2.5f * Skill) * (1.9f - Settle * 1.15f) + static_cast<float>((TargetVelocity - GetOwner()->GetVelocity() * 0.4).Size2D()) * 0.0022f + Weapon.Spread * 0.3f;
	if (GetOwner()->GetVelocity().Size2D() > 200.0)
	{
		Error *= 1.5f;
	}
	if (bSeated)
	{
		Error *= 1.45f;
	}
	if (Victim && Victim->IsPlayerSide())
	{
		// Eight guns on one player should frighten, not erase.
		int32 Crowd = 0;
		for (const TWeakObjectPtr<UBCCombatComponent>& Weak : World->GetPeople())
		{
			if (Weak.IsValid() && Weak->Ai.Target.Get() == Target && Time - Weak->Ai.Seen < 1.5 && Weak->GetCondition() == EBCCondition::Able)
			{
				++Crowd;
			}
		}
		Error *= 1.f + FMath::Max(0, Crowd - 2) * 0.22f;
		if (Target->GetVelocity().Size2D() > 450.0)
		{
			Error *= 1.2f;
		}
	}
	Error *= (1.f + 0.7f * Suppression) * (HasBit(BCStateBit::ArmWound) ? 1.7f : 1.f) * (HasBit(BCStateBit::Gassed) ? 3.f : 1.f) * (bBlind ? 2.2f : 1.f);
	if (Time > Ai.NextError)
	{
		Ai.NextError = Time + FMath::FRandRange(0.22f, 0.47f);
		const float Angle = FMath::FRandRange(0.f, UE_TWO_PI);
		const float Size = FMath::Sqrt(FMath::FRand());
		Ai.Error = FVector2D(FMath::Cos(Angle) * Size, FMath::Sin(Angle) * Size * 0.8f);
	}
	const float Flight = Weapon.IsThrown() ? Distance / Weapon.ThrowSpeed : Distance / (Weapon.MuzzleSpeed * 100.f);
	FVector Direction = (Aim + TargetVelocity * Flight * FMath::Clamp(Skill + 0.3f, 0.f, 1.f) - Origin).GetSafeNormal();
	FVector Right;
	FVector Up;
	Direction.FindBestAxisVectors(Right, Up);
	const double Radians = FMath::DegreesToRadians(Error);
	Direction = (Direction + Right * Ai.Error.X * Radians + Up * Ai.Error.Y * Radians).GetSafeNormal();

	if (Time < Ai.Wait || Time < NextShot || Time < EquipReady)
	{
		return EBCAttackResult::Aiming;
	}
	if (Weapon.IsThrown())
	{
		FBCThrowRequest Request;
		Request.ThrowId = AckedShot + 1;
		Request.Weapon = Index;
		// Enough strength to land near the target's feet on level ground.
		Request.Power = static_cast<uint8>(FMath::Clamp(FMath::Sqrt(Distance * 980.f) / Weapon.ThrowSpeed, 0.2f, 1.f) * 255.f);
		Request.Origin = Origin + Direction * 40.0;
		Request.Direction = (Direction + FVector(0.0, 0.0, 0.35)).GetSafeNormal();
		ServerThrow_Implementation(Request);
		Ai.Wait = Time + FMath::FRandRange(6.f, 11.f);
		return EBCAttackResult::Fired;
	}
	if (!Ai.bFirstGone && Victim && Victim->IsPlayerSide())
	{
		Direction = (Direction * FMath::Max(Distance, 100.f) + FVector(0.0, 0.0, 170.0)).GetSafeNormal();
	}
	if (!InFireArc(Direction))
	{
		return EBCAttackResult::Blocked;
	}
	if (Ai.Burst <= 0)
	{
		Ai.Burst = FMath::RandRange(Weapon.BurstMin, Weapon.BurstMax);
	}
	if (!FireNow(Origin, Direction, Weapon.Spread + Bloom * 0.8f))
	{
		return EBCAttackResult::Aiming;
	}
	Ai.bFirstGone = true;
	NextShot = Time + Weapon.Rate;
	if (--Ai.Burst <= 0)
	{
		Ai.Wait = Time + FMath::FRandRange(Weapon.PauseMin, Weapon.PauseMax) * (1.35f - 0.5f * Skill);
	}
	else if (!Weapon.bAutomatic)
	{
		Ai.Wait = Time + Weapon.Rate * FMath::FRandRange(1.f, 1.7f);
	}
	return EBCAttackResult::Fired;
}

void UBCCombatComponent::StopAttack()
{
	if (IsServer())
	{
		Ai = FAiState();
		SetInputBit(BCStateBit::Aiming, false);
		SetInputBit(BCStateBit::Blind, false);
	}
}
