#include "BCEnvironmentRig.h"

#include "BCWholeWorld.h"
#include "BCCsv.h"
#include "BCEnvironmentComponent.h"
#include "BCEnvironmentSettings.h"
#include "BCGameFramework.h"
#include "BCGameUserSettings.h"
#include "BCLog.h"
#include "BCReady.h"
#include "BCTestMap.h"
#include "BCWeatherMeshes.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/BlendableInterface.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCUIInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/App.h"

namespace
{
	TAutoConsoleVariable<float> CVarSunStep(TEXT("bc.Sun.Step"), 0.f, TEXT("Degrees the sun and the moon may run ahead of their light. 0: the light turns in every frame, and every shadow of the town is drawn anew in every frame. 0.1: two or three times a second, in between the shadows are kept. ")
		TEXT("With a step r.Shadow.Virtual.ResolutionLodBiasDirectional must be the same as ...DirectionalMoving, or shadows get sharper and softer in turns."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarPlaces(TEXT("bc.Places"), 1, TEXT("1: every part of the country has its own dirt, air and wear (DefaultBCEnvironment.ini, Places). 0: the same everywhere."), ECVF_Default);
	TAutoConsoleVariable<float> CVarGroundDust(TEXT("bc.GroundDust"), 1.f, TEXT("Dust that wheels, hooves and wind keep in the lowest metres over dry ground, so that a street gets depth. 0: none."), ECVF_Default);
	TAutoConsoleVariable<float> CVarLightHurry(TEXT("bc.NoPop.Light"), 3.f, TEXT("How fast bounced light is worked out for a second and a half after going through a door or a quick turn, 1.5 to 4. 1.5: always the same, as before."), ECVF_Default);
	TAutoConsoleVariable<float> CVarNoon(TEXT("bc.Noon"), 1.f, TEXT("Under a high sun the picture is exposed for walls and faces as well as for the ground. 0: for the ground alone, which prints noon like evening."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarShelterDry(TEXT("bc.Shelter.Dry"), 1, TEXT("1: while nothing falls and nothing is wet the map of the roofs is made anew after 55 m and not after 35."), ECVF_Default);

	// How much of the finer surfaces is worked out: DefaultScalability.ini, EffectsQuality. The names are those of MPC_BC_World.
	TAutoConsoleVariable<float> CVarContact(TEXT("bc.Look.Contact"), 1.f, TEXT("Soil and shade where things meet, 0 to 1."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarWallAge(TEXT("bc.Look.WallAge"), 1.f, TEXT("Rain and sun of forty years on walls, 0 to 1."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarRoomWear(TEXT("bc.Look.RoomWear"), 0.35f, TEXT("Traces of people in rooms, 0 to 1. More than a third looks like a ruin."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarPores(TEXT("bc.Look.Pores"), 1.f, TEXT("The second, larger relief of the skin, 0 to 1."), ECVF_Scalability);

	/** Keeps a light where it is until it is a step behind. Low in the sky shadows are long and run fast, so there the steps are smaller. True when it has to be turned. */
	bool TurnLight(FVector& Held, const FVector& Wanted, bool bCut)
	{
		const double Step = CVarSunStep.GetValueOnGameThread() * FMath::Clamp(FMath::Abs(Wanted.Z) / 0.35, 0.3, 1.0);
		if (!bCut && Step > 0.0 && !Held.IsNearlyZero() && FVector::DistSquared(Held, Wanted) < FMath::Square(FMath::DegreesToRadians(Step)))
		{
			return false;
		}
		Held = Wanted;
		return true;
	}

	const TCHAR* const AssetFolder = TEXT("/Game/Generated/Environment/");
	/** Lux of the sun outside the air at the mean distance. */
	constexpr double SolarLux = 133100.0;

	/** What soil, mist and snow in the air leave of the light, noon to noon. Beam: the disc of the sun, which goes first. Sky: light from everywhere, which goes last: inside a black
		blizzard a fifth is left at its edge towards the light and a fourteenth in the depth. The first version dimmed the sun alone, and as the engine makes its whole sky out
		of the sun, sky, fog and sky light went out with it: a quarter of a lux at noon. */
	struct FLightLeft
	{
		double Beam = 1.0;
		double Sky = 1.0;

		FLightLeft(const FBCAir& Air, double PastWall)
		{
			const double Dust2 = Air[EBCAir::Dust] * Air[EBCAir::Dust];
			Beam = FMath::Exp(-3.4 * Dust2 - 1.1 * Air[EBCAir::Mist] - 0.9 * Air[EBCAir::Snowfall]) * (0.03 + 0.97 * PastWall);
			Sky = FMath::Exp(-1.6 * Dust2 - 0.25 * Air[EBCAir::Mist] - 0.25 * Air[EBCAir::Snowfall]) * (0.35 + 0.65 * PastWall);
		}
	};
	/** Extinction per metre divided by this is Unreal's fog density: 100 cm, divided by 1000 in the engine, times ln 2. */
	constexpr double FogUnit = 0.0693147;
	/** cm: the square of ground that the shelter map covers, and how high above it stands. */
	constexpr double ShelterSize = 12800.0;
	constexpr double ShelterHeight = 16000.0;
	constexpr double BoltTop = 140000.0;

	template <typename T>
	T* LoadGenerated(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("%s%s.%s"), AssetFolder, Name, Name);
		T* Found = Cast<T>(FSoftObjectPath(Path).TryLoad());
		if (!Found)
		{
			BCReady::Silent(FName(*Path), TEXT("Made by the step environment of build_all.py. Without it a part of the sky or of the weather is not there."));
		}
		return Found;
	}

	double Smooth(double From, double To, double Value)
	{
		return BCClimate::Smooth(From, To, Value);
	}

	/** Colour of direct sunlight near the ground, for things that light themselves. The real lamp gets its colour from the atmosphere. */
	FLinearColor SunlightColour(double Altitude)
	{
		const FLinearColor Low(1.f, 0.36f, 0.11f);
		const FLinearColor Five(1.f, 0.62f, 0.33f);
		const FLinearColor High(1.f, 0.94f, 0.86f);
		return Altitude < 5.0 ? FMath::Lerp(Low, Five, static_cast<float>(FMath::Clamp(Altitude / 5.0, 0.0, 1.0))) : FMath::Lerp(Five, High, static_cast<float>(Smooth(5.0, 35.0, Altitude)));
	}

	void MakeSilent(UStaticMeshComponent* Mesh)
	{
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->bReceivesDecals = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bVisibleInRayTracing = false;
		Mesh->bHiddenInSceneCapture = true;
		Mesh->SetUsingAbsoluteLocation(true);
		Mesh->SetUsingAbsoluteRotation(true);
		Mesh->SetUsingAbsoluteScale(true);
	}
}

ABCEnvironmentRig::ABCEnvironmentRig()
{
	PrimaryActorTick.bCanEverTick = true;
	// After the cameras have moved, so that sky and rain do not trail behind them.
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	bReplicates = false;
	SetCanBeDamaged(false);
#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;
#endif

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	Base->SetMobility(EComponentMobility::Movable);
	RootComponent = Base;

	SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	SunLight->SetupAttachment(Base);
	SunLight->SetMobility(EComponentMobility::Movable);
	SunLight->Intensity = 120000.f;
	SunLight->bAtmosphereSunLight = true;
	SunLight->AtmosphereSunLightIndex = 0;
	SunLight->bPerPixelAtmosphereTransmittance = true;
	SunLight->LightSourceAngle = 0.533f;
	SunLight->bCastCloudShadows = true;
	SunLight->CloudShadowStrength = 1.f;
	SunLight->CloudShadowOnSurfaceStrength = 0.75f;
	SunLight->CloudShadowOnAtmosphereStrength = 1.f;
	SunLight->CloudShadowExtent = 12.f;
	SunLight->bCastVolumetricShadow = true;
	SunLight->VolumetricScatteringIntensity = 1.f;

	MoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	MoonLight->SetupAttachment(Base);
	MoonLight->SetMobility(EComponentMobility::Movable);
	MoonLight->Intensity = 0.f;
	MoonLight->bAtmosphereSunLight = true;
	MoonLight->AtmosphereSunLightIndex = 1;
	MoonLight->LightSourceAngle = 0.52f;
	MoonLight->bUseTemperature = true;
	MoonLight->Temperature = 4150.f;
	MoonLight->SetVisibility(false);

	FlashLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Lightning"));
	FlashLight->SetupAttachment(Base);
	FlashLight->SetMobility(EComponentMobility::Movable);
	FlashLight->Intensity = 0.f;
	FlashLight->LightColor = FColor(196, 214, 255);
	FlashLight->LightSourceAngle = 1.5f;
	FlashLight->bAtmosphereSunLight = false;
	FlashLight->SetVisibility(false);

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Base);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Base);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->Intensity = 1.f;
	SkyLight->bLowerHemisphereIsBlack = true;
	SkyLight->bCloudAmbientOcclusion = true;
	SkyLight->CloudAmbientOcclusionStrength = 0.6f;

	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(Base);
	Clouds->LayerHeight = 7.f;
	Clouds->bUsePerSampleAtmosphericLightTransmittance = true;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Base);
	Fog->SetMobility(EComponentMobility::Movable);
	Fog->SetUsingAbsoluteLocation(true);
	Fog->bEnableVolumetricFog = true;

	Picture = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Picture"));
	Picture->SetupAttachment(Base);
	Picture->bUnbound = true;
	Picture->Priority = -10.f;

	const auto MakeMesh = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Base);
		MakeSilent(Mesh);
		return Mesh;
	};
	Dome = MakeMesh(TEXT("Dome"));
	// The dome and the stars are the sky that the sky light captures.
	Dome->bHiddenInSceneCapture = false;
	Stars = MakeMesh(TEXT("Stars"));
	Stars->bHiddenInSceneCapture = false;
	DustWall = MakeMesh(TEXT("DustWall"));
	RainCurtain = MakeMesh(TEXT("RainCurtain"));
	Funnel = MakeMesh(TEXT("Funnel"));
	Drops = MakeMesh(TEXT("Drops"));
	Splashes = MakeMesh(TEXT("Splashes"));
	for (UStaticMeshComponent* Mesh : {DustWall.Get(), RainCurtain.Get(), Funnel.Get(), Drops.Get(), Splashes.Get()})
	{
		Mesh->SetVisibility(false);
	}
	// Curtains behind the wall, drops in front of both.
	RainCurtain->SetTranslucentSortPriority(-3);
	DustWall->SetTranslucentSortPriority(-2);
	Funnel->SetTranslucentSortPriority(-1);

	Bolt = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Bolt"));
	Bolt->SetupAttachment(Base);
	MakeSilent(Bolt);
	Bolt->SetVisibility(false);

	ShelterView = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("ShelterView"));
	ShelterView->SetupAttachment(Base);
	ShelterView->SetUsingAbsoluteLocation(true);
	ShelterView->SetUsingAbsoluteRotation(true);
	ShelterView->ProjectionType = ECameraProjectionMode::Orthographic;
	ShelterView->OrthoWidth = static_cast<float>(ShelterSize);
	ShelterView->CaptureSource = ESceneCaptureSource::SCS_SceneDepth;
	ShelterView->bCaptureEveryFrame = false;
	ShelterView->bCaptureOnMovement = false;
	ShelterView->bAlwaysPersistRenderingState = false;
	ShelterView->ShowFlags.SetLighting(false);
	ShelterView->ShowFlags.SetFog(false);
	ShelterView->ShowFlags.SetAtmosphere(false);
	ShelterView->ShowFlags.SetCloud(false);
	ShelterView->ShowFlags.SetTranslucency(false);
	ShelterView->ShowFlags.SetPostProcessing(false);
}

// ---------------------------------------------------------------- setting up

void ABCEnvironmentRig::LoadAssets()
{
	Shared = LoadGenerated<UMaterialParameterCollection>(TEXT("MPC_Environment"));
	// The core's materials read a collection of their own.
	Surfaces = Cast<UMaterialParameterCollection>(FSoftObjectPath(TEXT("/Game/Generated/Materials/MPC_BC_World.MPC_BC_World")).TryLoad());
	ShelterMap = LoadGenerated<UTextureRenderTarget2D>(TEXT("RT_Shelter"));
	StarMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_Stars"));
	DropMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_Drops"));
	SplashMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_Splashes"));
	FrontMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_Front"));
	HazeMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_HeatHaze"));

#if WITH_EDITOR
	// Played from the project a material may still lack shaders. Until they are made the engine draws its grey squares instead, and squares are no sky: it then writes a warning across
	// the whole of it. Waited for here, before anybody sees it.
	for (const TCHAR* Name : { TEXT("M_Sky"), TEXT("M_Stars") })
	{
		if (UMaterialInterface* Material = LoadGenerated<UMaterialInterface>(Name); Material && !Material->IsComplete())
		{
			UE_LOG(LogBC, Log, TEXT("Environment: the shaders of %s are missing and are made now"), Name);
			Material->EnsureIsComplete();
		}
	}
#endif
	UStaticMesh* Sphere = Cast<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Sphere.Sphere")).TryLoad());
	UStaticMesh* Cube = Cast<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cube.Cube")).TryLoad());
	UStaticMesh* Cylinder = Cast<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")).TryLoad());
	if (UMaterialInterface* SkyMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_Sky")))
	{
		Dome->SetStaticMesh(Sphere);
		Dome->SetMaterial(0, SkyMaterial);
		// 450 km in radius: outside the clouds, which end where they meet something solid.
		Dome->SetWorldScale3D(FVector(900000.0));
		Dome->SetVisibility(true);
		if (GetWorld() && GetWorld()->IsGameWorld())
		{
			FBCWholeWorld::AddSky(*Dome);
		}
	}
	else
	{
		Dome->SetVisibility(false);
	}
	if (UMaterialInterface* CloudMaterial = LoadGenerated<UMaterialInterface>(TEXT("M_Clouds")))
	{
		Clouds->SetMaterial(CloudMaterial);
	}
	else
	{
		UE_LOG(LogBC, Warning, TEXT("Environment materials are missing: run Content/Python/build_all.py"));
	}

	const auto Instance = [this](UStaticMeshComponent* Mesh, UStaticMesh* Shape, UMaterialInterface* Material) -> UMaterialInstanceDynamic*
	{
		if (!Material || !Shape)
		{
			return nullptr;
		}
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Material, this);
		Mesh->SetStaticMesh(Shape);
		Mesh->SetMaterial(0, Made);
		return Made;
	};
	DustInstance = Instance(DustWall, Cube, FrontMaterial);
	CurtainInstance = Instance(RainCurtain, Cube, FrontMaterial);
	FunnelInstance = Instance(Funnel, Cube, FrontMaterial);
	BoltInstance = Instance(Bolt, Cylinder, LoadGenerated<UMaterialInterface>(TEXT("M_Bolt")));
}

void ABCEnvironmentRig::MakeWeatherMeshes()
{
	const FBCEnvironmentQuality& Quality = GetDefault<UBCEnvironmentSettings>()->GetQuality();
	if (StarMaterial && !StarInstance)
	{
		StarInstance = UMaterialInstanceDynamic::Create(StarMaterial, this);
		Stars->SetStaticMesh(BCWeatherMeshes::BuildStars(this, StarMaterial));
		Stars->SetMaterial(0, StarInstance);
	}
	if (DropMaterial)
	{
		if (!DropInstance)
		{
			DropInstance = UMaterialInstanceDynamic::Create(DropMaterial, this);
		}
		Drops->SetStaticMesh(BCWeatherMeshes::BuildDrops(this, DropMaterial, FMath::Clamp(Quality.Drops, 100, 40000)));
		Drops->SetMaterial(0, DropInstance);
	}
	if (SplashMaterial)
	{
		if (!SplashInstance)
		{
			SplashInstance = UMaterialInstanceDynamic::Create(SplashMaterial, this);
		}
		Splashes->SetStaticMesh(BCWeatherMeshes::BuildDrops(this, SplashMaterial, FMath::Clamp(Quality.Splashes, 100, 20000)));
		Splashes->SetMaterial(0, SplashInstance);
	}
}

void ABCEnvironmentRig::ApplyQuality()
{
	const FBCEnvironmentQuality& Quality = GetDefault<UBCEnvironmentSettings>()->GetQuality();
	Clouds->ViewSampleCountScale = Quality.CloudSamples;
	Clouds->ReflectionViewSampleCountScaleValue = Quality.CloudReflectionSamples;
	Clouds->ShadowViewSampleCountScale = Quality.CloudSamples;
	Clouds->ShadowReflectionViewSampleCountScaleValue = Quality.CloudReflectionSamples;
	Clouds->LayerBottomAltitude = GetDefault<UBCEnvironmentSettings>()->CloudBase / 1000.f;
	Clouds->MarkRenderStateDirty();
	SunLight->bCastCloudShadows = Quality.bCloudShadows;
	SunLight->MarkRenderStateDirty();
	// The shadows of a flash cost a full set of shadow maps in one frame.
	const UBCGameUserSettings* User = UBCGameUserSettings::Get();
	FlashLight->SetCastShadows(!User || User->GetPreset() >= EBCGraphicsPreset::High);
	Fog->SetVolumetricFogDistance(Quality.FogDistance * 100.f);

	FPostProcessSettings& Settings = Picture->Settings;
	Settings.bOverride_LumenFinalGatherQuality = true;
	Settings.LumenFinalGatherQuality = Quality.GatherQuality;
	Settings.bOverride_LumenSceneLightingQuality = true;
	Settings.LumenSceneLightingQuality = Quality.SceneLightingQuality;
	Settings.bOverride_LumenSceneDetail = true;
	Settings.LumenSceneDetail = Quality.SceneDetail;
	Settings.bOverride_LumenSceneViewDistance = true;
	Settings.LumenSceneViewDistance = Quality.SceneViewDistance * 100.f;
	Settings.bOverride_LumenMaxTraceDistance = true;
	Settings.LumenMaxTraceDistance = Quality.SceneViewDistance * 100.f;
	Settings.bOverride_LumenReflectionQuality = true;
	Settings.LumenReflectionQuality = Quality.ReflectionQuality;
	Settings.bOverride_LumenMaxReflectionBounces = true;
	Settings.LumenMaxReflectionBounces = Quality.ReflectionBounces;
	// A dark room must be dark: no light through walls.
	Settings.bOverride_LumenSkylightLeaking = true;
	Settings.LumenSkylightLeaking = 0.f;
	// The sun crosses the sky in half an hour: bounced light has to keep up.
	Settings.bOverride_LumenSceneLightingUpdateSpeed = true;
	Settings.LumenSceneLightingUpdateSpeed = 1.5f;
	Settings.bOverride_LumenFinalGatherLightingUpdateSpeed = true;
	Settings.LumenFinalGatherLightingUpdateSpeed = 1.5f;

	if (ShelterMap && ShelterMap->SizeX != Quality.ShelterPixels)
	{
		ShelterMap->ResizeTarget(Quality.ShelterPixels, Quality.ShelterPixels);
	}
	ShelterAge = 1000.f;

	// The editor keeps the project's values, as in UBCGameUserSettings.
	if (FApp::CanEverRender() && !GIsEditor)
	{
		for (const FString& Line : Quality.ConsoleVariables)
		{
			FString Name;
			FString Value;
			IConsoleVariable* Variable = Line.Split(TEXT("="), &Name, &Value) ? IConsoleManager::Get().FindConsoleVariable(*Name) : nullptr;
			if (Variable)
			{
				Variable->Set(*Value, ECVF_SetByCode);
			}
			else
			{
				BCReady::Silent(FName(*(TEXT("sky setting ") + Line)), TEXT("This engine has no such setting: the sky keeps the engine's own value."));
			}
		}
	}
}

void ABCEnvironmentRig::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	const UWorld* World = GetWorld();
	if (!World || World->IsGameWorld() || IsTemplate())
	{
		return;
	}
	LoadAssets();
	ApplyQuality();

	FScene Scene;
	const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromHours(PreviewDay * 24.0 + PreviewHour);
	Scene.DayOfYear = Date.GetDayOfYear();
	Scene.Sky = BCAlmanac::Compute(Date);
	Scene.Weather.Air = BCClimate::Preset(PreviewWeather);
	Scene.Weather.Air[EBCAir::Temperature] += 20.0;
	Scene.Weather.Kind = PreviewWeather;
	Scene.Wet = PreviewWetness;
	Scene.Camera = GetActorLocation() + FVector(0.0, 0.0, 200.0);
	GroundLevel = GetActorLocation().Z;
	Draw(Scene);
}

void ABCEnvironmentRig::BeginPlay()
{
	Super::BeginPlay();
	BCReady::Watch(TEXT("sky"), this, [this](FString& Words)
	{
		if (!FApp::CanEverRender())
		{
			Words = TEXT("there is no screen");
			return BCReady::EAnswer::NotNow;
		}
		const bool bDome = Dome && Dome->IsVisible() && Dome->GetStaticMesh();
		const bool bValues = Shared && Surfaces;
		Words = FString::Printf(TEXT("dome %s, values for the materials %s, daylight %.0f lux"), bDome ? TEXT("there") : TEXT("missing"), bValues ? TEXT("there") : TEXT("missing"), GetDaylight());
		return bDome && bValues && IsActorTickEnabled() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	if (GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender())
	{
		SetActorTickEnabled(false);
		return;
	}
	LoadAssets();
	ApplyQuality();
	MakeWeatherMeshes();
	if (UBCGameUserSettings* User = UBCGameUserSettings::Get())
	{
		GraphicsHandle = User->OnGraphicsChanged.AddUObject(this, &ABCEnvironmentRig::OnGraphicsChanged);
	}
}

void ABCEnvironmentRig::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCGameUserSettings* User = UBCGameUserSettings::Get())
	{
		User->OnGraphicsChanged.Remove(GraphicsHandle);
	}
	if (UBCEnvironmentComponent* Environment = UBCEnvironmentComponent::Get(this))
	{
		Environment->OnLightning().Remove(LightningHandle);
	}
	Super::EndPlay(Reason);
}

void ABCEnvironmentRig::OnGraphicsChanged()
{
	ApplyQuality();
	MakeWeatherMeshes();
}

void ABCEnvironmentRig::SetVector(FName Name, const FLinearColor& Value)
{
	if (UMaterialParameterCollectionInstance* Collection = Shared && GetWorld() ? GetWorld()->GetParameterCollectionInstance(Shared) : nullptr)
	{
		Collection->SetVectorParameterValue(Name, Value);
	}
}

void ABCEnvironmentRig::SetScalar(FName Name, double Value)
{
	if (UMaterialParameterCollectionInstance* Collection = Shared && GetWorld() ? GetWorld()->GetParameterCollectionInstance(Shared) : nullptr)
	{
		Collection->SetScalarParameterValue(Name, static_cast<float>(Value));
	}
}

// ---------------------------------------------------------------- every frame

void ABCEnvironmentRig::Tick(float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT(BC, Weather);
	Super::Tick(DeltaSeconds);
	UBCEnvironmentComponent* Environment = UBCEnvironmentComponent::Get(this);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Environment || !Player || !Player->IsLocalController() || !Player->PlayerCameraManager)
	{
		return;
	}
	if (!LightningHandle.IsValid())
	{
		LightningHandle = Environment->OnLightning().AddUObject(this, &ABCEnvironmentRig::OnLightning);
	}

	FScene Scene;
	Scene.Sky = Environment->GetSky();
	Scene.Fronts = Environment->GetActiveFronts();
	if (const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>())
	{
		Scene.DayOfYear = State->GetDate().GetDayOfYear();
	}
	Scene.Seconds = Environment->GetServerSeconds();
	Scene.DeltaSeconds = DeltaSeconds;
	Scene.Camera = Player->PlayerCameraManager->GetCameraLocation();
	Environment->SampleAir(Scene.Camera, Scene.Weather);
	Environment->SampleGround(Scene.Camera, Scene.Wet, Scene.Snow, Scene.Dust);

	Scene.bCut = bFirst || FVector::DistSquared(Scene.Camera, LastCamera) > FMath::Square(8000.0);
	if (WaitForBlack(*Environment, *Player, Scene.bCut))
	{
		return;
	}
	bFirst = false;
	LastCamera = Scene.Camera;
	const double Follow = Scene.bCut ? 1.0 : 1.0 - FMath::Exp(-DeltaSeconds * 2.2);
	// What dims the sun comes and goes over half a minute, whatever the weather does. Rain, snow, wind and cold may be quick.
	FBCAir Quick = Smoothed;
	Quick.Mix(Scene.Weather.Air, Follow);
	Smoothed.Mix(Scene.Weather.Air, Scene.bCut ? 1.0 : 1.0 - FMath::Exp(-DeltaSeconds * 0.05));
	for (const EBCAir Part : { EBCAir::Rain, EBCAir::Snowfall, EBCAir::Wind, EBCAir::Temperature })
	{
		Smoothed[Part] = Quick[Part];
	}
	Scene.Weather.Air = Smoothed;
	// The ground is sent in steps every two seconds: spread them.
	const double Slow = Scene.bCut ? 1.0 : 1.0 - FMath::Exp(-DeltaSeconds * 0.5);
	SmoothWet += (Scene.Wet - SmoothWet) * Slow;
	SmoothSnow += (Scene.Snow - SmoothSnow) * Slow;
	SmoothDust += (Scene.Dust - SmoothDust) * Slow;
	Scene.Wet = SmoothWet;
	Scene.Snow = SmoothSnow;
	Scene.Dust = SmoothDust;

	GroundWait -= DeltaSeconds;
	if (GroundWait <= 0.f || Scene.bCut)
	{
		GroundWait = 0.5f;
		FHitResult Hit;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCFogGround), false);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Scene.Camera, Scene.Camera - FVector(0.0, 0.0, 30000.0), ECC_WorldStatic, Query))
		{
			GroundLevel = Scene.bCut ? Hit.ImpactPoint.Z : FMath::Lerp(GroundLevel, Hit.ImpactPoint.Z, 0.12);
		}
	}
	Draw(Scene);
}

