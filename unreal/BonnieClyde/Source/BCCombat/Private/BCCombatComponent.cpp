#include "BCCombatComponent.h"

#include "BCTestMap.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "BCFall.h"
#include "BCAbilitySystemComponent.h"
#include "BCAttributeSet.h"
#include "BCCombatAbilities.h"
#include "BCCombatEffects.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatInternal.h"
#include "BCCombatSubsystem.h"
#include "BCCombatTags.h"
#include "BCCombatVisuals.h"
#include "BCCombatWorldComponent.h"
#include "BCDataSubsystem.h"
#include "BCLog.h"
#include "BCModelAsset.h"
#include "BCThrownItem.h"
#include "BCWeaponPickup.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffect.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
	const FName GHandBone(TEXT("hand_r"));
	const FName GBackBone(TEXT("chest"));

	/** cast.json as numbers: mods by name, skills as skill.<name>. */
	const TMap<FName, float>* BCCastNumbers(const UObject* WorldContext, FName CastId)
	{
		static TMap<FName, TMap<FName, float>> Table;
		if (Table.Num() == 0)
		{
			UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
			if (!Data)
			{
				return nullptr;
			}
			static const TCHAR* const Mods[] = { TEXT("weaponSpread"), TEXT("driveByAccuracy"), TEXT("magazine"), TEXT("suppression"), TEXT("meleeDamage"), TEXT("damageTaken") };
			for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(FName(TEXT("cast"))))
			{
				const TSharedPtr<FJsonObject> Person = Value.IsValid() ? Value->AsObject() : nullptr;
				FString Id;
				if (!Person.IsValid() || !Person->TryGetStringField(TEXT("id"), Id))
				{
					continue;
				}
				TMap<FName, float>& Numbers = Table.FindOrAdd(FName(*Id));
				const TSharedPtr<FJsonObject>* Block = nullptr;
				double Number = 0.0;
				if (Person->TryGetObjectField(TEXT("mods"), Block) && Block)
				{
					for (const TCHAR* Mod : Mods)
					{
						if ((*Block)->TryGetNumberField(FString(Mod), Number))
						{
							Numbers.Add(FName(Mod), static_cast<float>(Number));
						}
					}
				}
				if (Person->TryGetObjectField(TEXT("skills"), Block) && Block && (*Block)->TryGetNumberField(TEXT("shooting"), Number))
				{
					Numbers.Add(FName(TEXT("skill.shooting")), static_cast<float>(Number));
				}
			}
		}
		return Table.Find(CastId);
	}

	/** Bone names of our own skeleton first, then the usual ones of imported skeletons. Same order as BCJoint; HeadTop uses the head bone. */
	const TArray<FName>& BCJointBones(const USkeletalMeshComponent* Mesh)
	{
		static TMap<TWeakObjectPtr<const UObject>, TArray<FName>> Known;
		static const TCHAR* const Names[BCJoint::Count][3] = {
			{ TEXT("head"), TEXT("Head"), TEXT("head") }, { TEXT("neck"), TEXT("neck_01"), TEXT("Neck") }, { TEXT("chest"), TEXT("spine_03"), TEXT("spine_05") }, { TEXT("hips"), TEXT("pelvis"), TEXT("Hips") },
			{ TEXT("upper_arm_l"), TEXT("upperarm_l"), TEXT("LeftArm") }, { TEXT("lower_arm_l"), TEXT("lowerarm_l"), TEXT("LeftForeArm") }, { TEXT("hand_l"), TEXT("Hand_L"), TEXT("LeftHand") },
			{ TEXT("upper_arm_r"), TEXT("upperarm_r"), TEXT("RightArm") }, { TEXT("lower_arm_r"), TEXT("lowerarm_r"), TEXT("RightForeArm") }, { TEXT("hand_r"), TEXT("Hand_R"), TEXT("RightHand") },
			{ TEXT("upper_leg_l"), TEXT("thigh_l"), TEXT("LeftUpLeg") }, { TEXT("lower_leg_l"), TEXT("calf_l"), TEXT("LeftLeg") }, { TEXT("foot_l"), TEXT("Foot_L"), TEXT("LeftFoot") },
			{ TEXT("upper_leg_r"), TEXT("thigh_r"), TEXT("RightUpLeg") }, { TEXT("lower_leg_r"), TEXT("calf_r"), TEXT("RightLeg") }, { TEXT("foot_r"), TEXT("Foot_R"), TEXT("RightFoot") }
		};
		static const TArray<FName> Nothing;
		const UObject* Asset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
		if (!Asset)
		{
			return Nothing;
		}
		if (const TArray<FName>* Found = Known.Find(Asset))
		{
			return *Found;
		}
		TArray<FName> Bones;
		for (int32 Joint = 0; Joint < BCJoint::Count; ++Joint)
		{
			for (const TCHAR* Name : Names[Joint])
			{
				if (Mesh->GetBoneIndex(FName(Name)) != INDEX_NONE)
				{
					Bones.Add(FName(Name));
					break;
				}
			}
		}
		if (Bones.Num() != BCJoint::Count)
		{
			Bones.Reset();
		}
		if (Known.Num() >= 1000)
		{
			// Bodies come and go with the pieces of the map. Those that have gone are of no use.
			for (auto It = Known.CreateIterator(); It; ++It)
			{
				if (!It.Key().IsValid())
				{
					It.RemoveCurrent();
				}
			}
		}
		return Known.Add(Asset, Bones);
	}
}

// ---------------------------------------------------------------- life of the component

UBCCombatComponent::UBCCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	// After animation, so that muzzles are where the hands are.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetIsReplicatedByDefault(true);
	InputBits = BCStateBit::Holstered;
	Slots.AddDefaulted();
	Reserve.Init(0, static_cast<int32>(EBCAmmo::Count));
}

void UBCCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams All;
	All.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, Equipped, All);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, Stowed, All);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, Condition, All);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, WoundBits, All);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, GrapplePartner, All);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, bIsHeld, All);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, WoundEcho, All);

	FDoRepLifetimeParams Others;
	Others.bIsPushBased = true;
	Others.Condition = COND_SkipOwner;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, InputBits, Others);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, ShotEcho, Others);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, ActionState, Others);

	FDoRepLifetimeParams Mine;
	Mine.bIsPushBased = true;
	Mine.Condition = COND_OwnerOnly;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, Slots, Mine);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, Reserve, Mine);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, AckedShot, Mine);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatComponent, SuppressionRep, Mine);
}

void UBCCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	Born = Now();
	if (UBCCombatSubsystem* World = Sub())
	{
		World->Register(this);
	}
	if (IsServer() && GetOwner())
	{
		GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UBCCombatComponent::OnOwnerDamaged);
	}
	if (Condition != EBCCondition::Able)
	{
		ApplyCondition(nullptr);
	}
}

void UBCCombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsServer())
	{
		ReleaseGrapple(false);
	}
	if (UBCCombatSubsystem* World = Sub())
	{
		World->Unregister(this);
	}
	HandParts.Clear();
	BackParts.Clear();
	if (HandModel)
	{
		HandModel->DestroyComponent();
	}
	if (BackModel)
	{
		BackModel->DestroyComponent();
	}
	if (LeftGrip)
	{
		LeftGrip->DestroyComponent();
	}
	for (const TPair<uint16, TWeakObjectPtr<ABCThrownItem>>& Pair : Ghosts)
	{
		if (Pair.Value.IsValid())
		{
			Pair.Value->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UBCCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	WatchOwner();

	const FBCWeaponDef Weapon = GetWeapon();
	if (Now() - LastShot > Weapon.Rate * 0.8)
	{
		Bloom = FMath::Max(0.f, Bloom - DeltaTime * (Weapon.bAutomatic ? 5.5f : 3.6f) * FMath::Max(0.4f, Weapon.Bloom));
	}
	if (IsLocal())
	{
		TickTrigger();
		TickThrow();
		TickRecoil(DeltaTime);
		TickPutAway();
	}
	TickReload();
	if (IsServer())
	{
		TickMelee();
		TickGrapple(DeltaTime);
		ServerStep(DeltaTime);
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		UpdateModels();
		PoseWeapon(Weapon);
		ShowBurning(DeltaTime);
	}
	const float Interval = IsQuiet() ? 0.1f : 0.f;
	if (GetComponentTickInterval() != Interval)
	{
		SetComponentTickInterval(Interval);
	}
}

bool UBCCombatComponent::IsQuiet() const
{
	return !GetOwningPlayer() && !IsPlayerSide() && Condition == EBCCondition::Able && IsHolstered() && HandShown == 0 && !bTrigger && !bThrowing && !Reload.bActive && HitTime <= 0.0
		&& !GrapplePartner && !bIsHeld && WoundBits == 0 && Suppression <= 0.f && Bloom <= 0.f && Now() - LastShot > 2.0;
}

void UBCCombatComponent::WatchOwner()
{
	APlayerController* Player = GetOwningPlayer();
	UAbilitySystemComponent* System = GetAbilities();
	// The controller reaches a client after the person does, and it can change later.
	if (Player && System && System->AbilityActorInfo.IsValid() && System->AbilityActorInfo->PlayerController.Get() != Player)
	{
		System->RefreshAbilityActorInfo();
	}
	if (LastPlayer.Get() == Player)
	{
		return;
	}
	LastPlayer = Player;
	if (!IsLocal() && !IsServer())
	{
		return;
	}
	// A new pair of hands starts with nothing pressed. What the last one still held would swallow the next press.
	if (System)
	{
		System->CancelAllAbilities();
	}
	bTrigger = false;
	bThrowing = false;
	Pending.Reset();
	PredictedEquip = INDEX_NONE;
	Ai = FAiState();
	SetInputBit(BCStateBit::Aiming, false);
	SetInputBit(BCStateBit::Blind, false);
	SetInputBit(BCStateBit::Blocking, false);
	if (IsServer() && Player && !IsLocal())
	{
		// Shots were counted before this player came: the computer's, a friend's, or their own before the line dropped.
		ClientTakeOver(HasBit(BCStateBit::Holstered), AckedShot);
	}
}

// ---------------------------------------------------------------- who and where

UBCCombatSubsystem* UBCCombatComponent::Sub() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetSubsystem<UBCCombatSubsystem>() : nullptr;
}

bool UBCCombatComponent::IsServer() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

double UBCCombatComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0;
}

double UBCCombatComponent::ServerNow() const
{
	const UBCCombatSubsystem* World = Sub();
	return World ? World->GetServerTime() : Now();
}

double UBCCombatComponent::ViewTime() const
{
	// Other people are drawn a little behind the latest update because their movement is smoothed.
	return IsServer() ? -1.0 : ServerNow() - 0.05;
}

