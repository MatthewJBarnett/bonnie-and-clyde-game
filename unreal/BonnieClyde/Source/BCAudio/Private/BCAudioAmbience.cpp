#include "BCAudioParts.h"

#include "BCDataSubsystem.h"
#include "Engine/World.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCWorldGenInterface.h"

namespace
{
	/** Noise of a place as heard from the street, and when. Hours may run past midnight. */
	struct FPlaceNoise
	{
		const TCHAR* Type;
		const TCHAR* Sound;
		float Volume;
		const TCHAR* Shape;
		float Opens;
		float Closes;
		/** Music from inside. */
		const TCHAR* Band;
		float BandFrom;
		float BandTo;
	};
	const FPlaceNoise PlaceNoises[] = {
		{ TEXT("oilfield"), TEXT("amb_oilfield"), 1.6f, TEXT("large"), 0.f, 24.f, nullptr, 0.f, 0.f },
		{ TEXT("mine"), TEXT("amb_mill"), 1.2f, TEXT("medium"), 6.f, 20.f, nullptr, 0.f, 0.f },
		{ TEXT("quarry"), TEXT("amb_forge"), 1.f, TEXT("large"), 7.f, 18.f, nullptr, 0.f, 0.f },
		{ TEXT("mill"), TEXT("amb_mill"), 1.3f, TEXT("large"), 6.f, 19.f, nullptr, 0.f, 0.f },
		{ TEXT("grain"), TEXT("amb_mill"), 0.8f, TEXT("medium"), 7.f, 18.f, nullptr, 0.f, 0.f },
		{ TEXT("garage"), TEXT("amb_forge"), 0.5f, TEXT("small"), 7.f, 18.f, nullptr, 0.f, 0.f },
		{ TEXT("train_station"), TEXT("amb_rail"), 1.2f, TEXT("large"), 0.f, 24.f, nullptr, 0.f, 0.f },
		{ TEXT("market"), TEXT("amb_market"), 1.2f, TEXT("medium"), 5.f, 15.f, nullptr, 0.f, 0.f },
		{ TEXT("racetrack"), TEXT("amb_crowd"), 1.2f, TEXT("large"), 11.f, 19.f, nullptr, 0.f, 0.f },
		{ TEXT("speakeasy"), TEXT("amb_saloon"), 1.f, TEXT("small"), 17.f, 27.f, TEXT("mus_speakeasy"), 18.f, 27.f },
		{ TEXT("dancehall"), TEXT("amb_dance"), 1.1f, TEXT("medium"), 19.f, 25.f, TEXT("mus_speakeasy"), 19.f, 25.f },
		{ TEXT("theatre"), TEXT("film_projector"), 0.4f, TEXT("tiny"), 13.f, 23.f, TEXT("mus_newsreel"), 13.f, 23.f },
		{ TEXT("cafe"), TEXT("amb_cafe"), 0.8f, TEXT("tiny"), 6.f, 21.f, nullptr, 0.f, 0.f },
		{ TEXT("newspaper"), TEXT("amb_office"), 0.7f, TEXT("tiny"), 8.f, 20.f, nullptr, 0.f, 0.f },
		{ TEXT("docks"), TEXT("amb_river"), 1.2f, TEXT("medium"), 0.f, 24.f, nullptr, 0.f, 0.f },
		{ TEXT("camp"), TEXT("amb_crowd"), 0.5f, TEXT("small"), 6.f, 22.f, nullptr, 0.f, 0.f },
		{ TEXT("still"), TEXT("amb_fire"), 0.6f, TEXT("tiny"), 0.f, 24.f, nullptr, 0.f, 0.f },
		{ TEXT("church"), TEXT("amb_church"), 0.3f, TEXT("tiny"), 0.f, 24.f, TEXT("mus_church"), 9.f, 12.f },
	};

	bool IsWithin(float Hour, float From, float To)
	{
		return (Hour >= From && Hour < To) || (To > 24.f && Hour < To - 24.f);
	}

