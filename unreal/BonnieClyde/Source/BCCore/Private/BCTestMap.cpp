#include "BCTestMap.h"

#include "BCDataSubsystem.h"
#include "CoreGlobals.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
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

namespace
{
	TSet<FName> ReadTownList(const TCHAR* Key)
	{
		TArray<FString> Lines;
		GConfig->GetArray(TEXT("TownGame"), Key, Lines, GGameIni);
		TSet<FName> Names;
		for (const FString& Line : Lines)
		{
			Names.Add(FName(*Line));
		}
		return Names;
	}

	const TSet<FName>& TownPlaces()
	{
		static const TSet<FName> Names = ReadTownList(TEXT("Places"));
		return Names;
	}
}

bool BCTestMap::IsTownGame(const UWorld* World)
{
	return IsSlice(World) && !HasStory(World);
}

bool BCTestMap::IsPlaceHere(const UWorld* World, FName Place)
{
	return !IsTownGame(World) || TownPlaces().Contains(Place);
}

bool BCTestMap::IsSpotHere(const UWorld* World, const FVector& Spot)
{
	const UBCDataSubsystem* Data = IsTownGame(World) ? UBCDataSubsystem::Get(World) : nullptr;
	if (!Data)
	{
		return true;
	}
	// At a named place it is that place that counts, elsewhere whether anything of the small game is near.
	FName Nearest;
	double Best = 9000.0;
	bool bNear = false;
	for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
	{
		if (Pair.Value.Radius > 0.f)
		{
			continue;
		}
		const double Distance = FVector::Dist2D(Pair.Value.Position, Spot);
		bNear |= Distance < 120000.0 && TownPlaces().Contains(Pair.Key);
		if (Distance < Best)
		{
			Best = Distance;
			Nearest = Pair.Key;
		}
	}
	return Nearest.IsNone() ? bNear : TownPlaces().Contains(Nearest);
}

bool BCTestMap::IsOfferedHere(const UWorld* World, FName Mission)
{
	static const TSet<FName> Names = ReadTownList(TEXT("Offers"));
	return IsTownGame(World) && !GIsAutomationTesting && Names.Contains(Mission);
}

bool BCTestMap::IsLeftOut(const UWorld* World, FName What)
{
	static const TSet<FName> Names = ReadTownList(TEXT("LeftOut"));
	return Names.Contains(What) && IsTownGame(World);
}

bool BCTestMap::Is(const UWorld* World)
{
	// In the editor the name of the map gets a prefix, but not its folder.
	return World && TestMapEverything.GetValueOnAnyThread() == 0 && !World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/World/")) && !IsSlice(World);
}