ACharacter* UBCCombatComponent::GetPerson() const
{
	return Cast<ACharacter>(GetOwner());
}

APlayerController* UBCCombatComponent::GetOwningPlayer() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return nullptr;
	}
	if (APlayerController* Player = Cast<APlayerController>(Pawn->GetController()))
	{
		return Player;
	}
	// While a player drives, the controller possesses the car but still owns the character.
	return Cast<APlayerController>(Pawn->GetOwner());
}

bool UBCCombatComponent::IsLocal() const
{
	if (const APlayerController* Player = GetOwningPlayer())
	{
		return Player->IsLocalController();
	}
	return IsServer();
}

bool UBCCombatComponent::IsPlayerSide() const
{
	const AActor* Owner = GetOwner();
	if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Owner))
	{
		return Person->IsPlayerSide();
	}
	if (const IBCAIPerson* Person = Cast<IBCAIPerson>(Owner))
	{
		return Person->GetFaction() == EBCAIFaction::Gang;
	}
	return GetOwningPlayer() != nullptr;
}

bool UBCCombatComponent::IsFriend(const UBCCombatComponent* Other) const
{
	if (!Other || Other == this)
	{
		return true;
	}
	if (IsPlayerSide() || Other->IsPlayerSide())
	{
		return IsPlayerSide() && Other->IsPlayerSide();
	}
	const IBCAIPerson* A = Cast<IBCAIPerson>(GetOwner());
	const IBCAIPerson* B = Cast<IBCAIPerson>(Other->GetOwner());
	if (!A || !B)
	{
		return !A && !B;
	}
	const auto IsLaw = [](EBCAIFaction Faction) { return Faction == EBCAIFaction::Police || Faction == EBCAIFaction::Ranger || Faction == EBCAIFaction::Guard; };
	return A->GetFaction() == B->GetFaction() || (IsLaw(A->GetFaction()) && IsLaw(B->GetFaction()));
}

AActor* UBCCombatComponent::GetVehicle() const
{
	AActor* Owner = GetOwner();
	if (const IBCCombatPawnInterface* Pawn = BCPawnSide(Owner))
	{
		if (AActor* Vehicle = Pawn->GetSeatVehicle())
		{
			return Vehicle;
		}
	}
	// A hostage hangs on a person, not in a car.
	AActor* Parent = Owner && !bIsHeld ? Owner->GetAttachParentActor() : nullptr;
	return Parent && !Parent->IsA<ACharacter>() ? Parent : nullptr;
}

float UBCCombatComponent::CastMod(FName Key, float Default) const
{
	const AActor* Owner = GetOwner();
	static const FName Shooting(TEXT("skill.shooting"));
	const bool bSkill = Key == Shooting;
	FName CastId;
	if (const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Owner))
	{
		if (!bSkill)
		{
			return Person->GetStyleMod(Key);
		}
		CastId = Person->GetCastId();
	}
	else if (const IBCCombatPawnInterface* Pawn = BCPawnSide(GetOwner()))
	{
		CastId = Pawn->GetCombatCastId();
	}
	if (CastId.IsNone())
	{
		return Default;
	}
	const TMap<FName, float>* Numbers = BCCastNumbers(this, CastId);
	const float* Found = Numbers ? Numbers->Find(Key) : nullptr;
	return Found ? *Found : Default;
}

UAbilitySystemComponent* UBCCombatComponent::GetAbilities() const
{
	if (!Abilities.IsValid())
	{
		Abilities = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner(), true);
	}
	return Abilities.Get();
}

bool UBCCombatComponent::HasBit(uint16 Bit) const
{
	return ((InputBits | WoundBits) & Bit) != 0;
}

bool UBCCombatComponent::CanAct() const
{
	return Condition == EBCCondition::Able && !bIsHeld && !HasBit(BCStateBit::Staggered);
}

bool UBCCombatComponent::CanShoot() const
{
	if (CanAct())
	{
		return true;
	}
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	return Condition == EBCCondition::Down && !bIsHeld && IsPlayerSide() && !IsHolstered() && Weapon.IsGun() && Weapon.Hands == 1 && Weapon.Pellets <= 1;
}

FVector UBCCombatComponent::GetFeet() const
{
	const ACharacter* Person = GetPerson();
	return Person && Person->GetCapsuleComponent()
		? Person->GetActorLocation() - FVector(0.0, 0.0, Person->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())
		: (GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector);
}

void UBCCombatComponent::BuildPose(FBCPose& Out) const
{
	const ACharacter* Person = GetPerson();
	Out.Center = GetOwner()->GetActorLocation();
	const USkeletalMeshComponent* Mesh = Person ? Person->GetMesh() : nullptr;
	const TArray<FName>& Bones = BCJointBones(Mesh);
	if (Bones.Num() == BCJoint::Count)
	{
		for (int32 Joint = 0; Joint < BCJoint::Count; ++Joint)
		{
			Out.Joints[Joint] = FVector3f(Mesh->GetBoneLocation(Bones[Joint]) - Out.Center);
		}
		const FVector3f Up = (Out.Joints[BCJoint::HeadTop] - Out.Joints[BCJoint::Neck]).GetSafeNormal(UE_SMALL_NUMBER, FVector3f(0.f, 0.f, 1.f));
		Out.Joints[BCJoint::HeadTop] += Up * 12.f;
		// A skeleton that has not been posed yet sits in one spot.
		if ((Out.Joints[BCJoint::HeadTop] - Out.Joints[BCJoint::FootL]).SizeSquared() > 900.f)
		{
			return;
		}
	}
	const float Half = Person && Person->GetCapsuleComponent() ? Person->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const FRotationMatrix Turn(FRotator(0.f, GetOwner()->GetActorRotation().Yaw, 0.f));
	const FVector Forward = Turn.GetScaledAxis(EAxis::X);
	const FVector Right = Turn.GetScaledAxis(EAxis::Y);
	const auto At = [&](BCJoint::Type Joint, float Height, float Side, float Ahead)
	{
		Out.Joints[Joint] = FVector3f(FVector(0.0, 0.0, (Height * 2.f - 1.f) * Half) + Right * Side + Forward * Ahead);
	};
	At(BCJoint::HeadTop, 0.96f, 0.f, 3.f);
	At(BCJoint::Neck, 0.85f, 0.f, 0.f);
	At(BCJoint::Chest, 0.74f, 0.f, 0.f);
	At(BCJoint::Pelvis, 0.54f, 0.f, 0.f);
	At(BCJoint::ShoulderL, 0.81f, -18.f, 0.f);
	At(BCJoint::ElbowL, 0.64f, -24.f, 4.f);
	At(BCJoint::HandL, 0.55f, -20.f, 20.f);
	At(BCJoint::ShoulderR, 0.81f, 18.f, 0.f);
	At(BCJoint::ElbowR, 0.64f, 24.f, 4.f);
	At(BCJoint::HandR, 0.55f, 20.f, 20.f);
	At(BCJoint::HipL, 0.51f, -9.f, 0.f);
	At(BCJoint::KneeL, 0.28f, -10.f, 3.f);
	At(BCJoint::FootL, 0.04f, -10.f, 0.f);
	At(BCJoint::HipR, 0.51f, 9.f, 0.f);
	At(BCJoint::KneeR, 0.28f, 10.f, 3.f);
	At(BCJoint::FootR, 0.04f, 10.f, 0.f);
}

float UBCCombatComponent::GetHealth() const
{
	const UAbilitySystemComponent* System = GetAbilities();
	const UBCAttributeSet* Set = System ? System->GetSet<UBCAttributeSet>() : nullptr;
	return Set ? Set->GetHealth() : 100.f;
}

float UBCCombatComponent::GetMaxHealth() const
{
	const UAbilitySystemComponent* System = GetAbilities();
	const UBCAttributeSet* Set = System ? System->GetSet<UBCAttributeSet>() : nullptr;
	return Set ? Set->GetMaxHealth() : 100.f;
}

float UBCCombatComponent::GetWoundLevel() const
{
	return FMath::Clamp(1.f - GetHealth() / FMath::Max(1.f, GetMaxHealth()), 0.f, 1.f);
}

float UBCCombatComponent::GetMoveScale() const
{
	float Scale = HasBit(BCStateBit::LegWound) ? 0.68f : 1.f;
	if (HasBit(BCStateBit::Gassed))
	{
		Scale *= 0.75f;
	}
	if (HasBit(BCStateBit::Staggered))
	{
		Scale *= 0.35f;
	}
	if (GrapplePartner && !bIsHeld)
	{
		Scale *= 0.5f;
	}
	return Scale;
}

// ---------------------------------------------------------------- weapons carried

FBCWeaponDef UBCCombatComponent::Tuned(uint8 Weapon) const
{
	const int32 Slot = FindSlot(Weapon);
	static const FName Magazine(TEXT("magazine"));
	return FBCWeapons::Tuned(Weapon, Slot != INDEX_NONE ? Slots[Slot].Mods : 0, CastMod(Magazine));
}

int32 UBCCombatComponent::FindSlot(uint8 Weapon) const
{
	return Slots.IndexOfByPredicate([Weapon](const FBCWeaponSlot& Slot) { return Slot.Weapon == Weapon; });
}

void UBCCombatComponent::MarkSlots()
{
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, Slots, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, Reserve, this);
}

uint8 UBCCombatComponent::EquippedIndex() const
{
	if (PredictedEquip != INDEX_NONE && Now() < PredictedEquipUntil)
	{
		return static_cast<uint8>(PredictedEquip);
	}
	return Equipped;
}

FName UBCCombatComponent::GetEquipped() const
{
	return FBCWeapons::Get(EquippedIndex()).Id;
}

float UBCCombatComponent::GetAimZoom() const
{
	return GetWeapon().AimZoom;
}

int32 UBCCombatComponent::GetClip() const
{
	const uint8 Weapon = EquippedIndex();
	const int32 Slot = FindSlot(Weapon);
	if (Slot == INDEX_NONE || FBCWeapons::Get(Weapon).IsMelee())
	{
		return 0;
	}
	int32 Clip = Slots[Slot].Clip;
	for (const FPendingShot& Shot : Pending)
	{
		// Shots the server has not answered yet are already gone from the gun in our hands.
		if (Shot.Weapon == Weapon && static_cast<int16>(Shot.Id - AckedShot) > 0)
		{
			--Clip;
		}
	}
	return FMath::Max(0, Clip);
}

int32 UBCCombatComponent::GetReserve() const
{
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	if (!Weapon.IsGun())
	{
		return 0;
	}
	if (HasEndlessAmmo())
	{
		return 999;
	}
	const int32 Index = static_cast<int32>(Weapon.Ammo);
	return Reserve.IsValidIndex(Index) ? Reserve[Index] : 0;
}

