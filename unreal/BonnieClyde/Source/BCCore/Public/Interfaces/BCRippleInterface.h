#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCRippleInterface.generated.h"

/**
 * RIPPLES: what the crew has done goes on having true consequences, through wages, savings, families and things, until some of it comes back face to face. docs/RIPPLES.md.
 * Nobody in the world knows any of this from here: who did what is learned through IBCWordInterface, and what happened is in IBCRecordInterface.
 */

/** Somebody who has taken the place of a resident who is dead: the counter, the work, and whatever was promised in a mission. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCStandIn
{
	GENERATED_BODY()

	/** The resident they come after. BCLife gives them a body and a day under this id. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") FName Resident;
	/** Their own id, for whoever keeps minds or files about people: after_<resident>_2. The same person has the same id everywhere; nobody else makes successors. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") bool bFemale = false;
	/** "his cousin from Galveston". */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") FString Kin;
	/** The first thing they say to the crew. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") FString Line;
	/** 1 is family or a friend; from 2 on it is a stranger who came for the work. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") int32 Generation = 0;
	/** For the population: the same person has the same looks on every machine. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") int32 Seed = 0;
	/** False while they are still on the way: hours to days after the death. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") bool bHere = false;
};

/** What a district is like just now, because of what has been done there. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCRippleMood
{
	GENERATED_BODY()

	/** 0 to 1. Fear is after robberies and killings alike, Blood after killings only, Care after robberies: little money about. They fade in days. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") float Fear = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") float Blood = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") float Care = 0.f;
	/** What people talk about in passing: blood care need glad, or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Ripple") FName Talk;
};

/** For what no event and no record tells: a cause paid off, a gun left behind. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCRippleReport
{
	GENERATED_BODY()

	/** rob bank fire kill mug car sold gift books free */
	UPROPERTY(BlueprintReadWrite, Category = "Ripple") FName Kind;
	/** Location id, or none. */
	UPROPERTY(BlueprintReadWrite, Category = "Ripple") FName Place;
	UPROPERTY(BlueprintReadWrite, Category = "Ripple") FVector Position = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category = "Ripple") int32 Cents = 0;
	/** gun, wear or food, when that matters. */
	UPROPERTY(BlueprintReadWrite, Category = "Ripple") FName Item;
	/** Done by somebody who is not of the crew (docs/MINDS.md): the till is empty all the same, but it never comes back to the players. */
	UPROPERTY(BlueprintReadWrite, Category = "Ripple") bool bOthers = false;
};

DECLARE_MULTICAST_DELEGATE(FBCRippleChanged);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCRippleInterface : public UInterface
{
	GENERATED_BODY()
};

/** A replicated component on the game state. */
class IBCRippleInterface
{
	GENERATED_BODY()

public:
	/** Null before the world has started, and for the first moments after joining. */
	static IBCRippleInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCRippleInterface>(State->FindComponentByInterface(UBCRippleInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine
	virtual FBCRippleChanged& OnRipplesChanged() = 0;
	/** False when the resident is alive or nobody can take their place. Look at bHere before letting them speak. */
	virtual bool GetStandIn(FName ResidentId, FBCStandIn& Out) const = 0;
	/** How often a place has changed hands because of the crew, and the name of whoever has it now. 0 and empty: as it always was. */
	virtual int32 GetNewOwner(FName PlaceId, FString& OutName) const = 0;
	/** For the last page of the game: what came of it, a sentence for each thing that came back, oldest first. */
	virtual void GetEpilogue(TArray<FString>& Out) const = 0;

	/** The mood of the district around this point. False before the world has started. Not for every frame. */
	virtual bool GetMood(const FVector& At, FBCRippleMood& Out) const = 0;

	// ---- Server
	/** 1 is the usual money in drawers and safe, 0.3 the least: people who have been robbed send it away. Multiply what a robbery finds. */
	virtual float GetTakeFactor(FName PlaceId) const = 0;
	/**
	 * A stranger without a name has just been killed here: who was it? True for somebody whose family is part of the web, with name and work; that family then grieves, once the
	 * record of deeds has the same name in Dead. Ask before taking a name from the list of the dead, never for somebody who has one. The name is on that list too, with its line.
	 */
	virtual bool NameVictim(const FVector& At, FString& OutName, FString& OutWork) = 0;
	virtual void ReportRipple(const FBCRippleReport& Report) = 0;
};
