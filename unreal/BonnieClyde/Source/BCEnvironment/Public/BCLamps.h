#pragma once

#include "Components/PointLightComponent.h"
#include "CoreMinimal.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCLamps.generated.h"

class UBCEnvironmentComponent;

UENUM(BlueprintType)
enum class EBCLampTime : uint8
{
	Always,
	/** Street lamps, neon, beacons: whenever it is dark, also in a black blizzard at noon. */
	WhenDark,
	/** Homes: from dusk to bedtime, and again before sunrise in winter. */
	Evening,
	/** Shops and offices: dark hours until they close. */
	OpenHours,
	/** Only SetSwitch decides. */
	Switched
};

/** One kind of lamp of the 1930s, with the light it really gave. The full table and its sources are in docs/unreal/environment.md. */
struct FBCLampSpec
{
	const TCHAR* Id;
	float Lumens;
	float Kelvin;
	/** Radius of the glowing thing, cm. Its softness in shadows and its highlight. */
	float Radius;
	/** Length for tubes, cm. */
	float Length;
	/** Where it is cut off, cm: about 0.1 lux, or less for small ones. */
	float Reach;
	/** 0 steady, 1 an open fire. */
	float Flicker;
	/** Goes out with the power. */
	bool bElectric;
	/** Linear colour for neon and coloured glass; white leaves it to Kelvin. */
	FLinearColor Colour;
};

namespace BCLamps
{
	/** Null when there is no such lamp. */
	BCENVIRONMENT_API const FBCLampSpec* Find(FName Id);
	BCENVIRONMENT_API TArrayView<const FBCLampSpec> All();
	/** Gives any point or spot light the real values of a lamp. Dim 1 is as the table says. */
	BCENVIRONMENT_API void Apply(UPointLightComponent* Light, FName Id, float Dim = 1.f);
}

/**
 * A point light that knows what lamp it is, when it is lit, and that storms cut the power. Nothing is replicated: hours, darkness and power cuts
 * come from the shared clock and weather. Whether somebody shot it out is for its owner to replicate and pass to SetBroken.
 */
UCLASS(ClassGroup = (Lights), meta = (BlueprintSpawnableComponent))
class BCENVIRONMENT_API UBCLampComponent : public UPointLightComponent
{
	GENERATED_BODY()

public:
	UBCLampComponent();

	/** An id from the table: bulb_60, street_4000, lantern... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp") FName Lamp = TEXT("bulb_60");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp") EBCLampTime LitWhen = EBCLampTime::WhenDark;
	/** Share of the lumens in the table that leave the shade. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp", meta = (ClampMin = "0", ClampMax = "2")) float Dim = 1.f;

	UFUNCTION(BlueprintCallable, Category = "Lamp")
	void SetSwitch(bool bOn);
	UFUNCTION(BlueprintCallable, Category = "Lamp")
	void SetBroken(bool bNewBroken);
	UFUNCTION(BlueprintPure, Category = "Lamp")
	bool IsLit() const { return bLit; }
	/** 0 to 1, flicker included: for the material of the bulb, times its own nits. */
	UFUNCTION(BlueprintPure, Category = "Lamp")
	float GetGlow() const { return Glow; }

	/** Changes of bLit on this machine. */
	DECLARE_MULTICAST_DELEGATE_OneParam(FBCLampEvent, UBCLampComponent*);
	FBCLampEvent OnLit;

	virtual void OnRegister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	friend class UBCLampSubsystem;
	void SetGlow(float NewGlow);

	bool bSwitch = true;
	bool bBroken = false;
	bool bLit = false;
	float Glow = 1.f;
	float FullIntensity = 0.f;
	float FlickerShare = 0.f;
	bool bElectric = true;
	/** World seconds until which the power is off. */
	double DarkUntil = -1.0;
	/** 0 to 1: lamps do not all come on in the same minute. */
	float Habit = 0.f;
};

/** Looks after all lamps on this machine: a few of them each frame, those that flicker near the camera every frame. */
UCLASS()
class BCENVIRONMENT_API UBCLampSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	void Add(UBCLampComponent* Lamp);
	void Remove(UBCLampComponent* Lamp);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool WantsLight(const UBCLampComponent& Lamp, const UBCEnvironmentComponent& Environment) const;
	void OnLightning(const FBCLightningStrike& Strike);

	UPROPERTY(Transient) TArray<TObjectPtr<UBCLampComponent>> Lamps;
	int32 Next = 0;
	FDelegateHandle LightningHandle;
	TWeakObjectPtr<UBCEnvironmentComponent> Listening;
};
