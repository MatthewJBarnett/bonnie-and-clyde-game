#include "BCAudioParts.h"

#include "BCReady.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Sound/SoundBase.h"

namespace
{
	const TCHAR* const LayerNames[8] = { TEXT("On0"), TEXT("Off0"), TEXT("On1"), TEXT("Off1"), TEXT("On2"), TEXT("Off2"), TEXT("On3"), TEXT("Off3") };
	const TCHAR* const GainNames[8] = { TEXT("GainOn0"), TEXT("GainOff0"), TEXT("GainOn1"), TEXT("GainOff1"), TEXT("GainOn2"), TEXT("GainOff2"), TEXT("GainOn3"), TEXT("GainOff3") };
	const TCHAR* const PitchNames[4] = { TEXT("Pitch0"), TEXT("Pitch1"), TEXT("Pitch2"), TEXT("Pitch3") };

	FName TyreSound(FName Surface)
	{
		static const TMap<FName, FName> Map = { { TEXT("asphalt"), TEXT("tyre_asphalt") }, { TEXT("concrete"), TEXT("tyre_asphalt") }, { TEXT("stone"), TEXT("tyre_asphalt") }, { TEXT("brick"), TEXT("tyre_brick") }, { TEXT("gravel"), TEXT("tyre_gravel") },
			{ TEXT("dirt"), TEXT("tyre_dirt") }, { TEXT("sand"), TEXT("tyre_dirt") }, { TEXT("mud"), TEXT("tyre_mud") }, { TEXT("water"), TEXT("tyre_mud") }, { TEXT("grass"), TEXT("tyre_grass") }, { TEXT("foliage"), TEXT("tyre_grass") }, { TEXT("hay"), TEXT("tyre_grass") }, { TEXT("wood"), TEXT("tyre_wood") } };
		const FName* Found = Map.Find(Surface);
		return Found ? *Found : FName(TEXT("tyre_dirt"));
	}

	bool IsPaved(FName Surface)
	{
		return Surface == TEXT("asphalt") || Surface == TEXT("concrete") || Surface == TEXT("stone") || Surface == TEXT("brick") || Surface == TEXT("wood");
	}

	/** For cars that exist only as a picture; as in the table of BCVehicleSpecs.cpp. */
	FName EngineOf(FName Model)
	{
		const FString Name = Model.ToString();
		if (Name == TEXT("ford_model_t") || Name == TEXT("ford_tt_truck")) { return TEXT("tee"); }
		if (Name == TEXT("motorcycle")) { return TEXT("twin"); }
		if (Name == TEXT("tractor")) { return TEXT("tractor"); }
		if (Name == TEXT("ford_model_a") || Name == TEXT("chevrolet_superior") || Name == TEXT("dodge_touring") || Name == TEXT("mack_ac")) { return TEXT("four"); }
		if (Name.StartsWith(TEXT("truck")) || Name == TEXT("bus") || Name == TEXT("bank_car")) { return TEXT("truck"); }
		if (Name.StartsWith(TEXT("ford")) || Name == TEXT("lincoln_l_police") || Name == TEXT("cadillac_341")) { return TEXT("v8"); }
		if (Name == TEXT("chevrolet_confederate") || Name == TEXT("plymouth") || Name == TEXT("essex_coach") || Name == TEXT("studebaker_commander")) { return TEXT("six"); }
		return TEXT("eight");
	}

	void DriveLoop(UBCAudioSubsystem& Audio, FBCLoopVoice& Voice, FName Sound, const FVector* At, float Volume, float Pitch, float LowPass = 0.f)
	{
		FBCDrive How;
		How.Sound = Sound;
		How.At = At;
		How.Volume = Volume;
		How.Pitch = Pitch;
		How.LowPass = LowPass;
		Voice.Drive(Audio, How);
	}
}

// ---------------------------------------------------------------- engine

