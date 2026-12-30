#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "BCInteractionSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** One movable thing: a sack, a small item. */
USTRUCT(BlueprintType)
struct BCINTERACTION_API FBCThingArt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TObjectPtr<UStaticMesh> Mesh = nullptr;
	/** Replaces the material of plain stand-in shapes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TObjectPtr<UMaterialInterface> Material = nullptr;
	/** Centimetres the mesh is fitted into. 0 keeps its own size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") FVector Size = FVector::ZeroVector;
};

/** Written by Content/Python/bc/interaction.py. Without it everything works with plain shapes. */
UCLASS(BlueprintType)
class BCINTERACTION_API UBCInteractionArt : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** money, crate, and any item id. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TMap<FName, FBCThingArt> Things;
};

/** Config/DefaultBCInteraction.ini */
UCLASS(config = BCInteraction, defaultconfig, meta = (DisplayName = "BC Interaction"))
class BCINTERACTION_API UBCInteractionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Art") TSoftObjectPtr<UBCInteractionArt> Art;

	/** Kilograms in sacks for a person without a play style bonus. */
	UPROPERTY(config, EditAnywhere, Category = "Carrying") float CarryKilograms = 40.f;

	static const UBCInteractionSettings& Get() { return *GetDefault<UBCInteractionSettings>(); }
};
