#include "BCQuiet.h"

#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "UObject/UObjectGlobals.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

FString FBCQuiet::Ask(const UWorld* World)
{
	constexpr double Seconds = 2.0;
	const double Now = FPlatformTime::Seconds();
	Ends.Add(Now);
	int32 Old = 0;
	while (Old + 1 < Ends.Num() && Ends[Old + 1] < Now - Seconds)
	{
		++Old;
	}
	Ends.RemoveAt(0, Old, EAllowShrinking::No);

	FString Busy;
	const auto Say = [&Busy](const FString& What) { Busy += (Busy.IsEmpty() ? TEXT("") : TEXT(", ")) + What; };
	if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World))
	{
		if (const int32 Plants = Map->GetPlantsWaiting(); Plants > 0)
		{
			Say(FString::Printf(TEXT("%d squares of plants"), Plants));
		}
	}
	const UWorldPartitionSubsystem* Partition = World ? World->GetSubsystem<UWorldPartitionSubsystem>() : nullptr;
	if (Partition && World->GetWorldPartition() && !const_cast<UWorldPartitionSubsystem*>(Partition)->IsAllStreamingCompleted())
	{
		Say(TEXT("pieces of the map"));
	}
	if (const int32 Packages = GetNumAsyncPackages(); Packages > 0)
	{
		Say(FString::Printf(TEXT("%d files"), Packages));
	}
#if WITH_EDITOR
	if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling())
	{
		Say(TEXT("shaders"));
	}
#endif
	// Shaders that the graphics driver prepares and pictures that arrive show in nothing but uneven frames.
	if (Now - Ends[0] < Seconds * 0.95 || Ends.Num() < 5)
	{
		Say(TEXT("not two seconds yet"));
	}
	else
	{
		TArray<double> Frames;
		for (int32 Index = 1; Index < Ends.Num(); ++Index)
		{
			Frames.Add((Ends[Index] - Ends[Index - 1]) * 1000.0);
		}
		Frames.Sort();
		const double Middle = Frames[Frames.Num() / 2];
		if (Frames.Last() > FMath::Max(Middle * 1.7, Middle + 10.0))
		{
			Say(FString::Printf(TEXT("uneven frames, %.0f to %.0f ms"), Middle, Frames.Last()));
		}
	}
	return Busy;
}