void UBCCombatComponent::GetLoadout(TArray<FBCLoadoutEntry>& Out) const
{
	Out.Reset();
	for (const FBCWeaponSlot& Slot : Slots)
	{
		const FBCWeaponDef& Weapon = FBCWeapons::Get(Slot.Weapon);
		if (Slot.Weapon == FBCWeapons::Fists)
		{
			continue;
		}
		FBCLoadoutEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Weapon = Weapon.Id;
		Entry.Clip = Slot.Clip;
		Entry.Mods = Slot.Mods;
		Entry.Reserve = Weapon.IsGun() && Reserve.IsValidIndex(static_cast<int32>(Weapon.Ammo)) ? Reserve[static_cast<int32>(Weapon.Ammo)] : 0;
	}
}

void UBCCombatComponent::SetLoadout(const TArray<FBCLoadoutEntry>& Entries, FName NewEquipped)
{
	if (!IsServer())
	{
		return;
	}
	Slots.Reset();
	Slots.AddDefaulted();
	Reserve.Init(0, static_cast<int32>(EBCAmmo::Count));
	for (const FBCLoadoutEntry& Entry : Entries)
	{
		const int32 Index = FBCWeapons::Find(Entry.Weapon);
		if (Index == INDEX_NONE || Index == FBCWeapons::Fists || FindSlot(static_cast<uint8>(Index)) != INDEX_NONE)
		{
			continue;
		}
		FBCWeaponSlot& Slot = Slots.AddDefaulted_GetRef();
		Slot.Weapon = static_cast<uint8>(Index);
		Slot.Mods = static_cast<uint8>(Entry.Mods);
		const FBCWeaponDef Weapon = Tuned(Slot.Weapon);
		Slot.Clip = FMath::Clamp(Entry.Clip, 0, Weapon.Clip);
		if (Weapon.IsGun())
		{
			// The same calibre may be listed by several guns: it is one pocket, not two.
			int32& Loose = Reserve[static_cast<int32>(Weapon.Ammo)];
			Loose = FMath::Clamp(FMath::Max(Loose, Entry.Reserve), 0, Weapon.MaxReserve);
		}
	}
	MarkSlots();
	const int32 Want = FBCWeapons::Find(NewEquipped);
	EquipNow(Want != INDEX_NONE && FindSlot(static_cast<uint8>(Want)) != INDEX_NONE ? static_cast<uint8>(Want) : FBCWeapons::Fists);
}

void UBCCombatComponent::GiveWeapon(FName WeaponId, int32 Rounds, bool bEquip)
{
	const int32 Index = FBCWeapons::Find(WeaponId);
	if (!IsServer() || Index == INDEX_NONE)
	{
		return;
	}
	const uint8 Weapon = static_cast<uint8>(Index);
	if (Weapon != FBCWeapons::Fists)
	{
		const FBCWeaponDef& Def = FBCWeapons::Get(Weapon);
		int32 Slot = FindSlot(Weapon);
		const bool bNew = Slot == INDEX_NONE;
		if (bNew)
		{
			FBCWeaponSlot Made;
			Made.Weapon = Weapon;
			Slot = Slots.Add(Made);
		}
		if (Def.IsThrown())
		{
			Slots[Slot].Clip = FMath::Clamp(Slots[Slot].Clip + FMath::Max(1, Rounds), 0, Def.Clip);
		}
		else if (Def.IsGun())
		{
			int32 Left = FMath::Max(0, Rounds);
			if (bNew)
			{
				const int32 Load = FMath::Min(Left, Tuned(Weapon).Clip);
				Slots[Slot].Clip = HasEndlessAmmo() ? Tuned(Weapon).Clip : Load;
				Left -= Load;
			}
			int32& Loose = Reserve[static_cast<int32>(Def.Ammo)];
			Loose = FMath::Clamp(Loose + Left, 0, Def.MaxReserve);
		}
		MarkSlots();
	}
	if (bEquip)
	{
		EquipNow(Weapon);
	}
	else
	{
		EquipNow(Equipped);
	}
}

void UBCCombatComponent::GiveAmmo(FName WeaponId, int32 Rounds)
{
	const int32 Index = FBCWeapons::Find(WeaponId);
	if (!IsServer() || Index == INDEX_NONE)
	{
		return;
	}
	const FBCWeaponDef& Weapon = FBCWeapons::Get(static_cast<uint8>(Index));
	if (Weapon.IsThrown())
	{
		GiveWeapon(WeaponId, Rounds, false);
	}
	else if (Weapon.IsGun())
	{
		int32& Loose = Reserve[static_cast<int32>(Weapon.Ammo)];
		Loose = FMath::Clamp(Loose + Rounds, 0, Weapon.MaxReserve);
		MarkSlots();
	}
}

bool UBCCombatComponent::TakeWeapon(FName WeaponId)
{
	const int32 Index = FBCWeapons::Find(WeaponId);
	if (!IsServer() || Index == INDEX_NONE || Index == FBCWeapons::Fists)
	{
		return false;
	}
	const int32 Slot = FindSlot(static_cast<uint8>(Index));
	if (Slot == INDEX_NONE)
	{
		return false;
	}
	Slots.RemoveAt(Slot);
	MarkSlots();
	if (Equipped == static_cast<uint8>(Index))
	{
		EquipBest();
	}
	else
	{
		EquipNow(Equipped);
	}
	return true;
}

void UBCCombatComponent::EquipBest()
{
	uint8 Best = FBCWeapons::Fists;
	for (const FBCWeaponSlot& Slot : Slots)
	{
		const FBCWeaponDef& Weapon = FBCWeapons::Get(Slot.Weapon);
		const bool bLoaded = Weapon.IsGun() && (Slot.Clip > 0 || HasEndlessAmmo() || Reserve[static_cast<int32>(Weapon.Ammo)] > 0);
		if (bLoaded || (Weapon.IsMelee() && FBCWeapons::Get(Best).IsMelee()))
		{
			Best = FMath::Max(Best, Slot.Weapon);
		}
	}
	EquipNow(Best);
}

void UBCCombatComponent::EquipNow(uint8 Weapon)
{
	if (FindSlot(Weapon) == INDEX_NONE)
	{
		Weapon = FBCWeapons::Fists;
	}
	if (Weapon != Equipped)
	{
		CancelReload();
		if (GrapplePartner && !bIsHeld && FBCWeapons::Get(Weapon).Hands > 1)
		{
			ReleaseGrapple(true);
		}
		Equipped = Weapon;
		EquipReady = Now() + 0.35;
		Bloom = 0.f;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, Equipped, this);
		SetAction(EBCCombatAction::Equip, 0.35f, 0, true);
	}
	uint8 Back = 0;
	for (const FBCWeaponSlot& Slot : Slots)
	{
		if (Slot.Weapon != Equipped && FBCWeapons::Get(Slot.Weapon).bLong)
		{
			Back = FMath::Max(Back, Slot.Weapon);
		}
	}
	if (Back != Stowed)
	{
		Stowed = Back;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, Stowed, this);
	}
}

void UBCCombatComponent::SelectWeapon(FName WeaponId)
{
	const int32 Index = FBCWeapons::Find(WeaponId);
	if (Index == INDEX_NONE || !IsLocal() || !CanAct() || FindSlot(static_cast<uint8>(Index)) == INDEX_NONE)
	{
		return;
	}
	const uint8 Weapon = static_cast<uint8>(Index);
	// Another gun is drawn below, and that is what is seen and heard.
	Holster(false, Weapon != EquippedIndex());
	if (Weapon == EquippedIndex())
	{
		return;
	}
	SetTrigger(false);
	if (IsServer())
	{
		EquipNow(Weapon);
		return;
	}
	CancelReload();
	PredictedEquip = Weapon;
	PredictedEquipUntil = Now() + 1.0;
	EquipReady = Now() + 0.35;
	Bloom = 0.f;
	ActionEvent.Broadcast(EBCCombatAction::Equip, WeaponId, 0.35f, 0);
	ServerEquip(Weapon);
}

void UBCCombatComponent::ServerEquip_Implementation(uint8 Weapon)
{
	if (CanAct() && FindSlot(Weapon) != INDEX_NONE)
	{
		EquipNow(Weapon);
	}
}

void UBCCombatComponent::CycleWeapon(int32 Direction)
{
	if (!IsLocal() || Slots.Num() < 2 || Direction == 0)
	{
		return;
	}
	TArray<uint8> Order;
	for (const FBCWeaponSlot& Slot : Slots)
	{
		Order.Add(Slot.Weapon);
	}
	Order.Sort();
	const int32 At = FMath::Max(0, Order.Find(EquippedIndex()));
	const int32 Next = (At + (Direction > 0 ? 1 : -1) + Order.Num()) % Order.Num();
	SelectWeapon(FBCWeapons::Get(Order[Next]).Id);
}

void UBCCombatComponent::OnRep_Equipped()
{
	if (PredictedEquip == Equipped)
	{
		PredictedEquip = INDEX_NONE;
	}
	Reload.bActive = Reload.bActive && Reload.Weapon == EquippedIndex();
}

void UBCCombatComponent::Holster(bool bOn, bool bQuiet)
{
	if (bOn == HasBit(BCStateBit::Holstered))
	{
		return;
	}
	SetInputBit(BCStateBit::Holstered, bOn);
	if (!bOn)
	{
		EquipReady = FMath::Max(EquipReady, Now() + 0.35);
	}
	if (!bQuiet && !FBCWeapons::Get(EquippedIndex()).IsMelee() && Condition != EBCCondition::Dead)
	{
		// Drawing and putting away is seen in the arm and heard, at once and by everybody.
		SetAction(EBCCombatAction::Equip, 0.35f, bOn ? 1 : 0, true);
	}
	if (!IsServer())
	{
		ServerSetHolstered(bOn);
		return;
	}
	if (!bOn && !FBCWeapons::Get(Equipped).IsMelee())
	{
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_Drawn, GetOwner(), nullptr, GetOwner()->GetActorLocation(), GetEquipped(), 0.f);
	}
}

void UBCCombatComponent::SetHolstered(bool bHolstered)
{
	if (!IsLocal() && !IsServer())
	{
		return;
	}
	if (bHolstered)
	{
		SetTrigger(false);
		SetAiming(false);
	}
	Holster(bHolstered);
	if (IsServer() && !IsLocal())
	{
		// The owner keeps their own copy, so tell them.
		ClientSetHolstered(bHolstered);
	}
}

void UBCCombatComponent::ServerSetHolstered_Implementation(bool bOn)
{
	Holster(bOn);
}

void UBCCombatComponent::ClientSetHolstered_Implementation(bool bOn)
{
	SetTrigger(false);
	SetInputBit(BCStateBit::Holstered, bOn);
}

