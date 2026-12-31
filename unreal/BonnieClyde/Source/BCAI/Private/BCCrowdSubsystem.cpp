#include "BCCrowdSubsystem.h"

#include "BCCsv.h"
#include "Animation/AnimBank.h"
#include "BCAISettings.h"
#include "BCAIWorldComponent.h"
#include "BCBrainComponent.h"
#include "BCCrowdFragments.h"
#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCSight.h"
#include "BCTestMap.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedSkinnedMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "MassArchetypeTypes.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassExecutionContext.h"

namespace
{
	/** cm/s of the walk of the crowd at rate 1, and the rates of its variants. The same numbers as WALK_RATES in Content/Python/bc/ai.py. */
	constexpr float BCCrowdStep = 150.f;
	constexpr float BCCrowdWalks[] = { 0.8f, 0.87f, 0.94f, 1.01f };
	static_assert(UE_ARRAY_COUNT(BCCrowdWalks) == BCCrowdVariants, "One rate for each variant");

	/** Banks from before have fewer clips. */
	int32 BCCrowdEntry(int32 Clip, int32 Known)
	{
		return Clip < Known ? Clip : static_cast<int32>(Clip == static_cast<int32>(EBCCrowdClip::Step) ? EBCCrowdClip::Walk : Clip == static_cast<int32>(EBCCrowdClip::SitDown) ? EBCCrowdClip::Sit : EBCCrowdClip::Idle);
	}

	constexpr double GridSize = 2000.0;

	FIntPoint GridCell(const FVector& Position)
	{
		return FIntPoint(FMath::FloorToInt32(Position.X / GridSize), FMath::FloorToInt32(Position.Y / GridSize));
	}

	/** 1 inside From..To hours, falling to 0 over an hour on both sides. Works across midnight. */
	float InHours(float Hour, float From, float To)
	{
		const float Middle = From <= To ? (From + To) * 0.5f : FMath::Fmod((From + To + 24.f) * 0.5f, 24.f);
		const float Half = (From <= To ? To - From : To + 24.f - From) * 0.5f;
		float Away = FMath::Abs(Hour - Middle);
		Away = FMath::Min(Away, 24.f - Away);
		return FMath::Clamp(Half + 1.f - Away, 0.f, 1.f);
	}

	float DoorAppeal(EBCDoorKind Kind, EBCRoutine Routine, float Hour)
	{
		switch (Kind)
		{
		case EBCDoorKind::Home: return 0.25f + 1.6f * InHours(Hour, 18.f, 23.f) + (Routine == EBCRoutine::Homebody ? 0.8f : 0.f);
		case EBCDoorKind::Work: return Routine == EBCRoutine::Worker ? 0.2f + 2.2f * InHours(Hour, 7.f, 9.f) + 1.4f * InHours(Hour, 12.f, 14.f) : 0.15f;
		case EBCDoorKind::Shop: return (Routine == EBCRoutine::Shopper ? 1.8f : 0.6f) * InHours(Hour, 9.f, 18.f);
		case EBCDoorKind::Food: return 0.3f + 1.3f * FMath::Max3(InHours(Hour, 7.f, 8.f), InHours(Hour, 12.f, 13.f), InHours(Hour, 18.f, 20.f));
		case EBCDoorKind::Night: return (Routine == EBCRoutine::NightOwl ? 3.5f : 0.8f) * InHours(Hour, 20.f, 2.f);
		case EBCDoorKind::Church: return 0.7f * InHours(Hour, 9.f, 11.f) + 0.1f;
		case EBCDoorKind::Bank: return 0.6f * InHours(Hour, 10.f, 15.f);
		case EBCDoorKind::Station: return 0.8f * InHours(Hour, 6.f, 22.f);
		case EBCDoorKind::Law: return 0.15f;
		default: return Routine == EBCRoutine::Loafer ? 0.8f : 0.2f;
		}
	}
}

bool UBCCrowdSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBCCrowdSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency(UMassEntitySubsystem::StaticClass());
	Collection.InitializeDependency(UBCLaneGraphSubsystem::StaticClass());
}

void UBCCrowdSubsystem::Deinitialize()
{
	Query.Reset();
	Residents.Reset();
	Trips.Reset();
	Entities.Reset();
	Super::Deinitialize();
}

TStatId UBCCrowdSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCCrowdSubsystem, STATGROUP_Tickables);
}

bool UBCCrowdSubsystem::IsServer() const
{
	return GetWorld()->GetNetMode() != NM_Client;
}

void UBCCrowdSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Crowd);
	Super::Tick(DeltaTime);
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	if (!GameState || !Shared || !Graph || !Graph->IsReady())
	{
		return;
	}

	const double ServerTime = GameState->GetServerWorldTimeSeconds();
	Time += DeltaTime;
	const double Error = ServerTime - Time;
	if (!bTimeKnown || FMath::Abs(Error) > 1.0)
	{
		Time = ServerTime;
		bTimeKnown = true;
	}
	else
	{
		Time += Error * FMath::Min(1.0, DeltaTime * 0.5);
	}
	++Frame;

	if (IsServer())
	{
		if (!Shared->HasStreets())
		{
			Shared->StartStreets(Graph->GetTowns().Num(), Graph->GetChecksum());
		}
		WriteStreets();
	}
	else if (!Shared->HasStreets())
	{
		return;
	}
	else if (!bChecksumChecked)
	{
		bChecksumChecked = true;
		if (Shared->GetServerChecksum() != Graph->GetChecksum())
		{
			UE_LOG(LogBCAI, Error, TEXT("This machine built other streets than the host (%08x, host %08x). Crowds will not match: are both on the same version?"), Graph->GetChecksum(), Shared->GetServerChecksum());
		}
	}
	if (!bPopulated)
	{
		Populate();
	}

	// At the start everybody gets a walk at once, behind the loading picture. Later they would step out of nothing in the middle of theirs.
	PlanTrips(bFirstRound ? UBCAISettings::Get().PlanMilliseconds : 25.f);
	RefreshHidden();
	MoveEntities(DeltaTime);
	if (IsServer())
	{
		GridTimer -= DeltaTime;
		if (GridTimer <= 0.f)
		{
			GridTimer = 0.2f;
			UpdateGrid();
		}
		PromoteTimer -= DeltaTime;
		if (PromoteTimer <= 0.f)
		{
			// One person at a time and three times as often: each is a character with a controller and all their clothes.
			PromoteTimer = 0.08f;
			UpdatePromotions();
		}
	}
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		UpdateVisuals(DeltaTime);
	}
}

// ---- who lives here

int32 UBCCrowdSubsystem::PickLook(uint32 Seed, int32 Town, bool bFemale) const
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const TArray<FBCTown>& Towns = Graph->GetTowns();
	const bool bCountry = Town == Towns.Num() - 1;
	const int32 Axis = Towns[Town].bCity ? 0 : bCountry ? 2 : 1;
	double Total = 0.0;
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		double Aim = BCAI::Hash01(Seed, 21) * Total;
		Total = 0.0;
		for (int32 Index = 0; Index < Population->Looks.Num(); ++Index)
		{
			const FBCPersonLook& Look = Population->Looks[Index];
			if (Look.bFemale != bFemale || Look.CrowdShare[Axis] <= 0.0)
			{
				continue;
			}
			Total += Look.CrowdShare[Axis];
			Aim -= Look.CrowdShare[Axis];
			if (Pass == 1 && Aim < 0.0)
			{
				return Index;
			}
		}
	}
	return 0;
}

