#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCEnvironmentInterface.h"

/** What the air is doing. Everything here can be mixed. */
enum class EBCAir : uint8
{
	/** 0 to 1 */
	Cloud, Rain, Storm, Dust, Snowfall, Mist, Heat, Smoke,
	/** Extinction per metre from haze alone. */
	Haze,
	/** m/s */
	Wind,
	/** Celsius: in a preset a change, in a result the temperature. */
	Temperature,
	Count
};

struct FBCAir
{
	static constexpr int32 Num = static_cast<int32>(EBCAir::Count);
	double Values[Num] = {};

	double& operator[](EBCAir Index) { return Values[static_cast<int32>(Index)]; }
	double operator[](EBCAir Index) const { return Values[static_cast<int32>(Index)]; }
	void Mix(const FBCAir& Other, double Alpha)
	{
		for (int32 Index = 0; Index < Num; ++Index)
		{
			Values[Index] += (Other.Values[Index] - Values[Index]) * Alpha;
		}
	}
};

/** A front of the plan. Metres, X north, Y east, hours since 1 March 1932. */
struct FBCPlannedFront
{
	int32 Id = 0;
	EBCWeather Kind = EBCWeather::Rain;
	double Start = 0.0;
	double End = 0.0;
	/** Middle of the leading edge at Start. */
	double X = 0.0;
	double Y = 0.0;
	double DirX = 0.0;
	double DirY = 1.0;
	/** Metres per game hour. */
	double Speed = 700.0;
	double HalfWidth = 1500.0;
	double Depth = 2000.0;
	/** Snow does not come further south than this X. */
	double SouthLimit = -100000.0;
	/** Hours after Start; 0 long means no tornado. */
	double TornadoFrom = 0.0;
	double TornadoLasts = 0.0;
	double TornadoSide = 1.0;
};

/** A front as it stands at one moment, planned or set by a mission. Metres. */
struct FBCFrontNow
{
	int32 Id = 0;
	EBCWeather Kind = EBCWeather::Rain;
	double X = 0.0;
	double Y = 0.0;
	double DirX = 0.0;
	double DirY = 1.0;
	double HalfWidth = 1500.0;
	double Depth = 2000.0;
	/** m/s of real time. */
	double Speed = 12.0;
	/** 0 to 1: grows after its birth, dies at the edge of its country. */
	double Power = 1.0;
	bool bTornado = false;
	double TornadoX = 0.0;
	double TornadoY = 0.0;
	double TornadoPower = 0.0;

	/** Metres behind the leading edge; negative ahead of it. */
	double Behind(double AtX, double AtY) const { return (X - AtX) * DirX + (Y - AtY) * DirY; }
	/** Metres to the side of its middle line. */
	double Aside(double AtX, double AtY) const { return (AtX - X) * -DirY + (AtY - Y) * DirX; }
	/** 0 outside to 1 inside, with soft edges. */
	double Strength(double AtX, double AtY) const;
};

/** Weather set by a mission, at one moment. */
struct FBCForcedNow
{
	bool bActive = false;
	EBCWeather Kind = EBCWeather::Clear;
	/** How far the season's own weather is pushed aside. */
	double Weight = 0.0;
	/** The kind itself is everywhere, without a front. */
	bool bEverywhere = true;
};

struct FBCWeatherResult
{
	FBCAir Air;
	EBCWeather Kind = EBCWeather::Clear;
	double WindX = 0.0;
	double WindY = 1.0;
	/** 0 to 1: on the high plains. */
	double Plains = 0.0;
};

/**
 * The season's weather as a pure function of a seed, the game clock and a place. Every machine works out the same fronts, a late joiner
 * needs only the seed, and jumping in time lands further along the same plan.
 */
namespace BCClimate
{
	inline double Smooth(double From, double To, double Value)
	{
		const double Alpha = FMath::Clamp((Value - From) / (To - From), 0.0, 1.0);
		return Alpha * Alpha * (3.0 - 2.0 * Alpha);
	}

	BCENVIRONMENT_API const FBCAir& Preset(EBCWeather Kind);
	/** Day and Hours are lived. DateShift: days by which the calendar differs from them, for the season; it waits for the story and begins in 1930. */
	/** The fronts born on one day. Append those of the day before as well: they may still be crossing. */
	BCENVIRONMENT_API void AddFronts(uint32 Seed, int32 Day, TArray<FBCPlannedFront>& Out, int32 DateShift = 0);
	/** Weight 0 to 1 scales its power. TimeScale: game seconds per second. False when it is not there. */
	BCENVIRONMENT_API bool Locate(const FBCPlannedFront& Front, double Hours, double TimeScale, FBCFrontNow& Out);
	BCENVIRONMENT_API void Sample(uint32 Seed, double Hours, double X, double Y, const TArray<FBCFrontNow>& Fronts, const FBCForcedNow& Forced, FBCWeatherResult& Out, int32 DateShift = 0);
	/** A number from 0 to 1 that depends only on its arguments. */
	BCENVIRONMENT_API double Dice(uint32 Seed, uint32 A, uint32 B = 0, uint32 C = 0);
	/** Total light taken away per metre by haze and everything in the air. */
	BCENVIRONMENT_API double Extinction(const FBCAir& Air);
	/** How much of the clear sky's light still reaches the ground. */
	BCENVIRONMENT_API double LightThrough(const FBCAir& Air);

	/** Ground: Wet, Snow and Dust are 0 to 1, Minutes are game minutes. */
	BCENVIRONMENT_API void StepGround(double& Wet, double& Snow, double& Dust, const FBCAir& Air, bool bSunUp, double Minutes);
}