	/** 0 outside From to To, 1 inside, with an hour's slope at each end. */
	float Between(float Hour, float From, float To, float Slope = 1.f)
	{
		const auto Side = [&](float H) { return FMath::Clamp(FMath::Min((H - From) / Slope, (To - H) / Slope), 0.f, 1.f); };
		return FMath::Max(Side(Hour), Side(Hour + 24.f));
	}

	/** The air inside, by the use of the building. */
	FName RoomBed(FName Use)
	{
		static const TMap<FName, FName> Map = { { TEXT("cafe"), TEXT("amb_cafe") }, { TEXT("diner"), TEXT("amb_cafe") }, { TEXT("hotel"), TEXT("amb_cafe") }, { TEXT("bar"), TEXT("amb_saloon") }, { TEXT("speakeasy"), TEXT("amb_saloon") }, { TEXT("saloon"), TEXT("amb_saloon") },
			{ TEXT("dancehall"), TEXT("amb_dance") }, { TEXT("bank"), TEXT("amb_bank") }, { TEXT("courthouse"), TEXT("amb_bank") }, { TEXT("police"), TEXT("amb_jail") }, { TEXT("jail"), TEXT("amb_jail") }, { TEXT("prison"), TEXT("amb_jail") },
			{ TEXT("church"), TEXT("amb_church") }, { TEXT("newspaper"), TEXT("amb_office") }, { TEXT("office"), TEXT("amb_office") }, { TEXT("home"), TEXT("amb_house") }, { TEXT("house"), TEXT("amb_house") }, { TEXT("shack"), TEXT("amb_house") },
			{ TEXT("mill"), TEXT("amb_mill") }, { TEXT("garage"), TEXT("amb_forge") } };
		const FName* Found = Map.Find(Use);
		return Found ? *Found : FName(TEXT("amb_room"));
	}
}

void FBCAudioAmbience::CountBeds(int32& OutWanted, int32& OutPlaying) const
{
	OutWanted = OutPlaying = 0;
	for (const TPair<FName, FBed>& Pair : Beds)
	{
		if (Pair.Value.Goal > 0.02f && Pair.Value.Now > 0.02f)
		{
			++OutWanted;
			OutPlaying += Pair.Value.Voice.IsPlaying() ? 1 : 0;
		}
	}
}

void FBCAudioAmbience::Want(FName Sound, float Volume, float LowPass)
{
	if (Volume > 0.01f || Beds.Contains(Sound))
	{
		FBed& Bed = Beds.FindOrAdd(Sound);
		Bed.Goal = FMath::Max(Bed.Goal, Volume);
		Bed.LowPass = LowPass;
	}
}

