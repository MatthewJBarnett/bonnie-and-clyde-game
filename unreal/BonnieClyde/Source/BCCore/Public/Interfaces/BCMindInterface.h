#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCLifeInterface.h"
#include "UObject/Interface.h"
#include "BCMindInterface.generated.h"

class ABCPlayerState;
class APawn;

/**
 * MINDS: people who want something, decide for themselves and live with it, near players or far away. docs/MINDS.md.
 * Residents, some two dozen criminals, and strangers a player has dealt with. What they know has reached them (IBCWordInterface, or their own eyes); what is told here about them is the truth, so
 * nobody in the game world may act on it: it is for prompts, tills, talk and tests.
 */

/** One person as they are now. Server only. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCMindView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Mind") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "Mind") FString Name;
	/** Has crossed the line: lives off what is not theirs. */
	UPROPERTY(BlueprintReadOnly, Category = "Mind") bool bCrook = false;
	/** free jail dead gone */
	UPROPERTY(BlueprintReadOnly, Category = "Mind") FName State;
	/** Ids in src/content/minds: what they want, and what they are doing for it now. None while they rest or do an ordinary day's work. */
	UPROPERTY(BlueprintReadOnly, Category = "Mind") FName Ambition;
	UPROPERTY(BlueprintReadOnly, Category = "Mind") FName Doing;
	/** Where that is, a place of locations.json; none at home. */
	UPROPERTY(BlueprintReadOnly, Category = "Mind") FName Place;
	/** On the way or there, until this hour (total game hours). */
	UPROPERTY(BlueprintReadOnly, Category = "Mind") float Until = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Mind") int32 Cents = 0;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCMindInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state of the server. Guests get null. */
class IBCMindInterface
{
	GENERATED_BODY()

public:
	static IBCMindInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCMindInterface>(State->FindComponentByInterface(UBCMindInterface::StaticClass())) : nullptr;
	}

	// ---- Who
	/** By mind or resident id. After a death the same resident id means whoever has taken their place. */
	virtual bool GetMind(FName Id, FBCMindView& Out) const = 0;
	/** Errands of residents that their routine does not know: where BCLife should think of them until Until. False: the routine holds. */
	virtual bool GetErrand(FName ResidentId, FName& OutPlace, FName& OutDo, float& OutUntil) const = 0;

	// ---- For BCLife's conversations: the extra answers of a resident who wants something, and what they say to them. Opinion as in BCLife, -100 to 100.
	virtual void AddTalkOptions(FName ResidentId, const ABCPlayerState* Player, float Opinion, TArray<FBCLifeOption>& Out) const = 0;
	/** False when the option is not one of ours. */
	virtual bool ChooseTalkOption(FName ResidentId, ABCPlayerState* Player, FName Option, float Opinion, FString& OutAnswer) = 0;

	// ---- For BCEconomy
	/** 0 to 1: how much of the usual money is left in the till or the safe, after what people other than players took. */
	virtual float GetTill(FName PlaceId) const = 0;
	/** Hours since somebody else robbed this place; negative when nobody did lately. */
	virtual float GetHoursSinceRobbed(FName PlaceId) const = 0;

	// ---- For BCInteraction and the searching of cars and coats: something that tells what they were about. Empty when there is nothing.
	virtual FString GetBelongings(const AActor* Person) const = 0;
	/** The same for the car one of them came in, with the things (items.json) they need for it. False for anybody else's car. */
	virtual bool GetCarThings(const AActor* Car, FString& OutNote, TArray<FName>& OutThings) const { return false; }

	// ---- For BCRipple: somebody who has the money, the nerve and the wish to take a dead man's shop. None: invent somebody. TakePlace makes it theirs.
	virtual FName FindHeir(FName PlaceId) const = 0;
	virtual void TakePlace(FName PlaceId, FName MindId) = 0;

	// ---- For BCLaw: an officer has put handcuffs on this person. BCAI leads them away and removes them once no player sees them: give the body no order and no life span.
	virtual void Arrested(const AActor* Person) = 0;
};
