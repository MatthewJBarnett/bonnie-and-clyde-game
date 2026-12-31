#include "CoreMinimal.h"

// BC.Perf.Hitches 40: writes every picture that takes longer than 40 ms, with what happened in it, to Saved/Profiling/BCPerf/hitches.txt while somebody plays.
// A second time ends it, with the sum at the end. docs/unreal/performance.md, section 27.

#if !UE_BUILD_SHIPPING

#include "BCEventSubsystem.h"
#include "BCLog.h"
#include "BCPreparing.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "UObject/UObjectGlobals.h"

namespace BCPerfHitches
{
	/** What has happened since the last picture. */
	struct FHappened
	{
		TMap<FName, int32> Actors;
		TMap<FName, int32> Events;
		TArray<FString> Loads;
		int32 NumLoads = 0;
		int32 Levels = 0;
		double GcStart = 0.0;
		double GcMs = 0.0;
	};

	struct FLine
	{
		float Ms = 0.f;
		FString Text;
	};

	struct FRun
	{
		TWeakObjectPtr<UWorld> World;
		FTSTicker::FDelegateHandle Ticker;
		FDelegateHandle GcBefore, GcAfter, LevelAdded, SyncLoad, Spawned, Heard;
		FHappened Now;
		/** The picture before: what was begun there often costs the time here. */
		FHappened Before;
		TArray<FLine> Lines;
		FString Waiting;
		FString File;
		double Began = 0.0;
		double Last = 0.0;
		double NextWrite = 0.0;
		float Limit = 40.f;
		int32 Pictures = 0;
	};

	TSharedPtr<FRun> Active;

	FString Listed(const TMap<FName, int32>& List)
	{
		FString Out;
		int32 Left = 8;
		for (const TPair<FName, int32>& Pair : List)
		{
			if (--Left < 0)
			{
				return Out + TEXT(", ...");
			}
			Out += FString::Printf(TEXT("%s%d %s"), Out.IsEmpty() ? TEXT("") : TEXT(", "), Pair.Value, *Pair.Key.ToString());
		}
		return Out;
	}