void UBCCrowdSubsystem::AddResidents(int32 Town, int32 Count)
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const FBCTown& Place = Graph->GetTowns()[Town];
	const TArray<FBCDoor>& Doors = Graph->GetDoors();
	// In the small game only the doors near its places: the rest of Dallas has no ground there. From the data, so that every machine finds the same.
	TArray<FVector> Places;
	const UBCDataSubsystem* Data = BCTestMap::IsTownGame(GetWorld()) ? UBCDataSubsystem::Get(this) : nullptr;
	if (Data)
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			if (Pair.Value.Radius <= 0.f && BCTestMap::IsPlaceHere(GetWorld(), Pair.Key))
			{
				Places.Add(Pair.Value.Position);
			}
		}
	}
	const auto IsHere = [&Places, &Doors](int32 Door)
	{
		return Places.IsEmpty() || Places.ContainsByPredicate([&](const FVector& Spot) { return FVector::DistSquared2D(Spot, Doors[Door].Position) < FMath::Square(20000.0); });
	};
	const TArray<int32> Homes = Place.Doors.FilterByPredicate(IsHere);
	if (Homes.Num() < 2)
	{
		return;
	}
	const bool bCountry = Town == Graph->GetTowns().Num() - 1;
	const bool bCity = Place.bCity;
	// The places to stay in this town. Each belongs to one person, so that nobody ever sits on somebody's lap.
	const TArray<FBCStreetSpot>& Spots = Graph->GetSpots();
	TArray<int32> Stays;
	TArray<int32> Corners;
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const FBCStreetSpot& Spot = Spots[Index];
		const bool bHere = Places.IsEmpty() || Places.ContainsByPredicate([&Spot](const FVector& Near) { return FVector::DistSquared2D(Near, Spot.Place.Position) < FMath::Square(20000.0); });
		if (Spot.Place.Link == INDEX_NONE || Spot.Place.Town != Town || !bHere)
		{
			continue;
		}
		if (Spot.Kind != EBCSpotKind::Talk)
		{
			Stays.Add(Index);
		}
		else if (Spot.Mate > Index && Spots.IsValidIndex(Spot.Mate))
		{
			Corners.Add(Index);
		}
	}
	if (!Places.IsEmpty())
	{
		Count = FMath::Min(FMath::CeilToInt32(static_cast<float>(Count) * Homes.Num() / Place.Doors.Num()), 700);
	}
	for (int32 Number = 0; Number < Count; ++Number)
	{
		FBCResident Resident;
		Resident.Seed = BCAI::Hash(Town * 7919 + 13, Number);
		Resident.Town = Town;
		const float Roll = BCAI::Hash01(Resident.Seed, 4);
		Resident.Routine = Roll < 0.42f ? EBCRoutine::Worker : Roll < 0.65f ? EBCRoutine::Shopper : Roll < 0.77f ? EBCRoutine::Homebody : Roll < 0.89f ? EBCRoutine::NightOwl : EBCRoutine::Loafer;
		Resident.Look = PickLook(Resident.Seed, Town, BCAI::Hash01(Resident.Seed, 5) < 0.45f);
		// In a small town the ways are short, and the street follows the hour more closely.
		Resident.Period = bCity || bCountry ? BCAI::HashRange(Resident.Seed, 6, 190.f, 400.f) : BCAI::HashRange(Resident.Seed, 6, 140.f, 250.f);
		Resident.Phase = BCAI::Hash01(Resident.Seed, 7) * Resident.Period;
		// As fast as one of the four walks of the crowd carries somebody of this height, or the feet would slide.
		Resident.WalkSpeed = BCCrowdStep * BCCrowdWalks[BCAI::Hash(Resident.Seed, 8) % BCCrowdVariants] * BCAI::HashRange(Resident.Seed, 41, 0.95f, 1.05f);

		// Every fourth person walks with the one before, on the same trips.
		const int32 Before = Residents.Num() - 1;
		if (Number % 4 == 3 && Residents.IsValidIndex(Before) && Residents[Before].Town == Town && Residents[Before].Friend == INDEX_NONE)
		{
			const FBCResident Leader = Residents[Before];
			Resident.Friend = Before;
			Resident.Period = Leader.Period;
			Resident.Phase = Leader.Phase;
			Resident.WalkSpeed = Leader.WalkSpeed;
			Resident.Routine = Leader.Routine;
			Resident.Doors = Leader.Doors;
			Resident.Spot = Leader.Spot != INDEX_NONE ? Spots[Leader.Spot].Mate : INDEX_NONE;
			Residents.Add(MoveTemp(Resident));
			continue;
		}

		const int32 Home = Homes[BCAI::Hash(Resident.Seed, 9) % Homes.Num()];
		Resident.Doors.Add(Home);
		// Those who are followed by a friend get a corner for two, the others a bench, a wall or a door of their own, all within 90 m.
		TArray<int32>& Left = Number % 4 == 2 && Number + 1 < Count ? Corners : Stays;
		for (int32 Try = 0; Try < 12 && Left.Num() > 0 && Resident.Spot == INDEX_NONE; ++Try)
		{
			const int32 Pick = BCAI::Hash(Resident.Seed, 300 + Try) % Left.Num();
			if (FVector::DistSquared2D(Spots[Left[Pick]].Place.Position, Doors[Home].Position) < FMath::Square(9000.0))
			{
				Resident.Spot = Left[Pick];
				Left.RemoveAtSwap(Pick);
			}
		}
		// Ordinary doors close by, and the lively ones a bit further off.
		for (int32 Try = 0; Try < 60 && Resident.Doors.Num() < 7; ++Try)
		{
			const int32 Door = Homes[BCAI::Hash(Resident.Seed, 100 + Try) % Homes.Num()];
			if (FVector::DistSquared2D(Doors[Door].Position, Doors[Home].Position) < FMath::Square(17000.0))
			{
				Resident.Doors.AddUnique(Door);
			}
		}
		for (const EBCDoorKind Kind : {EBCDoorKind::Night, EBCDoorKind::Food, EBCDoorKind::Shop, EBCDoorKind::Station, EBCDoorKind::Church})
		{
			const TArray<int32>& Special = Place.DoorsByKind[static_cast<int32>(Kind)];
			int32 Best = INDEX_NONE;
			double BestSquared = FMath::Square(26000.0);
			for (int32 Try = 0; Try < FMath::Min(Special.Num(), 6); ++Try)
			{
				const int32 Door = Special[BCAI::Hash(Resident.Seed, 200 + Try) % Special.Num()];
				const double Squared = FVector::DistSquared2D(Doors[Door].Position, Doors[Home].Position);
				if (Squared < BestSquared && IsHere(Door))
				{
					BestSquared = Squared;
					Best = Door;
				}
			}
			if (Best != INDEX_NONE && Resident.Doors.Num() < 10)
			{
				Resident.Doors.AddUnique(Best);
			}
		}
		Residents.Add(MoveTemp(Resident));
	}
}

void UBCCrowdSubsystem::Populate()
{
	bPopulated = true;
	const UBCAISettings& Settings = UBCAISettings::Get();
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	Population = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPopulation();

	const TArray<FBCTown>& Towns = Graph->GetTowns();
	TArray<int32> Counts;
	int32 Total = 0;
	for (int32 Town = 0; Town < Towns.Num(); ++Town)
	{
		const bool bCountry = Town == Towns.Num() - 1;
		const float Length = bCountry ? Graph->GetEdges().Num() * 25000.f : Towns[Town].PavementLength;
		const float* Own = Settings.PeoplePerKm.Find(Towns[Town].Id);
		const float PerKm = Towns[Town].bCity ? Settings.CityPeoplePerKm : bCountry ? Settings.CountryPeoplePerKm : Own ? *Own : Settings.TownPeoplePerKm;
		Counts.Add(FMath::RoundToInt32(Length / 100000.f * PerKm));
		Total += Counts.Last();
	}
	const float Scale = Total > Settings.MaxPeople ? static_cast<float>(Settings.MaxPeople) / Total : 1.f;
	const bool bSmall = BCTestMap::IsTownGame(GetWorld());
	for (int32 Town = 0; Town < Towns.Num(); ++Town)
	{
		// The small game has a few places of three towns. Nobody can go to the others, and their people would still be worked out.
		if (bSmall && Town != Towns.Num() - 1 && !BCTestMap::IsPlaceHere(GetWorld(), Towns[Town].Id))
		{
			continue;
		}
		AddResidents(Town, FMath::FloorToInt32(Counts[Town] * Scale));
	}

	const int32 Number = Residents.Num();
	Trips.SetNum(Number);
	Current.SetNum(Number);
	WorkedOutAt.Init(-1.f, Number);
	Instances.SetNum(Number);
	Hidden.Init(false, Number);
	HideAt.Init(-1.f, Number);
	Veiled.Init(false, Number);
	Welcome.Init(false, Number);
	NextLook.Init(0.f, Number);
	Fear.Init(0.f, Towns.Num());

	UMassEntitySubsystem* Mass = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
	FMassEntityManager& Manager = Mass->GetMutableEntityManager();
	const TArray<const UScriptStruct*> Fragments = {FBCCrowdPersonFragment::StaticStruct(), FBCCrowdMotionFragment::StaticStruct()};
	const TConstArrayView<const UScriptStruct*> FragmentView = Fragments;
	const FMassArchetypeHandle Archetype = Manager.CreateArchetype(FragmentView);
	Manager.BatchCreateEntities(Archetype, Number, Entities);
	for (int32 Person = 0; Person < Entities.Num(); ++Person)
	{
		Manager.GetFragmentDataChecked<FBCCrowdPersonFragment>(Entities[Person]).Person = Person;
	}
	Query = MakeShared<FMassEntityQuery>(Manager.AsShared());
	Query->AddRequirement<FBCCrowdPersonFragment>(EMassFragmentAccess::ReadOnly);
	Query->AddRequirement<FBCCrowdMotionFragment>(EMassFragmentAccess::ReadWrite);
	UE_LOG(LogBCAI, Log, TEXT("Crowd: %d residents in %d places"), Number, Towns.Num());
}

// ---- how busy the streets are

float UBCCrowdSubsystem::GetActivityWanted(int32 Town, float Hour) const
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const TArray<FBCTown>& Towns = Graph->GetTowns();
	const bool bCity = Towns[Town].bCity;
	const bool bCountry = Town == Towns.Num() - 1;
	const float Day = InHours(Hour, 7.f, 18.5f);
	const float Rush = FMath::Max3(InHours(Hour, 7.5f, 8.5f), InHours(Hour, 12.f, 13.f), InHours(Hour, 17.f, 18.f));
	const float Evening = InHours(Hour, 19.f, bCity ? 23.5f : 21.f);
	const float Base = bCountry ? 0.02f : bCity ? 0.05f : 0.015f;
	float Activity = Base + Day * 0.55f + Rush * 0.25f + Evening * (bCity ? 0.5f : 0.2f) * (1.f - Day);
	const ABCGameState* Calendar = GetWorld()->GetGameState<ABCGameState>();
	const int32 Weekday = Calendar ? Calendar->GetWeekday() : 1;
	if (!bCity && !bCountry)
	{
		// A small town: busiest before noon, at supper by five, dark by nine. The part of its people who set out at that hour.
		static const FVector2f Hours[] = { { 0.f, 0.04f }, { 4.5f, 0.04f }, { 5.5f, 0.15f }, { 7.f, 0.55f }, { 8.5f, 0.6f }, { 10.f, 0.64f }, { 11.5f, 0.7f }, { 12.5f, 0.66f }, { 14.f, 0.5f }, { 15.5f, 0.4f }, { 17.f, 0.22f }, { 18.f, 0.16f }, { 19.5f, 0.1f }, { 21.f, 0.08f }, { 22.5f, 0.05f }, { 24.f, 0.04f } };
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Hours); ++Index)
		{
			if (Hour <= Hours[Index].X)
			{
				Activity = FMath::GetMappedRangeValueClamped(FVector2f(Hours[Index - 1].X, Hours[Index].X), FVector2f(Hours[Index - 1].Y, Hours[Index].Y), Hour);
				break;
			}
		}
	}
	if (!bCountry && Hour > 8.f && Hour < 19.f)
	{
		// On Saturday the farmers come to town. On Sunday the shops are shut and people go to church and home again.
		Activity *= Weekday == 6 ? (bCity ? 1.12f : 1.4f) : Weekday == 0 ? (Hour < 13.f ? 0.7f : 0.45f) : 1.f;
	}
	float Wet = Rain;
	float Soil = Dust;
	float Chill = Cold;
	const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(this);
	if (Environment && !bCountry)
	{
		const FBCWeatherSample Weather = Environment->SampleWeather(Towns[Town].Center);
		Wet = FMath::Max(Weather.Rain, Weather.Snowfall * 0.7f);
		Soil = Weather.Dust;
		Chill = FMath::Clamp((8.f - Weather.Temperature) / 16.f, 0.f, 1.f);
	}
	Activity *= 1.f - 0.6f * Wet;
	Activity *= 1.f - 0.92f * Soil;
	Activity *= 1.f - 0.35f * Chill;
	Activity *= 1.f - 0.85f * (Fear.IsValidIndex(Town) ? Fear[Town] : 0.f);
	FBCRippleMood Mood;
	const IBCRippleInterface* Ripples = !bCountry && (Hour > 19.f || Hour < 6.f) ? IBCRippleInterface::Get(this) : nullptr;
	if (Ripples && Ripples->GetMood(Towns[Town].Center, Mood))
	{
		// Where people have been killed lately, only those who must are out after dark.
		Activity *= 1.f - 0.67f * FMath::Clamp(Mood.Blood, 0.f, 1.f);
	}
	return FMath::Clamp(Activity, 0.f, 0.95f);
}