void UBCCombatComponent::ClientTakeOver_Implementation(bool bOn, uint16 LastShotId)
{
	ClientSetHolstered_Implementation(bOn);
	if (static_cast<int16>(NextShotId - LastShotId) < 0)
	{
		NextShotId = LastShotId;
	}
}

void UBCCombatComponent::RequestDropWeapon()
{
	if (!IsLocal())
	{
		return;
	}
	if (IsServer())
	{
		DropEquipped();
	}
	else
	{
		ServerDrop();
	}
}

void UBCCombatComponent::ServerDrop_Implementation()
{
	if (Condition == EBCCondition::Able)
	{
		DropEquipped();
	}
}

void UBCCombatComponent::DropEquipped()
{
	const int32 Slot = FindSlot(Equipped);
	if (!IsServer() || Equipped == FBCWeapons::Fists || Slot == INDEX_NONE)
	{
		return;
	}
	const FBCWeaponDef& Weapon = FBCWeapons::Get(Equipped);
	int32 Loose = 0;
	if (Weapon.IsGun())
	{
		// Anonymous gunmen leave a pocketful, players take theirs along.
		Loose = HasEndlessAmmo() ? FMath::RandRange(Weapon.Clip / 2, Weapon.Clip) : 0;
	}
	ABCWeaponPickup* Left = ABCWeaponPickup::Drop(GetWorld(), Equipped, Slots[Slot].Mods, Slots[Slot].Clip, Loose, GetFeet() + GetOwner()->GetActorForwardVector() * 55.f + FVector(0.0, 0.0, 40.0), GetOwner()->GetActorRotation().Yaw);
	if (Left && IsPlayerSide())
	{
		Left->MarkLeftBehind(GetOwner());
	}
	Slots.RemoveAt(Slot);
	MarkSlots();
	if (Condition == EBCCondition::Able && IsPlayerSide())
	{
		EquipBest();
	}
	else
	{
		EquipNow(FBCWeapons::Fists);
	}
}

void UBCCombatComponent::RequestPickUpWeapon()
{
	if (!IsLocal())
	{
		return;
	}
	if (IsServer())
	{
		ServerPickUp_Implementation();
	}
	else
	{
		ServerPickUp();
	}
}

void UBCCombatComponent::ServerPickUp_Implementation()
{
	if (CanAct())
	{
		ABCWeaponPickup::TakeNearest(this);
	}
}

bool UBCCombatComponent::PickUp(uint8 Weapon, uint8 Mods, int32 Clip, int32 Loose, bool bOnlyAmmo)
{
	const FBCWeaponDef& Def = FBCWeapons::Get(Weapon);
	const int32 Slot = FindSlot(Weapon);
	if (Slot != INDEX_NONE)
	{
		if (Def.IsMelee())
		{
			return false;
		}
		const int32 Before = Def.IsGun() ? Reserve[static_cast<int32>(Def.Ammo)] : Slots[Slot].Clip;
		GiveAmmo(Def.Id, Clip + Loose);
		Slots[FindSlot(Weapon)].Mods |= Mods;
		MarkSlots();
		return (Def.IsGun() ? Reserve[static_cast<int32>(Def.Ammo)] : Slots[FindSlot(Weapon)].Clip) > Before;
	}
	if (bOnlyAmmo)
	{
		return false;
	}
	FBCWeaponSlot Made;
	Made.Weapon = Weapon;
	Made.Mods = Mods;
	Made.Clip = Clip;
	Slots.Add(Made);
	if (Def.IsGun())
	{
		int32& Pocket = Reserve[static_cast<int32>(Def.Ammo)];
		Pocket = FMath::Clamp(Pocket + Loose, 0, Def.MaxReserve);
	}
	MarkSlots();
	// Into the hand only when it is empty. Else it is in the wheel, and nobody finds another gun in the hand in the middle of a fight.
	EquipNow(Equipped == FBCWeapons::Fists ? Weapon : Equipped);
	return true;
}

// ---------------------------------------------------------------- input and stances

void UBCCombatComponent::SetInputBit(uint16 Bit, bool bOn)
{
	const uint16 New = bOn ? (InputBits | Bit) : (InputBits & ~Bit);
	if (New == InputBits)
	{
		return;
	}
	if (Bit == BCStateBit::Blocking && bOn)
	{
		BlockStart = Now();
		SetAction(EBCCombatAction::Block, 0.3f, 0, true);
	}
	InputBits = New;
	if (IsServer())
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, InputBits, this);
	}
}

void UBCCombatComponent::SetTrigger(bool bHeld)
{
	if (!IsLocal())
	{
		return;
	}
	UAbilitySystemComponent* System = GetAbilities();
	if (!bHeld)
	{
		UBCAbilitySystemComponent::StopAbility(System, UBCAbility_Fire::StaticClass());
		UBCAbilitySystemComponent::StopAbility(System, UBCAbility_Throw::StaticClass());
		return;
	}
	if (!CanAct())
	{
		return;
	}
	const FBCWeaponDef& Weapon = FBCWeapons::Get(EquippedIndex());
	if (Weapon.IsMelee())
	{
		Holster(false);
		RequestMelee(false);
		return;
	}
	if (IsHolstered())
	{
		// A click only draws the gun, however long it is held: nobody fires by accident in a shop. The next one fires.
		Holster(false);
		return;
	}
	UBCAbilitySystemComponent::StartAbility(System, Weapon.IsThrown() ? TSubclassOf<UGameplayAbility>(UBCAbility_Throw::StaticClass()) : TSubclassOf<UGameplayAbility>(UBCAbility_Fire::StaticClass()));
}

void UBCCombatComponent::SetAiming(bool bHeld)
{
	if (!IsLocal())
	{
		return;
	}
	if (bHeld && CanAct())
	{
		Holster(false);
		UBCAbilitySystemComponent::StartAbility(GetAbilities(), UBCAbility_Aim::StaticClass());
	}
	else
	{
		UBCAbilitySystemComponent::StopAbility(GetAbilities(), UBCAbility_Aim::StaticClass());
	}
}

void UBCCombatComponent::SetBlocking(bool bHeld)
{
	if (!IsLocal())
	{
		return;
	}
	if (bHeld && CanAct())
	{
		UBCAbilitySystemComponent::StartAbility(GetAbilities(), UBCAbility_Block::StaticClass());
	}
	else
	{
		UBCAbilitySystemComponent::StopAbility(GetAbilities(), UBCAbility_Block::StaticClass());
	}
}

void UBCCombatComponent::SetBlindFire(bool bHeld)
{
	if (!IsLocal() || bHeld == HasBit(BCStateBit::Blind))
	{
		return;
	}
	SetInputBit(BCStateBit::Blind, bHeld);
	if (!IsServer())
	{
		ServerSetBlind(bHeld);
	}
}

void UBCCombatComponent::ServerSetBlind_Implementation(bool bOn)
{
	SetInputBit(BCStateBit::Blind, bOn);
}

void UBCCombatComponent::RequestReload()
{
	if (!IsLocal() || !CanAct() || Reload.bActive)
	{
		return;
	}
	const FBCWeaponDef Weapon = Tuned(EquippedIndex());
	if (GetOwningPlayer() && Weapon.IsGun() && (GetClip() >= Weapon.Clip || GetReserve() <= 0) && !HasEndlessAmmo())
	{
		// A key that can do nothing says why. The empty gun has its own words beside the number, and a full one is seen there.
		if (GetClip() <= 0)
		{
			ActionEvent.Broadcast(EBCCombatAction::DryFire, Weapon.Id, 0.2f, 0);
			UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_CombatFX_Action, GetOwner(), nullptr, GetOwner()->GetActorLocation(), Weapon.Id, static_cast<float>(EBCCombatAction::DryFire));
		}
		else if (UBCUIServiceBase* UI = GetClip() >= Weapon.Clip ? nullptr : UBCUIServiceBase::Get(GetOwningPlayer()))
		{
			UI->ShowToast(TEXT("No more ammunition for this gun"), EBCUITone::Plain, NAME_None, TEXT("reload"));
		}
		return;
	}
	Holster(false);
	UBCAbilitySystemComponent::StartAbility(GetAbilities(), UBCAbility_Reload::StaticClass());
}

void UBCCombatComponent::RequestMelee(bool bHeavy)
{
	if (IsLocal() && CanAct() && Now() >= NextSwing)
	{
		UBCAbilitySystemComponent::StartAbility(GetAbilities(), bHeavy ? TSubclassOf<UGameplayAbility>(UBCAbility_HeavyMelee::StaticClass()) : TSubclassOf<UGameplayAbility>(UBCAbility_Melee::StaticClass()));
	}
}

void UBCCombatComponent::RequestGrapple()
{
	if (IsLocal() && CanAct())
	{
		UBCAbilitySystemComponent::StartAbility(GetAbilities(), UBCAbility_Grapple::StaticClass());
	}
}

void UBCCombatComponent::RequestSurrender(bool bHandsUp)
{
	if (!IsLocal())
	{
		return;
	}
	if (IsServer())
	{
		ServerSurrender_Implementation(bHandsUp);
	}
	else
	{
		ServerSurrender(bHandsUp);
	}
}

void UBCCombatComponent::ServerSurrender_Implementation(bool bHandsUp)
{
	if (bHandsUp)
	{
		Surrender(nullptr);
	}
	else
	{
		EndSurrender();
	}
}

// ---------------------------------------------------------------- actions and conditions

void UBCCombatComponent::SetAction(EBCCombatAction Action, float Duration, uint8 Variant, bool bOwnerKnows)
{
	const uint8 Weapon = EquippedIndex();
	if (Action == EBCCombatAction::Reload)
	{
		ReloadSince = Now();
		ReloadLength = Duration;
	}
	ActionEvent.Broadcast(Action, FBCWeapons::Get(Weapon).Id, Duration, Variant);
	if (GetNetMode() != NM_DedicatedServer)
	{
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_CombatFX_Action, GetOwner(), nullptr, GetOwner()->GetActorLocation(), FBCWeapons::Get(Weapon).Id, static_cast<float>(Action));
	}
	if (!IsServer())
	{
		return;
	}
	++ActionState.Counter;
	ActionState.Action = Action;
	ActionState.Weapon = Weapon;
	ActionState.Variant = Variant;
	ActionState.Duration = Duration;
	ActionState.StartTime = static_cast<float>(ServerNow());
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, ActionState, this);
	if (!bOwnerKnows && !IsLocal())
	{
		ClientAction(Action, Duration, Variant);
	}
}

void UBCCombatComponent::ClientAction_Implementation(EBCCombatAction Action, float Duration, uint8 Variant)
{
	SetAction(Action, Duration, Variant, true);
	if (Action == EBCCombatAction::Stagger)
	{
		SetTrigger(false);
	}
}

