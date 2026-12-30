#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "BCInteractionSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

/** One movable thing: a leaf, a sack, a small item. */
USTRUCT(BlueprintType)
struct BCINTERACTION_API FBCThingArt
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TObjectPtr<UStaticMesh> Mesh = nullptr;
	/** Replaces the material of plain stand-in shapes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TObjectPtr<UMaterialInterface> Material = nullptr;
	/** Centimetres the mesh is fitted into. 0 keeps its own size. Doors are always fitted to their opening. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") FVector Size = FVector::ZeroVector;
};

/** Written by Content/Python/bc/interaction.py. Without it everything works with plain shapes. */
UCLASS(BlueprintType)
class BCINTERACTION_API UBCInteractionArt : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** By door kind: front back double inner steel cell vault garage barn dock swing hidden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TMap<FName, FBCThingArt> Doors;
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

	/** False when the world generator places its own moving doors. State, prompts and locks keep working. */
	UPROPERTY(config, EditAnywhere, Category = "Doors") bool bSpawnDoors = true;
	/** Centimetres. Street doors are seen from far away, inner doors only matter close by. */
	UPROPERTY(config, EditAnywhere, Category = "Doors") float OuterDoorDistance = 17000.f;
	UPROPERTY(config, EditAnywhere, Category = "Doors") float InnerDoorDistance = 5500.f;
	/** Seconds an open door stays open once everybody has gone. */
	UPROPERTY(config, EditAnywhere, Category = "Doors") float DoorCloseSeconds = 25.f;
	/** Damage that breaks the lock of a wooden door. */
	UPROPERTY(config, EditAnywhere, Category = "Doors") float LockHealth = 90.f;

	/** Kilograms in sacks for a person without a play style bonus. */
	UPROPERTY(config, EditAnywhere, Category = "Carrying") float CarryKilograms = 40.f;

	static const UBCInteractionSettings& Get() { return *GetDefault<UBCInteractionSettings>(); }
};
