#include "CoreMinimal.h"

// BC.Perf.Passes: what each part of a picture costs on this computer. Stands at fixed places, switches one thing off after the other and
// writes the difference. Scripts/perf_passes.sh starts the game, runs it and collects the result; docs/unreal/performance.md explains it.

#if !UE_BUILD_SHIPPING

#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RHIGlobals.h"

namespace BCPerfPasses
{
	/** The views of Content/Data/Look/views.json, so that a number belongs to a picture. */
	struct FPlace
	{
		const TCHAR* Name;
		FVector2D At;
		FVector2D Look;
		/** Above the ground, or a height of the map when bInside. */
		double Up;
		double LookUp;
		float Angle;
		bool bInside;
		const TCHAR* Time;
	};

	const FPlace Places[] = {
		{ TEXT("noon"), FVector2D(-6720.0, -76300.0), FVector2D(-6640.0, -69000.0), 165.0, 190.0, 58.f, false, TEXT("BC.Time 13 75") },
		{ TEXT("sunset"), FVector2D(-6760.0, -62200.0), FVector2D(-6700.0, -70500.0), 165.0, 200.0, 50.f, false, TEXT("BC.Time 18.8 75") },
		{ TEXT("bank"), FVector2D(-5547.0, -70976.0), FVector2D(-4907.0, -71708.0), 6198.0, 6150.0, 68.f, true, TEXT("BC.Time 11 75") },
		{ TEXT("night"), FVector2D(-6720.0, -73900.0), FVector2D(-5300.0, -71300.0), 165.0, 190.0, 58.f, false, TEXT("BC.Time 21.2 75") },
	};

	struct FTest
	{
		const TCHAR* Name;
		/** name=value|name=value. A name with a blank in front of its value instead is a command. */
		const TCHAR* Set;
	};

