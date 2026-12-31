#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/Engine.h"
#include "Engine/NetSerialization.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCLawInterface.generated.h"

class APawn;

/** Where a person stands with the law's hands on them. */
UENUM(BlueprintType)
enum class EBCCustody : uint8
{
	Free,
	/** An officer has cuffed them. The crew can still pull them loose. */
	Held,
	/** In a cell. */
	Jailed
};

/** Ways of helping somebody who is wanted. None of these counts unless a living witness or officer sees it. */
UENUM(BlueprintType)
enum class EBCLawHelp : uint8
{
	DroveCar,
	FiredAtLaw,
	CarriedLoot,
	Revived,
	BlockedLaw,
	FreedPrisoner
};

UENUM(BlueprintType)
enum class EBCWitnessEvent : uint8
{
	Shocked,
	RunningToPhone,
	Dialling,
	LineDead,
	RidingForHelp,
	Reported,
	Silenced
};

/** What a stranger could describe afterwards: clothes, mask, car and plate. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawLook
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Law") FName Outfit;
	UPROPERTY(BlueprintReadWrite, Category = "Law") bool bMasked = false;
	UPROPERTY(BlueprintReadWrite, Category = "Law") FName CarModel;
	UPROPERTY(BlueprintReadWrite, Category = "Law") FName CarColour;
	UPROPERTY(BlueprintReadWrite, Category = "Law") FName Plate;

	bool HasCar() const { return !CarModel.IsNone() || !Plate.IsNone(); }
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCLawBody
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Law") bool bAlive = true;
	/** Bleeding out, waiting for a friend. */
	UPROPERTY(BlueprintReadWrite, Category = "Law") bool bDown = false;
	UPROPERTY(BlueprintReadWrite, Category = "Law") bool bCrouching = false;
	/** A weapon in the hand that anyone could see. */
	UPROPERTY(BlueprintReadWrite, Category = "Law") bool bWeaponOut = false;
	/** 0 invisible, 1 in plain daylight: cover, darkness and smoke lower it. */
	UPROPERTY(BlueprintReadWrite, Category = "Law") float Visibility = 1.f;
};

/** Something unlawful that happened. Server only. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCCrimeReport
{
	GENERATED_BODY()

	/** Id from the crime table: robbery, bank_robbery, gunfire, assault, murder, car_theft... Common synonyms are understood. */
	UPROPERTY(BlueprintReadWrite, Category = "Law") FName Crime;
	UPROPERTY(BlueprintReadWrite, Category = "Law") TObjectPtr<AActor> Offender = nullptr;
	UPROPERTY(BlueprintReadWrite, Category = "Law") TObjectPtr<AActor> Victim = nullptr;
	UPROPERTY(BlueprintReadWrite, Category = "Law") FVector Location = FVector::ZeroVector;
	/** 1 is ordinary. Clamped to 0.2 .. 3. */
	UPROPERTY(BlueprintReadWrite, Category = "Law") float Severity = 1.f;
	/** The robbed place, when there is one. Its telephone and alarm are used. */
	UPROPERTY(BlueprintReadWrite, Category = "Law") FName LocationId;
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
	StopPicking,
	/** Answers to the questions at the desk. */
	KeepSilent,
	TellTruth,
	TellLie,
	NameSomebody,
	/** Behind bars. */
	Talk,
	BuyBlade,
	/** To the window, and away from it. */
	Window,
	CallOut,
	/** At the window: a rope from the bars to a friend's car. */
	TieRope,
	/** No to somebody outside who wants to help. */
	StayAway
};

/** How far the papers of an arrest have come. */
UENUM(BlueprintType)
enum class EBCBookStep : uint8
{
	/** Done: there are only the bars and the clock. */
	Cell,
	Search,
	Photograph,
	Prints,
	Question
};

