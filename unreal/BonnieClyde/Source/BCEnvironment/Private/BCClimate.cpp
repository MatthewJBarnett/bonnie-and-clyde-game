#include "BCClimate.h"

namespace
{
	constexpr int32 ZoneCount = 4;

	/** Averages of the 1930s for the four countries on the map, January first. Temperatures are the usual high of the day in Fahrenheit. */
	struct FZone
	{
		/** Metres, X north, Y east. */
		double X;
		double Y;
		double High[12];
		double Fog;
		double Hot;
		/** Coal smoke of its town, and how far it hangs in metres. */
		double Smoke;
		double SmokeReach;
	};
	const FZone Zones[ZoneCount] = {
		// Dallas: blackland prairie
		{-688.0, 138.0, {56, 60, 68, 76, 83, 92, 96, 97, 89, 79, 67, 57}, 1.0, 1.0, 1.0, 750.0},
		// Joplin: Ozark hills, smelters
		{1306.0, 1169.0, {42, 47, 57, 68, 76, 86, 91, 90, 82, 70, 55, 44}, 1.1, 0.75, 0.9, 420.0},
		// Gibsland: pine woods and bayou
		{-1444.0, 1581.0, {57, 61, 69, 77, 84, 90, 93, 93, 88, 79, 67, 59}, 1.7, 0.8, 0.15, 200.0},
		// Boise City: high plains
		{1031.0, -1581.0, {47, 52, 60, 69, 78, 88, 93, 90, 83, 71, 58, 48}, 0.5, 1.1, 0.1, 200.0},
	};
	/** Chances for one day, by month. */
	const double RainChance[12] = {.24, .25, .30, .30, .32, .24, .16, .17, .22, .25, .25, .26};
	const double StormChance[12] = {.05, .09, .28, .45, .50, .42, .28, .25, .24, .17, .12, .05};
	const double SnowChance[12] = {.30, .24, .09, 0, 0, 0, 0, 0, 0, 0, .08, .24};
	const double FogChance[12] = {.40, .36, .30, .22, .18, .10, .08, .12, .22, .34, .42, .42};
	const double HeatChance[12] = {0, 0, 0, 0, .08, .40, .68, .70, .30, .03, 0, 0};
	const double Cloudier[12] = {.13, .12, .10, .06, .05, -.02, -.07, -.07, -.03, 0, .08, .13};
	/** Fourteen black blizzards were counted in 1932 and thirty-eight in 1933. This is a little stormier than the record. */
	const double DustChance[3][12] = {
		{.03, .07, .20, .24, .18, .09, .05, .05, .05, .04, .03, .02},
		{.07, .14, .36, .40, .34, .15, .10, .10, .09, .07, .07, .05},
		{.09, .18, .42, .48, .44, .20, .14, .12, .10, .08, .08, .07}};

	uint32 Mix32(uint32 Value)
	{
		Value ^= Value >> 16;
		Value *= 0x7feb352dU;
		Value ^= Value >> 15;
		Value *= 0x846ca68bU;
		return Value ^ (Value >> 16);
	}
	uint32 ClimateHash(uint32 Seed, uint32 A, uint32 B, uint32 C)
	{
		return Mix32(Mix32(Mix32(Mix32(Seed + 0x9e3779b9U) ^ A) + 0x85ebca6bU * B) ^ (C * 0xc2b2ae35U + 0x27d4eb2fU));
	}

	/** Numbers for one day, always drawn in the same order. */
	struct FDraw
	{
		uint32 Seed;
		uint32 Day;
		uint32 Count = 0;
		double Next() { return ClimateHash(Seed, Day, ++Count, 17) / 4294967296.0; }
		double Range(double From, double To) { return From + (To - From) * Next(); }
		bool Chance(double Probability) { return Next() < Probability; }
	};

