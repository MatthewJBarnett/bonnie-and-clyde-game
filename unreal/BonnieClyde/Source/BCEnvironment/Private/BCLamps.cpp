#include "BCLamps.h"

#include "BCCsv.h"
#include "BCClimate.h"
#include "BCEnvironmentComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Stats/Stats.h"

namespace
{
	const FLinearColor Plain(1.f, 1.f, 1.f);

	/** Lumens after General Electric and Westinghouse lists of 1930 to 1934 and later measurements of lanterns and neon. */
	const FBCLampSpec LampTable[] = {
		// id, lumens, kelvin, radius, length, reach, flicker, electric, colour
		{TEXT("candle"), 12.f, 1850.f, 0.8f, 0.f, 350.f, 0.7f, false, Plain},
		{TEXT("lantern"), 90.f, 1900.f, 1.5f, 0.f, 900.f, 0.25f, false, Plain},
		{TEXT("lamp_mantle"), 700.f, 2750.f, 2.5f, 0.f, 1800.f, 0.05f, false, Plain},
		{TEXT("lamp_gasoline"), 2800.f, 3000.f, 3.f, 0.f, 3500.f, 0.08f, false, Plain},
		{TEXT("carbide"), 60.f, 2400.f, 0.8f, 0.f, 1200.f, 0.2f, false, Plain},
		{TEXT("fireplace"), 600.f, 1800.f, 14.f, 0.f, 1400.f, 1.f, false, Plain},
		{TEXT("campfire"), 1500.f, 1750.f, 20.f, 0.f, 2500.f, 1.f, false, Plain},
		{TEXT("oil_barrel_fire"), 2500.f, 1800.f, 25.f, 0.f, 3000.f, 1.f, false, Plain},
		{TEXT("gas_flare"), 90000.f, 1950.f, 90.f, 0.f, 14000.f, 0.8f, false, Plain},
		{TEXT("bulb_25"), 235.f, 2500.f, 2.5f, 0.f, 1000.f, 0.f, true, Plain},
		{TEXT("bulb_40"), 420.f, 2600.f, 3.f, 0.f, 1300.f, 0.f, true, Plain},
		{TEXT("bulb_60"), 700.f, 2700.f, 3.f, 0.f, 1700.f, 0.f, true, Plain},
		{TEXT("bulb_100"), 1400.f, 2750.f, 3.5f, 0.f, 2200.f, 0.f, true, Plain},
		{TEXT("bulb_150"), 2300.f, 2800.f, 4.f, 0.f, 2800.f, 0.f, true, Plain},
		{TEXT("globe_300"), 4300.f, 2850.f, 18.f, 0.f, 3600.f, 0.f, true, Plain},
		{TEXT("flood_500"), 9000.f, 2950.f, 15.f, 0.f, 5500.f, 0.f, true, Plain},
		{TEXT("street_1000"), 1000.f, 2650.f, 6.f, 0.f, 3000.f, 0.f, true, Plain},
		{TEXT("street_2500"), 2500.f, 2750.f, 18.f, 0.f, 4000.f, 0.f, true, Plain},
		{TEXT("street_4000"), 4000.f, 2800.f, 20.f, 0.f, 5000.f, 0.f, true, Plain},
		{TEXT("street_6000"), 6000.f, 2850.f, 22.f, 0.f, 6000.f, 0.f, true, Plain},
		{TEXT("marquee_bulb"), 75.f, 2400.f, 2.f, 0.f, 500.f, 0.f, true, Plain},
		{TEXT("neon_red"), 300.f, 6500.f, 0.8f, 100.f, 1200.f, 0.f, true, FLinearColor(1.f, 0.085f, 0.03f)},
		{TEXT("neon_blue"), 150.f, 6500.f, 0.8f, 100.f, 1000.f, 0.f, true, FLinearColor(0.13f, 0.32f, 1.f)},
		{TEXT("neon_green"), 220.f, 6500.f, 0.8f, 100.f, 1100.f, 0.f, true, FLinearColor(0.10f, 1.f, 0.30f)},
		{TEXT("headlamp"), 400.f, 2800.f, 9.f, 0.f, 16000.f, 0.f, false, Plain},
		{TEXT("tail_lamp"), 10.f, 2400.f, 3.f, 0.f, 500.f, 0.f, false, FLinearColor(1.f, 0.02f, 0.01f)},
		{TEXT("spot_lamp"), 420.f, 2850.f, 7.f, 0.f, 20000.f, 0.f, false, Plain},
		{TEXT("searchlight"), 20000.f, 3000.f, 25.f, 0.f, 60000.f, 0.f, true, Plain},
		{TEXT("locomotive"), 3500.f, 2900.f, 20.f, 0.f, 40000.f, 0.f, false, Plain},
		{TEXT("signal_red"), 25.f, 2400.f, 6.f, 0.f, 800.f, 0.f, false, FLinearColor(1.f, 0.03f, 0.01f)},
	};

