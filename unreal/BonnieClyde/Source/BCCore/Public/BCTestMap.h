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
	/** The mission a slice is there for. Console variable BC.Slice.Mission or -BCSliceMission=, set before the map opens; else the one its map was made for. */
	BCCORE_API FName GetSliceMission(const UWorld* World);
}