void FBCAudioAmbience::Choose(UBCAudioSubsystem& Audio)
{
	for (TPair<FName, FBed>& Pair : Beds)
	{
		Pair.Value.Goal = 0.f;
	}
	const FBCSpace& Space = Audio.GetSpace();
	const FBCWeatherSample& Weather = Audio.GetWeather();
	const FVector Ears = Audio.GetEars().Location;
	const float Hour = Audio.GetHour();
	const int32 Month = Audio.GetMonth();

	// A scene names its own air
	if (!Scene.IsNone())
	{
		if (Scene != TEXT("silence"))
		{
			const FName Named(*(TEXT("amb_") + Scene.ToString()));
			Want(Audio.HasSound(Named) ? Named : Scene, 1.f);
		}
		return;
	}
	if (Space.bUnderwater)
	{
		return;
	}

	// Everything from outdoors comes through walls when inside, and through thin tin in a car
	const float In = Space.Inside;
	const bool bCar = Space.Name == TEXT("car");
	const bool bDeep = Space.Name == TEXT("cave");
	const float Out = bDeep ? 0.05f : FMath::Lerp(1.f, 0.28f, In) * (bCar ? 0.75f : 1.f);
	const float Wall = In > 0.3f ? 700.f : bCar ? 3500.f : 0.f;

	// ---- sky
	const float Wind = FMath::Clamp(static_cast<float>(Weather.Wind.Size()) / 1500.f, 0.f, 1.f);
	Want(TEXT("amb_wind"), (0.18f + 0.6f * Wind) * Out * (1.f - 0.6f * Weather.Dust), Wall);
	Want(TEXT("amb_wind_strong"), FMath::Clamp((Wind - 0.55f) / 0.45f, 0.f, 1.f) * Out, Wall);
	Want(TEXT("amb_dust"), FMath::Clamp(Weather.Dust * 1.6f, 0.f, 1.2f) * Out, Wall);
	Want(TEXT("amb_ground_blizzard"), FMath::Clamp((Weather.Dust - 0.45f) / 0.4f, 0.f, 1.f) * 1.5f * Out, Wall);
	const float Rain = Weather.Rain;
	Want(TEXT("amb_rain"), FMath::Clamp(Rain * 2.f, 0.f, 1.f) * (1.f - 0.5f * FMath::Clamp((Rain - 0.5f) * 2.f, 0.f, 1.f)) * Out, Wall);
	Want(TEXT("amb_rain_heavy"), FMath::Clamp((Rain - 0.45f) / 0.5f, 0.f, 1.f) * 1.2f * Out, Wall);
	Want(TEXT("amb_rain_roof"), bDeep ? 0.f : FMath::Clamp(Rain * 1.4f, 0.f, 1.f) * FMath::Max(In * 0.8f, bCar ? 1.f : 0.f));

	// ---- land. Rain, dust and cold send the animals home
	const bool bTown = !Space.Town.IsNone();
	const float Calm = Out * (1.f - FMath::Clamp(Rain * 1.8f, 0.f, 0.95f)) * (1.f - FMath::Clamp(Weather.Dust * 2.f, 0.f, 1.f)) * FMath::Clamp(1.f - Audio.GetGunfire() * 0.35f, 0.f, 1.f);
	const float Wild = Calm * (Space.Town == TEXT("dallas") ? 0.08f : bTown ? 0.4f : 1.f);
	const float Warm = FMath::Clamp((Weather.Temperature - 8.f) / 10.f, 0.f, 1.f);
	const float Night = Audio.IsNight() ? 1.f : 0.f;
	const bool bWet = Space.Region == TEXT("louisiana");
	const bool bDry = Space.Region == TEXT("oklahoma") || Space.Region == TEXT("kansas") || Space.Town == TEXT("boise_city");
	const bool bWoods = Space.Name == TEXT("woods") || bWet || Space.Region == TEXT("missouri") || Space.Region == TEXT("arkansas");
	Want(TEXT("amb_birds"), Wild * (bDry ? 0.25f : 1.f) * FMath::Max(Between(Hour, 4.5f, 9.f), 0.35f * Between(Hour, 8.f, 19.5f)) * (0.4f + 0.6f * Warm), Wall);
	Want(TEXT("amb_crickets"), Wild * Night * Warm * (bDry ? 0.45f : 1.f), Wall);
	Want(TEXT("amb_cicadas"), Wild * (Month >= 6 && Month <= 9 ? 1.f : 0.f) * Between(Hour, 11.f, 20.f, 2.f) * FMath::Clamp((Weather.Temperature - 22.f) / 8.f, 0.f, 1.f) * 0.8f, Wall);
	Want(TEXT("amb_swamp"), bWet ? Wild * Warm * FMath::Max(Night, 0.25f) : 0.f, Wall);
	Want(TEXT("amb_pines"), bWoods ? Calm * (bTown ? 0.3f : 1.f) * (0.35f + 0.65f * Wind) : 0.f, Wall);
	Want(TEXT("amb_prairie"), !bWoods && !bTown ? Out * (0.3f + 0.7f * Wind) * (1.f - Weather.Dust) : 0.f, Wall);

	// ---- people
	const float Awake = Between(Hour, 6.f, 22.f, 1.5f);
	if (Space.Town == TEXT("dallas"))
	{
		Want(TEXT("amb_city"), Out * (0.25f + 0.75f * Awake), Wall);
		Want(TEXT("amb_city_night"), Out * (1.f - Awake) * 0.9f, Wall);
	}
	else if (bTown)
	{
		Want(TEXT("amb_town"), Out * Awake * (Space.Town == TEXT("boise_city") ? 0.45f : 1.f) * (1.f - 0.7f * Weather.Dust), Wall);
	}
	if (const IBCAIService* People = IBCAIService::Get(&Audio))
	{
		Crowd = FMath::Lerp(Crowd, FMath::Clamp(static_cast<float>(People->CountCrowd(Ears, 2500.f) - 3) / (Space.Town == TEXT("dallas") ? 22.f : 9.f), 0.f, 1.f), 0.3f);
	}
	const bool bFear = Audio.GetGunfire() > 0.3f;
	Want(TEXT("amb_crowd"), bFear ? 0.f : Crowd * Out * 0.9f, Wall);
	Want(TEXT("amb_panic"), bFear ? FMath::Min(1.f, Crowd * 1.6f) * Out : 0.f, Wall);
	if (In > 0.05f && !bCar)
	{
		// Shut shops are only rooms
		const IBCLifeInterface* Life = IBCLifeInterface::Get(&Audio);
		const bool bOpen = !Life || Space.Building.IsNone() || Life->IsPlaceOpen(Space.Building);
		Want(bDeep ? FName(TEXT("amb_cave")) : bOpen ? RoomBed(Space.Use) : FName(TEXT("amb_room")), bDeep ? 1.f : In * 0.8f);
	}

	// ---- running water within 40 m
	float Nearest = 1.0e9f;
	if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(&Audio))
	{
		if (Map->IsReady())
		{
			for (int32 At = 0; At < 17; ++At)
			{
				const float Radius = At == 0 ? 0.f : At < 9 ? 1500.f : 3800.f;
				const float Angle = static_cast<float>(At) * UE_PI * 0.25f;
				FBCWaterSample Water;
				if (Map->GetWater(Ears + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0), Water) && Water.Flow.SizeSquared() > 100.0)
				{
					Nearest = FMath::Min(Nearest, FMath::Max(Radius, static_cast<float>(FMath::Abs(Ears.Z - Water.SurfaceZ))));
				}
			}
		}
	}
	River = FMath::Lerp(River, FMath::Clamp(1.f - Nearest / 4500.f, 0.f, 1.f), 0.35f);
	Want(TEXT("amb_river"), River * Out, Wall);
}