/** Where the law is looking for one person. Replicated to everyone, so that friends can see it. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawZone
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") FVector_NetQuantize Centre = FVector::ZeroVector;
	/** In steps of 5 metres. 0 when nobody is searching. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 Radius5 = 0;
	/** 0 .. 100. At 100 they give up. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 Progress = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bInside = false;

	float RadiusMetres() const { return Radius5 * 5.f; }
	bool operator==(const FBCLawZone& Other) const
	{
		return Centre == Other.Centre && Radius5 == Other.Radius5 && Progress == Other.Progress && bInside == Other.bInside;
	}
	bool operator!=(const FBCLawZone& Other) const { return !(*this == Other); }
};

/** What the wanted posters say. Readable by everyone. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawBulletin
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bFace = false;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FName Outfit;
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bMasked = false;
	/** Newest first, at most three. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") TArray<FBCLawLook> Cars;

	bool IsEmpty() const { return !bFace && Outfit.IsNone() && !bMasked && Cars.IsEmpty(); }
};

/** A state that remembers somebody. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawRegionMemory
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") FName Region;
	/** Tenths of a star. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 Heat10 = 0;
};

/** The words and choices shown to somebody in cuffs. Owner only. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCArrestPrompt
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bActive = false;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Officer;
	/** Cents. 0 when he cannot be bought. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") int32 BribePrice = 0;
	/** Server time at which silence counts as going quietly. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") float Deadline = 0.f;
};

/** Owner only, but the cell door itself is an actor everyone sees. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCJailState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") FName JailId;
	UPROPERTY(BlueprintReadOnly, Category = "Law") float ReleaseTime = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Law") int32 Fine = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") int32 TurnkeyPrice = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 PinsSet = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 PinsTotal = 4;
	/** 0 .. 100 of the pin being worked. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 PinProgress = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bPicking = false;
	/** Server time when the turnkey next walks past. Hands off the lock by then. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") float NextRound = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Law") EBCBookStep Step = EBCBookStep::Cell;
	/** Server time at which silence is taken for an answer. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") float AskUntil = 0.f;
	/** What was said last. Only the prisoner gets this. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Words;
	/** What there is to say: names of places and of a person. Empty when there is nothing of the kind. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Truth;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Lie;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Friend;
	/** The neighbour has something to sell. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bOffer = false;
	/** Standing at the window: there the view is, and that way it looks. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bWindow = false;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FVector_NetQuantize WindowAt = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY(BlueprintReadOnly, Category = "Law") float WindowYaw = 0.f;
	/** A friend stands outside and keeps watch: the lock goes faster. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bWatched = false;
	/** At the window, with a friend's car close enough for a rope. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bCar = false;
	/** Somebody the computer plays is on the way to help. Empty when nobody is, or when it is too late to say no. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Helper;
};

/** A telephone line that is down, and when the lineman comes. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawCutLine
{
	GENERATED_BODY()

	/** A location id, or trunk_<town> for the wire out of a town. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") FName Key;
	/** Day plus fraction of a day. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") float RepairDay = 0.f;
};

/** Somebody on their way to a telephone. Seen by all players as a marker. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawCall
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") TObjectPtr<AActor> Witness = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FVector_NetQuantize Location = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FName Phone;
	UPROPERTY(BlueprintReadOnly, Category = "Law") EBCWitnessEvent Stage = EBCWitnessEvent::Shocked;
	/** It is about a player, and not about one of the other crooks in the world. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") bool bPlayers = false;
};

/** A bell that rings on a wall. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawAlarm
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FVector_NetQuantize Location = FVector::ZeroVector;
	/** Server time. Entries stay in the list after it. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") float Until = 0.f;
};

/** One town's verdict on one outlaw. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCTownVerdict
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") FName Town;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FName OutlawId;
	/** -100 hated .. 100 loved. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") int32 Opinion = 0;
	/** 0 .. 100, how much they talk about them. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") uint8 Fame = 0;
};

/** The last few things the law said, so that a late joiner sees why things are as they are. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLawNotice
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Law") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Speaker;
	UPROPERTY(BlueprintReadOnly, Category = "Law") FString Text;
	/** None for everybody, or the outlaw it concerns. */
	UPROPERTY(BlueprintReadOnly, Category = "Law") FName About;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawSuspectInterface : public UInterface
{
	GENERATED_BODY()
};

