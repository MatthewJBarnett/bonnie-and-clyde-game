#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "UObject/Interface.h"
#include "BCLifeInterface.generated.h"

class APawn;

/** What people talk about. */
class APlayerState;

UENUM(BlueprintType)
enum class EBCDeed : uint8
{
	Robbery,
	BankRobbery,
	Mugging,
	Assault,
	Murder,
	OfficerKilled,
	Arson,
	Explosion,
	RunOver,
	HostageTaken,
	/** A hostage was let go unharmed. */
	HostageFreed,
	/** Money or goods given to somebody who needed them. */
	Kindness,
	Favour,
	Threat,
	Escape,
	Arrest,
	/** Somebody has been talking to the law. Only friends pass this on. */
	Informer,
	/** The law came because somebody told it where to look. */
	Betrayal,
	/** A finished mission that has a story in missions.json. */
	Mission,
	/** Written by another system: PublishStory. */
	Story
};

/** One place that is no longer as it was. Places without a record are ordinary. Replicated to everyone. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCPlaceState
{
	GENERATED_BODY()

	/** An id from locations.json. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Id;
	/** Not serving anybody: robbed today, in mourning, out of business. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bShut = false;
	/** Boards over window and door: no business until they come down. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bBoarded = false;
	/** The owner has hired somebody with a gun. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bGuarded = false;
	/** A black shell. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bBurnt = false;
	/** A wreath on the door. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bMourning = false;
	/** They owe the gang something: a lamp in the window. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bGrateful = false;
	/** The keeper is dead or gone and somebody else stands behind the counter. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bNewKeeper = false;
	/** 100 is the ordinary price. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") uint8 PricePercent = 100;
	UPROPERTY(BlueprintReadOnly, Category = "Life") uint8 RobbedTimes = 0;

	bool IsOrdinary() const
	{
		return !bShut && !bBoarded && !bGuarded && !bBurnt && !bMourning && !bGrateful && !bNewKeeper && PricePercent == 100 && RobbedTimes == 0;
	}
	bool operator==(const FBCPlaceState& Other) const
	{
		return Id == Other.Id && bShut == Other.bShut && bBoarded == Other.bBoarded && bGuarded == Other.bGuarded && bBurnt == Other.bBurnt && bMourning == Other.bMourning
			&& bGrateful == Other.bGrateful && bNewKeeper == Other.bNewKeeper && PricePercent == Other.PricePercent && RobbedTimes == Other.RobbedTimes;
	}
	bool operator!=(const FBCPlaceState& Other) const { return !(*this == Other); }
};

/** Something worth talking about. Server only: ReportDeed. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCDeedReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Life") EBCDeed Deed = EBCDeed::Kindness;
	/** The player or gang member who did it. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") TObjectPtr<AActor> Doer = nullptr;
	/** Used when Doer is null. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") FName CastId;
	/** The person it was done to, if there is a body. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") TObjectPtr<AActor> Person = nullptr;
	/** Or the resident's id. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") FName Resident;
	/** A place from locations.json. None: the nearest one within 60 m of Position. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") FName Place;
	UPROPERTY(BlueprintReadWrite, Category = "Life") FVector Position = FVector::ZeroVector;
	/** Cents taken or given. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") int32 Cents = 0;
	/** 1 is ordinary, 3 is the talk of the state. */
	UPROPERTY(BlueprintReadWrite, Category = "Life") float Weight = 1.f;
};

