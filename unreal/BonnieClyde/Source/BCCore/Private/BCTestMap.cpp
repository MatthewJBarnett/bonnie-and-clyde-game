#include "BCTestMap.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Package.h"

namespace
{
	TAutoConsoleVariable<int32> TestMapEverything(TEXT("BC.TestMap.Everything"), 0, TEXT("1: maps other than BC_World also get the map data, traffic, crowds, missions, residents and weather. Set it before the map opens."));
	TAutoConsoleVariable<FString> SliceMission(TEXT("BC.Slice.Mission"), TEXT("bk_grapevine"), TEXT("The one mission that is offered on a slice of the map (BC.Slice). Set it before the map opens."));
}

bool BCTestMap::IsSlice(const UWorld* World)
{
	return World && World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/Slice/"));
}

FName BCTestMap::GetSliceMission()
{
	return FName(*SliceMission.GetValueOnGameThread());
}

bool BCTestMap::Is(const UWorld* World)
{
	// In the editor the name of the map gets a prefix, but not its folder.
	return World && TestMapEverything.GetValueOnAnyThread() == 0 && !World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/World/")) && !IsSlice(World);
}
