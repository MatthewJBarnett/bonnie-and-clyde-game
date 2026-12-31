#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Test maps: every map outside /Game/Generated/World, such as the sandbox. The map data (heights, roads, towns, lots) belongs to
 * BC_World and would put people, cars and sounds in the wrong places anywhere else, so there UBCWorldMapBase::Get returns null and traffic,
 * crowds and trains stay off. ABCGameState leaves out the services listed under ServicesOffOnTestMap as well.
 * The console variable BC.TestMap.Everything 1, set before the map opens, turns all of it on.
 */
namespace BCTestMap
{
	BCCORE_API bool Is(const UWorld* World);
	/**
	 * A piece of the real map built by itself (/Game/Generated/Slice, bc/slice.py): real places at their real coordinates, so the map data, people, law and missions
	 * are on. Only the ground ends after a few hundred metres, one mission is offered, and nothing is saved.
	 */
	BCCORE_API bool IsSlice(const UWorld* World);
	/**
	 * The story is told here: on the real map, and on a slice that was made for one of its chapters. Not in the small game of Grapevine (docs/unreal/V1.md),
	 * where nothing may lead to other towns.
	 */
	BCCORE_API bool HasStory(const UWorld* World);
	/** The small game on L_Grapevine. What belongs to it is listed under [TownGame] in Config/DefaultGame.ini; everything else stays hidden. */
	BCCORE_API bool IsTownGame(const UWorld* World);
	/** False for a place of the map data that the small game does not have. Always true on other maps. */
	BCCORE_API bool IsPlaceHere(const UWorld* World, FName Place);
	/** The same for a spot, such as a marker. */
	BCCORE_API bool IsSpotHere(const UWorld* World, const FVector& Spot);
	/** Other jobs and encounters of the small game, beside its bank. False on other maps and while an automatic test plays the bank. */
	BCCORE_API bool IsOfferedHere(const UWorld* World, FName Mission);
	/**
	 * True for what the small game does without, because nothing in it says why it is there: a rule, a button or a message, by the name under LeftOut in [TownGame] of
	 * Config/DefaultGame.ini. False on every other map. Why each one is out: docs/unreal/makes-sense.md.
	 */
	BCCORE_API bool IsLeftOut(const UWorld* World, FName What);
	/** The mission a slice is there for. Console variable BC.Slice.Mission or -BCSliceMission=, set before the map opens; else the one its map was made for. */
	BCCORE_API FName GetSliceMission(const UWorld* World);
}