bool ABCEnvironmentRig::WaitForBlack(const UBCEnvironmentComponent& Environment, const APlayerController& Player, bool& bOutCut)
{
	constexpr double Falls = 0.5;
	constexpr double Stays = 0.9;
	const double Hours = Environment.GetHours();
	const int32 Instant = Environment.GetInstantWeather();
	const double Clock = FPlatformTime::Seconds();
	APlayerCameraManager* Lens = Player.PlayerCameraManager;
	if (bFirst)
	{
		HoursShown = Hours;
		InstantShown = Instant;
		return false;
	}
	const bool bJumped = FMath::Abs(Hours - HoursShown) > 1.0 / 6.0 || (Instant != InstantShown && Instant != 0);
	if (DarkSince <= 0.0)
	{
		if (!bJumped)
		{
			HoursShown = Hours;
			InstantShown = Instant;
			return false;
		}
		DarkSince = Clock;
		bDarkCut = false;
		// Somebody else may hold the screen black already: the end of a life, a place that is still loading, a scene.
		bOwnFade = !(Lens->bEnableFading && Lens->FadeAmount > 0.9f);
		if (bOwnFade)
		{
			Lens->StartCameraFade(0.f, 1.f, static_cast<float>(Falls), FLinearColor::Black, false, true);
		}
		else
		{
			DarkSince -= Falls;
		}
	}
	const double Dark = Clock - DarkSince;
	if (Dark < Falls + 0.05 && bOwnFade)
	{
		return true;
	}
	if (!bDarkCut || bJumped)
	{
		bDarkCut = true;
		bOutCut = true;
		if (FMath::Abs(Hours - HoursShown) > 1.0 / 6.0)
		{
			SayTime(HoursShown, Hours);
		}
	}
	HoursShown = Hours;
	InstantShown = Instant;
	if (Dark > Falls + Stays)
	{
		DarkSince = 0.0;
		if (bOwnFade)
		{
			Lens->StartCameraFade(1.f, 0.f, static_cast<float>(Falls), FLinearColor::Black, false, false);
		}
	}
	return false;
}