void FBCAudioAmbience::Update(UBCAudioSubsystem& Audio, float DeltaTime)
{
	ChooseIn -= DeltaTime;
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(&Audio);
	const FVector Ears = Audio.GetEars().Location;
	if (ChooseIn <= 0.f)
	{
		ChooseIn = 0.25f;
		Choose(Audio);
		// Places in earshot
		if (Data)
		{
			for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
			{
				const bool bNear = FVector::Dist2D(Pair.Value.Position, Ears) < 36000.0;
				if (bNear && !Places.Contains(Pair.Key))
				{
					FPlace& Place = Places.Add(Pair.Key);
					Place.Type = Pair.Value.Type;
					Place.At = Pair.Value.Position;
					const UBCWorldMapBase* Map = UBCWorldMapBase::Get(&Audio);
					Place.At.Z = (Map && Map->IsReady() ? static_cast<double>(Map->GetGroundHeight(Place.At.X, Place.At.Y)) : Ears.Z - 160.0) + 200.0;
				}
			}
		}
		for (auto It = Places.CreateIterator(); It; ++It)
		{
			if (FVector::Dist2D(It.Value().At, Ears) > 40000.0)
			{
				It.Value().Noise.Stop(0.5f);
				It.Value().Band.Stop(0.5f);
				It.RemoveCurrent();
			}
		}
	}

	for (auto It = Beds.CreateIterator(); It; ++It)
	{
		FBed& Bed = It.Value();
		Bed.Now = FMath::FInterpTo(Bed.Now, Bed.Goal, DeltaTime, Bed.Goal > Bed.Now ? 1.2f : 1.8f);
		FBCDrive How;
		How.Sound = It.Key();
		How.Volume = Bed.Now;
		How.LowPass = Bed.LowPass;
		Bed.Voice.Drive(Audio, How);
		if (Bed.Goal <= 0.f && Bed.Now < 0.002f)
		{
			Bed.Voice.Stop(0.2f);
			It.RemoveCurrent();
		}
	}

	// ---- places
	const FBCSpace& Space = Audio.GetSpace();
	const IBCLifeInterface* Life = IBCLifeInterface::Get(&Audio);
	bBand = false;
	for (TPair<FName, FPlace>& Pair : Places)
	{
		FPlace& Place = Pair.Value;
		const FPlaceNoise* Kind = nullptr;
		for (const FPlaceNoise& Noise : PlaceNoises)
		{
			if (Place.Type == Noise.Type)
			{
				Kind = &Noise;
				break;
			}
		}
		if (!Kind)
		{
			continue;
		}
		const bool bHere = Space.Building == Pair.Key;
		const bool bOpen = IsWithin(Audio.GetHour(), Kind->Opens, Kind->Closes) && (!Life || Kind->Closes - Kind->Opens >= 24.f || Life->IsPlaceOpen(Pair.Key));
		FBCDrive Noise;
		Noise.Sound = Kind->Sound;
		Noise.At = &Place.At;
		Noise.Shape = Kind->Shape;
		// Inside, the bed of the room takes over
		Noise.Volume = bOpen && Scene.IsNone() ? Kind->Volume * (bHere ? 0.2f : 1.f) : 0.f;
		Noise.LowPass = bHere ? 0.f : 2400.f;
		Place.Noise.Drive(Audio, Noise);

		if (Kind->Band)
		{
			const bool bPlays = bOpen && IsWithin(Audio.GetHour(), Kind->BandFrom, Kind->BandTo) && (Place.Type != TEXT("church") || Audio.IsSunday()) && Scene.IsNone();
			FBCDrive Band;
			Band.Sound = Kind->Band;
			Band.At = &Place.At;
			Band.Shape = TEXT("small");
			Band.Bus = TEXT("radio");
			Band.Volume = bPlays ? (bHere ? 1.1f : 0.7f) : 0.f;
			// Out in the street only the drum and the bass come through
			Band.LowPass = bHere ? 9000.f : 650.f;
			// By the server's clock, so that two players at the bar hear the same bar
			Band.From = Audio.GetServerTime() + 1.f;
			Place.Band.Drive(Audio, Band);
			bBand |= bPlays && Audio.GetMetres(Place.At) < (bHere ? 60.f : 25.f);
		}
	}

	// ---- tornado
	FVector Funnel = FVector::ZeroVector;
	float Strength = 0.f;
	const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(&Audio);
	const bool bFunnel = Environment && Environment->GetTornado(Funnel, Strength);
	Funnel.Z = Ears.Z;
	FBCDrive Roar;
	Roar.Sound = TEXT("tornado");
	Roar.At = &Funnel;
	Roar.Volume = bFunnel ? 0.6f + 0.8f * Strength : 0.f;
	Roar.LowPass = Space.Inside > 0.5f ? 500.f : 0.f;
	Tornado.Drive(Audio, Roar);

	NeighbourIn -= DeltaTime;
	if (NeighbourIn <= 0.f)
	{
		NeighbourIn = FMath::FRandRange(9.f, 20.f);
		if (Scene.IsNone() && !Space.Town.IsNone() && Space.Inside < 0.5f && !Audio.IsNight() && Audio.GetGunfire() < 0.1f)
		{
			Audio.HearNeighbour();
		}
	}
	StrayIn -= DeltaTime;
	if (StrayIn <= 0.f)
	{
		StrayIn = FMath::FRandRange(7.f, 26.f);
		Stray(Audio);
	}
}