void FBCAudioCars::FEngine::Stop(float Fade)
{
	if (UAudioComponent* Voice = Source.Get())
	{
		Voice->bAutoDestroy = true;
		if (Voice->IsPlaying())
		{
			Voice->FadeOut(Fade, 0.f);
		}
		else
		{
			Voice->DestroyComponent();
		}
	}
	Source.Reset();
	Playing = NAME_None;
	for (FBCLoopVoice& Layer : Layers)
	{
		Layer.Stop(Fade);
	}
}

bool FBCAudioCars::FEngine::IsHeard() const
{
	const UAudioComponent* Voice = Source.Get();
	bool bHeard = Voice && Voice->IsPlaying();
	for (const FBCLoopVoice& Layer : Layers)
	{
		bHeard |= Layer.IsPlaying();
	}
	return bHeard;
}

void FBCAudioCars::CountEngines(const UBCAudioSubsystem& Audio, int32& OutRunning, int32& OutHeard) const
{
	OutRunning = OutHeard = 0;
	for (const FCar& Car : Cars)
	{
		const APawn* Pawn = Car.Pawn.Get();
		// While the starter turns the engine is held back.
		if (Pawn && Car.bOn && Car.HoldEngine <= 0.f && Audio.GetMetres(Pawn->GetActorLocation()) < 60.f)
		{
			++OutRunning;
			OutHeard += Car.Engine.IsHeard() ? 1 : 0;
		}
	}
	for (const FPassing& Car : Passing)
	{
		if (!Car.bBroken && Audio.GetMetres(Car.At) < 60.f)
		{
			++OutRunning;
			OutHeard += Car.Engine.IsHeard() ? 1 : 0;
		}
	}
}

void FBCAudioCars::FEngine::Drive(UBCAudioSubsystem& Audio, FName Id, float Rpm, float Load, const FVector& At, float Volume, float Doppler, float LowPass)
{
	const FBCEngineEntry* Entry = Audio.GetBank()->FindEngine(Id);
	if (!Entry || Entry->Rpm.Num() < 4)
	{
		BCReady::Silent(FName(*(TEXT("engine ") + Id.ToString())), TEXT("Cars with this engine make no sound. build_all.py, step audio."));
		return;
	}
	if (Playing != Id)
	{
		Stop(0.2f);
		Playing = Id;
	}

	// Which two of the four speeds, and how much of each; both keep their loudness together
	float Share[4] = {};
	int32 Lower = 0;
	while (Lower < 2 && Rpm > Entry->Rpm[Lower + 1])
	{
		++Lower;
	}
	const float Along = FMath::Clamp((Rpm - Entry->Rpm[Lower]) / FMath::Max(1.f, Entry->Rpm[Lower + 1] - Entry->Rpm[Lower]), 0.f, 1.f);
	Share[Lower] = FMath::Cos(Along * UE_HALF_PI);
	Share[Lower + 1] = FMath::Sin(Along * UE_HALF_PI);
	const float Open = FMath::Sin(FMath::Clamp(Load, 0.f, 1.f) * UE_HALF_PI);
	const float Shut = FMath::Cos(FMath::Clamp(Load, 0.f, 1.f) * UE_HALF_PI) * 0.7f;

	float Gains[8];
	float Rates[4];
	for (int32 Layer = 0; Layer < 4; ++Layer)
	{
		Gains[Layer * 2] = Share[Layer] * Open;
		Gains[Layer * 2 + 1] = Share[Layer] * Shut;
		Rates[Layer] = FMath::Clamp(Rpm / FMath::Max(1.f, Entry->Rpm[Layer]), 0.4f, 2.2f);
	}

	const auto SoundOf = [Id](int32 Index)
	{
		return FName(*FString::Printf(TEXT("eng_%s_%d_%s"), *Id.ToString(), Index / 2, Index % 2 == 0 ? TEXT("on") : TEXT("off")));
	};
	const FBCSoundEntry* First = Audio.Find(SoundOf(0));
	// The mixer made by the import was the only way for engines, and the first person who played heard no car at all. Plain loops, like those of the train, are certain.
	USoundBase* Graph = UBCAudioSettings::Get().bEngineMixer ? Audio.GetBank()->EngineSource : nullptr;
	if (!Graph || !First)
	{
		for (int32 Index = 0; Index < 8; ++Index)
		{
			DriveLoop(Audio, Layers[Index], SoundOf(Index), &At, Gains[Index] * Volume, Rates[Index / 2] * Doppler, LowPass);
		}
		return;
	}

	UAudioComponent* Voice = Source.Get();
	if (!Voice)
	{
		Voice = Audio.MakeVoice(*First, Graph, &At, NAME_None, NAME_None, false);
		if (!Voice)
		{
			return;
		}
		Source = Voice;
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const FBCSoundEntry* Loop = Audio.Find(SoundOf(Index));
			if (Loop && Loop->Takes.Num() > 0)
			{
				Voice->SetObjectParameter(FName(LayerNames[Index]), Loop->Takes[0].Get());
			}
		}
		Voice->SetVolumeMultiplier(0.f);
		Voice->Play();
	}
	else if (!Voice->IsPlaying())
	{
		Voice->Play();
	}
	for (int32 Index = 0; Index < 8; ++Index)
	{
		Voice->SetFloatParameter(FName(GainNames[Index]), Gains[Index]);
	}
	for (int32 Layer = 0; Layer < 4; ++Layer)
	{
		// The wave players take semitones
		Voice->SetFloatParameter(FName(PitchNames[Layer]), 12.f * FMath::Log2(Rates[Layer] * Doppler));
	}
	Voice->SetWorldLocation(Audio.Place(At));
	Voice->SetVolumeMultiplier(Volume * First->Volume);
	Voice->SetLowPassFilterEnabled(LowPass > 0.f);
	if (LowPass > 0.f)
	{
		Voice->SetLowPassFilterFrequency(LowPass);
	}
}

