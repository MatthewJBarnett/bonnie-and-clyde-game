#include "BCEnvironmentComponent.h"

#include "BCEnvironmentRig.h"
#include "BCEnvironmentTags.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Interfaces/BCCombatInterface.h"
#include "JsonObjectConverter.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Seconds over which forced weather that has no front fades in and out. */
	constexpr double ForcedRamp = 18.0;
	/** m/s, metres: fronts sent by a mission. */
	constexpr double ForcedSpeed = 15.0;
	constexpr double ForcedOverlap = 900.0;
	/** Seconds a forced front takes to roll away. */
	constexpr double ForcedLeave = 110.0;
	/** Seconds between chances of a flash in each storm. */
	constexpr double FlashSlot = 4.0;
	constexpr double FlashChance = 0.62;
	constexpr int32 MaxForcedStrikes = 4;

	/** The small town: no fronts, one weather for the whole sky. [TownGame] WeatherFronts, read when a world begins. */
	bool GWholeSky = false;
	/** Its first day, which stays dry. */
	int32 GFirstDay = 0;

	/** 0 to 1: how far the shower of a day in the small town has come, seldom and never on the first day. An hour to gather, an hour to go. */
	double TownShower(uint32 Seed, double Hours)
	{
		const int32 Day = FMath::FloorToInt32(Hours / 24.0);
		if (Day <= GFirstDay || BCClimate::Dice(Seed, static_cast<uint32>(Day), 0, 111) > 1.0 / 6.0)
		{
			return 0.0;
		}
		const double From = 12.0 + 4.0 * BCClimate::Dice(Seed, static_cast<uint32>(Day), 1, 111);
		const double Hour = Hours - Day * 24.0;
		return 0.85 * BCClimate::Smooth(From, From + 1.2, Hour) * BCClimate::Smooth(From + 4.5, From + 3.2, Hour);
	}

	double ForcedLead(EBCWeather Kind)
	{
		return Kind == EBCWeather::DustStorm ? 430.0 : 330.0;
	}
	bool ComesAsFront(const FBCForcedWeather& Weather)
	{
		return !GWholeSky && !Weather.bInstant && (Weather.Kind == EBCWeather::Rain || Weather.Kind == EBCWeather::Storm || Weather.Kind == EBCWeather::DustStorm);
	}
	uint8 PackShare(double Value)
	{
		// Steps of 1/51: small changes send nothing.
		return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value, 0.0, 1.0) * 51.0) * 5);
	}
	FName WeatherName(EBCWeather Kind)
	{
		static const FName Names[] = {TEXT("Clear"), TEXT("Cloudy"), TEXT("Rain"), TEXT("Storm"), TEXT("Fog"), TEXT("DustStorm"), TEXT("Heat"), TEXT("Snow")};
		return Names[FMath::Clamp(static_cast<int32>(Kind), 0, 7)];
	}
}

UBCEnvironmentComponent::UBCEnvironmentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
	Wetness.Init(0, GridSize * GridSize);
	Snow.Init(0, GridSize * GridSize);
	SettledDust.Init(0, GridSize * GridSize);
}

UBCEnvironmentComponent* UBCEnvironmentComponent::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCEnvironmentComponent>() : nullptr;
}

void UBCEnvironmentComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEnvironmentComponent, Seed, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEnvironmentComponent, Forced, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEnvironmentComponent, Strikes, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEnvironmentComponent, Wetness, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEnvironmentComponent, Snow, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCEnvironmentComponent, SettledDust, Params);
}

void UBCEnvironmentComponent::BeginPlay()
{
	Super::BeginPlay();

	bool bFronts = true;
	GConfig->GetBool(TEXT("TownGame"), TEXT("WeatherFronts"), bFronts, GGameIni);
	GConfig->GetInt(TEXT("TownGame"), TEXT("FirstDay"), GFirstDay, GGameIni);
	GWholeSky = !bFronts && BCTestMap::IsTownGame(GetWorld());

	if (GetOwner()->HasAuthority() && Seed == 0)
	{
		Seed = static_cast<uint32>(FMath::RandRange(1, MAX_int32 - 1));
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Seed, this);
	}

	UWorld* World = GetWorld();
	if (World && World->IsGameWorld() && World->GetNetMode() != NM_DedicatedServer)
	{
		// The map normally holds one; without it the game is still lit.
		if (TActorIterator<ABCEnvironmentRig> It(World); It)
		{
			Rig = *It;
		}
		if (!Rig.IsValid())
		{
			FActorSpawnParameters Spawn;
			Spawn.ObjectFlags |= RF_Transient;
			Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Rig = World->SpawnActor<ABCEnvironmentRig>(ABCEnvironmentRig::StaticClass(), FTransform::Identity, Spawn);
			bOwnsRig = Rig.IsValid();
		}
	}
}

void UBCEnvironmentComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bOwnsRig && Rig.IsValid() && Reason == EEndPlayReason::Destroyed)
	{
		Rig->Destroy();
	}
	Super::EndPlay(Reason);
}

void UBCEnvironmentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (GetOwner()->HasAuthority())
	{
		TickGround(DeltaTime);
		ServerWait -= DeltaTime;
		if (ServerWait <= 0.f)
		{
			ServerWait = 2.f;
			TickServer();
		}
	}
	TickLightning();
	LocalWait -= DeltaTime;
	if (LocalWait <= 0.f)
	{
		LocalWait = 0.25f;
		TickLocal();
	}
}

// ---------------------------------------------------------------- the moment

double UBCEnvironmentComponent::GetServerSeconds() const
{
	const AGameStateBase* State = Cast<AGameStateBase>(GetOwner());
	return State ? static_cast<double>(State->GetServerWorldTimeSeconds()) : 0.0;
}

double UBCEnvironmentComponent::GetHours() const
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	return State ? State->GetTotalHours() : 12.0;
}

double UBCEnvironmentComponent::GetTimeScale() const
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	return State ? static_cast<double>(State->TimeScale) : 60.0;
}

int32 UBCEnvironmentComponent::GetDateShift(double Hours) const
{
	const ABCGameState* State = Cast<ABCGameState>(GetOwner());
	const int32 Day = FMath::FloorToInt32(Hours / 24.0);
	return State ? State->GetDateOfDay(Day) - Day : 0;
}

void UBCEnvironmentComponent::PlanFor(int32 Day) const
{
	const int32 Shift = GetDateShift(Day * 24.0);
	if (PlanDay != Day || PlanSeed != Seed || PlanShift != Shift)
	{
		PlanDay = Day;
		PlanSeed = Seed;
		PlanShift = Shift;
		Plan.Reset();
		BCClimate::AddFronts(Seed, Day - 1, Plan, GetDateShift((Day - 1) * 24.0));
		BCClimate::AddFronts(Seed, Day, Plan, Shift);
	}
}

double UBCEnvironmentComponent::ForcedFinish() const
{
	return Forced.End < 0.0 ? TNumericLimits<double>::Max() : Forced.End + (ComesAsFront(Forced) ? ForcedLeave : ForcedRamp);
}

bool UBCEnvironmentComponent::ForcedAt(double ServerSeconds, FBCForcedNow& OutForced, FBCFrontNow& OutFront, bool& bOutFront) const
{
	bOutFront = false;
	const double Finish = ForcedFinish();
	if (Forced.Number == 0 || ServerSeconds < Forced.Start || ServerSeconds >= Finish)
	{
		OutForced = FBCForcedNow();
		return false;
	}
	const double Age = ServerSeconds - Forced.Start;
	const double Leaving = Forced.End < 0.0 ? 0.0 : FMath::Max(0.0, ServerSeconds - Forced.End);
	OutForced.bActive = true;
	OutForced.Kind = Forced.Kind;
	OutForced.bEverywhere = !ComesAsFront(Forced);
	OutForced.Weight = (Forced.bInstant ? 1.0 : BCClimate::Smooth(0.0, ForcedRamp, Age)) * (Forced.End < 0.0 ? 1.0 : BCClimate::Smooth(Finish, Finish - ForcedRamp, ServerSeconds));
	if (!OutForced.bEverywhere)
	{
		// It arrives, stands over the place, and moves on when its time is up.
		const double Lead = ForcedLead(Forced.Kind);
		const double Travel = FMath::Min(ForcedSpeed * Age, Lead + ForcedOverlap) + ForcedSpeed * Leaving - Lead;
		OutFront = FBCFrontNow();
		OutFront.Id = -static_cast<int32>(Forced.Number);
		OutFront.Kind = Forced.Kind;
		OutFront.DirX = Forced.DirX;
		OutFront.DirY = Forced.DirY;
		OutFront.X = Forced.PlaceX + Forced.DirX * Travel;
		OutFront.Y = Forced.PlaceY + Forced.DirY * Travel;
		OutFront.HalfWidth = Forced.Kind == EBCWeather::DustStorm ? 1700.0 : 2000.0;
		OutFront.Depth = Forced.Kind == EBCWeather::DustStorm ? 2200.0 : 2600.0;
		OutFront.Speed = Travel < ForcedOverlap ? ForcedSpeed : Leaving > 0.0 ? ForcedSpeed : 0.0;
		OutFront.Power = BCClimate::Smooth(0.0, 6.0, Age) * BCClimate::Smooth(ForcedLeave, ForcedLeave * 0.4, Leaving);
		bOutFront = true;
	}
	return true;
}

