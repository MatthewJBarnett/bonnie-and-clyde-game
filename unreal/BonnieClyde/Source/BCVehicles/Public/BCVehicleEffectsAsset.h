#pragma once

#include "Engine/DataAsset.h"
#include "BCVehicleEffectsAsset.generated.h"

class UMaterialInterface;
class UNiagaraSystem;

/** Shared effect materials, written by Content/Python/bc/vehicles.py as DA_VehicleEffects. */
UCLASS(BlueprintType)
class BCVEHICLES_API UBCVehicleEffectsAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Lit smoke, steam, dust. Per instance: red, green, blue, opacity, seed, age 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TObjectPtr<UMaterialInterface> Smoke;
	/** Glowing flame, same data. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TObjectPtr<UMaterialInterface> Flame;
	/** Small solid bits: glass, mud, sparks. Per instance: red, green, blue, glow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TObjectPtr<UMaterialInterface> Bits;
	/** Per instance: opacity, 0 rubber to 1 mud, seed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TObjectPtr<UMaterialInterface> Track;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TObjectPtr<UMaterialInterface> BulletHole;
	/** Surface of models whose art is not built yet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TObjectPtr<UMaterialInterface> StandIn;
	/** "explosion": played on top of the built-in effect when somebody has made one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TMap<FName, TObjectPtr<UNiagaraSystem>> Systems;
};
