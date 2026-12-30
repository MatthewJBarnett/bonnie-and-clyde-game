#include "BCTestMap.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Package.h"

namespace
{
	TAutoConsoleVariable<int32> TestMapEverything(TEXT("BC.TestMap.Everything"), 0, TEXT("1: maps other than BC_World also get the map data, traffic, crowds, missions, residents and weather. Set it before the map opens."));
}

bool BCTestMap::Is(const UWorld* World)
{
	// In the editor the name of the map gets a prefix, but not its folder.
	return World && TestMapEverything.GetValueOnAnyThread() == 0 && !World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/World/"));
}