void ABCEnvironmentRig::SayTime(double Before, double After) const
{
	UBCUIServiceBase* Page = UBCUIServiceBase::Get(this);
	if (!Page || BCTestMap::IsTownGame(GetWorld()))
	{
		// In the small game nothing stands in the middle of the picture (docs/unreal/HUD.md). The light tells the hour.
		return;
	}
	const int32 Days = FMath::FloorToInt32(After / 24.0) - FMath::FloorToInt32(Before / 24.0);
	const double Hour = After - FMath::FloorToDouble(After / 24.0) * 24.0;
	const TCHAR* Part = Hour < 4.5 || Hour >= 21.0 ? TEXT("night") : Hour < 12.0 ? TEXT("morning") : Hour < 17.0 ? TEXT("afternoon") : TEXT("evening");
	const FString Line = Days > 1 ? FString::Printf(TEXT("%d days later"), Days) : Days == 1 && Hour >= 4.5 ? FString::Printf(TEXT("The next %s"), Part) : Days < 0 ? FString() : FString::Printf(TEXT("That %s"), Part);
	if (!Line.IsEmpty())
	{
		Page->ShowTitleCard(Line, FString(), 1.8f);
	}
}

void ABCEnvironmentRig::Draw(const FScene& Scene)
{
	PlaceNow = CVarPlaces.GetValueOnGameThread() != 0 ? GetDefault<UBCEnvironmentSettings>()->PlaceAt(Scene.Camera.X / 100.0, Scene.Camera.Y / 100.0) : FBCPlaceLook();
	DrawSunAndSky(Scene);
	DrawFog(Scene);
	DrawPicture(Scene);
	DrawFronts(Scene);
	DrawPrecipitation(Scene);
	DrawFlashes(Scene);
	DrawShelter(Scene);

	const FBCAir& Air = Scene.Weather.Air;
	SetVector(TEXT("Wind"), FLinearColor(static_cast<float>(Scene.Weather.WindX), static_cast<float>(Scene.Weather.WindY), static_cast<float>(Air[EBCAir::Wind]), 0.f));
	SetScalar(TEXT("Seconds"), FMath::Fmod(Scene.Seconds, 3600.0));
	// Slowly: the edge of a cloud is some eighty metres deep, and its shadow needs twenty seconds to come over a street. At eleven metres a second it was like a switch.
	// Clouds drift by the server's clock, so everybody sees the same one. 9600 m is the size of the largest pattern: wrapping there cannot be seen.
	SetVector(TEXT("CloudDrift"), FLinearColor(static_cast<float>(FMath::Fmod(-1.0 * Scene.Seconds, 9600.0)), static_cast<float>(FMath::Fmod(-3.8 * Scene.Seconds, 9600.0)), static_cast<float>(FMath::Fmod(Scene.Seconds / 700.0, 1.0)), 0.f));
	SetScalar(TEXT("CloudBase"), GetDefault<UBCEnvironmentSettings>()->CloudBase);
	SetScalar(TEXT("Wetness"), Scene.Wet);
	SetScalar(TEXT("Puddles"), Smooth(0.35, 0.95, Scene.Wet));
	SetScalar(TEXT("Rain"), Air[EBCAir::Rain]);
	SetScalar(TEXT("Snowfall"), Air[EBCAir::Snowfall]);
	SetScalar(TEXT("SnowCover"), Scene.Snow);
	SetScalar(TEXT("SettledDust"), Scene.Dust);
	SetScalar(TEXT("DustInAir"), Air[EBCAir::Dust]);
	SetScalar(TEXT("CloudCover"), Air[EBCAir::Cloud]);
	SetScalar(TEXT("Storm"), Air[EBCAir::Storm]);
	const double Night = Smooth(0.5, -4.0, Scene.Sky.SunAltitude);
	SetScalar(TEXT("Night"), Night);

	if (UMaterialParameterCollectionInstance* Collection = Surfaces && GetWorld() ? GetWorld()->GetParameterCollectionInstance(Surfaces) : nullptr)
	{
		const TPair<const TCHAR*, float> Looks[] = {
			TPair<const TCHAR*, float>(TEXT("Contact"), CVarContact.GetValueOnGameThread()), TPair<const TCHAR*, float>(TEXT("WallAge"), CVarWallAge.GetValueOnGameThread()),
			TPair<const TCHAR*, float>(TEXT("RoomWear"), CVarRoomWear.GetValueOnGameThread()), TPair<const TCHAR*, float>(TEXT("Pores"), CVarPores.GetValueOnGameThread()) };
		static_assert(UE_ARRAY_COUNT(Looks) == UE_ARRAY_COUNT(LooksTold), "One memory for each");
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Looks)); ++Index)
		{
			// Only when it changes, so that BC.Look.Set can still try something else.
			if (LooksTold[Index] != Looks[Index].Value)
			{
				LooksTold[Index] = Looks[Index].Value;
				Collection->SetScalarParameterValue(FName(Looks[Index].Key), LooksTold[Index]);
			}
		}
		const double Wind = Air[EBCAir::Wind];
		Collection->SetScalarParameterValue(TEXT("Wetness"), static_cast<float>(FMath::Max(Scene.Wet, PlaceNow.NightDamp * Night * (1.0 - Scene.Snow))));
		Collection->SetVectorParameterValue(TEXT("DustColor"), PlaceNow.Soil);
		Collection->SetVectorParameterValue(TEXT("PlaceGrime"), PlaceNow.Grime);
		Collection->SetVectorParameterValue(TEXT("Place"), FLinearColor(PlaceNow.Soot, PlaceNow.Bleach, PlaceNow.Moss, PlaceNow.Drift));
		Collection->SetScalarParameterValue(TEXT("Puddles"), static_cast<float>(Smooth(0.35, 0.95, Scene.Wet)));
		Collection->SetScalarParameterValue(TEXT("Rain"), static_cast<float>(Air[EBCAir::Rain]));
		// Ignored until the core's collection has a number of this name.
		Collection->SetScalarParameterValue(TEXT("SnowCover"), static_cast<float>(Scene.Snow));
		// There is always some dust in 1933.
		Collection->SetScalarParameterValue(TEXT("Dust"), static_cast<float>(FMath::Clamp(0.12 + 0.2 * Scene.Weather.Plains + Scene.Dust - 0.25 * Scene.Wet, 0.0, 1.0)));
		Collection->SetScalarParameterValue(TEXT("Wind"), static_cast<float>(FMath::Clamp(Wind / 18.0, 0.0, 1.0)));
		Collection->SetScalarParameterValue(TEXT("WindGust"), static_cast<float>(FMath::Clamp(0.1 + 0.5 * Air[EBCAir::Storm] + Wind / 40.0, 0.0, 1.0)));
		Collection->SetScalarParameterValue(TEXT("Night"), static_cast<float>(Night));
		// 0 in the middle of April, 1 of July, 2 of October, 3 of January; winter ends at the beginning of March.
		const double Season = FMath::Fmod(Scene.DayOfYear - 105.0 + 365.0, 365.0) / 91.25;
		Collection->SetScalarParameterValue(TEXT("Season"), static_cast<float>(Season > 3.5 ? 0.0 : FMath::Min(Season, 3.0)));
		Collection->SetVectorParameterValue(TEXT("WindDirection"), FLinearColor(static_cast<float>(Scene.Weather.WindX), static_cast<float>(Scene.Weather.WindY), 0.f, 0.f));
	}
}

