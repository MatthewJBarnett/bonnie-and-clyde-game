#include "BCAudioParts.h"

#include "BCAudioLog.h"
#include "BCReady.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/AudioComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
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

	/** Metres. Beyond this an engine is 20 dB down, below the street. */
	constexpr float EngineReach = 140.f;

	/** The body of a car stops the ray that asks whether a wall is between, so a sound in its middle came through as if from behind a house. This is the place where the way to the ears leaves the car. */
	FVector Outside(const UBCAudioSubsystem& Audio, const APawn& Car, const FVector& At)
	{
		const FVector Way = Audio.GetEars().Location - At;
		const double Distance = FMath::Max(Way.Size(), 1.0);
		const double Along = FMath::Abs(FVector::DotProduct(Way, Car.GetActorForwardVector())) / Distance;
		const double Across = FMath::Abs(FVector::DotProduct(Way, Car.GetActorRightVector())) / Distance;
		// Half as wide as the widest, and from the engine to the tail of a truck. No further, or it stands inside the house at the kerb.
		const double Reach = FMath::Min3(125.0 / FMath::Max(Across, 0.01), 420.0 / FMath::Max(Along, 0.01), 420.0);
		return At + Way * FMath::Min(Reach / Distance, 0.9);
	}

	/** Pitch by movement. The ears are in the camera, and that swings round at 10 m/s when somebody only looks about: what counts is how the person or their car moves. */
	float Pass(const UBCAudioSubsystem& Audio, const FVector& At, const FVector& Velocity)
	{
		const AActor* Me = Audio.GetVehicle();
		if (!Me)
		{
			Me = Audio.GetPerson();
		}
		return Audio.GetDoppler(At, Velocity + Audio.GetEars().Velocity - (Me ? Me->GetVelocity() : FVector::ZeroVector));
	}

	void EndVoice(TWeakObjectPtr<UAudioComponent>& Source, float Fade)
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
	EndVoice(Source, Fade);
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
		// In the first second it may still be loading its loops.
		if (Pawn && Car.bOn && Car.Age > 1.f && Audio.GetMetres(Pawn->GetActorLocation()) < 60.f)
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

