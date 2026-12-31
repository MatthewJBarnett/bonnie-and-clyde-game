#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BCEnvironmentSettings.generated.h"

/** What one graphics preset spends on sky, weather and bounced light. The reasons are beside the numbers in Config/DefaultBCEnvironment.ini. */
USTRUCT()
struct BCENVIRONMENT_API FBCEnvironmentQuality
{
	GENERATED_BODY()

	/** Multiplies the steps through the clouds. */
	UPROPERTY(EditAnywhere, Category = "Quality") float CloudSamples = 1.f;
	UPROPERTY(EditAnywhere, Category = "Quality") float CloudReflectionSamples = 0.4f;
	UPROPERTY(EditAnywhere, Category = "Quality") bool bCloudShadows = true;
	/** Steps through a dust wall, a rain curtain or a funnel. */
	UPROPERTY(EditAnywhere, Category = "Quality") int32 FrontSteps = 32;
	/** Metres of real volumetric fog, where lamps make halos and beams. */
	UPROPERTY(EditAnywhere, Category = "Quality") float FogDistance = 90.f;
	/** Drops, flakes or grains in the box around the camera, and splashes on the ground. */
	UPROPERTY(EditAnywhere, Category = "Quality") int32 Drops = 9000;
	UPROPERTY(EditAnywhere, Category = "Quality") int32 Splashes = 2500;
	/** Pixels on a side of the 128 m map of what is under a roof. */
	UPROPERTY(EditAnywhere, Category = "Quality") int32 ShelterPixels = 512;
	UPROPERTY(EditAnywhere, Category = "Quality") bool bHeatHaze = true;

	UPROPERTY(EditAnywhere, Category = "Lumen") float GatherQuality = 1.f;
	UPROPERTY(EditAnywhere, Category = "Lumen") float SceneLightingQuality = 1.f;
	UPROPERTY(EditAnywhere, Category = "Lumen") float SceneDetail = 1.f;
	/** Metres. */
	UPROPERTY(EditAnywhere, Category = "Lumen") float SceneViewDistance = 200.f;
	UPROPERTY(EditAnywhere, Category = "Lumen") float ReflectionQuality = 1.f;
	UPROPERTY(EditAnywhere, Category = "Lumen") int32 ReflectionBounces = 1;

	/** "name=value". Only variables that neither DefaultScalability.ini nor UBCGameUserSettings sets. */
	UPROPERTY(EditAnywhere, Category = "Quality") TArray<FString> ConsoleVariables;
};

/** What makes one place look unlike the next: its dirt, its air, its lamps. Within Near metres of the middle it holds wholly, beyond Far not at all; later rows lie over earlier ones. */
USTRUCT()
struct BCENVIRONMENT_API FBCPlaceLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Place") FString Name;
	/** Metres, X north, Y east. */
	UPROPERTY(EditAnywhere, Category = "Place") FVector2D Middle = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, Category = "Place") float Near = 0.f;
	UPROPERTY(EditAnywhere, Category = "Place") float Far = 0.f;

	/** Colour of dust and dry mud, linear. */
	UPROPERTY(EditAnywhere, Category = "Ground") FLinearColor Soil = FLinearColor(0.33f, 0.235f, 0.15f);
	/** Times the brown of old grime: below 1 is black soot. */
	UPROPERTY(EditAnywhere, Category = "Walls") FLinearColor Grime = FLinearColor::White;
	UPROPERTY(EditAnywhere, Category = "Walls") float Soot = 0.f;
	UPROPERTY(EditAnywhere, Category = "Walls") float Bleach = 0.f;
	UPROPERTY(EditAnywhere, Category = "Walls") float Moss = 0.f;
	/** Dust blown against walls and fences. */
	UPROPERTY(EditAnywhere, Category = "Walls") float Drift = 0.f;
	/** Extinction per metre on top of the weather's: 0.0001 takes a tenth of the light in a kilometre. */
	UPROPERTY(EditAnywhere, Category = "Air") float Haze = 0.f;
	/** What the haze scatters: white is damp air, brown is soil. */
	UPROPERTY(EditAnywhere, Category = "Air") FLinearColor Air = FLinearColor::White;
	/** Times the dust that hangs over dry ground. */
	UPROPERTY(EditAnywhere, Category = "Air") float GroundDust = 1.f;
	/** Water carts, dew and drains keep streets dark at night: least wetness between sunset and sunrise. */
	UPROPERTY(EditAnywhere, Category = "Ground") float NightDamp = 0.f;

	void Blend(const FBCPlaceLook& Other, float Alpha);
};

/** Config/DefaultBCEnvironment.ini. Project Settings, Game, BC Environment. */
UCLASS(Config = BCEnvironment, DefaultConfig, meta = (DisplayName = "BC Environment"))
class BCENVIRONMENT_API UBCEnvironmentSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return FName(TEXT("Game")); }

	/** Low, Medium, High, Ultra, Cinematic. */
	UPROPERTY(Config, EditAnywhere, Category = "Quality") TArray<FBCEnvironmentQuality> Presets;

	/** The look of each part of the country. */
	UPROPERTY(Config, EditAnywhere, Category = "Places") TArray<FBCPlaceLook> Places;
	/** The places blended for a spot in metres. */
	FBCPlaceLook PlaceAt(double X, double Y) const;

	/** Film: 1 is the period grade, 0 a neutral picture. */
	UPROPERTY(Config, EditAnywhere, Category = "Picture") float FilmLook = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Picture") float Grain = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Picture") float MotionBlur = 0.5f;
	/** Stops added to moonless nights so that a road can be found without a lamp. 0 is what a camera would see. */
	UPROPERTY(Config, EditAnywhere, Category = "Picture") float NightHelp = 1.2f;

	/** Metres. The highest point of a black blizzard: real ones reached 2500, this map is a tenth of the size. */
	UPROPERTY(Config, EditAnywhere, Category = "Weather") float DustWallHeight = 700.f;
	/** Metres above sea level of the map's datum to the base of fair weather cloud. */
	UPROPERTY(Config, EditAnywhere, Category = "Weather") float CloudBase = 1300.f;

	const FBCEnvironmentQuality& GetQuality() const;
};