/** Something far off, once in a while. Each player hears their own: nothing depends on it. */
void FBCAudioAmbience::Stray(UBCAudioSubsystem& Audio)
{
	const FBCSpace& Space = Audio.GetSpace();
	const FBCWeatherSample& Weather = Audio.GetWeather();
	if (!Scene.IsNone() || Space.bUnderwater || Space.Name == TEXT("cave") || Audio.GetGunfire() > 1.f || Weather.Rain > 0.5f)
	{
		return;
	}
	const bool bNight = Audio.IsNight();
	const bool bTown = !Space.Town.IsNone();
	const bool bCity = Space.Town == TEXT("dallas");
	const float Hour = Audio.GetHour();
	const float Wind = static_cast<float>(Weather.Wind.Size()) / 1500.f;
	struct FChoice
	{
		const TCHAR* Sound;
		float Weight;
		float Near;
		float Far;
	};
	const FChoice Choices[] = {
		{ TEXT("dog_far"), bCity ? 0.5f : 1.f, 90.f, 220.f }, { TEXT("whistle_far"), 0.06f, 300.f, 700.f }, { TEXT("hammer_far"), bTown && !bNight ? 0.8f : 0.f, 80.f, 180.f }, { TEXT("freight_couple"), bCity ? 0.5f : 0.f, 200.f, 500.f },
		{ TEXT("windmill"), !bTown && Wind > 0.15f ? 0.8f : 0.f, 60.f, 160.f }, { TEXT("shutter_bang"), bTown && Wind > 0.4f ? 1.2f : 0.f, 30.f, 90.f }, { TEXT("flag_flap"), bTown && Wind > 0.3f ? 0.6f : 0.f, 25.f, 60.f },
		{ TEXT("crow"), !bNight && !bCity ? 0.7f : 0.f, 50.f, 160.f }, { TEXT("cow"), !bTown && !bNight ? 0.7f : 0.f, 80.f, 220.f }, { TEXT("rooster"), !bCity && Hour > 4.5f && Hour < 8.f ? 2.f : 0.f, 80.f, 220.f },
		{ TEXT("owl"), bNight && !bTown ? 1.2f : 0.f, 50.f, 160.f }, { TEXT("coyote"), bNight && !bTown ? 0.7f : 0.f, 300.f, 900.f }, { TEXT("horse"), !bCity && !bNight ? 0.3f : 0.f, 80.f, 200.f }, { TEXT("screen_door"), bTown && !bCity && !bNight ? 0.6f : 0.f, 30.f, 58.f },
		{ TEXT("cat"), bTown && bNight ? 0.4f : 0.f, 30.f, 80.f }, { TEXT("dog_bark"), bTown ? 0.4f : 0.f, 50.f, 120.f } };
	float Total = 0.f;
	for (const FChoice& Choice : Choices)
	{
		Total += Choice.Weight;
	}
	float Pick = FMath::FRand() * Total;
	for (const FChoice& Choice : Choices)
	{
		Pick -= Choice.Weight;
		if (Pick <= 0.f && Choice.Weight > 0.f)
		{
			const float Angle = FMath::FRand() * UE_TWO_PI;
			const float Distance = FMath::FRandRange(Choice.Near, Choice.Far) * 100.f;
			Audio.Emit(Choice.Sound, Audio.GetEars().Location + FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0.0), 1.f, 1.f, 0.f, nullptr, Space.Inside > 0.5f ? 800.f : 0.f);
			return;
		}
	}
}