void UBCCrowdSubsystem::WriteStreets()
{
	const int32 Epoch = FMath::FloorToInt32(Time / UBCAIWorldComponent::EpochSeconds);
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const float Hour = State ? State->Hour : 12.f;
	if (LastHour >= 0.f && LastEpoch != MIN_int32)
	{
		// After a night's sleep the street belongs to the morning at once, and not to the evening before for another five minutes.
		const float Expected = LastHour + static_cast<float>(Time - LastHourTime) * (State ? State->TimeScale : 60.f) / 3600.f;
		const float Away = FMath::Abs(FMath::Fmod(Hour - Expected + 36.f, 24.f) - 12.f);
		if (Away > 0.75f)
		{
			// The picture takes half a second to go black and stays black for 0.9 s, see ABCEnvironmentRig::WaitForBlack.
			TurnAt = Time + 0.6;
		}
		if (TurnAt > 0.0 && Time >= TurnAt)
		{
			TurnAt = -1.0;
			LastEpoch = MIN_int32;
			Shared->TurnStreets();
		}
	}
	LastHour = Hour;
	LastHourTime = Time;
	if (Epoch == LastEpoch)
	{
		return;
	}
	const int32 Towns = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetTowns().Num();
	Fear.SetNum(Towns);
	TArray<float> Activity;
	for (int32 Town = 0; Town < Towns; ++Town)
	{
		if (LastEpoch != MIN_int32)
		{
			Fear[Town] = FMath::Max(0.f, Fear[Town] * 0.84f - 0.01f);
		}
		Activity.Add(GetActivityWanted(Town, Hour));
	}
	// The first time the past is filled in too, so that streets start busy.
	const int32 First = LastEpoch == MIN_int32 ? Epoch - UBCAIWorldComponent::EpochCount + 1 : Epoch;
	for (int32 Row = First; Row <= Epoch; ++Row)
	{
		Shared->WriteEpoch(Row, Activity, Hour);
	}
	LastEpoch = Epoch;
}

void UBCCrowdSubsystem::Frighten(const FVector& Position, float Radius, float Severity)
{
	if (!IsServer() || !bPopulated)
	{
		return;
	}
	if (UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this))
	{
		Shared->AddScare(Position, Radius, GetTime());
		const int32 Town = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->FindTown(Position);
		if (Fear.IsValidIndex(Town))
		{
			const bool bCity = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetTowns()[Town].bCity;
			Fear[Town] = FMath::Min(1.f, Fear[Town] + Severity * (bCity ? 0.04f : 0.12f));
		}
	}
}

// ---- trips

int32 UBCCrowdSubsystem::PickDoor(const FBCResident& Resident, int32 Cycle, float Hour) const
{
	const TArray<FBCDoor>& Doors = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetDoors();
	float Total = 0.f;
	for (const int32 Door : Resident.Doors)
	{
		Total += DoorAppeal(Doors[Door].Kind, Resident.Routine, Hour);
	}
	float Aim = BCAI::Hash01(Resident.Seed, 1000 + Cycle) * Total;
	for (const int32 Door : Resident.Doors)
	{
		Aim -= DoorAppeal(Doors[Door].Kind, Resident.Routine, Hour);
		if (Aim < 0.f)
		{
			return Door;
		}
	}
	return Resident.Doors.Num() ? Resident.Doors[0] : INDEX_NONE;
}

void UBCCrowdSubsystem::PlanTrip(int32 Person, int32 Cycle)
{
	// Friends share every decision, so both use the first one's seed.
	const FBCResident& Resident = Residents[Residents[Person].Friend != INDEX_NONE ? Residents[Person].Friend : Person];
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	FBCTrip& Trip = Trips[Person];
	const float CycleStart = Cycle * Resident.Period - Resident.Phase;
	Trip.Cycle = Cycle;
	Trip.bOut = false;
	Trip.ScareTime = -1.f;
	Trip.ScareRevision = -1;
	Trip.Path = FBCPath();
	Trip.Spot = INDEX_NONE;
	float Activity = Shared->GetActivity(CycleStart, Resident.Town);
	const float Clock = Shared->GetHourAt(CycleStart);
	const TArray<FBCTown>& Towns = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetTowns();
	const bool bCountry = Resident.Town == Towns.Num() - 1;
	if (!bCountry && Clock > 19.8f && Clock < (Towns[Resident.Town].bCity ? 23.f : 20.6f) && Activity < (Towns[Resident.Town].bCity ? 0.27f : 0.1f))
	{
		// An evening on which few dare to go out: blood in the street lately, or weather. Those who go take somebody along. Every machine knows the same numbers.
		const bool bPair = Residents[Person].Friend != INDEX_NONE || (Residents.IsValidIndex(Person + 1) && Residents[Person + 1].Friend == Person);
		if (!bPair)
		{
			return;
		}
		Activity *= 1.9f;
	}
	if (BCAI::Hash01(Resident.Seed, 5000 + Cycle) >= Activity)
	{
		return;
	}
	// The door for a cycle is chosen by the hour at the cycle before it, which everyone still remembers.
	const int32 From = PickDoor(Resident, Cycle, Shared->GetHourAt(CycleStart - Resident.Period));
	const int32 To = PickDoor(Resident, Cycle + 1, Shared->GetHourAt(CycleStart));
	const float WaitBefore = BCAI::Hash01(Resident.Seed, 9000 + Cycle) * 0.12f * Resident.Period;
	if (Residents[Person].Spot != INDEX_NONE && BCAI::Hash01(Resident.Seed, 14000 + Cycle) < 0.8f && PlanStay(Person, Resident, Cycle, From, To, Clock, WaitBefore))
	{
		return;
	}
	const float MaxLength = Resident.WalkSpeed * Resident.Period * 0.78f;
	if (!GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->FindWalk(From, To, MaxLength, Trip.Path))
	{
		return;
	}
	Trip.bOut = true;
	Trip.Start = CycleStart + WaitBefore;
	Trip.Speed = Resident.WalkSpeed;
	const float Spare = Resident.Period - WaitBefore - Trip.Path.Length / Trip.Speed - 4.f;
	const bool bPauses = Resident.Routine == EBCRoutine::Loafer || BCAI::Hash01(Resident.Seed, 11000 + Cycle) < 0.35f;
	Trip.PauseAt = Trip.Path.Length * BCAI::HashRange(Resident.Seed, 12000 + Cycle, 0.25f, 0.8f);
	Trip.PauseFor = bPauses ? FMath::Clamp(Spare * BCAI::Hash01(Resident.Seed, 13000 + Cycle), 0.f, 75.f) : 0.f;
}

bool UBCCrowdSubsystem::PlanStay(int32 Person, const FBCResident& Leader, int32 Cycle, int32 From, int32 To, float Hour, float WaitBefore)
{
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const int32 Index = Residents[Person].Spot;
	const FBCStreetSpot& Spot = Graph->GetSpots()[Index];
	const bool bShop = Spot.Kind == EBCSpotKind::Door || Spot.Kind == EBCSpotKind::Look;
	if (bShop && (Hour < 7.5f || Hour > 18.2f))
	{
		return false;
	}
	const TArray<FBCDoor>& Doors = Graph->GetDoors();
	if (Spot.Kind == EBCSpotKind::Door)
	{
		// Out of the shop, and in again.
		const int32 Own = Graph->FindNearestDoor(Spot.Place.Position, 1500.f);
		From = Own != INDEX_NONE ? Own : From;
		To = Own != INDEX_NONE ? Own : To;
	}
	const float MaxLength = Leader.WalkSpeed * Leader.Period * 0.39f;
	FBCPath There;
	FBCPath Back;
	if (!Doors.IsValidIndex(From) || !Doors.IsValidIndex(To) || !Graph->FindWay(Doors[From], Spot.Place, MaxLength, There) || !Graph->FindWay(Spot.Place, Doors[To], MaxLength, Back))
	{
		return false;
	}
	const float Spare = Leader.Period - WaitBefore - (There.Length + Back.Length) / Leader.WalkSpeed - 4.f;
	if (Spare < 12.f)
	{
		return false;
	}
	FBCTrip& Trip = Trips[Person];
	Trip.PauseAt = There.Length;
	Trip.Path = MoveTemp(There);
	for (int32 Point = 1; Point < Back.Points.Num(); ++Point)
	{
		Trip.Path.Points.Add(Back.Points[Point]);
	}
	Trip.Path.Finish();
	Trip.bOut = true;
	Trip.Spot = Index;
	Trip.Start = Cycle * Leader.Period - Leader.Phase + WaitBefore;
	Trip.Speed = Leader.WalkSpeed;
	Trip.PauseFor = Spare * BCAI::HashRange(Leader.Seed, 15000 + Cycle, 0.75f, 1.f);
	return true;
}