/** On any pawn the law may chase: player characters and gang companions (or on one of their components). */
class BCCORE_API IBCLawSuspectInterface
{
	GENERATED_BODY()

public:
	/** Companions return their cast id. Players may return None: the player state's CastId is used. */
	virtual FName GetOutlawId() const { return NAME_None; }
	/** Outfit and mask. The car is read from GetLawVehicle. */
	virtual FBCLawLook GetLawLook() const { return FBCLawLook(); }
	virtual FBCLawBody GetLawBody() const { return FBCLawBody(); }
	virtual AActor* GetLawVehicle() const { return nullptr; }
	/** Server. Put the pawn out of any car at once. */
	virtual void LeaveVehicleForLaw() {}
	/** Server. While Held: stand still in the cuffed pose, weapons away. Jailed people may walk about their cell. */
	virtual void OnCustodyChanged(EBCCustody Custody) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawVehicleInterface : public UInterface
{
	GENERATED_BODY()
};

/** On every car (or one of its components). The law reads its description and drives its own cars through this. */
class BCCORE_API IBCLawVehicleInterface
{
	GENERATED_BODY()

public:
	/** Fill CarModel, CarColour and Plate. */
	virtual void GetVehicleLook(FBCLawLook& Look) const {}
	virtual bool IsVehicleStolen() const { return false; }
	/** Engine alive, not burning, at most two flat tyres, not under water. */
	virtual bool IsVehicleDriveable() const { return true; }
	virtual APawn* GetVehicleDriver() const { return nullptr; }
	virtual void GetVehicleOccupants(TArray<APawn*>& Out) const {}
	/** Seat 0 is the driver. Server only. */
	virtual int32 GetSeatCount() const { return 4; }
	virtual bool SeatLawPawn(APawn* Pawn, int32 Seat) { return false; }
	virtual void UnseatLawPawn(APawn* Pawn) {}
	/** Server, every tick while an officer drives. Throttle -1 .. 1 (negative reverses), Steer -1 left .. 1 right, Brake 0 .. 1. */
	virtual void SetLawDriveInput(float Throttle, float Steer, float Brake, bool bHandbrake) {}
	virtual void SetSiren(bool bOn) {}
	/** Server. A nail board has caught the wheel nearest to this point. */
	virtual void BurstTyreNear(const FVector& Point) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawWitnessInterface : public UInterface
{
	GENERATED_BODY()
};

/** On townspeople and other lawmen. Pawns without it still count as witnesses, with ordinary nerve. */
class BCCORE_API IBCLawWitnessInterface
{
	GENERATED_BODY()

public:
	/** Awake, alive and free to talk. False while cowering at gunpoint, tied up or already silenced. */
	virtual bool CanWitness() const { return true; }
	/** Officers and guards who are not run by BCLaw. */
	virtual bool IsLawman() const { return false; }
	/** 0 looks away, 1 would run a mile to a telephone. */
	virtual float GetWitnessNerve() const { return 0.5f; }
	/** Server. Start running there. Return false to let the law system count the time instead. */
	virtual bool RunToPhone(const FVector& Location) { return false; }
	virtual void OnWitnessEvent(EBCWitnessEvent Event) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawCrowdInterface : public UInterface
{
	GENERATED_BODY()
};

/** Implemented once, by a component on the game state, so that people who are only Mass entities can be witnesses. */
class BCCORE_API IBCLawCrowdInterface
{
	GENERATED_BODY()

public:
	/** Return an actor for every person near this point, turning entities into actors where needed. At most Max. */
	virtual void GatherWitnesses(const FVector& Location, float Radius, int32 Max, TArray<AActor*>& Out) {}
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawPlayerInterface : public UInterface
{
	GENERATED_BODY()
};

DECLARE_MULTICAST_DELEGATE(FBCLawChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FBCLawNoticeAdded, const FBCLawNotice&);

/**
 * One player's standing with the law, for the interface: a replicated component on the player state.
 * The first group is known for every player; the second only on the machine of the player it belongs to.
 */
class BCCORE_API IBCLawPlayerInterface
{
	GENERATED_BODY()

public:
	/** Null for the first moments after joining: ask again. */
	static IBCLawPlayerInterface* Get(const APlayerState* Player)
	{
		return Player ? Cast<IBCLawPlayerInterface>(Player->FindComponentByInterface(UBCLawPlayerInterface::StaticClass())) : nullptr;
	}

	/** Every machine, whenever something below changes. */
	virtual FBCLawChanged& OnLawChanged() = 0;

	// ---- Everyone
	/** 0 .. 5 stars, fractional. */
	virtual float GetStars() const = 0;
	/** Shared with the people the law connects with them. */
	virtual float GetCrewStars() const = 0;
	/** Same number: same crew file. 0 for none. */
	virtual int32 GetCrewId() const = 0;
	virtual bool IsSeen() const = 0;
	virtual bool IsShootOnSight() const = 0;
	virtual const FBCLawZone& GetZone() const = 0;
	virtual EBCCustody GetCustodyState() const = 0;
	/** Dollars. */
	virtual int32 GetBounty() const = 0;

	// ---- Owner
	virtual const FBCLawBulletin& GetBulletin() const = 0;
	virtual const TArray<FBCLawRegionMemory>& GetMemory() const = 0;
	/** 0 .. 1: how close somebody is to placing the face. */
	virtual float GetRecognition() const = 0;
	/** 0 .. 1 while an officer has hold of them. */
	virtual float GetArrestProgress() const = 0;
	virtual const FBCArrestPrompt& GetArrestPrompt() const = 0;
	virtual const FBCJailState& GetJail() const = 0;
	/** The nearest lawman who is out for them, by ear. False when there is none. Bearing in degrees, 0 north, 90 east. */
	virtual bool GetLawWarning(float& OutMetres, float& OutBearing) const = 0;

	virtual void RequestSurrender() = 0;
	virtual void RequestArrestChoice(EBCArrestChoice Choice) = 0;
	virtual void RequestJailChoice(EBCJailChoice Choice) = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLawInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * The law service: a replicated component on the game state. Get it with IBCLawInterface::Get(this).
 * Functions marked Server do nothing on clients; the readers work everywhere, for late joiners too.
 */
class BCCORE_API IBCLawInterface
{
	GENERATED_BODY()

public:
	static IBCLawInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
		const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
		if (GameState)
		{
			for (UActorComponent* Component : GameState->GetComponents())
			{
				if (IBCLawInterface* Law = Cast<IBCLawInterface>(Component))
				{
					return Law;
				}
			}
		}
		return nullptr;
	}