void UBCEnvironmentComponent::FindFronts(double Hours, double ServerSeconds, TArray<FBCFrontNow>& OutFronts, FBCForcedNow& OutForced) const
{
	OutFronts.Reset();
	FBCFrontNow Sent;
	bool bSent = false;
	ForcedAt(ServerSeconds, OutForced, Sent, bSent);
	if (GWholeSky)
	{
		// What a mission has sent goes first.
		if (const double Shower = OutForced.bActive ? 0.0 : TownShower(Seed, Hours); Shower > 0.0)
		{
			OutForced.bActive = true;
			OutForced.bEverywhere = true;
			OutForced.Kind = EBCWeather::Rain;
			OutForced.Weight = Shower;
		}
		return;
	}
	PlanFor(FMath::FloorToInt32(Hours / 24.0));
	for (const FBCPlannedFront& Planned : Plan)
	{
		FBCFrontNow Here;
		if (BCClimate::Locate(Planned, Hours, GetTimeScale(), Here))
		{
			Here.Power *= 1.0 - OutForced.Weight;
			Here.TornadoPower *= 1.0 - OutForced.Weight;
			if (Here.Power > 0.005)
			{
				OutFronts.Add(Here);
			}
		}
	}
	if (bSent)
	{
		OutFronts.Add(Sent);
	}
}

const UBCEnvironmentComponent::FMoment& UBCEnvironmentComponent::Now() const
{
	if (Moment.Frame != GFrameCounter)
	{
		Moment.Frame = GFrameCounter;
		FindFronts(GetHours(), GetServerSeconds(), Moment.Fronts, Moment.Forced);
		const ABCGameState* State = Cast<ABCGameState>(GetOwner());
		Moment.Sky = BCAlmanac::Compute(State ? State->GetDate() : FDateTime(1932, 3, 1, 12));
	}
	return Moment;
}

const FBCSkyState& UBCEnvironmentComponent::GetSky() const
{
	return Now().Sky;
}

const TArray<FBCFrontNow>& UBCEnvironmentComponent::GetActiveFronts() const
{
	return Now().Fronts;
}

void UBCEnvironmentComponent::SampleAir(const FVector& Location, FBCWeatherResult& Out) const
{
	const FMoment& This = Now();
	BCClimate::Sample(Seed, GetHours(), Location.X / 100.0, Location.Y / 100.0, This.Fronts, This.Forced, Out, GetDateShift(GetHours()));
}

void UBCEnvironmentComponent::SampleGround(const FVector& Location, double& OutWet, double& OutSnow, double& OutDust) const
{
	constexpr int32 Cells = GridSize * GridSize;
	if (Wetness.Num() != Cells || Snow.Num() != Cells || SettledDust.Num() != Cells)
	{
		OutWet = OutSnow = OutDust = 0.0;
		return;
	}
	const double Row = FMath::Clamp(Location.X / 100.0 / CellMetres + (GridSize - 1) * 0.5, 0.0, GridSize - 1.001);
	const double Column = FMath::Clamp(Location.Y / 100.0 / CellMetres + (GridSize - 1) * 0.5, 0.0, GridSize - 1.001);
	const int32 Row0 = FMath::FloorToInt32(Row);
	const int32 Column0 = FMath::FloorToInt32(Column);
	const auto Blend = [&](const TArray<uint8>& Grid)
	{
		const int32 First = Row0 * GridSize + Column0;
		const double South = FMath::Lerp(static_cast<double>(Grid[First]), static_cast<double>(Grid[First + 1]), Column - Column0);
		const double North = FMath::Lerp(static_cast<double>(Grid[First + GridSize]), static_cast<double>(Grid[First + GridSize + 1]), Column - Column0);
		return FMath::Lerp(South, North, Row - Row0) / 255.0;
	};
	OutWet = Blend(Wetness);
	OutSnow = Blend(Snow);
	OutDust = Blend(SettledDust);
}

FBCWeatherSample UBCEnvironmentComponent::SampleWeather(const FVector& Location) const
{
	FBCWeatherResult Result;
	SampleAir(Location, Result);
	double Wet = 0.0;
	double White = 0.0;
	double Soil = 0.0;
	SampleGround(Location, Wet, White, Soil);
	const FBCAir& Air = Result.Air;

	FBCWeatherSample Out;
	Out.Kind = Result.Kind;
	Out.Cloud = static_cast<float>(Air[EBCAir::Cloud]);
	Out.Rain = static_cast<float>(Air[EBCAir::Rain]);
	Out.Storm = static_cast<float>(Air[EBCAir::Storm]);
	Out.Dust = static_cast<float>(Air[EBCAir::Dust]);
	Out.Snowfall = static_cast<float>(Air[EBCAir::Snowfall]);
	Out.Mist = static_cast<float>(Air[EBCAir::Mist]);
	Out.Heat = static_cast<float>(Air[EBCAir::Heat]);
	Out.Smoke = static_cast<float>(Air[EBCAir::Smoke]);
	Out.Wetness = static_cast<float>(Wet);
	Out.SnowCover = static_cast<float>(White);
	Out.SettledDust = static_cast<float>(Soil);
	Out.Wind = FVector(Result.WindX, Result.WindY, 0.0) * Air[EBCAir::Wind] * 100.0;
	Out.Temperature = static_cast<float>(Air[EBCAir::Temperature]);

	const double Taken = BCClimate::Extinction(Air);
	const double Sight = 3.9 / Taken;
	Out.Extinction = static_cast<float>(Taken);
	Out.SightDistance = static_cast<float>(FMath::Clamp(Sight, 25.0, 6000.0) * 100.0);
	Out.Visibility = static_cast<float>(FMath::Clamp(FMath::Pow(Sight / 900.0, 0.6), 0.12, 1.0) * (1.0 - 0.2 * Air[EBCAir::Rain]) * (1.0 - 0.15 * Air[EBCAir::Snowfall]));
	Out.IceGrip = static_cast<float>(FMath::Clamp(1.0 - 0.38 * White - 0.07 * Air[EBCAir::Dust], 0.45, 1.0));
	Out.Grip = static_cast<float>(FMath::Clamp(Out.IceGrip - 0.2 * BCClimate::Smooth(0.0, 0.7, Wet) - 0.08 * Air[EBCAir::Rain], 0.45, 1.0));
	Out.Hearing = static_cast<float>(FMath::Clamp(1.0 - 0.35 * Air[EBCAir::Rain] - 0.2 * Air[EBCAir::Storm] * Air[EBCAir::Rain] - 0.55 * FMath::Square(Air[EBCAir::Dust]) - 0.15 * FMath::Clamp((Air[EBCAir::Wind] - 6.0) / 12.0, 0.0, 1.0), 0.3, 1.0));
	return Out;
}