double ABCEnvironmentRig::SunPastFronts(const FScene& Scene) const
{
	const double Altitude = Scene.Sky.SunAltitude;
	if (Altitude < -1.0)
	{
		return 1.0;
	}
	const double Height = GetDefault<UBCEnvironmentSettings>()->DustWallHeight;
	const double X = Scene.Camera.X / 100.0;
	const double Y = Scene.Camera.Y / 100.0;
	double Light = 1.0;
	for (const FBCFrontNow& Front : Scene.Fronts)
	{
		if (Front.Kind != EBCWeather::DustStorm)
		{
			continue;
		}
		// Follow the ray to the sun until it is above the wall, and add up how much of it is inside.
		const double Reach = Height / FMath::Max(0.03, FMath::Tan(FMath::DegreesToRadians(FMath::Max(1.0, Altitude))));
		const FVector2D Flat = FVector2D(Scene.Sky.Sun.X, Scene.Sky.Sun.Y).GetSafeNormal();
		double Inside = 0.0;
		constexpr int32 Steps = 12;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const double Along = Reach * (Step + 0.5) / Steps;
			Inside += Front.Strength(X + Flat.X * Along, Y + Flat.Y * Along) * (1.0 - static_cast<double>(Step) / Steps);
		}
		Light *= FMath::Exp(-1.1 * Inside);
	}
	return Light;
}

double ABCEnvironmentRig::NightFill()
{
	return 0.021 * FMath::Clamp(static_cast<double>(GetDefault<UBCEnvironmentSettings>()->NightHelp), 0.0, 3.0);
}