	// ---- Server: tell the law what happened
	virtual void ReportCrime(const FBCCrimeReport& Report) {}
	virtual void ReportHelp(AActor* Helper, AActor* Helped, EBCLawHelp Help) {}
	/** Anything people will talk about, good or bad. Sympathy -1 .. 1, Weight 0 .. 3. */
	virtual void SpreadRumour(FName OutlawId, FName Deed, float Sympathy, float Weight, const FVector& Where) {}
	/** Word has reached a town: called by whoever carries it (IBCWordInterface), once for each town and name. bHome: it happened there. */
	virtual void HearRumour(FName Town, FName OutlawId, FName Deed, float Sympathy, float Weight, bool bHome) {}
	/** The men who search for somebody are told that they are somewhere else. Trust 0 to 1. */
	virtual void Misdirect(FName OutlawId, const FVector& Where, float Trust) {}
	virtual bool SilenceWitness(AActor* Witness) { return false; }
	virtual bool CutPhoneLine(AActor* By, FName LineKey) { return false; }
	/** A player went to bed here. Hamer pays attention. */
	virtual void NotifySleep(const APlayerState* Player, FName LocationId) {}

	// ---- Server: missions and other systems
	virtual void SetHeat(const APlayerState* Player, float Stars) {}
	virtual void ClearHeat(const APlayerState* Player) {}
	/** Cutscenes and scripted scenes: nobody sees, searches or records Who. Null stands for everybody. Counted by reason: every reason must be lifted again. */
	virtual void SetSuppressed(FName Reason, bool bSuppressed, const APlayerState* Who = nullptr) {}
	/** Agency: marshal, deputy, state, ranger, posse or guard. They hunt whoever is wanted and leave afterwards. */
	virtual void SpawnPolice(FName Agency, const FVector& Near, int32 Cars) {}
	/** Somebody who lies there and is not helped in time. True: the police were near and have taken them to a cell, alive. */
	virtual bool CarryToCell(APawn* Helpless) { return false; }
	virtual FString ExportSave() const { return FString(); }
	virtual bool ImportSave(const FString& Json) { return false; }

	// ---- Everywhere
	/** 0 .. 5 stars, fractional. */
	virtual float GetHeat(const APlayerState* Player) const { return 0.f; }
	virtual EBCCustody GetCustody(const APlayerState* Player) const { return EBCCustody::Free; }
	/** Wanted here and now. False for an innocent standing next to a wanted friend. */
	virtual bool IsWanted(const AActor* Actor) const { return false; }
	virtual bool IsPhoneWorking(FName LocationId) const { return true; }
	/** What a town thinks of somebody, -1 hates to 1 loves. Dallas, west_dallas, joplin, gibsland, boise_city. */
	virtual float GetOpinion(FName OutlawId, FName TownId) const { return 0.f; }
	/** 0 not on the case .. 5 waiting for you. */
	virtual int32 GetHunterStage() const { return 0; }
	/** Where Hamer expects somebody, once he is that close. */
	virtual FName GetHunterExpects() const { return NAME_None; }
	/** People on their way to a telephone. */
	virtual const TArray<FBCLawCall>& GetCalls() const = 0;
	virtual const TArray<FBCLawCutLine>& GetCutLines() const = 0;
	/** Bells to ring, for whoever plays the sound: until Until, also for somebody who joins in between. */
	virtual const TArray<FBCLawAlarm>& GetAlarms() const = 0;
	/** What each town thinks of each outlaw it has heard of. */
	virtual const TArray<FBCTownVerdict>& GetVerdicts() const = 0;
	/** Something in the lists above changed. Every machine. */
	virtual FBCLawChanged& OnWorldLawChanged() = 0;
	/** Each new line of the dispatcher and so on, once, on every machine. Show it if About is none or the local player's cast id. */
	virtual FBCLawNoticeAdded& OnLawNotice() = 0;
	/** The state at this point: texas, oklahoma, missouri, arkansas or louisiana. */
	virtual FName GetRegion(const FVector& Location) const { return NAME_None; }
};

namespace BCLaw
{
	/** The interface on the actor itself, or on the first component that has it. */
	template <class TInterface>
	TInterface* Find(AActor* Actor)
	{
		if (!IsValid(Actor))
		{
			return nullptr;
		}
		if (TInterface* Direct = Cast<TInterface>(Actor))
		{
			return Direct;
		}
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (TInterface* Found = Cast<TInterface>(Component))
			{
				return Found;
			}
		}
		return nullptr;
	}
}