void FBCAudioCars::FEngine::Drive(UBCAudioSubsystem& Audio, FName Id, float Rpm, float Load, const FVector* At, float Volume, float Doppler, float LowPass)
{
	const FBCEngineEntry* Entry = Audio.GetBank()->FindEngine(Id);
	if (!Entry || Entry->Rpm.Num() < 4)
	{
		BCReady::Silent(FName(*(TEXT("engine ") + Id.ToString())), TEXT("Cars with this engine make no sound. build_all.py, step audio."));
		return;
	}
	if (Playing != Id || bPlaced != (At != nullptr))
	{
		Stop(0.25f);
		Playing = Id;
		bPlaced = At != nullptr;
		for (int32 Index = 0; Index < 8; ++Index)
		{
			Names[Index] = FName(*FString::Printf(TEXT("eng_%s_%d_%s"), *Id.ToString(), Index / 2, Index % 2 == 0 ? TEXT("on") : TEXT("off")));
		}
	}
	// No engine turns slower than this without stalling, also while the first number of a guest's car is still on its way up from nothing
	Rpm = FMath::Max(Rpm, Entry->Rpm[0] * 0.75f);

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
	const float Shut = FMath::Cos(FMath::Clamp(Load, 0.f, 1.f) * UE_HALF_PI) * 0.85f;

	float Gains[8];
	float Rates[4];
	for (int32 Layer = 0; Layer < 4; ++Layer)
	{
		Gains[Layer * 2] = Share[Layer] * Open;
		Gains[Layer * 2 + 1] = Share[Layer] * Shut;
		Rates[Layer] = FMath::Clamp(Rpm / FMath::Max(1.f, Entry->Rpm[Layer]), 0.4f, 2.2f);
	}

	const FBCSoundEntry* First = Audio.Find(Names[0]);
	// The mixer made by the import was the only way for engines, and the first person who played heard no car at all. Plain loops, like those of the train, are certain.
	USoundBase* Graph = UBCAudioSettings::Get().bEngineMixer ? Audio.GetBank()->EngineSource : nullptr;
	if (!Graph || !First)
	{
		for (int32 Index = 0; Index < 8; ++Index)
		{
			DriveLoop(Audio, Layers[Index], Names[Index], At, Gains[Index] * Volume, Rates[Index / 2] * Doppler, LowPass);
		}
		return;
	}

	UAudioComponent* Voice = Source.Get();
	if (!Voice)
	{
		Voice = Audio.MakeVoice(*First, Graph, At, NAME_None, NAME_None, false);
		if (!Voice)
		{
			return;
		}
		Source = Voice;
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const FBCSoundEntry* Loop = Audio.Find(Names[Index]);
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
	if (At)
	{
		Voice->SetWorldLocation(Audio.Place(*At));
	}
	Voice->SetVolumeMultiplier(Volume * First->Volume);
	Voice->SetLowPassFilterEnabled(LowPass > 0.f);
	if (LowPass > 0.f)
	{
		Voice->SetLowPassFilterFrequency(LowPass);
	}
}

// ---------------------------------------------------------------- horn and starter

void FBCAudioCars::FQuick::Stop(float Fade)
{
	EndVoice(Source, Fade);
	Playing = NAME_None;
}

void FBCAudioCars::FQuick::Drive(UBCAudioSubsystem& Audio, FName Id, const FVector* At, float Volume, float Pitch)
{
	const FBCSoundEntry* Entry = Audio.Find(Id);
	if (!Entry || Entry->Takes.IsEmpty() || (At && Audio.GetMetres(*At) > UBCAudioSubsystem::GetReach(Entry->Shape)))
	{
		Stop(0.05f);
		return;
	}
	if (Playing != Id || bPlaced != (At != nullptr))
	{
		Stop(0.05f);
	}
	UAudioComponent* Voice = Source.Get();
	if (!Voice)
	{
		Voice = Audio.MakeVoice(*Entry, Entry->Takes[FMath::RandHelper(Entry->Takes.Num())], At, NAME_None, NAME_None, false);
		if (!Voice)
		{
			return;
		}
		Source = Voice;
		Playing = Id;
		bPlaced = At != nullptr;
		Voice->SetVolumeMultiplier(Volume * Entry->Volume);
		Voice->SetPitchMultiplier(Pitch);
		// Long enough not to click, short enough for a tap
		Voice->FadeIn(0.015f, 1.f);
		return;
	}
	Voice->SetVolumeMultiplier(Volume * Entry->Volume);
	Voice->SetPitchMultiplier(Pitch);
	if (At)
	{
		Voice->SetWorldLocation(Audio.Place(*At));
	}
	if (Entry->bLoop && !Voice->IsPlaying())
	{
		// Pushed out by something more important a moment ago
		Voice->Play();
	}
}

// ---------------------------------------------------------------- cars

void FBCAudioCars::StopCar(FCar& Car)
{
	// As long as a new voice needs to swell, so that a car that changes from a picture to a real one is not silent in between
	Car.Engine.Stop(0.3f);
	Car.Starter.Stop(0.05f);
	Car.Horn.Stop(0.05f);
	for (FBCLoopVoice* Voice : { &Car.Roll, &Car.Wet, &Car.Skid, &Car.Siren, &Car.Wind, &Car.Rattle, &Car.Hiss, &Car.Fire, &Car.Scrape })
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
		Streets->GetTraffic(Ears, FMath::Min(Settings.CarRange, EngineReach) * 100.f, Near);
		Near.Sort([&Ears](const FBCAITrafficCar& A, const FBCAITrafficCar& B) { return FVector::DistSquared(A.Location, Ears) < FVector::DistSquared(B.Location, Ears); });
		// They share the voices with the real cars, but only with those that make a noise: a kerb full of parked ones used to silence the street.
		const int32 Room = FMath::Clamp(Settings.EngineCars - Running, 2, 8);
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
		const float Doppler = Pass(Audio, Car.At, Car.Velocity);
		const float Speed = static_cast<float>(Car.Velocity.Size()) * 0.01f;
		if (Car.bBroken)
		{
			Car.Engine.Stop(0.3f);
		}
		else
		{
			// No gearbox to ask. Up at 16 and 32 km/h, down again well below that, or a car at the speed of the town changes for ever.
			if (Speed > (Car.Gear == 1 ? 4.5f : 9.f))
			{
				Car.Gear = FMath::Min(Car.Gear + 1, 3);
			}
			else if (Speed < (Car.Gear == 3 ? 7.f : 3.3f))
			{
				Car.Gear = FMath::Max(Car.Gear - 1, 1);
			}
			// Turns a minute for each m/s: axle 4.3, wheels of 2.1 m round, gears of 2.8, 1.6 and 1
			const float Turns = FMath::Clamp(Speed * (Car.Gear == 1 ? 340.f : Car.Gear == 2 ? 195.f : 120.f), 520.f, 2400.f);
			const float Pedal = Speed > 1.f ? 1.f : 0.f;
			// The first time at once, so that nothing glides in from an idle it never had
			Car.Load = Car.Rpm <= 0.f ? Pedal : FMath::FInterpTo(Car.Load, Pedal, DeltaTime, 5.f);
			Car.Rpm = Car.Rpm <= 0.f ? Turns : FMath::FInterpTo(Car.Rpm, Turns, DeltaTime, 5.f);
			// No two the same
			const float Own = 0.982f + 0.006f * static_cast<float>(Car.Id & 7);
			// As loud as the real car it turns into close by
			Car.Engine.Drive(Audio, EngineOf(Car.Model), Car.Rpm * Own, Car.Load, &Car.At, 0.6f + 0.1f * Car.Rpm / 1000.f + 0.35f * Car.Load, Doppler, 0.f);
		}
		if (Car.bHorn)
		{
			Car.Horn.Drive(Audio, Car.Model.ToString().StartsWith(TEXT("truck")) || Car.Model == TEXT("bus") ? TEXT("horn_truck_loop") : TEXT("horn_v8_loop"), &Car.At, 1.f, Doppler);
		}
		else
		{
			Car.Horn.Stop(0.06f);
		}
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
		ScanIn = 0.15f;
		TArray<APawn*> Found;
		Service->GetVehicles(Found);
		const FVector Ears = Audio.GetEars().Location;
		const double Range = FMath::Square(Settings.CarRange * 100.0);
		// Whoever makes a noise comes before those that only stand there, one's own car before all others.
		TArray<TPair<double, APawn*>> Order;
		Running = 0;
		for (APawn* Pawn : Found)
		{
			const double Far = IsValid(Pawn) ? FVector::DistSquared(Pawn->GetActorLocation(), Ears) : Range;
			const IBCVehicleInterface* Interface = Far < Range ? Cast<IBCVehicleInterface>(Pawn) : nullptr;
			if (!Interface)
			{
				continue;
			}
			FBCVehicleReadout State;
			Interface->GetReadout(State);
			const bool bNoise = State.bEngineOn || State.bCranking || State.bHorn || State.bSiren || State.bBurning || State.Fire > 0.02f;
			Running += State.bEngineOn && Far < FMath::Square(EngineReach * 100.0) ? 1 : 0;
			Order.Emplace(Pawn == Audio.GetVehicle() ? -1.0 : bNoise ? Far : Far + Range, Pawn);
		}
		Order.Sort([](const TPair<double, APawn*>& A, const TPair<double, APawn*>& B) { return A.Key < B.Key; });
		if (Order.Num() > Settings.EngineCars)
		{
			Order.SetNum(Settings.EngineCars);
		}
		// Keep the voices of those that stay, in the new order
		TArray<FCar> Next;
		Next.Reserve(Order.Num());
		for (const TPair<double, APawn*>& Item : Order)
		{
			APawn* Pawn = Item.Value;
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
	Sirens = 0;
	// One's own first: when it runs into another one, its crash is the one that is told.
	const int32 Own = Cars.IndexOfByPredicate([&Audio](const FCar& Car) { return Car.Pawn.IsValid() && Car.Pawn.Get() == Audio.GetVehicle(); });
	if (Own > 0)
	{
		Cars.Swap(0, Own);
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
	const FVector Front = Outside(Audio, *Pawn, Middle + Pawn->GetActorForwardVector() * 120.0);
	// One's own car is in the ears, wherever the camera hangs; the others are where they are.
	const FVector* At = bMine ? nullptr : &Front;
	const float Doppler = bMine ? 1.f : Pass(Audio, Middle, Pawn->GetVelocity());
	const float Speed = FMath::Abs(Now.Speed) * 0.01f;
	// Seen from the driver's seat the engine is behind a wall of wood and tin, from the camera behind the car it is not. Gliding between the two.
	const float Muffle = bMine ? FMath::Lerp(2200.f, 16000.f, FMath::Clamp((Audio.GetMetres(Middle) - 1.5f) / 1.5f, 0.f, 1.f)) : 0.f;
	const auto Say = [&](FName Sound, float Volume, float Delay)
	{
		if (bMine)
		{
			Audio.EmitFlat(Sound, Volume, 1.f, Delay);
		}
		else
		{
			Audio.Emit(Sound, Front, Volume, 1.f, Delay);
		}
	};

	// ---- engine
	// A farm wagon has a team and no engine.
	const bool bEngine = !Now.bWrecked && Now.Engine != TEXT("team");
	const bool bFresh = Car.Age <= 0.f;
	Car.Age += DeltaTime;
	// A picture of the traffic that becomes a real car near the player starts its engine in that moment. It was running all the time for everybody who listens.
	const bool bStarts = bMine || (Car.Age > 1.f && Speed < 0.5f);
	const bool bGuess = bEngine && !Now.bEngineOn && !bStarts && (Now.bCranking || (Car.Age < 1.f && Speed > 1.f));
	const bool bOn = bEngine && (Now.bEngineOn || bGuess);
	if (bEngine && Now.bCranking && !bOn)
	{
		// Turns as long as the server says: a third of a second when all is well, two when the engine is sick.
		const bool bCrank = Now.Engine == TEXT("tee") || Now.Engine == TEXT("tractor");
		Car.Starter.Drive(Audio, bCrank ? TEXT("hand_crank") : TEXT("car_starter"), At, 0.9f, Now.EngineHealth < 0.4f ? 0.85f : 1.f);
	}
	else
	{
		Car.Starter.Stop(0.05f);
	}
	if (!bFresh && bOn != Car.bOn)
	{
		if (!bOn)
		{
			// The explosion has the last word when it is a wreck
			Say(TEXT("car_stop"), Now.bWrecked ? 0.f : 1.f, 0.f);
			// Cooling metal: only for somebody who stands and listens
			Say(TEXT("engine_tick"), Now.bWrecked || Now.Heat < 0.35f ? 0.f : 0.35f, 1.2f);
		}
		else if (bStarts)
		{
			// The loop swells under it from the same moment on
			Say(TEXT("car_catch"), 1.f, 0.f);
		}
	}
	Car.bOn = bOn;

	Car.Pull = DeltaTime > 0.001f ? FMath::FInterpTo(Car.Pull, (Speed - Car.Speed) / DeltaTime, DeltaTime, 6.f) : Car.Pull;
	Car.Speed = Speed;
	// Out of gear for half a second at each change: the foot is off then. And the pedal S counts as throttle in the readout, also while it brakes; nothing but brakes takes away 2.5 m/s2.
	const bool bShifts = Now.Gear == 0 && Speed > 1.f;
	const float Pedal = bGuess ? (Speed > 1.f ? 1.f : 0.f) : bShifts || Car.Pull < -2.5f ? 0.f : Now.Load01;
	// Others are either pulling or rolling: half of each would be two engines in one car, and twice the voices.
	Car.bOpen = Pedal > (Car.bOpen ? 0.15f : 0.35f);
	const float Goal = bMine ? Pedal : Car.bOpen ? 1.f : 0.f;
	Car.Load = bFresh ? Goal : FMath::FInterpTo(Car.Load, Goal, DeltaTime, bMine ? 9.f : 5.f);
	const float Most = Now.Rpm01 > 0.01f ? Now.Rpm / Now.Rpm01 : 3800.f;
	if (!bOn)
	{
		Car.Rpm = 0.f;
	}
	else if (bGuess)
	{
		// As the picture of it had in top gear
		Car.Rpm = FMath::Clamp(Speed * 120.f, 520.f, 2400.f);
	}
	else if (Car.Rpm <= 0.f)
	{
		Car.Rpm = Now.Rpm;
	}
	else if (bShifts)
	{
		// The simulation lets it race in neutral. From one gear to the next higher one it falls by two fifths in half a second.
		Car.Rpm = Car.Rpm > Most * 0.6f ? Car.Rpm - 2200.f * DeltaTime : Car.Rpm;
	}
	else
	{
		Car.Rpm = FMath::FInterpTo(Car.Rpm, Now.Rpm, DeltaTime, 14.f);
	}
	if (bOn && (bMine || Audio.GetMetres(Middle) < EngineReach))
	{
		const FString Model = Now.Model.ToString();
		const bool bTruck = Now.Engine == TEXT("six") && (Model.StartsWith(TEXT("truck")) || Model == TEXT("bus") || Model == TEXT("bank_car"));
		// One's own at full throttle comes out at -20 LUFS, a voice at -21 with the engine then turned down by half; idling at -28, the street at -27
		const float Loud = (0.6f + 0.4f * FMath::Clamp(Car.Rpm / Most, 0.f, 1.f) + 0.35f * Car.Load) * (Now.EngineHealth < 0.35f ? 1.2f : 1.f) * (bMine ? 1.2f : 1.f);
		const float Time = static_cast<float>(FMath::Fmod(Audio.GetWorld()->GetTimeSeconds(), 3600.0));
		// A sick engine limps. A sound one breathes by one part in a hundred when it idles, and no two are tuned the same, or ten cars at the kerb are one car ten times.
		const float Limp = Now.EngineHealth < 0.35f ? 1.f + 0.03f * FMath::Sin(Time * 17.f) : 1.f + 0.01f * (1.f - Car.Load) * FMath::Sin(Time * 1.7f + static_cast<float>(Pawn->GetUniqueID() % 11));
		const float Own = 0.982f + 0.006f * static_cast<float>(Pawn->GetUniqueID() % 7);
		Car.Engine.Drive(Audio, bTruck ? FName(TEXT("truck")) : Now.Engine, Car.Rpm * Limp * Own, Car.Load, At, Loud, Doppler, Muffle);
	}
	else
	{
		Car.Engine.Stop(0.15f);
	}
	// Once for each change, when the new gear goes in
	if (Now.Gear != 0 && Now.Gear != Car.Gear)
	{
		if (bMine && bOn && Speed > 1.f && Car.Gear != 0)
		{
			Audio.EmitFlat(TEXT("gear_shift"), 0.7f);
		}
		Car.Gear = Now.Gear;
	}
	if (Car.Load > 0.8f && Now.Rpm01 > 0.6f)
	{
		Car.bLoaded = true;
	}
	else if (Car.bLoaded && Car.Load < 0.15f)
	{
		Car.bLoaded = false;
		// Only a sick engine: it sounds like a shot, and with a key for a pedal the foot comes off all the time.
		if (bOn && Now.EngineHealth < 0.6f && FMath::FRand() < 0.3f)
		{
			Say(TEXT("backfire"), 0.5f, 0.12f);
		}
	}

	// ---- horn and siren carry far, so every car has them
	if (Now.bHorn && !Now.bWrecked)
	{
		const bool bTruckHorn = Now.Model.ToString().StartsWith(TEXT("truck")) || Now.Model == TEXT("bus");
		Car.Horn.Drive(Audio, bTruckHorn ? TEXT("horn_truck_loop") : Now.Engine == TEXT("eight") ? TEXT("horn_deep_loop") : Now.Engine == TEXT("twin") ? TEXT("horn_beep_loop") : TEXT("horn_v8_loop"), At, 1.f, Doppler);
	}
	else
	{
		Car.Horn.Stop(0.06f);
	}
	const FVector Side = Outside(Audio, *Pawn, Middle);
	const FVector* Around = bMine ? nullptr : &Side;
	// Four police cars with a siren each drown every voice. The nearest is heard in full, the second at half, the third at a quarter.
	const bool bSiren = Now.bSiren && !Now.bWrecked;
	DriveLoop(Audio, Car.Siren, TEXT("siren"), Around, bSiren && Sirens < 3 ? (bMine ? 0.6f : 1.f) / static_cast<float>(1 << Sirens) : 0.f, Doppler * (0.97f + 0.01f * static_cast<float>(Pawn->GetUniqueID() % 7)));
	Sirens += bSiren ? 1 : 0;
	UpdateBlow(Audio, Car, *Pawn, Now.bWrecked, bMine, DeltaTime);
	DriveLoop(Audio, Car.Fire, TEXT("amb_fire"), Around, Now.Fire > 0.02f ? FMath::Lerp(0.35f, 1.7f, Now.Fire) : 0.f, FMath::Lerp(1.15f, 0.85f, Now.Fire));
	if (!bFull)
	{
		for (FBCLoopVoice* Voice : { &Car.Roll, &Car.Wet, &Car.Skid, &Car.Wind, &Car.Rattle, &Car.Hiss, &Car.Scrape })
		{
			Voice->Stop(0.3f);
		}
		return;
	}

	// ---- wheels, air and loose bolts
	const float Wet = Audio.GetWeather().Wetness;
	const bool bPaved = IsPaved(Now.Surface);
	const float Rolling = FMath::Clamp((Speed - 0.8f) / 22.f, 0.f, 1.f);
	DriveLoop(Audio, Car.Roll, TyreSound(Now.Surface), Around, Rolling * 1.3f, (0.62f + FMath::Clamp(Speed / 28.f, 0.f, 1.2f) * 0.6f) * Doppler);
	DriveLoop(Audio, Car.Wet, TEXT("tyre_wet"), Around, bPaved ? Rolling * Wet * 1.4f : 0.f, (0.8f + Speed * 0.01f) * Doppler);
	const float Slide = FMath::Clamp((Now.Skid - 0.2f) / 0.6f, 0.f, 1.f) * FMath::Clamp(Speed / 5.f, 0.f, 1.f);
	DriveLoop(Audio, Car.Skid, bPaved && Wet < 0.5f ? TEXT("skid_asphalt") : TEXT("skid_dirt"), Around, Slide, (0.88f + FMath::Clamp(Speed / 40.f, 0.f, 0.35f)) * Doppler);
	DriveLoop(Audio, Car.Wind, TEXT("wind_rush"), nullptr, bMine ? FMath::Pow(FMath::Clamp((Speed - 9.f) / 28.f, 0.f, 1.f), 1.4f) * 1.6f : 0.f, 0.75f + Speed * 0.012f);
	const float Worn = 1.f - Now.Health;
	DriveLoop(Audio, Car.Rattle, TEXT("rattle"), Around, Worn > 0.35f || !bPaved ? FMath::Clamp(Speed / 18.f, 0.f, 1.f) * FMath::Max(Worn - 0.15f, bPaved ? 0.f : 0.12f) : 0.f, 0.8f + Speed * 0.02f);
	// A wreck that burns has its fire, and one that has burnt out is silent
	DriveLoop(Audio, Car.Hiss, TEXT("engine_hiss"), At, Now.bWrecked ? 0.f : FMath::Clamp((Now.Heat - 0.82f) / 0.18f, 0.f, 1.f) * 1.4f, 1.f);

	// ---- a wall along the side
	Car.ScrapeIn -= DeltaTime;
	if (Car.ScrapeIn <= 0.f)
	{
		Car.ScrapeIn = 0.1f;
		const UPrimitiveComponent* Hull = Speed > 1.5f ? Cast<UPrimitiveComponent>(Pawn->GetRootComponent()) : nullptr;
		Car.bScrapes = false;
		if (Hull)
		{
			// A box at the height of the doors, a finger wider than the car.
			const FBox Box = Hull->CalcBounds(FTransform::Identity).GetBox();
			const FVector Half = Box.GetExtent();
			FCollisionQueryParams Query(SCENE_QUERY_STAT(BCAudioScrape), false, Pawn);
			TArray<AActor*> Aboard;
			Pawn->GetAttachedActors(Aboard, true, true);
			Query.AddIgnoredActors(Aboard);
			const FVector Centre = Pawn->GetActorTransform().TransformPosition(FVector(Box.GetCenter().X, Box.GetCenter().Y, FMath::Max(Box.GetCenter().Z, 75.0)));
			Car.bScrapes = Audio.GetWorld()->OverlapBlockingTestByChannel(Centre, Pawn->GetActorQuat(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(Half.X * 0.8, Half.Y + 4.0, 12.0)), Query);
		}
	}
	DriveLoop(Audio, Car.Scrape, TEXT("scrape_metal"), Around, Car.bScrapes ? FMath::GetMappedRangeValueClamped(FVector2f(1.5f, 14.f), FVector2f(0.6f, 1.9f), Speed) : 0.f, 0.85f + FMath::Clamp(Speed / 50.f, 0.f, 0.4f));
}

// What one hears follows the blow and never the damage. Cars forgive, so a wall at 25 km/h cost nothing and was silent, and a protected car could not be heard at all.
void FBCAudioCars::UpdateBlow(UBCAudioSubsystem& Audio, FCar& Car, const APawn& Pawn, bool bWrecked, bool bMine, float DeltaTime)
{
	const FVector Velocity = Pawn.GetVelocity();
	const FVector Place = Pawn.GetActorLocation();
	// What the brakes and tyres can do, m/s2
	constexpr float Brakes = 12.f;
	// As a picture from the net it goes in small jumps.
	const float Least = bMine || Pawn.HasAuthority() ? 0.9f : 1.8f;
	Car.QuietFor = FMath::Max(0.f, Car.QuietFor - DeltaTime);
	Car.Since += DeltaTime;
	if (bWrecked && !Car.bWreck)
	{
		// The explosion throws it about and is loud enough.
		Car.QuietFor = 1.5f;
	}
	Car.bWreck = bWrecked;
	// Put somewhere else, or only just here
	const double Way = FVector::Dist2D(Place, Car.Place);
	const bool bJumped = Way > FMath::Max(Velocity.Size2D(), Car.Velocity.Size2D()) * DeltaTime * 1.5 + 120.0;
	Car.Place = Place;
	const auto Begin = [&Car, &Velocity]
	{
		Car.Velocity = Velocity;
		Car.Since = 0.f;
		Car.Held = -1.f;
	};
	if (Car.Age <= 1.f || bJumped)
	{
		Begin();
		return;
	}
	if (Car.Held < 0.f)
	{
		const float Blow = static_cast<float>(FVector::Dist2D(Velocity, Car.Velocity)) * 0.01f - Brakes * Car.Since;
		if (Blow > Least && (Car.QuietFor <= 0.f || (Car.QuietFor < 0.25f && Blow > Car.LastBlow * 1.5f)))
		{
			Car.Held = 0.f;
			Car.Blow = Blow;
			Car.Before = Car.Velocity;
			Car.HeldAt = Place;
		}
		else if (Car.Since > 0.08f)
		{
			Begin();
		}
		return;
	}
	// A twentieth of a second longer: a crash can last for two or three pictures, and it is one sound with the strength of all of them.
	Car.Held += DeltaTime;
	Car.Blow = FMath::Max(Car.Blow, static_cast<float>(FVector::Dist2D(Velocity, Car.Before)) * 0.01f - Brakes * Car.Since);
	// The other one beside one's own can be pushed a moment before the two touch: it waits for what one's own has to say.
	const AActor* Mine = Audio.GetVehicle();
	const bool bBeside = !bMine && Mine && FVector::DistSquared(Mine->GetActorLocation(), Place) < FMath::Square(900.0);
	if (Car.Held < (bBeside ? 0.16f : 0.045f))
	{
		return;
	}
	// It really goes as it says? A car that changes hands between two machines says zero for a moment and rolls on.
	const double Gone = FVector::Dist2D(Place, Car.HeldAt) / FMath::Max(Car.Held, 0.001f);
	const bool bTrue = FMath::Abs(Gone - Velocity.Size2D()) * 0.01 < 1.5 + 0.5 * Car.Blow;
	const FVector Change = Velocity - Car.Before;
	const float Blow = Car.Blow;
	Begin();
	if (bTrue)
	{
		Car.QuietFor = 0.4f;
		Car.LastBlow = Blow;
		Crash(Audio, Pawn, Change, Blow, bMine);
	}
}

void FBCAudioCars::Crash(UBCAudioSubsystem& Audio, const APawn& Pawn, const FVector& Change, float Blow, bool bMine)
{
	const double Now = Audio.GetWorld()->GetTimeSeconds();
	const FVector Middle = Pawn.GetActorLocation() + FVector(0.0, 0.0, 70.0);
	if (!bMine && Now - CrashTime < 0.3 && FVector::Dist(CrashPlace, Middle) < 800.0)
	{
		// The other one of the two has told it.
		return;
	}
	CrashTime = Now;
	CrashPlace = Middle;
	// What stands there, against the change of speed
	FName Matter;
	const UPrimitiveComponent* Hull = Cast<UPrimitiveComponent>(Pawn.GetRootComponent());
	const double Long = Hull ? Hull->CalcBounds(FTransform::Identity).GetBox().GetExtent().X : 220.0;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCAudioCrash), true, &Pawn);
	TArray<AActor*> Aboard;
	Pawn.GetAttachedActors(Aboard, true, true);
	Query.AddIgnoredActors(Aboard);
	Query.bReturnPhysicalMaterial = true;
	FHitResult Hit;
	const FVector Towards = -Change.GetSafeNormal2D();
	FVector At = Middle + Towards * Long * 0.8;
	if (Audio.GetWorld()->SweepSingleByChannel(Hit, Middle, Middle + Towards * (Long + 90.0), FQuat::Identity, ECC_Vehicle, FCollisionShape::MakeSphere(28.f), Query) && !Hit.bStartPenetrating)
	{
		Matter = Cast<APawn>(Hit.GetActor()) ? FName(TEXT("metal")) : UBCAudioSubsystem::GetMatter(Hit);
	}
	// 10 km/h comes out at half, 40 at full and 70 at one and a half: one line through the three recordings, whatever the list says of each.
	const float Loud = FMath::Min(0.42f + 0.055f * Blow, 1.5f);
	const FName Sound = Blow < 4.5f ? TEXT("crash_light") : Blow < 10.f ? TEXT("crash_medium") : TEXT("crash_heavy");
	const auto Say = [&Audio, &At, bMine](FName What, float Wanted, float Pitch, float Delay)
	{
		const FBCSoundEntry* Entry = Audio.Find(What);
		const float Volume = Entry ? Wanted / FMath::Max(Entry->Volume, 0.05f) : 1.f;
		if (bMine)
		{
			Audio.EmitFlat(What, Volume, Pitch, Delay);
		}
		else
		{
			Audio.Emit(What, At, Volume, Pitch, Delay);
		}
	};
	Say(Sound, Loud, 1.f, 0.f);
	if (Blow > 1.5f)
	{
		if (Matter == TEXT("glass"))
		{
			Say(TEXT("glass_break"), Loud * 0.7f, 1.f, 0.f);
		}
		else if (Matter == TEXT("wood"))
		{
			// Boards, hollow and lower than under a bullet
			Say(TEXT("impact_wood"), Loud * 1.1f, 0.6f, 0.f);
		}
		else if (Matter == TEXT("stone") || Matter == TEXT("brick") || Matter == TEXT("plaster") || Matter == TEXT("asphalt"))
		{
			Say(TEXT("impact_stone"), Loud * 1.1f, 0.6f, 0.f);
		}
	}
	if (Blow > 6.f)
	{
		// What falls off and rolls away
		Say(TEXT("debris"), Loud * 0.35f, 1.f, 0.14f);
	}
	if (bMine)
	{
		// The engine, the street and the music step back for it.
		Audio.Duck(FMath::GetMappedRangeValueClamped(FVector2f(2.f, 14.f), FVector2f(0.1f, 0.5f), Blow), 0.5f);
		Audio.NoteCrash(Blow, Loud);
		// And the picture jolts in the same moment.
		if (IBCPlayerInterface* View = Cast<IBCPlayerInterface>(Audio.GetPlayer()))
		{
			View->AddCameraShake(FMath::GetMappedRangeValueClamped(FVector2f(1.5f, 16.f), FVector2f(0.12f, 0.6f), Blow));
		}
		if (Blow > 11.f)
		{
			Audio.Concuss(FMath::Min((Blow - 11.f) * 0.035f, 0.35f));
		}
	}
	UE_LOG(LogBCAudio, Verbose, TEXT("SOUND crash of %s: %.1f m/s, %s at %.2f, against %s"), *Pawn.GetName(), Blow, *Sound.ToString(), Loud, *Matter.ToString());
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