bool UBCEnvironmentComponent::IsSheltered(const FVector& Location, const AActor* Ignore) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCSheltered), false, Ignore);
	return World->LineTraceTestByChannel(Location + FVector(0.0, 0.0, 60.0), Location + FVector(0.0, 0.0, 6000.0), ECC_Visibility, Query);
}

void UBCEnvironmentComponent::GetSunTimes(float& OutRise, float& OutSet) const
{
	OutRise = static_cast<float>(GetSky().Sunrise);
	OutSet = static_cast<float>(GetSky().Sunset);
}

float UBCEnvironmentComponent::GetOutdoorLux(const FVector& Location) const
{
	const FBCSkyState& Sky = GetSky();
	FBCWeatherResult Result;
	SampleAir(Location, Result);
	const double Moon = Sky.MoonAltitude > 0.0 ? BCAlmanac::MoonLux(Sky.MoonPhaseAngle) * Sky.Moon.Z * 0.75 : 0.0;
	// Air glow and stars are in the last term.
	return static_cast<float>((BCAlmanac::DaylightLux(Sky.SunAltitude) + Moon) * BCClimate::LightThrough(Result.Air) + 0.001);
}

void UBCEnvironmentComponent::GetFronts(TArray<FBCWeatherFront>& Out) const
{
	Out.Reset();
	for (const FBCFrontNow& Front : GetActiveFronts())
	{
		if (Front.Power < 0.05)
		{
			continue;
		}
		FBCWeatherFront& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = Front.Id;
		Entry.Kind = Front.Kind;
		Entry.Edge = FVector(Front.X, Front.Y, 0.0) * 100.0;
		Entry.Direction = FVector(Front.DirX, Front.DirY, 0.0);
		Entry.Speed = static_cast<float>(Front.Speed * 100.0);
		Entry.HalfWidth = static_cast<float>(Front.HalfWidth * 100.0);
		Entry.Depth = static_cast<float>(Front.Depth * 100.0);
		Entry.Strength = static_cast<float>(Front.Power);
	}
}

bool UBCEnvironmentComponent::GetTornado(FVector& OutPosition, float& OutStrength) const
{
	OutStrength = 0.f;
	for (const FBCFrontNow& Front : GetActiveFronts())
	{
		if (Front.bTornado && Front.TornadoPower > OutStrength)
		{
			OutStrength = static_cast<float>(Front.TornadoPower);
			OutPosition = FVector(Front.TornadoX * 100.0, Front.TornadoY * 100.0, 0.0);
		}
	}
	if (OutStrength > 0.02f)
	{
		OutPosition.Z = GroundHeight(OutPosition.X, OutPosition.Y);
		return true;
	}
	return false;
}

void UBCEnvironmentComponent::GetForecast(const FVector& Location, float Hours, TArray<FBCForecastEntry>& Out) const
{
	Out.Reset();
	const double Start = GetHours();
	const double StartSeconds = GetServerSeconds();
	const double Scale = FMath::Max(1.0, GetTimeScale());
	TArray<FBCFrontNow> Fronts;
	FBCForcedNow ForcedThen;
	for (double Ahead = 0.0; Ahead <= FMath::Min(Hours, 72.f); Ahead += 0.5)
	{
		FindFronts(Start + Ahead, StartSeconds + Ahead * 3600.0 / Scale, Fronts, ForcedThen);
		FBCWeatherResult Result;
		BCClimate::Sample(Seed, Start + Ahead, Location.X / 100.0, Location.Y / 100.0, Fronts, ForcedThen, Result, GetDateShift(Start + Ahead));
		if (Out.Num() == 0 || Out.Last().Kind != Result.Kind)
		{
			FBCForecastEntry& Entry = Out.AddDefaulted_GetRef();
			Entry.InHours = static_cast<float>(Ahead);
			Entry.Kind = Result.Kind;
			Entry.Temperature = static_cast<float>(Result.Air[EBCAir::Temperature]);
		}
	}
}

