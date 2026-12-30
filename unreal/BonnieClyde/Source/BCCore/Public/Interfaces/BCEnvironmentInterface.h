#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "UObject/Interface.h"
#include "BCEnvironmentInterface.generated.h"

UENUM(BlueprintType)
enum class EBCWeather : uint8
{
	Clear,
	Cloudy,
	Rain,
	Storm,
	Fog,
	/** A black blizzard: a wall of soil. */
	DustStorm,
	Heat,
	Snow
};

/** The weather at one place, now. The same numbers on every machine. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWeatherSample
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weather") EBCWeather Kind = EBCWeather::Clear;
	/** These are 0 to 1 and change gradually, so effects built on them do too. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Cloud = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Rain = 0.f;
	/** Thunder, dark cloud. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Storm = 0.f;
	/** Soil in the air. Above 0.5 a cloth over the mouth is needed. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Dust = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Snowfall = 0.f;
	/** Fog lying on the ground. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Mist = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Heat = 0.f;
	/** Coal and gas smoke hanging over a town. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Smoke = 0.f;
	/** What lies on the ground. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Wetness = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float SnowCover = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float SettledDust = 0.f;
	/** cm/s, steady part. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") FVector Wind = FVector::ZeroVector;
	/** Celsius. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Temperature = 20.f;
	/** Light taken away per metre of air. Contrast at a distance is exp(-Extinction * metres). */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Extinction = 0.0001f;
	/** Tyres and shoes, for rain, ice and dust in the air. Vehicles that read Wetness themselves must use IceGrip instead. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Grip = 1.f;
	/** Snow and dust only. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float IceGrip = 1.f;
	/** cm. Beyond this nothing can be made out, whatever the light. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float SightDistance = 400000.f;
	/** Multiply the usual sight range of people and the law by this. Darkness is separate: GetSightInLight. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Visibility = 1.f;
	/** Multiply the distance noise carries by this. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Hearing = 1.f;
};

/** A moving front, for the map and the radio. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCWeatherFront
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Weather") int32 Id = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") EBCWeather Kind = EBCWeather::Rain;
	/** The middle of its leading edge, cm. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") FVector Edge = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") FVector Direction = FVector::ForwardVector;
	/** cm/s of real time at the present speed of the clock. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Speed = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float HalfWidth = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Depth = 0.f;
	/** 0 to 1 */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Strength = 0.f;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCForecastEntry
{
	GENERATED_BODY()

	/** Game hours from now. */
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float InHours = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") EBCWeather Kind = EBCWeather::Clear;
	UPROPERTY(BlueprintReadOnly, Category = "Weather") float Temperature = 20.f;
};

/** What a saved game, or a new host, needs to continue the same weather. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCEnvironmentRecord
{
	GENERATED_BODY()

	UPROPERTY(SaveGame) int32 Seed = 0;
	UPROPERTY(SaveGame) TArray<uint8> Wetness;
	UPROPERTY(SaveGame) TArray<uint8> Snow;
	UPROPERTY(SaveGame) TArray<uint8> Dust;
	/** Weather set by a mission. ForcedSecondsLeft: 0 none, below 0 without end. */
	UPROPERTY(SaveGame) EBCWeather ForcedKind = EBCWeather::Clear;
	UPROPERTY(SaveGame) float ForcedSecondsLeft = 0.f;
	UPROPERTY(SaveGame) FVector ForcedPlace = FVector::ZeroVector;
};

/** One flash. Every machine gets the same one at the same moment. Position is on the ground, or in the cloud. */
struct FBCLightningStrike
{
	FVector Position = FVector::ZeroVector;
	bool bToGround = true;
	int32 Seed = 0;
};
DECLARE_MULTICAST_DELEGATE_OneParam(FBCLightningEvent, const FBCLightningStrike&);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCEnvironmentInterface : public UInterface
{
	GENERATED_BODY()
};

/** Sun, weather and what they do. Lives on the game state. Reading works on every machine; the clock itself is on ABCGameState. */
class BCCORE_API IBCEnvironmentInterface
{
	GENERATED_BODY()

public:
	/** Null before the world has started, and on a client until the game state has arrived. */
	static IBCEnvironmentInterface* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		const AGameStateBase* State = World ? World->GetGameState() : nullptr;
		return State ? Cast<IBCEnvironmentInterface>(State->FindComponentByInterface(UBCEnvironmentInterface::StaticClass())) : nullptr;
	}

	/** Cheap enough for every car and person a few times a second. */
	virtual FBCWeatherSample SampleWeather(const FVector& Location) const = 0;
	/** Traces upwards: true under a roof, a bridge or a dense tree. Costs a line trace. */
	virtual bool IsSheltered(const FVector& Location, const AActor* Ignore = nullptr) const = 0;

	/** Towards the sun, and its height above the horizon in degrees. */
	virtual FVector GetSunDirection() const = 0;
	virtual float GetSunAltitude() const = 0;
	virtual FVector GetMoonDirection() const = 0;
	/** 0 new to 1 full. */
	virtual float GetMoonPhase() const = 0;
	/** Hours of today. */
	virtual void GetSunTimes(float& OutRise, float& OutSet) const = 0;
	/** Dark enough that lamps are lit: the sun is 4 degrees below the horizon. */
	virtual bool IsNight() const = 0;
	/** Lux on open ground, clouds and dust included: 100000 at noon, 400 at sunset, 0.2 under a full moon, 0.002 without. */
	virtual float GetOutdoorLux(const FVector& Location) const = 0;
	/** How far eyes reach in this much light, as a share of daylight: 1 above 50 lux, 0.12 without a moon. */
	static float GetSightInLight(float Lux)
	{
		return FMath::Clamp(FMath::GetMappedRangeValueClamped(FVector2f(-2.7f, 1.7f), FVector2f(0.12f, 1.f), FMath::LogX(10.f, FMath::Max(Lux, 0.001f))), 0.12f, 1.f);
	}

	virtual void GetFronts(TArray<FBCWeatherFront>& Out) const = 0;
	/** False when there is none. Position on the ground, cm. */
	virtual bool GetTornado(FVector& OutPosition, float& OutStrength) const = 0;
	/** What the almanac would say. One entry for each change. */
	virtual void GetForecast(const FVector& Location, float Hours, TArray<FBCForecastEntry>& Out) const = 0;
	virtual FBCLightningEvent& OnLightning() = 0;

	// ---- server only
	/**
	 * For missions. Rain, storms and dust roll in towards Place over half a minute and stay for Seconds (0: until ClearWeather);
	 * bInstant has them there at once, everywhere, for a cut.
	 */
	virtual void SetWeather(EBCWeather Kind, float Seconds, const FVector& Place, bool bInstant) = 0;
	/** Back to the season's own weather. */
	virtual void ClearWeather() = 0;
	/** Sleeping and waiting: the next time it is this hour. The ground dries or soaks as if the hours had passed. */
	virtual void SkipToHour(float Hour) = 0;
	/** A flash for a scene. Hurts nobody. */
	virtual void StrikeLightning(const FVector& Location) = 0;
	virtual void WriteRecord(FBCEnvironmentRecord& Out) const = 0;
	virtual void ReadRecord(const FBCEnvironmentRecord& Record) = 0;
};
