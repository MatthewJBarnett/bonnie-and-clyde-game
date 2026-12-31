#pragma once

#include "BCMissionDef.h"

/** What one mission remembers about who has said what. Not saved: after a load the parts are given out anew. */
struct FBCCrewMemory
{
	TMap<FName, int32> Count;
	FName Last;
	FName Before;
	/** The written speaker of the last line that a player said. */
	FName For;
	/** Part in the scene to the player who has it. */
	TMap<FName, FName> Parts;
};

/** "Any crew" of docs/ARCHITECTURE.md: the same rules as crewLine in src/content/missions/_story_kit.js. Runs on the server only, once for each line. */
namespace BCMissionCrew
{
	/** Exactly Clyde and Bonnie, for whom everything was written. */
	bool IsPair(const TArray<FName>& Party);
	/** The words without the name of a player, which nobody can record ten times over. nameless in assets-src/audio/line-id.mjs. */
	FString DropNames(const FString& Text);
	/** Changes speaker and words to fit the party. False: the line is not said. IsHere tells whether a member of the cast stands there as an ordinary actor of the mission. */
	bool Resolve(FBCLineDef& Line, const TArray<FName>& Party, FBCCrewMemory& Memory, TFunctionRef<bool(FName)> IsHere);
}
