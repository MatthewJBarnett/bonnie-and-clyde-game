#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCLawInterface.h"
#include "BCLawTypes.generated.h"

class ABCLawOfficer;
class ABCLawRoadblock;
class APlayerState;

BCLAW_API DECLARE_LOG_CATEGORY_EXTERN(LogBCLaw, Log, All);

/** Centimetres in a metre. Tables below are in metres. */
inline constexpr float BCMetre = 100.f;

UENUM(BlueprintType)
enum class EBCLawAgency : uint8
{
	Marshal,
	Deputy,
	State,
	Ranger,
	Posse,
	Guard,
	/** Frank Hamer and the men he picked. */
	Hunter
};

UENUM(BlueprintType)
enum class EBCArrestChoice : uint8
{
	GoQuietly,
	Bribe,
	TearLoose
};

UENUM(BlueprintType)
enum class EBCJailChoice : uint8
{
	/** Pay the fine and walk out of the front door. */
	PayFine,
	/** Money through the bars. */
	BribeTurnkey,
	StartPicking,
	StopPicking
};

UENUM(BlueprintType)
enum class EBCOfficerPose : uint8
{
	Easy,
	Alert,
	Aiming,
	HandsUp,
	/** Holding a prisoner. */
	Cuffing,
	Fleeing
};

/** What each agency brings. Metres, seconds, radians. */
struct FBCAgencySpec
{
	EBCLawAgency Agency = EBCLawAgency::Marshal;
	FName Id;
	const TCHAR* Name = TEXT("");
	float Health = 80.f;
	/** Cone half-angle at rest. */
	float AimCone = 0.08f;
	float RunSpeed = 4.6f;
	/** Share of health at which most of them give up or run. */
	float Nerve = 0.3f;
	/** Top speed against 34 m/s. */
	float Drive = 0.8f;
	int32 Men = 2;
	TArray<FName> Weapons;
	/** Turns back at the state line. */
	bool bStopsAtLine = true;
	bool bPlainCar = false;
	bool bArmour = false;
	/** Takes money. */
	bool bBribable = false;
};

struct FBCGunSpec
{
	FName Id;
	int32 BurstMin = 1;
	int32 BurstMax = 2;
	float Gap = 0.4f;
	float RestMin = 1.3f;
	float RestMax = 2.4f;
	float Range = 35.f;
	float BestRange = 16.f;
	float Damage = 12.f;
	int32 Pellets = 1;
};

/** What a crime costs. Stars, metres, seconds, dollars. */
struct FBCCrimeSpec
{
	FName Id;
	const TCHAR* Title = TEXT("Offence");
	/** More of this alone never takes you past this many stars. */
	float Cap = 2.f;
	float Add = 0.5f;
	/** The least it leaves you with once reported. */
	float Floor = 0.f;
	/** How far it can be seen. Loud crimes are also heard within 60% of it. */
	float Radius = 30.f;
	bool bLoud = false;
	/** Seconds until an alarm wire rings, if the place has a phone. 0 for none. */
	float Alarm = 0.f;
	int32 Bounty = 0;
	float Federal = 0.f;
	/** Officers may shoot on sight afterwards. */
	bool bViolent = false;
	/** What people think of it, -1 .. 1. */
	float Sympathy = -0.1f;
};

namespace BCLawTables
{
	BCLAW_API const FBCAgencySpec& GetAgency(EBCLawAgency InAgency);
	BCLAW_API bool FindAgency(FName Id, EBCLawAgency& Out);
	BCLAW_API const FBCGunSpec& GetGun(FName Weapon);
	/** Resolves synonyms. Unknown names count as vandalism. */
	BCLAW_API const FBCCrimeSpec& GetCrime(FName Id);
	/** Cars to have on the road at each whole star, in order of dispatch. */
	BCLAW_API const TArray<EBCLawAgency>& GetResponse(int32 Stars);
	/** Multiplier from cast.json for a law key: policeWarning, bribeCost, jailTime, detection, witnessReports, sympathyGain. */
	BCLAW_API float CastMod(const UObject* WorldContext, FName CastId, const TCHAR* Key);
	/** State at a world position. */
	BCLAW_API FName GetRegion(const FVector& Location);
	BCLAW_API FString GetRegionName(FName InRegion);
}

