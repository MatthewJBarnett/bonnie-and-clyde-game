#include "CoreMinimal.h"

// BC.Perf.Passes: what each part of a picture costs on this computer. Stands at fixed places, switches one thing off after the other and
// writes the difference. Scripts/perf_passes.sh starts the game, runs it and collects the result; docs/unreal/performance.md explains it.

#if !UE_BUILD_SHIPPING

#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "BCQuiet.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "Containers/Ticker.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RHIGlobals.h"
#include "UnrealClient.h"
#include "UObject/UObjectIterator.h"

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
		/** Somebody sits in a car that comes towards the camera with its lamps lit. */
		bool bCar = false;
	};

	const FPlace Places[] = {
		{ TEXT("noon"), FVector2D(-6720.0, -76300.0), FVector2D(-6640.0, -69000.0), 165.0, 190.0, 58.f, false, TEXT("BC.Time 13 75") },
		{ TEXT("sunset"), FVector2D(-6760.0, -62200.0), FVector2D(-6700.0, -70500.0), 165.0, 200.0, 50.f, false, TEXT("BC.Time 18.8 75") },
		{ TEXT("bank"), FVector2D(-5547.0, -70976.0), FVector2D(-4907.0, -71708.0), 6198.0, 6150.0, 68.f, true, TEXT("BC.Time 11 75") },
		{ TEXT("night"), FVector2D(-6720.0, -73900.0), FVector2D(-5300.0, -71300.0), 165.0, 190.0, 58.f, false, TEXT("BC.Time 21.2 75") },
		// Where the houses stand that are new on the map of Grapevine, and one place for the lamps of a car. The last one, because the player stays in the car.
		{ TEXT("west"), FVector2D(-60480.0, -83600.0), FVector2D(-59950.0, -74800.0), 160.0, 170.0, 56.f, false, TEXT("BC.Time 13 75") },
		{ TEXT("dallas"), FVector2D(-66950.0, 22400.0), FVector2D(-66250.0, 9000.0), 165.0, 420.0, 52.f, false, TEXT("BC.Time 13 75") },
		{ TEXT("dallasdusk"), FVector2D(-66950.0, 22400.0), FVector2D(-66250.0, 9000.0), 165.0, 420.0, 52.f, false, TEXT("BC.Time 19.65 75") },
		// The country road of BC.Look, field_road: only ground and plants, the dearest place of the whole map.
		{ TEXT("field"), FVector2D(7600.0, -52290.0), FVector2D(5615.0, -52043.0), 150.0, 10.0, 58.f, false, TEXT("BC.Time 17.8 75") },
		{ TEXT("lamps"), FVector2D(-6720.0, -73900.0), FVector2D(-5300.0, -71300.0), 165.0, 190.0, 58.f, false, TEXT("BC.Time 21.2 75"), true },
	};

	struct FTest
	{
		const TCHAR* Name;
		/** name=value|name=value. A name with a blank in front of its value instead is a command. */
		const TCHAR* Set;
		/** Seconds until it has taken effect, where that takes longer than usual. */
		double Settle = 0.0;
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
		// Prepared for 60 pictures a second, not switched on yet: docs/unreal/performance.md, section 13. "BC.Perf.Passes next" measures only these.
		{ TEXT("next 0: all sun shadows anew, clock or not"), TEXT("r.Shadow.Virtual.Cache.ForceInvalidateDirectional=1") },
		{ TEXT("next 0: the sun moves, every frame"), TEXT("BC.TimeScale 60|bc.Sun.Step=0") },
		{ TEXT("next 1: the sun moves in steps of 0.1 degrees"), TEXT("BC.TimeScale 60|bc.Sun.Step=0.1|r.Shadow.Virtual.ResolutionLodBiasDirectional=-1.0") },
		{ TEXT("next 2: grass shadows only within 30 m"), TEXT("bc.GroundCover.ShadowDistance=30"), 3.0 },
		{ TEXT("next 3: grass shadows from 60 cm height"), TEXT("bc.GroundCover.ShadowHeight=60"), 3.0 },
		{ TEXT("next 4: grass to 80 m"), TEXT("bc.GroundCover.Distance=80"), 4.0 },
		{ TEXT("next 4b: low plants as far as the tall ones"), TEXT("bc.GroundCover.LowDistance=0"), 4.0 },
		{ TEXT("next 5: no glass, people, grass in coarse pages"), TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages=0") },
		{ TEXT("next 6: no shadows of tiny things"), TEXT("r.Shadow.RadiusThreshold=0.03") },
		{ TEXT("next 7: people one level simpler"), TEXT("r.SkeletalMeshLODBias=1") },
		{ TEXT("next 8: full people only half as far"), TEXT("bc.AI.FullRadius=0.5"), 5.0 },
		{ TEXT("next 9: people not in the rays"), TEXT("r.RayTracing.Geometry.SkeletalMeshes=0") },
		{ TEXT("next 10: houses not in the rays"), TEXT("r.RayTracing.Geometry.InstancedStaticMeshes=0") },
		{ TEXT("next 11: rays end at 80 m"), TEXT("r.RayTracing.Culling.Radius=8000|r.RayTracing.Culling.Angle=3") },
		{ TEXT("next 12: ray shapes built beside the picture"), TEXT("r.RayTracing.AsyncBuild=1") },
		{ TEXT("next 13: Nanite pieces of 1.4 pixels"), TEXT("r.Nanite.MaxPixelsPerEdge=1.4") },
		{ TEXT("next 14 (5.9): sun shadows at 70 percent"), TEXT("r.Shadow.Virtual.ProjectionResolutionScale=0.7") },
		{ TEXT("next 15 (5.9): sun shadows beside the picture"), TEXT("r.Shadow.Virtual.AsyncProjection=1") },
		// What came on the branch next, each switched off. docs/unreal/performance.md, section 14. Only "BC.Perf.Passes new" measures these.
		{ TEXT("new 1: no soil and shade where things meet"), TEXT("bc.Look.Contact=0") },
		{ TEXT("new 2: walls without age"), TEXT("bc.Look.WallAge=0") },
		{ TEXT("new 3: rooms without wear"), TEXT("bc.Look.RoomWear=0") },
		{ TEXT("new 4: skin without the second relief"), TEXT("bc.Look.Pores=0") },
		{ TEXT("new 5: every town with the same dirt and air"), TEXT("bc.Places=0") },
		{ TEXT("new 6: no dust low over the ground"), TEXT("bc.GroundDust=0") },
		{ TEXT("new 7: no dust in the beams"), TEXT("bc.BeamDust=0") },
		{ TEXT("new 8: no lamp over the dials"), TEXT("bc.DashLight=0") },
		{ TEXT("new 9: people do not look, lean, blink"), TEXT("bc.AI.Life=0") },
		{ TEXT("new 9: people do so to the full distance"), TEXT("bc.AI.Life=1") },
		{ TEXT("new 1 to 9 off together"), TEXT("bc.Look.Contact=0|bc.Look.WallAge=0|bc.Look.RoomWear=0|bc.Look.Pores=0|bc.Places=0|bc.GroundDust=0|bc.BeamDust=0|bc.DashLight=0|bc.AI.Life=0") },
		{ TEXT("new 10: houses beyond 250 m hidden"), TEXT("houses=250"), 4.0 },
		{ TEXT("new 10: all houses hidden"), TEXT("houses=0"), 4.0 },
		// Which thread is behind, and because of what. docs/unreal/performance.md, section 18. Only "BC.Perf.Passes cpu" measures these.
		// What the whole map has and Grapevine by itself has not. docs/unreal/performance.md, section 19. Only "BC.Perf.Passes map" measures these.
		{ TEXT("map 1: the land not drawn"), TEXT("ShowFlag.Landscape=0") },
		{ TEXT("map 2: the land not in the rays"), TEXT("r.RayTracing.Geometry.Landscape=0") },
		{ TEXT("map 3: no grass"), TEXT("bc.GroundCover.Density=0"), 3.0 },
		{ TEXT("map 4: pictures of the ground less sharp at a slant"), TEXT("r.MaxAnisotropy=4") },
		{ TEXT("map 5: no shadows"), TEXT("ShowFlag.DynamicShadows=0") },
		{ TEXT("map 6: no hardware rays"), TEXT("r.Lumen.HardwareRayTracing=0") },
		{ TEXT("map 7, old: grass in squares of 20 m"), TEXT("bc.GroundCover.Cell=20"), 10.0 },
		{ TEXT("map 8: the world stands still"), TEXT("still=1") },
		// What a friend costs the host, each limit taken away once. docs/unreal/performance.md, section 21. Only "BC.Perf.Passes host" measures these.
		{ TEXT("host 1, old: poses of all people are kept"), TEXT("bc.Net.WatchedOnly=0"), 2.0 },
		{ TEXT("host 2, old: people only a friend sees at full rate"), TEXT("bc.AI.Unseen=0"), 2.0 },
		{ TEXT("host 3, old: as much of the map round a friend"), TEXT("bc.Net.GuestRange=1"), 12.0 },
		{ TEXT("cpu 1: the world stands still"), TEXT("still=1") },
		{ TEXT("cpu 2: nothing is drawn"), TEXT("ShowFlag.Rendering=0") },
		{ TEXT("cpu 3: people not drawn"), TEXT("ShowFlag.SkeletalMeshes=0") },
		{ TEXT("cpu 4: fewer cars and passers-by"), TEXT("bc.AI.Share=0.35"), 8.0 },
		{ TEXT("cpu 5: full people only half as far"), TEXT("bc.AI.FullRadius=0.5"), 5.0 },
		{ TEXT("cpu 6: no shadows"), TEXT("ShowFlag.DynamicShadows=0") },
		{ TEXT("cpu 7: no grass"), TEXT("bc.GroundCover.Density=0"), 3.0 },
		{ TEXT("cpu 8: trees stand still"), TEXT("bc.Trees.WindDistance=1") },
		{ TEXT("cpu 9: no hardware rays, no MegaLights"), TEXT("r.Lumen.HardwareRayTracing=0|r.MegaLights.Allowed=0") },
		{ TEXT("cpu 10: people not in the rays"), TEXT("r.RayTracing.Geometry.SkeletalMeshes=0") },
		{ TEXT("cpu 11: the sun moves in steps"), TEXT("BC.TimeScale 60") },
		{ TEXT("cpu 12: the sun moves, every frame"), TEXT("BC.TimeScale 60|bc.Sun.Step=0") },
		{ TEXT("cpu 13, old: unseen people at full rate"), TEXT("bc.AI.Unseen=0") },
		{ TEXT("cpu 14, old: all people in the rays"), TEXT("bc.AI.RayDistance=500") },
		{ TEXT("cpu 15: quarter of the pixels"), TEXT("r.ScreenPercentage=31") },
		{ TEXT("cpu 16: limit of 60 a second"), TEXT("t.MaxFPS=60") },
	};
	constexpr int32 NumTests = UE_ARRAY_COUNT(Tests);

	bool IsHost(const FTest& Test)
	{
		return FCString::Strncmp(Test.Name, TEXT("host "), 5) == 0;
	}
	bool IsMap(const FTest& Test)
	{
		return FCString::Strncmp(Test.Name, TEXT("map "), 4) == 0;
	}
	bool IsCpu(const FTest& Test)
	{
		return FCString::Strncmp(Test.Name, TEXT("cpu "), 4) == 0;
	}

	bool IsNext(const FTest& Test)
	{
		return FCString::Strncmp(Test.Name, TEXT("next"), 4) == 0;
	}
	bool IsNew(const FTest& Test)
	{
		return FCString::Strncmp(Test.Name, TEXT("new "), 4) == 0;
	}
	constexpr double SettleTest = 1.5;
	constexpr double MeasureTest = 2.0;
	/** Shaders are compiled the first time that something is seen. */
	constexpr double SettlePlace = 25.0;
	constexpr double LongestRest = 45.0;
	constexpr double RecordSeconds = 4.0;
	constexpr double WaitForPlayer = 180.0;

	enum class EStage : uint8 { Wait, Arrive, Record, Profile, Reference, Prepare, Measure };

	struct FCost
	{
		double Frame = 0.0;
		double Gpu = 0.0;
		/** Median of the longest chain of work of a thread: its own and what it had to wait for, without waiting for the next frame. */
		double GamePath = 0.0;
		double RenderPath = 0.0;
		/** The threads, smoothed by the engine. */
		double Game = 0.0;
		double Render = 0.0;
		double Rhi = 0.0;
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
		FBCQuiet Quiet;
		EStage Stage = EStage::Wait;
		double StageStart = 0.0;
		double LastFrame = 0.0;
		int32 Stop = INDEX_NONE;
		int32 Test = 0;
		bool bQuit = false;
		bool bTestsToo = true;
		bool bOnlyNext = false;
		bool bOnlyNew = false;
		bool bOnlyCpu = false;
		bool bOnlyMap = false;
		bool bOnlyHost = false;
		/** Where the other players are put before each place. */
		enum class EFriend : uint8 { Leave, Near, Far } Friend = EFriend::Leave;
		/** A test has stopped the world. */
		bool bStill = false;
		/** Houses that a test has hidden. */
		TArray<TWeakObjectPtr<AActor>> Hidden;
		bool bUnit = false;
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

	/** Frame, chip and threads now. */
	FCost Read(const FRun& Run);

	/** What is drawn in the ordinary way, without Nanite: each of these costs the render thread, once for the picture and once more for every shadow. */
	void TellDraws(FRun& Run, const UWorld* World)
	{
		struct FKind
		{
			int32 Components = 0;
			int32 Sections = 0;
			int64 Instances = 0;
			int64 Triangles = 0;
			int32 Shadows = 0;
		};
		TMap<FString, FKind> Kinds;
		FKind All;
		int32 Nanite = 0;
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			const UPrimitiveComponent* Part = *It;
			if (Part->GetWorld() != World || !Part->IsRegistered() || !Part->WasRecentlyRendered(0.5f))
			{
				continue;
			}
			FString Name;
			FKind One;
			One.Components = 1;
			One.Instances = 1;
			One.Shadows = Part->CastShadow ? 1 : 0;
			if (const UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Part))
			{
				const UStaticMesh* Mesh = Static->GetStaticMesh();
				if (!Mesh || !Static->IsVisible())
				{
					continue;
				}
				if (Mesh->HasValidNaniteData())
				{
					++Nanite;
					continue;
				}
				const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(Static);
				One.Instances = Many ? Many->GetInstanceCount() : 1;
				One.Sections = Mesh->GetNumSections(0);
				One.Triangles = One.Instances * Mesh->GetNumTriangles(0);
				Name = Mesh->GetName();
			}
			else if (const USkinnedMeshComponent* Skinned = Cast<USkinnedMeshComponent>(Part))
			{
				const USkinnedAsset* Mesh = Skinned->GetSkinnedAsset();
				if (!Mesh || !Skinned->IsVisible())
				{
					continue;
				}
				One.Sections = Skinned->GetNumMaterials();
				Name = FString::Printf(TEXT("%s, level %d"), *Mesh->GetName(), Skinned->GetPredictedLODLevel());
			}
			else
			{
				Name = Part->GetClass()->GetName();
			}
			FKind& Kind = Kinds.FindOrAdd(Name);
			for (FKind* Sum : { &Kind, &All })
			{
				Sum->Components += One.Components;
				Sum->Sections += One.Sections;
				Sum->Instances += One.Instances;
				Sum->Triangles += One.Triangles;
				Sum->Shadows += One.Shadows;
			}
		}
		Tell(Run, FString::Printf(TEXT("drawn: %d components with Nanite; without: %d components, %d sections, %lld instances, %d with shadows"), Nanite, All.Components, All.Sections, All.Instances, All.Shadows));
		Kinds.ValueSort([](const FKind& A, const FKind& B) { return A.Sections > B.Sections; });
		int32 Left = 18;
		for (const TPair<FString, FKind>& Pair : Kinds)
		{
			if (--Left < 0)
			{
				break;
			}
			Tell(Run, FString::Printf(TEXT("    %4d sections in %4d components, %7lld instances, %8.2f million triangles at full detail, %4d with shadows: %s"), Pair.Value.Sections, Pair.Value.Components, Pair.Value.Instances, Pair.Value.Triangles / 1.0e6, Pair.Value.Shadows, *Pair.Key));
		}
	}

	/** Who is there: the people and cars that are characters and vehicles, and what is worked on in each frame. */
	void TellBusy(FRun& Run, UWorld* World)
	{
		const ACameraActor* Camera = Run.Camera.Get();
		if (!World || !Camera)
		{
			return;
		}
		int32 People[4] = { 0, 0, 0, 0 };
		int32 Drawn = 0;
		int32 Cars = 0;
		int32 CarsBusy = 0;
		TMap<FString, FIntPoint> Kinds;
		int32 EveryFrame = 0;
		int32 Rarely = 0;
		const auto Count = [&](const UObject& What, float Interval)
		{
			FIntPoint& Kind = Kinds.FindOrAdd(What.GetClass()->GetName());
			(Interval > 0.f ? Kind.Y : Kind.X) += 1;
			(Interval > 0.f ? Rarely : EveryFrame) += 1;
		};
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->IsActorTickEnabled())
			{
				Count(**It, It->GetActorTickInterval());
			}
			for (const UActorComponent* Part : It->GetComponents())
			{
				if (Part && Part->IsRegistered() && Part->IsComponentTickEnabled())
				{
					Count(*Part, Part->GetComponentTickInterval());
				}
			}
			if (Cast<IBCVehicleInterface>(*It))
			{
				++Cars;
				CarsBusy += It->GetActorTickInterval() > 0.f ? 0 : 1;
			}
			else if (const ACharacter* Person = Cast<ACharacter>(*It))
			{
				const double Metres = FVector::Dist(Person->GetActorLocation(), Camera->GetActorLocation()) / 100.0;
				++People[Metres < 12.0 ? 0 : Metres < 30.0 ? 1 : Metres < 60.0 ? 2 : 3];
				Drawn += Person->GetMesh() && Person->GetMesh()->WasRecentlyRendered(0.3f) ? 1 : 0;
			}
		}
		Tell(Run, FString::Printf(TEXT("busy: %d full people (%d within 12 m, %d to 30, %d to 60, %d beyond), %d of them in the picture; %d real cars, %d of them in every frame"),
			People[0] + People[1] + People[2] + People[3], People[0], People[1], People[2], People[3], Drawn, Cars, CarsBusy));
		Kinds.ValueSort([](const FIntPoint& A, const FIntPoint& B) { return A.X > B.X; });
		FString Line;
		int32 Left = 14;
		for (const TPair<FString, FIntPoint>& Pair : Kinds)
		{
			if (--Left < 0 || Pair.Value.X == 0)
			{
				break;
			}
			Line += FString::Printf(TEXT("%s%s %d"), Line.IsEmpty() ? TEXT("") : TEXT(", "), *Pair.Key, Pair.Value.X);
		}
		Tell(Run, FString::Printf(TEXT("ticks: %d in every frame, %d now and then. Every frame: %s"), EveryFrame, Rarely, *Line));
	}

	/** Which of the four is the slowest, in one line that can be compared from day to day. */
	void TellSlowest(FRun& Run, const FCost& Cost)
	{
		const TPair<const TCHAR*, double> Sides[] = { TPair<const TCHAR*, double>(TEXT("game thread"), Cost.GamePath), TPair<const TCHAR*, double>(TEXT("render thread"), Cost.RenderPath),
			TPair<const TCHAR*, double>(TEXT("RHI thread"), Cost.Rhi), TPair<const TCHAR*, double>(TEXT("graphics chip"), Cost.Gpu) };
		int32 Slowest = 0;
		for (int32 Index = 1; Index < static_cast<int32>(UE_ARRAY_COUNT(Sides)); ++Index)
		{
			Slowest = Sides[Index].Value > Sides[Slowest].Value ? Index : Slowest;
		}
		const double Idle = Cost.Frame - Sides[Slowest].Value;
		// A screen of 120 Hz has a step every 8.33 ms. Who waits for it takes 16.7, 25.0 or 33.3, whatever the work was.
		int32 InStep = 0;
		for (const float Frame : Run.Frames)
		{
			const double Steps = Frame / (1000.0 / 120.0);
			InStep += Steps > 1.5 && FMath::Abs(Steps - FMath::RoundToDouble(Steps)) < 0.05 ? 1 : 0;
		}
		const int32 Share = Run.Frames.Num() ? 100 * InStep / Run.Frames.Num() : 0;
		Tell(Run, FString::Printf(TEXT("SLOWEST: %s, %.1f ms of a frame of %.1f (game %.1f, render %.1f, RHI %.1f, chip %.1f); %.1f ms belong to none of them; %d percent of the frames in step with a screen of 120 Hz%s"),
			Sides[Slowest].Key, Sides[Slowest].Value, Cost.Frame, Cost.GamePath, Cost.RenderPath, Cost.Rhi, Cost.Gpu, Idle, Share,
			Share > 50 ? TEXT(": IT WAITS FOR THE SCREEN") : Idle > 2.5 ? TEXT(": THEY WAIT FOR EACH OTHER") : TEXT("")));
	}

	void PutBack(FRun& Run, UWorld* World)
	{
		if (Run.bStill)
		{
			Run.bStill = false;
			UGameplayStatics::SetGamePaused(World, false);
		}
		for (int32 Index = Run.Old.Num() - 1; Index >= 0; --Index)
		{
			Assign(Run.Old[Index].Key, Run.Old[Index].Value);
		}
		Run.Old.Reset();
		for (const TWeakObjectPtr<AActor>& House : Run.Hidden)
		{
			if (AActor* Actor = House.Get())
			{
				Actor->SetActorHiddenInGame(false);
			}
		}
		Run.Hidden.Reset();
		if (World && Run.Stops.IsValidIndex(Run.Stop) && Run.Stops[Run.Stop] != INDEX_NONE)
		{
			Execute(World, TEXT("BC.TimeScale 0"));
			Execute(World, Places[Run.Stops[Run.Stop]].Time);
		}
	}

	/** Everything of the houses whose middle is further from the camera than that. Pieces of several houses share an actor for each 128 m, so single houses cannot be told apart. */
	void HideHouses(FRun& Run, UWorld* World, double Beyond)
	{
		const ACameraActor* Camera = Run.Camera.Get();
		if (!World || !Camera)
		{
			return;
		}
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			// Its module lies above this one.
			if (It->IsHidden() || !It->GetClass()->GetName().StartsWith(TEXT("BCBuildingPart")))
			{
				continue;
			}
			FVector Middle;
			FVector Half;
			It->GetActorBounds(false, Middle, Half);
			if (FVector::Dist2D(Middle, Camera->GetActorLocation()) >= Beyond)
			{
				It->SetActorHiddenInGame(true);
				Run.Hidden.Add(*It);
			}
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
			if (Name == TEXT("still"))
			{
				Run.bStill = UGameplayStatics::SetGamePaused(World, true);
				Missing += Run.bStill ? TEXT("") : TEXT(" (the game cannot be paused)");
				continue;
			}
			if (Name == TEXT("houses"))
			{
				HideHouses(Run, World, FCString::Atod(*Value) * 100.0);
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
			if (Done->bUnit)
			{
				Execute(World, TEXT("stat unit"));
			}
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

	FCost Read(const FRun& Run)
	{
		FCost Cost;
		Cost.Frame = Median(Run.Frames);
		Cost.Gpu = Median(Run.Gpu);
		if (const FStatUnitData* Unit = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetStatUnitData() : nullptr)
		{
			Cost.Game = Unit->GameThreadTime;
			Cost.Render = Unit->RenderThreadTime;
			Cost.Rhi = Unit->RHITTime;
			Cost.GamePath = Unit->GameThreadTimeCriticalPath;
			Cost.RenderPath = Unit->RenderThreadTimeCriticalPath;
		}
		return Cost;
	}

	void Enter(FRun& Run, EStage Stage)
	{
		Run.Stage = Stage;
		Run.StageStart = FPlatformTime::Seconds();
		Run.LastFrame = 0.0;
		Run.Frames.Reset();
		Run.Gpu.Reset();
	}

	void PlaceCar(FRun& Run, UWorld* World, APawn* Person, const FVector& Eye, const FVector& Aim)
	{
		UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(World);
		const FVector Way = (Aim - Eye).GetSafeNormal2D();
		const FVector Where = Eye + Way * 900.0;
		FHitResult Ground;
		if (!Service || !Person || !World->LineTraceSingleByChannel(Ground, Where + FVector(0.0, 0.0, 300.0), Where - FVector(0.0, 0.0, 800.0), ECC_WorldStatic, FCollisionQueryParams(SCENE_QUERY_STAT(BCPerfCar), false)))
		{
			Tell(Run, TEXT("lamps: no car could be made, the tests 7 and 8 say nothing"));
			return;
		}
		FBCVehicleSpawn Own;
		Own.Model = TEXT("ford_v8_b400");
		// Nearly towards the camera, so that the beams are in the picture and the driver behind the glass.
		Own.Transform = FTransform(FRotator(0.0, Way.Rotation().Yaw + 160.0, 0.0), Ground.ImpactPoint);
		Own.Owner = TEXT("player");
		APawn* Car = Service->SpawnVehicle(Own);
		IBCLawVehicleInterface* Seats = Car ? BCLaw::Find<IBCLawVehicleInterface>(Car) : nullptr;
		IBCVehicleInterface* Machine = Cast<IBCVehicleInterface>(Car);
		const bool bSeated = Seats && Seats->SeatLawPawn(Person, 0);
		if (Machine)
		{
			Machine->SetLights(true);
		}
		Tell(Run, FString::Printf(TEXT("lamps: a car %s, driver %s"), Car ? TEXT("is there") : TEXT("is missing"), bSeated ? TEXT("in it") : TEXT("missing")));
	}

	/** Puts everybody else beside the player of this machine, or into another town. */
	void PlaceFriends(FRun& Run, UWorld* World, const FVector& Beside)
	{
		if (Run.Friend == FRun::EFriend::Leave || World->GetNetMode() == NM_Client)
		{
			return;
		}
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		int32 Moved = 0;
		FString Where(TEXT("beside the host"));
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* Other = It->Get();
			const IBCPlayerInterface* Ours = Cast<IBCPlayerInterface>(Other);
			IBCCharacterInterface* Person = Ours && !Other->IsLocalController() ? Cast<IBCCharacterInterface>(Ours->GetPlayerCharacter()) : nullptr;
			if (!Person)
			{
				continue;
			}
			FVector Spot = Beside + FVector(150.0 * (Moved + 1), 150.0, 0.0);
			if (Run.Friend == FRun::EFriend::Far)
			{
				// The first that is not here: a kilometre and more away.
				for (const TCHAR* const Name : { TEXT("dallas_bank"), TEXT("joplin_bank"), TEXT("dallas_boxing") })
				{
					const FBCLot* Lot = Map ? Map->FindLot(FName(Name)) : nullptr;
					// On the whole map the ground comes with the player; a small one has it or never will.
					const bool bGround = Lot && (World->GetWorldPartition() || World->LineTraceTestByChannel(Lot->Front + FVector(0.0, 0.0, 500.0), Lot->Front - FVector(0.0, 0.0, 3000.0), ECC_WorldStatic));
					if (bGround && FVector::Dist2D(Lot->Front, Beside) > 80000.0)
					{
						Spot = Lot->Front + FVector(150.0 * Moved, 0.0, 120.0);
						Where = Name;
						break;
					}
				}
			}
			Person->TeleportCharacter(Spot, FRotator::ZeroRotator);
			++Moved;
		}
		Tell(Run, Moved > 0 ? FString::Printf(TEXT("friends: %d, %s"), Moved, *Where) : FString(TEXT("friends: NOBODY HAS JOINED, these are the numbers of one player alone")));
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
			PlaceFriends(Run, World, Eye - (Aim - Eye).GetSafeNormal2D() * (Place.bInside ? 60.0 : 300.0));
			Execute(World, TEXT("BC.TimeScale 0"));
			Execute(World, Place.Time);
			Execute(World, TEXT("BC.Weather Clear 0 now"));
			if (Place.bCar)
			{
				PlaceCar(Run, World, Player.GetPawn(), Eye, Aim);
			}
			Enter(Run, EStage::Arrive);
			return;
		}
		Finish(TEXT("finished"));
	}

	bool Begin(FRun& Run)
	{
		// A guest can only be measured where they stand: hour, weather and places belong to the host.
		const bool bGuestToo = Run.Stops.Num() == 1 && Run.Stops[0] == INDEX_NONE;
		UWorld* World = nullptr;
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* One = Context.World();
			World = One && (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE) && (One->GetNetMode() != NM_Client || bGuestToo) ? One : World;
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
		Assign(TEXT("bc.Gc.Quiet"), TEXT("0"));
		Assign(TEXT("r.VSync"), TEXT("0"));
		Assign(TEXT("r.GPUCsvStatsEnabled"), TEXT("1"));
		Assign(TEXT("r.ProfileGPU.ShowUI"), TEXT("0"));
		Assign(TEXT("r.ProfileGPU.Screenshot"), TEXT("0"));
		Assign(TEXT("r.ProfileGPU.ThresholdPercent"), TEXT("0.7"));
		Execute(World, TEXT("DisableAllScreenMessages"));
		// The engine works out the times of its threads only while this is on the screen.
		Execute(World, TEXT("stat unit"));
		Run.bUnit = true;

		int32 Width = 0;
		int32 Height = 0;
		Player->GetViewportSize(Width, Height);
		const UBCGameUserSettings* Settings = UBCGameUserSettings::Get();
		const IConsoleVariable* Share = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
		Tell(Run, FString::Printf(TEXT("%s, map %s, level %d, hardware rays %d, window %d x %d, r.ScreenPercentage %s, %s"), *FDateTime::Now().ToString(), *World->GetMapName(), Settings ? static_cast<int32>(Settings->GetPreset()) : -1,
			Settings && Settings->UsesHardwareRayTracing() ? 1 : 0, Width, Height, Share ? *Share->GetString() : TEXT("?"), *GRHIAdapterName));
		Tell(Run, FString::Printf(TEXT("%s, %d players in the game"), World->GetNetMode() == NM_Client ? TEXT("GUEST") : World->GetNumPlayerControllers() > 1 ? TEXT("HOST") : TEXT("alone"), World->GetGameState() ? World->GetGameState()->PlayerArray.Num() : 1));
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
			while (Run.Test < NumTests && ((Run.bOnlyNext && !IsNext(Tests[Run.Test])) || Run.bOnlyNew != IsNew(Tests[Run.Test]) || Run.bOnlyCpu != IsCpu(Tests[Run.Test]) || Run.bOnlyMap != IsMap(Tests[Run.Test]) || Run.bOnlyHost != IsHost(Tests[Run.Test])))
			{
				++Run.Test;
			}
			if (Run.bTestsToo && Run.Test < NumTests)
			{
				// Measured again before every fourth test: a computer that gets warm must not look like a saving.
				Enter(Run, Run.Test % 4 == 0 || Run.Reference.Frame <= 0.0 ? EStage::Reference : EStage::Prepare);
			}
			else
			{
				NextStop(Run, World, *Player, *Camera);
			}
		};
		switch (Run.Stage)
		{
		case EStage::Arrive:
			if (const FString Busy = Run.Quiet.Ask(World); InStage > SettlePlace && (Busy.IsEmpty() || InStage > SettlePlace + LongestRest))
			{
				Run.Quiet.Reset();
				Tell(Run, Busy.IsEmpty() ? FString::Printf(TEXT("%s: quiet after %.0f s"), Name, InStage) : FString::Printf(TEXT("%s: WAITED IN VAIN, %.0f s, the times are too long: %s"), Name, InStage, *Busy));
				Run.Test = 0;
				Run.Reference = FCost();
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
				const FCost Threads = Read(Run);
				Tell(Run, FString::Printf(TEXT("threads: game %.1f ms, render %.1f, RHI %.1f"), Threads.Game, Threads.Render, Threads.Rhi));
				Tell(Run, FString::Printf(TEXT("memory: %.2f GB, at most %.2f"), FPlatformMemory::GetStats().UsedPhysical / 1073741824.0, FPlatformMemory::GetStats().PeakUsedPhysical / 1073741824.0));
				TellSlowest(Run, Threads);
				TellBusy(Run, World);
				TellDraws(Run, World);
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
				Run.Reference = Read(Run);
				Tell(Run, FString::Printf(TEXT("%-8s %-48s frame %5.1f  GPU %5.1f  game %5.1f  render %5.1f  RHI %5.1f"), Name, TEXT("as it is"), Run.Reference.Frame, Run.Reference.Gpu, Run.Reference.Game, Run.Reference.Render, Run.Reference.Rhi));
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
			if (InStage < FMath::Max(SettleTest, Tests[Run.Test].Settle))
			{
				Run.Frames.Reset();
				Run.Gpu.Reset();
			}
			else if (InStage > FMath::Max(SettleTest, Tests[Run.Test].Settle) + MeasureTest)
			{
				const FCost Cost = Read(Run);
				const FCost& Was = Run.Reference;
				Tell(Run, FString::Printf(TEXT("%-8s %-48s frame %5.1f  GPU %5.1f  saves: frame %5.1f, GPU %5.1f, game %5.1f, render %5.1f, RHI %5.1f"), Name, Tests[Run.Test].Name, Cost.Frame, Cost.Gpu,
					Was.Frame - Cost.Frame, Was.Gpu - Cost.Gpu, Was.Game - Cost.Game, Was.Render - Cost.Render, Was.Rhi - Cost.Rhi));
				PutBack(Run, World);
				// Grass and people come back as slowly as they went; the next reference would still see them on their way.
				Run.Reference = Tests[Run.Test].Settle > 0.0 ? FCost() : Run.Reference;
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
			Active->bOnlyNext |= Word == TEXT("next");
			Active->bOnlyNew |= Word == TEXT("new");
			Active->bOnlyCpu |= Word == TEXT("cpu");
			Active->bOnlyMap |= Word == TEXT("map");
			Active->bOnlyHost |= Word == TEXT("host");
			Active->Friend = Word == TEXT("friendnear") ? FRun::EFriend::Near : Word == TEXT("friendfar") ? FRun::EFriend::Far : Active->Friend;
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

	FAutoConsoleCommand PassesCommand(TEXT("BC.Perf.Passes"), TEXT("BC.Perf.Passes <noon sunset bank night west dallas lamps here> <quick, next, new, cpu, map or host> <friendnear or friendfar, for a host> <quit>: what each part of the picture costs, about three minutes a place. Without a name: noon, sunset and bank of Grapevine."), FConsoleCommandWithArgsDelegate::CreateStatic(&Start));
}

#endif
