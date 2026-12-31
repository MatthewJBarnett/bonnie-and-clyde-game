#pragma once

#include "BCAlmanac.h"
#include "BCClimate.h"
#include "BCEnvironmentSettings.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "BCEnvironmentRig.generated.h"

class UBCEnvironmentComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UPostProcessComponent;
class USceneCaptureComponent2D;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
class UVolumetricCloudComponent;
class APlayerController;

/**
 * Everything you see of sky and weather, on one machine. Never replicated: it draws what UBCEnvironmentComponent says.
 * One stands in the map so that the editor is lit; its preview values do nothing in a running game.
 * All light is in real units: lux for sun and moon, cd/m2 for everything that glows, EV100 for the camera.
 */
UCLASS(NotBlueprintable, HideCategories = (Input, Collision, Replication, HLOD, Cooking))
class BCENVIRONMENT_API ABCEnvironmentRig : public AActor
{
	GENERATED_BODY()

public:
	ABCEnvironmentRig();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** For looking at the map in the editor. */
	UPROPERTY(EditAnywhere, Category = "Preview", meta = (ClampMin = "0")) int32 PreviewDay = 60;
	UPROPERTY(EditAnywhere, Category = "Preview", meta = (ClampMin = "0", ClampMax = "24")) float PreviewHour = 17.5f;
	UPROPERTY(EditAnywhere, Category = "Preview") EBCWeather PreviewWeather = EBCWeather::Clear;
	UPROPERTY(EditAnywhere, Category = "Preview", meta = (ClampMin = "0", ClampMax = "1")) float PreviewWetness = 0.f;

	/** Black and white cinema of the time: newsreels, photographs, the movie house. */
	UFUNCTION(BlueprintCallable, Category = "Environment")
	void SetNewsreel(bool bOn) { bNewsreel = bOn; }
	/** Photo mode and cutscenes: stops added to the exposure. */
	UFUNCTION(BlueprintCallable, Category = "Environment")
	void SetExposureOffset(float Stops) { ExposureOffset = Stops; }
	/** Lux of sun and sky on level ground as drawn now, without the shadows of single clouds. For the test BC.Look.Light. */
	double GetDaylight() const { return DaylightNow; }
	/** The clock has jumped, and it is dark until the new light is there. */
	bool IsChangingInTheDark() const { return DarkSince > 0.0; }

private:
	/** All that one frame of weather needs. */
	struct FScene
	{
		FBCSkyState Sky;
		FBCWeatherResult Weather;
		TArray<FBCFrontNow> Fronts;
		double Wet = 0.0;
		double Snow = 0.0;
		double Dust = 0.0;
		FVector Camera = FVector::ZeroVector;
		double Seconds = 0.0;
		int32 DayOfYear = 120;
		float DeltaSeconds = 0.f;
		bool bCut = true;
	};
	struct FFlash
	{
		FBCLightningStrike Strike;
		double Start = 0.0;
		double Length = 0.3;
	};

	void LoadAssets();
	void MakeWeatherMeshes();
	void ApplyQuality();
	void Draw(const FScene& Scene);
	void DrawSunAndSky(const FScene& Scene);
	void DrawFog(const FScene& Scene);
	void DrawPicture(const FScene& Scene);
	void DrawFronts(const FScene& Scene);
	void DrawPrecipitation(const FScene& Scene);
	void DrawFlashes(const FScene& Scene);
	void DrawShelter(const FScene& Scene);
	void DrawFrontVolume(UStaticMeshComponent* Mesh, UMaterialInstanceDynamic* Material, const FBCFrontNow* Front, const FScene& Scene, int32 Look);
	/** 0 to 1: how much a wall of dust between here and the sun lets through. */
	double SunPastFronts(const FScene& Scene) const;
	/** Lux on the ground of the darkest night, a tenth of a full moon. NightHelp 0 turns it off. */
	static double NightFill();
	void OnLightning(const FBCLightningStrike& Strike);
	void ShowBolt(const FBCLightningStrike& Strike);
	void OnGraphicsChanged();
	void SetVector(FName Name, const FLinearColor& Value);
	void SetScalar(FName Name, double Value);
	/** For our own materials and the core's masters. */
	void SetShelter(const FLinearColor& Value);

	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<USceneComponent> Base;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UDirectionalLightComponent> SunLight;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UDirectionalLightComponent> MoonLight;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UDirectionalLightComponent> FlashLight;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UVolumetricCloudComponent> Clouds;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UPostProcessComponent> Picture;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> Dome;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> Stars;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> DustWall;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> RainCurtain;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> Funnel;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> Drops;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UStaticMeshComponent> Splashes;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<UInstancedStaticMeshComponent> Bolt;
	UPROPERTY(VisibleAnywhere, Category = "Environment") TObjectPtr<USceneCaptureComponent2D> ShelterView;