// ---------------------------------------------------------------- server

void UBCEnvironmentComponent::SetWeather(EBCWeather Kind, float Seconds, const FVector& Place, bool bInstant)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	const double Time = GetServerSeconds();
	Forced.Number = Forced.Number >= 250 ? 1 : Forced.Number + 1;
	Forced.Kind = Kind;
	Forced.bInstant = bInstant;
	Forced.PlaceX = static_cast<float>(Place.X / 100.0);
	Forced.PlaceY = static_cast<float>(Place.Y / 100.0);
	// Soil from the north, rain from the west.
	const float Angle = Kind == EBCWeather::DustStorm ? 172.f : 86.f;
	Forced.DirX = FMath::Cos(FMath::DegreesToRadians(Angle));
	Forced.DirY = FMath::Sin(FMath::DegreesToRadians(Angle));
	Forced.Start = Time;
	Forced.End = Seconds > 0.f ? Time + Seconds + (ComesAsFront(Forced) ? ForcedLead(Kind) / ForcedSpeed : 0.0) : -1.0;
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Forced, this);
	Moment.Frame = MAX_uint64;
	GetOwner()->ForceNetUpdate();
}

void UBCEnvironmentComponent::ClearWeather()
{
	if (GetOwner()->HasAuthority() && Forced.Number != 0)
	{
		const double Time = GetServerSeconds();
		if (Forced.End < 0.0 || Forced.End > Time)
		{
			Forced.End = Time;
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Forced, this);
			Moment.Frame = MAX_uint64;
			GetOwner()->ForceNetUpdate();
		}
	}
}

void UBCEnvironmentComponent::SkipToHour(float Hour)
{
	ABCGameState* State = Cast<ABCGameState>(GetOwner());
	if (State && State->HasAuthority() && FMath::IsFinite(Hour))
	{
		const float Wanted = FMath::Clamp(Hour, 0.f, 23.99f);
		State->SetClock(State->Day + (Wanted <= State->Hour ? 1 : 0), Wanted);
		Moment.Frame = MAX_uint64;
		GroundWait = 0.f;
	}
}

void UBCEnvironmentComponent::StrikeLightning(const FVector& Location)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (Strikes.Num() >= MaxForcedStrikes)
	{
		Strikes.RemoveAt(0);
	}
	FBCForcedStrike& Strike = Strikes.AddDefaulted_GetRef();
	Strike.Place = Location;
	// A moment ahead, so that it reaches every machine before it happens.
	Strike.Time = GetServerSeconds() + 0.3;
	Strike.Seed = FMath::Rand();
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Strikes, this);
	GetOwner()->ForceNetUpdate();
}

void UBCEnvironmentComponent::WriteRecord(FBCEnvironmentRecord& Out) const
{
	Out.Seed = static_cast<int32>(Seed);
	Out.Wetness = Wetness;
	Out.Snow = Snow;
	Out.Dust = SettledDust;
	Out.ForcedSecondsLeft = 0.f;
	const double Time = GetServerSeconds();
	if (Forced.Number != 0 && (Forced.End < 0.0 || Forced.End > Time))
	{
		Out.ForcedKind = Forced.Kind;
		Out.ForcedSecondsLeft = Forced.End < 0.0 ? -1.f : static_cast<float>(Forced.End - Time);
		Out.ForcedPlace = FVector(Forced.PlaceX, Forced.PlaceY, 0.0) * 100.0;
	}
}

void UBCEnvironmentComponent::ReadRecord(const FBCEnvironmentRecord& Record)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	if (Record.Seed != 0)
	{
		Seed = static_cast<uint32>(Record.Seed);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Seed, this);
	}
	constexpr int32 Cells = GridSize * GridSize;
	if (Record.Wetness.Num() == Cells && Record.Snow.Num() == Cells && Record.Dust.Num() == Cells)
	{
		Wetness = Record.Wetness;
		Snow = Record.Snow;
		SettledDust = Record.Dust;
		ExactGround.SetNumZeroed(Cells * 3);
		for (int32 Cell = 0; Cell < Cells; ++Cell)
		{
			ExactGround[Cell * 3] = Wetness[Cell] / 255.0;
			ExactGround[Cell * 3 + 1] = Snow[Cell] / 255.0;
			ExactGround[Cell * 3 + 2] = SettledDust[Cell] / 255.0;
		}
		GroundHours = GetHours();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Wetness, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Snow, this);
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, SettledDust, this);
	}
	if (Record.ForcedSecondsLeft != 0.f)
	{
		SetWeather(Record.ForcedKind, FMath::Max(0.f, Record.ForcedSecondsLeft), Record.ForcedPlace, true);
	}
	else if (Forced.Number != 0)
	{
		Forced = FBCForcedWeather();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Forced, this);
	}
	Moment.Frame = MAX_uint64;
}