/** A story as it is printed. Built on each machine from replicated facts. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCNewsStory
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Life") FString Headline;
	UPROPERTY(BlueprintReadOnly, Category = "Life") FString Body;
	/** Name of the newspaper, such as The Dallas Dispatch. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") FString Paper;
	/** The day it was printed, counted from 1 March 1932. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") int32 Day = 0;
	/** 0 to 100. The first story of a page has the highest. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") int32 Importance = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Life") EBCDeed Deed = EBCDeed::Story;
	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Place;
};

/** One thing the player can say or do in a conversation. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLifeOption
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Life") FString Label;
	/** Shown greyed out when false, with the reason in the label. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bEnabled = true;
};

/** The conversation a player is having. Sent to that player only. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLifeTalk
{
	GENERATED_BODY()

	/** None when nobody is talking. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Resident;
	UPROPERTY(BlueprintReadOnly, Category = "Life") TObjectPtr<APawn> Person = nullptr;
	UPROPERTY(BlueprintReadOnly, Category = "Life") FString Line;
	UPROPERTY(BlueprintReadOnly, Category = "Life") TArray<FBCLifeOption> Options;
	/** Changes with every line; send it back with the choice. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") uint8 Serial = 0;
};

/** A resident this player has met. Sent to that player only. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLifeAcquaintance
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Resident;
	/** -100 hates to 100 would die for you. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") int32 Opinion = 0;
	/** Has asked for something and is still waiting. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bFavourOpen = false;
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bFavourDone = false;
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bDead = false;
	/** None, or why they are not here: jail left visit. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Away;
	/** Would hide this player now. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bWouldHide = false;
	/** A friend has warned this player about them. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bInformer = false;

	bool operator==(const FBCLifeAcquaintance& Other) const
	{
		return Resident == Other.Resident && Opinion == Other.Opinion && bFavourOpen == Other.bFavourOpen && bFavourDone == Other.bFavourDone && bDead == Other.bDead && Away == Other.Away
			&& bWouldHide == Other.bWouldHide && bInformer == Other.bInformer;
	}
};

/** A secret this player has learnt. The text is in residents.json: GetSecretText. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLifeSecret
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Life") FName Resident;
	/** Stash emptied, blackmail collected. */
	UPROPERTY(BlueprintReadOnly, Category = "Life") bool bUsed = false;

	bool operator==(const FBCLifeSecret& Other) const { return Id == Other.Id && Resident == Other.Resident && bUsed == Other.bUsed; }
};

DECLARE_MULTICAST_DELEGATE(FBCLifeChanged);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLifePlayerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * One player's dealings with the residents: a replicated component on the player state, for the interface and for prompts.
 * Requests go to the server, which checks distance, money and state again.
 */
class IBCLifePlayerInterface
{
	GENERATED_BODY()

public:
	/** Null for the first moments after joining: ask again. */
	static IBCLifePlayerInterface* Get(const APlayerState* Player)
	{
		return Player ? Cast<IBCLifePlayerInterface>(Player->FindComponentByInterface(UBCLifePlayerInterface::StaticClass())) : nullptr;
	}

	/** Owner. Called whenever something below changes. */
	virtual FBCLifeChanged& OnLifeChanged() = 0;
	virtual const FBCLifeTalk& GetTalk() const = 0;
	virtual const TArray<FBCLifeAcquaintance>& GetAcquaintances() const = 0;
	virtual const TArray<FBCLifeSecret>& GetSecrets() const = 0;
	/** The resident who is hiding this player, or none. */
	virtual FName GetHiddenBy() const = 0;

