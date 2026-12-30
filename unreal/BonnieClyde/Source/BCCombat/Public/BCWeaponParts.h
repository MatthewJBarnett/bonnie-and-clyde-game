#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class UBCCombatVisuals;
class UBCModelAsset;
class UStaticMeshComponent;
struct FBCWeaponDef;

enum class EBCGunPart : uint8
{
	Fixed,
	Slide,
	Bolt,
	Pump,
	Cylinder,
	Hammer,
	Trigger,
	Magazine,
	Barrels,
	/** The single barrel of a pistol, which unlocks from the slide. */
	Barrel,
	Lever,
	/** The thumbed hammers of a double gun; the right one falls first. */
	HammerLeft,
	HammerRight,
	/** Pulled by hand after loading; stays put while the gun fires. */
	ChargingHandle
};

/**
 * The pieces of a weapon model that are meshes of their own: slide, bolt, pump, lever, cylinder, magazine... They hang on the component that shows the body.
 * Only for show. Every machine works their position out from the time of the last shot and of the reload, so nothing is sent.
 */
struct BCCOMBAT_API FBCWeaponParts
{
	/** Replaces whatever was there. Weapons without a model asset have no pieces. */
	void Show(UStaticMeshComponent* Body, const UBCCombatVisuals* Visuals, FName Weapon);
	void Clear();

	/** ReloadShare runs from 0 to 1 during a reload and is below zero otherwise. Rounds: left in the gun, -1 when this machine does not know. */
	void Pose(const FBCWeaponDef& Weapon, float SinceShot, float ReloadShare, int32 Rounds);

	/** The piece the other hand moves, with its place at rest; null when there is none. */
	UStaticMeshComponent* FindPump(FTransform& OutRest) const;

	/** Null when the weapon was imported without one. */
	static const UBCModelAsset* FindModel(const UBCCombatVisuals* Visuals, FName Weapon);

private:
	struct FPiece
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		/** Relative to the piece it hangs on. */
		FTransform Rest;
		EBCGunPart Kind = EBCGunPart::Fixed;
	};

	TArray<FPiece> Pieces;
	bool bAtRest = true;
};