FString UBCEnvironmentComponent::WriteSave() const
{
	FBCEnvironmentRecord Record;
	WriteRecord(Record);
	if (Record.ForcedSecondsLeft > 0.f)
	{
		// Steps of half a minute: the text should only change when something did.
		Record.ForcedSecondsLeft = FMath::CeilToFloat(Record.ForcedSecondsLeft / 30.f) * 30.f;
	}
	FString Text;
	FJsonObjectConverter::UStructToJsonObjectString(Record, Text, 0, 0, 0, nullptr, false);
	return Text;
}

void UBCEnvironmentComponent::ReadSave(const FString& Text, int32 Version)
{
	FBCEnvironmentRecord Record;
	if (!Text.IsEmpty() && FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Record, 0, 0))
	{
		ReadRecord(Record);
	}
}

void UBCEnvironmentComponent::TickGround(float DeltaTime)
{
	GroundWait -= DeltaTime;
	if (GroundWait > 0.f)
	{
		return;
	}
	constexpr float Interval = 2.f;
	GroundWait = Interval;
	constexpr int32 Cells = GridSize * GridSize;

	const double Hours = GetHours();
	double Elapsed = Hours - GroundHours;
	if (ExactGround.Num() != Cells * 3 || Elapsed < -0.01 || Elapsed > 24.0)
	{
		// The first time, or a jump: live through the last day.
		ExactGround.Init(0.0, Cells * 3);
		Elapsed = 24.0;
	}
	GroundHours = Hours;
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Elapsed / 0.5), 1, 48);
	double Minutes = Elapsed * 60.0 / Steps;
	if (Steps == 1 && Forced.Number != 0)
	{
		// Mission weather wets the ground at the usual speed even when the clock stands still.
		Minutes = FMath::Max(Minutes, static_cast<double>(Interval));
	}
	if (Minutes <= 0.0)
	{
		return;
	}

	const double Seconds = GetServerSeconds();
	const bool bSunUp = GetSky().SunAltitude > 0.0;
	TArray<FBCFrontNow> Fronts;
	FBCForcedNow ForcedThen;
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		const double Then = Hours - (Steps - 1 - Step) * Elapsed / Steps;
		FindFronts(Then, Seconds, Fronts, ForcedThen);
		const int32 Shift = GetDateShift(Then);
		const double HourThen = Then - FMath::FloorToDouble(Then / 24.0) * 24.0;
		const bool bLight = Steps == 1 ? bSunUp : HourThen > 6.5 && HourThen < 18.5;
		for (int32 Cell = 0; Cell < Cells; ++Cell)
		{
			const double X = (Cell / GridSize - (GridSize - 1) * 0.5) * CellMetres;
			const double Y = (Cell % GridSize - (GridSize - 1) * 0.5) * CellMetres;
			FBCWeatherResult Result;
			BCClimate::Sample(Seed, Then, X, Y, Fronts, ForcedThen, Result, Shift);
			BCClimate::StepGround(ExactGround[Cell * 3], ExactGround[Cell * 3 + 1], ExactGround[Cell * 3 + 2], Result.Air, bLight, Minutes);
		}
	}

	const auto Publish = [this](TArray<uint8>& Grid, int32 Channel)
	{
		bool bChanged = Grid.Num() != Cells;
		Grid.SetNumZeroed(Cells);
		for (int32 Cell = 0; Cell < Cells; ++Cell)
		{
			const uint8 Value = PackShare(ExactGround[Cell * 3 + Channel]);
			if (Grid[Cell] != Value)
			{
				Grid[Cell] = Value;
				bChanged = true;
			}
		}
		return bChanged;
	};
	if (Publish(Wetness, 0))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Wetness, this);
	}
	if (Publish(Snow, 1))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Snow, this);
	}
	if (Publish(SettledDust, 2))
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, SettledDust, this);
	}
}

void UBCEnvironmentComponent::PaceClock()
{
	constexpr double ByDay = 60.0;
	constexpr double AtDusk = 13.0;
	ABCGameState* State = Cast<ABCGameState>(GetOwner());
	// A clock that stands still, or races for a test, belongs to somebody else.
	if (!State || State->TimeScale < AtDusk - 0.5 || State->TimeScale > ByDay + 0.5)
	{
		return;
	}
	const double Altitude = GetSky().SunAltitude;
	const double Low = BCClimate::Smooth(12.0, 4.0, Altitude) * BCClimate::Smooth(-13.0, -10.0, Altitude);
	const double Wanted = FMath::Lerp(ByDay, AtDusk, Low);
	if (FMath::Abs(Wanted - State->TimeScale) > 2.0 || (Wanted != State->TimeScale && (Low <= 0.0 || Low >= 1.0)))
	{
		State->SetTimeScale(static_cast<float>(Wanted));
	}
}