/** Where the law is looking for one person. Replicated to everyone, so that friends can see it. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCLawZone
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FVector_NetQuantize Centre = FVector::ZeroVector;
	/** In steps of 5 metres. 0 when nobody is searching. */
	UPROPERTY(BlueprintReadOnly) uint8 Radius5 = 0;
	/** 0 .. 100. At 100 they give up. */
	UPROPERTY(BlueprintReadOnly) uint8 Progress = 0;
	UPROPERTY(BlueprintReadOnly) bool bInside = false;

	float RadiusMetres() const { return Radius5 * 5.f; }
	bool operator==(const FBCLawZone& Other) const
	{
		return Centre == Other.Centre && Radius5 == Other.Radius5 && Progress == Other.Progress && bInside == Other.bInside;
	}
	bool operator!=(const FBCLawZone& Other) const { return !(*this == Other); }
};

/** What the wanted posters say. Readable by everyone. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCLawBulletin
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool bFace = false;
	UPROPERTY(BlueprintReadOnly) FName Outfit;
	UPROPERTY(BlueprintReadOnly) bool bMasked = false;
	/** Newest first, at most three. */
	UPROPERTY(BlueprintReadOnly) TArray<FBCLawLook> Cars;

	bool IsEmpty() const { return !bFace && Outfit.IsNone() && !bMasked && Cars.IsEmpty(); }
};

/** A state that remembers somebody. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCLawRegionMemory
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FName Region;
	/** Tenths of a star. */
	UPROPERTY(BlueprintReadOnly) uint8 Heat10 = 0;
};

/** The words and choices shown to somebody in cuffs. Owner only. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCArrestPrompt
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) bool bActive = false;
	UPROPERTY(BlueprintReadOnly) FString Officer;
	/** Cents. 0 when he cannot be bought. */
	UPROPERTY(BlueprintReadOnly) int32 BribePrice = 0;
	/** Server time at which silence counts as going quietly. */
	UPROPERTY(BlueprintReadOnly) float Deadline = 0.f;
};

/** Owner only, but the cell door itself is an actor everyone sees. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCJailState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FName JailId;
	UPROPERTY(BlueprintReadOnly) float ReleaseTime = 0.f;
	UPROPERTY(BlueprintReadOnly) int32 Fine = 0;
	UPROPERTY(BlueprintReadOnly) int32 TurnkeyPrice = 0;
	UPROPERTY(BlueprintReadOnly) uint8 PinsSet = 0;
	UPROPERTY(BlueprintReadOnly) uint8 PinsTotal = 4;
	/** 0 .. 100 of the pin being worked. */
	UPROPERTY(BlueprintReadOnly) uint8 PinProgress = 0;
	UPROPERTY(BlueprintReadOnly) bool bPicking = false;
	/** Server time when the turnkey next walks past. Hands off the lock by then. */
	UPROPERTY(BlueprintReadOnly) float NextRound = 0.f;
};

/** A telephone line that is down, and when the lineman comes. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCLawCutLine
{
	GENERATED_BODY()

	/** A location id, or trunk_<town> for the wire out of a town. */
	UPROPERTY(BlueprintReadOnly) FName Key;
	/** Day plus fraction of a day. */
	UPROPERTY(BlueprintReadOnly) float RepairDay = 0.f;
};

/** Somebody on their way to a telephone. Seen by all players as a marker. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCLawCall
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 Id = 0;
	UPROPERTY(BlueprintReadOnly) TObjectPtr<AActor> Witness = nullptr;
	UPROPERTY(BlueprintReadOnly) FVector_NetQuantize Location = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FName Phone;
	UPROPERTY(BlueprintReadOnly) EBCWitnessEvent Stage = EBCWitnessEvent::Shocked;
};

/** One town's verdict on one outlaw. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCTownVerdict
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FName Town;
	UPROPERTY(BlueprintReadOnly) FName OutlawId;
	/** -100 hated .. 100 loved. */
	UPROPERTY(BlueprintReadOnly) int32 Opinion = 0;
	/** 0 .. 100, how much they talk about them. */
	UPROPERTY(BlueprintReadOnly) uint8 Fame = 0;
};