void UBCCombatComponent::OnRep_Action()
{
	if (ActionState.Counter == ActionSeen)
	{
		return;
	}
	ActionSeen = ActionState.Counter;
	// What ended before this machine heard of it is not replayed.
	if (ServerNow() - ActionState.StartTime < ActionState.Duration + 0.25)
	{
		const FName Weapon = FBCWeapons::Get(ActionState.Weapon).Id;
		if (ActionState.Action == EBCCombatAction::Reload)
		{
			// Someone who joins halfway sees the second half.
			ReloadSince = Now() - FMath::Max(0.0, ServerNow() - ActionState.StartTime);
			ReloadLength = ActionState.Duration;
		}
		ActionEvent.Broadcast(ActionState.Action, Weapon, ActionState.Duration, ActionState.Variant);
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_CombatFX_Action, GetOwner(), nullptr, GetOwner()->GetActorLocation(), Weapon, static_cast<float>(ActionState.Action));
	}
}

void UBCCombatComponent::SetWoundBit(uint16 Bit, bool bOn)
{
	const uint16 New = bOn ? (WoundBits | Bit) : (WoundBits & ~Bit);
	if (New != WoundBits)
	{
		WoundBits = New;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, WoundBits, this);
	}
}

void UBCCombatComponent::SetCondition(EBCCondition New, AActor* By)
{
	if (!IsServer() || New == Condition)
	{
		return;
	}
	const EBCCondition Old = Condition;
	Condition = New;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, Condition, this);
	if (New != EBCCondition::Able)
	{
		HitTime = 0.0;
		ReleaseGrapple(false);
		if (UAbilitySystemComponent* System = GetAbilities())
		{
			System->CancelAllAbilities();
		}
		CancelReload();
		if (bIsHeld)
		{
			if (UBCCombatComponent* Holder = GrapplePartner ? GrapplePartner->FindComponentByClass<UBCCombatComponent>() : nullptr)
			{
				Holder->ReleaseGrapple(false);
			}
		}
	}
	const FVector Location = GetOwner()->GetActorLocation();
	const FGameplayTag Tag = New == EBCCondition::Dead ? BCTags::Event_Combat_Death.GetTag() : New == EBCCondition::Down ? BCTags::Event_Combat_Down.GetTag()
		: New == EBCCondition::KnockedOut ? BCTags::Event_Combat_KnockedOut.GetTag() : New == EBCCondition::Surrendered ? BCTags::Event_Combat_Surrendered.GetTag() : BCTags::Event_Combat_Revived.GetTag();
	if (New != EBCCondition::Able || Old != EBCCondition::Surrendered)
	{
		UBCCombatWorldComponent::Raise(GetWorld(), Tag, By, GetOwner(), Location, NAME_None, 0.f);
	}
	GetOwner()->ForceNetUpdate();
	ApplyCondition(By);
}

void UBCCombatComponent::ApplyCondition(AActor* By)
{
	if (UAbilitySystemComponent* System = GetAbilities())
	{
		System->SetLooseGameplayTagCount(BCTags::State_Disabled, Condition == EBCCondition::Able ? 0 : 1);
	}
	if (Condition != EBCCondition::Able)
	{
		bTrigger = false;
		bThrowing = false;
		Reload.bActive = false;
		if (UBCCombatFXSubsystem* FX = IsLocal() && GetOwningPlayer() ? UBCCombatFXSubsystem::Get(this) : nullptr)
		{
			FX->SetArc(TArray<FVector>());
		}
	}
	const EBCCombatAction Action = Condition == EBCCondition::Dead ? EBCCombatAction::Death : Condition == EBCCondition::Down ? EBCCombatAction::Down
		: Condition == EBCCondition::KnockedOut ? EBCCombatAction::KnockedOut : Condition == EBCCondition::Surrendered ? EBCCombatAction::Surrender : EBCCombatAction::Recover;
	ActionEvent.Broadcast(Action, GetEquipped(), 0.f, 0);
	if (GetNetMode() != NM_DedicatedServer && Now() - Born > 1.0)
	{
		// Heard on every machine. What a newcomer finds already lying there made its noise long ago.
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_CombatFX_Action, GetOwner(), nullptr, GetOwner()->GetActorLocation(), GetEquipped(), static_cast<float>(Action));
	}
	ConditionEvent.Broadcast(Condition, By);
}

void UBCCombatComponent::OnRep_Condition()
{
	ApplyCondition(nullptr);
}

void UBCCombatComponent::Revive(float NewHealth)
{
	if (!IsServer() || Condition == EBCCondition::Able)
	{
		return;
	}
	if (UAbilitySystemComponent* System = GetAbilities())
	{
		System->SetNumericAttributeBase(UBCAttributeSet::GetHealthAttribute(), FMath::Clamp(NewHealth, 1.f, GetMaxHealth()));
	}
	BurnUntil = 0.0;
	GassedUntil = 0.0;
	Suppression = 0.f;
	SetWoundBit(0xFFFF, false);
	LegUntil = ArmUntil = StaggerUntil = 0.0;
	SetCondition(EBCCondition::Able, nullptr);
}

namespace
{
	FString NameForLog(const AActor* Who)
	{
		const IBCAIPerson* Mind = Cast<IBCAIPerson>(Who);
		return Mind && !Mind->GetPersonName().IsEmpty() ? FString::Printf(TEXT("%s (%s)"), *Mind->GetPersonName(), *Who->GetName()) : GetNameSafe(Who);
	}

	/** One line for every end of a person, so that a failed job can be explained from the log. */
	void LogEnd(const TCHAR* What, const AActor* Who, const AActor* By, const FString& Weapon, float Amount)
	{
		UE_LOG(LogBC, Display, TEXT("Combat: %s %s at %s, by %s with %s (%.0f)"), *NameForLog(Who), What, Who ? *Who->GetActorLocation().ToCompactString() : TEXT("?"), *NameForLog(By), *Weapon, Amount);
	}
}

void UBCCombatComponent::Kill(AActor* By)
{
	if (IsServer() && Condition != EBCCondition::Dead)
	{
		LogEnd(TEXT("is dead"), GetOwner(), By, TEXT("no weapon, by order"), 0.f);
		if (UAbilitySystemComponent* System = GetAbilities())
		{
			System->SetNumericAttributeBase(UBCAttributeSet::GetHealthAttribute(), 0.f);
		}
		if (!IsPlayerSide())
		{
			DropEquipped();
		}
		SetCondition(EBCCondition::Dead, By);
	}
}

bool UBCCombatComponent::HasFriendNear() const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(It->Get());
		const APawn* Person = Player ? Player->GetPlayerCharacter() : nullptr;
		const IBCCombatantInterface* Other = Person && Person != GetOwner() ? IBCCombatantInterface::Get(Person) : nullptr;
		if (Other && Other->GetCondition() == EBCCondition::Able && FVector::DistSquared(Person->GetActorLocation(), GetOwner()->GetActorLocation()) < FMath::Square(6000.0))
		{
			return true;
		}
	}
	return false;
}

void UBCCombatComponent::KnockOut(float Seconds, AActor* By)
{
	if (!IsServer() || Condition == EBCCondition::Dead || Condition == EBCCondition::Down)
	{
		return;
	}
	KnockedUntil = Now() + Seconds;
	if (!IsPlayerSide())
	{
		DropEquipped();
	}
	SetCondition(EBCCondition::KnockedOut, By);
}

void UBCCombatComponent::Surrender(AActor* To)
{
	if (IsServer() && Condition == EBCCondition::Able)
	{
		if (!IsPlayerSide())
		{
			DropEquipped();
		}
		Holster(true);
		if (!IsLocal())
		{
			ClientSetHolstered(true);
		}
		SetCondition(EBCCondition::Surrendered, To);
	}
}

void UBCCombatComponent::EndSurrender()
{
	if (Condition == EBCCondition::Surrendered)
	{
		SetCondition(EBCCondition::Able, nullptr);
	}
}

// ---------------------------------------------------------------- wounds

void UBCCombatComponent::ApplyHealth(bool bHeal, float Amount)
{
	UAbilitySystemComponent* System = GetAbilities();
	if (!System || Amount <= 0.f)
	{
		return;
	}
	const TSubclassOf<UGameplayEffect> Effect = bHeal ? TSubclassOf<UGameplayEffect>(UBCEffect_Heal::StaticClass()) : TSubclassOf<UGameplayEffect>(UBCEffect_Damage::StaticClass());
	const FGameplayEffectSpecHandle Spec = System->MakeOutgoingSpec(Effect, 1.f, System->MakeEffectContext());
	if (Spec.Data.IsValid())
	{
		Spec.Data->SetSetByCallerMagnitude(BCTags::Data_Amount.GetTag(), Amount);
		System->ApplyGameplayEffectSpecToSelf(*Spec.Data.Get());
	}
}

void UBCCombatComponent::Heal(float Amount)
{
	if (IsServer() && Condition != EBCCondition::Dead && Condition != EBCCondition::Down)
	{
		ApplyHealth(true, Amount);
	}
}

void UBCCombatComponent::RestoreHealth(float Health)
{
	if (IsServer() && Condition != EBCCondition::Dead && Condition != EBCCondition::Down)
	{
		const float Change = FMath::Clamp(Health, 1.f, GetMaxHealth()) - GetHealth();
		ApplyHealth(Change > 0.f, FMath::Abs(Change));
	}
}

void UBCCombatComponent::SetMaxHealth(float NewMax, bool bRefill)
{
	UAbilitySystemComponent* System = GetAbilities();
	if (!IsServer() || !System)
	{
		return;
	}
	System->SetNumericAttributeBase(UBCAttributeSet::GetMaxHealthAttribute(), FMath::Max(1.f, NewMax));
	if (bRefill || GetHealth() > NewMax)
	{
		System->SetNumericAttributeBase(UBCAttributeSet::GetHealthAttribute(), FMath::Max(1.f, NewMax));
	}
}

void UBCCombatComponent::SetArmor(float Share)
{
	UAbilitySystemComponent* System = GetAbilities();
	if (IsServer() && System)
	{
		System->SetNumericAttributeBase(UBCAttributeSet::GetArmorAttribute(), FMath::Clamp(Share, 0.f, 0.85f));
	}
}

void UBCCombatComponent::OnOwnerDamaged(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	// Damage from code that only knows the engine's own system: falls, cars, trains.
	FBCDamageInfo Info;
	Info.Amount = Damage;
	Info.Instigator = InstigatedBy && InstigatedBy->GetPawn() ? static_cast<AActor*>(InstigatedBy->GetPawn()) : DamageCauser;
	const APawn* Causer = Cast<APawn>(DamageCauser);
	Info.Kind = Causer && !Causer->IsA<ACharacter>() ? EBCDamageKind::Vehicle : EBCDamageKind::Fall;
	Info.Weapon = Info.Kind == EBCDamageKind::Vehicle ? FName(TEXT("vehicle")) : FName(TEXT("fall"));
	Info.Location = GetOwner()->GetActorLocation();
	if (DamageCauser && DamageCauser != GetOwner())
	{
		Info.Direction = (Info.Location - DamageCauser->GetActorLocation()).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	}
	ReceiveDamage(Info);
}

