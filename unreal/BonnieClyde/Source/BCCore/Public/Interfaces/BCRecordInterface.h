#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCLifeInterface.h"
#include "UObject/Interface.h"
#include "BCRecordInterface.generated.h"

/**
 * THE RECORD: what really happened. Fields and rules: docs/LEGEND.md, section "The record of deeds".
 * What anybody believes, says, prints or files about a deed is kept elsewhere and only points here by Id. Nothing in the game world may act on this record as if it knew it:
 * the law, the papers and strangers learn things through IBCWordInterface. It is for consequences that are true whether or not anybody knows why.
 */

/** Something that changed hands or was destroyed. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCDeedThing
{
	GENERATED_BODY()

	/** An item of items.json, a vehicle model, or: cash, payroll, savings, mortgages. */
	UPROPERTY(BlueprintReadWrite, Category = "Record") FName Id;
	/** What tells this one from others of its kind: a number plate, an engraving, a bank's wrapper. May be empty. */
	UPROPERTY(BlueprintReadWrite, Category = "Record") FString Mark;
	UPROPERTY(BlueprintReadWrite, Category = "Record") int32 Count = 1;
	/** Cents, when it has a price. */
	UPROPERTY(BlueprintReadWrite, Category = "Record") int32 Cents = 0;
	/** Resident id, cast id or place id. To is none when it was destroyed or nobody has it yet. */
	UPROPERTY(BlueprintReadWrite, Category = "Record") FName From;
	UPROPERTY(BlueprintReadWrite, Category = "Record") FName To;
};

/** One thing that was done. Never changed by what people say; only added to while it is still going on. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCDeedRecord
{
	GENERATED_BODY()

	/** Counts up from 1, never used twice, the same after loading. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") int32 Id = 0;
	/** What. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") EBCDeed Deed = EBCDeed::Story;
	/** A more exact word: vault_blown, mortgages_burned, car_theft. May be none. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") FName Detail;
	/** How: door con dark, and wages or notes when those were paid out or burned. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") TArray<FName> How;
	/** Who: cast ids. The first one did it, the others were in it. Empty when it was nobody of the crew. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") TArray<FName> Doers;
	/** Whom: a resident id, or none for somebody without a name of their own. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") FName Victim;
	/** Everybody who died of it, by name. Each has one, invented if need be, and keeps it. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") TArray<FString> Dead;
	/** How much: cents taken or given. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") int32 Cents = 0;
	/** Which objects. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") TArray<FBCDeedThing> Things;
	/** Where: a place of locations.json or a building, its town (one of the five, or none on the road), and the point. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") FName Place;
	UPROPERTY(BlueprintReadOnly, Category = "Record") FName Town;
	UPROPERTY(BlueprintReadOnly, Category = "Record") FVector Position = FVector::ZeroVector;
	/** When: total game hours since 1 March 1932. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") float Hours = 0.f;
	/** The mission it belonged to, or none. */
	UPROPERTY(BlueprintReadOnly, Category = "Record") FName Mission;
};

/** Id of the deed, and whether it is new. False: something was added to it (another drawer, another person dead, an object). */
DECLARE_MULTICAST_DELEGATE_TwoParams(FBCDeedChanged, int32, bool);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCRecordInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state, server only: guests get null. Saved under its own name, "record". */
class IBCRecordInterface
{
	GENERATED_BODY()

public:
	static IBCRecordInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCRecordInterface>(State->FindComponentByInterface(UBCRecordInterface::StaticClass())) : nullptr;
	}

	/** Oldest first. Beyond 45 small deeds are dropped, beyond 80 also old robberies; never one with somebody dead, an object with a mark, or a mission. Do not keep pointers across frames: keep the Id. */
	virtual const TArray<FBCDeedRecord>& GetDeeds() const = 0;
	/** Null when there is none, or it was small and long ago. */
	virtual const FBCDeedRecord* FindDeed(int32 Id) const = 0;
	/** The deed that happened here at most this many hours ago, the newest first; 0 for none. For whoever wants to add something to it. */
	virtual int32 FindRecent(FName Place, FName Doer, float WithinHours) const = 0;

	/** Something that no event tells of. BCLife writes down everything it hears from the events of the other modules by itself. Hours 0 is now. Returns the new Id. */
	virtual int32 WriteDeed(const FBCDeedRecord& Deed) = 0;
	/** An object that belongs to a deed, or a thing of it that has gone on to somebody else: the same Id and Mark changes To. */
	virtual void WriteThing(int32 DeedId, const FBCDeedThing& Thing) = 0;
	virtual void WriteHow(int32 DeedId, FName How) = 0;

	/** After every change. Not raised for what a save brings back. */
	virtual FBCDeedChanged& OnDeed() = 0;
};