	double LineNoise(uint32 Seed, uint32 Row, double Position)
	{
		const double Cell = FMath::FloorToDouble(Position);
		const double Alpha = BCClimate::Smooth(0.0, 1.0, Position - Cell);
		const uint32 Index = static_cast<uint32>(static_cast<int32>(Cell));
		return FMath::Lerp(BCClimate::Dice(Seed, Index, Row, 5), BCClimate::Dice(Seed, Index + 1u, Row, 5), Alpha);
	}

	FBCAir MakeAir(double Cloud, double Rain, double Storm, double Dust, double Snow, double Mist, double Heat, double Haze, double Wind, double TemperatureF)
	{
		FBCAir Air;
		Air[EBCAir::Cloud] = Cloud;
		Air[EBCAir::Rain] = Rain;
		Air[EBCAir::Storm] = Storm;
		Air[EBCAir::Dust] = Dust;
		Air[EBCAir::Snowfall] = Snow;
		Air[EBCAir::Mist] = Mist;
		Air[EBCAir::Heat] = Heat;
		Air[EBCAir::Haze] = Haze;
		Air[EBCAir::Wind] = Wind;
		Air[EBCAir::Temperature] = TemperatureF / 1.8;
		return Air;
	}

	FDateTime DateOf(int32 Day)
	{
		// Written without FTimespan so that it stays a plain calculation: days since 1 March 1932.
		static const int32 Lengths[12] = {31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 31, 28};
		// Counted from 1 March 1928, because the story begins in 1930.
		int32 Left = FMath::Max(Day + 1461, 0);
		int32 Year = 1928;
		int32 Month = 3;
		while (true)
		{
			const bool bLeapFebruary = Month == 2 && Year % 4 == 0;
			const int32 Length = Lengths[(Month + 9) % 12] + (bLeapFebruary ? 1 : 0);
			if (Left < Length)
			{
				return FDateTime(Year, Month, Left + 1);
			}
			Left -= Length;
			if (++Month > 12)
			{
				Month = 1;
				++Year;
			}
		}
	}

	double PlainsAt(double X, double Y)
	{
		using BCClimate::Smooth;
		return Smooth(-600.0, -1700.0, Y) * Smooth(-1000.0, -350.0, X);
	}
}

const FBCAir& BCClimate::Preset(EBCWeather Kind)
{
	// cloud, rain, storm, dust, snow, mist, heat, haze per metre, wind m/s, temperature change F
	static const FBCAir Presets[] = {
		MakeAir(.26, 0, 0, 0, 0, 0, 0, .00010, 2.6, 0),
		MakeAir(.80, 0, .08, 0, 0, 0, 0, .00018, 4, -6),
		MakeAir(.96, .6, .4, 0, 0, .05, 0, .00030, 5.5, -12),
		MakeAir(1, 1, 1, 0, 0, .05, 0, .00040, 11, -16),
		MakeAir(.62, 0, 0, 0, 0, 1, 0, .00080, .8, -8),
		MakeAir(.55, 0, .25, 1, 0, 0, 0, .00200, 17, -14),
		MakeAir(.07, 0, 0, 0, 0, 0, 1, .00024, 1.8, 7),
		MakeAir(.95, 0, .12, 0, .75, .05, 0, .00025, 4, -14)};
	return Presets[FMath::Clamp(static_cast<int32>(Kind), 0, 7)];
}

double BCClimate::Dice(uint32 Seed, uint32 A, uint32 B, uint32 C)
{
	return ClimateHash(Seed, A, B, C) / 4294967296.0;
}