void UBCEnvironmentComponent::TickServer()
{
	PaceClock();
	if (Forced.Number != 0 && GetServerSeconds() >= ForcedFinish())
	{
		Forced = FBCForcedWeather();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCEnvironmentComponent, Forced, this);
	}

	// People and fires take one weather for the whole map: the mean of what the players have.
	const AGameStateBase* State = Cast<AGameStateBase>(GetOwner());
	double Rain = 0.0;
	double Dust = 0.0;
	double Cold = 0.0;
	double Wet = 0.0;
	FVector Wind = FVector::ZeroVector;
	int32 Players = 0;
	for (const APlayerState* Player : State->PlayerArray)
	{
		if (const APawn* Pawn = Player ? ToRawPtr(Player->GetPawn()) : nullptr)
		{
			const FBCWeatherSample Here = SampleWeather(Pawn->GetActorLocation());
			Rain += FMath::Max(Here.Rain, Here.Snowfall * 0.6f);
			Dust += Here.Dust;
			Cold += FMath::Clamp((8.f - Here.Temperature) / 16.f, 0.f, 1.f);
			Wet += FMath::Max(Here.Wetness, Here.SnowCover);
			Wind += Here.Wind;
			++Players;
		}
	}
	if (Players == 0)
	{
		return;
	}
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		People->SetWeather(static_cast<float>(Rain / Players), static_cast<float>(Dust / Players), static_cast<float>(Cold / Players));
	}
	if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
	{
		Combat->SetWeather(static_cast<float>(Wet / Players), Wind / Players);
	}
}

// ---------------------------------------------------------------- lightning, from the seed and server time

double UBCEnvironmentComponent::GroundHeight(double X, double Y) const
{
	FHitResult Hit;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCWeatherGround), false);
	const UWorld* World = GetWorld();
	return World && World->LineTraceSingleByChannel(Hit, FVector(X, Y, 60000.0), FVector(X, Y, -30000.0), ECC_WorldStatic, Query) ? Hit.ImpactPoint.Z : 0.0;
}

void UBCEnvironmentComponent::TickLightning()
{
	const double Time = GetServerSeconds();
	if (LastLightning < 0.0 || Time < LastLightning - 1.0 || Time > LastLightning + 5.0)
	{
		LastLightning = Time;
		return;
	}
	if (Time <= LastLightning)
	{
		return;
	}
	const double From = LastLightning;
	LastLightning = Time;

	for (const FBCForcedStrike& Sent : Strikes)
	{
		if (Sent.Time > From && Sent.Time <= Time)
		{
			Flash({Sent.Place, true, Sent.Seed});
		}
	}

	const auto Storm = [&](uint32 Id, double Power, TFunctionRef<FVector2D(double, double)> Where)
	{
		for (int64 Slot = static_cast<int64>(FMath::FloorToDouble(From / FlashSlot)); Slot <= static_cast<int64>(FMath::FloorToDouble(Time / FlashSlot)); ++Slot)
		{
			const uint32 Number = static_cast<uint32>(Slot);
			const double At = (Slot + BCClimate::Dice(Seed, Number, Id, 71)) * FlashSlot;
			if (At <= From || At > Time || BCClimate::Dice(Seed, Number, Id, 72) > FlashChance * Power)
			{
				continue;
			}
			const FVector2D Place = Where(BCClimate::Dice(Seed, Number, Id, 73), BCClimate::Dice(Seed, Number, Id, 74)) * 100.0;
			FBCLightningStrike Strike;
			Strike.bToGround = BCClimate::Dice(Seed, Number, Id, 75) < 0.4;
			Strike.Seed = static_cast<int32>(Number * 31u + Id);
			Strike.Position = FVector(Place.X, Place.Y, Strike.bToGround ? GroundHeight(Place.X, Place.Y) : 140000.0);
			Flash(Strike);
		}
	};
	const FMoment& This = Now();
	for (const FBCFrontNow& Front : This.Fronts)
	{
		if (Front.Kind == EBCWeather::Storm && Front.Power > 0.2)
		{
			Storm(static_cast<uint32>(Front.Id), Front.Power, [&Front](double A, double B)
			{
				const double Behind = 100.0 + A * Front.Depth * 0.7;
				const double Aside = (B * 2.0 - 1.0) * Front.HalfWidth * 0.85;
				return FVector2D(Front.X - Front.DirX * Behind - Front.DirY * Aside, Front.Y - Front.DirY * Behind + Front.DirX * Aside);
			});
		}
	}
	if (This.Forced.bActive && This.Forced.bEverywhere && This.Forced.Kind == EBCWeather::Storm)
	{
		Storm(9999u, This.Forced.Weight, [this](double A, double B)
		{
			return FVector2D(Forced.PlaceX + (A * 2.0 - 1.0) * 2200.0, Forced.PlaceY + (B * 2.0 - 1.0) * 2200.0);
		});
	}
}

void UBCEnvironmentComponent::Flash(const FBCLightningStrike& Strike)
{
	FVector Listener;
	const bool bLocal = GetListener(Listener);
	const double Distance = bLocal ? FVector::Dist(Listener, Strike.Position) : 0.0;
	LightningEvent.Broadcast(Strike);
	Raise(BCEnvironmentTags::Lightning, Strike.bToGround ? TEXT("Ground") : TEXT("Cloud"), Strike.Position, static_cast<float>(Distance));
	if (bLocal)
	{
		FThunder& Sound = Thunder.AddDefaulted_GetRef();
		Sound.At = GetWorld()->GetTimeSeconds() + Distance / 34300.0;
		Sound.Strike = Strike;
	}
}

