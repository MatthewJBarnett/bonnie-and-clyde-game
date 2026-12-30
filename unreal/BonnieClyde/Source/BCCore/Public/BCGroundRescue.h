#pragma once

#include "CoreMinimal.h"

class UWorld;

/** For whoever has fallen through the ground, wherever the hole came from. Server; needs the map data of BCWorldGen. */
namespace BCGroundRescue
{
	/** More than two metres below the land, and in no cellar and no tunnel. */
	BCCORE_API bool IsLost(const UWorld* World, const FVector& Location);
	/** A solid place on the nearest road, facing along it. False when there is none: then nobody is moved. */
	BCCORE_API bool FindRoad(const UWorld* World, const FVector& Location, FTransform& Out);
}
