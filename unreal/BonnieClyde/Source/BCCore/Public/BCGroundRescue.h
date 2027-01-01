#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

/** Where somebody or something last stood on solid ground. The place given back is at least a second old, so that it is not the edge of the hole. */
struct BCCORE_API FBCGoodGround
{
	/** In every frame, so that the log can name a long one. */
	void Watch(float DeltaSeconds) { Slowest = FMath::Max(Slowest, DeltaSeconds); }
	/** It stands well here, now. */
	void Note(const FTransform& Here, double Time);

	FTransform Place;
	FTransform Newest;
	double NewestAt = -100.0;
	double LastRescue = -100.0;
	float Slowest = 0.f;
	bool bKnown = false;
};

/**
 * Measures the ground for people and cars, and puts back whoever falls all the same. Whether somebody may move at all is decided in BCWholeWorld.h.
 * docs/unreal/performance.md, section 22. The switch is bc.Ground.Wait. Needs the map data of BCWorldGen.
 */
namespace BCGroundRescue
{
	/** The pieces of the map at this very place are there, on this computer. Always true on a map without pieces. */
	BCCORE_API bool IsLoaded(const UWorld* World, const FVector& Location);
	/** The same for everything that is loaded for somebody who stands there, as far as each grid of the map reaches. */
	BCCORE_API bool IsLoadedAround(const UWorld* World, const FVector& Location);
	/** Something solid between these heights over and under the place, of the kind that cars and people stand on. */
	BCCORE_API bool IsSolid(const UWorld* World, const FVector& Location, double Above, double Below, const AActor* Without, FVector* OutFloor = nullptr);
	/** The first place on the road ahead, at most 200 m, whose piece of road or bridge is not there yet. bOnlyHoles: the bare land under a missing road will do. */
	BCCORE_API bool FindGap(const UWorld* World, const FVector& Location, const FVector& Direction, const AActor* Without, bool bOnlyHoles, FVector& OutGap);
	/** More than Deep centimetres below the land, and in no cellar and no tunnel. */
	BCCORE_API bool IsLost(const UWorld* World, const FVector& Location, double Deep = 200.0);
	/** The feet are 70 cm or more under the land and nothing carries them: the ground right above them. A cellar, a tunnel and a map without data answer no. Cheap enough for every frame. */
	BCCORE_API bool FindLandAbove(const UWorld* World, const FVector& Feet, const AActor* Without, FVector& OutFloor);
	/**
	 * Whether somebody may be put here: a trace has hit a floor under the place, and that floor is no net under the town. InOut is moved to the ground at the same spot of the map
	 * when only the height was wrong. Also true where the piece of the map is still coming, for there they are held until it is, and in the water. Half: of the body, cm.
	 */
	BCCORE_API bool HasFooting(const UWorld* World, FVector& InOut, double Half, const AActor* Without);
	/** A solid place on the nearest road, facing along it. False when there is none: then nobody is moved. */
	BCCORE_API bool FindRoad(const UWorld* World, const FVector& Location, FTransform& Out);
	/** Where to put somebody who fell: the last good ground, or the road when that is too far, gone, or was used a moment ago. OutWhere is for the log. */
	BCCORE_API bool FindPlace(const UWorld* World, const FVector& From, FBCGoodGround& Good, double Reach, bool bCar, FTransform& Out, const TCHAR*& OutWhere);
	/** One line in the log: who, where and why. */
	BCCORE_API void Report(const UWorld* World, const FString& Who, const FVector& From, const FVector& To, const TCHAR* Where, const FBCGoodGround& Good);
}
