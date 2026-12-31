#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCCombatInterface.generated.h"

/** What a person is able to do. The server decides it; everyone receives it. */
UENUM(BlueprintType)
enum class EBCCondition : uint8
{
	Able,
	Surrendered,
	KnockedOut,
	/** Players and gang members: helpless, waiting for a partner. */
	Down,
	Dead
};

UENUM(BlueprintType)
enum class EBCBodyPart : uint8
{
	Torso,
	Head,
	Arm,
	Leg
};

/** Where a blow landed and which way it went, in the Variant of EBCCombatAction::HitReact: one byte for everybody who watches. */
struct FBCHitCode
{
	EBCBodyPart Part = EBCBodyPart::Torso;
	bool bWay = false;
	/** Horizontal, in the world. */
	FVector Way = FVector::ZeroVector;

	static uint8 Make(EBCBodyPart InPart, const FVector& InWay, const AActor& Of)
	{
		uint8 Code = static_cast<uint8>(InPart) & 7;
		if (InWay.SizeSquared2D() > 0.01)
		{
			const double Yaw = FRotator::ClampAxis(InWay.Rotation().Yaw - Of.GetActorRotation().Yaw);
			Code |= 64 | ((FMath::RoundToInt32(Yaw / 45.0) & 7) << 3);
		}
		return Code;
	}
	static FBCHitCode Read(int32 Variant, const AActor& Of)
	{
		FBCHitCode Hit;
		Hit.Part = static_cast<EBCBodyPart>(FMath::Min(Variant & 7, 3));
		Hit.bWay = (Variant & 64) != 0;
		Hit.Way = Hit.bWay ? FRotator(0.0, Of.GetActorRotation().Yaw + 45.0 * ((Variant >> 3) & 7), 0.0).Vector() : -Of.GetActorForwardVector();
		return Hit;
	}
};

UENUM(BlueprintType)
enum class EBCDamageKind : uint8
{
	Bullet,
	Pellet,
	Blade,
	Blunt,
	Explosion,
	Fire,
	Gas,
	Fall,
	Vehicle
};

/** What the body should be animated doing. Raised on every machine, predicted on the one that asked for it. */
/** What a shot would meet now. */
UENUM(BlueprintType)
enum class EBCSight : uint8
{
	Nothing,
	/** Somebody who is up. */
	Person,
	/** Somebody is under the mark, but a wall stands before the gun. */
	Blocked,
	/** Somebody is under the mark, further away than this gun reaches. */
	Far,
	/** A friend, or somebody with a job to give: no shot goes off until the gun has been aimed at them for a second. */
	Spared
};

UENUM(BlueprintType)
enum class EBCCombatAction : uint8
{
	None,
	Fire,
	DryFire,
	Reload,
	ReloadRound,
	Equip,
	MeleeSwing,
	MeleeHeavy,
	Takedown,
	Block,
	Parry,
	Throw,
	GrappleStart,
	GrappleChoke,
	GrappleShove,
	GrappleEnd,
	Held,
	HitReact,
	Stagger,
	Surrender,
	KnockedOut,
	Down,
	Death,
	Recover
};

UENUM(BlueprintType)
enum class EBCAttackResult : uint8
{
	/** Keep aiming; nothing else to do. */
	Aiming,
	Fired,
	Reloading,
	/** Something or someone is in the way: move. */
	Blocked,
	/** Out of range: get closer. */
	TooFar,
	Melee,
	Unable
};

/** One wound, blast or blow. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCDamageInfo
{
	GENERATED_BODY()

	/** Health points against a person with 100. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") float Amount = 0.f;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") EBCDamageKind Kind = EBCDamageKind::Bullet;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") EBCBodyPart Part = EBCBodyPart::Torso;
	/** Weapon id such as "thompson"; "fire" or "explosion" for the rest. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") FName Weapon;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") FName Bone;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") FVector Location = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") FVector Normal = FVector::UpVector;
	/** The way the force travels. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") FVector Direction = FVector::ForwardVector;
	/** Centimetres from the source. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") float Distance = 0.f;
	/** Knocks out instead of killing. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") bool bNonLethal = false;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") TObjectPtr<AActor> Instigator = nullptr;
	/** Which component was hit, for cars and buildings. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") TObjectPtr<UActorComponent> Component = nullptr;
};

/** One weapon a person owns. Used for saving, reconnecting, shops and hand-overs. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLoadoutEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Combat") FName Weapon;
	/** Rounds in the gun, or how many of a thrown weapon. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") int32 Clip = 0;
	/** Loose rounds of this gun's calibre. Guns of the same calibre share them. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") int32 Reserve = 0;
	/** Bit mask of fitted parts, see docs/unreal/combat.md. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") int32 Mods = 0;
};

/** Cover as the character module sees it. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCoverInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Combat") bool bInCover = false;
	/** Low enough to shoot over. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") bool bLow = false;
	/** Points from the cover towards the person. */
	UPROPERTY(BlueprintReadWrite, Category = "Combat") FVector Normal = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") bool bOpenLeft = false;
	UPROPERTY(BlueprintReadWrite, Category = "Combat") bool bOpenRight = false;
};