void BCClimate::AddFronts(uint32 Seed, int32 Day, TArray<FBCPlannedFront>& Out, int32 DateShift)
{
	if (Day < 0)
	{
		return;
	}
	const FDateTime Date = DateOf(Day + DateShift);
	const int32 Month = Date.GetMonth() - 1;
	FDraw Draw{Seed, static_cast<uint32>(Day)};
	int32 Count = 0;
	const auto Add = [&](EBCWeather Kind, double Hour, double X, double Y, double DirX, double DirY, double Speed, double HalfWidth, double Depth) -> FBCPlannedFront&
	{
		FBCPlannedFront& Front = Out.AddDefaulted_GetRef();
		Front.Id = Day * 16 + Count++ + 1;
		Front.Kind = Kind;
		Front.Start = Day * 24.0 + Hour;
		Front.X = X;
		Front.Y = Y;
		const double Length = FMath::Sqrt(DirX * DirX + DirY * DirY);
		Front.DirX = DirX / Length;
		Front.DirY = DirY / Length;
		Front.Speed = Speed;
		Front.HalfWidth = HalfWidth;
		Front.Depth = Depth;
		Front.End = Front.Start + (7400.0 + Depth) / Speed;
		return Front;
	};

	if (Day == 0)
	{
		// The first day stays fair until dusk, when rain comes over West Dallas.
		Add(EBCWeather::Rain, 15.2, -1500.0, -3100.0, 0.05, 1.0, 640.0, 1900.0, 1900.0);
		return;
	}

	// Black blizzards ride on dry cold fronts out of the north, over the high plains.
	const int32 Year = FMath::Clamp(Date.GetYear() - 1932, 0, 2);
	if (Draw.Chance(DustChance[Year][Month]))
	{
		const double Hour = Draw.Range(9.5, 14.5);
		const double Y = Draw.Range(-2500.0, -1300.0);
		const double Lean = Draw.Range(-0.1, 0.35);
		const double Speed = Draw.Range(780.0, 960.0);
		const double HalfWidth = Draw.Range(1300.0, 2000.0);
		Add(EBCWeather::DustStorm, Hour, 3200.0, Y, -1.0, Lean, Speed, HalfWidth, Draw.Range(1700.0, 2800.0));
	}
	// Thunderstorms come out of the west in lines, in the afternoon.
	if (Draw.Chance(StormChance[Month]))
	{
		const int32 Lines = 1 + FMath::Min(2, FMath::FloorToInt32(Draw.Next() * 3.0));
		for (int32 Line = 0; Line < Lines; ++Line)
		{
			const double Hour = Draw.Range(9.0, 17.0) + Line * 2.6;
			const double X = Draw.Range(-2300.0, 2500.0);
			const double Lean = Draw.Range(-0.35, 0.35);
			const double Speed = Draw.Range(680.0, 840.0);
			const double HalfWidth = Draw.Range(900.0, 1700.0);
			FBCPlannedFront& Front = Add(EBCWeather::Storm, Hour, X, -3200.0, Lean, 1.0, Speed, HalfWidth, Draw.Range(1200.0, 2100.0));
			const bool bTornado = Draw.Chance(0.38);
			const double From = Draw.Range(1.2, 4.5);
			const double Lasts = Draw.Range(1.1, 2.0);
			const double Side = Draw.Chance(0.8) ? 1.0 : -1.0;
			if (bTornado && Month >= 2 && Month <= 6)
			{
				Front.TornadoFrom = From;
				Front.TornadoLasts = Lasts;
				Front.TornadoSide = Side;
			}
		}
	}
	else if (Draw.Chance(RainChance[Month] * 1.5))
	{
		const double Hour = Draw.Range(0.0, 20.0);
		const double X = Draw.Range(-2400.0, 2400.0);
		const double Lean = Draw.Range(-0.3, 0.3);
		const double Speed = Draw.Range(520.0, 680.0);
		const double HalfWidth = Draw.Range(2000.0, 3400.0);
		Add(EBCWeather::Rain, Hour, X, -3300.0, Lean, 1.0, Speed, HalfWidth, Draw.Range(2800.0, 4800.0));
	}
	if (Draw.Chance(SnowChance[Month]))
	{
		const double Hour = Draw.Range(0.0, 18.0);
		const double Y = Draw.Range(-1200.0, 1200.0);
		const double Lean = Draw.Range(-0.25, 0.25);
		const double Speed = Draw.Range(480.0, 620.0);
		const double Depth = Draw.Range(2600.0, 4200.0);
		const double South = Draw.Range(-1700.0, 900.0);
		Add(EBCWeather::Snow, Hour, 3300.0, Y, -1.0, Lean, Speed, 3300.0, Depth).SouthLimit = (Month <= 1 || Month == 11) ? South : 1000.0;
	}
}

