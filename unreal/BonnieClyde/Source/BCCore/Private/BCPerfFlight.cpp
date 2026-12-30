#include "CoreMinimal.h"

// BC.Perf.Flight: the same places, hours, weather and drive on every computer, so that two measurements can be compared.
// What to do with the result: docs/unreal/performance.md.

#if !UE_BUILD_SHIPPING

#include "BCDataSubsystem.h"
#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UObjectIterator.h"

namespace BCPerfFlight
{
	struct FStop
	{
		const TCHAR* Name;
		/** From locations.json. */
		const TCHAR* Place;
		/** Set: drive there along the roads instead of standing still. */
		const TCHAR* DriveTo;
		const TCHAR* Time;
		const TCHAR* Weather;
	};

	const FStop Stops[] = {
		{ TEXT("dallas_noon"), TEXT("dallas_theatre"), nullptr, TEXT("BC.Time 13"), TEXT("BC.Weather Clear 0 now") },
		{ TEXT("dallas_night"), TEXT("dallas_theatre"), nullptr, TEXT("BC.Time 20.5"), TEXT("BC.Weather Clear 0 now") },
		{ TEXT("dallas_storm_sunset"), TEXT("dallas_bank"), nullptr, TEXT("BC.Time 18.2"), TEXT("BC.Weather Storm 0 now") },
		{ TEXT("drive_130"), TEXT("barrow_station"), TEXT("joplin_saloon"), TEXT("BC.Time 15"), TEXT("BC.Weather Clear 0 now") },
		{ TEXT("prairie_dust"), TEXT("dust_farm"), nullptr, TEXT("BC.Time 14"), TEXT("BC.Weather DustStorm 0 now") },
		{ TEXT("woods"), TEXT("dexfield_park"), nullptr, TEXT("BC.Time 16"), TEXT("BC.Weather Clear 0 now") },
	};
	constexpr int32 NumStops = UE_ARRAY_COUNT(Stops);
	/** cm a second: 130 km/h. */
	constexpr double DriveSpeed = 3611.0;
	constexpr double LongestDrive = 75.0;
	constexpr double EyeHeight = 170.0;