/** Action, weapon id, seconds it lasts, variant (combination step). */
DECLARE_MULTICAST_DELEGATE_FourParams(FBCCombatActionEvent, EBCCombatAction, FName, float, int32);
/** New condition, who caused it. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FBCConditionEvent, EBCCondition, AActor*);
/** The local player hit something: killed or knocked out, head, vehicle. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FBCHitConfirmEvent, bool, bool, bool);
/** The local player was hurt: where from, how much. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FBCHurtEvent, FVector, float);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCCombatantInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Every ACharacter gets one within a frame of spawning (UBCCombatSubsystem adds it on the server and it replicates).
 * Find it with IBCCombatantInterface::Get(Actor). It may be null for the first moments on a client: ask again.
 */
class BCCORE_API IBCCombatantInterface
{
	GENERATED_BODY()

public:
	static IBCCombatantInterface* Get(const AActor* Actor)
	{
		return Actor ? Cast<IBCCombatantInterface>(Actor->FindComponentByInterface(UBCCombatantInterface::StaticClass())) : nullptr;
	}

	// ---- Input, called on the machine that controls the person
	virtual void SetTrigger(bool bHeld) = 0;
	virtual void SetAiming(bool bHeld) = 0;
	virtual void SetBlocking(bool bHeld) = 0;
	virtual void SetBlindFire(bool bHeld) = 0;
	virtual void RequestReload() = 0;
	virtual void RequestMelee(bool bHeavy) = 0;
	/** Grab the person in front, or shove away the one already held. Melee while holding chokes. */
	virtual void RequestGrapple() = 0;
	virtual void RequestSurrender(bool bHandsUp) = 0;
	virtual void SelectWeapon(FName Weapon) = 0;
	virtual void CycleWeapon(int32 Direction) = 0;
	/** Put the gun away: shops and streets react to a drawn one. */
	virtual void SetHolstered(bool bHolstered) = 0;
	virtual void RequestDropWeapon() = 0;
	/** Take the nearest gun from the ground. Ammunition for guns already owned is picked up by walking over it. */
	virtual void RequestPickUpWeapon() = 0;
	/** Local gamepad players: pass the look input for this frame in degrees, get back what to apply. */
	virtual FRotator ApplyAimAssist(const FRotator& Look, float DeltaSeconds) = 0;

	// ---- State, readable everywhere
	virtual EBCCondition GetCondition() const = 0;
	virtual float GetHealth() const = 0;
	virtual float GetMaxHealth() const = 0;
	virtual FName GetEquipped() const = 0;
	virtual bool IsHolstered() const = 0;
	virtual bool IsAimingWeapon() const = 0;
	virtual bool IsBlocking() const = 0;
	virtual bool IsReloading() const = 0;
	virtual bool IsBeingHeld() const = 0;
	virtual AActor* GetGrapplePartner() const = 0;
	/** 1 when unhurt; wounds to the legs lower it. Multiply walking speed by it on server and owner alike. */
	virtual float GetMoveScale() const = 0;
	/** 0 calm to 1 pinned down. Server and owner only. */
	virtual float GetSuppression() const = 0;
	/** Half angle of the cone in degrees, for the reticle. Owner only. */
	virtual float GetSpreadDegrees() const = 0;
	/** Owner only. A shot now would hit somebody who is up: worked out as the bullet flies, from the shoulder, with passers-by who are only figures. Asked again after a twentieth of a second. */
	virtual EBCSight GetSight() const { return EBCSight::Nothing; }
	bool IsPersonInSight() const { return GetSight() == EBCSight::Person; }
	/** Camera field-of-view divisor while aiming. */
	virtual float GetAimZoom() const = 0;
	virtual int32 GetClip() const = 0;
	virtual int32 GetReserve() const = 0;
	virtual void GetLoadout(TArray<FBCLoadoutEntry>& Out) const = 0;
	/** 0 to 1, for blood on clothes. */
	virtual float GetWoundLevel() const = 0;

	virtual FBCCombatActionEvent& OnCombatAction() = 0;
	virtual FBCConditionEvent& OnConditionChanged() = 0;
	virtual FBCHitConfirmEvent& OnHitConfirmed() = 0;
	virtual FBCHurtEvent& OnHurt() = 0;