// ---------------------------------------------------------------- cars

void FBCAudioCars::StopCar(FCar& Car)
{
	Car.Engine.Stop(0.2f);
	for (FBCLoopVoice* Voice : { &Car.Roll, &Car.Wet, &Car.Skid, &Car.Horn, &Car.Siren, &Car.Wind, &Car.Rattle, &Car.Hiss, &Car.Fire })
	{
		Voice->Stop(0.2f);
	}
}

void FBCAudioCars::Clear()
{
	for (FCar& Car : Cars)
	{
		StopCar(Car);
	}
	Cars.Reset();
}

void FBCAudioCars::UpdateTraffic(UBCAudioSubsystem& Audio, float DeltaTime)
{
	const IBCAIService* Streets = IBCAIService::Get(&Audio);
	const UBCAudioSettings& Settings = UBCAudioSettings::Get();
	PassingIn -= DeltaTime;
	if (PassingIn <= 0.f && Streets)
	{
		PassingIn = 0.15f;
		const FVector Ears = Audio.GetEars().Location;
		TArray<FBCAITrafficCar> Near;
		Streets->GetTraffic(Ears, FMath::Min(Settings.CarRange, 140.f) * 100.f, Near);
		Near.Sort([&Ears](const FBCAITrafficCar& A, const FBCAITrafficCar& B) { return FVector::DistSquared(A.Location, Ears) < FVector::DistSquared(B.Location, Ears); });
		// They share the voices with the real cars.
		const int32 Room = FMath::Clamp(Settings.EngineCars - Cars.Num(), 2, 8);
		if (Near.Num() > Room)
		{
			Near.SetNum(Room);
		}
		for (int32 At = Passing.Num() - 1; At >= 0; --At)
		{
			const int32 Id = Passing[At].Id;
			if (!Near.ContainsByPredicate([Id](const FBCAITrafficCar& Car) { return Car.Id == Id; }))
			{
				Passing[At].Engine.Stop(0.3f);
				Passing[At].Horn.Stop(0.2f);
				Passing[At].Hiss.Stop(0.3f);
				Passing.RemoveAt(At);
			}
		}
		for (const FBCAITrafficCar& Car : Near)
		{
			const int32 Id = Car.Id;
			FPassing* Known = Passing.FindByPredicate([Id](const FPassing& Item) { return Item.Id == Id; });
			if (!Known)
			{
				Known = &Passing.AddDefaulted_GetRef();
				Known->Id = Id;
			}
			Known->Model = Car.Model;
			Known->At = Car.Location + FVector(0.0, 0.0, 60.0);
			Known->Velocity = Car.Velocity;
			Known->bHorn = Car.bHorn;
			Known->bBroken = Car.bBroken;
		}
	}
	for (FPassing& Car : Passing)
	{
		Car.At += Car.Velocity * DeltaTime;
		const float Doppler = Audio.GetDoppler(Car.At, Car.Velocity);
		const float Speed = static_cast<float>(Car.Velocity.Size()) * 0.01f;
		if (Car.bBroken)
		{
			Car.Engine.Stop(0.3f);
		}
		else
		{
			// No gearbox to ask: three gears by speed.
			const float Gear = Speed < 5.f ? Speed / 5.f : Speed < 11.f ? (Speed - 2.f) / 9.f : (Speed - 4.f) / 24.f;
			Car.Engine.Drive(Audio, EngineOf(Car.Model), 520.f + 1700.f * FMath::Clamp(Gear, 0.f, 1.f), Speed > 1.f ? 0.45f : 0.1f, Car.At, 0.8f, Doppler, 0.f);
		}
		DriveLoop(Audio, Car.Horn, Car.Model.ToString().StartsWith(TEXT("truck")) || Car.Model == TEXT("bus") ? TEXT("horn_truck_loop") : TEXT("horn_v8_loop"), &Car.At, Car.bHorn ? 1.f : 0.f, Doppler);
		DriveLoop(Audio, Car.Hiss, TEXT("engine_hiss"), &Car.At, Car.bBroken ? 1.2f : 0.f, 1.f);
	}
}