/** The last few things the law said, so that a late joiner sees why things are as they are. */
USTRUCT(BlueprintType)
struct BCLAW_API FBCLawNotice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) int32 Id = 0;
	UPROPERTY(BlueprintReadOnly) FString Speaker;
	UPROPERTY(BlueprintReadOnly) FString Text;
	/** None for everybody, or the outlaw it concerns. */
	UPROPERTY(BlueprintReadOnly) FName About;
};

/** One thing done by one person in an incident. */
struct FBCOffence
{
	float Heat = 0.f;
	float Floor = 0.f;
	float Cap = 1.f;
	float Bounty = 0.f;
	float Federal = 0.f;
	float Involvement = 1.f;
	bool bViolent = false;
	FName Worst;
	float WorstAdd = 0.f;
	TMap<FName, int32> Counts;
	/** Set for help: who was helped. */
	FName Helped;
};

/** Everything the law knows about one person. Server only. Belongs to the outlaw, not the connection, so it survives a reconnect. */
struct FBCOutlaw
{
	FName Id;
	bool bPlayer = false;
	TWeakObjectPtr<APlayerState> PlayerState;
	TWeakObjectPtr<APawn> Pawn;

	float Personal = 0.f;
	int32 CrewId = 0;
	float Involvement = 0.f;
	/** Effective heat at the last refresh: changes in it start and end pursuits. */
	float Shown = 0.f;
	bool bEvaded = false;
	float Peak = 0.f;
	float Bounty = 0.f;
	float Federal = 0.f;
	bool bLethal = false;
	TMap<FName, int32> Tally;

	FBCLawBulletin Bulletin;
	double BulletinDay = 0.0;
	TMap<FName, FVector2D> Memory; // state -> (heat, day)

	bool bSeen = false;
	double SeenTime = -1.0e9;
	double FirstSeen = 0.0;
	float Recognition = 0.f;
	FVector LastSeen = FVector::ZeroVector;
	FVector LastVelocity = FVector::ZeroVector;
	double PursuitStart = 0.0;
	double DispatchAt = 0.0;
	double NextUnitAt = 0.0;
	double NextBlockAt = 0.0;
	double LastShot = -1.0e9;

	bool bSearching = false;
	FVector ZoneCentre = FVector::ZeroVector;
	FVector ZoneDrift = FVector::ZeroVector;
	float ZoneDriftTime = 0.f;
	float ZoneRadius = 0.f;
	float ZoneMax = 0.f;
	float SearchTime = 0.f;
	float SearchNeed = 1.f;
	bool bInsideZone = false;

	FName Region;
	FName RegionNext;
	float RegionTimer = 0.f;

	EBCCustody Custody = EBCCustody::Free;
	TWeakObjectPtr<ABCLawOfficer> Captor;
	float ArrestProgress = 0.f;
	double ArrestTouched = 0.0;
	double HeldSince = 0.0;
	bool bChoiceMade = false;
	bool bGaveUp = false;
	double GaveUpAt = 0.0;
	double SafeUntil = 0.0;

	FName JailId;
	int32 CellSlot = INDEX_NONE;
	float SentenceLeft = 0.f;
	int32 Fine = 0;
	int32 PinsSet = 0;
	float PinProgress = 0.f;
	bool bPicking = false;
	float RoundIn = 20.f;
	double LastBribe = -1.0e9;

	/** Seconds at the wheel with a wanted passenger while officers watch. */
	float SharedCarTime = 0.f;
	/** When officers fired at them lately. Keeps six guns from firing at one person in the same moment. */
	TArray<double> ShotTimes;
	double NextSighting = 0.0;
	FName HauntAt;
	float HauntTime = 0.f;
	bool bHauntNoted = false;
	int32 RoadEdge = INDEX_NONE;
	FName LastPlate;
	int32 Arrests = 0;
	int32 Bribes = 0;
	int32 Escapes = 0;
	int32 OfficersKilled = 0;
	int32 CiviliansKilled = 0;

	APawn* GetPawn() const { return Pawn.Get(); }
};

/** People the law has seen working together. Their shared heat follows each member in proportion to what they were seen doing. */
struct FBCCrewFile
{
	int32 Id = 0;
	float Heat = 0.f;
	TArray<FName> Members;
};
