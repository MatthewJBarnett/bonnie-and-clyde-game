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
}