	void Write(FRun& Run)
	{
		if (!Run.Waiting.IsEmpty())
		{
			FFileHelper::SaveStringToFile(Run.Waiting, *Run.File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
			Run.Waiting.Reset();
		}
	}

	void Leave(FRun& Run)
	{
		if (UWorld* Old = Run.World.Get())
		{
			Old->RemoveOnActorSpawnedHandler(Run.Spawned);
			if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(Old))
			{
				Events->StopListening(FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false), Run.Heard);
			}
		}
		Run.Spawned.Reset();
		Run.Heard.Reset();
		Run.World = nullptr;
	}

	/** Another map: listen there. */
	void Enter(FRun& Run, UWorld* World)
	{
		Leave(Run);
		Run.World = World;
		if (!World)
		{
			return;
		}
		Run.Spawned = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([](AActor* Actor)
		{
			if (Active.IsValid() && Actor)
			{
				++Active->Now.Actors.FindOrAdd(Actor->GetClass()->GetFName());
			}
		}));
		const FGameplayTag All = FGameplayTag::RequestGameplayTag(TEXT("BC.Event"), false);
		UBCEventSubsystem* Events = UBCEventSubsystem::Get(World);
		if (Events && All.IsValid())
		{
			Run.Heard = Events->Listen(All, FBCEventDelegate::FDelegate::CreateLambda([](const FBCEvent& Event)
			{
				if (Active.IsValid())
				{
					++Active->Now.Events.FindOrAdd(Event.Id.GetTagName());
				}
			}));
		}
		Run.Waiting += FString::Printf(TEXT("%7.1f s  map %s%s"), FPlatformTime::Seconds() - Run.Began, *World->GetMapName(), LINE_TERMINATOR);
	}

	void Tell(FRun& Run, float Ms, const UWorld* World)
	{
		FString Text = FString::Printf(TEXT("%7.1f s  %5.0f ms"), FPlatformTime::Seconds() - Run.Began, Ms);
		if (const FStatUnitData* Unit = GEngine->GameViewport ? GEngine->GameViewport->GetStatUnitData() : nullptr)
		{
			// Smoothed by the engine, so only the largest means something.
			Text += FString::Printf(TEXT("  game %.0f, render %.0f, RHI %.0f, chip %.0f"), Unit->GameThreadTime, Unit->RenderThreadTime, Unit->RHITTime, FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		}
		const auto Add = [&Text](const TCHAR* What, const FString& More)
		{
			if (!More.IsEmpty())
			{
				Text += FString::Printf(TEXT(" | %s: %s"), What, *More);
			}
		};
		if (Run.Now.GcMs > 1.0)
		{
			Add(TEXT("garbage"), FString::Printf(TEXT("%.0f ms"), Run.Now.GcMs));
		}
		if (Run.Now.NumLoads > 0)
		{
			Add(TEXT("WAITED FOR FILES"), FString::Printf(TEXT("%d, %s"), Run.Now.NumLoads, *FString::Join(Run.Now.Loads, TEXT(", "))));
		}
		if (Run.Now.Levels > 0)
		{
			Add(TEXT("pieces of the map"), FString::FromInt(Run.Now.Levels));
		}
		Add(TEXT("still being made"), FBCPending::Now(World).Describe());
		Add(TEXT("new"), Listed(Run.Now.Actors));
		Add(TEXT("happened"), Listed(Run.Now.Events));
		Add(TEXT("new just before"), Listed(Run.Before.Actors));
		Add(TEXT("happened just before"), Listed(Run.Before.Events));
		Add(TEXT("window"), FApp::HasFocus() ? FString() : FString(TEXT("not in front")));
		Run.Waiting += Text + LINE_TERMINATOR;
		FLine& Line = Run.Lines.AddDefaulted_GetRef();
		Line.Ms = Ms;
		Line.Text = MoveTemp(Text);
	}

	bool Step(float DeltaTime)
	{
		const TSharedPtr<FRun> Kept = Active;
		if (!Kept.IsValid() || !GEngine)
		{
			return false;
		}
		FRun& Run = *Kept;
		const double Time = FPlatformTime::Seconds();
		const float Ms = Run.Last > 0.0 ? static_cast<float>((Time - Run.Last) * 1000.0) : 0.f;
		UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		Run.Pictures += Ms > 0.f ? 1 : 0;
		if (Ms > Run.Limit)
		{
			Tell(Run, Ms, World);
		}
		if (World != Run.World.Get())
		{
			Enter(Run, World);
		}
		Run.Before = MoveTemp(Run.Now);
		Run.Now = FHappened();
		if (Time > Run.NextWrite)
		{
			Run.NextWrite = Time + 5.0;
			Write(Run);
		}
		// Our own writing does not count.
		Run.Last = FPlatformTime::Seconds();
		return true;
	}

	void Stop()
	{
		const TSharedPtr<FRun> Done = Active;
		Active.Reset();
		if (!Done.IsValid())
		{
			return;
		}
		FTSTicker::GetCoreTicker().RemoveTicker(Done->Ticker);
		FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(Done->GcBefore);
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(Done->GcAfter);
		FWorldDelegates::LevelAddedToWorld.Remove(Done->LevelAdded);
		FCoreDelegates::OnSyncLoadPackage.Remove(Done->SyncLoad);
		if (UWorld* World = Done->World.Get(); World && GEngine)
		{
			GEngine->Exec(World, TEXT("stat unit"));
		}
		Leave(*Done);
		Done->Lines.Sort([](const FLine& A, const FLine& B) { return A.Ms > B.Ms; });
		Done->Waiting += FString::Printf(TEXT("== %d of %d pictures over %.0f ms in %.0f s. The longest:%s"), Done->Lines.Num(), Done->Pictures, Done->Limit, FPlatformTime::Seconds() - Done->Began, LINE_TERMINATOR);
		for (int32 Index = 0; Index < FMath::Min(Done->Lines.Num(), 20); ++Index)
		{
			Done->Waiting += Done->Lines[Index].Text + LINE_TERMINATOR;
		}
		Write(*Done);
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Hitches: written to %s"), *FPaths::ConvertRelativePathToFull(Done->File));
	}

	void Start(const TArray<FString>& Args)
	{
		if (Active.IsValid())
		{
			Stop();
			return;
		}
		Active = MakeShared<FRun>();
		FRun& Run = *Active;
		Run.Limit = Args.Num() > 0 && FCString::Atof(*Args[0]) > 0.f ? FCString::Atof(*Args[0]) : 40.f;
		Run.File = FPaths::ProfilingDir() / TEXT("BCPerf/hitches.txt");
		Run.Began = FPlatformTime::Seconds();
		IFileManager::Get().Delete(*Run.File, false, true, true);
		Run.Waiting = FString::Printf(TEXT("%s, pictures over %.0f ms; %s%s"), *FDateTime::Now().ToString(), Run.Limit, *FBCPending::DescribeMachine(), LINE_TERMINATOR);
		Run.GcBefore = FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([] { if (Active.IsValid()) { Active->Now.GcStart = FPlatformTime::Seconds(); } });
		Run.GcAfter = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { if (Active.IsValid() && Active->Now.GcStart > 0.0) { Active->Now.GcMs += (FPlatformTime::Seconds() - Active->Now.GcStart) * 1000.0; } });
		Run.LevelAdded = FWorldDelegates::LevelAddedToWorld.AddLambda([](ULevel*, UWorld*) { if (Active.IsValid()) { ++Active->Now.Levels; } });
		Run.SyncLoad = FCoreDelegates::OnSyncLoadPackage.AddLambda([](const FString& Name)
		{
			if (IsInGameThread() && Active.IsValid() && ++Active->Now.NumLoads <= 3)
			{
				Active->Now.Loads.Add(Name);
			}
		});
		UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		Enter(Run, World);
		if (World)
		{
			// Without it the engine does not take the times of the threads.
			GEngine->Exec(World, TEXT("stat unit"));
		}
		Run.Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step), 0.f);
	}

	FAutoConsoleCommand HitchesCommand(TEXT("BC.Perf.Hitches"), TEXT("BC.Perf.Hitches <ms>: from now on every picture that takes longer (usually 40 ms) goes into Saved/Profiling/BCPerf/hitches.txt, with what happened in it. Once more: the end, and the longest twenty."), FConsoleCommandWithArgsDelegate::CreateStatic(&Start));
}

#endif