void ABCEnvironmentRig::DrawSunAndSky(const FScene& Scene)
{
	const FBCSkyState& Sky = Scene.Sky;
	const FBCAir& Air = Scene.Weather.Air;
	const FBCEnvironmentQuality& Quality = GetDefault<UBCEnvironmentSettings>()->GetQuality();
	const double Dust = Air[EBCAir::Dust];
	const double PastWall = SunPastFronts(Scene);
	const double ThroughCloud = 1.0 - 0.93 * FMath::Pow(FMath::Clamp(Air[EBCAir::Cloud], 0.0, 1.0), 4.0);
	// Fog and falling snow scatter the sun; the fog component only does so between things and the eye.
	const FLightLeft Left(Air, PastWall);
	const double Dark = Smooth(-3.0, -7.0, Sky.SunAltitude);
	// The atmosphere is lit by the dimmed sun. This gives the dome and the fog back what the sky really keeps.
	SkyGain = FMath::Lerp(FMath::Clamp(Left.Sky / Left.Beam, 1.0, 100.0), 1.0, Dark);
	SetScalar(TEXT("SkyGain"), SkyGain);

	// ---- sun
	if (TurnLight(HeldSun, Sky.Sun, Scene.bCut))
	{
		SunLight->SetWorldRotation((-Sky.Sun).Rotation());
	}
	SunLight->SetIntensity(static_cast<float>(SolarLux / (Sky.SunDistance * Sky.SunDistance) * Left.Beam * (Quality.bCloudShadows ? 1.0 : ThroughCloud)));
	const bool bSunUp = Sky.SunAltitude > -0.9;
	if (static_cast<bool>(SunLight->CastShadows) != bSunUp)
	{
		SunLight->SetCastShadows(bSunUp);
	}
	// ---- moon: only when it is the brighter one
	const double MoonFade = Smooth(-3.0, -7.0, Sky.SunAltitude) * Smooth(-1.0, 1.0, Sky.MoonAltitude);
	const double MoonLux = BCAlmanac::MoonLux(Sky.MoonPhaseAngle);
	// Without a moon a faint light from almost straight above stands for stars, airglow and eyes that have got used to the dark. Neither cloud nor soil takes it: one must
	// always find the road.
	const double MoonNow = MoonLux * MoonFade * Left.Sky * (Quality.bCloudShadows ? 1.0 : ThroughCloud);
	const double Fill = NightFill() * Dark;
	const bool bFill = MoonNow * FMath::Max(0.0, Sky.Moon.Z) * ThroughCloud < Fill;
	MoonLight->SetVisibility(bFill || MoonFade > 0.0);
	if (bFill)
	{
		MoonLight->SetWorldRotation(FRotator(-78.0, 35.0, 0.0));
		// The next light of the moon turns at once, however small its step is.
		HeldMoon = FVector::ZeroVector;
		MoonLight->SetIntensity(static_cast<float>(Fill));
	}
	else if (MoonFade > 0.0)
	{
		if (TurnLight(HeldMoon, Sky.Moon, Scene.bCut))
		{
			MoonLight->SetWorldRotation((-Sky.Moon).Rotation());
		}
		MoonLight->SetIntensity(static_cast<float>(MoonNow));
	}

	// ---- air: more haze means more forward scattering around the sun and redder sunsets
	// Per kilometre at the ground. Haze is extinction per metre, and about half of what dims a far hill hangs in the lowest 1200 m that this layer describes. The engine's
	// own 0.004 is the air of a high mountain: the sky then gives 8,500 lux at noon where the table of the almanac says 14,000, and it is navy instead of pale.
	const double Mie = FMath::Min(0.16, 450.0 * (Air[EBCAir::Haze] + PlaceNow.Haze) + 0.02 * Scene.Weather.Plains + 0.05 * Dust);
	if (FMath::Abs(Mie - LastMie) > 0.02 * Mie)  // the colour of a place moves together with its haze
	{
		LastMie = Mie;
		Atmosphere->SetMieScatteringScale(static_cast<float>(Mie));
		// Soil in the air keeps the blue for itself: that is a brown sky.
		Atmosphere->SetMieScattering(FMath::Lerp(FLinearColor::White, PlaceNow.Air, 0.8f));
		Atmosphere->SetMieAbsorptionScale(static_cast<float>(Mie * (0.11 + 0.5 * Dust)));
	}

	// ---- light of the sky
	SkyLight->SetWorldLocation(Scene.Camera);
	// It photographs the dome and the fog, which are dimmed and coloured already. Dimming it here once more was the third time.
	SkyLight->SetIntensity(1.f);
	SkyLight->SetLightColor(FMath::Lerp(FLinearColor::White, FLinearColor(1.f, 0.80f, 0.60f), static_cast<float>(FMath::Clamp(Dust * 1.3, 0.0, 1.0))));

	Dome->SetWorldLocation(Scene.Camera);
	Stars->SetWorldLocationAndRotation(Scene.Camera, BCAlmanac::StarRotation(Sky.SiderealTime));
	Stars->SetVisibility(StarInstance && Sky.SunAltitude < -4.0);
	if (StarInstance)
	{
		// A star is a point: its light is spread over the pixels that the lens gives it.
		double PixelAngle = 0.0007;
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		int32 Width = 0;
		int32 Height = 0;
		if (Player && Player->PlayerCameraManager)
		{
			Player->GetViewportSize(Width, Height);
			if (Width > 0)
			{
				PixelAngle = 2.0 * FMath::Tan(FMath::DegreesToRadians(Player->PlayerCameraManager->GetFOVAngle() * 0.5)) / Width;
			}
		}
		StarInstance->SetScalarParameterValue(TEXT("PixelAngle"), static_cast<float>(PixelAngle));
		StarInstance->SetScalarParameterValue(TEXT("Haze"), static_cast<float>(BCClimate::Extinction(Air) * 1200.0));
	}

	// ---- the same light as numbers, for materials that light themselves
	const double Level = FMath::Max(0.05, Sky.Sun.Z);
	// A wall of soil is lit where the sun meets it, not where we stand, which may be in its shadow.
	OpenSunLux = FMath::Max(0.0, BCAlmanac::DaylightLux(Sky.SunAltitude) - BCAlmanac::SkylightLux(Sky.SunAltitude)) / Level * ThroughCloud;
	SunLux = OpenSunLux * PastWall;
	SkyNits = (BCAlmanac::SkylightLux(Sky.SunAltitude) + MoonLux * MoonFade * 0.2) / UE_DOUBLE_PI * FMath::Lerp(1.0, 0.45, Air[EBCAir::Storm] * Air[EBCAir::Cloud]);
	SunColour = SunlightColour(Sky.SunAltitude);
	SetVector(TEXT("Sun"), FLinearColor(static_cast<float>(Sky.Sun.X), static_cast<float>(Sky.Sun.Y), static_cast<float>(Sky.Sun.Z), static_cast<float>(SunLux)));
	SetVector(TEXT("Moon"), FLinearColor(static_cast<float>(Sky.Moon.X), static_cast<float>(Sky.Moon.Y), static_cast<float>(Sky.Moon.Z), static_cast<float>(MoonLux)));
	// Sidereal angle and latitude turn the Milky Way on the dome.
	SetVector(TEXT("Sky"), FLinearColor(static_cast<float>(FMath::DegreesToRadians(Sky.SiderealTime)), static_cast<float>(FMath::DegreesToRadians(BCAlmanac::Latitude)), static_cast<float>(SkyNits), static_cast<float>(Smooth(-6.0, -14.0, Sky.SunAltitude))));
}

void ABCEnvironmentRig::DrawFog(const FScene& Scene)
{
	const FBCAir& Air = Scene.Weather.Air;
	const double Dust = Air[EBCAir::Dust];
	const double Mist = Air[EBCAir::Mist];
	const double Mists = 0.021 * Mist * Mist;
	const double Rest = FMath::Max(0.0, BCClimate::Extinction(Air) - Mists) + PlaceNow.Haze;
	// Over dry ground, by day more than by night, with wind and on the plains more: a tenth of the light is gone after 250 m, a quarter at the far end of a street.
	const double GroundDust = 0.0005 * FMath::Clamp(static_cast<double>(CVarGroundDust.GetValueOnGameThread()), 0.0, 4.0) * FMath::Square(FMath::Clamp(1.0 - Scene.Wet - Scene.Snow, 0.0, 1.0)) * (1.0 - Mist)
		* (0.55 + 0.45 * Smooth(-4.0, 8.0, Scene.Sky.SunAltitude)) * (0.7 + FMath::Min(1.0, Air[EBCAir::Wind] / 14.0) + 0.6 * Scene.Weather.Plains) * PlaceNow.GroundDust;

	Fog->SetWorldLocation(FVector(0.0, 0.0, GroundLevel));
	Fog->SetFogDensity(static_cast<float>(Rest / FogUnit));
	// Metres in which it halves, turned into Unreal's falloff: smoke hangs low, soil and haze reach high.
	const double Halves = FMath::Lerp(FMath::Lerp(600.0, 90.0, FMath::Clamp(Air[EBCAir::Smoke] * 1.2 - Air[EBCAir::Rain], 0.0, 1.0)), 350.0, FMath::Clamp(Dust * 2.0, 0.0, 1.0));
	Fog->SetFogHeightFalloff(static_cast<float>(10.0 / Halves));
	FExponentialHeightFogData Second;
	Second.FogDensity = static_cast<float>((Mists + GroundDust) / FogUnit);
	// Metres in which it halves: dust to the eaves of a house, mist of the morning knee-high, fog higher than a church.
	const double Low = FMath::Lerp(5.0, 45.0, Mist);
	Second.FogHeightFalloff = static_cast<float>(10.0 / ((Low * Mists + 9.0 * GroundDust) / FMath::Max(1.0e-9, Mists + GroundDust)));
	Second.FogHeightOffset = 0.f;
	Fog->SetSecondFogData(Second);
	Fog->SetFogMaxOpacity(1.f);

	// Water scatters all colours; soil and smoke keep the blue.
	const float Soil = static_cast<float>(FMath::Clamp(Dust * 1.6, 0.0, 1.0));
	const float Smoke = static_cast<float>(FMath::Clamp(Air[EBCAir::Smoke] * 0.8, 0.0, 1.0)) * (1.f - Soil);
	FLinearColor Albedo = FMath::Lerp(FMath::Lerp(FLinearColor(0.97f, 0.97f, 0.97f), FLinearColor(0.62f, 0.58f, 0.53f), Smoke), FLinearColor(0.78f, 0.55f, 0.33f), Soil);
	// Clear weather shows the air of the place; fog, smoke and storms have their own colour.
	Albedo = FMath::Lerp(Albedo, Albedo * PlaceNow.Air, (1.f - Soil) * (1.f - static_cast<float>(FMath::Clamp(Mist, 0.0, 1.0))));
	Fog->SetVolumetricFogAlbedo(Albedo.ToFColor(true));
	Fog->SetVolumetricFogExtinctionScale(1.f);
	Fog->SetVolumetricFogScatteringDistribution(static_cast<float>(FMath::Lerp(0.55, 0.78, Mist)));
	const float Dim = static_cast<float>(SkyGain);
	Fog->SetSkyAtmosphereAmbientContributionColorScale(FLinearColor(Albedo.R * Dim, Albedo.G * Dim, Albedo.B * Dim));
	// The project lets the atmosphere colour the fog, so its own colour is only the glow of soil lit from above.
	const float Glow = static_cast<float>(SkyNits * FLightLeft(Air, SunPastFronts(Scene)).Sky) * Soil * 0.5f;
	Fog->SetFogInscatteringColor(FLinearColor(0.80f, 0.50f, 0.27f) * Glow);
	Fog->SetDirectionalInscatteringColor(FLinearColor::Black);
}