	/** Metres around a strike to the ground in which the power fails. */
	constexpr double PowerCutReach = 420.0;
	constexpr double FlickerReach = 6000.0;
}

TArrayView<const FBCLampSpec> BCLamps::All()
{
	return MakeArrayView(LampTable);
}

const FBCLampSpec* BCLamps::Find(FName Id)
{
	static const TMap<FName, const FBCLampSpec*> ById = []()
	{
		TMap<FName, const FBCLampSpec*> Made;
		for (const FBCLampSpec& Spec : LampTable)
		{
			Made.Add(FName(Spec.Id), &Spec);
		}
		return Made;
	}();
	const FBCLampSpec* const* Found = ById.Find(Id);
	return Found ? *Found : nullptr;
}

void BCLamps::Apply(UPointLightComponent* Light, FName Id, float Dim)
{
	const FBCLampSpec* Spec = Find(Id);
	if (!Light || !Spec)
	{
		return;
	}
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(Spec->Lumens * Dim);
	Light->SetUseTemperature(true);
	Light->SetTemperature(Spec->Kelvin);
	Light->SetLightColor(Spec->Colour);
	Light->SetSourceRadius(Spec->Radius);
	Light->SetSourceLength(Spec->Length);
	Light->SetAttenuationRadius(Spec->Reach);
}

// ---------------------------------------------------------------- one lamp

UBCLampComponent::UBCLampComponent()
{
	bUseInverseSquaredFalloff = true;
	IntensityUnits = ELightUnits::Lumens;
	Intensity = 700.f;
	// Room lamps must not be paid for across the whole map.
	MaxDrawDistance = 22000.f;
	MaxDistanceFadeRange = 4000.f;
}

void UBCLampComponent::OnRegister()
{
	Super::OnRegister();
	if (const FBCLampSpec* Spec = BCLamps::Find(Lamp))
	{
		BCLamps::Apply(this, Lamp, Dim * Glow);
		FullIntensity = Spec->Lumens * Dim;
		FlickerShare = Spec->Flicker;
		bElectric = Spec->bElectric;
	}
	else
	{
		FullIntensity = Intensity;
	}
	// The same on every machine: from where it hangs.
	const FVector Place = GetComponentLocation();
	Habit = static_cast<float>(BCClimate::Dice(3, static_cast<uint32>(FMath::RoundToInt32(Place.X * 0.1)), static_cast<uint32>(FMath::RoundToInt32(Place.Y * 0.1)), static_cast<uint32>(FMath::RoundToInt32(Place.Z * 0.1))));
}

void UBCLampComponent::BeginPlay()
{
	Super::BeginPlay();
	SetGlow(0.f);
	if (UBCLampSubsystem* Subsystem = GetWorld() ? GetWorld()->GetSubsystem<UBCLampSubsystem>() : nullptr)
	{
		Subsystem->Add(this);
	}
}

void UBCLampComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCLampSubsystem* Subsystem = GetWorld() ? GetWorld()->GetSubsystem<UBCLampSubsystem>() : nullptr)
	{
		Subsystem->Remove(this);
	}
	Super::EndPlay(Reason);
}

void UBCLampComponent::SetSwitch(bool bOn)
{
	bSwitch = bOn;
}

void UBCLampComponent::SetBroken(bool bNewBroken)
{
	bBroken = bNewBroken;
	if (bBroken)
	{
		SetGlow(0.f);
	}
}

void UBCLampComponent::SetGlow(float NewGlow)
{
	const bool bNewLit = NewGlow > 0.001f;
	if (FMath::IsNearlyEqual(NewGlow, Glow, 0.004f) && bNewLit == bLit)
	{
		return;
	}
	Glow = NewGlow;
	SetIntensity(FullIntensity * Glow);
	if (bNewLit != bLit)
	{
		bLit = bNewLit;
		SetVisibility(bLit);
		OnLit.Broadcast(this);
	}
}

// ---------------------------------------------------------------- all lamps

bool UBCLampSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCLampSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCLampSubsystem, STATGROUP_Tickables);
}

void UBCLampSubsystem::Deinitialize()
{
	if (UBCEnvironmentComponent* Environment = Listening.Get())
	{
		Environment->OnLightning().Remove(LightningHandle);
	}
	Lamps.Reset();
	Super::Deinitialize();
}

