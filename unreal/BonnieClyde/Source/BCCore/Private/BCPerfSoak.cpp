#include "CoreMinimal.h"

// BC.Perf.Soak: an automatic player for finding crashes, leaks and long frames. Walks, enters houses, shoots, drives and sleeps all over the map that is
// open, and writes one text to send back. Works with -game and in the packaged app. Scripts/soak.sh starts it; docs/unreal/performance.md, section 11.

#if !UE_BUILD_SHIPPING

#include "BCFrameKeeper.h"
#include "BCGameUserSettings.h"
#include "BCGrowth.h"
#include "BCLog.h"
#include "BCReady.h"
#include "BCTestMap.h"
#include "Components/PrimitiveComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformOutputDevices.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "UObject/UObjectArray.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

namespace BCPerfSoak
{
	/** Errors of every module, each kind once with how often. Any thread may write to the log. */
	class FErrorCatcher : public FOutputDevice
	{
	public:
		virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			const ELogVerbosity::Type Kind = static_cast<ELogVerbosity::Type>(Verbosity & ELogVerbosity::VerbosityMask);
			if (Kind != ELogVerbosity::Error && Kind != ELogVerbosity::Fatal && Kind != ELogVerbosity::Warning)
			{
				return;
			}
			FScopeLock Lock(&Section);
			if (Kind == ELogVerbosity::Warning)
			{
				++Warnings;
				return;
			}
			++Errors;
			const FString Line = Category.ToString() + TEXT(": ") + FString(Text).Left(260).Replace(TEXT("\n"), TEXT(" "));
			if (int32* Known = Kinds.Find(Line))
			{
				++*Known;
			}
			else if (Kinds.Num() < 120)
			{
				Kinds.Add(Line, 1);
			}
		}
		virtual bool CanBeUsedOnAnyThread() const override { return true; }

