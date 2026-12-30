#pragma once

#include "ChaosVehicleWheel.h"
#include "BCVehicleWheel.generated.h"

/** Real radius, springs and brakes come from the model table when the wheels are created. */
UCLASS()
class BCVEHICLES_API UBCVehicleWheelFront : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UBCVehicleWheelFront(const FObjectInitializer& ObjectInitializer);
};

UCLASS()
class BCVEHICLES_API UBCVehicleWheelRear : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	UBCVehicleWheelRear(const FObjectInitializer& ObjectInitializer);
};