bool BCClimate::Locate(const FBCPlannedFront& Front, double Hours, double TimeScale, FBCFrontNow& Out)
{
	if (Hours < Front.Start || Hours > Front.End)
	{
		return false;
	}
	const double Age = Hours - Front.Start;
	const double Travel = Age * Front.Speed;
	Out.Id = Front.Id;
	Out.Kind = Front.Kind;
	Out.X = Front.X + Front.DirX * Travel;
	Out.Y = Front.Y + Front.DirY * Travel;
	Out.DirX = Front.DirX;
	Out.DirY = Front.DirY;
	Out.HalfWidth = Front.HalfWidth;
	Out.Depth = Front.Depth;
	Out.Speed = Front.Speed * TimeScale / 3600.0;
	Out.Power = Smooth(0.0, 0.35, Age) * Smooth(Front.End, Front.End - 0.5, Hours);
	if (Front.Kind == EBCWeather::DustStorm)
	{
		// The soil gives out over the black prairie.
		Out.Power *= Smooth(-1400.0, -200.0, Out.X);
	}
	Out.Power *= Smooth(Front.SouthLimit - 500.0, Front.SouthLimit + 200.0, Out.X);

	Out.bTornado = false;
	if (Front.TornadoLasts > 0.0)
	{
		const double Alpha = (Age - Front.TornadoFrom) / Front.TornadoLasts;
		Out.TornadoPower = Smooth(0.0, 0.12, Alpha) * Smooth(1.0, 0.86, Alpha);
		if (Out.TornadoPower > 0.01)
		{
			// Under the rear flank, on the side of the warm air.
			const double Side = Front.TornadoSide * Front.HalfWidth * 0.92;
			Out.bTornado = true;
			Out.TornadoX = Out.X - Front.DirX * Front.Depth * 0.12 - Front.DirY * Side;
			Out.TornadoY = Out.Y - Front.DirY * Front.Depth * 0.12 + Front.DirX * Side;
		}
	}
	return Out.Power > 0.0;
}

double FBCFrontNow::Strength(double AtX, double AtY) const
{
	// Metres: where it starts ahead of the edge, where it is full, how long it thins out at the back.
	double From = -260.0;
	double Full = 420.0;
	double Tail = 700.0;
	switch (Kind)
	{
	case EBCWeather::DustStorm: From = -75.0; Full = 15.0; Tail = 500.0; break;
	case EBCWeather::Storm: From = -160.0; Full = 220.0; Tail = 500.0; break;
	case EBCWeather::Snow: From = -300.0; Full = 500.0; Tail = 800.0; break;
	default: break;
	}
	const double Distance = Behind(AtX, AtY);
	const double Side = FMath::Abs(Aside(AtX, AtY));
	return Power * BCClimate::Smooth(From, Full, Distance) * BCClimate::Smooth(Depth, Depth - Tail, Distance) * BCClimate::Smooth(HalfWidth, HalfWidth - 320.0, Side);
}

