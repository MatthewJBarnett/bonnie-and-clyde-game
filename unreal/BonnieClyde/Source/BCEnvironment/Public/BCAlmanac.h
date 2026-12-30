#pragma once

#include "CoreMinimal.h"

/** Where sun, moon and stars stand over Dallas. Directions point towards the thing: X north, Y east, Z up. */
struct FBCSkyState
{
	FVector Sun = FVector::UpVector;
	FVector Moon = FVector::DownVector;
	/** Degrees above the horizon, refraction included. */
	double SunAltitude = 90.0;
	double MoonAltitude = -90.0;
	/** Angle at the moon between sun and earth: 0 full, 180 new. */
	double MoonPhaseAngle = 180.0;
	/** Lit share of the disc. */
	double MoonLit = 0.0;
	/** Astronomical units. */
	double SunDistance = 1.0;
	/** Hours: rises, sets, stands highest. */
	double Sunrise = 6.5;
	double Sunset = 18.5;
	/** Degrees: the right ascension that is due south now. */
	double SiderealTime = 0.0;
};

/** Pure functions, no state. Checked against the PyEphem library: assets-src/environment/check_almanac.py. */
namespace BCAlmanac
{
	constexpr double Latitude = 32.78;
	constexpr double Longitude = -96.80;
	/** Central Standard Time. Texas kept no summer time between 1920 and 1942. */
	constexpr double UtcOffsetHours = -6.0;

	/** Local civil date and time, as from ABCGameState::GetDate. */
	BCENVIRONMENT_API FBCSkyState Compute(const FDateTime& Local);

	/** Turns the star field: its X axis is right ascension 0, its Z axis the pole, and right ascension runs towards -Y. */
	BCENVIRONMENT_API FQuat StarRotation(double SiderealTimeDegrees);

	/** Sunlight on level ground under a clear sky, sun and sky together, in lux. Down to starlight. */
	BCENVIRONMENT_API double DaylightLux(double SunAltitude);
	/** Light of the sky alone. */
	BCENVIRONMENT_API double SkylightLux(double SunAltitude);
	/** Outside the atmosphere, facing it. Full moon 0.27 lux, half moon a twelfth of that. */
	BCENVIRONMENT_API double MoonLux(double PhaseAngle);
}