void UBCCrowdSubsystem::PlanTrips(float Budget)
{
	const int32 Number = Residents.Num();
	if (Number == 0)
	{
		return;
	}
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const int32 Revision = Shared->GetScareRevision();
	if (Shared->GetStreetsTurn() != StreetsTurn)
	{
		StreetsTurn = Shared->GetStreetsTurn();
		// The clock has jumped, and the light with it: behind a picture, a page or a dark screen. So everybody is at once where the new hour has them, also in sight.
		// Otherwise the street in sight stayed empty after the first page, because nobody may appear there: 1 passer-by at 9:15 instead of a dozen.
		for (FBCTrip& Trip : Trips)
		{
			Trip.Cycle = MIN_int32;
			Trip.bOut = false;
		}
		TurnedUntil = GetTime() + 0.7f;
		bFirstRound = false;
		PlanCursor = Number - 1;
		Budget = 25.f;
	}
	const double Until = FPlatformTime::Seconds() + Budget * 0.001;
	const bool bPlanned = bFirstRound;
	for (int32 Step = 0; Step < Number; ++Step)
	{
		PlanCursor = (PlanCursor + 1) % Number;
		bFirstRound |= PlanCursor == Number - 1;
		const FBCResident& Resident = Residents[PlanCursor];
		const int32 Cycle = FMath::FloorToInt32((GetTime() + Resident.Phase) / Resident.Period);
		if (Trips[PlanCursor].Cycle != Cycle)
		{
			PlanTrip(PlanCursor, Cycle);
			if ((Step & 3) == 0 && FPlatformTime::Seconds() > Until)
			{
				break;
			}
		}
	}
	if (!bPlanned && bFirstRound)
	{
		// Everybody has a walk now. They may stand in the street already, however long the loading took.
		TurnedUntil = FMath::Max(TurnedUntil, GetTime() + 0.7f);
	}
	for (int32 Person = 0; Person < Number; ++Person)
	{
		FBCTrip& Trip = Trips[Person];
		if (Trip.bOut && Trip.ScareRevision != Revision)
		{
			ApplyScares(Trip, Residents[Person], Person);
			Trip.ScareRevision = Revision;
		}
	}
}

void UBCCrowdSubsystem::ApplyScares(FBCTrip& Trip, const FBCResident& Resident, int32 Person)
{
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	Trip.ScareTime = -1.f;
	Trip.ScareLook = 0.f;
	// The earliest shot near enough decides; the order in the list does not matter.
	const FBCScare* First = nullptr;
	FBCCrowdSample At;
	for (const FBCScare& Scare : Shared->GetScares())
	{
		if (Scare.Time < Trip.Start || (First && Scare.Time >= First->Time))
		{
			continue;
		}
		FBCCrowdSample Sample;
		EvaluateTrip(Trip, Resident, Scare.Time, Sample);
		if (Sample.bVisible && FVector::DistSquared2D(Sample.Position, Scare.Position) < FMath::Square(static_cast<double>(Scare.Radius)))
		{
			First = &Scare;
			At = Sample;
		}
	}
	if (!First)
	{
		return;
	}
	const uint32 Roll = BCAI::Hash(Resident.Seed, FMath::RoundToInt32(First->Time * 2.f));
	const float Elapsed = First->Time - Trip.Start;
	const float Walked = Elapsed * Trip.Speed;
	float Distance = Walked;
	if (Walked > Trip.PauseAt)
	{
		Distance = Elapsed < Trip.PauseAt / Trip.Speed + Trip.PauseFor ? Trip.PauseAt : Walked - Trip.PauseFor * Trip.Speed;
	}
	FVector Point;
	FVector Direction;
	Trip.Path.Sample(Distance, Point, Direction);
	const FVector Away = At.Position - First->Position;
	const bool bForward = FVector::DotProduct(Direction, Away) >= 0.0;
	Trip.ScareTime = First->Time + BCAI::HashRange(Roll, 1, 0.15f, 0.9f);
	Trip.ScareDistance = Distance + (Trip.ScareTime - First->Time) * Trip.Speed * 0.3f;
	Trip.ScareSpeed = BCAI::HashRange(Roll, 2, 360.f, 510.f) * (bForward ? 1.f : -1.f);
	// Far away people stop and look before they decide.
	Trip.ScareLook = Away.Size2D() > First->Radius * 0.55 ? BCAI::HashRange(Roll, 3, 1.5f, 5.f) : 0.f;
}

bool UBCCrowdSubsystem::EvaluateTrip(const FBCTrip& Trip, const FBCResident& Resident, float AtTime, FBCCrowdSample& Out) const
{
	Out.bVisible = false;
	Out.bPanicked = false;
	Out.Spot = INDEX_NONE;
	Out.Speed = 0.f;
	Out.Share = 0.f;
	Out.ToEnd = 0.f;
	if (!Trip.bOut || AtTime < Trip.Start)
	{
		return false;
	}
	float Distance = 0.f;
	/** 0 on the way, 1 where they stand. Between the two they turn. */
	float Still = 0.f;
	/** Seconds since they stopped, or until they go. */
	float Rests = 0.f;
	bool bBack = false;
	if (Trip.ScareTime > 0.f && AtTime >= Trip.ScareTime)
	{
		const float Running = AtTime - Trip.ScareTime - Trip.ScareLook;
		Out.bPanicked = true;
		Distance = Trip.ScareDistance + FMath::Max(Running, 0.f) * Trip.ScareSpeed;
		Out.Speed = Running > 0.f ? FMath::Abs(Trip.ScareSpeed) : 0.f;
		Out.Clip = static_cast<uint8>(Running > 0.f ? EBCCrowdClip::Run : EBCCrowdClip::Look);
		bBack = Trip.ScareSpeed < 0.f;
	}
	else
	{
		const float Elapsed = AtTime - Trip.Start;
		const float PauseStart = Trip.PauseAt / Trip.Speed;
		// The last step and the first one take most of a second. What they lose before the stop they stand less, so the plan of the day stays the same.
		const float Ramp = FMath::Min3(0.9f, PauseStart, Trip.PauseFor * 0.5f);
		const float ToStop = PauseStart + Ramp * 0.5f - Elapsed;
		const float SinceGo = Elapsed - (PauseStart + Trip.PauseFor - Ramp * 0.5f);
		const float Left = Trip.PauseFor <= 0.f || Ramp < 0.05f ? -1.f : ToStop > 0.f && ToStop < Ramp ? ToStop : SinceGo > 0.f && SinceGo < Ramp ? SinceGo : -1.f;
		if (Left >= 0.f)
		{
			const float Share = Left / Ramp;
			Distance = Trip.PauseAt + (ToStop > 0.f ? -0.5f : 0.5f) * Trip.Speed * Left * Share;
			Out.Speed = Trip.Speed * Share;
			Out.Clip = static_cast<uint8>(Share > 0.75f ? EBCCrowdClip::Walk : Share > 0.3f ? EBCCrowdClip::Step : EBCCrowdClip::Idle);
			Still = FMath::SmoothStep(0.f, 1.f, 1.f - Share);
		}
		else if (Elapsed < PauseStart || Trip.PauseFor <= 0.f)
		{
			Distance = Elapsed * Trip.Speed;
			Out.Speed = Trip.Speed;
			Out.Clip = static_cast<uint8>(EBCCrowdClip::Walk);
		}
		else if (Elapsed < PauseStart + Trip.PauseFor)
		{
			Distance = Trip.PauseAt;
			Still = 1.f;
			Rests = FMath::Min(Elapsed - PauseStart - Ramp * 0.5f, PauseStart + Trip.PauseFor - Ramp * 0.5f - Elapsed);
			Out.Spot = Trip.Spot;
			Out.Clip = static_cast<uint8>(Resident.Friend != INDEX_NONE ? EBCCrowdClip::Talk : BCAI::Hash01(Resident.Seed, Trip.Cycle) < 0.5f ? EBCCrowdClip::Idle : EBCCrowdClip::Look);
		}
		else
		{
			Distance = (Elapsed - Trip.PauseFor) * Trip.Speed;
			Out.Speed = Trip.Speed;
			Out.Clip = static_cast<uint8>(EBCCrowdClip::Walk);
		}
	}
	if (Distance < 0.f || Distance >= Trip.Path.Length)
	{
		return false;
	}
	Out.ToEnd = bBack ? Distance : Trip.Path.Length - Distance;
	FVector Direction;
	Trip.Path.Sample(Distance, Out.Position, Direction);
	// Turn over the last and first step of a bend instead of on the spot.
	const FVector Ahead = Trip.Path.At(FMath::Min(Distance + 90.f, Trip.Path.Length));
	const FVector Behind = Trip.Path.At(FMath::Max(Distance - 90.f, 0.f));
	const FVector Smooth = (Ahead - Behind).GetSafeNormal2D();
	const FVector Facing = (Smooth.IsNearlyZero() ? Direction : Smooth) * (bBack ? -1.0 : 1.0);
	const FVector Right(-Smooth.Y, Smooth.X, 0.0);
	// Keep right, everybody in a place of their own; friends side by side. Nothing at the doors.
	const float ToSpot = Trip.Spot != INDEX_NONE ? FMath::Abs(Distance - Trip.PauseAt) : Trip.Path.Length;
	const float Edge = FMath::Clamp(FMath::Min3(Distance, Trip.Path.Length - Distance, ToSpot) / 250.f, 0.f, 1.f);
	const float Side = Resident.Friend != INDEX_NONE ? -35.f : BCAI::HashRange(Resident.Seed, 31, 20.f, 75.f);
	Out.Position += Right * (Side * Edge + FMath::Sin(Distance * 0.004f + Resident.Phase) * 9.f * Edge);
	Out.Yaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Facing.Y, Facing.X)));
	if (Still > 0.f)
	{
		// Friends turn to each other, others to the street, whoever has a place as it stands.
		const float Stands = Trip.Spot != INDEX_NONE ? GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetSpots()[Trip.Spot].Yaw : Out.Yaw + (Resident.Friend != INDEX_NONE ? 90.f : -90.f);
		Out.Yaw += FMath::FindDeltaAngleDegrees(Out.Yaw, Stands) * Still;
	}
	const FBCStreetSpot* Bench = Still > 0.f && Trip.Spot != INDEX_NONE ? &GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetSpots()[Trip.Spot] : nullptr;
	if (Bench && Bench->Kind == EBCSpotKind::Sit && Out.Spot == INDEX_NONE)
	{
		// They stop before the bench and not in it. From there the clip takes them onto the seat.
		Out.Position += FRotator(0.0, Bench->Yaw, 0.0).Vector() * (44.0 * Still);
	}
	if (Out.Spot != INDEX_NONE)
	{
		const FBCStreetSpot& Spot = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->GetSpots()[Out.Spot];
		Out.Yaw = Spot.Yaw;
		Out.Clip = static_cast<uint8>(Spot.Kind == EBCSpotKind::Sit ? EBCCrowdClip::Sit : Spot.Kind == EBCSpotKind::Lean ? EBCCrowdClip::Lean : Spot.Kind == EBCSpotKind::Talk ? EBCCrowdClip::Talk
			: Spot.Kind == EBCSpotKind::Door && (Resident.Seed & 1u) ? EBCCrowdClip::Look : EBCCrowdClip::Idle);
		constexpr float SitSeconds = 1.2f;
		if (Spot.Kind == EBCSpotKind::Sit && Rests < SitSeconds)
		{
			Out.Clip = static_cast<uint8>(EBCCrowdClip::SitDown);
			Out.Share = FMath::Clamp(Rests / SitSeconds, 0.f, 1.f);
		}
	}
	Out.bVisible = true;
	return true;
}

