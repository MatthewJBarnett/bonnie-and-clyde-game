#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCMissionsInterface.generated.h"

class AActor;
class APlayerController;
class APlayerState;

/** What a mission is doing for one player. Built on each machine from replicated state. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCMissionView
{
	GENERATED_BODY()

	/** None when this player is in no mission and no encounter. */
	UPROPERTY(BlueprintReadOnly, Category = "Missions") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Missions") FString Title;
	/** goto, sneak, race, cutscene... the stage types of docs/ARCHITECTURE.md. */
	UPROPERTY(BlueprintReadOnly, Category = "Missions") FName StageType;
	UPROPERTY(BlueprintReadOnly, Category = "Missions") FString Objective;
	/** explore, tension, chase, shootout, sorrow, romance, town, speakeasy, finale, blues, newsreel, or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Missions") FName Music;
	UPROPERTY(BlueprintReadOnly, Category = "Missions") bool bStory = false;
	UPROPERTY(BlueprintReadOnly, Category = "Missions") bool bEncounter = false;
	/** This player is watching a scene: no controls, no danger. */
	UPROPERTY(BlueprintReadOnly, Category = "Missions") bool bInCutscene = false;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCMissionsInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Missions, encounters and collectibles: a replicated component on the game state. Functions marked Server do nothing on clients.
 * The interface module does not need this: the same component is an IBCUIProvider.
 */
class IBCMissionsInterface
{
	GENERATED_BODY()

public:
	/** Null before the world has started. */
	static IBCMissionsInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCMissionsInterface>(State->FindComponentByInterface(UBCMissionsInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine
	/** False when the player is in no mission. */
	virtual bool GetMissionView(const APlayerState* Player, FBCMissionView& Out) const = 0;
	virtual bool IsMissionDone(FName MissionId) const = 0;
	/** 0 to 100: how well known the gang is, and how well liked. */
	virtual float GetFame() const = 0;
	virtual float GetSympathy() const = 0;
	/** True while a mission keeps this actor for itself: do not clean it up, sell it or send it home. Right on the server only. */
	virtual bool IsMissionActor(const AActor* Actor) const = 0;
	/** A running mission has this place (a location id) for itself: it brings the people who work there. */
	virtual bool HoldsPlace(FName Place) const { return false; }
	/** Such a place lets customers in from seven in the morning to eight in the evening, whatever the sign on the door says. */
	virtual bool KeepsOpen(FName Place) const { return false; }
	/** The mission is at, or leads straight up to, the moment when this place is robbed. Until then a place it holds cannot be robbed. */
	virtual bool WantsRobbery(FName Place) const { return false; }
	/** Somebody has just died there, or it is a sad moment: nobody chats, and no advice appears. Warnings are still called. */
	virtual bool IsHushed(const FVector& Where) const { return false; }
	/** The small game: this player's job is a fight with criminals who stand near. The police do not count those shots. Right on the server only. */
	virtual bool IsFightingCrooks(const AActor* Shooter) const { return false; }
	/** Somebody of this player's job is talking and the job waits for it: Space and a click mean "go on" now, not a jump and not a blow. */
	virtual bool IsListening(const APlayerState* Player) const { return false; }

	/** Somebody who has a job to offer, or who is just explaining one. Nobody shoots them by accident. */
	virtual bool IsGiver(const AActor* Actor) const { return false; }

	// ---- Server
	/** Starts it for By and the friends close to them. False when it is not available now. */
	virtual bool StartMission(FName MissionId, APlayerState* By) = 0;
	/** Free roam changes these too: gifts, robberies, newspaper stories. */
	virtual void AddFame(float Points) = 0;
	virtual void AddSympathy(float Points) = 0;
	/** Story facts, shared by all missions. An empty value or "false" clears it. */
	virtual void SetFlag(FName Flag, const FString& Value) = 0;
	virtual FString GetFlag(FName Flag) const = 0;
	/** No new encounters while any Source asks for it: minigames, long robberies. */
	virtual void SetEncountersBlocked(FName Source, bool bBlocked) = 0;
	/** Any machine: day of the calendar on which the next chapter opens, when it is only the date that is missing. INDEX_NONE: nothing to wait for. */
	virtual int32 GetNextStoryDay() const { return INDEX_NONE; }
	/** The very last chapter lies outside the calendar. While it is next, this is its date and the clock shows it. Else empty. */
	virtual FString GetRememberedDate() const { return FString(); }
	/** Any machine, while the calendar waits for a chapter: which one, and how to start it. Else empty. */
	virtual FString GetDateNote() const { return FString(); }
	/** Everything a saved game needs, also the running mission at its last checkpoint. ImportSave ends what is running and continues from there. */
	virtual FString ExportSave() const = 0;
	virtual bool ImportSave(const FString& Json) = 0;
};