void UBCCombatComponent::SetDamageTakenScale(FName Source, float Scale)
{
	if (Scale == 1.f)
	{
		DamageScales.Remove(Source);
	}
	else
	{
		DamageScales.Add(Source, FMath::Max(0.f, Scale));
	}
	DamageTakenScale = 1.f;
	for (const TPair<FName, float>& Pair : DamageScales)
	{
		DamageTakenScale = FMath::Min(DamageTakenScale, Pair.Value);
	}
}

void UBCCombatComponent::TellWound(const FBCDamageInfo& Info)
{
	++WoundEcho.Counter;
	WoundEcho.At = Info.Location - GetOwner()->GetActorLocation();
	WoundEcho.Way = Info.Direction.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	WoundEcho.By = Info.Instigator;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, WoundEcho, this);
	// The dead are sent only twice a second.
	GetOwner()->ForceNetUpdate();
}

void UBCCombatComponent::OnRep_Wound()
{
	const bool bNew = WoundEcho.Counter != WoundSeen;
	WoundSeen = WoundEcho.Counter;
	const APawn* Shooter = Cast<APawn>(WoundEcho.By);
	// The first value a newcomer receives is history. Whoever fired has seen it already.
	if (!bNew || Now() - Born < 1.0 || !GetOwner() || (Shooter && Shooter->IsLocallyControlled()))
	{
		return;
	}
	if (UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this))
	{
		FX->Blood(GetOwner()->GetActorLocation() + FVector(WoundEcho.At), FVector(WoundEcho.Way), 1.f);
	}
}

void UBCCombatComponent::TickPutAway()
{
	const APlayerController* Player = GetOwningPlayer();
	if (!Player)
	{
		return;
	}
	constexpr double PutAwaySeconds = 20.0;
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	// Whoever fills sacks at the safe still holds up the bank.
	const IBCEconomyInterface* Tills = IBCEconomyInterface::Get(this);
	const bool bRobs = Tills && Tills->GetRobberies().ContainsByPredicate([Player](const FBCRobberyView& One)
	{
		return One.Phase == EBCRobberyPhase::Inside && One.Crew.ContainsByPredicate([Player](const FBCHeistMember& Member) { return Member.Player == Player->PlayerState; });
	});
	const bool bNeeded = bRobs || IsHolstered() || Condition != EBCCondition::Able || !FBCWeapons::Get(EquippedIndex()).IsGun() || bTrigger || HasBit(BCStateBit::Aiming) || IsReloading() || GrapplePartner || GetVehicle()
		|| GetSuppression() > 0.f || Now() - LastShot < 1.0 || GetSight() == EBCSight::Person || (Law && Player->PlayerState && Law->GetHeat(Player->PlayerState) > 0.05f);
	if (bNeeded)
	{
		UnusedSince = Now();
	}
	else if (Now() - UnusedSince > PutAwaySeconds)
	{
		SetHolstered(true);
	}
}

float UBCCombatComponent::ReceiveDamage(const FBCDamageInfo& Info)
{
	if (!IsServer() || Condition == EBCCondition::Dead || Condition == EBCCondition::Down || Info.Amount <= 0.f || !GetOwner())
	{
		return 0.f;
	}
	const bool bPlayer = IsPlayerSide();
	if (const IBCCharacterInterface* Held = bPlayer ? Cast<IBCCharacterInterface>(GetOwner()) : nullptr; Held && Held->IsHeldForGround())
	{
		// Behind the picture, until the town around them is there (BCWholeWorld.h): they can neither see it nor get away.
		return 0.f;
	}
	const bool bBullet = Info.Kind == EBCDamageKind::Bullet || Info.Kind == EBCDamageKind::Pellet;
	const bool bBlow = Info.Kind == EBCDamageKind::Blade || Info.Kind == EBCDamageKind::Blunt;
	UBCCombatComponent* Attacker = Info.Instigator ? Info.Instigator->FindComponentByClass<UBCCombatComponent>() : nullptr;
	static const FName DamageTaken(TEXT("damageTaken"));
	float Amount = Info.Amount * DamageTakenScale * CastMod(DamageTaken);

	if (Attacker && Attacker != this && bPlayer && Attacker->IsPlayerSide())
	{
		const UBCCombatWorldComponent* World = UBCCombatWorldComponent::Find(GetWorld());
		// Friends can shoot each other. A partner played by the computer cannot hurt anybody of the crew by accident.
		if (!World || !World->IsFriendlyFire() || !Attacker->GetOwningPlayer())
		{
			// Their dynamite still commands respect.
			Amount *= Info.Kind == EBCDamageKind::Explosion ? 0.35f : 0.f;
		}
		else if (bBullet)
		{
			// A stray bullet out of nowhere stings and is spoken of. Whoever goes on shooting means it.
			const double Time = Now();
			if (Time - FriendShotLast > 10.0)
			{
				FriendShotFirst = Time;
				if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
				{
					Things->Notify(Cast<APawn>(Info.Instigator), FText::FromString(TEXT("Careful! You hit your friend.")), true);
					Things->Notify(Cast<APawn>(GetOwner()), FText::FromString(TEXT("One of your friends hit you.")), true);
				}
			}
			FriendShotLast = Time;
			Amount *= Time - FriendShotFirst < 0.8 ? 0.3f : 1.f;
		}
	}
	if (bPlayer)
	{
		// Six outlaws against a town: they take what a film hero takes.
		Amount *= bBullet ? (Info.Kind == EBCDamageKind::Pellet ? 0.42f : 0.36f) : Info.Kind == EBCDamageKind::Explosion ? 0.55f : 1.f;
	}
	if (bPlayer && bBullet)
	{
		// Standing beside a wanted friend is no crime: an officer's stray bullet stings, and rarely more.
		const IBCAIPerson* Shooter = Cast<IBCAIPerson>(Info.Instigator);
		const bool bLaw = Shooter && Shooter->GetEnemyActor() != GetOwner() && (Shooter->GetFaction() == EBCAIFaction::Police || Shooter->GetFaction() == EBCAIFaction::Ranger);
		const IBCLawInterface* Law = bLaw ? IBCLawInterface::Get(this) : nullptr;
		if (Law && !Law->IsWanted(GetOwner()))
		{
			Amount *= 0.2f;
		}
	}
	if (Info.Part == EBCBodyPart::Torso && (bBullet || bBlow))
	{
		const UAbilitySystemComponent* System = GetAbilities();
		const UBCAttributeSet* Set = System ? System->GetSet<UBCAttributeSet>() : nullptr;
		Amount *= Set ? 1.f - Set->GetArmor() : 1.f;
	}
	if (Amount <= 0.01f)
	{
		if (!bPlayer && (bBullet || bBlow) && (Condition == EBCCondition::Able || Condition == EBCCondition::Surrendered))
		{
			// The story protects them, but nobody stands there as if nothing had happened.
			if (bBullet)
			{
				TellWound(Info);
			}
			SetAction(EBCCombatAction::HitReact, 0.35f, FBCHitCode::Make(Info.Part, Info.Direction, *GetOwner()), true);
			if (Attacker && Attacker != this && Attacker->GetOwningPlayer())
			{
				const FVector Wound = bBullet ? Info.Location : FVector::ZeroVector;
				if (Attacker->IsLocal())
				{
					Attacker->ClientHit_Implementation(false, false, false, Wound);
				}
				else
				{
					Attacker->ClientHit(false, false, false, Wound);
				}
			}
		}
		return 0.f;
	}

	HurtAt = Now();
	if (bBullet)
	{
		TellWound(Info);
	}
	const float Before = GetHealth();
	const bool bFinishes = Amount >= Before;
	const bool bHead = Info.Part == EBCBodyPart::Head;
	// The story does not end by somebody else's stray bullet: a guard, or whoever has given up, goes down for a while. A player's own shot kills.
	const IBCAIPerson* Mind = bPlayer ? nullptr : Cast<IBCAIPerson>(GetOwner());
	const EBCAIBehavior Doing = Mind ? Mind->GetBehavior() : EBCAIBehavior::Idle;
	const bool bSpared = bFinishes && Mind && Mind->IsEssential() && !(Attacker && Attacker->GetOwningPlayer())
		&& (Mind->GetFaction() == EBCAIFaction::Guard || Condition == EBCCondition::Surrendered || Doing == EBCAIBehavior::Surrender || Doing == EBCAIBehavior::Held || Doing == EBCAIBehavior::Cower);
	if (bFinishes)
	{
		LogEnd(bPlayer ? TEXT("is down") : bSpared || Info.bNonLethal ? TEXT("is knocked out") : TEXT("is dead"), GetOwner(), Info.Instigator, Info.Weapon.ToString(), Amount);
	}
	if (bFinishes && (Info.bNonLethal || bSpared) && !bPlayer)
	{
		ApplyHealth(false, Before - 1.f);
		KnockOut(FMath::FRandRange(16.f, 30.f), Info.Instigator);
	}
	else
	{
		ApplyHealth(false, FMath::Min(Amount, Before));
		if (bFinishes)
		{
			if (bPlayer && GetOwningPlayer() && BCTestMap::IsTownGame(GetWorld()) && !HasFriendNear())
			{
				// Nobody could come: over at once, without lying there and without a word.
				Kill(Info.Instigator);
			}
			else if (bPlayer)
			{
				SetCondition(EBCCondition::Down, Info.Instigator);
			}
			else
			{
				DropEquipped();
				SetCondition(EBCCondition::Dead, Info.Instigator);
			}
		}
	}
	UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_Damage, Info.Instigator, GetOwner(), Info.Location, Info.Weapon, Amount);

	if (!bFinishes)
	{
		if (Amount > 6.f && Info.Kind == EBCDamageKind::Vehicle && !bPlayer)
		{
			// Whoever a car has thrown does not run off as if nothing had happened.
			LegUntil = Now() + 20.0;
			SetWoundBit(BCStateBit::LegWound, true);
		}
		if (Amount > 6.f && bBullet && !(bPlayer && BCTestMap::IsLeftOut(GetWorld(), TEXT("wounds"))))
		{
			if (Info.Part == EBCBodyPart::Leg)
			{
				LegUntil = Now() + 14.0;
				SetWoundBit(BCStateBit::LegWound, true);
			}
			else if (Info.Part == EBCBodyPart::Arm)
			{
				ArmUntil = Now() + 14.0;
				SetWoundBit(BCStateBit::ArmWound, true);
				if (!bPlayer && FMath::FRand() < 0.4f)
				{
					DropEquipped();
				}
			}
		}
		if ((Amount > 3.f || bBullet || bBlow) && Info.Kind != EBCDamageKind::Fire && Info.Kind != EBCDamageKind::Gas)
		{
			SetAction(EBCCombatAction::HitReact, 0.35f, FBCHitCode::Make(Info.Part, Info.Direction, *GetOwner()), true);
		}
	}
	if (bBullet && !bFinishes && !bPlayer && Attacker && Attacker->GetOwningPlayer())
	{
		// Nobody walks on after a bullet. For a moment they can neither shoot nor run.
		StaggerUntil = FMath::Max(StaggerUntil, Now() + 0.7);
		SetWoundBit(BCStateBit::Staggered, true);
	}
	if (bBullet && !bFinishes && !bPlayer && !bIsHeld && !GetVehicle())
	{
		if (IBCAIPerson* Struck = Cast<IBCAIPerson>(GetOwner()))
		{
			// Buckshot from a few steps away throws anybody over. An ordinary person falls at every bullet, wherever it hits, and gets up again to run bent.
			const bool bOrdinary = Struck->GetAIRole() == EBCAIRole::Civilian || Struck->GetAIRole() == EBCAIRole::Clerk;
			const bool bClose = Info.Kind == EBCDamageKind::Pellet && Info.Distance < 700.f && Amount > 35.f;
			if (bClose || (bOrdinary && Amount > 3.f && Now() - ShotDownAt > 0.5))
			{
				ShotDownAt = Now();
				Struck->KnockDownAt(Info.Direction * (bClose ? 260.0 : 90.0), bClose ? 2.5f : 1.8f, Info.Location, EBCFallHow::Bullet);
			}
		}
	}
	if (Info.Kind == EBCDamageKind::Explosion && Info.Distance < 320.f && Condition != EBCCondition::Dead)
	{
		if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(GetOwner()))
		{
			Person->KnockDownAt((Info.Direction + FVector(0.0, 0.0, 0.5)) * FMath::Min(Info.Amount, 200.f) * 3.0, 2.2f, Info.Location, EBCFallHow::Blast);
		}
		else if (IBCAIPerson* Near = Cast<IBCAIPerson>(GetOwner()))
		{
			Near->KnockDownAt((Info.Direction + FVector(0.0, 0.0, 0.5)) * FMath::Min(Info.Amount, 200.f) * 3.0, 2.2f, Info.Location, EBCFallHow::Blast);
		}
	}

	// Tell the two people concerned.
	const FVector From = Info.Instigator && Info.Instigator != GetOwner() ? Info.Instigator->GetActorLocation() : Info.Location - Info.Direction * 100.0;
	if (GetOwningPlayer())
	{
		if (IsLocal())
		{
			ClientHurt_Implementation(From, Amount);
		}
		else
		{
			ClientHurt(From, Amount);
		}
	}
	if (Attacker && Attacker != this && Attacker->GetOwningPlayer())
	{
		const FVector Wound = bBullet ? Info.Location : FVector::ZeroVector;
		if (Attacker->IsLocal())
		{
			Attacker->ClientHit_Implementation(bFinishes, bHead, false, Wound);
		}
		else
		{
			Attacker->ClientHit(bFinishes, bHead, false, Wound);
		}
	}
	return Amount;
}