void ABCEnvironmentRig::DrawPicture(const FScene& Scene)
{
	const UBCEnvironmentSettings* Tuning = GetDefault<UBCEnvironmentSettings>();
	const FBCAir& Air = Scene.Weather.Air;
	const FBCSkyState& Sky = Scene.Sky;
	const double MoonLux = Sky.MoonAltitude > 0.0 ? BCAlmanac::MoonLux(Sky.MoonPhaseAngle) * Sky.Moon.Z * 0.75 : 0.0;
	// The same shares as the lamps of the sky get, so that the limits below fit what is really there.
	const FLightLeft Left(Air, SunPastFronts(Scene));
	FBCAir Clean = Air;
	Clean[EBCAir::Dust] = 0.0;
	const double SkyPart = BCAlmanac::SkylightLux(Sky.SunAltitude);
	const double SunPart = FMath::Max(0.0, BCAlmanac::DaylightLux(Sky.SunAltitude) - SkyPart);
	const double Lux = (SunPart * Left.Beam + (SkyPart + MoonLux) * Left.Sky) * BCClimate::LightThrough(Clean) + NightFill() * Smooth(-3.0, -7.0, Sky.SunAltitude) + 0.0006;
	OutdoorEV = FMath::LogX(2.0, Lux / 2.5);
	DaylightNow = Lux;
	const float Night = static_cast<float>(Smooth(5.0, -1.0, OutdoorEV));

	FPostProcessSettings& Settings = Picture->Settings;
	// ---- exposure, in EV100. A meter with limits: it follows the eye into a cellar but never makes night into day.
	Settings.bOverride_AutoExposureMethod = true;
	Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	Settings.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
	Settings.AutoExposureApplyPhysicalCameraExposure = false;
	Settings.bOverride_AutoExposureMinBrightness = true;
	// Under soil or a thunderhead the eye may open further than in a cellar: whatever the light is, one has to see the road.
	const float Gloom = static_cast<float>(FMath::Clamp(FMath::Max(Air[EBCAir::Dust], Air[EBCAir::Storm] * Air[EBCAir::Rain]), 0.0, 1.0));
	// In a room the eye opens further than on a porch, and within a second: rays up and to four sides, five times a second. A porch stops one or two of them, a room all.
	if (const double Clock = FPlatformTime::Seconds(); Clock > NextRoofLook && GetWorld())
	{
		NextRoofLook = Clock + 0.2;
		static const FVector Ways[] = { FVector(0.0, 0.0, 1.0), FVector(0.8, 0.0, 0.6), FVector(-0.8, 0.0, 0.6), FVector(0.0, 0.8, 0.6), FVector(0.0, -0.8, 0.6) };
		int32 Stopped = 0;
		for (const FVector& Way : Ways)
		{
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCRoofOverEye), false);
			Stopped += GetWorld()->LineTraceTestByObjectType(Scene.Camera, Scene.Camera + Way * 1100.0, FCollisionObjectQueryParams(ECC_WorldStatic), Query) ? 1 : 0;
		}
		const float Roof = Stopped >= 4 ? 1.f : 0.f;
		const APlayerController* Watcher = GetWorld()->GetFirstPlayerController();
		const FRotator Sight = Watcher && Watcher->PlayerCameraManager ? Watcher->PlayerCameraManager->GetCameraRotation() : LastSight;
		// A quarter turn within the fifth of a second between two looks.
		if (Roof != Indoors || FMath::Abs(FRotator::NormalizeAxis(Sight.Yaw - LastSight.Yaw)) > 45.0)
		{
			HurryUntil = Clock + 1.5;
		}
		LastSight = Sight;
		Indoors = Roof;
	}
	// The light that is left from before is a jump when it comes late. It costs only while it lasts.
	const float Hurry = FPlatformTime::Seconds() < HurryUntil ? FMath::Clamp(CVarLightHurry.GetValueOnGameThread(), 1.5f, 4.f) : 1.5f;
	Settings.LumenSceneLightingUpdateSpeed = Hurry;
	Settings.LumenFinalGatherLightingUpdateSpeed = Hurry;
	const float DayFloor = FMath::Lerp(3.2f, 1.2f, Indoors);
	Settings.AutoExposureMinBrightness = FMath::Lerp(FMath::Lerp(DayFloor, 0.f, Gloom), static_cast<float>(FMath::Clamp(OutdoorEV + 1.2, -4.0 - Tuning->NightHelp, 1.0)), Night);
	Settings.bOverride_AutoExposureMaxBrightness = true;
	// Lamps at night reach EV 7, a lit shop window 8.
	// By day the limit is what a light meter held in the sun says: the engine puts 0.18 * 2^EV on middle grey, a grey card in the sun shows 0.18 * Lux / pi, so EV = log2(Lux / pi),
	// a third below OutdoorEV. The histogram looks at the bright half of the picture, so in the open it always rests on this limit. With a low sun one looks into the light: there
	// the old limit stays, or the sky would burn out.
	const double HighSun = Smooth(11.0, 14.5, OutdoorEV);
	// That meter lies flat on the road. At noon in May the sun stands at 79 degrees: the road gets 114,000 lux, a wall on average 27,000. Whoever photographs a street holds the
	// meter upright; halfway between the two the road is bright without burning out, and houses and faces are to be seen.
	const double Through = BCClimate::LightThrough(Clean);
	const double Altitude = FMath::DegreesToRadians(FMath::Clamp(Sky.SunAltitude, 5.0, 90.0));
	const double Flat = FMath::Max(1.0, (SunPart * Left.Beam + SkyPart * Left.Sky) * Through);
	// Mean over all directions a wall can face; half the sky; half of a ground that sends back a quarter.
	const double Upright = (SunPart * Left.Beam / FMath::Tan(Altitude) / UE_DOUBLE_PI + 0.5 * SkyPart * Left.Sky) * Through + 0.125 * Flat;
	const double Noon = FMath::Clamp(0.5 * FMath::LogX(2.0, Upright / Flat), -1.1, 0.0) * HighSun * FMath::Clamp(1.0 - Scene.Snow, 0.0, 1.0) * FMath::Clamp(static_cast<double>(CVarNoon.GetValueOnGameThread()), 0.0, 1.5);
	Settings.AutoExposureMaxBrightness = static_cast<float>(FMath::Max(OutdoorEV + FMath::Lerp(0.4, -0.33, HighSun) + Noon, 7.5));
	Settings.bOverride_AutoExposureLowPercent = true;
	// At night most of the picture is black. Measured there, every lamp is eight stops too bright and burns out; the eye goes by the lit places.
	Settings.AutoExposureLowPercent = FMath::Lerp(55.f, 78.f, Night);
	Settings.bOverride_AutoExposureHighPercent = true;
	Settings.AutoExposureHighPercent = FMath::Lerp(92.f, 98.5f, Night);
	Settings.bOverride_AutoExposureSpeedUp = true;
	Settings.AutoExposureSpeedUp = 6.f;
	Settings.bOverride_AutoExposureSpeedDown = true;
	Settings.AutoExposureSpeedDown = FMath::Lerp(1.1f, 8.f, Indoors);
	Settings.bOverride_AutoExposureBias = true;
	// Dusk, storms and night are printed down.
	Settings.AutoExposureBias = static_cast<float>(-0.25 * (1.0 - HighSun) - 0.70 * Smooth(9.0, 2.0, OutdoorEV) - 0.25 * Smooth(0.0, 0.8, Air[EBCAir::Storm] * Air[EBCAir::Rain])) + ExposureOffset;

	// ---- lens and film: an uncoated 1930s lens and a fine-grained modern print, kept below what one would notice
	const float Look = bNewsreel ? 1.f : FMath::Clamp(Tuning->FilmLook, 0.f, 1.f);
	Settings.bOverride_BloomMethod = true;
	Settings.BloomMethod = EBloomMethod::BM_SOG;
	Settings.bOverride_BloomIntensity = true;
	Settings.BloomIntensity = FMath::Lerp(0.35f, 0.55f, Look);
	Settings.bOverride_BloomThreshold = true;
	Settings.BloomThreshold = -1.f;
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.32f * Look + (bNewsreel ? 0.4f : 0.f);
	Settings.bOverride_SceneFringeIntensity = true;
	Settings.SceneFringeIntensity = 0.12f * Look;
	Settings.bOverride_LensFlareIntensity = true;
	Settings.LensFlareIntensity = 0.f;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = Tuning->Grain * (bNewsreel ? 0.8f : FMath::Lerp(0.10f, 0.20f, Night));
	Settings.bOverride_FilmGrainScale = true;
	Settings.FilmGrainScale = FVector2f(bNewsreel ? 1.6f : 1.f);
	Settings.bOverride_MotionBlurAmount = true;
	Settings.MotionBlurAmount = Tuning->MotionBlur;
	Settings.bOverride_MotionBlurMax = true;
	// Percent of the width of the picture. With 4 the whole room was smeared as soon as somebody turned (shots/hands_1/app1_rob.jpg).
	Settings.MotionBlurMax = 1.2f;

	// ---- colour. Eyes half forgive lamplight, so the white point moves towards it after dark, and moonlight turns blue.
	Settings.bOverride_WhiteTemp = true;
	Settings.WhiteTemp = FMath::Lerp(6500.f, 4700.f, Night);
	Settings.bOverride_ColorSaturation = true;
	const float Saturation = bNewsreel ? 0.f : FMath::Lerp(1.f, 0.90f, Look) * FMath::Lerp(1.f, 0.88f, static_cast<float>(FMath::Clamp(Air[EBCAir::Rain] + Air[EBCAir::Snowfall], 0.0, 1.0)));
	Settings.ColorSaturation = FVector4(1.0, 1.0, 1.0, Saturation);
	// Rods see no colour: the darkest parts of a night lose theirs.
	Settings.bOverride_ColorSaturationShadows = true;
	Settings.ColorSaturationShadows = FVector4(1.0, 1.0, 1.0, FMath::Lerp(1.0, 0.6, static_cast<double>(Night)));
	Settings.bOverride_ColorContrast = true;
	Settings.ColorContrast = FVector4(1.0, 1.0, 1.0, bNewsreel ? 1.2 : 1.0 + 0.03 * Look);
	Settings.bOverride_ColorGainHighlights = true;
	Settings.ColorGainHighlights = bNewsreel ? FVector4(1.0, 1.0, 1.0, 1.0) : FVector4(1.0 + 0.020 * Look, 1.0 + 0.006 * Look, 1.0 - 0.030 * Look, 1.0);
	Settings.bOverride_ColorOffsetShadows = true;
	Settings.ColorOffsetShadows = bNewsreel ? FVector4(0.0, 0.0, 0.0, 0.0) : FVector4(0.0008 * Look, 0.0006 * Look, 0.0, 0.0);
	// A longer toe and a softer shoulder than the default curve, near a print of the period.
	Settings.bOverride_FilmSlope = true;
	Settings.FilmSlope = FMath::Lerp(0.88f, 0.84f, Look);
	Settings.bOverride_FilmToe = true;
	Settings.FilmToe = FMath::Lerp(0.55f, 0.50f, Look);
	Settings.bOverride_FilmShoulder = true;
	Settings.FilmShoulder = FMath::Lerp(0.26f, 0.30f, Look);

	if (HazeMaterial)
	{
		const double Shimmer = Tuning->GetQuality().bHeatHaze ? Air[EBCAir::Heat] * Smooth(15.0, 35.0, Sky.SunAltitude) : 0.0;
		Picture->AddOrUpdateBlendable(TScriptInterface<IBlendableInterface>(HazeMaterial.Get()), static_cast<float>(Shimmer));
	}
}

