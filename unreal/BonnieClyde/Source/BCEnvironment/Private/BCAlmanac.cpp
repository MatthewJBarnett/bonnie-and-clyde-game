#include "BCAlmanac.h"

namespace
{
	double Sind(double Degrees) { return FMath::Sin(FMath::DegreesToRadians(Degrees)); }
	double Cosd(double Degrees) { return FMath::Cos(FMath::DegreesToRadians(Degrees)); }
	double Wrap360(double Degrees)
	{
		const double Rest = FMath::Fmod(Degrees, 360.0);
		return Rest < 0.0 ? Rest + 360.0 : Rest;
	}

	/** Hour angle and declination in degrees to north, east, up. */
	FVector ToLocal(double HourAngle, double Declination)
	{
		const double SinLat = Sind(BCAlmanac::Latitude);
		const double CosLat = Cosd(BCAlmanac::Latitude);
		const double SinDec = Sind(Declination);
		const double CosDec = Cosd(Declination);
		return FVector(SinDec * CosLat - CosDec * Cosd(HourAngle) * SinLat, -CosDec * Sind(HourAngle), SinDec * SinLat + CosDec * Cosd(HourAngle) * CosLat);
	}

	/** The air lifts everything near the horizon by about half a degree. */
	double Refraction(double Altitude)
	{
		if (Altitude < -2.0)
		{
			return 0.0;
		}
		const double Lift = 1.02 / FMath::Tan(FMath::DegreesToRadians(Altitude + 10.3 / (Altitude + 5.11))) / 60.0;
		return FMath::Max(0.0, Lift) * FMath::Clamp(Altitude + 2.0, 0.0, 1.0);
	}

	void Place(double HourAngle, double Declination, double Parallax, FVector& OutDirection, double& OutAltitude)
	{
		const FVector True = ToLocal(HourAngle, Declination);
		OutAltitude = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(True.Z, -1.0, 1.0)));
		OutAltitude -= Parallax * Cosd(OutAltitude);
		OutAltitude += Refraction(OutAltitude);
		const double Flat = FMath::Max(1.0e-9, FMath::Sqrt(True.X * True.X + True.Y * True.Y));
		const double Level = Cosd(OutAltitude);
		OutDirection = FVector(True.X / Flat * Level, True.Y / Flat * Level, Sind(OutAltitude));
	}

	/** Reads a table of (altitude, log10 lux). */
	template <int32 Count>
	double LogTable(const double (&Table)[Count][2], double Altitude)
	{
		if (Altitude <= Table[0][0])
		{
			return FMath::Pow(10.0, Table[0][1]);
		}
		for (int32 Index = 1; Index < Count; ++Index)
		{
			if (Altitude <= Table[Index][0])
			{
				const double Alpha = (Altitude - Table[Index - 1][0]) / (Table[Index][0] - Table[Index - 1][0]);
				return FMath::Pow(10.0, FMath::Lerp(Table[Index - 1][1], Table[Index][1], Alpha));
			}
		}
		return FMath::Pow(10.0, Table[Count - 1][1]);
	}
}