bool UBCCrowdSubsystem::Evaluate(int32 Person, float AtTime, FBCCrowdSample& Out)
{
	return Trips.IsValidIndex(Person) && EvaluateTrip(Trips[Person], Residents[Person], AtTime, Out);
}

bool UBCCrowdSubsystem::GetTripEnds(int32 Person, FVector& OutFrom, FVector& OutTo) const
{
	if (!Trips.IsValidIndex(Person) || !Trips[Person].bOut || Trips[Person].Path.Points.Num() < 2)
	{
		return false;
	}
	OutFrom = Trips[Person].Path.Points[0];
	OutTo = Trips[Person].Path.Points.Last();
	return true;
}

float UBCCrowdSubsystem::GetStayLeft(int32 Person) const
{
	const FBCTrip* Trip = Trips.IsValidIndex(Person) && Trips[Person].bOut ? &Trips[Person] : nullptr;
	return Trip ? FMath::Max(0.f, Trip->Start + Trip->PauseAt / Trip->Speed + Trip->PauseFor - GetTime()) : 0.f;
}

float UBCCrowdSubsystem::GetTripEnd(int32 Person) const
{
	const FBCResident& Resident = Residents[Person];
	return (Trips[Person].Cycle + 1) * Resident.Period - Resident.Phase;
}

// ---- every frame

void UBCCrowdSubsystem::MoveEntities(float DeltaTime)
{
	UMassEntitySubsystem* Mass = GetWorld()->GetSubsystem<UMassEntitySubsystem>();
	if (!Mass || !Query.IsValid() || Mass->GetEntityManager().IsProcessing())
	{
		return;
	}
	FMassEntityManager& Manager = Mass->GetMutableEntityManager();
	FMassExecutionContext Execution = Manager.CreateExecutionContext(DeltaTime);
	const float Now = GetTime();
	// Where somebody may look: every player on the host, the own camera on a guest's machine.
	TArray<FVector, TInlineAllocator<8>> Eyes;
	if (IsServer())
	{
		TArray<FBCAIPlayer> Players;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
		for (const FBCAIPlayer& Player : Players)
		{
			Eyes.Add(Player.Position);
		}
	}
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (Viewer && Viewer->IsLocalController() && Viewer->PlayerCameraManager)
	{
		Eyes.Add(Viewer->PlayerCameraManager->GetCameraLocation());
	}
	const double Watched = FMath::Square(UBCAISettings::Get().DrawDistance + 7000.0);
	Query->ForEachEntityChunk(Execution, [this, Now, DeltaTime, &Eyes, Watched](FMassExecutionContext& Context)
	{
		const TConstArrayView<FBCCrowdPersonFragment> People = Context.GetFragmentView<FBCCrowdPersonFragment>();
		const TArrayView<FBCCrowdMotionFragment> Motions = Context.GetMutableFragmentView<FBCCrowdMotionFragment>();
		for (int32 Index = 0; Index < Context.GetNumEntities(); ++Index)
		{
			const int32 Person = People[Index].Person;
			FBCCrowdMotionFragment& Motion = Motions[Index];
			FBCCrowdSample& Sample = Current[Person];
			// Nobody sees them, so nobody misses the steps between: far from every player one frame in sixteen will do. Whoever is indoors costs
			// nothing anyway, and must be back in the very frame in which a full character turns into a passer-by again.
			const bool bFar = Sample.bVisible && !Eyes.ContainsByPredicate([&Sample, Watched](const FVector& Eye) { return FVector::DistSquared2D(Eye, Sample.Position) < Watched; });
			if (bFar && !Hidden[Person] && ((Frame + static_cast<uint32>(Person)) & 15u) != 0u)
			{
				continue;
			}
			const float StepTime = WorkedOutAt[Person] >= 0.f ? FMath::Clamp(Now - WorkedOutAt[Person], DeltaTime, 1.f) : DeltaTime;
			WorkedOutAt[Person] = Now;
			bool bWasVisible = Motion.bVisible;
			if (Welcome[Person])
			{
				// The full character has just gone: go on from its place.
				const FVector* Place = RealAt.Find(Person);
				if (Place)
				{
					Motion.Position = *Place;
					bWasVisible = true;
				}
			}
			const FVector Before = Motion.Position;
			const uint8 ClipBefore = Sample.Clip;
			EvaluateTrip(Trips[Person], Residents[Person], Now, Sample);
			if (!Hidden[Person])
			{
				MindEyes(Person, bWasVisible, Before, Motion.Yaw, Sample);
			}
			else
			{
				Veiled[Person] = false;
				Lingering.Remove(Person);
			}
			Welcome[Person] = false;
			if (Hidden[Person])
			{
				Sample.bVisible = false;
			}
			if (Sample.bVisible)
			{
				if (bWasVisible && FVector::DistSquared2D(Before, Sample.Position) < FMath::Square(900.0))
				{
					// A scare that arrived late, or a corrected clock, is caught up with at a run and not by a jump.
					const FVector Step = Sample.Position - Before;
					const double Reach = FMath::Max(Sample.Speed * 1.6, 260.0) * StepTime + 1.0;
					const double Length = Step.Size2D();
					// Onto a bench the clip moves the body and the place jumps back under it.
					const bool bSitsDown = (Sample.Clip == static_cast<uint8>(EBCCrowdClip::SitDown)) != (ClipBefore == static_cast<uint8>(EBCCrowdClip::SitDown));
					if (Length > Reach && !bSitsDown)
					{
						Sample.Position = Before + Step * (Reach / Length);
					}
				}
				else
				{
					Motion.bGroundKnown = false;
					Motion.NextGroundCheck = 0.f;
				}
				Motion.Yaw = bWasVisible ? FMath::FInterpTo(Motion.Yaw, Motion.Yaw + FMath::FindDeltaAngleDegrees(Motion.Yaw, Sample.Yaw), StepTime, 7.f) : Sample.Yaw;
				Motion.Position = Sample.Position;
				// Whoever sits has the floor under the bench from the file: a look from above would find the seat.
				if (Motion.bGroundKnown && Sample.Clip != static_cast<uint8>(EBCCrowdClip::Sit) && Sample.Clip != static_cast<uint8>(EBCCrowdClip::SitDown))
				{
					Motion.Position.Z = Motion.GroundZ;
				}
				Sample.Yaw = Motion.Yaw;
				Sample.Position = Motion.Position;
				Motion.Speed = Sample.Speed;
				Motion.Clip = Sample.Clip;
			}
			Motion.bVisible = Sample.bVisible;
		}
	});

	// The real ground, a few people per frame, nearest places first come from being loaded at all.
	const UBCLaneGraphSubsystem* Graph = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
	const APlayerController* Local = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Local && Local->PlayerCameraManager ? Local->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	int32 Left = 24;
	const int32 Number = Entities.Num();
	for (int32 Step = 0; Step < Number && Left > 0; ++Step)
	{
		const int32 Person = (Frame * 97 + Step) % Number;
		if (!Current[Person].bVisible)
		{
			continue;
		}
		FBCCrowdMotionFragment& Motion = Manager.GetFragmentDataChecked<FBCCrowdMotionFragment>(Entities[Person]);
		const bool bNear = GetWorld()->GetNetMode() == NM_DedicatedServer || FVector::DistSquared2D(Motion.Position, Eye) < FMath::Square(18000.0);
		if (!bNear || Now < Motion.NextGroundCheck)
		{
			continue;
		}
		--Left;
		FVector Ground = Motion.Position;
		Ground.Z += 60.0;
		const bool bFound = Graph->SnapToGround(Ground);
		Motion.NextGroundCheck = Now + (bFound ? 0.45f : 3.f);
		if (bFound)
		{
			Motion.GroundZ = Motion.bGroundKnown ? FMath::Lerp(Motion.GroundZ, static_cast<float>(Ground.Z), 0.7f) : static_cast<float>(Ground.Z);
			Motion.bGroundKnown = true;
		}
	}
}

bool UBCCrowdSubsystem::HasFriends() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return IsServer() && GameState && GameState->PlayerArray.Num() > 1;
}

