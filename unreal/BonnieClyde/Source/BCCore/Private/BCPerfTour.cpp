#include "CoreMinimal.h"

// BC.Perf.Tour: the whole map in one round. Stands ten seconds at noon and ten at sunset in fifteen places, then drives the main roads between the towns once, about
// twelve kilometres at 80 km/h, and writes one table, the worst first: frame times, memory, ground, roads and houses that came too late, holes, people and cars that are stuck.
// One picture for each place. Scripts/tour.sh starts it. Uses only what `main` of 31 December 2026 has, so that this one file can be compiled there too.

#if !UE_BUILD_SHIPPING

#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "CollisionQueryParams.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "UnrealClient.h"
#include "UObject/UObjectGlobals.h"

namespace BCPerfTour
{
	/** Fifteen places all over the map, by the names of locations.json. */
	const TCHAR* const Places[] = { TEXT("dallas_bank"), TEXT("dallas_station"), TEXT("barrow_station"), TEXT("cement_works"), TEXT("grapevine_bank"), TEXT("boise_bank"), TEXT("stringtown_dance"), TEXT("commerce_mine"),
		TEXT("joplin_bank"), TEXT("joplin_hideout"), TEXT("hot_springs"), TEXT("gibsland_bank"), TEXT("shreveport_docks"), TEXT("kilgore_bank"), TEXT("eastham_farm") };
	/** The main roads between the towns. Through Dallas first, the fullest streets: when the time is short, the last ones are missing and not these. */
	const TCHAR* const Road[][2] = { { TEXT("dallas_station"), TEXT("dallas_bank") }, { TEXT("dallas_bank"), TEXT("barrow_station") }, { TEXT("barrow_station"), TEXT("grapevine_bank") }, { TEXT("kilgore_bank"), TEXT("dallas_bank") }, { TEXT("grapevine_bank"), TEXT("boise_bank") },
		{ TEXT("boise_bank"), TEXT("stringtown_dance") }, { TEXT("stringtown_dance"), TEXT("commerce_mine") }, { TEXT("commerce_mine"), TEXT("joplin_bank") }, { TEXT("gibsland_bank"), TEXT("shreveport_docks") }, { TEXT("shreveport_docks"), TEXT("kilgore_bank") } };
	constexpr int32 PlaceCount = UE_ARRAY_COUNT(Places);
	constexpr int32 LegCount = UE_ARRAY_COUNT(Road);
	const TCHAR* const HourNames[] = { TEXT("noon"), TEXT("sunset") };
	const TCHAR* const HourOrders[] = { TEXT("BC.Time 13 75"), TEXT("BC.Time 18.8 75") };
	constexpr double SettleSeconds = 7.0;
	constexpr double StandSeconds = 10.0;
	/** 80 km/h. */
	constexpr double Pace = 2220.0;
	/** Metres in front of the car where the road has to be there. */
	constexpr double Ahead[] = { 40.0, 80.0, 120.0, 180.0, 250.0, 350.0 };
	constexpr double HouseReach = 200.0;

	enum class EDoing : uint8 { Wait, Arrive, Settle, Stand, Picture, PutCar, GetIn, Drive, Done };

	/** The numbers of ten seconds in one place, or of one road. */
	struct FRow
	{
		FString Name;
		TArray<float> Frames, Gpu, Game, Render;
		double Gigabytes = 0.0;
		FString Notes;
	};

	/** What happened since the last frame: the usual reasons of a long one. */
	struct FSuspects
	{
		FString FirstLoad;
		FString FirstActor;
		double GcStart = 0.0;
		double GcMs = 0.0;
		int32 Loads = 0;
		int32 Levels = 0;
		int32 Actors = 0;
	};

	struct FHouse
	{
		double MissingAt = -1.0;
		bool bThere = false;
	};

	struct FTour
	{
		TWeakObjectPtr<UWorld> World;
		FTSTicker::FDelegateHandle Ticker;
		TArray<FRow> Rows;
		FRow Row;
		FSuspects Happened;
		FDelegateHandle GcBefore, GcAfter, LevelAdded, SyncLoad, Spawned;
		/** The longest frame of this row, also while arriving, and why. */
		double Longest = 0.0;
		FString LongestWhy;
		double LastAny = 0.0;
		double RecordAt = 0.0;
		bool bRecording = false;
		TArray<FVector> Route;
		TMap<int32, FHouse> Houses;
		TMap<TWeakObjectPtr<APawn>, FVector> Standing;
		TWeakObjectPtr<APawn> Car;
		FString Folder;
		FString Start;
		FVector Spot = FVector::ZeroVector;
		double Began = 0.0;
		double Length = 1380.0;
		double Since = 0.0;
		double LastFrame = 0.0;
		double NextCare = 0.0;
		double NextLook = 0.0;
		double NextTry = 0.0;
		double StuckSince = 0.0;
		double BackUntil = 0.0;
		double GroundAfter = -1.0;
		double Driven = 0.0;
		double DroveFor = 0.0;
		double NearestHole = 0.0;
		double HoleSeconds = 0.0;
		FVector HoleAt = FVector::ZeroVector;
		FVector LastAt = FVector::ZeroVector;
		float Yaw = 0.f;
		int32 Index = 0;
		int32 Hour = 0;
		int32 RouteAt = 0;
		int32 Falls = 0;
		int32 Stuck = 0;
		int32 LateHouses = 0;
		double NearestHouse = 1.0e9;
		EDoing Doing = EDoing::Wait;
		bool bQuit = false;
		bool bStat = false;
		bool bFell = false;
	};