FBCSkyState BCAlmanac::Compute(const FDateTime& Local)
{
	FBCSkyState Out;
	// Days since noon on 1 January 2000, universal time.
	const double Days = (Local - FDateTime(2000, 1, 1, 12)).GetTotalDays() - UtcOffsetHours / 24.0;
	const double T = Days / 36525.0;
	const double Tilt = 23.439291 - 0.0130042 * T;

	// Sun: Meeus, Astronomical Algorithms, chapter 25, good to 0.01 degrees.
	const double Anomaly = 357.52911 + 35999.05029 * T;
	const double Centre = (1.914602 - 0.004817 * T) * Sind(Anomaly) + 0.019993 * Sind(2.0 * Anomaly) + 0.000289 * Sind(3.0 * Anomaly);
	const double SunLongitude = 280.46646 + 36000.76983 * T + Centre - 0.00569 - 0.00478 * Sind(125.04 - 1934.136 * T);
	const double Eccentricity = 0.016708634 - 0.000042037 * T;
	Out.SunDistance = 1.000001018 * (1.0 - Eccentricity * Eccentricity) / (1.0 + Eccentricity * Cosd(Anomaly + Centre));
	const double SunRight = Wrap360(FMath::RadiansToDegrees(FMath::Atan2(Cosd(Tilt) * Sind(SunLongitude), Cosd(SunLongitude))));
	const double SunDeclination = FMath::RadiansToDegrees(FMath::Asin(Sind(Tilt) * Sind(SunLongitude)));

	Out.SiderealTime = Wrap360(280.46061837 + 360.98564736629 * Days + Longitude);
	Place(Out.SiderealTime - SunRight, SunDeclination, 0.0, Out.Sun, Out.SunAltitude);

	// Rising and setting from the hour angle the sun has at noon by the clock.
	const double NoonDays = FMath::FloorToDouble((Local - FDateTime(2000, 1, 1)).GetTotalDays()) - UtcOffsetHours / 24.0;
	const double NoonAngle = FMath::Fmod(Wrap360(280.46061837 + 360.98564736629 * NoonDays + Longitude - SunRight) + 180.0, 360.0) - 180.0;
	const double Highest = 12.0 - NoonAngle / 15.0;
	const double CosHalfDay = (Sind(-0.833) - Sind(Latitude) * Sind(SunDeclination)) / (Cosd(Latitude) * Cosd(SunDeclination));
	const double HalfDay = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(CosHalfDay, -1.0, 1.0))) / 15.0;
	Out.Sunrise = Highest - HalfDay;
	Out.Sunset = Highest + HalfDay;

	// Moon: the low precision series of the Astronomical Almanac, good to 0.3 degrees.
	const double Longitude2 = 218.32 + 481267.881 * T + 6.29 * Sind(135.0 + 477198.87 * T) - 1.27 * Sind(259.3 - 413335.36 * T) + 0.66 * Sind(235.7 + 890534.22 * T)
		+ 0.21 * Sind(269.9 + 954397.74 * T) - 0.19 * Sind(357.5 + 35999.05 * T) - 0.11 * Sind(186.5 + 966404.03 * T);
	const double Latitude2 = 5.13 * Sind(93.3 + 483202.02 * T) + 0.28 * Sind(228.2 + 960400.89 * T) - 0.28 * Sind(318.3 + 6003.15 * T) - 0.17 * Sind(217.6 - 407332.21 * T);
	const double Parallax = 0.9508 + 0.0518 * Cosd(135.0 + 477198.87 * T) + 0.0095 * Cosd(259.3 - 413335.36 * T) + 0.0078 * Cosd(235.7 + 890534.22 * T) + 0.0028 * Cosd(269.9 + 954397.74 * T);
	const double X = Cosd(Latitude2) * Cosd(Longitude2);
	const double Y = Cosd(Tilt) * Cosd(Latitude2) * Sind(Longitude2) - Sind(Tilt) * Sind(Latitude2);
	const double Z = Sind(Tilt) * Cosd(Latitude2) * Sind(Longitude2) + Cosd(Tilt) * Sind(Latitude2);
	const double MoonRight = FMath::RadiansToDegrees(FMath::Atan2(Y, X));
	const double MoonDeclination = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Z, -1.0, 1.0)));
	Place(Out.SiderealTime - MoonRight, MoonDeclination, Parallax, Out.Moon, Out.MoonAltitude);

	const double Elongation = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Cosd(Latitude2) * Cosd(Longitude2 - SunLongitude), -1.0, 1.0)));
	Out.MoonPhaseAngle = 180.0 - Elongation;
	Out.MoonLit = 0.5 * (1.0 + Cosd(Out.MoonPhaseAngle));
	return Out;
}

FQuat BCAlmanac::StarRotation(double SiderealTimeDegrees)
{
	const FVector Origin = ToLocal(SiderealTimeDegrees, 0.0);
	const FVector SixHours = ToLocal(SiderealTimeDegrees - 90.0, 0.0);
	const FVector Pole = ToLocal(0.0, 90.0);
	// The sky is right handed and Unreal is left handed, hence the minus.
	return FQuat(FMatrix(Origin, -SixHours, Pole, FVector::ZeroVector)).GetNormalized();
}

double BCAlmanac::DaylightLux(double SunAltitude)
{
	// Clear sky, level ground: daylight from the IES curve, twilight from the Explanatory Supplement to the Astronomical Almanac.
	static const double Table[][2] = {{-18.0, -3.2}, {-15.0, -2.9}, {-12.0, -2.1}, {-9.0, -0.75}, {-6.0, 0.53}, {-4.0, 1.45}, {-2.0, 2.15}, {-0.8, 2.6}, {0.0, 2.85}, {2.0, 3.35}, {5.0, 3.82}, {10.0, 4.17}, {20.0, 4.54}, {30.0, 4.74}, {45.0, 4.91}, {60.0, 5.01}, {90.0, 5.08}};
	return LogTable(Table, SunAltitude);
}

double BCAlmanac::SkylightLux(double SunAltitude)
{
	static const double Table[][2] = {{-18.0, -3.2}, {-15.0, -2.9}, {-12.0, -2.1}, {-9.0, -0.75}, {-6.0, 0.53}, {-4.0, 1.45}, {-2.0, 2.15}, {-0.8, 2.59}, {0.0, 2.80}, {2.0, 3.20}, {5.0, 3.56}, {10.0, 3.78}, {20.0, 3.95}, {30.0, 4.03}, {45.0, 4.10}, {60.0, 4.13}, {90.0, 4.15}};
	return LogTable(Table, SunAltitude);
}

double BCAlmanac::MoonLux(double PhaseAngle)
{
	const double Angle = FMath::Abs(PhaseAngle);
	const double Magnitude = -12.73 + 0.026 * Angle + 4.0e-9 * FMath::Pow(Angle, 4.0);
	return FMath::Pow(10.0, (-14.18 - Magnitude) / 2.5);
}
