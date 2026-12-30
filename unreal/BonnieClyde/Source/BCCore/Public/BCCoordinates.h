#pragma once

#include "CoreMinimal.h"

/** Data files use metres, +x east, +z south. Unreal uses centimetres, X north, Y east, Z up. */
namespace BCCoordinates
{
	inline FVector FromData(double DataX, double DataZ, double HeightMetres = 0.0)
	{
		return FVector(-DataZ * 100.0, DataX * 100.0, HeightMetres * 100.0);
	}

	/** Data rotation is in radians: 0 faces south (+z), positive turns towards east. Models face +X in Unreal. */
	inline double YawFromData(double Radians)
	{
		return FRotator::NormalizeAxis(180.0 - FMath::RadiansToDegrees(Radians));
	}
}