	TSharedPtr<FTour> Active;

	double Gigabytes()
	{
		return static_cast<double>(FPlatformMemory::GetStats().UsedPhysical) / (1024.0 * 1024.0 * 1024.0);
	}

	void Order(UWorld* World, const FString& Command)
	{
		if (GEngine && World)
		{
			GEngine->Exec(World, *Command);
		}
	}

	/** The person of the player, also while the controller holds a car. */
	APawn* FindBody(const APlayerController& Player)
	{
		const IBCPlayerInterface* Ours = Cast<IBCPlayerInterface>(&Player);
		APawn* Person = Ours ? Ours->GetPlayerCharacter() : nullptr;
		return Person ? Person : ToRawPtr(Player.GetPawn());
	}

	float Part(TArray<float> Values, double Share)
	{
		if (Values.IsEmpty())
		{
			return 0.f;
		}
		Values.Sort();
		return Values[FMath::Clamp(FMath::FloorToInt32(Values.Num() * Share), 0, Values.Num() - 1)];
	}

	void Add(FString& Notes, const FString& More)
	{
		Notes += (Notes.IsEmpty() ? TEXT("") : TEXT("; ")) + More;
	}

	/** Written again after every row, so that a crash leaves everything up to the last one. */
	void Write(const FTour& Tour, const TCHAR* End)
	{
		TArray<const FRow*> Sorted;
		for (const FRow& Row : Tour.Rows)
		{
			Sorted.Add(&Row);
		}
		Sorted.Sort([](const FRow& A, const FRow& B) { return Part(A.Frames, 0.99) > Part(B.Frames, 0.99); });
		FString Text = TEXT("# BC.Perf.Tour, ") + Tour.Start + LINE_TERMINATOR;
		Text += FString::Printf(TEXT("end: %s, after %.1f minutes. Milliseconds; worst: the slowest hundredth of the frames. The worst place first.") LINE_TERMINATOR, End, (FPlatformTime::Seconds() - Tour.Began) / 60.0);
		Text += FString::Printf(TEXT("%-34s %6s %6s %6s %6s %6s %6s  %s") LINE_TERMINATOR, TEXT("place"), TEXT("worst"), TEXT("frame"), TEXT("game"), TEXT("render"), TEXT("chip"), TEXT("GB"), TEXT("what was seen"));
		for (const FRow* Row : Sorted)
		{
			Text += FString::Printf(TEXT("%-34s %6.1f %6.1f %6.1f %6.1f %6.1f %6.1f  %s") LINE_TERMINATOR, *Row->Name, Part(Row->Frames, 0.99), Part(Row->Frames, 0.5), Part(Row->Game, 0.5), Part(Row->Render, 0.5), Part(Row->Gpu, 0.5),
				Row->Gigabytes, *Row->Notes);
		}
		FFileHelper::SaveStringToFile(Text, *(Tour.Folder / TEXT("tour.txt")));
	}

	void Finish(const TCHAR* Why)
	{
		const TSharedPtr<FTour> Tour = Active;
		if (!Tour.IsValid())
		{
			return;
		}
		Active.Reset();
		FTSTicker::GetCoreTicker().RemoveTicker(Tour->Ticker);
		FCoreUObjectDelegates::GetPreGarbageCollectDelegate().Remove(Tour->GcBefore);
		FCoreUObjectDelegates::GetPostGarbageCollect().Remove(Tour->GcAfter);
		FWorldDelegates::LevelAddedToWorld.Remove(Tour->LevelAdded);
		FCoreDelegates::OnSyncLoadPackage.Remove(Tour->SyncLoad);
		if (UWorld* World = Tour->World.Get())
		{
			World->RemoveOnActorSpawnedHandler(Tour->Spawned);
		}
		Write(*Tour, Why);
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Tour: %s. Written to %s"), Why, *FPaths::ConvertRelativePathToFull(Tour->Folder));
		if (Tour->bQuit)
		{
			FPlatformMisc::RequestExit(false);
		}
	}

	void Go(FTour& Tour, EDoing Doing)
	{
		Tour.Doing = Doing;
		Tour.Since = FPlatformTime::Seconds();
		Tour.LastFrame = 0.0;
		Tour.NextTry = 0.0;
	}