void BCClimate::Sample(uint32 Seed, double Hours, double X, double Y, const TArray<FBCFrontNow>& Fronts, const FBCForcedNow& Forced, FBCWeatherResult& Out, int32 DateShift)
{
	const int32 Day = FMath::FloorToInt32(Hours / 24.0);
	const double Hour = Hours - Day * 24.0;
	const int32 Month = DateOf(Day + DateShift).GetMonth() - 1;
	const double Plains = PlainsAt(X, Y);
	Out.Plains = Plains;

	// ---- the sky between fronts, blended between the four countries
	double Weights[ZoneCount];
	double Total = 0.0;
	for (int32 Index = 0; Index < ZoneCount; ++Index)
	{
		const double Distance2 = FMath::Square(X - Zones[Index].X) + FMath::Square(Y - Zones[Index].Y) + 40000.0;
		Weights[Index] = 1.0 / (Distance2 * Distance2);
		Total += Weights[Index];
	}
	double Cover = 0.0;
	double Fog = 0.0;
	double Heat = 0.0;
	double High = 0.0;
	double Smoke = 0.0;
	for (int32 Index = 0; Index < ZoneCount; ++Index)
	{
		const FZone& Zone = Zones[Index];
		const uint32 Row = static_cast<uint32>(Index);
		const double Weight = Weights[Index] / Total;
		double Here = LineNoise(Seed, 10 + Row, Hours / 11.0 + Index * 0.31) * 0.62 + LineNoise(Seed, 20 + Row, Hours / 3.7) * 0.38 + Cloudier[Month];
		if (Day == 0)
		{
			Here = FMath::Min(Here, 0.46);
		}
		Cover += Here * Weight;
		const double FogP = FogChance[Month] * Zone.Fog;
		const double FogRoll = Day == 0 ? 1.0 : Dice(Seed, static_cast<uint32>(Day), Row, 101);
		if (FogRoll < FogP)
		{
			Fog += Weight * Smooth(3.0, 5.2, Hour) * Smooth(9.6, 7.4, Hour) * (1.0 - 0.25 * FogRoll / FogP);
		}
		if (Dice(Seed, static_cast<uint32>(Day), Row, 102) < HeatChance[Month] * Zone.Hot)
		{
			Heat += Weight * Smooth(10.8, 13.0, Hour) * Smooth(19.0, 17.0, Hour);
		}
		High += Weight * Zone.High[Month];
		Smoke = FMath::Max(Smoke, Zone.Smoke * Smooth(Zone.SmokeReach * 1.5, Zone.SmokeReach * 0.4, FMath::Sqrt(FMath::Square(X - Zone.X) + FMath::Square(Y - Zone.Y))));
	}
	const double Cloudy = Smooth(0.55, 0.74, Cover);
	Heat *= 1.0 - Cloudy;

	FBCAir& Air = Out.Air;
	Air = Preset(EBCWeather::Clear);
	Air.Mix(Preset(EBCWeather::Cloudy), Cloudy);
	Air[EBCAir::Cloud] = FMath::Lerp(0.10 + 0.42 * Smooth(0.2, 0.55, Cover), Air[EBCAir::Cloud], Cloudy);
	Air.Mix(Preset(EBCWeather::Heat), Heat);
	Air.Mix(Preset(EBCWeather::Fog), Fog);
	// Thin mist around sunrise nearly every day, thickest by the bayou.
	const double Damp = 1.0 + 0.6 * Weights[2] / Total;
	Air[EBCAir::Mist] = FMath::Max(Air[EBCAir::Mist], 0.05 * Damp * Smooth(4.4, 5.8, Hour) * Smooth(8.6, 6.8, Hour) * (1.0 - Heat));
	Air[EBCAir::Haze] += 0.00006 * Weights[2] / Total;
	// Stoves are lit in the morning and at supper; cold still air keeps the smoke down.
	const double Stoves = 0.35 + 0.65 * FMath::Max(Smooth(5.0, 6.5, Hour) * Smooth(10.0, 8.0, Hour), Smooth(16.5, 18.5, Hour) * Smooth(23.0, 20.5, Hour));
	Air[EBCAir::Smoke] = Smoke * Stoves * (High < 60.0 ? 1.0 : High < 75.0 ? 0.7 : 0.45);
	if (Plains > 0.0)
	{
		const double Blowing = Smooth(0.5, 0.85, LineNoise(Seed, 40, Hours / 5.0)) * Smooth(7.0, 12.0, Hour) * Smooth(21.0, 17.0, Hour) * Plains;
		Air[EBCAir::Dust] = FMath::Max(Air[EBCAir::Dust], 0.24 * Blowing + 0.02 * Plains);
		Air[EBCAir::Wind] += Blowing * 5.0;
	}
	// Warmest at half past three, coldest before dawn.
	Air[EBCAir::Temperature] += (High - 11.0 + 11.0 * FMath::Cos((Hour - 15.5) * 0.2618) - 32.0) / 1.8;

	double WindAngle = LineNoise(Seed, 50, Hours / 9.0) * UE_DOUBLE_TWO_PI * 1.6;
	double WindX = FMath::Cos(WindAngle);
	double WindY = FMath::Sin(WindAngle);

	// ---- a mission has the last word over the season
	if (Forced.bActive)
	{
		const double Warmth = Air[EBCAir::Temperature];
		FBCAir Wanted = Preset(Forced.bEverywhere ? Forced.Kind : EBCWeather::Clear);
		Wanted[EBCAir::Temperature] += Warmth;
		Wanted[EBCAir::Smoke] = Air[EBCAir::Smoke];
		Air.Mix(Wanted, Forced.Weight);
	}

	// ---- fronts
	double Best = 0.0;
	EBCWeather BestKind = EBCWeather::Clear;
	for (const FBCFrontNow& Front : Fronts)
	{
		if (Front.Power <= 0.0)
		{
			continue;
		}
		const double Inside = Front.Strength(X, Y);
		const double Behind = Front.Behind(X, Y);
		const double Side = Smooth(Front.HalfWidth + 900.0, Front.HalfWidth - 100.0, FMath::Abs(Front.Aside(X, Y))) * Front.Power;
		if (Front.Kind == EBCWeather::DustStorm)
		{
			// The famous stillness before the wall.
			const double Calm = Smooth(-900.0, -250.0, Behind) * Side * (Behind < 0.0 ? 1.0 - Inside : 0.0);
			Air[EBCAir::Wind] = FMath::Lerp(Air[EBCAir::Wind], 0.6, Calm);
		}
		else if (Behind < Front.Depth + 500.0)
		{
			// The deck of cloud reaches far ahead of the rain.
			const double Lead = Smooth(-3200.0, -900.0, Behind) * Smooth(Front.Depth + 500.0, Front.Depth, Behind) * Side;
			Air[EBCAir::Cloud] = FMath::Max(Air[EBCAir::Cloud], FMath::Lerp(Air[EBCAir::Cloud], 0.97, Lead));
			Air[EBCAir::Storm] = FMath::Max(Air[EBCAir::Storm], (Front.Kind == EBCWeather::Storm ? 0.5 : 0.15) * Lead);
			Air[EBCAir::Heat] *= 1.0 - Lead;
			Air[EBCAir::Wind] += (Front.Kind == EBCWeather::Storm ? 5.0 : 1.5) * Lead * (1.0 - Inside);
		}
		if (Inside > 0.0)
		{
			FBCAir Wanted = Preset(Front.Kind);
			Wanted[EBCAir::Temperature] += Air[EBCAir::Temperature];
			Wanted[EBCAir::Smoke] = Air[EBCAir::Smoke] * 0.3;
			Air.Mix(Wanted, Inside);
			WindX = FMath::Lerp(WindX, Front.DirX, FMath::Min(1.0, Inside * 1.6));
			WindY = FMath::Lerp(WindY, Front.DirY, FMath::Min(1.0, Inside * 1.6));
			if (Inside > Best)
			{
				Best = Inside;
				BestKind = Front.Kind;
			}
		}
	}
	const double WindLength = FMath::Max(0.001, FMath::Sqrt(WindX * WindX + WindY * WindY));
	Out.WindX = WindX / WindLength;
	Out.WindY = WindY / WindLength;

	if (Best > 0.4)
	{
		Out.Kind = BestKind;
	}
	else if (Forced.bActive && Forced.bEverywhere && Forced.Weight > 0.5)
	{
		Out.Kind = Forced.Kind;
	}
	else
	{
		Out.Kind = Air[EBCAir::Mist] > 0.5 ? EBCWeather::Fog : Air[EBCAir::Heat] > 0.5 ? EBCWeather::Heat : Air[EBCAir::Cloud] > 0.66 ? EBCWeather::Cloudy : EBCWeather::Clear;
	}
}

