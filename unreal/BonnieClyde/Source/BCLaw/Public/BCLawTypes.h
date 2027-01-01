#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "BCLawTypes.generated.h"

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

/** What each agency brings. */
struct FBCAgencySpec
{
	EBCLawAgency Agency = EBCLawAgency::Marshal;
	FName Id;
	const TCHAR* Name = TEXT("");
	float Health = 80.f;
	/** 0 .. 1, for the shared combat brain. */
	float Skill = 0.4f;
	float Bravery = 0.6f;
	/** Car model of docs/unreal/vehicles.md and person look of the population asset. */
	FName Car;
	FName Look;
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

/** What a crime costs. Stars, metres, seconds, dollars. */
struct FBCCrimeSpec
{
	FName Id;
	const TCHAR* Title = TEXT("Offence");
	/** Ends the sentence "Somebody saw you ...", for the player. The title is for the police radio. */
	const TCHAR* Did = TEXT("broke the law");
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

/** What somebody the computer plays does for a prisoner who has no friend outside. */
enum class EBCCellHelp : uint8
{
	None,
	/** The fine, from the money in the hideouts. */
	Fine,
	/** A pie with a saw in it. */
	Pie,
	/** At night: a hired man with a truck and a rope. */
	Truck
};

/** One arrest from the search to the way out. Server only. */
struct FBCLawBooking
{
	EBCBookStep Step = EBCBookStep::Cell;
	/** Seconds of this step. */
	float Left = 0.f;
	FString Words;
	FString Officer;
	FBCLawLook Look;
	float Stars = 1.f;
	/** What the search came to, in words, and the room where it lies now. */
	FString Taken;
	FString Room;
	/** Guns nobody can object to: back at the desk for whoever leaves by the front door. */
	TArray<FBCItemStack> Property;
	/** Told by what was in the pockets. */
	FName FoundPlace;
	bool bKnown = false;
	FName TruePlace;
	FName FalsePlace;
	FName Friend;
	int32 Talks = 0;
	bool bOffer = false;
	bool bBlade = false;
	bool bWindow = false;
	double LastCall = -1.0e9;
	/** An earlier statement of this prisoner has been checked, and nobody was there. */
	bool bCaughtLying = false;
	/** A friend's car with a rope to the bars of the window. */
	TWeakObjectPtr<AActor> RopeCar;
	/** How far away it stood when the rope was tied. */
	double RopeFrom = 0.0;

	// ---- Help by somebody the computer plays. Not saved: after loading they offer it again.
	EBCCellHelp Help = EBCCellHelp::None;
	bool bHelpAsked = false;
	FName Helper;
	FString HelperName;
	/** A resident, not one of the gang. */
	bool bNeighbourly = false;
	/** Seconds until they come, or until the next thing the truck does. */
	float HelpIn = 10.f;
	/** 0 on the way, 1 driving up, 2 the rope is tied, 3 pulling. */
	int32 HelpStep = 0;
	FTransform HelpLane;
	/** Locked up while they were not here: the pockets are emptied when they are. */
	bool bSearchDue = false;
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
	/** World time: fired while officers were near. */
	double FiredAtLaw = -1.0e9;
	/** One star means orders and handcuffs. Officers fire from two stars on, or at somebody who has just been firing near them. */
	bool MayBeShot(double Time) const { return Shown >= 2.f || (bLethal && Shown >= 1.f && Time - FiredAtLaw < 60.0); }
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
	/** The police come in waves: how many cars this one has, and how many of them are still to be sent. 0 cars: no wave yet. */
	int32 WaveSize = 0;
	/** World time: has just sounded the horn, and the cars that hunt go after the noise. */
	double LuredUntil = 0.0;
	int32 WaveLeft = 0;
	/** At least one car of this wave has really come. */
	bool bWaveCame = false;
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
	TWeakObjectPtr<APawn> Captor;
	float ArrestProgress = 0.f;
	double ArrestTouched = 0.0;
	double HeldSince = 0.0;
	bool bChoiceMade = false;
	bool bGaveUp = false;
	double GaveUpAt = 0.0;
	/** Seconds without an officer within reach, while one ought to be there. */
	float WaitsFor = 0.f;
	/** Seconds with the hands up and an officer near who does nothing: he cannot get here. */
	float StandOff = 0.f;
	double SafeUntil = 0.0;
	/** Sentence served, fine or bribe paid: until this day nobody takes them in for the old papers alone. A new crime ends it. */
	double SettledUntilDay = -1.0;
	/** When an officer last let them off with a word. */
	double WarnedAt = -1.0e9;

	/** The small game: a saved game says that they were in handcuffs or in a cell. As soon as they have a body they are let go, before the little jail. */
	bool bHomeDue = false;
	FName JailId;
	/** Where the cell is and which door shuts it. */
	FVector CellPlace = FVector::ZeroVector;
	uint32 CellDoor = 0;
	float SentenceLeft = 0.f;
	int32 Fine = 0;
	int32 PinsSet = 0;
	float PinProgress = 0.f;
	bool bPicking = false;
	float RoundIn = 20.f;
	double LastBribe = -1.0e9;
	FBCLawBooking Booking;
	/** The truck somebody hired for them, until it has driven off. */
	TWeakObjectPtr<APawn> HelpCar;
	double HelpCarUntil = 0.0;
	/** The sack with what was taken from them. It lies in the station until somebody picks it up. */
	TWeakObjectPtr<AActor> Evidence;
	/** After loading: where that sack lay. Zero once it is found again. */
	FVector EvidenceAt = FVector::ZeroVector;

	/** Seconds at the wheel with a wanted passenger while officers watch. */
	float SharedCarTime = 0.f;
	double NextSighting = 0.0;
	FName HauntAt;
	float HauntTime = 0.f;
	bool bHauntNoted = false;
	int32 RoadSquare = INDEX_NONE;
	FName LastPlate;
	int32 Arrests = 0;
	int32 Bribes = 0;
	int32 Escapes = 0;
	int32 OfficersKilled = 0;
	int32 CiviliansKilled = 0;

	APawn* GetPawn() const { return Pawn.Get(); }
	/** Reasons for which the law leaves this one alone: a cutscene of their own. */
	TSet<FName> SuppressedBy;

	/** A player whose connection is lost, or who is in a scene. Nobody hunts or arrests them meanwhile. */
	bool IsAway() const { return SuppressedBy.Num() > 0 || (bPlayer && !PlayerState.IsValid()); }
};

/** People the law has seen working together. Their shared heat follows each member in proportion to what they were seen doing. */
struct FBCCrewFile
{
	int32 Id = 0;
	float Heat = 0.f;
	TArray<FName> Members;
};