void UBCCombatComponent::ClientHurt_Implementation(FVector_NetQuantize From, float Amount)
{
	HurtEvent.Broadcast(From, Amount);
	UnusedSince = Now();
	if (!IsServer())
	{
		// The server has already played it on its own machine and on everybody else's.
		ActionEvent.Broadcast(EBCCombatAction::HitReact, GetEquipped(), 0.35f, 0);
	}
	if (IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(GetOwningPlayer()))
	{
		Player->AddCameraShake(FMath::Clamp(Amount / 40.f, 0.1f, 0.8f));
	}
}

void UBCCombatComponent::ClientHit_Implementation(bool bFinished, bool bHead, bool bVehicle, FVector_NetQuantize Wound)
{
	HitConfirmEvent.Broadcast(bFinished, bHead, bVehicle);
	UBCCombatFXSubsystem* FX = IsServer() || Wound.IsZero() ? nullptr : UBCCombatFXSubsystem::Get(this);
	if (FX)
	{
		FX->Blood(Wound, (FVector(Wound) - GetShoulder()).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector), 1.f);
	}
}

void UBCCombatComponent::Ignite(AActor* By, float Seconds)
{
	if (!IsServer() || Condition == EBCCondition::Dead || GetVehicle())
	{
		return;
	}
	if (const ACharacter* Person = GetPerson())
	{
		if (Person->GetCharacterMovement() && Person->GetCharacterMovement()->IsSwimming())
		{
			return;
		}
	}
	BurnUntil = FMath::Max(BurnUntil, Now() + Seconds);
	Burner = By;
	SetWoundBit(BCStateBit::Burning, true);
}

void UBCCombatComponent::Gas(AActor* By)
{
	if (!IsServer() || Condition == EBCCondition::Dead)
	{
		return;
	}
	const IBCCombatPawnInterface* Pawn = BCPawnSide(GetOwner());
	if (Pawn && Pawn->HasGasMask())
	{
		return;
	}
	const bool bCovered = Pawn && Pawn->HasFaceCovering();
	GassedUntil = FMath::Max(GassedUntil, Now() + (bCovered ? 0.9 : 3.5));
	SetWoundBit(BCStateBit::Gassed, true);
	if (!bCovered && Now() >= NextGasHurt)
	{
		NextGasHurt = Now() + 1.0;
		// It stings but never kills.
		if (GetHealth() > 12.f)
		{
			ApplyHealth(false, 1.5f);
		}
	}
}

void UBCCombatComponent::Suppress(float Amount, AActor* By)
{
	if (!IsServer() || Condition != EBCCondition::Able || (IsPlayerSide() && BCTestMap::IsLeftOut(GetWorld(), TEXT("wounds"))))
	{
		return;
	}
	Suppression = FMath::Clamp(Suppression + Amount, 0.f, 1.f);
	if (Now() - SuppressedAt > 0.5)
	{
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_NearMiss, By, GetOwner(), GetOwner()->GetActorLocation(), NAME_None, Suppression);
	}
	SuppressedAt = Now();
}

void UBCCombatComponent::ServerStep(float DeltaTime)
{
	const double Time = Now();
	if (Suppression > 0.f && Time - SuppressedAt > 0.8)
	{
		Suppression = FMath::Max(0.f, Suppression - DeltaTime * 0.35f);
	}
	const uint8 Coarse = static_cast<uint8>(FMath::RoundToInt(Suppression * 15.f) * 17);
	if (Coarse != SuppressionRep)
	{
		SuppressionRep = Coarse;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, SuppressionRep, this);
	}
	if (WoundBits != 0)
	{
		SetWoundBit(BCStateBit::LegWound, Time < LegUntil);
		SetWoundBit(BCStateBit::ArmWound, Time < ArmUntil);
		SetWoundBit(BCStateBit::Gassed, Time < GassedUntil);
		SetWoundBit(BCStateBit::Staggered, Time < StaggerUntil);
		SetWoundBit(BCStateBit::Burning, Time < BurnUntil);
		SetWoundBit(BCStateBit::Reloading, Reload.bActive);
	}
	else if (Reload.bActive)
	{
		SetWoundBit(BCStateBit::Reloading, true);
	}
	if (Time < BurnUntil && Time >= NextBurn && Condition != EBCCondition::Dead)
	{
		NextBurn = Time + 0.5;
		const ACharacter* Person = GetPerson();
		if (Person && Person->GetCharacterMovement() && Person->GetCharacterMovement()->IsSwimming())
		{
			BurnUntil = 0.0;
		}
		else
		{
			FBCDamageInfo Info;
			Info.Amount = IsPlayerSide() ? 3.f : 6.f;
			Info.Kind = EBCDamageKind::Fire;
			Info.Weapon = FName(TEXT("fire"));
			Info.Location = GetOwner()->GetActorLocation();
			Info.Direction = FVector::UpVector;
			Info.Instigator = Burner.Get();
			ReceiveDamage(Info);
		}
	}
	if (Condition == EBCCondition::KnockedOut && Time > KnockedUntil)
	{
		Revive(FMath::Max(GetHealth(), GetMaxHealth() * 0.35f));
	}
	if (IsPlayerSide() && Condition == EBCCondition::Able && Time >= NextMend && Time - HurtAt > 5.0 && GetHealth() < GetMaxHealth() * 0.5f)
	{
		// Up to half it comes back by itself, about eight points a second. The rest is for bandages and food.
		NextMend = Time + 0.25;
		Heal(FMath::Min(2.f, GetMaxHealth() * 0.5f - GetHealth()));
	}
	if (Time >= NextThreat)
	{
		NextThreat = Time + 0.25;
		TickThreat();
	}
}

void UBCCombatComponent::TickThreat()
{
	UBCCombatSubsystem* World = Sub();
	if (!World || !IsAimingWeapon() || !IsPlayerSide() || !FBCWeapons::Get(Equipped).IsGun())
	{
		return;
	}
	FVector Origin = GetShoulder();
	const FVector Direction = GetAimDirection(Origin);
	TArray<AActor*> Ignore;
	GatherIgnored(Ignore);
	FHitResult Solid;
	FVector Point;
	const FVector End = Origin + Direction * 1200.0;
	const bool bSolid = World->TraceSolid(Origin, End, -1.0, Ignore, Solid, Point);
	FBCPersonHit Hit;
	bool bFound = World->TracePeople(Origin, bSolid ? Point : End, -1.0, Ignore, Hit);
	if (!bFound && bSolid)
	{
		// The bars of a teller's cage stop a line, and frighten nobody less.
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
		bFound = Things && World->TracePeople(Origin, Origin + Direction * 450.0, -1.0, Ignore, Hit) && Hit.Person && Things->IsAcrossCounter(GetOwner()->GetActorLocation(), Hit.Person->GetOwner()->GetActorLocation());
	}
	// Also those whose hands are up already: a clerk raises them when the gun is drawn, and the robbery begins only when it is aimed.
	if (bFound && Hit.Person && !Hit.Person->IsPlayerSide() && (Hit.Person->GetCondition() == EBCCondition::Able || Hit.Person->GetCondition() == EBCCondition::Surrendered))
	{
		UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_Threatened, GetOwner(), Hit.Person->GetOwner(), Hit.Location, GetEquipped(), Hit.Distance * 0.01f);
	}
}