double BCClimate::Extinction(const FBCAir& Air)
{
	// Visual range is 3.9 divided by this: rain 1.8 km, heavy snow 600 m, fog 180 m, the heart of a black blizzard 27 m.
	const double Dust = Air[EBCAir::Dust];
	return Air[EBCAir::Haze] + 0.0021 * Air[EBCAir::Rain] + 0.0085 * Air[EBCAir::Snowfall] + 0.021 * Air[EBCAir::Mist] * Air[EBCAir::Mist] + 0.14 * Dust * Dust * Dust + 0.0035 * Dust + 0.0011 * Air[EBCAir::Smoke];
}

double BCClimate::LightThrough(const FBCAir& Air)
{
	// Kasten and Czeplak for cloud; thunderheads and soil are far darker than ordinary overcast.
	const double Cloud = 1.0 - 0.72 * FMath::Pow(FMath::Clamp(Air[EBCAir::Cloud], 0.0, 1.0), 3.4);
	const double Storm = FMath::Lerp(1.0, 0.16, Air[EBCAir::Storm] * Air[EBCAir::Cloud] * Air[EBCAir::Cloud]);
	const double Dust = FMath::Exp(-5.2 * Air[EBCAir::Dust] * Air[EBCAir::Dust]);
	return Cloud * Storm * Dust;
}