// ---------------------------------------------------------------- fronts seen from afar

void ABCEnvironmentRig::DrawFrontVolume(UStaticMeshComponent* Mesh, UMaterialInstanceDynamic* Material, const FBCFrontNow* Front, const FScene& Scene, int32 Look)
{
	if (!Front || !Material)
	{
		Mesh->SetVisibility(false);
		return;
	}
	const UBCEnvironmentSettings* Tuning = GetDefault<UBCEnvironmentSettings>();
	const double Ground = GroundLevel / 100.0;
	// Metres: a box that holds the billows too.
	double HalfWidth = Front->HalfWidth;
	double Depth = Front->Depth;
	double Height = Tuning->DustWallHeight;
	double X = Front->X;
	double Y = Front->Y;
	double Power = Front->Power;
	double Margin = 260.0;
	if (Look == 1)
	{
		Height = Tuning->CloudBase - 40.0;
	}
	else if (Look == 2)
	{
		HalfWidth = 420.0;
		Depth = 840.0;
		Height = Tuning->CloudBase - 20.0;
		Power = Front->TornadoPower;
		X = Front->TornadoX + Front->DirX * 420.0;
		Y = Front->TornadoY + Front->DirY * 420.0;
		Margin = 0.0;
	}
	const double Low = Ground - 80.0;
	const double Tall = Height * 1.35 + 80.0;
	const FVector Centre(X + Front->DirX * (Margin - Depth) * 0.5, Y + Front->DirY * (Margin - Depth) * 0.5, Low + Tall * 0.5);
	Mesh->SetWorldTransform(FTransform(FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(Front->DirY, Front->DirX)), 0.0), Centre * 100.0, FVector(Depth + Margin, HalfWidth * 2.0, Tall)));
	Mesh->SetVisibility(true);

	// Inside the front the fog component takes over; both at once would count the same soil twice.
	const double Inside = Look == 2 ? 0.0 : Front->Strength(Scene.Camera.X / 100.0, Scene.Camera.Y / 100.0);
	const double Shown = 1.0 - Smooth(0.35, 0.98, Inside);
	if (Shown < 0.01)
	{
		// Nothing would be seen, and every pixel would still be marched.
		Mesh->SetVisibility(false);
		return;
	}
	Material->SetVectorParameterValue(TEXT("Edge"), FLinearColor(static_cast<float>(X), static_cast<float>(Y), static_cast<float>(Front->DirX), static_cast<float>(Front->DirY)));
	Material->SetVectorParameterValue(TEXT("Size"), FLinearColor(static_cast<float>(HalfWidth), static_cast<float>(Depth), static_cast<float>(Height), static_cast<float>(Ground)));
	Material->SetVectorParameterValue(TEXT("Look"), FLinearColor(static_cast<float>(Look), static_cast<float>(Power), static_cast<float>(FMath::Clamp(Tuning->GetQuality().FrontSteps, 8, 96)), static_cast<float>(Shown)));
	// Its edge is still marched while the fog already holds the eye: both must have the same light, or the edge burns out.
	const double Shade = FLightLeft(Scene.Weather.Air, 1.0).Sky * FMath::Lerp(1.0, 0.5, FMath::Clamp(Inside, 0.0, 1.0));
	Material->SetVectorParameterValue(TEXT("SunColour"), SunColour * static_cast<float>(OpenSunLux * Shade));
	Material->SetVectorParameterValue(TEXT("SkyColour"), FLinearColor(0.80f, 0.93f, 1.15f) * static_cast<float>(SkyNits * Shade));
}

void ABCEnvironmentRig::DrawFronts(const FScene& Scene)
{
	const double X = Scene.Camera.X / 100.0;
	const double Y = Scene.Camera.Y / 100.0;
	const FBCFrontNow* Wall = nullptr;
	const FBCFrontNow* Curtain = nullptr;
	const FBCFrontNow* Twister = nullptr;
	double WallAway = 7000.0;
	double CurtainAway = 6000.0;
	for (const FBCFrontNow& Front : Scene.Fronts)
	{
		const double Behind = Front.Behind(X, Y);
		const double Away = FMath::Max3(-Behind, Behind - Front.Depth, FMath::Abs(Front.Aside(X, Y)) - Front.HalfWidth);
		if (Front.Power > 0.03)
		{
			if (Front.Kind == EBCWeather::DustStorm && Away < WallAway)
			{
				WallAway = Away;
				Wall = &Front;
			}
			else if ((Front.Kind == EBCWeather::Rain || Front.Kind == EBCWeather::Storm) && Away < CurtainAway)
			{
				CurtainAway = Away;
				Curtain = &Front;
			}
		}
		if (Front.bTornado && Front.TornadoPower > 0.02 && (!Twister || Front.TornadoPower > Twister->TornadoPower))
		{
			Twister = &Front;
		}
	}
	DrawFrontVolume(DustWall, DustInstance, Wall, Scene, 0);
	DrawFrontVolume(RainCurtain, CurtainInstance, Curtain, Scene, 1);
	DrawFrontVolume(Funnel, FunnelInstance, Twister, Scene, 2);

	// The cloud material raises towers over the two strongest wet fronts.
	const FBCFrontNow* Wet[2] = {nullptr, nullptr};
	for (const FBCFrontNow& Front : Scene.Fronts)
	{
		if (Front.Kind == EBCWeather::DustStorm)
		{
			continue;
		}
		if (!Wet[0] || Front.Power > Wet[0]->Power)
		{
			Wet[1] = Wet[0];
			Wet[0] = &Front;
		}
		else if (!Wet[1] || Front.Power > Wet[1]->Power)
		{
			Wet[1] = &Front;
		}
	}
	// Seven kilometres are for thunderheads. Fair clouds end 1.7 km above their base, and a lower ceiling keeps every sample of a ray where clouds are.
	const float Ceiling = Wet[0] ? 7.f : 1.8f;
	if (!FMath::IsNearlyEqual(Clouds->LayerHeight, Ceiling))
	{
		Clouds->SetLayerHeight(Ceiling);
	}
	static const FName PlaceNames[2] = {TEXT("CloudFrontA"), TEXT("CloudFrontB")};
	static const FName SizeNames[2] = {TEXT("CloudFrontASize"), TEXT("CloudFrontBSize")};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FBCFrontNow* Front = Wet[Index];
		SetVector(PlaceNames[Index], Front ? FLinearColor(static_cast<float>(Front->X), static_cast<float>(Front->Y), static_cast<float>(Front->DirX), static_cast<float>(Front->DirY)) : FLinearColor(0.f, 0.f, 1.f, 0.f));
		SetVector(SizeNames[Index], Front ? FLinearColor(static_cast<float>(Front->HalfWidth), static_cast<float>(Front->Depth), static_cast<float>(Front->Power), Front->Kind == EBCWeather::Storm ? 1.f : 0.3f) : FLinearColor(1.f, 1.f, 0.f, 0.f));
	}
}

// ---------------------------------------------------------------- what falls

void ABCEnvironmentRig::DrawPrecipitation(const FScene& Scene)
{
	const FBCAir& Air = Scene.Weather.Air;
	const double Rain = Air[EBCAir::Rain];
	const double Snow = Air[EBCAir::Snowfall];
	const double Dust = Air[EBCAir::Dust];
	const double Wind = Air[EBCAir::Wind];
	const FVector Along(Scene.Weather.WindX, Scene.Weather.WindY, 0.0);

	int32 Kind = 0;
	double Amount = Rain;
	FVector Velocity = Along * Wind * 0.65 - FVector(0.0, 0.0, 7.5);
	if (Snow > Amount)
	{
		Kind = 1;
		Amount = Snow;
		Velocity = Along * Wind * 0.8 - FVector(0.0, 0.0, 1.1);
	}
	if (Dust * 0.8 > Amount)
	{
		Kind = 2;
		Amount = Dust;
		Velocity = Along * Wind - FVector(0.0, 0.0, 0.3);
	}
	const bool bFalling = DropInstance && Amount > 0.02;
	Drops->SetVisibility(bFalling);
	Splashes->SetVisibility(SplashInstance && Rain > 0.05);

	const double Cube = BCWeatherMeshes::DropsCube / 100.0;
	DropTravel += Velocity * Scene.DeltaSeconds;
	DropTravel = FVector(FMath::Fmod(DropTravel.X, Cube), FMath::Fmod(DropTravel.Y, Cube), FMath::Fmod(DropTravel.Z, Cube));
	const FLinearColor CameraMetres(static_cast<float>(Scene.Camera.X / 100.0), static_cast<float>(Scene.Camera.Y / 100.0), static_cast<float>(Scene.Camera.Z / 100.0), 0.f);
	const float Lit = static_cast<float>(SkyNits * FLightLeft(Air, SunPastFronts(Scene)).Sky + SunLux * 0.04);
	if (bFalling)
	{
		Drops->SetWorldLocation(Scene.Camera);
		DropInstance->SetVectorParameterValue(TEXT("Camera"), CameraMetres);
		DropInstance->SetVectorParameterValue(TEXT("Travel"), FLinearColor(static_cast<float>(DropTravel.X), static_cast<float>(DropTravel.Y), static_cast<float>(DropTravel.Z), 0.f));
		DropInstance->SetVectorParameterValue(TEXT("Velocity"), FLinearColor(static_cast<float>(Velocity.X), static_cast<float>(Velocity.Y), static_cast<float>(Velocity.Z), 0.f));
		DropInstance->SetVectorParameterValue(TEXT("Drop"), FLinearColor(static_cast<float>(Kind), static_cast<float>(FMath::Clamp(Amount, 0.0, 1.0)), Lit, 0.f));
	}
	if (SplashInstance && Rain > 0.05)
	{
		Splashes->SetWorldLocation(Scene.Camera);
		SplashInstance->SetVectorParameterValue(TEXT("Camera"), CameraMetres);
		SplashInstance->SetVectorParameterValue(TEXT("Drop"), FLinearColor(0.f, static_cast<float>(FMath::Clamp(Rain, 0.0, 1.0)), Lit, 0.f));
	}
}