		FCriticalSection Section;
		TMap<FString, int32> Kinds;
		int32 Errors = 0;
		int32 Warnings = 0;
	};

	enum class EDoing : uint8 { Wait, Arrive, Rest, Walk, Enter, Shoot, GetIn, Drive, GetOut, Sleep };
	const TCHAR* const DoingNames[] = { TEXT("starting"), TEXT("arriving"), TEXT("standing"), TEXT("walking"), TEXT("in a house"), TEXT("shooting"), TEXT("getting in"), TEXT("driving"), TEXT("getting out"), TEXT("sleeping") };
	static_assert(UE_ARRAY_COUNT(DoingNames) == static_cast<int32>(EDoing::Sleep) + 1);

	/** What happened since the last frame: the suspects of a long one. */
	struct FSuspects
	{
		double GcStart = 0.0;
		double GcMs = 0.0;
		int32 Levels = 0;
		int32 Actors = 0;
		int32 Loads = 0;
		FString FirstLoad;
		FString FirstActor;
	};

	struct FHome
	{
		double Minute = 0.0;
		double Gigabytes = 0.0;
		int32 Objects = 0;
		int32 Actors = 0;
	};

	constexpr float LongFrame = 100.f;
	constexpr int32 MostHitchLines = 60;
	/** Every so many places back to the first one: only the same place can be compared with itself. */
	constexpr int32 HomeEvery = 3;

	/** One number, written down once a minute. */
	struct FSeries
	{
		TArray<float> Minutes;
		int32 Limit = 0;
	};

	struct FSoak
	{
		/** What must not grow; and how many there are of each kind of object, to name the culprit. */
		TMap<FString, FSeries> Lists;
		TMap<FName, FSeries> Kinds;
		TArray<FString> MinuteLines;
		TArray<float> MinuteFrames;
		int32 Minute = 0;
		TWeakObjectPtr<UWorld> World;
		FTSTicker::FDelegateHandle Ticker;
		FDelegateHandle GcBefore, GcAfter, LevelAdded, SyncLoad, Spawned;
		FErrorCatcher Errors;
		FSuspects Since;
		FRandomStream Dice{ 1934 };
		TArray<float> Frames;
		TArray<float> PlaceFrames;
		TArray<float> PlaceGpu;
		TArray<FString> PlaceLines;
		TArray<FString> HitchLines;
		TMap<FString, int32> Causes;
		TMap<FString, int32> Done;
		TMap<FString, int32> Failed;
		TArray<FHome> Homes;
		TArray<FVector> Route;
		TArray<FKey> Held;
		TWeakObjectPtr<APawn> Car;
		FString Start;
		FString Place;
		FString File;
		FVector Spot = FVector::ZeroVector;
		FVector Inside = FVector::ZeroVector;
		FVector HomeSpot = FVector::ZeroVector;
		FVector HomeInside = FVector::ZeroVector;
		FVector LastAt = FVector::ZeroVector;
		FName Town;
		double Began = 0.0;
		double Length = 1800.0;
		double DoingSince = 0.0;
		double LastFrame = 0.0;
		double NextCare = 0.0;
		double NextTurn = 0.0;
		double StuckSince = 0.0;
		double BackUntil = 0.0;
		double DroveMetres = 0.0;
		double Peak = 0.0;
		float Heading = 0.f;
		int32 RouteAt = 0;
		int32 Places = 0;
		int32 Model = 0;
		int32 Hitches = 0;
		EDoing Doing = EDoing::Wait;
		bool bQuit = false;
		bool bWasInside = false;
		bool bCounted = false;
		bool bAtHome = false;
	};

	TSharedPtr<FSoak> Active;

	double Gigabytes()
	{
		return static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / (1024.0 * 1024.0 * 1024.0);
	}

	/** The person of the player, also while the controller holds a car. */
	APawn* FindBody(const APlayerController& Player)
	{
		const IBCPlayerInterface* Ours = Cast<IBCPlayerInterface>(&Player);
		APawn* Person = Ours ? Ours->GetPlayerCharacter() : nullptr;
		return Person ? Person : ToRawPtr(Player.GetPawn());
	}

	void Order(UWorld* World, const FString& Command)
	{
		if (GEngine && World)
		{
			GEngine->Exec(World, *Command);
		}
	}

	void Note(TMap<FString, int32>& List, const TCHAR* What)
	{
		++List.FindOrAdd(What);
	}

	void Key(FSoak& Soak, APlayerController& Player, const FKey& Which, bool bDown)
	{
		if (bDown != Soak.Held.Contains(Which))
		{
			Player.InputKey(FInputKeyEventArgs::CreateSimulated(Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
			if (bDown)
			{
				Soak.Held.Add(Which);
			}
			else
			{
				Soak.Held.Remove(Which);
			}
		}
	}

	void LetGo(FSoak& Soak, APlayerController& Player)
	{
		const TArray<FKey> Keys = Soak.Held;
		for (const FKey& Which : Keys)
		{
			Key(Soak, Player, Which, false);
		}
	}

	FString Percentiles(TArray<float> Values)
	{
		if (Values.Num() == 0)
		{
			return TEXT("no frames");
		}
		Values.Sort();
		const auto Part = [&Values](double Share) { return Values[FMath::Clamp(FMath::FloorToInt32(Values.Num() * Share), 0, Values.Num() - 1)]; };
		return FString::Printf(TEXT("median %.1f ms, 95%% %.1f, 99%% %.1f, worst %.0f"), Part(0.5), Part(0.95), Part(0.99), Values.Last());
	}

	FString Listed(const TMap<FString, int32>& List)
	{
		TArray<TPair<FString, int32>> Sorted;
		for (const TPair<FString, int32>& Pair : List)
		{
			Sorted.Add(Pair);
		}
		Sorted.Sort([](const TPair<FString, int32>& A, const TPair<FString, int32>& B) { return A.Value > B.Value; });
		FString Text;
		for (const TPair<FString, int32>& Pair : Sorted)
		{
			Text += FString::Printf(TEXT("%s%s %d"), Text.IsEmpty() ? TEXT("") : TEXT(", "), *Pair.Key, Pair.Value);
		}
		return Text.IsEmpty() ? FString(TEXT("none")) : Text;
	}

	constexpr const TCHAR* MemoryName = TEXT("memory GB");
	constexpr const TCHAR* FrameName = TEXT("frame ms");
	constexpr const TCHAR* ObjectsName = TEXT("objects");
	constexpr const TCHAR* ActorsName = TEXT("actors");
	/** Below this many minutes the second half says nothing: caches are still filling. */
	constexpr int32 LeastMinutes = 20;

	struct FJudged
	{
		float From = 0.f;
		float To = 0.f;
		float AnHour = 0.f;
		bool bGrows = false;
	};

	/** Without the first quarter: the middles of the other three. It grows when each lies above the one before, and the last step is not much smaller than the first. */
	FJudged Judge(const FSeries& Series, int32 Minutes, float Least, float Share)
	{
		FJudged Out;
		if (Minutes < LeastMinutes)
		{
			return Out;
		}
		const auto Middle = [&Series](int32 From, int32 To)
		{
			TArray<float> Part;
			for (int32 Index = From; Index < To; ++Index)
			{
				Part.Add(Series.Minutes.IsValidIndex(Index) ? Series.Minutes[Index] : 0.f);
			}
			Part.Sort();
			return Part[Part.Num() / 2];
		};
		const int32 Quarter = Minutes / 4;
		Out.From = Middle(Quarter, Quarter * 2);
		const float Between = Middle(Quarter * 2, Quarter * 3);
		Out.To = Middle(Quarter * 3, Minutes);
		Out.AnHour = (Out.To - Out.From) * 60.f / (Quarter * 2.f);
		const bool bLasts = Out.To - Between > 0.3f * (Between - Out.From);
		// A list that is cut back to a number may fill up to it.
		const bool bMayFill = Series.Limit > 0 && Out.To <= Series.Limit * 1.1f;
		Out.bGrows = Between > Out.From && Out.To > Between && bLasts && !bMayFill && Out.To - Out.From > FMath::Max(Least, Share * Out.From);
		return Out;
	}

	/** One sentence first, then what grew, then the numbers of all. */
	FString Verdict(const FSoak& Soak)
	{
		if (Soak.Minute < LeastMinutes)
		{
			return FString::Printf(TEXT("VERDICT: none, %d minutes are too short; at least %d are needed"), Soak.Minute, LeastMinutes);
		}
		FString Growing;
		FString Table;
		for (const TPair<FString, FSeries>& Pair : Soak.Lists)
		{
			const bool bMemory = Pair.Key == MemoryName;
			const bool bFrame = Pair.Key == FrameName;
			const float Least = bMemory ? 0.25f : bFrame ? 1.5f : Pair.Key == ObjectsName ? 5000.f : Pair.Key == ActorsName ? 100.f : 10.f;
			const FJudged One = Judge(Pair.Value, Soak.Minute, Least, Pair.Key == ObjectsName || bMemory ? 0.03f : 0.1f);
			if (One.bGrows)
			{
				Growing += FString::Printf(TEXT("%s%s (%+.1f an hour)"), Growing.IsEmpty() ? TEXT("") : TEXT(", "), *Pair.Key, One.AnHour);
			}
			Table += FString::Printf(TEXT("%s  %-24s %10.1f -> %10.1f  %s%s"), LINE_TERMINATOR, *Pair.Key, One.From, One.To, One.bGrows ? TEXT("GROWS") : TEXT("flat"),
				Pair.Value.Limit > 0 ? *FString::Printf(TEXT(", cut back to %d"), Pair.Value.Limit) : TEXT(""));
		}
		TArray<TPair<FName, FJudged>> Kinds;
		for (const TPair<FName, FSeries>& Pair : Soak.Kinds)
		{
			const FJudged One = Judge(Pair.Value, Soak.Minute, 100.f, 0.1f);
			if (One.bGrows)
			{
				Kinds.Add(TPair<FName, FJudged>(Pair.Key, One));
			}
		}
		Kinds.Sort([](const TPair<FName, FJudged>& A, const TPair<FName, FJudged>& B) { return A.Value.AnHour > B.Value.AnHour; });
		FString Named;
		for (int32 Index = 0; Index < FMath::Min(Kinds.Num(), 10); ++Index)
		{
			Named += FString::Printf(TEXT("%s%s %+.0f"), Index == 0 ? TEXT("") : TEXT(", "), *Kinds[Index].Key.ToString(), Kinds[Index].Value.AnHour);
		}
		return (Growing.IsEmpty() ? FString(TEXT("VERDICT: FLAT")) : TEXT("VERDICT: GROWING: ") + Growing) + LINE_TERMINATOR
			+ TEXT("kinds of objects that grew, an hour: ") + (Named.IsEmpty() ? FString(TEXT("none")) : Named) + LINE_TERMINATOR
			+ TEXT("middle of the second quarter -> middle of the last:") + Table;
	}

	/** Goes through all objects once, some hundredths of a second: our own long frame is not counted. */
	void WriteMinute(FSoak& Soak, const UWorld* World)
	{
		const int32 At = Soak.Minute++;
		const auto Put = [At](FSeries& Series, double Value)
		{
			// Not there before: zero until now.
			Series.Minutes.SetNumZeroed(At + 1);
			Series.Minutes[At] = static_cast<float>(Value);
		};
		TMap<const UClass*, int32> Counts;
		for (TObjectIterator<UObject> It; It; ++It)
		{
			++Counts.FindOrAdd(It->GetClass());
		}
		for (const TPair<const UClass*, int32>& Pair : Counts)
		{
			if (Pair.Value >= 50)
			{
				Put(Soak.Kinds.FindOrAdd(Pair.Key->GetFName()), Pair.Value);
			}
		}
		TArray<float> Frames = MoveTemp(Soak.MinuteFrames);
		Soak.MinuteFrames.Reset();
		Frames.Sort();
		const float Middle = Frames.Num() > 0 ? Frames[Frames.Num() / 2] : 0.f;
		const float Worst = Frames.Num() > 0 ? Frames[FMath::Min(Frames.Num() - 1, Frames.Num() * 99 / 100)] : 0.f;
		const int32 Objects = GUObjectArray.GetObjectArrayNumMinusAvailable();
		Put(Soak.Lists.FindOrAdd(MemoryName), Gigabytes());
		Put(Soak.Lists.FindOrAdd(FrameName), Middle);
		Put(Soak.Lists.FindOrAdd(TEXT("worst hundredth ms")), Worst);
		Put(Soak.Lists.FindOrAdd(ObjectsName), Objects);
		Put(Soak.Lists.FindOrAdd(ActorsName), World->GetActorCount());
		const int64 LogBytes = IFileManager::Get().FileSize(*FPaths::ConvertRelativePathToFull(FPlatformOutputDevices::GetAbsoluteLogFilename()));
		Put(Soak.Lists.FindOrAdd(TEXT("log MB")), FMath::Max<int64>(0, LogBytes) / 1048576.0);
		FString Line = FString::Printf(TEXT("minute %3d: %.2f GB, frame %.1f ms, worst hundredth %.1f, %d objects, %d actors, log %.1f MB"), Soak.Minute, Gigabytes(), Middle, Worst, Objects, World->GetActorCount(), FMath::Max<int64>(0, LogBytes) / 1048576.0);
		TArray<FBCGrowth> Lists;
		BCGrowth::Read(Lists);
		for (const FBCGrowth& One : Lists)
		{
			FSeries& Series = Soak.Lists.FindOrAdd(One.Name);
			Series.Limit = One.Limit;
			Put(Series, One.Value);
			Line += FString::Printf(TEXT(", %s %.0f"), *One.Name, One.Value);
		}
		Soak.MinuteLines.Add(Line);
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Soak: %s"), *Line);
		Soak.LastFrame = 0.0;
	}

	/** Written again after every place, so that a crash leaves everything up to the last one. */
	void Write(FSoak& Soak, const FString& End)
	{
		const double Minutes = (FPlatformTime::Seconds() - Soak.Began) / 60.0;
		FString Text = TEXT("# BC.Perf.Soak, ") + Soak.Start + LINE_TERMINATOR;
		const auto Line = [&Text](const FString& One) { Text += One + LINE_TERMINATOR; };
		Line(FString::Printf(TEXT("end: %s, after %.1f minutes and %d places; the last one: %s, %s"), *End, Minutes, Soak.Places, *Soak.Place, DoingNames[static_cast<int32>(Soak.Doing)]));
		Line(Verdict(Soak));
		Line(TEXT("frames: ") + Percentiles(Soak.Frames));
		int32 Slow = 0;
		for (const float Ms : Soak.Frames)
		{
			Slow += Ms > 33.4f ? 1 : 0;
		}
		Line(FString::Printf(TEXT("slower than 30 a second: %.1f%% of the frames; %s at the end"), 100.0 * Slow / FMath::Max(1, Soak.Frames.Num()), *BCFrameKeeper::Describe()));
		Line(FString::Printf(TEXT("frames over 100 ms: %d; causes: %s"), Soak.Hitches, *Listed(Soak.Causes)));
		Line(FString::Printf(TEXT("memory: %.2f GB now, %.2f at most"), Gigabytes(), Soak.Peak));
		for (const FHome& Home : Soak.Homes)
		{
			Line(FString::Printf(TEXT("  back at the first place, minute %5.1f: %.2f GB, %d objects, %d actors"), Home.Minute, Home.Gigabytes, Home.Objects, Home.Actors));
		}
		if (Soak.Homes.Num() >= 3)
		{
			// The first visit still fills caches, so the second is where the comparison starts.
			const FHome& From = Soak.Homes[1];
			const FHome& To = Soak.Homes.Last();
			const double Hours = FMath::Max(0.01, (To.Minute - From.Minute) / 60.0);
			Line(FString::Printf(TEXT("  growth an hour: %.2f GB, %.0f objects, %.0f actors"), (To.Gigabytes - From.Gigabytes) / Hours, (To.Objects - From.Objects) / Hours, (To.Actors - From.Actors) / Hours));
		}
		Line(TEXT("done: ") + Listed(Soak.Done) + FString::Printf(TEXT(", %.1f km driven"), Soak.DroveMetres / 1000.0));
		Line(TEXT("did not work: ") + Listed(Soak.Failed));
		{
			FScopeLock Lock(&Soak.Errors.Section);
			Line(FString::Printf(TEXT("errors in the log: %d (%d kinds), warnings: %d"), Soak.Errors.Errors, Soak.Errors.Kinds.Num(), Soak.Errors.Warnings));
			TArray<TPair<FString, int32>> Kinds;
			for (const TPair<FString, int32>& Pair : Soak.Errors.Kinds)
			{
				Kinds.Add(Pair);
			}
			Kinds.Sort([](const TPair<FString, int32>& A, const TPair<FString, int32>& B) { return A.Value > B.Value; });
			for (int32 Index = 0; Index < FMath::Min(Kinds.Num(), 40); ++Index)
			{
				Line(FString::Printf(TEXT("  %5d x %s"), Kinds[Index].Value, *Kinds[Index].Key));
			}
		}
		Line(TEXT("\n# Minutes"));
		for (const FString& One : Soak.MinuteLines)
		{
			Line(One);
		}
		Line(TEXT("\n# Places"));
		for (const FString& One : Soak.PlaceLines)
		{
			Line(One);
		}
		Line(TEXT("\n# Frames over 100 ms"));
		for (const FString& One : Soak.HitchLines)
		{
			Line(One);
		}
		FFileHelper::SaveStringToFile(Text, *Soak.File);
	}

	void Finish(const FString& Why)
	{
		const TSharedPtr<FSoak> Soak = Active;
		if (!Soak.IsValid())
		{
			return;
		}
		Active.Reset();
		FTSTicker::GetCoreTicker().RemoveTicker(Soak->Ticker);
		FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(Soak->GcBefore);
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(Soak->GcAfter);
		FWorldDelegates::LevelAddedToWorld.Remove(Soak->LevelAdded);
		FCoreDelegates::OnSyncLoadPackage.Remove(Soak->SyncLoad);
		if (UWorld* World = Soak->World.Get())
		{
			World->RemoveOnActorSpawnedHandler(Soak->Spawned);
			if (APlayerController* Player = World->GetFirstPlayerController())
			{
				LetGo(*Soak, *Player);
			}
		}
		Write(*Soak, Why);
		// What still works after all this time.
		BCReady::Write(FString::Printf(TEXT("after %d minutes of soak"), Soak->Minute));
		GLog->RemoveOutputDevice(&Soak->Errors);
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Soak: %s. %s. Send back %s"), *Why, *Verdict(*Soak), *FPaths::ConvertRelativePathToFull(Soak->File));
		if (Soak->bQuit)
		{
			FPlatformMisc::RequestExit(false);
		}
	}

	void Go(FSoak& Soak, EDoing Doing)
	{
		Soak.Doing = Doing;
		Soak.DoingSince = FPlatformTime::Seconds();
		Soak.StuckSince = Soak.DoingSince;
		Soak.NextTurn = 0.0;
		Soak.bWasInside = false;
		Soak.bCounted = false;
	}

	void CloseHitch(FSoak& Soak, float Ms, float Gpu)
	{
		const FSuspects& Since = Soak.Since;
		FString Why;
		FString Detail;
		const auto Blame = [&Why, &Detail](const TCHAR* Cause, const FString& More)
		{
			Why = Why.IsEmpty() ? FString(Cause) : Why;
			Detail += (Detail.IsEmpty() ? TEXT("") : TEXT("; ")) + FString(Cause) + (More.IsEmpty() ? FString() : TEXT(" (") + More + TEXT(")"));
		};
		// The first that is found is counted as the cause, so the ones that are certain stand first.
		if (Since.GcMs > Ms * 0.4)
		{
			Blame(TEXT("garbage collection"), FString::Printf(TEXT("%.0f ms"), Since.GcMs));
		}
		if (Since.Loads > 0)
		{
			Blame(TEXT("waiting for a file"), FString::Printf(TEXT("%d, first %s"), Since.Loads, *Since.FirstLoad));
		}
		if (Gpu > Ms * 0.8f)
		{
			Blame(TEXT("graphics chip"), FString::Printf(TEXT("%.0f ms"), Gpu));
		}
		if (Since.Levels > 0)
		{
			Blame(TEXT("map piece added"), FString::FromInt(Since.Levels));
		}
		if (Since.Actors > 3)
		{
			Blame(TEXT("many new actors"), FString::Printf(TEXT("%d, first %s"), Since.Actors, *Since.FirstActor));
		}
		if (Why.IsEmpty())
		{
			// Shaders that are seen for the first time are the usual reason that leaves no other trace.
			const TCHAR* Cause = Soak.Doing == EDoing::Arrive ? TEXT("unknown while arriving") : TEXT("unknown");
			Blame(Cause, Since.Actors > 0 ? TEXT("new: ") + Since.FirstActor : FString());
		}
		++Soak.Hitches;
		++Soak.Causes.FindOrAdd(Why);
		if (Soak.HitchLines.Num() < MostHitchLines)
		{
			Soak.HitchLines.Add(FString::Printf(TEXT("minute %5.1f  %5.0f ms  %-12s %-24s %s"), (FPlatformTime::Seconds() - Soak.Began) / 60.0, Ms, DoingNames[static_cast<int32>(Soak.Doing)], *Soak.Place, *Detail));
			UE_LOG(LogBC, Display, TEXT("BC.Perf.Soak: long frame, %s"), *Soak.HitchLines.Last());
		}
	}

	void EndPlace(FSoak& Soak, UWorld* World)
	{
		if (Soak.PlaceFrames.Num() == 0)
		{
			return;
		}
		int32 Primitives = 0;
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			Primitives += It->GetWorld() == World && It->IsRegistered() ? 1 : 0;
		}
		TArray<float> Gpu = Soak.PlaceGpu;
		Gpu.Sort();
		Soak.PlaceLines.Add(FString::Printf(TEXT("minute %5.1f  %-28s %s, GPU %.1f; %.2f GB, %d actors, %d primitives, %d objects; %s"), (FPlatformTime::Seconds() - Soak.Began) / 60.0, *Soak.Place, *Percentiles(Soak.PlaceFrames), Gpu[Gpu.Num() / 2],
			Gigabytes(), World->GetActorCount(), Primitives, GUObjectArray.GetObjectArrayNumMinusAvailable(), *BCFrameKeeper::Describe()));
		Soak.PlaceFrames.Reset();
		Soak.PlaceGpu.Reset();
		Write(Soak, TEXT("STILL RUNNING OR CRASHED"));
		// Sorting and writing took a moment, more with every hour: not a long frame of the game.
		Soak.LastFrame = 0.0;
	}

	void NextPlace(FSoak& Soak, UWorld* World, APlayerController& Player, IBCCharacterInterface& Person)
	{
		EndPlace(Soak, World);
		LetGo(Soak, Player);
		if (APawn* Car = Soak.Car.Get())
		{
			// Ours alone: what the game itself leaves behind has to show.
			Car->Destroy();
		}
		Soak.Car.Reset();
		const APawn* Pawn = FindBody(Player);
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		if (Soak.Places == 0)
		{
			Soak.HomeSpot = Pawn->GetActorLocation();
			Soak.HomeInside = Soak.HomeSpot;
		}
		Soak.bAtHome = Soak.Places % HomeEvery == 0;
		Soak.Spot = Soak.HomeSpot;
		Soak.Inside = Soak.HomeInside;
		Soak.Place = TEXT("first place");
		if (!Soak.bAtHome && Map && Map->IsReady())
		{
			const TArray<FBCLot>& Lots = Map->GetLots();
			for (int32 Try = 0; Try < 400 && Lots.Num() > 0; ++Try)
			{
				const FBCLot& Lot = Lots[Soak.Dice.RandHelper(Lots.Num())];
				// Another town each time where there is one; half of the time a place with a name, because those are the ones with rooms and people.
				if (!BCTestMap::IsSpotHere(World, Lot.Front) || (Try < 200 && Lot.Town == Soak.Town) || (Try < 100 && Soak.Places % 2 == 1 && Lot.Location.IsNone()))
				{
					continue;
				}
				Soak.Town = Lot.Town;
				Soak.Spot = Lot.Front + FRotator(0.0, Lot.Yaw, 0.0).Vector() * 250.0;
				Soak.Spot.Z = Map->GetGroundHeight(Soak.Spot.X, Soak.Spot.Y) + 110.0;
				Soak.Inside = Lot.Position;
				Soak.Place = Lot.Id.ToString();
				break;
			}
		}
		if (Soak.Places > 0)
		{
			Person.TeleportCharacter(Soak.Spot, FRotator::ZeroRotator);
		}
		// Another hour and another sky each time, the first place always the same.
		static const TCHAR* const Weathers[] = { TEXT("Clear"), TEXT("Rain"), TEXT("Storm"), TEXT("DustStorm") };
		Order(World, Soak.bAtHome ? FString(TEXT("BC.Time 13")) : FString::Printf(TEXT("BC.Time %.1f"), Soak.Dice.FRandRange(0.f, 24.f)));
		Order(World, FString::Printf(TEXT("BC.Weather %s 0 now"), Soak.bAtHome ? TEXT("Clear") : Weathers[Soak.Dice.RandHelper(UE_ARRAY_COUNT(Weathers))]));
		++Soak.Places;
		Go(Soak, EDoing::Arrive);
	}

	/** Alive, free and with bullets: the test goes on whatever the town does. */
	void Care(FSoak& Soak, APlayerController& Player)
	{
		if (IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(FindBody(Player)))
		{
			const EBCCondition Condition = Fighter->GetCondition();
			if (Condition == EBCCondition::Down)
			{
				Note(Soak.Done, TEXT("was shot down"));
				Fighter->Revive(100.f);
			}
			else if (Condition == EBCCondition::Able)
			{
				Fighter->Heal(100.f);
			}
		}
		if (IBCLawPlayerInterface* Law = IBCLawPlayerInterface::Get(Player.PlayerState))
		{
			if (Law->GetCustodyState() == EBCCustody::Jailed)
			{
				Note(Soak.Done, TEXT("asked to leave jail"));
				Law->RequestJailChoice(EBCJailChoice::PayFine);
			}
		}
	}

	void WalkTowards(FSoak& Soak, APlayerController& Player, const FVector& Goal)
	{
		const FVector At = FindBody(Player)->GetActorLocation();
		Player.SetControlRotation(FRotator(-4.0, (Goal - At).Rotation().Yaw, 0.0));
		Key(Soak, Player, EKeys::W, true);
	}

	void Drive(FSoak& Soak, UBCVehicleServiceBase& Service, APawn& Car, double Now)
	{
		const FVector At = Car.GetActorLocation();
		const double Speed = Car.GetVelocity().Size2D();
		while (Soak.RouteAt + 1 < Soak.Route.Num() && FVector::DistSquared2D(Soak.Route[Soak.RouteAt + 1], At) <= FVector::DistSquared2D(Soak.Route[Soak.RouteAt], At))
		{
			++Soak.RouteAt;
		}
		int32 Aim = Soak.RouteAt;
		double Ahead = 0.0;
		while (Aim + 1 < Soak.Route.Num() && Ahead < 900.0 + Speed * 0.7)
		{
			Ahead += FVector::Dist2D(Soak.Route[Aim + 1], Soak.Route[Aim]);
			++Aim;
		}
		const double Off = FMath::FindDeltaAngleDegrees(Car.GetActorRotation().Yaw, (Soak.Route[Aim] - At).Rotation().Yaw);
		if (Speed > 80.0)
		{
			Soak.StuckSince = Now;
		}
		if (Now - Soak.StuckSince > 4.0)
		{
			Note(Soak.Done, TEXT("backed out"));
			Soak.BackUntil = Now + 2.0;
			Soak.StuckSince = Now + 2.0;
		}
		if (Now < Soak.BackUntil)
		{
			Service.SetLocalDriveInput(-0.7f, 0.f, Off > 0.0 ? -1.f : 1.f, false);
			return;
		}
		const double Wish = FMath::Abs(Off) > 30.0 ? 500.0 : FMath::Abs(Off) > 12.0 ? 1000.0 : 2600.0;
		Service.SetLocalDriveInput(Speed < Wish ? 1.f : 0.f, Speed > Wish + 400.0 ? 0.7f : 0.f, FMath::Clamp(static_cast<float>(Off / 28.0), -1.f, 1.f), false);
	}

	bool Begin(FSoak& Soak)
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* One = Context.World();
			World = One && Context.WorldType == EWorldType::Game && One->HasBegunPlay() && One->GetNetMode() != NM_Client ? One : World;
		}
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player || !Cast<IBCCharacterInterface>(FindBody(*Player)))
		{
			return false;
		}
		Soak.World = World;
		Soak.GcBefore = FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([] { if (Active.IsValid()) { Active->Since.GcStart = FPlatformTime::Seconds(); } });
		Soak.GcAfter = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { if (Active.IsValid()) { Active->Since.GcMs += (FPlatformTime::Seconds() - Active->Since.GcStart) * 1000.0; } });
		Soak.LevelAdded = FWorldDelegates::LevelAddedToWorld.AddLambda([](ULevel*, UWorld*) { if (Active.IsValid()) { ++Active->Since.Levels; } });
		Soak.SyncLoad = FCoreDelegates::OnSyncLoadPackage.AddLambda([](const FString& Name)
		{
			if (IsInGameThread() && Active.IsValid())
			{
				Active->Since.FirstLoad = Active->Since.Loads++ == 0 ? Name : Active->Since.FirstLoad;
			}
		});
		Soak.Spawned = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([](AActor* Actor)
		{
			if (Active.IsValid() && Actor)
			{
				Active->Since.FirstActor = Active->Since.Actors++ == 0 ? Actor->GetClass()->GetName() : Active->Since.FirstActor;
			}
		}));
		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		Soak.Start = FString::Printf(TEXT("%s, map %s, level %d, window %d x %d, %s, %u GB"), *FDateTime::Now().ToString(), *World->GetMapName(), Settings ? static_cast<int32>(Settings->GetPreset()) : -1, Width, Height, *GRHIAdapterName, FPlatformMemory::GetConstants().TotalPhysicalGB);
		Soak.Began = FPlatformTime::Seconds();
		Order(World, TEXT("BC.Money 5000"));
		return true;
	}

	bool Step(float DeltaTime)
	{
		// Kept alive here: Finish lets go of it.
		const TSharedPtr<FSoak> Kept = Active;
		if (!Kept.IsValid())
		{
			return false;
		}
		FSoak& Soak = *Kept;
		const double Now = FPlatformTime::Seconds();
		if (Soak.Doing == EDoing::Wait)
		{
			if (Begin(Soak))
			{
				Go(Soak, EDoing::Rest);
				Soak.Place = TEXT("start");
			}
			else if (Now - Soak.DoingSince > 300.0)
			{
				Finish(TEXT("no running game with a player was found"));
				return false;
			}
			return true;
		}
		UWorld* World = Soak.World.Get();
		APlayerController* Player = World && !World->bIsTearingDown ? World->GetFirstPlayerController() : nullptr;
		if (!Player)
		{
			Finish(TEXT("stopped: the world is gone"));
			return false;
		}

		const float Ms = Soak.LastFrame > 0.0 ? static_cast<float>((Now - Soak.LastFrame) * 1000.0) : 0.f;
		Soak.LastFrame = Now;
		if (Ms > 0.f)
		{
			const float Gpu = static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
			Soak.Frames.Add(Ms);
			Soak.PlaceFrames.Add(Ms);
			Soak.MinuteFrames.Add(Ms);
			Soak.PlaceGpu.Add(Gpu);
			if (Ms > LongFrame)
			{
				CloseHitch(Soak, Ms, Gpu);
			}
		}
		Soak.Since = FSuspects();
		if (Now - Soak.Began > (Soak.Minute + 1) * 60.0)
		{
			WriteMinute(Soak, World);
		}
		if (Now - Soak.Began > Soak.Length)
		{
			EndPlace(Soak, World);
			Finish(TEXT("finished"));
			return false;
		}

		APawn* Pawn = FindBody(*Player);
		UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World);
		if (Now > Soak.NextCare)
		{
			Soak.NextCare = Now + 2.0;
			Soak.Peak = FMath::Max(Soak.Peak, Gigabytes());
			if (Pawn)
			{
				Care(Soak, *Player);
			}
		}
		// Dead and not back yet, or the controller holds the car.
		IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
		const double T = Now - Soak.DoingSince;
		if (!Pawn || !Person)
		{
			if (T > 90.0)
			{
				Note(Soak.Failed, TEXT("no body for 90 s"));
				Go(Soak, Soak.Doing);
			}
			return true;
		}
		const FVector At = Pawn->GetActorLocation();
		const AActor* Ride = Person->GetSeat().Vehicle;
		switch (Soak.Doing)
		{
		case EDoing::Rest:
			if (Soak.bAtHome && !Soak.bCounted && T > 6.0)
			{
				// Without what is only waiting to be thrown away.
				Soak.bCounted = true;
				GEngine->ForceGarbageCollection(true);
				// Our own long frame is not counted.
				Soak.LastFrame = 0.0;
			}
			if (T > (Soak.bAtHome ? 12.0 : 5.0))
			{
				if (Soak.bAtHome)
				{
					Soak.Homes.Add({ (Now - Soak.Began) / 60.0, Gigabytes(), GUObjectArray.GetObjectArrayNumMinusAvailable(), World->GetActorCount() });
				}
				if (Soak.Places == 0)
				{
					NextPlace(Soak, World, *Player, *Person);
				}
				else
				{
					Go(Soak, EDoing::Walk);
				}
			}
			break;
		case EDoing::Arrive:
		{
			// TeleportCharacter holds the person until the ground is there.
			const bool bThere = FVector::Dist2D(At, Soak.Spot) < 3000.0 && T > 4.0 && FMath::Abs(Pawn->GetVelocity().Z) < 10.0;
			if (bThere || T > 60.0)
			{
				Note(bThere ? Soak.Done : Soak.Failed, TEXT("arrived"));
				Go(Soak, EDoing::Rest);
			}
			break;
		}
		case EDoing::Walk:
			if (Now > Soak.NextTurn)
			{
				Soak.NextTurn = Now + 4.0;
				Soak.Heading = Soak.Dice.FRandRange(-180.f, 180.f);
			}
			WalkTowards(Soak, *Player, At + FRotator(0.0, Soak.Heading, 0.0).Vector() * 1000.0);
			Key(Soak, *Player, EKeys::LeftShift, T > 8.0);
			if (T > 16.0)
			{
				LetGo(Soak, *Player);
				Note(Soak.Done, TEXT("walked"));
				Person->TeleportCharacter(Soak.Spot, FRotator::ZeroRotator);
				Go(Soak, EDoing::Enter);
			}
			break;
		case EDoing::Enter:
		{
			// Through the front door towards the middle of the house; E twice a second in case something is in the way that opens.
			if (T < 2.0)
			{
				break;
			}
			const bool bIn = FVector::Dist2D(At, Soak.Inside) < 350.0;
			if (bIn && !Soak.bWasInside)
			{
				Soak.bWasInside = true;
			}
			if (Soak.bWasInside || T > 14.0)
			{
				WalkTowards(Soak, *Player, T > 18.0 ? Soak.Spot : Soak.Inside + FVector(FMath::Cos(Now) * 300.0, FMath::Sin(Now) * 300.0, 0.0));
			}
			else
			{
				WalkTowards(Soak, *Player, Soak.Inside);
				Key(Soak, *Player, EKeys::E, FMath::Frac(T * 0.7) < 0.12);
			}
			if (T > 28.0)
			{
				const bool bWas = Soak.bWasInside;
				LetGo(Soak, *Player);
				Note(bWas ? Soak.Done : Soak.Failed, TEXT("inside a house"));
				Person->TeleportCharacter(Soak.Spot, FRotator::ZeroRotator);
				Go(Soak, EDoing::Shoot);
			}
			break;
		}
		case EDoing::Shoot:
			if (IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(Pawn))
			{
				static const TCHAR* const Guns[] = { TEXT("revolver"), TEXT("bar"), TEXT("thompson") };
				if (!Soak.bCounted)
				{
					Soak.bCounted = true;
					Fighter->GiveWeapon(FName(Guns[Soak.Places % UE_ARRAY_COUNT(Guns)]), 60, true);
					Fighter->SetHolstered(false);
				}
				Player->SetControlRotation(FRotator(2.0, Soak.Heading + T * 40.0, 0.0));
				Fighter->SetAiming(T > 1.0 && T < 9.0);
				Fighter->SetTrigger(T > 2.0 && T < 9.0 && FMath::Frac(T) < 0.6);
				if (T > 9.5)
				{
					Fighter->SetHolstered(true);
					Note(Soak.Done, TEXT("shot"));
					Go(Soak, EDoing::GetIn);
				}
			}
			else
			{
				Note(Soak.Failed, TEXT("no fighter component"));
				Go(Soak, EDoing::GetIn);
			}
			break;
		case EDoing::GetIn:
		{
			if (!Service)
			{
				Go(Soak, EDoing::Sleep);
				break;
			}
			if (!Soak.bCounted)
			{
				Soak.bCounted = true;
				TArray<FName> Models;
				Service->GetModels(Models);
				const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
				FBCRoadPoint Road;
				if (Models.Num() == 0 || !Map || !Map->IsReady() || !Map->FindNearestRoad(Soak.Spot, 20000.f, Road))
				{
					Note(Soak.Failed, TEXT("no road or no car here"));
					Go(Soak, EDoing::Sleep);
					break;
				}
				FBCVehicleSpawn Spawn;
				// Every model in turn.
				Spawn.Model = Models[Soak.Model++ % Models.Num()];
				const FVector Side(-Road.Direction.Y, Road.Direction.X, 0.0);
				FVector Where = Road.Position + Side * FMath::Max(0.0, Road.HalfWidth * 0.5);
				Where.Z = FMath::Max(Where.Z, static_cast<double>(Map->GetGroundHeight(Where.X, Where.Y))) + 20.0;
				Spawn.Transform = FTransform(FRotator(0.0, Road.Direction.Rotation().Yaw, 0.0), Where);
				Spawn.Owner = TEXT("player");
				Spawn.Fuel = 1.f;
				Soak.Car = Service->SpawnVehicle(Spawn);
				Person->TeleportCharacter(Where + Side * 260.0 + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
				break;
			}
			APawn* Car = Soak.Car.Get();
			if (!Car)
			{
				Note(Soak.Failed, TEXT("no car was made"));
				Go(Soak, EDoing::Sleep);
				break;
			}
			if (Ride == Car)
			{
				// To another town if there is a road, however far: the time decides where it ends.
				const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
				Soak.Route.Reset();
				Soak.RouteAt = 0;
				for (int32 Try = 0; Try < 12 && Map && Soak.Route.Num() < 3; ++Try)
				{
					const TArray<FBCLot>& Lots = Map->GetLots();
					const FVector Goal = Lots.Num() > 0 ? Lots[Soak.Dice.RandHelper(Lots.Num())].Front : At;
					if (BCTestMap::IsSpotHere(World, Goal) && FVector::Dist2D(Goal, At) > 8000.0)
					{
						Service->FindRoute(Car->GetActorLocation(), Goal, Soak.Route);
					}
				}
				Soak.LastAt = At;
				Note(Soak.Route.Num() > 2 ? Soak.Done : Soak.Failed, TEXT("drove off"));
				Go(Soak, Soak.Route.Num() > 2 ? EDoing::Drive : EDoing::GetOut);
			}
			else if (T > 25.0)
			{
				Note(Soak.Failed, TEXT("got into the car"));
				Go(Soak, EDoing::Sleep);
			}
			else if (T > 4.0 && Now > Soak.NextTurn)
			{
				Soak.NextTurn = Now + 6.0;
				Service->RequestEnter(Car, 0);
			}
			break;
		}
		case EDoing::Drive:
		{
			APawn* Car = Soak.Car.Get();
			if (!Car || !Service || Ride != Car)
			{
				Note(Soak.Done, TEXT("lost the car"));
				Go(Soak, EDoing::Sleep);
				break;
			}
			Drive(Soak, *Service, *Car, Now);
			const double Moved = FVector::Dist2D(Car->GetActorLocation(), Soak.LastAt);
			Soak.DroveMetres += Moved < 1000.0 ? Moved * 0.01 : 0.0;
			Soak.LastAt = Car->GetActorLocation();
			if (T > 75.0 || FVector::Dist2D(Soak.LastAt, Soak.Route.Last()) < 2500.0)
			{
				Go(Soak, EDoing::GetOut);
			}
			break;
		}
		case EDoing::GetOut:
			if (!Ride)
			{
				Note(Soak.Done, TEXT("got out"));
				Go(Soak, EDoing::Sleep);
			}
			else if (T > 25.0)
			{
				Note(Soak.Failed, TEXT("got out"));
				if (IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Soak.Car.Get()))
				{
					Vehicle->TryExit(Pawn, true);
				}
				Go(Soak, EDoing::Sleep);
			}
			else if (Service)
			{
				Service->SetLocalDriveInput(0.f, 1.f, 0.f, true);
				if (T > 3.0 && Now > Soak.NextTurn)
				{
					Soak.NextTurn = Now + 5.0;
					Service->RequestExit();
				}
			}
			break;
		case EDoing::Sleep:
			if (!Soak.bCounted)
			{
				Soak.bCounted = true;
				if (IBCLawInterface* Law = IBCLawInterface::Get(World))
				{
					Law->ClearHeat(Player->PlayerState);
				}
				if (Soak.Places % 3 != 0 || Ride)
				{
					NextPlace(Soak, World, *Player, *Person);
					break;
				}
				Order(World, TEXT("BC.Sleep"));
				Note(Soak.Done, TEXT("slept"));
			}
			else if (T > 12.0)
			{
				NextPlace(Soak, World, *Player, *Person);
			}
			break;
		default:
			break;
		}
		return Active.IsValid();
	}

	void Start(const TArray<FString>& Args)
	{
		if (Args.Contains(TEXT("stop")))
		{
			Finish(TEXT("stopped by hand"));
			return;
		}
		Finish(TEXT("stopped: started again"));
		Active = MakeShared<FSoak>();
		Active->Length = 60.0 * (Args.Num() > 0 ? FMath::Clamp(FCString::Atod(*Args[0]), 1.0, 1440.0) : 30.0);
		Active->bQuit = Args.Contains(TEXT("quit"));
		Active->File = FPaths::ProfilingDir() / TEXT("BCPerf/soak.txt");
		Active->DoingSince = FPlatformTime::Seconds();
		Active->Began = Active->DoingSince;
		GLog->AddOutputDevice(&Active->Errors);
		// The log must not keep a catcher that is gone.
		static const FDelegateHandle Closing = FCoreDelegates::OnEnginePreExit.AddLambda([]
		{
			if (Active.IsValid())
			{
				Active->bQuit = false;
				Finish(TEXT("the game was closed"));
			}
		});
		Active->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step), 0.f);
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Soak: %.0f minutes, written to %s after every place"), Active->Length / 60.0, *FPaths::ConvertRelativePathToFull(Active->File));
	}

	FAutoConsoleCommand SoakCommand(TEXT("BC.Perf.Soak"), TEXT("BC.Perf.Soak <minutes> <quit>: an automatic player walks, enters houses, shoots, drives and sleeps all over the map and writes Saved/Profiling/BCPerf/soak.txt. BC.Perf.Soak stop ends it. Host only."), FConsoleCommandWithArgsDelegate::CreateStatic(&Start));
}

#endif