	/** The threads are only timed while the engine shows them, and the text must not be in the pictures. */
	void ShowThreads(FTour& Tour, UWorld* World, bool bOn)
	{
		if (Tour.bStat != bOn)
		{
			Tour.bStat = bOn;
			Order(World, TEXT("stat unit"));
		}
	}

	/** Every frame, also those that belong to no measurement: loading happens there. */
	void Watch(FTour& Tour, double Now)
	{
		const double Ms = Tour.LastAny > 0.0 ? (Now - Tour.LastAny) * 1000.0 : 0.0;
		Tour.LastAny = Now;
		const FSuspects Was = Tour.Happened;
		Tour.Happened = FSuspects();
		if (Ms < 60.0 || Ms <= Tour.Longest)
		{
			return;
		}
		Tour.Longest = Ms;
		Tour.LongestWhy.Reset();
		if (Was.GcMs > Ms * 0.3)
		{
			Add(Tour.LongestWhy, FString::Printf(TEXT("garbage %.0f ms"), Was.GcMs));
		}
		if (Was.Loads > 0)
		{
			Add(Tour.LongestWhy, FString::Printf(TEXT("waited for %d files, first %s"), Was.Loads, *FPaths::GetBaseFilename(Was.FirstLoad)));
		}
		if (Was.Levels > 0)
		{
			Add(Tour.LongestWhy, FString::Printf(TEXT("%d pieces of the map"), Was.Levels));
		}
		if (Was.Actors > 3)
		{
			Add(Tour.LongestWhy, FString::Printf(TEXT("%d new actors, first %s"), Was.Actors, *Was.FirstActor));
		}
		if (const double Chip = FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); Chip > Ms * 0.7)
		{
			Add(Tour.LongestWhy, FString::Printf(TEXT("chip %.0f ms"), Chip));
		}
	}

	void Measure(FTour& Tour, double Now)
	{
		if (Tour.LastFrame > 0.0)
		{
			Tour.Row.Frames.Add(static_cast<float>((Now - Tour.LastFrame) * 1000.0));
			Tour.Row.Gpu.Add(static_cast<float>(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles())));
			if (const FStatUnitData* Unit = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetStatUnitData() : nullptr)
			{
				Tour.Row.Game.Add(Unit->GameThreadTime);
				Tour.Row.Render.Add(Unit->RenderThreadTime);
			}
		}
		Tour.LastFrame = Now;
	}

	void CloseRow(FTour& Tour)
	{
		Tour.Row.Gigabytes = Gigabytes();
		if (Tour.Longest > 0.0)
		{
			Add(Tour.Row.Notes, FString::Printf(TEXT("longest frame %.0f ms: %s"), Tour.Longest, Tour.LongestWhy.IsEmpty() ? TEXT("no known reason, perhaps a new shader") : *Tour.LongestWhy));
		}
		Tour.Longest = 0.0;
		Tour.LongestWhy.Reset();
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Tour: %s, worst %.1f ms, frame %.1f. %s"), *Tour.Row.Name, Part(Tour.Row.Frames, 0.99), Part(Tour.Row.Frames, 0.5), *Tour.Row.Notes);
		Tour.Rows.Add(MoveTemp(Tour.Row));
		Tour.Row = FRow();
		Write(Tour, TEXT("STILL RUNNING OR CRASHED"));
	}

	/** Is there something solid between these heights? */
	bool IsSolid(UWorld* World, const FVector& At, double Up, double Down, const AActor* Without, const AActor* AndWithout)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCPerfTour), false, Without);
		Params.AddIgnoredActor(AndWithout);
		FHitResult Hit;
		return World->LineTraceSingleByObjectType(Hit, At + FVector(0.0, 0.0, Up), At + FVector(0.0, 0.0, Down), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
	}

	/** Alive, free and not wanted: the round goes on whatever the town does. */
	void Care(const APlayerController& Player, UWorld* World)
	{
		if (IBCCombatantInterface* Fighter = IBCCombatantInterface::Get(FindBody(Player)))
		{
			if (Fighter->GetCondition() == EBCCondition::Down)
			{
				Fighter->Revive(100.f);
			}
			else if (Fighter->GetCondition() == EBCCondition::Able)
			{
				Fighter->Heal(100.f);
			}
		}
		if (IBCLawInterface* Law = IBCLawInterface::Get(World))
		{
			Law->ClearHeat(Player.PlayerState);
		}
	}

	// ---- standing

	void NextPlace(FTour& Tour, UWorld* World, IBCCharacterInterface& Person)
	{
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		// The roads need the larger half of the time.
		const bool bTime = FPlatformTime::Seconds() - Tour.Began < Tour.Length * 0.48;
		for (; Tour.Index < PlaceCount && bTime; ++Tour.Index)
		{
			const FBCLot* Lot = Map ? Map->FindLot(FName(Places[Tour.Index])) : nullptr;
			if (!Lot)
			{
				UE_LOG(LogBC, Warning, TEXT("BC.Perf.Tour: %s is not on this map"), Places[Tour.Index]);
				continue;
			}
			Tour.Spot = Lot->Front + FRotator(0.0, Lot->Yaw, 0.0).Vector() * 250.0;
			Tour.Spot.Z = Map->GetGroundHeight(Tour.Spot.X, Tour.Spot.Y);
			// Along the street, with the house at one side.
			Tour.Yaw = Lot->Yaw + 100.f;
			Tour.Hour = 0;
			Tour.GroundAfter = -1.0;
			Tour.bFell = false;
			Order(World, HourOrders[0]);
			Order(World, TEXT("BC.Weather Clear 0 now"));
			Person.TeleportCharacter(Tour.Spot + FVector(0.0, 0.0, 120.0), FRotator(0.0, Tour.Yaw, 0.0));
			Go(Tour, EDoing::Arrive);
			return;
		}
		Tour.Index = 0;
		Go(Tour, EDoing::PutCar);
	}

	/** Who is near, and where, at the beginning of the ten seconds. */
	void NoteStanding(FTour& Tour, UWorld* World)
	{
		Tour.Standing.Reset();
		for (TActorIterator<APawn> It(World); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), Tour.Spot) < 15000.0)
			{
				Tour.Standing.Add(*It, It->GetActorLocation());
			}
		}
	}

	void JudgeStanding(FTour& Tour, UWorld* World, const APawn* Self)
	{
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		int32 Cars = 0;
		int32 Walkers = 0;
		int32 Below = 0;
		FString First;
		for (const TPair<TWeakObjectPtr<APawn>, FVector>& Pair : Tour.Standing)
		{
			const APawn* Pawn = Pair.Key.Get();
			if (!Pawn || Pawn == Self)
			{
				continue;
			}
			const FVector At = Pawn->GetActorLocation();
			const double Moved = FVector::Dist2D(At, Pair.Value);
			bool bWrong = false;
			if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Pawn))
			{
				FBCVehicleReadout Readout;
				Vehicle->GetReadout(Readout);
				bWrong = Vehicle->GetOccupant(0) && Readout.bEngineOn && !Readout.bWrecked && Moved < 100.0;
				Cars += bWrong ? 1 : 0;
			}
			else if (const ACharacter* Person = Cast<ACharacter>(Pawn))
			{
				const UCharacterMovementComponent* Legs = Person->GetCharacterMovement();
				bWrong = Legs && Legs->GetCurrentAcceleration().SizeSquared2D() > 100.0 && Moved < 30.0;
				Walkers += bWrong ? 1 : 0;
			}
			if (Map && At.Z < Map->GetGroundHeight(At.X, At.Y) - 250.0 && !Map->FindTunnelAt(At) && !Map->FindLotAt(At))
			{
				++Below;
				bWrong = true;
			}
			if (bWrong && First.IsEmpty())
			{
				First = FString::Printf(TEXT(" (%s at %.0f %.0f)"), *Pawn->GetName(), At.X, At.Y);
			}
		}
		if (Cars + Walkers + Below > 0)
		{
			Add(Tour.Row.Notes, FString::Printf(TEXT("stuck: %d cars with a driver, %d people walking on the spot, %d below the ground%s"), Cars, Walkers, Below, *First));
		}
		Add(Tour.Row.Notes, FString::Printf(TEXT("%d people and cars near"), Tour.Standing.Num() - 1));
	}

	// ---- driving

	void StopRecording(FTour& Tour)
	{
		if (Tour.bRecording)
		{
			Tour.bRecording = false;
			// Not again on this road.
			Tour.RecordAt = TNumericLimits<double>::Max();
			Order(Tour.World.Get(), TEXT("CsvProfile Stop"));
		}
	}

	void CloseLeg(FTour& Tour)
	{
		StopRecording(Tour);
		Tour.RecordAt = 0.0;
		const double Hours = FMath::Max(0.001, Tour.DroveFor / 3600.0);
		Add(Tour.Row.Notes, FString::Printf(TEXT("%.1f km at %.0f km/h"), Tour.Driven / 100000.0, Tour.Driven / 100000.0 / Hours));
		if (Tour.NearestHole > 0.0)
		{
			Add(Tour.Row.Notes, FString::Printf(TEXT("road missing %.0f m ahead at %.0f %.0f, %.0f s in all"), Tour.NearestHole, Tour.HoleAt.X, Tour.HoleAt.Y, Tour.HoleSeconds));
		}
		if (Tour.LateHouses > 0)
		{
			Add(Tour.Row.Notes, FString::Printf(TEXT("%d houses came when the car was nearer than 120 m, the latest at %.0f m"), Tour.LateHouses, Tour.NearestHouse));
		}
		if (Tour.Falls > 0)
		{
			Add(Tour.Row.Notes, FString::Printf(TEXT("FELL THROUGH THE ROAD %d times"), Tour.Falls));
		}
		if (Tour.Stuck > 0)
		{
			Add(Tour.Row.Notes, FString::Printf(TEXT("stuck %d times"), Tour.Stuck));
		}
		CloseRow(Tour);
		Tour.Houses.Reset();
		Tour.Driven = Tour.DroveFor = Tour.NearestHole = Tour.HoleSeconds = 0.0;
		Tour.NearestHouse = 1.0e9;
		Tour.Falls = Tour.Stuck = Tour.LateHouses = Tour.RouteAt = 0;
		Tour.Route.Reset();
	}

	void DropCar(FTour& Tour)
	{
		if (APawn* Car = Tour.Car.Get())
		{
			if (IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car))
			{
				if (APawn* Driver = Vehicle->GetOccupant(0))
				{
					Vehicle->TryExit(Driver, true);
				}
			}
			Car->Destroy();
		}
		Tour.Car.Reset();
	}

	/** Looks along the road and at the houses beside it, before the car is there. */
	void LookAhead(FTour& Tour, UWorld* World, const APawn& Car, const APawn* Body, double Step)
	{
		const FVector At = Car.GetActorLocation();
		double Way = 0.0;
		int32 Next = 0;
		for (int32 Index = Tour.RouteAt; Index + 1 < Tour.Route.Num() && Next < UE_ARRAY_COUNT(Ahead); ++Index)
		{
			Way += FVector::Dist2D(Tour.Route[Index], Tour.Route[Index + 1]) / 100.0;
			if (Way < Ahead[Next])
			{
				continue;
			}
			if (!IsSolid(World, Tour.Route[Index + 1], 300.0, -300.0, &Car, Body))
			{
				Tour.HoleSeconds += Step;
				if (Tour.NearestHole <= 0.0 || Ahead[Next] < Tour.NearestHole)
				{
					Tour.NearestHole = Ahead[Next];
					Tour.HoleAt = Tour.Route[Index + 1];
				}
				// What lies behind the gap says nothing new.
				break;
			}
			while (Next < UE_ARRAY_COUNT(Ahead) && Way >= Ahead[Next])
			{
				++Next;
			}
		}
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		if (!Map)
		{
			return;
		}
		const TArray<FBCLot>& Lots = Map->GetLots();
		for (int32 Index = 0; Index < Lots.Num(); ++Index)
		{
			const double Metres = FVector::Dist2D(Lots[Index].Position, At) / 100.0;
			if (Metres > HouseReach)
			{
				continue;
			}
			FHouse& House = Tour.Houses.FindOrAdd(Index);
			if (House.bThere)
			{
				continue;
			}
			FVector Middle = Lots[Index].Position;
			Middle.Z = Map->GetGroundHeight(Middle.X, Middle.Y);
			if (!IsSolid(World, Middle, 4000.0, 200.0, &Car, Body))
			{
				// Some lots have no house at all. They stay like this and are not counted.
				House.MissingAt = Metres;
				continue;
			}
			House.bThere = true;
			if (House.MissingAt >= 0.0 && Metres < 120.0)
			{
				++Tour.LateHouses;
				Tour.NearestHouse = FMath::Min(Tour.NearestHouse, Metres);
			}
		}
	}

	void Drive(FTour& Tour, UBCVehicleServiceBase& Service, const APawn& Car, double Now)
	{
		const FVector At = Car.GetActorLocation();
		const double Speed = Car.GetVelocity().Size2D();
		while (Tour.RouteAt + 1 < Tour.Route.Num() && FVector::DistSquared2D(Tour.Route[Tour.RouteAt + 1], At) <= FVector::DistSquared2D(Tour.Route[Tour.RouteAt], At))
		{
			++Tour.RouteAt;
		}
		int32 Aim = Tour.RouteAt;
		double Way = 0.0;
		while (Aim + 1 < Tour.Route.Num() && Way < 900.0 + Speed * 0.7)
		{
			Way += FVector::Dist2D(Tour.Route[Aim + 1], Tour.Route[Aim]);
			++Aim;
		}
		const double Off = FMath::FindDeltaAngleDegrees(Car.GetActorRotation().Yaw, (Tour.Route[Aim] - At).Rotation().Yaw);
		// How much the road turns further on: at this speed the car needs its length of braking.
		int32 Far = Aim;
		while (Far + 1 < Tour.Route.Num() && Way < 1500.0 + Speed * 2.2)
		{
			Way += FVector::Dist2D(Tour.Route[Far + 1], Tour.Route[Far]);
			++Far;
		}
		const double Bend = Far > Aim ? FMath::Abs(FMath::FindDeltaAngleDegrees((Tour.Route[Aim] - At).Rotation().Yaw, (Tour.Route[Far] - Tour.Route[Aim]).Rotation().Yaw)) : 0.0;
		const double Turn = FMath::Max(FMath::Abs(Off), Bend * 0.8);
		if (Now < Tour.BackUntil)
		{
			Service.SetLocalDriveInput(-0.7f, 0.f, Off > 0.0 ? -1.f : 1.f, false);
			return;
		}
		const double Wish = Turn > 40.0 ? 500.0 : Turn > 22.0 ? 900.0 : Turn > 10.0 ? 1500.0 : Pace;
		Service.SetLocalDriveInput(Speed < Wish ? 1.f : 0.f, Speed > Wish + 350.0 ? 0.8f : 0.f, FMath::Clamp(static_cast<float>(Off / 28.0), -1.f, 1.f), false);
	}

	bool Begin(FTour& Tour)
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* One = Context.World();
			World = One && Context.WorldType == EWorldType::Game && One->HasBegunPlay() && One->GetNetMode() != NM_Client ? One : World;
		}
		const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player || !Cast<IBCCharacterInterface>(FindBody(*Player)))
		{
			return false;
		}
		Tour.World = World;
		Tour.GcBefore = FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([] { if (Active.IsValid()) { Active->Happened.GcStart = FPlatformTime::Seconds(); } });
		Tour.GcAfter = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { if (Active.IsValid()) { Active->Happened.GcMs += (FPlatformTime::Seconds() - Active->Happened.GcStart) * 1000.0; } });
		Tour.LevelAdded = FWorldDelegates::LevelAddedToWorld.AddLambda([](ULevel*, UWorld*) { if (Active.IsValid()) { ++Active->Happened.Levels; } });
		Tour.SyncLoad = FCoreDelegates::OnSyncLoadPackage.AddLambda([](const FString& Name)
		{
			if (IsInGameThread() && Active.IsValid())
			{
				Active->Happened.FirstLoad = Active->Happened.Loads++ == 0 ? Name : Active->Happened.FirstLoad;
			}
		});
		Tour.Spawned = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([](AActor* Fresh)
		{
			if (Active.IsValid() && Fresh)
			{
				Active->Happened.FirstActor = Active->Happened.Actors++ == 0 ? Fresh->GetClass()->GetName() : Active->Happened.FirstActor;
			}
		}));
		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		Tour.Start = FString::Printf(TEXT("%s, map %s, level %d, window %d x %d, %s, %u GB"), *FDateTime::Now().ToString(), *World->GetMapName(), Settings ? static_cast<int32>(Settings->GetPreset()) : -1, Width, Height, *GRHIAdapterName,
			FPlatformMemory::GetConstants().TotalPhysicalGB);
		return true;
	}

	bool Step(float DeltaTime)
	{
		// Kept alive here: Finish lets go of it.
		const TSharedPtr<FTour> Kept = Active;
		if (!Kept.IsValid())
		{
			return false;
		}
		FTour& Tour = *Kept;
		const double Now = FPlatformTime::Seconds();
		const double T = Now - Tour.Since;
		if (Tour.Doing == EDoing::Wait)
		{
			// Some seconds for the first loading, which belongs to no place.
			if (!Tour.World.IsValid())
			{
				if (Begin(Tour))
				{
					Tour.Since = Now;
				}
				else if (T > 400.0)
				{
					Finish(TEXT("no running game with a player was found"));
					return false;
				}
				return true;
			}
			if (T < 15.0)
			{
				return true;
			}
		}
		UWorld* World = Tour.World.Get();
		APlayerController* Player = World && !World->bIsTearingDown ? World->GetFirstPlayerController() : nullptr;
		if (!Player)
		{
			Finish(TEXT("stopped: the world is gone"));
			return false;
		}
		Watch(Tour, Now);
		if (Now - Tour.Began > Tour.Length)
		{
			if (Tour.Doing == EDoing::Drive)
			{
				Add(Tour.Row.Notes, TEXT("not to its end, the time was over"));
				CloseLeg(Tour);
			}
			Finish(TEXT("finished, the time was over before the last road"));
			return false;
		}
		APawn* Body = FindBody(*Player);
		IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Body);
		if (!Person)
		{
			// Dead and not back yet.
			return true;
		}
		if (Now > Tour.NextCare)
		{
			Tour.NextCare = Now + 2.0;
			Care(*Player, World);
		}
		UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World);
		const FVector At = Body->GetActorLocation();
		switch (Tour.Doing)
		{
		case EDoing::Wait:
			NextPlace(Tour, World, *Person);
			break;
		case EDoing::Arrive:
			if (Tour.GroundAfter < 0.0 && IsSolid(World, Tour.Spot, 150.0, -200.0, Body, nullptr))
			{
				Tour.GroundAfter = T;
			}
			if (Tour.GroundAfter >= 0.0 || T > 30.0)
			{
				Go(Tour, EDoing::Settle);
			}
			break;
		case EDoing::Settle:
			Player->SetControlRotation(FRotator(-2.0, Tour.Yaw, 0.0));
			if (T > SettleSeconds)
			{
				Tour.Row.Name = FString::Printf(TEXT("%s, %s"), Places[Tour.Index], HourNames[Tour.Hour]);
				if (Tour.Hour == 0)
				{
					Add(Tour.Row.Notes, Tour.GroundAfter >= 0.0 ? FString::Printf(TEXT("ground after %.1f s"), Tour.GroundAfter) : FString(TEXT("NO GROUND")));
				}
				ShowThreads(Tour, World, true);
				NoteStanding(Tour, World);
				Go(Tour, EDoing::Stand);
			}
			break;
		case EDoing::Stand:
			Measure(Tour, Now);
			Tour.bFell |= At.Z < Tour.Spot.Z - 300.0;
			if (T > StandSeconds)
			{
				if (Tour.bFell)
				{
					Add(Tour.Row.Notes, TEXT("FELL THROUGH THE GROUND"));
				}
				JudgeStanding(Tour, World, Body);
				CloseRow(Tour);
				ShowThreads(Tour, World, false);
				Go(Tour, EDoing::Picture);
			}
			break;
		case EDoing::Picture:
			// One picture of a place, at noon. A few frames, so that the text of the threads is gone.
			if (Tour.Hour == 0 && Tour.NextTry <= 0.0 && T > 0.4)
			{
				Tour.NextTry = Now;
				FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(Tour.Folder / FString::Printf(TEXT("tour_%s.png"), Places[Tour.Index])), false, false);
			}
			if (T > (Tour.Hour == 0 ? 2.0 : 0.2))
			{
				if (++Tour.Hour < UE_ARRAY_COUNT(HourNames))
				{
					Order(World, HourOrders[Tour.Hour]);
					Go(Tour, EDoing::Settle);
				}
				else
				{
					++Tour.Index;
					NextPlace(Tour, World, *Person);
				}
			}
			break;
		case EDoing::PutCar:
		{
			const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
			if (Tour.Index >= LegCount || !Service || !Map)
			{
				Finish(Service && Map ? TEXT("finished") : TEXT("finished without driving: this map has no roads or no cars"));
				return false;
			}
			DropCar(Tour);
			if (Tour.Route.IsEmpty())
			{
				const FBCLot* From = Map->FindLot(FName(Road[Tour.Index][0]));
				const FBCLot* To = Map->FindLot(FName(Road[Tour.Index][1]));
				if (!From || !To || !Service->FindRoute(From->Front, To->Front, Tour.Route) || Tour.Route.Num() < 5)
				{
					Tour.Row.Name = FString::Printf(TEXT("road %s - %s"), Road[Tour.Index][0], Road[Tour.Index][1]);
					Add(Tour.Row.Notes, TEXT("NO WAY was found"));
					CloseLeg(Tour);
					++Tour.Index;
					break;
				}
				Tour.RouteAt = 0;
				Tour.Row.Name = FString::Printf(TEXT("road %s - %s"), Road[Tour.Index][0], Road[Tour.Index][1]);
				if (Tour.Index == 0)
				{
					Order(World, HourOrders[0]);
				}
			}
			if (Tour.RouteAt + 3 >= Tour.Route.Num())
			{
				CloseLeg(Tour);
				++Tour.Index;
				break;
			}
			// The ground first: the car is put there when it has come.
			Tour.Spot = Tour.Route[Tour.RouteAt];
			if (Tour.NextTry <= 0.0)
			{
				Tour.NextTry = Now;
				Person->TeleportCharacter(Tour.Spot + FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator);
			}
			if ((T > 3.0 && IsSolid(World, Tour.Spot, 150.0, -200.0, Body, nullptr)) || T > 25.0)
			{
				TArray<FName> Models;
				Service->GetModels(Models);
				FBCVehicleSpawn Spawn;
				Spawn.Model = Models.Contains(FName(TEXT("ford_v8_b400"))) || Models.IsEmpty() ? FName(TEXT("ford_v8_b400")) : Models[0];
				const FVector Along = (Tour.Route[Tour.RouteAt + 2] - Tour.Spot).GetSafeNormal2D();
				Spawn.Transform = FTransform(FRotator(0.0, Along.Rotation().Yaw, 0.0), Tour.Spot + FVector(0.0, 0.0, 30.0));
				Spawn.Owner = TEXT("player");
				Spawn.Fuel = 1.f;
				Tour.Car = Service->SpawnVehicle(Spawn);
				Person->TeleportCharacter(Tour.Spot + FVector(-Along.Y, Along.X, 0.0) * -260.0 + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
				Go(Tour, EDoing::GetIn);
			}
			break;
		}
		case EDoing::GetIn:
			if (Tour.Car.IsValid() && Person->GetSeat().Vehicle == Tour.Car.Get())
			{
				if (IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Tour.Car.Get()))
				{
					Vehicle->SetProtected(true);
				}
				Tour.LastAt = Tour.Car->GetActorLocation();
				Tour.StuckSince = Now + 4.0;
				ShowThreads(Tour, World, true);
				Go(Tour, EDoing::Drive);
				if (Tour.RecordAt <= 0.0)
				{
					Tour.RecordAt = Now + 12.0;
				}
			}
			else if (!Tour.Car.IsValid() || T > 30.0)
			{
				Add(Tour.Row.Notes, Tour.Car.IsValid() ? TEXT("could not get into the car") : TEXT("no car was made"));
				DropCar(Tour);
				CloseLeg(Tour);
				++Tour.Index;
				Go(Tour, EDoing::PutCar);
			}
			else if (T > 2.0 && Now > Tour.NextTry && Service)
			{
				Tour.NextTry = Now + 6.0;
				Service->RequestEnter(Tour.Car.Get(), 0);
			}
			break;
		case EDoing::Drive:
		{
			const APawn* Car = Tour.Car.Get();
			const bool bIn = Car && Service && Person->GetSeat().Vehicle == Car;
			const FVector Where = bIn ? Car->GetActorLocation() : At;
			const bool bFell = Where.Z < Tour.Route[Tour.RouteAt].Z - 400.0;
			if (!bIn || bFell || Now - Tour.StuckSince > 14.0)
			{
				// Again, a little further on. Three times on one road, then the next.
				Tour.Falls += bFell ? 1 : 0;
				Tour.Stuck += bFell ? 0 : 1;
				Add(Tour.Row.Notes, FString::Printf(TEXT("%s at %.0f %.0f"), bFell ? TEXT("fell") : bIn ? TEXT("stuck") : TEXT("lost the car"), Where.X, Where.Y));
				for (double Way = 0.0; Tour.RouteAt + 1 < Tour.Route.Num() && Way < 4000.0; ++Tour.RouteAt)
				{
					Way += FVector::Dist2D(Tour.Route[Tour.RouteAt], Tour.Route[Tour.RouteAt + 1]);
				}
				if (Tour.Falls + Tour.Stuck >= 3)
				{
					Tour.RouteAt = Tour.Route.Num() - 1;
				}
				Go(Tour, EDoing::PutCar);
				break;
			}
			Measure(Tour, Now);
			// Twenty seconds of each road with every thread and part, when the car is at speed.
			if (!Tour.bRecording && Tour.RecordAt > 0.0 && Now > Tour.RecordAt)
			{
				Tour.bRecording = true;
				Tour.RecordAt = Now + 20.0;
				Order(World, TEXT("CsvProfile Start"));
				UE_LOG(LogBC, Display, TEXT("BC.Perf.Tour: csv of %s"), *Tour.Row.Name);
			}
			else if (Tour.bRecording && Now > Tour.RecordAt)
			{
				StopRecording(Tour);
			}
			Player->SetControlRotation(FRotator(-4.0, Car->GetActorRotation().Yaw, 0.0));
			Drive(Tour, *Service, *Car, Now);
			if (Car->GetVelocity().Size2D() > 100.0 && Now > Tour.BackUntil)
			{
				Tour.StuckSince = Now;
			}
			else if (Now - Tour.StuckSince > 4.0 && Now - Tour.StuckSince < 5.0 && Now > Tour.BackUntil)
			{
				Tour.BackUntil = Now + 2.0;
			}
			const double Moved = FVector::Dist2D(Where, Tour.LastAt);
			Tour.Driven += Moved < 1500.0 ? Moved : 0.0;
			Tour.DroveFor += DeltaTime;
			Tour.LastAt = Where;
			if (Now > Tour.NextLook)
			{
				Tour.NextLook = Now + 0.4;
				LookAhead(Tour, World, *Car, Body, 0.4);
			}
			if (FVector::Dist2D(Where, Tour.Route.Last()) < 2500.0 || Tour.RouteAt + 3 >= Tour.Route.Num())
			{
				CloseLeg(Tour);
				++Tour.Index;
				Go(Tour, EDoing::PutCar);
			}
			break;
		}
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
		Active = MakeShared<FTour>();
		Active->Length = 60.0 * (Args.Num() > 0 ? FMath::Clamp(FCString::Atod(*Args[0]), 3.0, 240.0) : 23.0);
		Active->bQuit = Args.Contains(TEXT("quit"));
		Active->Folder = FPaths::ProfilingDir() / TEXT("BCPerf/Tour");
		Active->Began = FPlatformTime::Seconds();
		Active->Since = Active->Began;
		Active->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step), 0.f);
		UE_LOG(LogBC, Display, TEXT("BC.Perf.Tour: %.0f minutes, written to %s"), Active->Length / 60.0, *FPaths::ConvertRelativePathToFull(Active->Folder));
	}

	FAutoConsoleCommand TourCommand(TEXT("BC.Perf.Tour"), TEXT("BC.Perf.Tour <minutes> <quit>: stands in fifteen places at noon and at sunset, drives the main roads once and writes Saved/Profiling/BCPerf/Tour/tour.txt. BC.Perf.Tour stop ends it. The whole map, host only."), FConsoleCommandWithArgsDelegate::CreateStatic(&Start));
}

#endif
