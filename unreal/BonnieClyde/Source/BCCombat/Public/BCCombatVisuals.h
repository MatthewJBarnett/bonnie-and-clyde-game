#pragma once

#include "Engine/DataAsset.h"
#include "BCCombatVisuals.generated.h"

class UBCModelAsset;
class UMaterialInterface;
class UNiagaraSystem;
class UStaticMesh;

/** References to everything combat shows. Content/Python/bc/combat.py fills /Game/Generated/Combat/DA_CombatVisuals. Every entry may be empty. */
UCLASS(BlueprintType)
class BCCOMBAT_API UBCCombatVisuals : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Weapon id to model. Grip at the origin, barrel along +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons") TMap<FName, TObjectPtr<UStaticMesh>> WeaponMeshes;

	/** Weapon id to the whole model with its moving pieces: slide, bolt, pump, cylinder, magazine. WeaponMeshes holds only the body of these. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons") TMap<FName, TObjectPtr<UBCModelAsset>> WeaponModels;

	/** pistol, rifle, shotgun. Length along +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapons") TMap<FName, TObjectPtr<UStaticMesh>> CasingMeshes;

	/** smoke, dust, flame, spark, tracer, flash, gas, blood, chip, glass, casing, arc. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects") TMap<FName, TObjectPtr<UMaterialInterface>> ParticleMaterials;

	/** Bullet holes by surface name, plus blood and scorch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects") TMap<FName, TObjectPtr<UMaterialInterface>> Decals;

	/** The broken inside of glass, wood, stone and metal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects") TMap<FName, TObjectPtr<UMaterialInterface>> BreakMaterials;

	/**
	 * Optional Niagara systems that are played as well: muzzle, impact_<surface>, explosion, fire, gas.
	 * They receive the user parameters Direction (vector) and Scale (float).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effects") TMap<FName, TObjectPtr<UNiagaraSystem>> NiagaraSystems;
};