void UBCCrowdSubsystem::MindEyes(int32 Person, bool bWasVisible, const FVector& Before, float YawBefore, FBCCrowdSample& Sample)
{
	if (!bWasVisible && !Sample.bVisible)
	{
		Veiled[Person] = false;
		return;
	}
	const float Now = GetTime();
	const auto IsDue = [this, Person, Now]()
	{
		if (Now < NextLook[Person] && NextLook[Person] < Now + 1.f)
		{
			return false;
		}
		NextLook[Person] = Now + 0.2f + 0.01f * (Person % 10);
		return true;
	};
	const bool bStarting = !bFirstRound || Now < TurnedUntil || BCSight::IsStarting(GetWorld());
	if (bWasVisible && !Veiled[Person])
	{
		// Gone in this step, or the plan has them somewhere else altogether.
		const bool bGoes = !Sample.bVisible || FVector::DistSquared2D(Before, Sample.Position) > FMath::Square(900.0);
		// Two steps before the door, where everybody still has a place of their own.
		const bool bAtDoor = Sample.Speed > 0.f && Sample.ToEnd < 170.f;
		const bool bStood = Lingering.Contains(Person);
		if ((bGoes || bAtDoor) && !bStarting && (bStood && !IsDue() ? true : BCSight::IsSeen(GetWorld(), Before)))
		{
			// Somebody is looking: they stop, turn to the street and wait.
			Sample.Yaw = bStood ? Lingering[Person] : Lingering.Add(Person, FRotator::NormalizeAxis(YawBefore + 180.f));
			Sample.Position = Before;
			Sample.Speed = 0.f;
			Sample.Clip = static_cast<uint8>((Person & 1) != 0 ? EBCCrowdClip::Look : EBCCrowdClip::Idle);
			Sample.Spot = INDEX_NONE;
			Sample.bPanicked = false;
			Sample.bVisible = true;
			return;
		}
		Lingering.Remove(Person);
		if (bGoes && !bStarting && !Welcome[Person])
		{
			BCSight::Note(GetWorld(), TEXT("passer-by"), Before, false);
			// Not to the other place in one jump: they come back there when nobody looks.
			Veiled[Person] = Sample.bVisible;
			NextLook[Person] = 0.f;
		}
	}
	else if (Sample.bVisible && !bWasVisible)
	{
		Lingering.Remove(Person);
		Veiled[Person] = !bStarting;
	}
	if (!Sample.bVisible)
	{
		Veiled[Person] = false;
	}
	else if (Veiled[Person] && IsDue() && !BCSight::IsSeen(GetWorld(), Sample.Position))
	{
		Veiled[Person] = false;
		BCSight::Note(GetWorld(), TEXT("passer-by"), Sample.Position, true);
	}
	if (Veiled[Person] && !HasFriends())
	{
		// Nobody shows them, so they are not there: no car brakes for them and no bullet meets them.
		Sample.bVisible = false;
		Veiled[Person] = false;
	}
}

void UBCCrowdSubsystem::RefreshHidden()
{
	constexpr float Never = -1.f;	// no exception
	constexpr float Seen = -2.f;	// the full character has been here
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	const APlayerController* Local = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Local && Local->PlayerCameraManager ? Local->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const bool bServer = IsServer();
	const TBitArray<> Before = Hidden;
	Hidden.SetRange(0, Hidden.Num(), false);
	for (const FBCCrowdException& Exception : Shared->GetExceptions())
	{
		const int32 Person = Exception.Person;
		if (!Residents.IsValidIndex(Person))
		{
			continue;
		}
		if (Exception.State == EBCCrowdState::Away)
		{
			RealAt.Remove(Person);
			Hidden[Person] = GetTime() < Exception.Until;
			continue;
		}
		if (bServer)
		{
			Hidden[Person] = true;
			continue;
		}
		if (HideAt[Person] == Never)
		{
			HideAt[Person] = GetTime() + 1.5f;
		}
		// Nobody blinks: the passer-by stays until the full character has arrived on this machine, and comes back when it has gone out of
		// range. Those who are made real beside another player far away keep walking here as they would have.
		FBCCrowdSample Sample;
		const bool bNear = Evaluate(Person, GetTime(), Sample) && FVector::DistSquared2D(Sample.Position, Eye) < FMath::Square(14500.0);
		Hidden[Person] = HideAt[Person] != Seen && GetTime() > HideAt[Person] && bNear;
	}
	for (const TWeakObjectPtr<ABCNPCCharacter>& Character : People->GetPeople())
	{
		const int32 Person = Character.IsValid() ? Character->GetCrowdPerson() : INDEX_NONE;
		if (Residents.IsValidIndex(Person))
		{
			Hidden[Person] = true;
			HideAt[Person] = Seen;
			RealAt.Add(Person, Character->GetActorLocation() - FVector(0.0, 0.0, 92.0));
		}
	}
	for (auto It = RealAt.CreateIterator(); It; ++It)
	{
		const int32 Person = It.Key();
		if (!Hidden[Person])
		{
			if (Before[Person])
			{
				// Read in MoveEntities, later in this frame, and forgotten in the next.
				Welcome[Person] = true;
			}
			else if (!Welcome[Person])
			{
				It.RemoveCurrent();
			}
		}
	}
	if ((Frame & 31) == 0)
	{
		for (int32 Person = 0; Person < HideAt.Num(); ++Person)
		{
			if (HideAt[Person] != Never && !Shared->FindException(Person) && !People->FindByPerson(Person))
			{
				HideAt[Person] = Never;
			}
		}
	}
}

// ---- questions

void UBCCrowdSubsystem::UpdateGrid()
{
	for (TPair<FIntPoint, TArray<int32>>& Cell : Grid)
	{
		Cell.Value.Reset();
	}
	for (int32 Person = 0; Person < Current.Num(); ++Person)
	{
		if (Current[Person].bVisible)
		{
			Grid.FindOrAdd(GridCell(Current[Person].Position)).Add(Person);
		}
	}
}

void UBCCrowdSubsystem::FindNear(const FVector& Position, float Radius, TArray<int32>& OutPeople) const
{
	OutPeople.Reset();
	const FIntPoint Low = GridCell(Position - FVector(Radius));
	const FIntPoint High = GridCell(Position + FVector(Radius));
	for (int32 X = Low.X; X <= High.X; ++X)
	{
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			if (const TArray<int32>* Cell = Grid.Find(FIntPoint(X, Y)))
			{
				for (const int32 Person : *Cell)
				{
					if (Current[Person].bVisible && FVector::DistSquared2D(Current[Person].Position, Position) < FMath::Square(static_cast<double>(Radius)))
					{
						OutPeople.Add(Person);
					}
				}
			}
		}
	}
	OutPeople.Sort([this, &Position](int32 A, int32 B)
	{
		return FVector::DistSquared2D(Current[A].Position, Position) < FVector::DistSquared2D(Current[B].Position, Position);
	});
}

bool UBCCrowdSubsystem::GetMotion(int32 Person, FVector& OutPosition, FVector& OutVelocity) const
{
	if (!Current.IsValidIndex(Person) || !Current[Person].bVisible)
	{
		return false;
	}
	OutPosition = Current[Person].Position;
	OutVelocity = FRotator(0.0, Current[Person].Yaw, 0.0).Vector() * Current[Person].Speed;
	return true;
}

int32 UBCCrowdSubsystem::Count(const FVector& Position, float Radius) const
{
	int32 Result = 0;
	const double Squared = FMath::Square(static_cast<double>(Radius));
	for (const FBCCrowdSample& Sample : Current)
	{
		Result += Sample.bVisible && FVector::DistSquared2D(Sample.Position, Position) < Squared ? 1 : 0;
	}
	return Result;
}

// ---- making people real

ABCNPCCharacter* UBCCrowdSubsystem::Promote(int32 Person)
{
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	if (!IsServer() || !Current.IsValidIndex(Person) || !Current[Person].bVisible || Shared->FindException(Person))
	{
		return nullptr;
	}
	const FBCCrowdSample Sample = Current[Person];
	const FBCResident& Resident = Residents[Person];
	FBCAISpawn Spawn;
	FVector Ground = Sample.Position + FVector(0.0, 0.0, 60.0);
	if (!GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->SnapToGround(Ground))
	{
		return nullptr;	// Nothing is loaded there to stand on.
	}
	const bool bSits = Sample.Clip == static_cast<uint8>(EBCCrowdClip::Sit) || Sample.Clip == static_cast<uint8>(EBCCrowdClip::SitDown);
	if (bSits)
	{
		Ground.Z = Sample.Position.Z;
	}
	Spawn.Transform = FTransform(FRotator(0.0, Sample.Yaw, 0.0), Ground);
	Spawn.Look = Population->Looks.IsValidIndex(Resident.Look) ? Population->Looks[Resident.Look].Id : FName(TEXT("man_town"));
	Spawn.Seed = static_cast<int32>(Resident.Seed & 0x7FFFFFFF);
	Spawn.bPersistent = false;
	// A small town in 1933: one man in twelve has a pistol in his coat, one woman in fifty.
	const bool bFemale = Population->Looks.IsValidIndex(Resident.Look) && Population->Looks[Resident.Look].bFemale;
	Spawn.Weapon = BCAI::Hash01(Resident.Seed, 55) < (bFemale ? 0.02f : 0.08f) ? FName(TEXT("revolver")) : NAME_None;
	ABCNPCCharacter* Character = People->SpawnFromCrowd(Spawn, Person, FRotator(0.0, Sample.Yaw, 0.0).Vector() * Sample.Speed);
	if (Character && bSits && Character->GetBrain())
	{
		// Seated from the first thought on, or the figure on the bench would jump up and sit down again.
		Character->GetBrain()->SitAt(FTransform(FRotator(0.0, Sample.Yaw, 0.0), Sample.Position), FMath::Max(4.f, GetStayLeft(Person)));
	}
	if (Character)
	{
		Shared->SetException(Person, EBCCrowdState::Promoted, 0.f);
		Hidden[Person] = true;
		Current[Person].bVisible = false;
	}
	return Character;
}

APawn* UBCCrowdSubsystem::PromoteOnRay(const FVector& Start, const FVector& End, float Radius)
{
	// The nearest cannot always become a person, for instance when no ground is loaded under them. Then the next one behind, three at most.
	TArray<int32> Tried;
	while (IsServer() && Tried.Num() < 3)
	{
		FVector Point;
		const int32 Best = FindOnRay(Start, End, Radius, Point, Tried);
		if (Best == INDEX_NONE)
		{
			break;
		}
		if (ABCNPCCharacter* Character = Promote(Best))
		{
			return Character;
		}
		Tried.Add(Best);
	}
	return nullptr;
}

