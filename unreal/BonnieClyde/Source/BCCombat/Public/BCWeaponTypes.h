#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCWeaponTypes.generated.h"

struct FHitResult;

UENUM(BlueprintType)
enum class EBCWeaponKind : uint8
{
	Melee,
	Gun,
	Thrown
};

/** Calibres. Guns of one calibre share loose rounds. */
UENUM(BlueprintType)
enum class EBCAmmo : uint8
{
	None,
	Cal38,
	Cal45,
	Shell12,
	Cal3006,
	Cal3030,
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EBCReloadStyle : uint8
{
	None,
	Magazine,
	/** One at a time; can be broken off by firing. */
	Rounds,
	Break,
	Clip
};

/** What a bullet can meet. Found from physical material and material names, see UBCBallistics::Classify. */
UENUM(BlueprintType)
enum class EBCSurface : uint8
{
	Dirt,
	Sand,
	Grass,
	Asphalt,
	Stone,
	Brick,
	Plaster,
	Wood,
	Metal,
	Glass,
	Rubber,
	Cloth,
	Hay,
	Foliage,
	Paper,
	Water,
	Flesh,
	Count UMETA(Hidden)
};

namespace BCWeaponMod
{
	/** Barrel and stock shortened, three magazines welded into one. */
	constexpr uint8 CutDownBar = 1 << 0;
	/** Twenty-round stick magazine for the Thompson. */
	constexpr uint8 StickMagazine = 1 << 1;
	/** Telescopic sight for the Springfield. */
	constexpr uint8 Telescope = 1 << 2;
	/** Full choke for the pump gun. */
	constexpr uint8 FullChoke = 1 << 3;
}

/** Numbers for one weapon. Distances in centimetres, angles in degrees, times in seconds, damage against a torso with 100 health. */
struct FBCWeaponDef
{
	FName Id;
	const TCHAR* Name = TEXT("");
	EBCWeaponKind Kind = EBCWeaponKind::Gun;
	EBCAmmo Ammo = EBCAmmo::None;
	EBCReloadStyle ReloadStyle = EBCReloadStyle::None;

	float Damage = 0.f;
	int32 Pellets = 1;
	/** Seconds between shots or blows. */
	float Rate = 0.3f;
	bool bAutomatic = false;
	int32 Clip = 0;
	int32 MaxReserve = 0;
	float Reload = 0.f;
	/** Seconds for one round when they are loaded singly. */
	float ReloadEach = 0.f;
	/** Pump or bolt worked between shots. */
	bool bCycled = false;

	/** Half angle standing and aiming. */
	float Spread = 0.8f;
	float Bloom = 0.35f;
	float BloomMax = 3.f;
	/** Full damage until, half damage at. */
	float FalloffStart = 2500.f;
	float FalloffHalf = 9000.f;
	float Range = 16000.f;
	/** Centimetres of pine the round goes through. */
	float Penetration = 8.f;
	/** Degrees of camera kick: up, sideways. */
	float KickUp = 1.f;
	float KickSide = 0.4f;
	float HeadMultiplier = 3.f;
	float LimbMultiplier = 0.55f;
	float AimZoom = 1.f;
	/** Metres per second pushed into a body or crate per hit. */
	float Push = 1.f;
	/** Metres per second. */
	float MuzzleSpeed = 320.f;
	/** Metres at which a shot is heard. */
	float Noise = 220.f;
	int32 Hands = 2;
	/** Can be used well from a car seat. */
	bool bCarHands = false;
	/** Slung on the back rather than hidden under a coat. */
	bool bLong = false;

	// Melee
	float Reach = 0.f;
	float ArcDegrees = 0.f;
	float WindUp = 0.f;
	float Stagger = 0.f;
	bool bNonLethal = false;

	// Thrown
	float Fuse = 0.f;
	float Radius = 0.f;
	/** Seconds the fire or gas lasts. */
	float BurnTime = 0.f;
	float ThrowSpeed = 0.f;
	float Bounce = 0.f;
	bool bImpact = false;

	// How computer-controlled people use it
	int32 BurstMin = 1;
	int32 BurstMax = 2;
	float PauseMin = 0.8f;
	float PauseMax = 1.6f;
	float AiRange = 4500.f;

	/** Centimetres from the grip: X forward, Y right, Z up. */
	FVector Muzzle = FVector(20.f, 0.f, 6.f);
	FVector Eject = FVector(3.f, 2.f, 6.f);
	/** Where the other hand holds a long gun. */
	FVector LeftHand = FVector(18.f, 0.f, 0.f);
	/** 0 none, 1 pistol, 2 rifle, 3 shotgun. */
	int32 Casing = 1;

