#pragma once

#include "Components/StaticMeshComponent.h"
#include "BCVehicleHullComponent.generated.h"

class UBodySetup;
class UPhysicalMaterial;

/**
 * The rigid body of a vehicle: two invisible boxes, one for the chassis and one for the cabin. It is a static mesh component because that is what the
 * Chaos vehicle component expects; the engine cube it carries is never drawn, and the boxes replace its collision.
 */
UCLASS()
class BCVEHICLES_API UBCVehicleHullComponent : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UBCVehicleHullComponent(const FObjectInitializer& ObjectInitializer);

	void SetBoxes(const FBox& Chassis, const FBox& Cabin);
	const FBox& GetChassis() const { return ChassisBox; }
	const FBox& GetCabin() const { return CabinBox; }

	virtual UBodySetup* GetBodySetup() override;

private:
	UPROPERTY(Transient) TObjectPtr<UBodySetup> HullSetup;
	/** How the body slides along things. The tyres have their own grip. */
	UPROPERTY(Transient) TObjectPtr<UPhysicalMaterial> Smooth;
	FBox ChassisBox = FBox(FVector(-190, -80, 30), FVector(190, 80, 110));
	FBox CabinBox = FBox(FVector(-140, -70, 110), FVector(50, 70, 170));
};