	struct FFlight
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		FTSTicker::FDelegateHandle Ticker;
		TArray<FVector> Road;
		TArray<float> Frames;
		FString Report;
		FVector Stand = FVector::ZeroVector;
		double StageStart = 0.0;
		double LastFrame = 0.0;
		double Driven = 0.0;
		double Settle = 15.0;
		double Seconds = 20.0;
		int32 Stop = INDEX_NONE;
		int32 RoadPoint = 0;
		bool bRecording = false;
		bool bWeatherSent = false;
	};

	TSharedPtr<FFlight> Flight;

	void Run(UWorld* World, const TCHAR* Command)
	{
		if (GEngine && World && Command)
		{
			GEngine->Exec(World, Command);
		}
	}

	void SetVariable(const TCHAR* Name, const TCHAR* Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Variable->Set(Value, ECVF_SetByConsole);
		}
	}

	FVector FindPlace(const UWorld* World, const TCHAR* Id)
	{
		FVector At = FVector::ZeroVector;
		if (const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World))
		{
			if (const FBCLocation* Location = Data->FindLocation(FName(Id)))
			{
				At = Location->Position;
			}
		}
		if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World))
		{
			if (Map->IsReady())
			{
				if (const FBCLot* Lot = Map->FindLot(FName(Id)))
				{
					// On the pavement in front of the door.
					At = Lot->Front + FRotator(0.0, Lot->Yaw, 0.0).Vector() * 300.0;
				}
				At.Z = Map->GetGroundHeight(At.X, At.Y);
			}
		}
		return At;
	}

	/** What is loaded: the numbers that docs/unreal/performance.md predicts. */
	FString CountScene(const UWorld* World)
	{
		int32 Components = 0;
		int64 Instances = 0;
		int64 SolidInstances = 0;
		int32 Lights = 0;
		int32 Burning = 0;
		int32 Shadowed = 0;
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			if (It->GetWorld() != World || !It->IsRegistered())
			{
				continue;
			}
			++Components;
			if (const UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(*It))
			{
				Instances += Instanced->GetInstanceCount();
				SolidInstances += Instanced->IsCollisionEnabled() ? Instanced->GetInstanceCount() : 0;
			}
		}
		for (TObjectIterator<ULightComponent> It; It; ++It)
		{
			if (It->GetWorld() == World && It->IsRegistered())
			{
				++Lights;
				if (It->GetVisibleFlag())
				{
					++Burning;
					Shadowed += It->CastShadows ? 1 : 0;
				}
			}
		}
		const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
		return FString::Printf(TEXT("%d actors, %d primitives, %lld instances (%lld solid), %d lights (%d on, %d with shadows), %.2f GB used"),
			World->GetActorCount(), Components, Instances, SolidInstances, Lights, Burning, Shadowed, static_cast<double>(Memory.UsedPhysical) / (1024.0 * 1024.0 * 1024.0));
	}

	FString Summarise(TArray<float> Frames)
	{
		if (Frames.Num() < 10)
		{
			return TEXT("too few frames");
		}
		Frames.Sort();
		double Sum = 0.0;
		int32 Over16 = 0;
		int32 Over33 = 0;
		int32 Over100 = 0;
		for (const float Ms : Frames)
		{
			Sum += Ms;
			Over16 += Ms > 17.f ? 1 : 0;
			Over33 += Ms > 34.f ? 1 : 0;
			Over100 += Ms > 100.f ? 1 : 0;
		}
		const auto Part = [&Frames](double Share) { return Frames[FMath::Clamp(FMath::FloorToInt32(Frames.Num() * Share), 0, Frames.Num() - 1)]; };
		return FString::Printf(TEXT("%d frames, mean %.1f ms, median %.1f, 95%% %.1f, 99%% %.1f, worst %.0f; over 17 ms: %d, over 34: %d, over 100: %d"),
			Frames.Num(), Sum / Frames.Num(), Part(0.5), Part(0.95), Part(0.99), Frames.Last(), Over16, Over33, Over100);
	}

	void Tell(FFlight& This, const FString& Line)
	{
		UE_LOG(LogBC, Display, TEXT("BC.Perf: %s"), *Line);
		This.Report += Line + LINE_TERMINATOR;
	}

	void Finish(const TCHAR* Why)
	{
		if (!Flight.IsValid())
		{
			return;
		}
		const TSharedPtr<FFlight> Done = Flight;
		Flight.Reset();
		FTSTicker::GetCoreTicker().RemoveTicker(Done->Ticker);
		if (UWorld* World = Done->World.Get())
		{
			if (Done->bRecording)
			{
				Run(World, TEXT("CsvProfile Stop"));
			}
			Run(World, TEXT("BC.Weather auto"));
			APlayerController* Player = World->GetFirstPlayerController();
			if (Player && Player->GetPawn())
			{
				Player->SetViewTarget(Player->GetPawn());
			}
			if (ACameraActor* Camera = Done->Camera.Get())
			{
				Camera->Destroy();
			}
		}
		SetVariable(TEXT("wp.Runtime.PlayerController.ForceUsingCameraAsStreamingSource"), TEXT("0"));
		Tell(*Done, Why);
		const FString File = FPaths::ProfilingDir() / TEXT("BCPerf") / (FDateTime::Now().ToString() + TEXT(".txt"));
		FFileHelper::SaveStringToFile(Done->Report, *File);
		UE_LOG(LogBC, Display, TEXT("BC.Perf: written to %s, frame by frame in %s. Restart the game before playing on."), *FPaths::ConvertRelativePathToFull(File), *FPaths::ConvertRelativePathToFull(FPaths::ProfilingDir() / TEXT("CSV")));
	}

	void BeginStop(FFlight& This, UWorld* World, APlayerController& Player)
	{
		const FStop& Stop = Stops[This.Stop];
		This.bRecording = false;
		This.bWeatherSent = false;
		This.StageStart = FPlatformTime::Seconds();
		This.Driven = 0.0;
		This.RoadPoint = 0;
		This.Road.Reset();
		This.Stand = FindPlace(World, Stop.Place);
		if (Stop.DriveTo)
		{
			const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
			if (!Map || !Map->IsReady() || !Map->FindRoute(This.Stand, FindPlace(World, Stop.DriveTo), This.Road) || This.Road.Num() < 2)
			{
				This.Road.Reset();
				Tell(This, TEXT("no road found: standing still instead of driving"));
			}
			else
			{
				This.Stand = This.Road[0];
			}
		}
		Run(World, Stop.Time);
		// The crowd, the traffic and the staff live around the body, not around the camera.
		if (APawn* Pawn = Player.GetPawn())
		{
			const FVector Body = This.Stand + FVector(0.0, 0.0, 120.0);
			if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
			{
				Person->TeleportCharacter(Body, FRotator::ZeroRotator);
			}
			else
			{
				Pawn->TeleportTo(Body, FRotator::ZeroRotator, false, true);
			}
		}
	}

	void MoveCamera(FFlight& This, ACameraActor& Camera, double InStage, float DeltaTime)
	{
		if (This.Road.Num() < 2)
		{
			// Once round in the time of the recording.
			const double Yaw = This.bRecording ? 360.0 * InStage / FMath::Max(1.0, This.Seconds) : 0.0;
			Camera.SetActorLocationAndRotation(This.Stand + FVector(0.0, 0.0, EyeHeight), FRotator(-2.0, Yaw, 0.0));
			return;
		}
		if (This.bRecording)
		{
			This.Driven += DriveSpeed * FMath::Min(DeltaTime, 0.25f);
			while (This.RoadPoint + 2 < This.Road.Num() && This.Driven > FVector::Dist(This.Road[This.RoadPoint], This.Road[This.RoadPoint + 1]))
			{
				This.Driven -= FVector::Dist(This.Road[This.RoadPoint], This.Road[This.RoadPoint + 1]);
				++This.RoadPoint;
			}
		}
		const FVector From = This.Road[This.RoadPoint];
		const FVector To = This.Road[This.RoadPoint + 1];
		const FVector Ahead = This.Road[FMath::Min(This.RoadPoint + 8, This.Road.Num() - 1)];
		const FVector At = FMath::Lerp(From, To, FMath::Clamp(This.Driven / FMath::Max(1.0, FVector::Dist(From, To)), 0.0, 1.0));
		Camera.SetActorLocationAndRotation(At + FVector(0.0, 0.0, EyeHeight), FRotator(-2.0, (Ahead - At).Rotation().Yaw, 0.0));
	}

	bool Step(float DeltaTime)
	{
		// Kept alive here: Finish lets go of it.
		const TSharedPtr<FFlight> Held = Flight;
		if (!Held.IsValid())
		{
			return false;
		}
		FFlight& This = *Held;
		UWorld* World = This.World.Get();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ACameraActor* Camera = This.Camera.Get();
		if (!World || World->bIsTearingDown || !Player || !Camera)
		{
			Finish(TEXT("stopped: the world is gone"));
			return false;
		}
		if (Player->GetViewTarget() != Camera)
		{
			// A new body takes the camera back.
			Player->SetViewTarget(Camera);
		}

		const double Now = FPlatformTime::Seconds();
		const double InStage = Now - This.StageStart;
		if (This.bRecording && This.LastFrame > 0.0)
		{
			This.Frames.Add(static_cast<float>((Now - This.LastFrame) * 1000.0));
		}
		This.LastFrame = Now;
		MoveCamera(This, *Camera, InStage, DeltaTime);

		if (!This.bRecording)
		{
			if (!This.bWeatherSent && InStage > 1.0)
			{
				// Weather comes to where the camera is, so the camera has to be there first.
				This.bWeatherSent = true;
				Run(World, Stops[This.Stop].Weather);
			}
			if (InStage > This.Settle)
			{
				This.bRecording = true;
				This.StageStart = Now;
				This.LastFrame = 0.0;
				This.Frames.Reset();
				Run(World, TEXT("CsvProfile Start"));
			}
			return true;
		}
		const bool bDriving = This.Road.Num() >= 2;
		const bool bArrived = bDriving && This.RoadPoint + 2 >= This.Road.Num();
		if (bArrived || InStage > (bDriving ? LongestDrive : This.Seconds))
		{
			Run(World, TEXT("CsvProfile Stop"));
			This.bRecording = false;
			Tell(This, FString::Printf(TEXT("%d %s: %s"), This.Stop + 1, Stops[This.Stop].Name, *Summarise(This.Frames)));
			Tell(This, TEXT("    ") + CountScene(World));
			if (++This.Stop >= NumStops)
			{
				Finish(TEXT("finished"));
				return false;
			}
			BeginStop(This, World, *Player);
		}
		return true;
	}

	void Start(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!World || !World->IsGameWorld() || World->GetNetMode() == NM_Client || !Player)
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Perf.Flight works in a running game on the host, best in a packaged or -game window and not in the editor."));
			return;
		}
		Finish(TEXT("stopped: started again"));

		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACameraActor* Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator, Parameters);
		if (!Camera)
		{
			return;
		}
		Camera->GetCameraComponent()->SetFieldOfView(82.f);
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);

		Flight = MakeShared<FFlight>();
		Flight->World = World;
		Flight->Camera = Camera;
		Flight->Seconds = Args.Num() > 0 ? FMath::Clamp(FCString::Atod(*Args[0]), 5.0, 120.0) : 20.0;
		Flight->Settle = Args.Num() > 1 ? FMath::Clamp(FCString::Atod(*Args[1]), 3.0, 120.0) : 15.0;
		Flight->Stop = 0;

		// No ceiling: the cost of a frame is wanted, not sixty frames.
		SetVariable(TEXT("t.MaxFPS"), TEXT("0"));
		SetVariable(TEXT("bc.FrameKeeper"), TEXT("0"));
		SetVariable(TEXT("r.VSync"), TEXT("0"));
		SetVariable(TEXT("r.GPUCsvStatsEnabled"), TEXT("1"));
		SetVariable(TEXT("wp.Runtime.PlayerController.ForceUsingCameraAsStreamingSource"), TEXT("1"));

		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		const IConsoleVariable* Percentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
		Tell(*Flight, FString::Printf(TEXT("%s, level %d, hardware rays %d, window %d x %d, r.ScreenPercentage %s, %d player(s)"), *FDateTime::Now().ToString(), Settings ? static_cast<int32>(Settings->GetPreset()) : -1, Settings && Settings->UsesHardwareRayTracing() ? 1 : 0, Width, Height, Percentage ? *Percentage->GetString() : TEXT("?"), World->GetNumPlayerControllers()));
		Player->SetViewTarget(Camera);
		BeginStop(*Flight, World, *Player);
		Flight->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step), 0.f);
	}

	void Stop()
	{
		Finish(TEXT("stopped by hand"));
	}

	void Count(const TArray<FString>& Args, UWorld* World)
	{
		if (World)
		{
			UE_LOG(LogBC, Display, TEXT("BC.Perf: %s"), *CountScene(World));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs FlightCommand(TEXT("BC.Perf.Flight"), TEXT("BC.Perf.Flight <seconds a place> <seconds to settle>: flies the camera over six fixed places and measures them. About 5 minutes."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Start));
	FAutoConsoleCommandWithWorldAndArgs CountCommand(TEXT("BC.Perf.Count"), TEXT("BC.Perf.Count: how much is loaded now."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Count));
	FAutoConsoleCommand StopCommand(TEXT("BC.Perf.Stop"), TEXT("BC.Perf.Stop: ends the flight early and keeps what was measured."), FConsoleCommandDelegate::CreateStatic(&Stop));
}

#endif
