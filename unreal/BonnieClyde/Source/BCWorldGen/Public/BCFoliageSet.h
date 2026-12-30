#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BCFoliageSet.generated.h"

class UStaticMesh;

USTRUCT(BlueprintType)
struct BCWORLDGEN_API FBCFoliageModels
{
	GENERATED_BODY()

	/** A species of trees.bin, or a "model" of the ground cover in scatter.json. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FName Id;
	/** Which one a plant uses follows from the data, so the order must be the same on every machine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<TObjectPtr<UStaticMesh>> Meshes;
};

/** The models that stand for every plant, rock and tuft. Written by bc/world.py as /Game/Generated/World/DA_Foliage. */
UCLASS(BlueprintType)
class BCWORLDGEN_API UBCFoliageSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** In the order of "plants" in scatter.json. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<FBCFoliageModels> Plants;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<FBCFoliageModels> GroundCover;
};