void FBCAudioCars::Update(UBCAudioSubsystem& Audio, float DeltaTime)
{
	UpdateTraffic(Audio, DeltaTime);
	const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(&Audio);
	if (!Service)
	{
		return;
	}
	const UBCAudioSettings& Settings = UBCAudioSettings::Get();
	ScanIn -= DeltaTime;
	if (ScanIn <= 0.f)
	{
		ScanIn = 0.3f;
		TArray<APawn*> All;
		Service->GetVehicles(All);
		const FVector Ears = Audio.GetEars().Location;
		const double Range = FMath::Square(Settings.CarRange * 100.0);
		All.RemoveAll([&](const APawn* Pawn) { return !IsValid(Pawn) || FVector::DistSquared(Pawn->GetActorLocation(), Ears) > Range; });
		All.Sort([&](const APawn& A, const APawn& B) { return FVector::DistSquared(A.GetActorLocation(), Ears) < FVector::DistSquared(B.GetActorLocation(), Ears); });
		if (All.Num() > Settings.EngineCars)
		{
			All.SetNum(Settings.EngineCars);
		}
		// Keep the voices of those that stay, in the new order
		TArray<FCar> Next;
		Next.Reserve(All.Num());
		for (APawn* Pawn : All)
		{
			const int32 Old = Cars.IndexOfByPredicate([Pawn](const FCar& Car) { return Car.Pawn.Get() == Pawn; });
			if (Old != INDEX_NONE)
			{
				Next.Add(MoveTemp(Cars[Old]));
				Cars.RemoveAtSwap(Old);
			}
			else
			{
				Next.AddDefaulted_GetRef().Pawn = Pawn;
			}
		}
		Clear();
		Cars = MoveTemp(Next);

		TArray<AActor*> Lines;
		Service->GetTrains(Lines);
		for (int32 At = Trains.Num() - 1; At >= 0; --At)
		{
			if (!Trains[At].Actor.IsValid())
			{
				Trains[At].Chuff.Stop();
				Trains[At].Wheels.Stop();
				Trains[At].Bell.Stop();
				Trains.RemoveAt(At);
			}
		}
		for (AActor* Line : Lines)
		{
			if (IsValid(Line) && !Trains.ContainsByPredicate([Line](const FTrain& Train) { return Train.Actor.Get() == Line; }))
			{
				Trains.AddDefaulted_GetRef().Actor = Line;
			}
		}
	}
	for (int32 At = 0; At < Cars.Num(); ++At)
	{
		UpdateCar(Audio, Cars[At], At < Settings.FullCars || Cars[At].Pawn.Get() == Audio.GetVehicle(), DeltaTime);
	}
	for (FTrain& Train : Trains)
	{
		UpdateTrain(Audio, Train, DeltaTime);
	}
}