void BCClimate::StepGround(double& Wet, double& Snow, double& Dust, const FBCAir& Air, bool bSunUp, double Minutes)
{
	const double Rain = Air[EBCAir::Rain];
	const double Falling = Air[EBCAir::Snowfall];
	const double Celsius = Air[EBCAir::Temperature];
	if (Rain > 0.05)
	{
		// Soaked in about half an hour of steady rain, never wetter than the rain can keep it.
		const double Limit = FMath::Max(Wet, 0.55 + 0.45 * Rain);
		Wet = FMath::Min(Limit, Wet + Rain * Minutes / 28.0);
	}
	else
	{
		const double Warm = FMath::Clamp(Celsius / 33.0, 0.0, 1.0);
		const double Windy = FMath::Clamp(Air[EBCAir::Wind] / 15.0, 0.0, 1.0);
		Wet -= Minutes * (0.35 + Warm + Air[EBCAir::Heat] + (bSunUp ? 0.4 : 0.0) + 0.4 * Windy) / 200.0;
	}
	const double Before = Snow;
	if (Falling > 0.05)
	{
		Snow += Falling * Minutes / 70.0;
	}
	else
	{
		Snow -= Minutes * Smooth(-2.0, 13.0, Celsius) * (bSunUp ? 1.0 : 0.5) / 110.0;
	}
	Snow -= Rain * Minutes / 60.0;
	Snow = FMath::Clamp(Snow, 0.0, 1.0);
	if (Snow < Before)
	{
		Wet = FMath::Max(Wet, FMath::Min(0.6, Wet + (Before - Snow) * 0.8));
	}
	// Soil settles during a storm; rain washes it off and wind and traffic take a day over the rest.
	Dust += Air[EBCAir::Dust] * Air[EBCAir::Dust] * Minutes / 40.0 - Rain * Minutes / 25.0 - Minutes / 1800.0;
	Dust = FMath::Clamp(Dust, 0.0, 1.0);
	Wet = FMath::Clamp(Wet, 0.0, 1.0);
}
