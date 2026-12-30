#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UObject;
class UStaticMesh;

/** Meshes that are only points for a material to place: made at start, never saved. */
namespace BCWeatherMeshes
{
	/**
	 * Quads scattered in a cube of 20 m. The material puts them where they belong.
	 * UV0: corner 0 to 1. UV1: place in the cube x, y, 0 to 1. UV2: place z, and a random number.
	 */
	UStaticMesh* BuildDrops(UObject* Outer, UMaterialInterface* Material, int32 Count);
	constexpr float DropsCube = 2000.f;

	/**
	 * One quad for each star on a sphere of StarRadius: X towards right ascension 0, Z the pole of 1933, right ascension towards -Y.
	 * UV0: corner. UV1: log10 of its lux divided by 10 plus 1, then red. UV2: green and blue. The colour has a luminance of 1.
	 */
	UStaticMesh* BuildStars(UObject* Outer, UMaterialInterface* Material);
	/** cm. Inside the sky dome, outside everything else. */
	constexpr double StarRadius = 40000000.0;
	/** Half the width of a quad, as an angle in radians. */
	constexpr double StarHalfAngle = 0.0022;
}