void FBCAudioAmbience::Strike(UBCAudioSubsystem& Audio, int32 AtHour)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(&Audio);
	if (!Data || AtHour < 6 || AtHour > 22 || !Scene.IsNone())
	{
		return;
	}
	// The nearest tower in earshot
	const FBCLocation* Tower = nullptr;
	double Best = FMath::Square(110000.0);
	for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
	{
		const double Distance = FVector::DistSquared2D(Pair.Value.Position, Audio.GetEars().Location);
		if ((Pair.Value.Type == TEXT("church") || Pair.Value.Type == TEXT("courthouse")) && Distance < Best)
		{
			Best = Distance;
			Tower = &Pair.Value;
		}
	}
	if (Tower)
	{
		FVector Bell = Tower->Position;
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(&Audio);
		Bell.Z = (Map && Map->IsReady() ? static_cast<double>(Map->GetGroundHeight(Bell.X, Bell.Y)) : Audio.GetEars().Location.Z) + 1500.0;
		const int32 Strokes = (AtHour + 11) % 12 + 1;
		for (int32 Stroke = 0; Stroke < Strokes; ++Stroke)
		{
			Audio.Emit(TEXT("church_bell"), Bell, 0.8f, 1.f, 2.1f * static_cast<float>(Stroke), nullptr, Audio.GetSpace().Inside > 0.5f ? 1200.f : 0.f);
		}
	}
}