	const FTest Tests[] = {
		{ TEXT("pixels: half as wide and high"), TEXT("r.ScreenPercentage=31") },
		{ TEXT("pixels: every one drawn"), TEXT("r.ScreenPercentage=100") },
		{ TEXT("off: shadows of sun and lamps"), TEXT("ShowFlag.DynamicShadows=0") },
		{ TEXT("off: Lumen light"), TEXT("r.Lumen.DiffuseIndirect.Allow=0") },
		{ TEXT("off: Lumen reflections"), TEXT("r.Lumen.Reflections.Allow=0") },
		{ TEXT("off: both"), TEXT("r.Lumen.DiffuseIndirect.Allow=0|r.Lumen.Reflections.Allow=0") },
		{ TEXT("Lumen without hardware rays"), TEXT("r.Lumen.HardwareRayTracing=0") },
		{ TEXT("off: reflections in glass"), TEXT("r.Lumen.TranslucencyReflections.FrontLayer.Allow=0") },
		{ TEXT("off: MegaLights"), TEXT("r.MegaLights.Allowed=0") },
		{ TEXT("off: volumetric fog"), TEXT("r.VolumetricFog=0") },
		{ TEXT("off: clouds"), TEXT("r.VolumetricCloud=0") },
		{ TEXT("off: light of the sky, captured anew"), TEXT("ShowFlag.SkyLighting=0") },
		{ TEXT("off: atmosphere"), TEXT("ShowFlag.Atmosphere=0") },
		{ TEXT("off: glass, water, smoke"), TEXT("ShowFlag.Translucency=0") },
		{ TEXT("off: grass"), TEXT("bc.GroundCover.Density=0") },
		{ TEXT("off: strand hair"), TEXT("r.HairStrands.Strands=0") },
		{ TEXT("off: people and other skinned things"), TEXT("ShowFlag.SkeletalMeshes=0") },
		{ TEXT("off: bloom, blur, depth of field"), TEXT("r.BloomQuality=0|r.MotionBlurQuality=0|r.DepthOfFieldQuality=0") },
		{ TEXT("TAA instead of TSR"), TEXT("r.AntiAliasingMethod=2") },
		{ TEXT("the clock runs, the sun moves"), TEXT("BC.TimeScale 60") },
		{ TEXT("old: finer fog (before 30 Dec 20:00)"), TEXT("r.VolumetricFog.GridPixelSize=8|r.VolumetricFog.GridSizeZ=128") },
		{ TEXT("old: more bounced light a frame"), TEXT("r.LumenScene.DirectLighting.UpdateFactor=32|r.LumenScene.Radiosity.UpdateFactor=64") },
		{ TEXT("old: more things in the rays"), TEXT("r.RayTracing.Culling.Radius=30000|r.RayTracing.Culling.Angle=1") },
		{ TEXT("save 1: sky light in thirds"), TEXT("r.SkyLight.RealTimeReflectionCapture.TimeSlice.SkyCloudCubeFacePerFrame=2") },
		{ TEXT("save 2: fewer Lumen rays a probe"), TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution=6") },
		{ TEXT("save 3: reflections at half width"), TEXT("r.Lumen.Reflections.DownsampleFactor=2") },
		{ TEXT("save 4: sun shadows a step coarser"), TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional=-0.5|r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving=-0.5") },
		{ TEXT("save 5: half the shadow rays"), TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional=4") },
		{ TEXT("save 6: people simpler in the rays"), TEXT("r.RayTracing.Geometry.SkeletalMeshes.LODBias=1") },
		{ TEXT("save 7: simpler TSR history"), TEXT("r.TSR.History.UpdateQuality=2") },
		{ TEXT("save 8: 55 percent drawn"), TEXT("r.ScreenPercentage=55") },
		{ TEXT("save 1 to 7 together"), TEXT("r.SkyLight.RealTimeReflectionCapture.TimeSlice.SkyCloudCubeFacePerFrame=2|r.Lumen.ScreenProbeGather.TracingOctahedronResolution=6|r.Lumen.Reflections.DownsampleFactor=2|r.Shadow.Virtual.ResolutionLodBiasDirectional=-0.5|r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving=-0.5|r.Shadow.Virtual.SMRT.RayCountDirectional=4|r.RayTracing.Geometry.SkeletalMeshes.LODBias=1|r.TSR.History.UpdateQuality=2") },
	};
	constexpr int32 NumTests = UE_ARRAY_COUNT(Tests);
	constexpr double SettleTest = 1.5;
	constexpr double MeasureTest = 2.0;
	/** Shaders are compiled the first time that something is seen. */
	constexpr double SettlePlace = 25.0;
	constexpr double RecordSeconds = 4.0;
	constexpr double WaitForPlayer = 180.0;

	enum class EStage : uint8 { Wait, Arrive, Record, Profile, Reference, Prepare, Measure };

	struct FCost
	{
		double Frame = 0.0;
		double Gpu = 0.0;
	};

	struct FRun
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ACameraActor> Camera;
		FTSTicker::FDelegateHandle Ticker;
		/** Index in Places; INDEX_NONE: where the player stands. */
		TArray<int32> Stops;
		TArray<float> Frames;
		TArray<float> Gpu;
		TArray<TPair<FString, FString>> Old;
		FString Report;
		FCost Reference;
		EStage Stage = EStage::Wait;
		double StageStart = 0.0;
		double LastFrame = 0.0;
		int32 Stop = INDEX_NONE;
		int32 Test = 0;
		bool bQuit = false;
		bool bTestsToo = true;
	};

	TSharedPtr<FRun> Active;

	void Execute(UWorld* World, const TCHAR* Command)
	{
		if (GEngine && World)
		{
			GEngine->Exec(World, Command);
		}
	}

	/** False when this engine does not have it. */
	bool Assign(const FString& Name, const FString& Value, FString* OutOld = nullptr)
	{
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(*Name);
		if (!Variable)
		{
			return false;
		}
		if (OutOld)
		{
			*OutOld = Variable->GetString();
		}
		Variable->Set(*Value, ECVF_SetByConsole);
		return true;
	}

	void Tell(FRun& Run, const FString& Line)
	{
		UE_LOG(LogBC, Display, TEXT("BC.Perf: %s"), *Line);
		Run.Report += Line + LINE_TERMINATOR;
	}

	void PutBack(FRun& Run, UWorld* World)
	{
		for (int32 Index = Run.Old.Num() - 1; Index >= 0; --Index)
		{
			Assign(Run.Old[Index].Key, Run.Old[Index].Value);
		}
		Run.Old.Reset();
		if (World && Run.Stops.IsValidIndex(Run.Stop) && Run.Stops[Run.Stop] != INDEX_NONE)
		{
			Execute(World, TEXT("BC.TimeScale 0"));
			Execute(World, Places[Run.Stops[Run.Stop]].Time);
		}
	}

	FString Apply(FRun& Run, UWorld* World, const FTest& Test)
	{
		FString Missing;
		TArray<FString> Parts;
		FString(Test.Set).ParseIntoArray(Parts, TEXT("|"));
		for (const FString& Part : Parts)
		{
			FString Name;
			FString Value;
			if (!Part.Split(TEXT("="), &Name, &Value))
			{
				Execute(World, *Part);
				continue;
			}
			FString Before;
			if (Assign(Name, Value, &Before))
			{
				Run.Old.Emplace(Name, Before);
			}
			else
			{
				Missing += TEXT(" (no ") + Name + TEXT(")");
			}
		}
		return Missing;
	}

	void Finish(const TCHAR* Why)
	{
		const TSharedPtr<FRun> Done = Active;
		if (!Done.IsValid())
		{
			return;
		}
		Active.Reset();
		FTSTicker::GetCoreTicker().RemoveTicker(Done->Ticker);
		if (UWorld* World = Done->World.Get())
		{
			PutBack(*Done, World);
			Execute(World, TEXT("BC.TimeScale 60"));
			Execute(World, TEXT("BC.Weather auto"));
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
		Tell(*Done, Why);
		const FString File = FPaths::ProfilingDir() / TEXT("BCPerf") / (TEXT("passes_") + FDateTime::Now().ToString() + TEXT(".txt"));
		FFileHelper::SaveStringToFile(Done->Report, *File);
		UE_LOG(LogBC, Display, TEXT("BC.Perf: written to %s. Restart the game before playing on."), *FPaths::ConvertRelativePathToFull(File));
		if (Done->bQuit)
		{
			FPlatformMisc::RequestExit(false);
		}
	}

	double Median(TArray<float> Values)
	{
		if (Values.Num() == 0)
		{
			return 0.0;
		}
		Values.Sort();
		return Values[Values.Num() / 2];
	}

	void Enter(FRun& Run, EStage Stage)
	{
		Run.Stage = Stage;
		Run.StageStart = FPlatformTime::Seconds();
		Run.LastFrame = 0.0;
		Run.Frames.Reset();
		Run.Gpu.Reset();
	}

	void NextStop(FRun& Run, UWorld* World, APlayerController& Player, ACameraActor& Camera)
	{
		for (++Run.Stop; Run.Stops.IsValidIndex(Run.Stop); ++Run.Stop)
		{
			if (Run.Stops[Run.Stop] == INDEX_NONE)
			{
				FVector Eye;
				FRotator View;
				Player.GetPlayerViewPoint(Eye, View);
				Camera.SetActorLocationAndRotation(Eye, View);
				Enter(Run, EStage::Arrive);
				return;
			}
			const FPlace& Place = Places[Run.Stops[Run.Stop]];
			FVector Eye(Place.At.X, Place.At.Y, Place.Up);
			FVector Aim(Place.Look.X, Place.Look.Y, Place.LookUp);
			FHitResult Ground;
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCPerfGround), false);
			const auto Down = [World, &Ground, &Query](const FVector& Point) { return World->LineTraceSingleByChannel(Ground, FVector(Point.X, Point.Y, 30000.0), FVector(Point.X, Point.Y, -30000.0), ECC_WorldStatic, Query); };
			if (!Down(Eye))
			{
				Tell(Run, FString::Printf(TEXT("%s: this map has no ground there"), Place.Name));
				continue;
			}
			if (!Place.bInside)
			{
				Eye.Z = Ground.ImpactPoint.Z + Place.Up;
				Aim.Z = (Down(Aim) ? Ground.ImpactPoint.Z : Eye.Z - Place.Up) + Place.LookUp;
			}
			Camera.SetActorLocationAndRotation(Eye, (Aim - Eye).Rotation());
			Camera.GetCameraComponent()->SetFieldOfView(Place.Angle);
			// The people and the loaded world are where the body is. Behind the camera, so that it is not in the picture.
			if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Player.GetPawn()))
			{
				Person->TeleportCharacter(Eye - (Aim - Eye).GetSafeNormal2D() * (Place.bInside ? 60.0 : 300.0), FRotator::ZeroRotator);
			}
			Execute(World, TEXT("BC.TimeScale 0"));
			Execute(World, Place.Time);
			Execute(World, TEXT("BC.Weather Clear 0 now"));
			Enter(Run, EStage::Arrive);
			return;
		}
		Finish(TEXT("finished"));
	}

	bool Begin(FRun& Run)
	{
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* One = Context.World();
			World = One && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && One->GetNetMode() != NM_Client ? One : World;
		}
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		if (!Player || !Player->GetPawn())
		{
			return false;
		}
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACameraActor* Camera = World->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator, Parameters);
		if (!Camera)
		{
			return false;
		}
		Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
		Run.World = World;
		Run.Camera = Camera;
		Assign(TEXT("t.MaxFPS"), TEXT("0"));
		Assign(TEXT("bc.FrameKeeper"), TEXT("0"));
		Assign(TEXT("r.VSync"), TEXT("0"));
		Assign(TEXT("r.GPUCsvStatsEnabled"), TEXT("1"));
		Assign(TEXT("r.ProfileGPU.ShowUI"), TEXT("0"));
		Assign(TEXT("r.ProfileGPU.Screenshot"), TEXT("0"));
		Assign(TEXT("r.ProfileGPU.ThresholdPercent"), TEXT("0.7"));
		Execute(World, TEXT("DisableAllScreenMessages"));

		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		const IConsoleVariable* Share = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
		Tell(Run, FString::Printf(TEXT("%s, map %s, level %d, hardware rays %d, window %d x %d, r.ScreenPercentage %s, %s"), *FDateTime::Now().ToString(), *World->GetMapName(), Settings ? static_cast<int32>(Settings->GetPreset()) : -1,
			Settings && Settings->UsesHardwareRayTracing() ? 1 : 0, Width, Height, Share ? *Share->GetString() : TEXT("?"), *GRHIAdapterName));
		NextStop(Run, World, *Player, *Camera);
		if (Active.IsValid())
		{
			Player->SetViewTarget(Camera);
		}
		return true;
	}

	bool Step(float DeltaTime)
	{
		const TSharedPtr<FRun> Held = Active;
		if (!Held.IsValid())
		{
			return false;
		}
		FRun& Run = *Held;
		const double Now = FPlatformTime::Seconds();
		const double InStage = Now - Run.StageStart;
		if (Run.Stage == EStage::Wait)
		{
			if (!Begin(Run) && InStage > WaitForPlayer)
			{
				Finish(TEXT("no running game with a player was found"));
				return false;
			}
			return Active.IsValid();
		}
		UWorld* World = Run.World.Get();
		APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
		ACameraActor* Camera = Run.Camera.Get();
		if (!World || World->bIsTearingDown || !Player || !Camera || !Run.Stops.IsValidIndex(Run.Stop))
		{
			Finish(TEXT("stopped: the world is gone"));
			return false;
		}
		if (Player->GetViewTarget() != Camera)
		{
			Player->SetViewTarget(Camera);
		}
		if (Run.LastFrame > 0.0)
		{
			Run.Frames.Add(static_cast<float>((Now - Run.LastFrame) * 1000.0));
			Run.Gpu.Add(FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		}
		Run.LastFrame = Now;

		const TCHAR* Name = Run.Stops[Run.Stop] == INDEX_NONE ? TEXT("here") : Places[Run.Stops[Run.Stop]].Name;
		const auto Next = [&Run, World, Player, Camera]()
		{
			if (Run.bTestsToo && Run.Test < NumTests)
			{
				// Measured again before every fourth test: a computer that gets warm must not look like a saving.
				Enter(Run, Run.Test % 4 == 0 ? EStage::Reference : EStage::Prepare);
			}
			else
			{
				NextStop(Run, World, *Player, *Camera);
			}
		};
		switch (Run.Stage)
		{
		case EStage::Arrive:
			if (InStage > SettlePlace)
			{
				Run.Test = 0;
				Execute(World, TEXT("CsvProfile Start"));
				Enter(Run, EStage::Record);
			}
			break;
		case EStage::Record:
			if (InStage > RecordSeconds)
			{
				Execute(World, TEXT("CsvProfile Stop"));
				TArray<float> Sorted = Run.Frames;
				Sorted.Sort();
				Tell(Run, FString::Printf(TEXT("== %s: frame %.1f ms, GPU %.1f, slowest frame %.0f, %d frames"), Name, Median(Run.Frames), Median(Run.Gpu), Sorted.Num() ? Sorted.Last() : 0.f, Sorted.Num()));
				UE_LOG(LogBC, Display, TEXT("BC.Perf: PROFILE BEGIN %s"), Name);
				Execute(World, TEXT("ProfileGPU"));
				Execute(World, TEXT("dumpticks enabled grouped"));
				Enter(Run, EStage::Profile);
			}
			break;
		case EStage::Profile:
			if (InStage > 3.0)
			{
				UE_LOG(LogBC, Display, TEXT("BC.Perf: PROFILE END %s"), Name);
				Next();
			}
			break;
		case EStage::Reference:
			if (InStage < SettleTest)
			{
				Run.Frames.Reset();
				Run.Gpu.Reset();
			}
			else if (InStage > SettleTest + MeasureTest)
			{
				Run.Reference = { Median(Run.Frames), Median(Run.Gpu) };
				Tell(Run, FString::Printf(TEXT("%-8s %-40s frame %5.1f  GPU %5.1f"), Name, TEXT("as it is"), Run.Reference.Frame, Run.Reference.Gpu));
				Enter(Run, EStage::Prepare);
			}
			break;
		case EStage::Prepare:
		{
			const FString Missing = Apply(Run, World, Tests[Run.Test]);
			if (!Missing.IsEmpty())
			{
				Tell(Run, FString::Printf(TEXT("%-8s %s%s"), Name, Tests[Run.Test].Name, *Missing));
			}
			Enter(Run, EStage::Measure);
			break;
		}
		case EStage::Measure:
			if (InStage < SettleTest)
			{
				Run.Frames.Reset();
				Run.Gpu.Reset();
			}
			else if (InStage > SettleTest + MeasureTest)
			{
				const FCost Cost = { Median(Run.Frames), Median(Run.Gpu) };
				Tell(Run, FString::Printf(TEXT("%-8s %-40s frame %5.1f  GPU %5.1f  saves GPU %5.1f, frame %5.1f"), Name, Tests[Run.Test].Name, Cost.Frame, Cost.Gpu, Run.Reference.Gpu - Cost.Gpu, Run.Reference.Frame - Cost.Frame));
				PutBack(Run, World);
				++Run.Test;
				Next();
			}
			break;
		default:
			break;
		}
		return Active.IsValid();
	}

	void Start(const TArray<FString>& Args)
	{
		if (!FApp::CanEverRender())
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Perf.Passes needs a renderer."));
			return;
		}
		Finish(TEXT("stopped: started again"));
		Active = MakeShared<FRun>();
		for (const FString& Word : Args)
		{
			Active->bQuit |= Word == TEXT("quit");
			if (Word == TEXT("quick"))
			{
				Active->bTestsToo = false;
			}
			if (Word == TEXT("here"))
			{
				Active->Stops.Add(INDEX_NONE);
			}
			for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Places)); ++Index)
			{
				if (Word == Places[Index].Name)
				{
					Active->Stops.Add(Index);
				}
			}
		}
		if (Active->Stops.IsEmpty())
		{
			Active->Stops = { 0, 1, 2 };
		}
		Active->StageStart = FPlatformTime::Seconds();
		Active->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step), 0.f);
	}

	FAutoConsoleCommand PassesCommand(TEXT("BC.Perf.Passes"), TEXT("BC.Perf.Passes <noon sunset bank night here> <quick> <quit>: what each part of the picture costs, about three minutes a place. Without a name: noon, sunset and bank of Grapevine."), FConsoleCommandWithArgsDelegate::CreateStatic(&Start));
}

#endif
