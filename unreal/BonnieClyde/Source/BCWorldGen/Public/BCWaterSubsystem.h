#pragma once

#include "Interfaces/BCCharacterInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCWaterSubsystem.generated.h"

/** Rivers and lakes from the map data, for swimming, floating, fishing and cars. The same answer on every machine, whatever has streamed in. */
UCLASS()
class BCWORLDGEN_API UBCWaterSubsystem : public UWorldSubsystem, public IBCWaterProviderInterface
{
	GENERATED_BODY()

public:
	virtual bool GetWaterAt(const FVector& Location, float& OutSurfaceZ, FVector& OutCurrent) const override;
};