void UBCLampSubsystem::Add(UBCLampComponent* Lamp)
{
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		Lamps.AddUnique(Lamp);
	}
}

void UBCLampSubsystem::Remove(UBCLampComponent* Lamp)
{
	Lamps.RemoveSwap(Lamp);
}

bool UBCLampSubsystem::WantsLight(const UBCLampComponent& Lamp, const UBCEnvironmentComponent& Environment) const
{
	const double Hour = FMath::Fmod(Environment.GetHours(), 24.0);
	const double Habit = Lamp.Habit;
	// Somebody throws the switch at 250 lux, give or take: half an hour after a clear sunset, or in the middle of a dark storm.
	const bool bDark = Environment.GetOutdoorLux(Lamp.GetComponentLocation()) < 60.0 + 380.0 * Habit;
	switch (Lamp.LitWhen)
	{
	case EBCLampTime::Always:
		return true;
	case EBCLampTime::WhenDark:
		return bDark;
	case EBCLampTime::Evening:
	{
		const double Bed = 20.8 + 2.6 * Habit;
		const double Up = 4.8 + 1.6 * Habit;
		return bDark && Hour > Up && Hour < Bed;
	}
	case EBCLampTime::OpenHours:
		return bDark && Hour > 7.0 + 0.8 * Habit && Hour < 18.5 + 3.0 * Habit;
	case EBCLampTime::Switched:
		return true;
	default:
		return bDark;
	}
}

void UBCLampSubsystem::OnLightning(const FBCLightningStrike& Strike)
{
	if (!Strike.bToGround)
	{
		return;
	}
	const uint32 Seed = static_cast<uint32>(Strike.Seed);
	if (BCClimate::Dice(Seed, 40) > 0.5)
	{
		return;
	}
	// A dip or a real cut, the same for everybody.
	const double Seconds = BCClimate::Dice(Seed, 41) < 0.6 ? 0.25 + 0.6 * BCClimate::Dice(Seed, 42) : 3.0 + 14.0 * BCClimate::Dice(Seed, 42);
	const double Until = GetWorld()->GetTimeSeconds() + Seconds;
	for (UBCLampComponent* Lamp : Lamps)
	{
		if (Lamp && Lamp->bElectric && FVector::DistSquared2D(Lamp->GetComponentLocation(), Strike.Position) < FMath::Square(PowerCutReach * 100.0))
		{
			Lamp->DarkUntil = Until;
			Lamp->SetGlow(0.f);
		}
	}
}

void UBCLampSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Lamps);
	Super::Tick(DeltaTime);
	UBCEnvironmentComponent* Environment = UBCEnvironmentComponent::Get(this);
	if (!Environment || Lamps.Num() == 0)
	{
		return;
	}
	if (Listening.Get() != Environment)
	{
		Listening = Environment;
		LightningHandle = Environment->OnLightning().AddUObject(this, &UBCLampSubsystem::OnLightning);
	}
	const double Time = GetWorld()->GetTimeSeconds();
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;

	// Everybody is asked once in about a second.
	const int32 Turn = FMath::Clamp(Lamps.Num() / 60 + 1, 1, 200);
	for (int32 Count = 0; Count < Turn; ++Count)
	{
		Next = Next + 1 < Lamps.Num() ? Next + 1 : 0;
		UBCLampComponent* Lamp = Lamps[Next];
		if (!Lamp)
		{
			continue;
		}
		const bool bWanted = !Lamp->bBroken && Lamp->bSwitch && Time >= Lamp->DarkUntil && WantsLight(*Lamp, *Environment);
		if (bWanted != Lamp->bLit)
		{
			Lamp->SetGlow(bWanted ? 1.f : 0.f);
		}
	}

	for (UBCLampComponent* Lamp : Lamps)
	{
		if (Lamp && Lamp->bLit && Lamp->FlickerShare > 0.f && FVector::DistSquared(Lamp->GetComponentLocation(), Eye) < FMath::Square(FlickerReach))
		{
			// Three slow waves that never line up; a flame also jumps now and then.
			const double Phase = Time + Lamp->Habit * 100.0;
			const double Wave = 0.5 * FMath::Sin(Phase * 7.3) + 0.3 * FMath::Sin(Phase * 13.7 + 1.0) + 0.2 * FMath::Sin(Phase * 23.1 + 2.0);
			const double Jump = BCClimate::Dice(77, static_cast<uint32>(FMath::FloorToInt32(Phase * 9.0)));
			Lamp->SetGlow(static_cast<float>(1.0 + Lamp->FlickerShare * (0.16 * Wave - (Jump > 0.9 ? 0.18 : 0.0))));
		}
	}
}