	virtual void RequestTalk(APawn* Person) = 0;
	virtual void RequestOption(FName Option) = 0;
	virtual void RequestEndTalk() = 0;
	/** Come out of hiding. */
	virtual void RequestComeOut() = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCLifeInterface : public UInterface
{
	GENERATED_BODY()
};

/** Named residents and the places they look after. A replicated component on the game state. Functions marked Server do nothing on clients. */
class IBCLifeInterface
{
	GENERATED_BODY()

public:
	/** Null before the world has started. */
	static IBCLifeInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCLifeInterface>(State->FindComponentByInterface(UBCLifeInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine
	/** Called when a place, the news or the fate of a resident changed. */
	virtual FBCLifeChanged& OnWorldChanged() = 0;
	/** False, and an ordinary state, when nothing has happened there. */
	virtual bool GetPlaceState(FName PlaceId, FBCPlaceState& Out) const = 0;
	/** The usual hours of its trade and what has happened to it. Places that never close are always open. */
	virtual bool IsPlaceOpen(FName PlaceId) const = 0;
	/** 1 is ordinary. */
	virtual float GetPriceFactor(FName PlaceId) const = 0;
	virtual bool IsResident(FName ResidentId) const = 0;
	virtual bool IsResidentDead(FName ResidentId) const = 0;
	virtual FString GetResidentName(FName ResidentId) const = 0;
	/** Their body if they are near enough to have one on this machine. */
	virtual APawn* FindResident(FName ResidentId) const = 0;
	/** The living resident who works there; on the server only while they are really on duty. Nobody else should stand behind that counter then. None: put an ordinary clerk there. */
	virtual FName GetKeeper(FName PlaceId) const = 0;
	virtual FString GetSecretText(FName SecretId) const = 0;
	/** Stories of the last days, newest day first and most important first. PaperTown: dallas, joplin, gibsland, boise_city, or none for all. */
	virtual void GetNews(FName PaperTown, int32 Max, TArray<FBCNewsStory>& Out) const = 0;
	/** Short spoken items for the radio, newest first. They are on the air hours before the papers have them. */
	virtual void GetRadioLines(int32 Max, TArray<FString>& Out) const = 0;

	// ---- Server: people
	/** A player pressed Talk on Person. False when it is not a resident: let the ordinary people system answer. */
	virtual bool TalkTo(APawn* Person, APawn* By) = 0;
	/**
	 * The one living body of a resident, for a mission: created at At when they have none, otherwise the person who is already walking about.
	 * Their routine stops until ReturnResident with the same Reason. Null when dead, or borrowed by somebody else.
	 */
	virtual APawn* BorrowResident(FName ResidentId, FName Reason, const FTransform& At) = 0;
	virtual void ReturnResident(FName ResidentId, FName Reason) = 0;
	/** Server. "Try again": what killed them has not happened. */
	virtual void BringBack(FName ResidentId) {}
	virtual float GetOpinion(FName ResidentId, FName CastId) const = 0;
	/** Delta in points out of 100. */
	virtual void AddOpinion(FName ResidentId, FName CastId, float Delta) = 0;
	/**
	 * Out of this world for a while. Why: jail, left, visit. Hours 0: for good. Hours below 0: they come home now. They go once nobody sees it; their chair stays empty, somebody else stands at
	 * the counter, and the paper of their town has a few lines. False for those the story needs. A resident whose mind (IBCMindInterface::GetMind) is in state jail or gone is sent away without this.
	 */
	virtual bool SetAway(FName ResidentId, float Hours, FName Why) { return false; }
	/** None when they are here, otherwise jail, left or visit. */
	virtual FName GetAway(FName ResidentId) const { return NAME_None; }
	/** The economy lends its pockets so that favours can ask for and give things: how many somebody has, and a change to that which returns whether it was done. */
	virtual void SetItemAccess(TFunction<int32(const APlayerState*, FName)> Count, TFunction<bool(APlayerState*, FName, int32)> Change) {}
	/** Something worth talking about. Those who could see it remember it, and tell others. Crimes known to combat, the AI and the law arrive by themselves. */
	virtual void ReportDeed(const FBCDeedReport& Report) = 0;
	/** The player slept, or left the car, at this place. Neighbours notice. */
	virtual void NotifyLodging(const APlayerState* Player, FName PlaceId) = 0;
	/** Lives change after some missions, and the papers print the mission's story. */
	virtual void NotifyMissionDone(FName MissionId, FName CastId) = 0;

	// ---- Server: places. Hours are game hours; 0 takes the change back at once
	virtual void ShutPlace(FName PlaceId, float Hours) = 0;
	virtual void BoardPlace(FName PlaceId, float Hours) = 0;
	virtual void GuardPlace(FName PlaceId, float Hours) = 0;
	virtual void BurnPlace(FName PlaceId, float Hours) = 0;
	/** Somebody paid for the repairs, or a mission wants it whole. */
	virtual void RestorePlace(FName PlaceId) = 0;
	/** Prices there from now on: 1 is ordinary. A mission or an encounter changed how the keeper sees the gang. */
	/** Several may have a say: the factors of all sources are multiplied. 1 takes one's own away. */
	virtual void SetPriceFactor(FName PlaceId, float Factor, FName Source = TEXT("mission")) {}
	/** Whoever builds the interiors: a seat, a counter, a bed. Activity: sit work sleep talk cook drink pray ... Z on the floor, facing the way the person looks. */
	virtual void RegisterSpot(FName PlaceId, FName Activity, const FTransform& Spot) = 0;

	// ---- Server: other systems
	/** Paper: the town of the newspaper, or none for all. Importance 0 to 100. */
	virtual void PublishStory(const FString& Headline, const FString& Body, FName PaperTown, int32 Importance) = 0;
	virtual FString ExportSave() const = 0;
	virtual bool ImportSave(const FString& Json) = 0;
};