	// ---- Server only
	virtual void GiveWeapon(FName Weapon, int32 Rounds, bool bEquip) = 0;
	virtual void GiveAmmo(FName Weapon, int32 Rounds) = 0;
	virtual bool TakeWeapon(FName Weapon) = 0;
	virtual void SetLoadout(const TArray<FBCLoadoutEntry>& Entries, FName Equipped) = 0;
	virtual float ReceiveDamage(const FBCDamageInfo& Info) = 0;
	virtual void Heal(float Amount) = 0;
	/** For a saved game: exactly so much, up or down, without a blow. Never for the dead and those on the ground. */
	virtual void RestoreHealth(float Health) {}
	virtual void SetMaxHealth(float NewMax, bool bRefill) = 0;
	/** 0 to 0.85, share of torso damage stopped (1930s steel vest: 0.45). */
	virtual void SetArmor(float Share) = 0;
	/** Temporary factor on damage received, such as Stand Fast. 0 makes the person untouchable. */
	virtual void SetDamageTakenScale(FName Source, float Scale) = 0;
	virtual void Revive(float Health) = 0;
	virtual void Kill(AActor* By) = 0;
	virtual void KnockOut(float Seconds, AActor* By) = 0;
	virtual void Surrender(AActor* To) = 0;
	virtual void EndSurrender() = 0;
	virtual void DropEquipped() = 0;
	/** For computer-controlled people: call every think. Aims, fires in bursts, reloads, strikes when close. Skill 0 to 1. */
	virtual EBCAttackResult AttackTarget(AActor* Target, float Skill, bool bBlind) = 0;
	virtual void StopAttack() = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCCombatWorldInterface : public UInterface
{
	GENERATED_BODY()
};

/** Explosions, fires and gas. Lives on the game state. Server only unless it says otherwise. */
class BCCORE_API IBCCombatWorldInterface
{
	GENERATED_BODY()

public:
	static IBCCombatWorldInterface* Get(const UWorld* World)
	{
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCCombatWorldInterface>(State->FindComponentByInterface(UBCCombatWorldInterface::StaticClass())) : nullptr;
	}

	/** Radius in centimetres; damage at the centre. */
	virtual void Explode(const FVector& Location, float Radius, float Damage, AActor* Instigator, FName Weapon) = 0;
	virtual void StartFire(const FVector& Location, float Radius, float Seconds, AActor* Instigator) = 0;
	virtual void ReleaseGas(const FVector& Location, float Radius, float Seconds, AActor* Instigator) = 0;
	/** Water, sand or a fire crew. */
	virtual void PutOutFires(const FVector& Location, float Radius) = 0;
	/** Lit dynamite standing still. Returns the actor, so a mission can watch it. */
	virtual AActor* PlantDynamite(const FVector& Location, const FRotator& Rotation, float Fuse, AActor* Instigator) = 0;
	/** A piece of wall that breaks open in the middle at once, seen by everybody: rubble flies along Push and a jagged rim stays. X of HalfExtent is the thickness. Destroy the actor to mend it. */
	virtual AActor* BreakWall(const FTransform& Where, const FVector& HalfExtent, const FVector& Push) { return nullptr; }
	/** Damage to anything: people, cars, breakable things. Returns what was dealt. */
	virtual float DealDamage(AActor* Target, const FBCDamageInfo& Info) = 0;
	/** Environment module: wetness 0 to 1 stops fires spreading; wind in cm/s carries fire and gas. */
	virtual void SetWeather(float Wetness, const FVector& Wind) = 0;
	/** The host's choice, saved with the game. */
	virtual void SetFriendlyFire(bool bEnabled) = 0;
	/** Readable everywhere. */
	virtual bool GetFriendlyFire() const { return true; }

	/** Readable everywhere. */
	virtual bool IsBurning(const FVector& Location) const = 0;
	virtual bool IsGassed(const FVector& Location) const = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCCombatPawnInterface : public UInterface
{
	GENERATED_BODY()
};

/** Optional: implemented by a character class, or by one of its components, to tell combat more. All have working defaults. */
class BCCORE_API IBCCombatPawnInterface
{
	GENERATED_BODY()

public:
	/** False when the character module does not track cover: combat then looks for it itself. */
	virtual bool GetCoverInfo(FBCCoverInfo& Out) const { return false; }
	/** The car, or null. Without this the actor the character is attached to is used. */
	virtual AActor* GetSeatVehicle() const { return nullptr; }
	virtual bool IsDrivingVehicle() const { return false; }
	/** Cast id of a partner run by the computer. Players are read from their player state. */
	virtual FName GetCombatCastId() const { return NAME_None; }
	virtual bool HasGasMask() const { return false; }
	/** A wet or otherwise covered face still suffers, but less. */
	virtual bool HasFaceCovering() const { return false; }
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCDamageableInterface : public UInterface
{
	GENERATED_BODY()
};

/** Cars, props and animals implement this to receive the full description. Anything else gets AActor::TakeDamage. Server only. */
class BCCORE_API IBCDamageableInterface
{
	GENERATED_BODY()

public:
	/** Returns the damage taken. */
	virtual float ReceiveCombatDamage(const FBCDamageInfo& Info) = 0;
};