int32 UBCCrowdSubsystem::FindOnRay(const FVector& Start, const FVector& End, float Radius, FVector& OutPoint, const TArray<int32>& Without) const
{
	const FVector Middle = (Start + End) * 0.5;
	TArray<int32> Near;
	FindNear(Middle, static_cast<float>(FVector::Dist(Start, End) * 0.5) + Radius, Near);
	int32 Best = INDEX_NONE;
	double BestAlong = TNumericLimits<double>::Max();
	const FVector Along = (End - Start).GetSafeNormal();
	for (const int32 Person : Near)
	{
		// The body is a standing capsule.
		const FVector Feet = Current[Person].Position;
		FVector OnRay;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(Start, End, Feet + FVector(0.0, 0.0, 20.0), Feet + FVector(0.0, 0.0, 170.0), OnRay, OnBody);
		const double Distance = FVector::DotProduct(OnRay - Start, Along);
		if (FVector::DistSquared(OnRay, OnBody) < FMath::Square(Radius + 28.0) && Distance < BestAlong && !Without.Contains(Person))
		{
			BestAlong = Distance;
			Best = Person;
			OutPoint = OnRay;
		}
	}
	return Best;
}

void UBCCrowdSubsystem::PromoteInRadius(const FVector& Position, float Radius, int32 Max, TArray<APawn*>& OutPeople)
{
	if (!IsServer())
	{
		return;
	}
	TArray<int32> Near;
	FindNear(Position, Radius, Near);
	for (const int32 Person : Near)
	{
		if (Max-- <= 0 || !GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->HasRoom())
		{
			return;
		}
		if (ABCNPCCharacter* Character = Promote(Person))
		{
			OutPeople.Add(Character);
		}
	}
}

bool UBCCrowdSubsystem::CanHandOver(const ABCNPCCharacter* Character)
{
	const int32 Person = Character ? Character->GetCrowdPerson() : INDEX_NONE;
	FBCCrowdSample Sample;
	return Residents.IsValidIndex(Person) && Evaluate(Person, GetTime(), Sample) && FVector::DistSquared2D(Sample.Position, Character->GetActorLocation()) < FMath::Square(260.0);
}

void UBCCrowdSubsystem::Demote(ABCNPCCharacter* Character)
{
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const int32 Person = Character->GetCrowdPerson();
	const bool bSame = CanHandOver(Character);
	if (Shared && Residents.IsValidIndex(Person))
	{
		FBCCrowdSample Sample;
		const bool bOnPlan = Evaluate(Person, GetTime(), Sample) && FVector::DistSquared2D(Sample.Position, Character->GetActorLocation()) < FMath::Square(260.0);
		if (bOnPlan || !Sample.bVisible)
		{
			Shared->ClearException(Person);
		}
		else
		{
			// Somewhere else than planned: stay in until the next walk.
			Shared->SetException(Person, EBCCrowdState::Away, GetTripEnd(Person));
		}
	}
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	People->HandedOver = bSame ? Character : nullptr;
	Character->Destroy();
	People->HandedOver = nullptr;
}

void UBCCrowdSubsystem::SendAway(int32 Person, float Seconds)
{
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	if (IsServer() && Shared && Residents.IsValidIndex(Person))
	{
		Shared->SetException(Person, EBCCrowdState::Away, FMath::Max(GetTime() + Seconds, GetTripEnd(Person)));
	}
}

void UBCCrowdSubsystem::KeepPictureFree(const FVector& From, const FVector& To, float Width, float Seconds)
{
	if (!IsServer())
	{
		return;
	}
	const FVector A(From.X, From.Y, 0.0);
	const FVector Z(To.X, To.Y, 0.0);
	const auto IsIn = [&A, &Z, Width](const FVector& Where) { return FMath::PointDistToSegment(FVector(Where.X, Where.Y, 0.0), A, Z) < Width; };
	for (int32 Person = 0; Person < Residents.Num(); ++Person)
	{
		// Whoever stands there, and whoever would walk through before it is over.
		bool bComes = false;
		for (float Ahead = 0.f; Ahead <= Seconds && !bComes; Ahead += 1.f)
		{
			FBCCrowdSample Sample;
			bComes = Evaluate(Person, GetTime() + Ahead, Sample) && Sample.bVisible && IsIn(Sample.Position);
		}
		if (bComes)
		{
			SendAway(Person, Seconds);
		}
	}
	// It is dark: they may go at once, and do not wait until nobody looks.
	TurnedUntil = FMath::Max(TurnedUntil, GetTime() + 0.7f);
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	TArray<ABCNPCCharacter*> Out;
	for (const TWeakObjectPtr<ABCNPCCharacter>& Weak : GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPeople())
	{
		ABCNPCCharacter* Body = Weak.Get();
		// Not whoever is in the scene. Residents and the marshal are made again by those who made them, somewhere else.
		if (Body && Body->IsAliveAndUp() && !Body->GetRide() && !Body->GetHeldBy() && IsIn(Body->GetActorLocation()) && (Body->GetFaction() == EBCAIFaction::Civilian || Body->GetFaction() == EBCAIFaction::Police)
			&& !(Missions && (Missions->IsMissionActor(Body) || Missions->IsGiver(Body))))
		{
			Out.Add(Body);
		}
	}
	for (ABCNPCCharacter* Body : Out)
	{
		SendAway(Body->GetCrowdPerson(), Seconds);
		Body->Destroy();
	}
}

void UBCCrowdSubsystem::UpdatePromotions()
{
	const UBCAISettings& Settings = UBCAISettings::Get();
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();

	// Those who have been away long enough live on.
	for (int32 Index = Shared->GetExceptions().Num() - 1; Index >= 0; --Index)
	{
		const FBCCrowdException Exception = Shared->GetExceptions()[Index];
		if (Exception.State == EBCCrowdState::Away && GetTime() > Exception.Until + 1.f)
		{
			Shared->ClearException(Exception.Person);
		}
		else if (Exception.State == EBCCrowdState::Promoted && !People->FindByPerson(Exception.Person))
		{
			// The character was destroyed by somebody else.
			Shared->SetException(Exception.Person, EBCCrowdState::Away, GetTime() + 600.f);
		}
	}

	TArray<FBCAIPlayer> Players;
	People->GetPlayers(Players);
	int32 Total = People->CountFromCrowd();
	// With six players the total is less than six full shares: everybody gets the same, not the first ones everything.
	const int32 Share = FMath::CeilToInt32(FMath::Min(Settings.PromotedPerPlayer, Settings.PromotedTotal / FMath::Max(1, Players.Num())) * UBCAISettings::GetShare());
	for (const FBCAIPlayer& Player : Players)
	{
		// Look ahead of a moving player.
		const FVector Focus = Player.Position + Player.Velocity * 1.1;
		const float Radius = Settings.PromoteRadius * UBCAISettings::GetFullRadius() + FMath::Min(static_cast<float>(Player.Velocity.Size2D()) * 0.5f, 900.f);
		int32 Mine = People->CountFromCrowdNear(Player.Position, Settings.DemoteRadius * UBCAISettings::GetFullRadius());
		TArray<int32> Near;
		FindNear(Focus, Radius, Near);
		// At most one each time: spawning is the dear part.
		int32 Spawned = 0;
		for (const int32 Person : Near)
		{
			if (Mine >= Share || Total >= Settings.PromotedTotal || Spawned >= 1 || !People->HasRoom(UBCPeopleSubsystem::Reserve))
			{
				break;
			}
			if (Veiled[Person])
			{
				// Only a friend's computer shows them yet. A bullet or a car makes them real all the same.
				continue;
			}
			if (Promote(Person))
			{
				++Mine;
				++Total;
				++Spawned;
			}
		}
		// In a full street the shares are taken, and the next passer-by would be a picture without a prompt: whoever stands beside a player can be spoken to all the same.
		if (Spawned == 0 && Mine >= Share && Total < Settings.PromotedTotal + 8 && Player.Velocity.SizeSquared2D() < FMath::Square(700.0) && People->HasRoom(UBCPeopleSubsystem::Reserve / 2))
		{
			TArray<int32> Beside;
			FindNear(Player.Position, 420.f, Beside);
			for (const int32 Person : Beside)
			{
				if (!Veiled[Person] && Promote(Person))
				{
					++Total;
					break;
				}
			}
		}
		// Whoever a gun points at must be there before the bullet is.
		if (Player.bAiming && Total < Settings.PromotedTotal + 8)
		{
			PromoteOnRay(Player.Eye, Player.Eye + Player.AimDirection * 12000.0, 130.f);
		}
	}
}

// ---- pictures

void UBCCrowdSubsystem::EnsureVisuals()
{
	if (!VisualActor)
	{
		FActorSpawnParameters Parameters;
		Parameters.ObjectFlags |= RF_Transient;
		VisualActor = GetWorld()->SpawnActor<AActor>(Parameters);
		USceneComponent* Root = NewObject<USceneComponent>(VisualActor);
		VisualActor->SetRootComponent(Root);
		Root->RegisterComponent();
	}
}

void UBCCrowdSubsystem::RemoveInstance(int32 Person)
{
	FInstance& Instance = Instances[Person];
	if (Instance.Batch == INDEX_NONE)
	{
		return;
	}
	FBatch& Batch = Batches[Instance.Batch];
	for (int32 Piece = 0; Piece < Instance.Pieces.Num(); ++Piece)
	{
		if (UInstancedSkinnedMeshComponent* Skinned = Batch.Skinned[Piece].Get())
		{
			Skinned->RemoveInstance(Instance.Pieces[Piece]);
		}
	}
	Instance.Pieces.Reset();
	UInstancedStaticMeshComponent* Static = Batch.Static.Get();
	if (Static && Instance.Slot != INDEX_NONE)
	{
		// Stand-ins keep their slot and shrink to nothing: removing one would renumber the rest.
		Static->UpdateInstanceTransform(Instance.Slot, FTransform(FQuat::Identity, FVector(0.0, 0.0, -100000.0), FVector(0.001)), true, true, true);
		Batch.Free.Add(Instance.Slot);
		Instance.Slot = INDEX_NONE;
	}
	Instance.Batch = INDEX_NONE;
}