void FBCAudioCars::UpdateCar(UBCAudioSubsystem& Audio, FCar& Car, bool bFull, float DeltaTime)
{
	const APawn* Pawn = Car.Pawn.Get();
	const IBCVehicleInterface* Interface = Cast<IBCVehicleInterface>(Pawn);
	if (!Interface)
	{
		StopCar(Car);
		return;
	}
	FBCVehicleReadout Now;
	Interface->GetReadout(Now);
	const bool bMine = Pawn == Audio.GetVehicle();
	const FVector Middle = Pawn->GetActorLocation() + FVector(0.0, 0.0, 60.0);
	const FVector Front = Middle + Pawn->GetActorForwardVector() * 120.0;
	const float Doppler = bMine ? 1.f : Audio.GetDoppler(Middle, Pawn->GetVelocity());
	const float Speed = FMath::Abs(Now.Speed) * 0.01f;
	const float Muffle = bMine ? 8000.f : 0.f;

	// ---- engine
	// A farm wagon has a team and no engine.
	const bool bOn = Now.bEngineOn && !Now.bWrecked && Now.Engine != TEXT("team");
	if (Car.bKnown && bOn != Car.bOn)
	{
		if (bOn)
		{
			const bool bCrank = Now.Engine == TEXT("tee") || Now.Engine == TEXT("tractor");
			const float Tired = Now.EngineHealth < 0.4f ? 0.85f : 1.f;
			Audio.Emit(bCrank ? TEXT("hand_crank") : TEXT("car_starter"), Front, 0.9f, Tired);
			Car.HoldEngine = (bCrank ? 1.3f : 0.75f) / Tired;
			Audio.Emit(TEXT("car_catch"), Front, 1.f, 1.f, Car.HoldEngine);
			Car.HoldEngine += 0.35f;
		}
		else
		{
			Audio.Emit(TEXT("car_stop"), Front);
			if (Now.Heat > 0.35f)
			{
				Audio.Emit(TEXT("engine_tick"), Front, 1.f, 1.f, 1.2f);
			}
		}
	}
	Car.bOn = bOn;
	Car.bKnown = true;
	Car.HoldEngine = FMath::Max(0.f, Car.HoldEngine - DeltaTime);
	Car.Rpm = Car.Rpm <= 0.f ? Now.Rpm : FMath::FInterpTo(Car.Rpm, Now.Rpm, DeltaTime, 14.f);
	Car.Load = FMath::FInterpTo(Car.Load, Now.Load01, DeltaTime, 9.f);
	if (bOn && Car.HoldEngine <= 0.f)
	{
		const FString Model = Now.Model.ToString();
		const bool bTruck = Now.Engine == TEXT("six") && (Model.StartsWith(TEXT("truck")) || Model == TEXT("bus") || Model == TEXT("bank_car"));
		const float Loud = (0.6f + 0.4f * Now.Rpm01 + 0.35f * Car.Load) * (Now.EngineHealth < 0.35f ? 1.2f : 1.f) * (bMine ? 1.4f : 1.f);
		// A sick engine limps
		const float Limp = Now.EngineHealth < 0.35f ? 1.f + 0.03f * FMath::Sin(static_cast<float>(Audio.GetWorld()->GetTimeSeconds()) * 17.f) : 1.f;
		Car.Engine.Drive(Audio, bTruck ? FName(TEXT("truck")) : Now.Engine, FMath::Max(200.f, Car.Rpm * Limp), Car.Load, Front, Loud, Doppler, Muffle);
	}
	else
	{
		Car.Engine.Stop(0.15f);
	}
	if (bMine && Car.Gear != Now.Gear && Speed > 1.f)
	{
		Audio.EmitFlat(TEXT("gear_shift"), 0.7f);
	}
	Car.Gear = Now.Gear;
	if (Car.Load > 0.8f && Now.Rpm01 > 0.6f)
	{
		Car.bLoaded = true;
	}
	else if (Car.bLoaded && Now.Load01 < 0.15f)
	{
		Car.bLoaded = false;
		if (FMath::FRand() < 0.22f)
		{
			Audio.Emit(TEXT("backfire"), Middle - Pawn->GetActorForwardVector() * 220.0, 0.5f, 1.f, 0.12f);
		}
	}

	// ---- horn and siren carry far, so every car has them
	const bool bBig = Now.Engine == TEXT("eight");
	const bool bTruckHorn = Now.Model.ToString().StartsWith(TEXT("truck")) || Now.Model == TEXT("bus");
	DriveLoop(Audio, Car.Horn, bTruckHorn ? TEXT("horn_truck_loop") : bBig ? TEXT("horn_deep_loop") : Now.Engine == TEXT("twin") ? TEXT("horn_beep_loop") : TEXT("horn_v8_loop"), &Front, Now.bHorn && !Now.bWrecked ? 1.f : 0.f, Doppler);
	DriveLoop(Audio, Car.Siren, TEXT("siren"), &Middle, Now.bSiren && !Now.bWrecked ? 1.f : 0.f, Doppler * (0.97f + 0.01f * static_cast<float>(Pawn->GetUniqueID() % 7)));
	DriveLoop(Audio, Car.Fire, TEXT("amb_fire"), &Front, Now.bBurning ? 1.5f : 0.f, 1.f);
	if (!bFull)
	{
		for (FBCLoopVoice* Voice : { &Car.Roll, &Car.Wet, &Car.Skid, &Car.Wind, &Car.Rattle, &Car.Hiss })
		{
			Voice->Stop(0.3f);
		}
		return;
	}

	// ---- wheels, air and loose bolts
	const float Wet = Audio.GetWeather().Wetness;
	const bool bPaved = IsPaved(Now.Surface);
	const float Rolling = FMath::Clamp((Speed - 0.8f) / 22.f, 0.f, 1.f);
	const FVector Ground = Middle - FVector(0.0, 0.0, 60.0);
	DriveLoop(Audio, Car.Roll, TyreSound(Now.Surface), &Ground, Rolling * 1.3f, (0.62f + FMath::Clamp(Speed / 28.f, 0.f, 1.2f) * 0.6f) * Doppler);
	DriveLoop(Audio, Car.Wet, TEXT("tyre_wet"), &Ground, bPaved ? Rolling * Wet * 1.4f : 0.f, (0.8f + Speed * 0.01f) * Doppler);
	const float Slide = FMath::Clamp((Now.Skid - 0.2f) / 0.6f, 0.f, 1.f) * FMath::Clamp(Speed / 5.f, 0.f, 1.f);
	DriveLoop(Audio, Car.Skid, bPaved && Wet < 0.5f ? TEXT("skid_asphalt") : TEXT("skid_dirt"), &Ground, Slide, (0.88f + FMath::Clamp(Speed / 40.f, 0.f, 0.35f)) * Doppler);
	DriveLoop(Audio, Car.Wind, TEXT("wind_rush"), nullptr, bMine ? FMath::Pow(FMath::Clamp((Speed - 9.f) / 28.f, 0.f, 1.f), 1.4f) * 1.6f : 0.f, 0.75f + Speed * 0.012f);
	const float Worn = 1.f - Now.Health;
	DriveLoop(Audio, Car.Rattle, TEXT("rattle"), &Middle, Worn > 0.35f || !bPaved ? FMath::Clamp(Speed / 18.f, 0.f, 1.f) * FMath::Max(Worn - 0.15f, bPaved ? 0.f : 0.12f) : 0.f, 0.8f + Speed * 0.02f);
	DriveLoop(Audio, Car.Hiss, TEXT("engine_hiss"), &Front, Now.bWrecked ? 0.4f : FMath::Clamp((Now.Heat - 0.82f) / 0.18f, 0.f, 1.f) * 1.4f, 1.f);
}