void ABCEnvironmentRig::DrawShelter(const FScene& Scene)
{
	const UWorld* World = GetWorld();
	if (!ShelterMap || !World || !World->IsGameWorld())
	{
		// The editor has no map of roofs: everything counts as open sky.
		SetShelter(FLinearColor(0.f, 0.f, 0.f, 0.f));
		return;
	}
	const FBCAir& Air = Scene.Weather.Air;
	// Roofs do not move; what changes under rain is parked cars and open doors.
	const bool bFalling = Air[EBCAir::Rain] + Air[EBCAir::Snowfall] > 0.02;
	const bool bDry = CVarShelterDry.GetValueOnGameThread() != 0 && !bFalling && Scene.Wet < 0.02 && Scene.Snow < 0.02;
	ShelterAge += Scene.DeltaSeconds;
	const bool bMoved = FMath::Square(Scene.Camera.X - ShelterCentre.X) + FMath::Square(Scene.Camera.Y - ShelterCentre.Y) > FMath::Square(bDry ? 5500.0 : 3500.0) || FMath::Abs(Scene.Camera.Z - ShelterCentre.Z) > 4000.0;
	if (bMoved || ShelterAge > (bFalling ? 5.f : 30.f))
	{
		// Whole pixels, so that edges do not crawl.
		const double Pixel = ShelterSize / FMath::Max(1, ShelterMap->SizeX);
		ShelterCentre = FVector(FMath::GridSnap(Scene.Camera.X, Pixel), FMath::GridSnap(Scene.Camera.Y, Pixel), Scene.Camera.Z);
		ShelterAge = 0.f;
		ShelterView->TextureTarget = ShelterMap;
		// Looking down with north at the top of the picture.
		ShelterView->SetWorldLocationAndRotation(ShelterCentre + FVector(0.0, 0.0, ShelterHeight), FRotator(-90.0, 0.0, 0.0));
		ShelterView->CaptureScene();
	}
	SetShelter(FLinearColor(static_cast<float>(ShelterCentre.X / 100.0), static_cast<float>(ShelterCentre.Y / 100.0), static_cast<float>((ShelterCentre.Z + ShelterHeight) / 100.0), static_cast<float>(ShelterSize / 100.0)));
}

void ABCEnvironmentRig::SetShelter(const FLinearColor& Value)
{
	SetVector(TEXT("Shelter"), Value);
	if (UMaterialParameterCollectionInstance* Collection = Surfaces && GetWorld() ? GetWorld()->GetParameterCollectionInstance(Surfaces) : nullptr)
	{
		Collection->SetVectorParameterValue(TEXT("Shelter"), Value);
	}
}

// ---------------------------------------------------------------- lightning

void ABCEnvironmentRig::OnLightning(const FBCLightningStrike& Strike)
{
	FFlash& Flash = Flashes.AddDefaulted_GetRef();
	Flash.Strike = Strike;
	Flash.Start = GetWorld()->GetTimeSeconds();
	Flash.Length = 0.25 + 0.35 * BCClimate::Dice(static_cast<uint32>(Strike.Seed), 1);
	if (Strike.bToGround)
	{
		ShowBolt(Strike);
	}
}

void ABCEnvironmentRig::ShowBolt(const FBCLightningStrike& Strike)
{
	if (!BoltInstance)
	{
		return;
	}
	const uint32 Seed = static_cast<uint32>(Strike.Seed);
	uint32 Drawn = 0;
	const auto Dice = [&]() { return BCClimate::Dice(Seed, ++Drawn, 9) * 2.0 - 1.0; };
	Bolt->ClearInstances();
	Bolt->SetWorldLocation(FVector(Strike.Position.X, Strike.Position.Y, 0.0));

	// A crooked line, halved again and again; branches leave it downwards.
	const auto Path = [&](const FVector& From, const FVector& To, int32 Halvings, double Radius)
	{
		TArray<FVector> Points = {From, To};
		double Sway = FVector::Dist(From, To) * 0.14;
		for (int32 Pass = 0; Pass < Halvings; ++Pass)
		{
			TArray<FVector> Finer;
			Finer.Reserve(Points.Num() * 2);
			for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
			{
				Finer.Add(Points[Index]);
				const double SwayX = Dice() * Sway;
				const double SwayY = Dice() * Sway;
				const double SwayZ = Dice() * Sway * 0.25;
				Finer.Add((Points[Index] + Points[Index + 1]) * 0.5 + FVector(SwayX, SwayY, SwayZ));
			}
			Finer.Add(Points.Last());
			Points = MoveTemp(Finer);
			Sway *= 0.5;
		}
		for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
		{
			const FVector Step = Points[Index + 1] - Points[Index];
			const double Thin = Radius * FMath::Lerp(1.0, 0.6, static_cast<double>(Index) / Points.Num());
			Bolt->AddInstance(FTransform(FRotationMatrix::MakeFromZ(Step).ToQuat(), (Points[Index] + Points[Index + 1]) * 0.5, FVector(Thin / 50.0, Thin / 50.0, Step.Size() / 98.0)));
		}
		return Points;
	};
	const FVector Top(Dice() * 22000.0, Dice() * 22000.0, FMath::Max(BoltTop, Strike.Position.Z + 60000.0));
	const TArray<FVector> Main = Path(Top, FVector(0.0, 0.0, Strike.Position.Z), 6, 22.0);
	for (int32 Branch = 0; Branch < 5; ++Branch)
	{
		const FVector From = Main[FMath::Clamp(static_cast<int32>((0.08 + 0.15 * Branch) * Main.Num()), 0, Main.Num() - 1)];
		const double Drop = (From.Z - Strike.Position.Z) * (0.35 + 0.15 * Dice());
		const double AsideX = Dice() * Drop * 0.8;
		const double AsideY = Dice() * Drop * 0.8;
		Path(From, From + FVector(AsideX, AsideY, -Drop), 4, 9.0);
	}
	bBoltShown = true;
}

void ABCEnvironmentRig::DrawFlashes(const FScene& Scene)
{
	double Best = 0.0;
	double BoltLight = 0.0;
	FVector From = FVector::UpVector;
	FVector Place = FVector::ZeroVector;
	const double Time = GetWorld() ? static_cast<double>(GetWorld()->GetTimeSeconds()) : 0.0;
	double Ease = 1.0;
	if (Flashes.Num() > 0)
	{
		const UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetWorld()->GetFirstPlayerController());
		Ease = FMath::Clamp((UI ? UI->GetSetting(TEXT("access.flash"), 100.f) : 100.f) * 0.01, 0.0, 1.0);
	}
	for (int32 Index = Flashes.Num() - 1; Index >= 0; --Index)
	{
		const FFlash& Flash = Flashes[Index];
		const double Age = Time - Flash.Start;
		if (Age > Flash.Length)
		{
			Flashes.RemoveAtSwap(Index);
			continue;
		}
		// Two to four return strokes down the same channel, each a few hundredths of a second.
		const uint32 Seed = static_cast<uint32>(Flash.Strike.Seed);
		double Stroke = Ease < 0.99 ? FMath::Sin(UE_DOUBLE_PI * Age / Flash.Length) : FMath::Exp(-Age / 0.045);
		// People whom flicker can hurt get one soft swell instead.
		for (uint32 Again = 1; Again < (Ease < 0.99 ? 1u : 4u); ++Again)
		{
			const double At = Flash.Length * 0.85 * BCClimate::Dice(Seed, Again, 21);
			if (Age >= At)
			{
				Stroke = FMath::Max(Stroke, (0.35 + 0.5 * BCClimate::Dice(Seed, Again, 22)) * FMath::Exp(-(Age - At) / 0.04));
			}
		}
		const FVector Middle = Flash.Strike.bToGround ? Flash.Strike.Position + FVector(0.0, 0.0, 45000.0) : Flash.Strike.Position;
		const double Kilometres = FMath::Max(0.25, FVector::Dist(Middle, Scene.Camera) / 100000.0);
		// A flash sends about 80 lux seconds to a place one kilometre away. Inside a cloud most of it stays there.
		const double Lux = FMath::Min(30000.0, 1500.0 / (Kilometres * Kilometres)) * Stroke * Ease * (Flash.Strike.bToGround ? 1.0 : 0.3);
		if (Lux > Best)
		{
			Best = Lux;
			From = (Middle - Scene.Camera).GetSafeNormal();
			Place = Middle;
		}
		if (Flash.Strike.bToGround)
		{
			BoltLight = FMath::Max(BoltLight, Stroke * Ease);
		}
	}
	const double Seen = FMath::Exp(-2.0 * Scene.Weather.Air[EBCAir::Dust]);
	FlashLight->SetVisibility(Best > 0.5);
	if (Best > 0.5)
	{
		if (From.Z < 0.12)
		{
			From.Z = 0.12;
		}
		FlashLight->SetWorldRotation((-From.GetSafeNormal()).Rotation());
		FlashLight->SetIntensity(static_cast<float>(Best * Seen));
	}
	SetVector(TEXT("Flash"), FLinearColor(static_cast<float>(Place.X / 100.0), static_cast<float>(Place.Y / 100.0), static_cast<float>(FMath::Max(Place.Z, BoltTop) / 100.0), static_cast<float>(Best > 0.0 ? FMath::Min(1.0, FMath::Max(BoltLight, Best / 1500.0)) : 0.0)));
	Bolt->SetVisibility(bBoltShown && BoltLight > 0.02);
	if (BoltInstance)
	{
		BoltInstance->SetScalarParameterValue(TEXT("Light"), static_cast<float>(BoltLight));
	}
	if (BoltLight <= 0.0)
	{
		bBoltShown = false;
	}
}