// ---------------------------------------------------------------- the player at this machine

bool UBCEnvironmentComponent::GetListener(FVector& OutLocation) const
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World && World->GetNetMode() != NM_DedicatedServer ? World->GetFirstPlayerController() : nullptr;
	if (!Player || !Player->IsLocalController() || !Player->PlayerCameraManager)
	{
		return false;
	}
	OutLocation = Player->PlayerCameraManager->GetCameraLocation();
	return true;
}

void UBCEnvironmentComponent::Raise(const FGameplayTag& Tag, FName Name, const FVector& Position, float Amount)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(Tag, GetOwner(), nullptr, Position, Name, Amount);
	}
}

void UBCEnvironmentComponent::TickLocal()
{
	FVector Listener;
	if (!GetListener(Listener))
	{
		return;
	}
	const double Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = Thunder.Num() - 1; Index >= 0; --Index)
	{
		if (Time >= Thunder[Index].At)
		{
			const FBCLightningStrike Strike = Thunder[Index].Strike;
			Thunder.RemoveAtSwap(Index);
			Raise(BCEnvironmentTags::Thunder, Strike.bToGround ? TEXT("Ground") : TEXT("Cloud"), Strike.Position, static_cast<float>(FVector::Dist(Listener, Strike.Position)));
		}
	}

	FBCWeatherResult Here;
	SampleAir(Listener, Here);
	if (!bLocalKnown || Here.Kind != LocalKind)
	{
		bLocalKnown = true;
		LocalKind = Here.Kind;
		Raise(BCEnvironmentTags::Changed, WeatherName(LocalKind), Listener, 0.f);
	}

	const double X = Listener.X / 100.0;
	const double Y = Listener.Y / 100.0;
	for (const FBCFrontNow& Front : GetActiveFronts())
	{
		const double Ahead = -Front.Behind(X, Y);
		if (Front.Kind == EBCWeather::DustStorm && Front.Power > 0.4 && Ahead > 60.0 && Ahead < 1500.0 && FMath::Abs(Front.Aside(X, Y)) < Front.HalfWidth && !Warned.Contains(Front.Id))
		{
			Warned.Add(Front.Id);
			const FVector Edge(X - Front.DirX * Ahead, Y - Front.DirY * Ahead, 0.0);
			Raise(BCEnvironmentTags::Warning, TEXT("DustStorm"), Edge * 100.0, static_cast<float>(Ahead / FMath::Max(1.0, Front.Speed)));
		}
		// Id + 0x40000000 keeps the twister apart from its storm.
		if (Front.bTornado && Front.TornadoPower > 0.5 && FMath::Square(Front.TornadoX - X) + FMath::Square(Front.TornadoY - Y) < FMath::Square(2600.0) && !Warned.Contains(Front.Id + 0x40000000))
		{
			Warned.Add(Front.Id + 0x40000000);
			Raise(BCEnvironmentTags::Warning, TEXT("Tornado"), FVector(Front.TornadoX, Front.TornadoY, 0.0) * 100.0, 0.f);
		}
	}
}

#if !UE_BUILD_SHIPPING
namespace
{
	void WeatherCommand(const TArray<FString>& Args, UWorld* World)
	{
		UBCEnvironmentComponent* Environment = World ? UBCEnvironmentComponent::Get(World) : nullptr;
		if (!Environment || !Environment->GetOwner()->HasAuthority())
		{
			UE_LOG(LogBC, Warning, TEXT("BC.Weather works on the host only"));
			return;
		}
		if (Args.Num() == 0 || Args[0] == TEXT("auto"))
		{
			Environment->ClearWeather();
			return;
		}
		FVector Place = FVector::ZeroVector;
		if (const APlayerController* Player = World->GetFirstPlayerController())
		{
			FRotator Unused;
			Player->GetPlayerViewPoint(Place, Unused);
		}
		if (Args[0] == TEXT("strike"))
		{
			Environment->StrikeLightning(Place + FVector(30000.0, 0.0, 0.0));
			return;
		}
		const int64 Kind = StaticEnum<EBCWeather>()->GetValueByNameString(Args[0]);
		if (Kind == INDEX_NONE)
		{
			UE_LOG(LogBC, Warning, TEXT("Weather: Clear Cloudy Rain Storm Fog DustStorm Heat Snow, or auto, or strike"));
			return;
		}
		Environment->SetWeather(static_cast<EBCWeather>(Kind), Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 0.f, Place, Args.IsValidIndex(2) && Args[2] == TEXT("now"));
	}
	FAutoConsoleCommandWithWorldAndArgs WeatherConsoleCommand(TEXT("BC.Weather"), TEXT("BC.Weather <kind> <seconds> [now]: sends weather to the host. BC.Weather auto: back to the season. BC.Weather strike: lightning."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WeatherCommand));
}
#endif