// ---------------------------------------------------------------- trains

void FBCAudioCars::UpdateTrain(UBCAudioSubsystem& Audio, FTrain& Train, float DeltaTime)
{
	const AActor* Actor = Train.Actor.Get();
	const IBCTrainInterface* Line = Cast<IBCTrainInterface>(Actor);
	if (!Line || Line->GetNumCars() == 0)
	{
		return;
	}
	const float Speed = FMath::Abs(Line->GetTrainSpeed()) * 0.01f;
	const FVector Engine = Line->GetCarTransform(0).GetLocation() + FVector(0.0, 0.0, 250.0);
	const FVector Velocity = Line->GetCarTransform(0).GetRotation().GetForwardVector() * (Speed * 100.0);
	const float Doppler = Audio.GetDoppler(Engine, Velocity);
	const float Metres = Audio.GetMetres(Engine);

	// Four puffs for each turn of the drivers; the loop was made at two turns a second
	DriveLoop(Audio, Train.Chuff, TEXT("train_loop"), &Engine, Speed > 0.3f ? FMath::Clamp(0.6f + Speed / 20.f, 0.f, 1.5f) : 0.f, FMath::Clamp(Speed / 9.f, 0.3f, 2.f) * Doppler);

	// The wheels that are nearest
	FVector Nearest = Engine;
	double Best = TNumericLimits<double>::Max();
	for (int32 Car = 1; Car < Line->GetNumCars(); ++Car)
	{
		const FVector Place = Line->GetCarTransform(Car).GetLocation();
		const double Distance = FVector::DistSquared(Place, Audio.GetEars().Location);
		if (Distance < Best)
		{
			Best = Distance;
			Nearest = Place;
		}
	}
	const bool bAboard = Audio.GetPerson() && Line->FindCarOf(Audio.GetPerson()) >= 0;
	DriveLoop(Audio, Train.Wheels, TEXT("train_wheels"), &Nearest, FMath::Clamp(Speed / 12.f, 0.f, 1.2f), FMath::Clamp(Speed / 13.f, 0.3f, 1.8f) * (bAboard ? 1.f : Doppler));
	DriveLoop(Audio, Train.Bell, TEXT("train_bell"), &Engine, Speed > 0.3f && Speed < 5.f ? 0.7f : 0.f, 1.f);

	const float Change = DeltaTime > 0.001f ? (Speed - Train.Speed) / DeltaTime : 0.f;
	if (Metres < 400.f)
	{
		if (Change < -0.5f && Speed < 6.f && Speed > 1.f && !Train.bBraking)
		{
			Train.bBraking = true;
			Audio.Emit(TEXT("train_brake"), Nearest);
		}
		if (Speed < 0.2f && Train.Speed >= 0.2f)
		{
			Audio.Emit(TEXT("steam"), Engine);
			Audio.Emit(TEXT("freight_couple"), Nearest, 0.6f);
		}
		else if (Speed >= 0.2f && Train.Speed < 0.2f)
		{
			Audio.Emit(TEXT("steam"), Engine);
			Audio.Emit(TEXT("freight_couple"), Nearest, 1.f, 1.f, 0.6f);
		}
	}
	if (Change > 0.1f || Speed < 0.1f)
	{
		Train.bBraking = false;
	}
	Train.Speed = Speed;
}
