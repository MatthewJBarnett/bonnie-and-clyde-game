#include "BCTestMap.h"

#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "UObject/Package.h"

namespace
{
	TAutoConsoleVariable<int32> TestMapEverything(TEXT("BC.TestMap.Everything"), 0, TEXT("1: maps other than BC_World also get the map data, traffic, crowds, missions, residents and weather. Set it before the map opens."));
	TAutoConsoleVariable<FString> SliceMission(TEXT("BC.Slice.Mission"), TEXT(""), TEXT("The one mission that is offered on a slice of the map (BC.Slice). Empty: the one the slice was made for. Set it before the map opens."));
}

bool BCTestMap::IsSlice(const UWorld* World)
{
	return World && World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/Slice/"));
}

FName BCTestMap::GetSliceMission(const UWorld* World)
{
	FString Wanted = SliceMission.GetValueOnGameThread();
	if (Wanted.IsEmpty())
	{
		FParse::Value(FCommandLine::Get(), TEXT("BCSliceMission="), Wanted);
	}
	if (Wanted.IsEmpty())
	{
		const FString Map = World ? World->GetOutermost()->GetName() : FString();
		Wanted = Map.Contains(TEXT("WestDallas")) ? TEXT("st_01_hot_chocolate") : Map.Contains(TEXT("Stringtown")) ? TEXT("st_06_stringtown") : TEXT("bk_grapevine");
	}
	return FName(*Wanted);
}

bool BCTestMap::HasStory(const UWorld* World)
{
	return !IsSlice(World) || GetSliceMission(World).ToString().StartsWith(TEXT("st_"));
}

bool BCTestMap::Is(const UWorld* World)
{
	// In the editor the name of the map gets a prefix, but not its folder.
	return World && TestMapEverything.GetValueOnAnyThread() == 0 && !World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/World/")) && !IsSlice(World);
}