	bool IsRifleRound() const { return Ammo == EBCAmmo::Cal3006 || Ammo == EBCAmmo::Cal3030; }
	bool IsGun() const { return Kind == EBCWeaponKind::Gun; }
	bool IsMelee() const { return Kind == EBCWeaponKind::Melee; }
	bool IsThrown() const { return Kind == EBCWeaponKind::Thrown; }
};

/** The weapon table. Weapons travel over the network as their index in it. */
struct BCCOMBAT_API FBCWeapons
{
	static constexpr uint8 Fists = 0;

	static const TArray<FBCWeaponDef>& All();
	static const FBCWeaponDef& Get(uint8 Index);
	/** Accepts the ids of the data files and their common synonyms. INDEX_NONE when unknown. */
	static int32 Find(FName Id);
	/** The table entry with fitted parts and the owner's play style applied. */
	static FBCWeaponDef Tuned(uint8 Index, uint8 Mods, float MagazineScale);
};

/** One weapon carried. Sent to its owner only. */
USTRUCT()
struct FBCWeaponSlot
{
	GENERATED_BODY()

	UPROPERTY() uint8 Weapon = 0;
	UPROPERTY() uint8 Mods = 0;
	/** Rounds in the gun, or number of a thrown weapon. */
	UPROPERTY() int32 Clip = 0;
};

/** The last shots of a person, for everybody else. The counter tells how many were fired since the previous update. */
USTRUCT()
struct FBCShotEcho
{
	GENERATED_BODY()

	UPROPERTY() uint8 Counter = 0;
	UPROPERTY() uint8 Weapon = 0;
	/** Where the last one ended. */
	UPROPERTY() FVector_NetQuantize End = FVector::ZeroVector;
};

/** The last bullet that struck this person, so that every machine shows the blood on them, whoever fired. */
USTRUCT()
struct FBCWoundEcho
{
	GENERATED_BODY()

	UPROPERTY() uint8 Counter = 0;
	/** From the middle of the person: they may stand a little elsewhere on another machine. */
	UPROPERTY() FVector_NetQuantize At = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantizeNormal Way = FVector::ForwardVector;
	/** They have been told with ClientHit. */
	UPROPERTY() TObjectPtr<AActor> By = nullptr;
};

/** What the body is doing. A late joiner sees a reload halfway because the start time is included. */
USTRUCT()
struct FBCActionState
{
	GENERATED_BODY()

	UPROPERTY() uint8 Counter = 0;
	UPROPERTY() EBCCombatAction Action = EBCCombatAction::None;
	UPROPERTY() uint8 Weapon = 0;
	UPROPERTY() uint8 Variant = 0;
	UPROPERTY() float StartTime = 0.f;
	UPROPERTY() float Duration = 0.f;
};

/** One trigger pull, sent by the shooter to the server. The server traces it itself; there are no claimed hits to forge. */
USTRUCT()
struct FBCShotRequest
{
	GENERATED_BODY()

	UPROPERTY() uint16 ShotId = 0;
	UPROPERTY() uint8 Weapon = 0;
	/** Bit 0 aimed, bit 1 blind. */
	UPROPERTY() uint8 Flags = 0;
	/** Half angle in sixteenths of a degree. */
	UPROPERTY() uint8 Spread = 0;
	UPROPERTY() FVector_NetQuantize10 Origin = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantizeNormal Direction = FVector::ForwardVector;
	/** Server time of the world the shooter was looking at. */
	UPROPERTY() float ViewTime = 0.f;
};

USTRUCT()
struct FBCThrowRequest
{
	GENERATED_BODY()

	UPROPERTY() uint16 ThrowId = 0;
	UPROPERTY() uint8 Weapon = 0;
	/** 0 to 255: how hard. */
	UPROPERTY() uint8 Power = 255;
	/** Seconds the fuse burned in the hand. */
	UPROPERTY() float Cooked = 0.f;
	UPROPERTY() FVector_NetQuantize10 Origin = FVector::ZeroVector;
	UPROPERTY() FVector_NetQuantizeNormal Direction = FVector::ForwardVector;
};

/** Everyone can see these. */
namespace BCStateBit
{
	constexpr uint16 Aiming = 1 << 0;
	constexpr uint16 Blind = 1 << 1;
	constexpr uint16 Blocking = 1 << 2;
	constexpr uint16 Holstered = 1 << 3;
	constexpr uint16 LegWound = 1 << 4;
	constexpr uint16 ArmWound = 1 << 5;
	constexpr uint16 Gassed = 1 << 6;
	constexpr uint16 Burning = 1 << 7;
	constexpr uint16 Staggered = 1 << 8;
	constexpr uint16 Reloading = 1 << 9;
}
