#pragma once

#include "CoreMinimal.h"

class ABCNPCCharacter;
class APawn;

/** What matters for lines that fit only sometimes: the "when" of src/content/dialogue_barks/_kit.js. */
struct FBCBarkScene
{
	FName Town;
	/** Type in locations.json of the place somebody stands at, or none. */
	FName PlaceType;
	/** rain duststorm fog snow heat storm, or none. */
	FName Weather;
	FName Season;
	/** man or woman, old young or grown, and the look: farmer worker banker hobo waitress preacher woman_country and so on. */
	TSet<FName> Who;
	bool bMorning = false;
	bool bNight = false;
	/** YYYY-MM of the story calendar. */
	FString Month;
	/** hunted hurt broke flush. Only for players. */
	TSet<FName> Moods;
	/** Cast ids within earshot, the speaker left out. */
	TSet<FName> Near;
};

/** What people say when something happens. */
namespace BCBarks
{
	/** Empty when this kind of person has nothing to say about it, or has said it all lately. bAnswer: somebody has asked, so there is always a word. Words replace {o}, {n} and so on. */
	FString Pick(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words = TMap<FString, FString>(), bool bAnswer = false);
	/** For whoever is spoken to: never empty. What fits the event, else a greeting, else what this kind of person says anyway, else a plain word. Recorded lines come first. */
	FString Answer(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words = TMap<FString, FString>());
	/** One of these that nobody has said lately, or nothing. For lists outside the data. */
	FString Fresh(const TArray<FString>& Lines, bool bUrgent, bool bAnswer);
	/** The same for one of the ten playable characters. */
	FString PickCast(const APawn* Person, FName CastId, FName Event);
	FBCBarkScene Look(const APawn* Person);
	/** Somebody at the wheel: scared. */
	FString Driver(const APawn* Person, FName Event);
}
