#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCFilmInterface.generated.h"

class APlayerState;

/**
 * Film, negatives and prints. Each is a thing in a pocket, a stash, a sack or on the ground, moved by the economy like any other; its number says which one it is:
 * film_exposed_12 is roll 12, photo_negatives_12 its negatives, photo_print_123 is picture 3 of roll 12. What is on it is known here only.
 */
namespace BCFilm
{
	inline FName Numbered(const TCHAR* Base, int32 Number) { return FName(Base, NAME_EXTERNAL_TO_INTERNAL(Number)); }
	/** -1 when the name has no number. */
	inline int32 NumberOf(FName Item) { return Item.GetNumber() == NAME_NO_NUMBER_INTERNAL ? INDEX_NONE : NAME_INTERNAL_TO_EXTERNAL(Item.GetNumber()); }
	/** The name without its number: the row of items.json. */
	inline FName BaseOf(FName Item) { return FName(Item, NAME_NO_NUMBER_INTERNAL); }
}

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCFilmInterface : public UInterface
{
	GENERATED_BODY()
};

/** On the game state, implemented by BCMinigames. */
class IBCFilmInterface
{
	GENERATED_BODY()

public:
	/** Null before the world has started. */
	static IBCFilmInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCFilmInterface>(State->FindComponentByInterface(UBCFilmInterface::StaticClass())) : nullptr;
	}

	// ---- Any machine
	/** A roll, a strip of negatives, a print, or what one needs to develop them: Use belongs to this module. */
	virtual bool IsFilm(FName Item) const = 0;
	/** What can be seen on it now: a print shows everything, a roll nothing. */
	virtual FString Describe(FName Item) const = 0;

	// ---- Server
	/** "Use" in the pocket. Opens a choice for the player. */
	virtual bool UseItem(APlayerState* Player, FName Item, FString& OutText) = 0;
	/**
	 * The law has it now. Shelf: where the bag with it lies, in the building of the office; if nobody steals it back before it has been developed, that office learns what is on it.
	 * Found: a place of locations.json where it was found, or none for a pocket.
	 */
	virtual void Seized(FName Item, const FVector& Shelf, FName Found) = 0;
	/** Everything of this kind that hangs on the walls of a place comes down with the search. */
	virtual void SearchWalls(FName Place, TArray<FName>& Out) = 0;
};