// ---------------------------------------------------------------- what is seen

void UBCCombatComponent::UpdateModels()
{
	const uint8 InHand = EquippedIndex();
	const bool bOut = !IsHolstered() && InHand != FBCWeapons::Fists && Condition != EBCCondition::Dead;
	const bool bLong = FBCWeapons::Get(InHand).bLong;
	const uint8 Wanted = bOut ? InHand : 0;
	if (Wanted == HandShown || Condition != EBCCondition::Able || Now() < Born + 1.0)
	{
		HandComing = Wanted;
		HandComes = 0.0;
	}
	else if (Wanted != HandComing || HandComes <= 0.0)
	{
		// The gun comes and goes when the hand is at the holster, a third of the way through the movement, not when the key is pressed.
		HandComing = Wanted;
		HandComes = Now() + (HandShown == 0 ? 0.12 : Wanted == 0 ? 0.22 : 0.17);
	}
	if (Now() < HandComes)
	{
		return;
	}
	UpdateModel(HandModel, HandParts, HandShown, Wanted, true);
	UpdateModel(BackModel, BackParts, BackShown, !bOut && bLong && Condition != EBCCondition::Dead ? InHand : Stowed, false);
}

void UBCCombatComponent::UpdateModel(TObjectPtr<UStaticMeshComponent>& Model, FBCWeaponParts& Pieces, uint8& Shown, uint8 Wanted, bool bHand)
{
	const ACharacter* Person = GetPerson();
	USkeletalMeshComponent* Body = Person ? Person->GetMesh() : nullptr;
	const UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const UBCCombatVisuals* Visuals = FX ? FX->GetVisuals() : nullptr;
	if (!Body || !FX || (Shown == Wanted && (Model != nullptr || Wanted == 0)))
	{
		return;
	}
	Shown = Wanted;
	const FBCWeaponDef& Weapon = FBCWeapons::Get(Wanted);
	const TObjectPtr<UStaticMesh>* Mesh = Wanted != 0 && Visuals ? Visuals->WeaponMeshes.Find(Weapon.Id) : nullptr;
	FName Drawn = Weapon.Id;
	if (Wanted != 0 && Visuals && (!Mesh || !*Mesh))
	{
		// Rather another gun of its length than a box in somebody's hand.
		for (const TPair<FName, TObjectPtr<UStaticMesh>>& Pair : Visuals->WeaponMeshes)
		{
			const int32 Index = FBCWeapons::Find(Pair.Key);
			if (!Pair.Value || Index <= 0 || Index == FBCWeapons::Fists)
			{
				continue;
			}
			const FBCWeaponDef& Other = FBCWeapons::Get(static_cast<uint8>(Index));
			if (Other.bLong == Weapon.bLong && Other.IsThrown() == Weapon.IsThrown())
			{
				UE_LOG(LogBC, Error, TEXT("Combat: %s has no model, %s is shown. Run build_all.py: import_art, combat"), *Weapon.Id.ToString(), *Pair.Key.ToString());
				Mesh = &Pair.Value;
				Drawn = Pair.Key;
				break;
			}
		}
	}
	const bool bBox = bHand && Wanted != 0 && (!Mesh || !*Mesh);
	if (bHand)
	{
		bBoxInHand = bBox;
	}
	if (!Model)
	{
		Model = NewObject<UStaticMeshComponent>(GetOwner());
		Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Model->SetCanEverAffectNavigation(false);
		Model->SetupAttachment(Body, bHand ? GHandBone : GBackBone);
		Model->RegisterComponent();
	}
	Model->SetStaticMesh(bBox ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")) : Mesh ? Mesh->Get() : nullptr);
	Model->SetRelativeScale3D(!bBox ? FVector::OneVector : Weapon.IsThrown() ? FVector(0.08, 0.08, 0.2) : Weapon.bLong ? FVector(0.95, 0.04, 0.09) : FVector(0.24, 0.03, 0.09));
	Pieces.Show(Mesh && !bBox ? Model.Get() : nullptr, Visuals, Drawn);
	Model->SetVisibility(Mesh != nullptr || bBox, true);
	if (bHand)
	{
		HandSince = Now();
		// A socket called "weapon" on the skeleton decides the grip when there is one.
		static const FName Socket(TEXT("weapon"));
		Model->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Body->DoesSocketExist(Socket) ? Socket : GHandBone);
		if (IBCCharacterInterface* Holder = Cast<IBCCharacterInterface>(GetOwner()))
		{
			if (!LeftGrip)
			{
				LeftGrip = NewObject<USceneComponent>(GetOwner());
				LeftGrip->SetupAttachment(Model);
				LeftGrip->RegisterComponent();
			}
			// The artist's mark for the other hand, when there is one. On a pump gun it moves with the pump.
			FVector Grip = Weapon.LeftHand;
			USceneComponent* Under = Model;
			const UBCModelAsset* Asset = FBCWeaponParts::FindModel(Visuals, Weapon.Id);
			FTransform Mark;
			if (Asset && Asset->GetSocketTransform(FName(TEXT("hand_l")), Mark))
			{
				Grip = Mark.GetLocation();
			}
			FTransform Rest;
			if (UStaticMeshComponent* Pump = Pieces.FindPump(Rest))
			{
				Under = Pump;
				Grip = Rest.InverseTransformPosition(Grip);
			}
			LeftGrip->AttachToComponent(Under, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			LeftGrip->SetRelativeLocation(Grip);
			Holder->SetLeftHandGrip(Wanted != 0 && Weapon.IsGun() && Weapon.Hands > 1 ? LeftGrip.Get() : nullptr, NAME_None);
		}
	}
	else
	{
		// Slung across the back, muzzle up and to the left.
		static const FName Socket(TEXT("back"));
		if (Body->DoesSocketExist(Socket))
		{
			Model->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
		}
		else
		{
			Model->SetWorldLocationAndRotation(Body->GetBoneLocation(GBackBone) - GetOwner()->GetActorForwardVector() * 15.0 - FVector(0.0, 0.0, 14.0),
				(GetOwner()->GetActorQuat() * FQuat(FRotator(62.f, 90.f, 0.f))).Rotator());
		}
	}
}

FVector UBCCombatComponent::GetMuzzle(const FBCWeaponDef& Weapon, const FVector& Fallback) const
{
	if (HandModel && HandShown != 0 && !bBoxInHand && HandModel->IsVisible() && HandModel->GetStaticMesh())
	{
		static const FName Socket(TEXT("muzzle"));
		return HandModel->DoesSocketExist(Socket) ? HandModel->GetSocketLocation(Socket) : HandModel->GetComponentTransform().TransformPosition(Weapon.Muzzle);
	}
	return Fallback;
}

FVector UBCCombatComponent::GetEject(const FBCWeaponDef& Weapon, const FVector& Muzzle, const FVector& Direction) const
{
	static const FName Socket(TEXT("eject"));
	if (HandModel && HandShown != 0 && HandModel->IsVisible() && HandModel->DoesSocketExist(Socket))
	{
		return HandModel->GetSocketLocation(Socket);
	}
	return Muzzle - Direction * (Weapon.Muzzle.X - Weapon.Eject.X);
}

void UBCCombatComponent::PoseWeapon(const FBCWeaponDef& Weapon)
{
	if (HandShown == 0)
	{
		return;
	}
	const ACharacter* Armed = GetPerson();
	const USkeletalMeshComponent* ArmedBody = Armed ? Armed->GetMesh() : nullptr;
	static const FName Knuckle(TEXT("finger2_r"));
	if (bBoxInHand && HandModel && ArmedBody && ArmedBody->GetBoneIndex(GHandBone) != INDEX_NONE && ArmedBody->GetBoneIndex(Knuckle) != INDEX_NONE)
	{
		// A real hand: the box lies in it and points where the hand does.
		const FVector Wrist = ArmedBody->GetBoneLocation(GHandBone);
		const FVector Along = (ArmedBody->GetBoneLocation(Knuckle) - Wrist).GetSafeNormal();
		HandModel->SetWorldLocationAndRotation(Wrist + Along * (Weapon.bLong ? 22.0 : 13.0), FRotationMatrix::MakeFromXZ(Along, FVector::UpVector).ToQuat());
	}
	else if (bBoxInHand && HandModel && Armed)
	{
		// Nobody knows how this skeleton holds things, so the box simply points where the person does.
		const AActor* Holder = GetOwner();
		const USkeletalMeshComponent* Body = GetPerson()->GetMesh();
		const bool bUp = IsAimingWeapon();
		FVector Eye = GetShoulder();
		FVector Ahead = Holder->GetActorForwardVector();
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Holder);
		if (bUp && Person)
		{
			Person->GetAimRay(Eye, Ahead);
		}
		const FVector Right = Holder->GetActorRightVector();
		const FVector Hand = bUp || !Body || Body->GetBoneIndex(GHandBone) == INDEX_NONE ? GetShoulder() + Ahead * 45.0 + Right * 14.0 - FVector(0.0, 0.0, bUp ? 4.0 : 45.0) : Body->GetBoneLocation(GHandBone);
		HandModel->SetWorldLocationAndRotation(Hand + Ahead * (Weapon.bLong ? 25.0 : 10.0), Ahead.Rotation());
	}
	// A shot from the gun held before this one does not move this one's bolt.
	const float SinceShot = LastShot >= HandSince ? static_cast<float>(Now() - LastShot) : 100.f;
	const float Passed = static_cast<float>(Now() - ReloadSince);
	// The state that says "reloading" can come a moment after the action that starts it.
	const bool bShow = ReloadLength > 0.f && Passed < ReloadLength && (IsReloading() || Passed < 0.3f);
	// Only the owner and the server know how many rounds are left.
	const int32 Rounds = Weapon.IsGun() && (IsServer() || IsLocal()) ? GetClip() : -1;
	HandParts.Pose(Weapon, SinceShot, bShow ? Passed / ReloadLength : -1.f, Rounds);
}

void UBCCombatComponent::ShowBurning(float DeltaTime)
{
	if (!HasBit(BCStateBit::Burning))
	{
		return;
	}
	UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	if (!FX)
	{
		return;
	}
	FBCPose Pose;
	BuildPose(Pose);
	FlameDebt = FMath::Min(FlameDebt + DeltaTime * 40.f, 8.f);
	while (FlameDebt >= 1.f)
	{
		FlameDebt -= 1.f;
		const int32 Joint = FMath::RandRange(static_cast<int32>(BCJoint::Neck), static_cast<int32>(BCJoint::Count) - 1);
		FX->Flames(Pose.Center + FVector(Pose.Joints[Joint]), 26.f, 0.8f);
	}
	FX->FireLight(static_cast<int32>(GetUniqueID()), GetOwner()->GetActorLocation(), 60.f, 0.8f);
}
