#include "BCWaterSubsystem.h"

#include "Engine/World.h"
#include "Interfaces/BCWorldGenInterface.h"

bool UBCWaterSubsystem::GetWaterAt(const FVector& Location, float& OutSurfaceZ, FVector& OutCurrent) const
{
	OutCurrent = FVector::ZeroVector;
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(GetWorld());
	FBCWaterSample Sample;
	if (!Map || !Map->IsReady() || !Map->GetWater(Location, Sample))
	{
		return false;
	}
	OutSurfaceZ = Sample.SurfaceZ;
	OutCurrent = Sample.Flow;
	return true;
}