int32 UBCCrowdSubsystem::FindBatch(const FBCResident& Resident, bool bMake)
{
	const FBCPersonLook* Look = Population->Looks.IsValidIndex(Resident.Look) ? &Population->Looks[Resident.Look] : nullptr;
	const int32 DressIndex = Look && Look->Dresses.Num() ? static_cast<int32>(Resident.Seed % Look->Dresses.Num()) : 0;
	const FIntPoint Key(Resident.Look, DressIndex);
	if (const int32* Known = BatchOf.Find(Key))
	{
		return *Known;
	}
	if (!bMake)
	{
		return INDEX_NONE;
	}
	FBatch Batch;
	Batch.Look = Resident.Look;
	Batch.Mesh = DressIndex;
	Batch.Yaw = Look ? Look->MeshYaw : 0.f;
	const float Draw = UBCAISettings::Get().DrawDistance;
	if (Look && Look->Dresses.IsValidIndex(DressIndex))
	{
		const FBCPersonDress& Dress = Look->Dresses[DressIndex];
		Batch.Clips = Dress.CrowdClips;
		for (int32 Piece = 0; Piece < Dress.Pieces.Num(); ++Piece)
		{
			USkeletalMesh* Mesh = Dress.Pieces[Piece].LoadSynchronous();
			UAnimBankData* Bank = Dress.CrowdAnims.IsValidIndex(Piece) ? Dress.CrowdAnims[Piece].LoadSynchronous() : nullptr;
			if (!Mesh || !Bank)
			{
				continue;
			}
			UInstancedSkinnedMeshComponent* Component = NewObject<UInstancedSkinnedMeshComponent>(VisualActor);
			Component->SetupAttachment(VisualActor->GetRootComponent());
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetSkinnedAssetAndUpdate(Mesh);
			Component->SetTransformProvider(Bank);
			// These people are never close. In a shop window they are found on the screen, as everything far away.
			Component->SetVisibleInRayTracing(false);
			Component->SetNumCustomDataFloats(5);
			Component->SetCullDistances(static_cast<int32>(Draw * 0.9f), static_cast<int32>(Draw));
			Component->RegisterComponent();
			GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->HideCovered(*Component, Dress);
			Batch.Skinned.Add(Component);
		}
	}
	if (Batch.Skinned.Num() == 0 && !bBorrowing)
	{
		// Without a body of their own they borrow one. Far away nobody sees whose.
		TGuardValue<bool> Guard(bBorrowing, true);
		const FBCPersonLook* Other = Look ? GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->FindDressedLook(Look->Id) : nullptr;
		const int32 Kind = Other ? Population->FindLook(Other->Id) : INDEX_NONE;
		for (int32 Dress = 0; Kind != INDEX_NONE && Dress < Other->Dresses.Num(); ++Dress)
		{
			const FBCPersonDress& Lends = Other->Dresses[Dress];
			if ((Kind == Resident.Look && Dress == DressIndex) || Lends.CrowdAnims.Num() == 0 || !Lends.CrowdAnims[0].LoadSynchronous() || Lends.Pieces.Num() == 0 || !Lends.Pieces[0].LoadSynchronous())
			{
				continue;
			}
			FBCResident Lender = Resident;
			Lender.Look = Kind;
			Lender.Seed = static_cast<uint32>(Dress);
			const int32 Theirs = FindBatch(Lender, true);
			BatchOf.Add(Key, Theirs);
			return Theirs;
		}
	}
	if (Batch.Skinned.Num() == 0)
	{
		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(VisualActor);
		Component->SetupAttachment(VisualActor->GetRootComponent());
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetStaticMesh(UBCAISettings::Get().StandInMesh.LoadSynchronous());
		Component->RegisterComponent();
		Batch.Static = Component;
	}
	const int32 Index = Batches.Add(Batch);
	BatchOf.Add(Key, Index);
	return Index;
}

void UBCCrowdSubsystem::UpdateVisuals(float DeltaTime)
{
	const APlayerController* Local = GetWorld()->GetFirstPlayerController();
	if (!Local || !Local->PlayerCameraManager || !Population)
	{
		return;
	}
	EnsureVisuals();
	const FVector Eye = Local->PlayerCameraManager->GetCameraLocation();
	// Less far while the computer is too slow.
	const double Draw = UBCAISettings::Get().DrawDistance * FMath::Lerp(0.65, 1.0, static_cast<double>(UBCAISettings::GetShare()));
	TSet<int32> TouchedStatic;
	bool bMayMake = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->IsDressed();
	bDrawn = bMayMake && bFirstRound;
	for (int32 Person = 0; Person < Current.Num(); ++Person)
	{
		const FBCCrowdSample& Sample = Current[Person];
		FInstance& Instance = Instances[Person];
		const double Squared = Sample.bVisible ? FVector::DistSquared(Sample.Position, Eye) : TNumericLimits<double>::Max();
		// A little slack stops people at the limit from flickering.
		if (Squared > FMath::Square(Draw * (Instance.Batch == INDEX_NONE ? 0.95 : 1.0)) || (Veiled[Person] && Sample.bVisible))
		{
			RemoveInstance(Person);
			continue;
		}
		// Far people need fewer updates: every second frame beyond 80 m, every fourth beyond 160 m.
		const uint32 Mask = Squared > FMath::Square(16000.0) ? 3 : Squared > FMath::Square(8000.0) ? 1 : 0;
		if (Instance.Batch != INDEX_NONE && ((Frame + Person) & Mask) != 0 && Instance.Clip == Sample.Clip && Sample.Clip != static_cast<int32>(EBCCrowdClip::SitDown))
		{
			continue;
		}

		const FBCResident& Resident = Residents[Person];
		const float Height = BCAI::HashRange(Resident.Seed, 41, 0.95f, 1.05f);
		int32 Variant = Person % BCCrowdVariants;
		if (Sample.Clip == static_cast<int32>(EBCCrowdClip::SitDown))
		{
			// A bank cannot play a clip once. Its four copies stand still, each a quarter further down.
			Variant = FMath::Clamp(static_cast<int32>(Sample.Share * BCCrowdVariants), 0, BCCrowdVariants - 1);
		}
		if (Sample.Clip == static_cast<int32>(EBCCrowdClip::Walk) || Sample.Clip == static_cast<int32>(EBCCrowdClip::Step))
		{
			// The walk that fits: friends have the speed of the one they walk with, but legs of their own.
			const float Rate = Resident.WalkSpeed / (BCCrowdStep * Height);
			for (int32 Other = 0; Other < BCCrowdVariants; ++Other)
			{
				Variant = FMath::Abs(BCCrowdWalks[Other] - Rate) < FMath::Abs(BCCrowdWalks[Variant] - Rate) ? Other : Variant;
			}
			if (Resident.Friend != INDEX_NONE && Person > Resident.Friend)
			{
				// Of two friends one takes the next rate, or they would march in step side by side.
				Variant = Variant > 0 ? Variant - 1 : 1;
			}
		}
		if (Instance.Batch != INDEX_NONE && Sample.Speed <= 0.f && Instance.Clip == Sample.Clip && Sample.Clip != static_cast<int32>(EBCCrowdClip::SitDown) && FMath::Abs(FMath::FindDeltaAngleDegrees(Instance.Yaw, Sample.Yaw)) < 0.3f && FVector::DistSquared(Instance.At, Sample.Position) < 0.25)
		{
			// Whoever sits, leans or talks costs nothing here.
			continue;
		}
		if (Instance.Batch == INDEX_NONE)
		{
			// A new kind of clothes is a set of components: one in a frame, so that a street fills over some frames and not in one long one.
			const int32 Before = Batches.Num();
			const int32 Found = FindBatch(Resident, bMayMake);
			if (Found == INDEX_NONE)
			{
				bDrawn = false;
				continue;
			}
			bMayMake = bMayMake && Batches.Num() == Before;
			Instance.Batch = Found;
			FBatch& Fresh = Batches[Instance.Batch];
			// Dirt, then two colours for the cloth and a free number for the clothing material: the order of custom data 0 and 16 to 19 of a full character.
			const TArray<float> Tint = {BCAI::HashRange(Resident.Seed, 63, 0.05f, 0.45f), BCAI::Hash01(Resident.Seed, 61), BCAI::Hash01(Resident.Seed, 62), BCAI::Hash01(Resident.Seed, 63), BCAI::Hash01(Resident.Seed, 64)};
			const FTransform Transform(FRotator(0.0, Sample.Yaw + Fresh.Yaw, 0.0), Sample.Position, FVector(Height));
			const int32 First = BCCrowdEntry(Sample.Clip, Fresh.Clips) * BCCrowdVariants + Variant;
			for (const TWeakObjectPtr<UInstancedSkinnedMeshComponent>& Skinned : Fresh.Skinned)
			{
				const FPrimitiveInstanceId Id = Skinned->AddInstance(Transform, First, true);
				Skinned->SetCustomData(Id, Tint);
				Instance.Pieces.Add(Id);
			}
			if (UInstancedStaticMeshComponent* Static = Fresh.Static.Get())
			{
				Instance.Slot = Fresh.Free.Num() ? Fresh.Free.Pop() : Static->AddInstance(FTransform::Identity, true);
			}
		}
		const FBatch& Batch = Batches[Instance.Batch];
		// Banks from before people sat and leaned do not have these clips.
		const int32 Animation = BCCrowdEntry(Sample.Clip, Batch.Clips) * BCCrowdVariants + Variant;
		const FTransform Transform(FRotator(0.0, Sample.Yaw + Batch.Yaw, 0.0), Sample.Position, FVector(Height));
		for (int32 Piece = 0; Piece < Instance.Pieces.Num(); ++Piece)
		{
			if (UInstancedSkinnedMeshComponent* Skinned = Batch.Skinned[Piece].Get())
			{
				Skinned->UpdateInstance(Instance.Pieces[Piece], Transform, Animation, true);
			}
		}
		if (UInstancedStaticMeshComponent* Static = Batch.Static.Get())
		{
			const FTransform Standing(FRotator(0.0, Sample.Yaw, 0.0), Sample.Position + FVector(0.0, 0.0, 87.0), FVector(0.42, 0.42, 1.74 * Height));
			Static->UpdateInstanceTransform(Instance.Slot, Standing, true, false, false);
			TouchedStatic.Add(Instance.Batch);
		}
		Instance.Clip = Sample.Clip;
		Instance.At = Sample.Position;
		Instance.Yaw = Sample.Yaw;
	}
	for (const int32 BatchIndex : TouchedStatic)
	{
		if (UInstancedStaticMeshComponent* Static = Batches[BatchIndex].Static.Get())
		{
			Static->MarkRenderStateDirty();
		}
	}
}