	/** From Content/Python/bc/environment.py, found by path: null until it has run, and everything copes with that. */
	UPROPERTY(Transient) TObjectPtr<UMaterialParameterCollection> Shared;
	UPROPERTY(Transient) TObjectPtr<UMaterialParameterCollection> Surfaces;
	/** What the materials were last told of bc.Look.*; -1: nothing yet. */
	float LooksTold[4] = { -1.f, -1.f, -1.f, -1.f };
	UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> ShelterMap;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> StarMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> DropMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> SplashMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> FrontMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInterface> HazeMaterial;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> StarInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DropInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> SplashInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> DustInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CurtainInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> FunnelInstance;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> BoltInstance;

	FBCAir Smoothed;
	double SmoothWet = 0.0;
	double SmoothSnow = 0.0;
	double SmoothDust = 0.0;
	FVector LastCamera = FVector::ZeroVector;
	bool bFirst = true;
	/** Keeps the old light until the screen is black when the clock or the weather jumps. True: draw nothing new in this frame. */
	bool WaitForBlack(const UBCEnvironmentComponent& Environment, const APlayerController& Player, bool& bOutCut);
	void SayTime(double Before, double After) const;
	double HoursShown = 0.0;
	int32 InstantShown = 0;
	/** Seconds of the real clock. DarkSince 0: no black going on. */
	double DarkSince = 0.0;
	bool bDarkCut = false;
	bool bOwnFade = false;
	double DaylightNow = 0.0;
	/** Where the lights stand now: bc.Sun.Step. */
	FVector HeldSun = FVector::ZeroVector;
	FVector HeldMoon = FVector::ZeroVector;
	/** Height of the ground under the camera, followed slowly: fog lies on it. */
	double GroundLevel = 0.0;
	float GroundWait = 0.f;
	/** Metres the drops have moved, wrapped to their cube. */
	FVector DropTravel = FVector::ZeroVector;
	FVector ShelterCentre = FVector(1.0e12);
	float ShelterAge = 1000.f;
	TArray<FFlash> Flashes;
	bool bBoltShown = false;
	/** Light on level ground, for things that light themselves. */
	double SunLux = 0.0;
	double OpenSunLux = 0.0;
	/** What the dome and the fog get back of the light that the dimmed sun does not give them. */
	double SkyGain = 1.0;
	double SkyNits = 0.0;
	FLinearColor SunColour = FLinearColor::White;
	double OutdoorEV = 15.0;
	/** 1 while the camera is in a room, looked for five times a second. */
	float Indoors = 0.f;
	/** Until when bounced light is worked out faster, because the eye has gone through a door or has turned quickly. Seconds of the clock on the wall. */
	double HurryUntil = 0.0;
	FRotator LastSight = FRotator::ZeroRotator;
	double NextRoofLook = 0.0;
	/** The look of the country where the camera is. */
	FBCPlaceLook PlaceNow;
	bool bNewsreel = false;
	float ExposureOffset = 0.f;
	double LastMie = -1.0;
	FDelegateHandle LightningHandle;
	FDelegateHandle GraphicsHandle;
};
