#pragma once

#include "Engine/DataAsset.h"
#include "BCVehicleArt.generated.h"

class UMaterialInterface;
class UNiagaraSystem;
class UStaticMesh;

/** One mesh of a vehicle and where it belongs. Vehicle space: X forward, origin on the ground, centimetres. */
USTRUCT(BlueprintType)
struct FBCVehiclePart
{
	GENERATED_BODY()

	/** body, door_fl, wheel_rr...: the node names of docs/BLENDER.md. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part") FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part") TSoftObjectPtr<UStaticMesh> Mesh;
	/** Hinge, hub or hub of the steering wheel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part") FTransform Pivot;
	/** The mesh relative to its pivot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Part") FTransform Offset;
};

/** Everything a model looks like. Written by Content/Python/bc/vehicles.py as DA_<model>; without it the vehicle is a plain stand-in that drives the same. */
UCLASS(BlueprintType)
class BCVEHICLES_API UBCVehicleArt : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Art") FName Model;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Art") TArray<FBCVehiclePart> Parts;
	/** Empties of the model: seat_0, exhaust... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Art") TMap<FName, FTransform> Points;
	/** Size of the whole model, used for the box of train cars. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Art") FBox Bounds = FBox(ForceInit);

	const FBCVehiclePart* FindPart(FName Name) const
	{
		return Parts.FindByPredicate([Name](const FBCVehiclePart& Part) { return Part.Name == Name; });
	}
};

/** Shared effect materials and, when somebody has made them, Niagara systems that replace the built-in puffs. DA_VehicleEffects. */
UCLASS(BlueprintType)
class BCVEHICLES_API UBCVehicleEffectsAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Lit smoke, steam, dust. Per instance: red, green, blue, opacity, seed, age. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> Smoke;
	/** Glowing flame, same data. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> Flame;
	/** Small solid bits: glass, mud, sparks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> Bits;
	/** Per instance: opacity, 0 rubber or 1 mud, seed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> Track;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> BulletHole;
	/** Text parameter material of the number plate. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> PlateText;
	/** Stand-in surface for models whose art is not built yet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TSoftObjectPtr<UMaterialInterface> StandIn;
	/** explosion, fire: used instead of the puffs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects") TMap<FName, TSoftObjectPtr<UNiagaraSystem>> Systems;
};
