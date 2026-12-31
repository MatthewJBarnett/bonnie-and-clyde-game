#pragma once

#include "BCAlmanac.h"
#include "BCClimate.h"
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "GameplayTagContainer.h"
#include "BCEnvironmentComponent.generated.h"

class ABCEnvironmentRig;
class ABCGameState;

/** Weather ordered by a mission. Times are server world seconds, so it does not depend on the game clock. */
USTRUCT()
struct FBCForcedWeather
{
	GENERATED_BODY()

	/** 0 is none. */
	UPROPERTY() uint8 Number = 0;
	UPROPERTY() EBCWeather Kind = EBCWeather::Clear;
	UPROPERTY() bool bInstant = false;
	/** Metres. */
	UPROPERTY() float PlaceX = 0.f;
	UPROPERTY() float PlaceY = 0.f;
	UPROPERTY() float DirX = 0.f;
	UPROPERTY() float DirY = 1.f;
	UPROPERTY() double Start = 0.0;
	/** When it begins to leave. Negative: stays. */
	UPROPERTY() double End = -1.0;
};

USTRUCT()
struct FBCForcedStrike
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize Place = FVector::ZeroVector;
	UPROPERTY() double Time = -1.0;
	UPROPERTY() int32 Seed = 0;
};

/**
 * Sun and weather, on the game state. Replicates a seed, weather set by missions and what lies on the ground; all the rest is worked out
 * on each machine from the shared clock, so everybody sees the same front in the same place and a late joiner has it at once.
 */
UCLASS()
class BCENVIRONMENT_API UBCEnvironmentComponent : public UActorComponent, public IBCEnvironmentInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCEnvironmentComponent();

	static UBCEnvironmentComponent* Get(const UObject* WorldContext);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// ---- IBCEnvironmentInterface
	virtual FBCWeatherSample SampleWeather(const FVector& Location) const override;
	virtual bool IsSheltered(const FVector& Location, const AActor* Ignore = nullptr) const override;
	virtual FVector GetSunDirection() const override { return GetSky().Sun; }
	virtual float GetSunAltitude() const override { return static_cast<float>(GetSky().SunAltitude); }
	virtual FVector GetMoonDirection() const override { return GetSky().Moon; }
	virtual float GetMoonPhase() const override { return static_cast<float>(GetSky().MoonLit); }
	virtual void GetSunTimes(float& OutRise, float& OutSet) const override;
	virtual bool IsNight() const override { return GetSky().SunAltitude < -4.0; }
	virtual float GetOutdoorLux(const FVector& Location) const override;
	virtual void GetFronts(TArray<FBCWeatherFront>& Out) const override;
	virtual bool GetTornado(FVector& OutPosition, float& OutStrength) const override;
	virtual void GetForecast(const FVector& Location, float Hours, TArray<FBCForecastEntry>& Out) const override;
	virtual FBCLightningEvent& OnLightning() override { return LightningEvent; }
	virtual void SetWeather(EBCWeather Kind, float Seconds, const FVector& Place, bool bInstant) override;
	virtual void ClearWeather() override;
	virtual void SkipToHour(float Hour) override;
	virtual void StrikeLightning(const FVector& Location) override;
	virtual void WriteRecord(FBCEnvironmentRecord& Out) const override;
	virtual void ReadRecord(const FBCEnvironmentRecord& Record) override;

	// ---- IBCSaveable: the same weather in a saved game and with a new host
	virtual FName GetSaveName() const override { return FName(TEXT("environment")); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	// ---- for the rig, on any machine
	const FBCSkyState& GetSky() const;
	const TArray<FBCFrontNow>& GetActiveFronts() const;
	void SampleAir(const FVector& Location, FBCWeatherResult& Out) const;
	/** 0 to 1 each, blended between the cells of the grid. */
	void SampleGround(const FVector& Location, double& OutWet, double& OutSnow, double& OutDust) const;
	double GetServerSeconds() const;
	double GetHours() const;
	double GetTimeScale() const;
	/** Another number each time that a weather is ordered at once; 0 when the last one came by itself or slowly. */
	int32 GetInstantWeather() const { return Forced.bInstant ? Forced.Number : 0; }

	/** The ground is remembered on a grid over the map. */
	static constexpr int32 GridSize = 12;
	static constexpr double CellMetres = 420.0;

private:
	struct FMoment
	{
		uint64 Frame = MAX_uint64;
		TArray<FBCFrontNow> Fronts;
		FBCForcedNow Forced;
		FBCSkyState Sky;
	};
	struct FThunder
	{
		double At = 0.0;
		FBCLightningStrike Strike;
	};

	const FMoment& Now() const;
	void FindFronts(double Hours, double ServerSeconds, TArray<FBCFrontNow>& OutFronts, FBCForcedNow& OutForced) const;
	void PlanFor(int32 Day) const;
	bool ForcedAt(double ServerSeconds, FBCForcedNow& OutForced, FBCFrontNow& OutFront, bool& bOutFront) const;
	double ForcedFinish() const;

	void TickGround(float DeltaTime);
	void TickServer();
	/** At sunrise and dusk the clock goes slower, or the light would halve every few seconds. */
	void PaceClock();
	void TickLightning();
	void Flash(const FBCLightningStrike& Strike);
	void TickLocal();
	bool GetListener(FVector& OutLocation) const;
	void Raise(const FGameplayTag& Tag, FName Name, const FVector& Position, float Amount);
	double GroundHeight(double X, double Y) const;

	UPROPERTY(Replicated) uint32 Seed = 0;
	UPROPERTY(Replicated) FBCForcedWeather Forced;
	UPROPERTY(Replicated) TArray<FBCForcedStrike> Strikes;
	/** GridSize squared values each, rows from south to north, west to east inside a row. */
	UPROPERTY(Replicated) TArray<uint8> Wetness;
	UPROPERTY(Replicated) TArray<uint8> Snow;
	UPROPERTY(Replicated) TArray<uint8> SettledDust;

	/** Server: the same three with full precision. */
	TArray<double> ExactGround;
	double GroundHours = -1.0;
	float GroundWait = 0.f;
	float ServerWait = 0.f;
	float LocalWait = 0.f;
	double LastLightning = -1.0;
	EBCWeather LocalKind = EBCWeather::Clear;
	bool bLocalKnown = false;
	TSet<int32> Warned;
	TArray<FThunder> Thunder;
	FBCLightningEvent LightningEvent;
	TWeakObjectPtr<ABCEnvironmentRig> Rig;
	bool bOwnsRig = false;

	mutable FMoment Moment;
	mutable TArray<FBCPlannedFront> Plan;
	mutable int32 PlanDay = INDEX_NONE;
	mutable uint32 PlanSeed = 0;
	mutable int32 PlanShift = 0;
	/** The calendar may stand still or begin in 1930; the season follows it. */
	int32 GetDateShift(double Hours) const;
};
