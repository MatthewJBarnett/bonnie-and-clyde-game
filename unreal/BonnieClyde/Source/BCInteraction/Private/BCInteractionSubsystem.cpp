#include "BCInteractionSubsystem.h"

#include "BCTestMap.h"
#include "Async/Async.h"
#include "BCCarryActors.h"
#include "BCCollision.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGrowth.h"
#include "BCReady.h"
#include "BCInteractionSettings.h"
#include "BCInteractionStateComponent.h"
#include "BCInteractionTags.h"
#include "BCInteractorComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#if UE_WITH_IRIS
#include "Net/Iris/ReplicationSystem/ReplicationSystemUtil.h"
#endif
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY(LogBCInteraction);

namespace
{
	constexpr double CellSize = 5000.0;
	/** Sacks lying about in the world. A saved game takes 60. */
	constexpr int32 MostLooseSacks = 40;
	/** Seconds that something small lies on the ground when somebody's pockets were full. */
	constexpr float DroppedThingSeconds = 1800.f;
	/** Fixture number: building + 1, then one bit for a door, then the index. */
	constexpr uint32 IndexBits = 11;
	constexpr uint32 DoorFlag = 1u << IndexBits;

	uint32 MakeId(int32 Building, bool bDoor, int32 Index)
	{
		return (static_cast<uint32>(Building + 1) << (IndexBits + 1)) | (bDoor ? DoorFlag : 0u) | static_cast<uint32>(Index);
	}

	FIntPoint CellOf(const FVector& Location)
	{
		return FIntPoint(FMath::FloorToInt32(Location.X / CellSize), FMath::FloorToInt32(Location.Y / CellSize));
	}

	FText Say(const TCHAR* Text)
	{
		return FText::FromString(Text);
	}

	FBCInteractOption& Add(TArray<FBCInteractOption>& Out, const TCHAR* Action, const TCHAR* Label, float Hold = 0.f, int32 Order = 0)
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = Action;
		Option.Label = Say(Label);
		Option.Hold = Hold;
		Option.Order = Order;
		return Option;
	}

	EBCCondition ConditionOf(const AActor* Actor)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Actor);
		return Combatant ? Combatant->GetCondition() : EBCCondition::Able;
	}

	float Style(const APawn* Pawn, const TCHAR* Key)
	{
		const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
		return Person ? FMath::Max(0.1f, Person->GetStyleMod(Key)) : 1.f;
	}

	/** What marks do when nobody else gives them a meaning. */
	const TCHAR* PlainLabel(FName Kind)
	{
		// Only what somebody answers: a telephone, a radio and a hiding place promised something and did nothing. The telephone has its prompt from BCLife.
		static const TMap<FName, const TCHAR*> Labels = { { TEXT("wash"), TEXT("Wash up") }, { TEXT("stove"), TEXT("Warm your hands") } };
		const TCHAR* const* Found = Labels.Find(Kind);
		return Found ? *Found : nullptr;
	}

	/** What is behind a door that leads outdoors: "Go into the bakery". tools/doors-check.mjs reads this list: every use of a house has its word here. */
	const TCHAR* HouseWord(FName Use)
	{
		static const TMap<FName, const TCHAR*> Words = {
			{ TEXT("home"), TEXT("house") }, { TEXT("house"), TEXT("house") }, { TEXT("safehouse"), TEXT("house") }, { TEXT("bank"), TEXT("bank") }, { TEXT("train_station"), TEXT("train station") },
			{ TEXT("police"), TEXT("police station") }, { TEXT("jail"), TEXT("jail") }, { TEXT("prison"), TEXT("prison") }, { TEXT("hotel"), TEXT("hotel") }, { TEXT("lobby"), TEXT("building") },
			{ TEXT("motel"), TEXT("motel") }, { TEXT("cafe"), TEXT("cafe") }, { TEXT("bar"), TEXT("bar") }, { TEXT("speakeasy"), TEXT("bar") }, { TEXT("dancehall"), TEXT("dance hall") },
			{ TEXT("newspaper"), TEXT("newspaper office") }, { TEXT("theatre"), TEXT("theater") }, { TEXT("guns"), TEXT("gun store") }, { TEXT("tailor"), TEXT("tailor's shop") },
			{ TEXT("garage"), TEXT("garage") }, { TEXT("pawn"), TEXT("pawnshop") }, { TEXT("armory"), TEXT("armory") }, { TEXT("hospital"), TEXT("hospital") },
			{ TEXT("courthouse"), TEXT("courthouse") }, { TEXT("barber"), TEXT("barbershop") }, { TEXT("market"), TEXT("market") }, { TEXT("gym"), TEXT("gym") },
			{ TEXT("privy"), TEXT("outhouse") }, { TEXT("camp"), TEXT("shack") }, { TEXT("grocery"), TEXT("grocery store") }, { TEXT("general"), TEXT("general store") },
			{ TEXT("store"), TEXT("store") }, { TEXT("church"), TEXT("church") }, { TEXT("fence"), TEXT("office") }, { TEXT("feed"), TEXT("feed store") }, { TEXT("jeweler"), TEXT("jewelry store") },
			{ TEXT("drugs"), TEXT("drugstore") }, { TEXT("barn"), TEXT("barn") }, { TEXT("stable"), TEXT("stable") }, { TEXT("warehouse"), TEXT("warehouse") },
			{ TEXT("mill"), TEXT("mill") }, { TEXT("office"), TEXT("office") }, { TEXT("oilfield"), TEXT("office") }, { TEXT("shed"), TEXT("shed") }, { TEXT("bathhouse"), TEXT("bathhouse") },
			{ TEXT("still"), TEXT("still") }, { TEXT("airfield"), TEXT("airfield building") }, { TEXT("grain"), TEXT("grain elevator") }, { TEXT("racetrack"), TEXT("racetrack building") },
			{ TEXT("quarry"), TEXT("quarry building") }, { TEXT("mine"), TEXT("mine") }, { TEXT("lake"), TEXT("lake house") }, { TEXT("ruin"), TEXT("ruin") }, { TEXT("ranch"), TEXT("ranch house") },
			{ TEXT("radio"), TEXT("radio store") }, { TEXT("cave"), TEXT("cave") }, { TEXT("parts"), TEXT("auto parts store") }, { TEXT("hardware"), TEXT("hardware store") },
			{ TEXT("dry"), TEXT("dry goods store") }, { TEXT("pool"), TEXT("pool hall") }, { TEXT("bakery"), TEXT("bakery") }, { TEXT("laundry"), TEXT("laundry") },
			{ TEXT("shoes"), TEXT("shoe store") }, { TEXT("butcher"), TEXT("butcher shop") }, { TEXT("undertaker"), TEXT("funeral home") } };
		const TCHAR* const* Found = Words.Find(Use);
		return Found ? *Found : TEXT("house");
	}

	FString ClosedUntil(float OpenHour)
	{
		const int32 Hour = FMath::Clamp(FMath::FloorToInt32(OpenHour), 0, 23);
		return FString::Printf(TEXT("Closed until %d in the %s"), Hour % 12 == 0 ? 12 : Hour % 12, Hour >= 17 ? TEXT("evening") : Hour >= 12 ? TEXT("afternoon") : TEXT("morning"));
	}

	/** From here on a door that leads outdoors says what it is. */
	constexpr float DoorRange = 300.f;
}

// ---------------------------------------------------------------- life

void UBCInteractionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Art = UBCInteractionSettings::Get().Art.LoadSynchronous();
	Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	LoadPlaces();
	if (!Art)
	{
		BCReady::Silent(FName(*UBCInteractionSettings::Get().Art.ToString()), TEXT("Sacks and other things that are carried are plain boxes. build_all.py, step interaction."));
	}
	BCReady::Watch(TEXT("prompts"), this, [this](FString& Words)
	{
		int32 Speakers = 0;
		for (const TWeakObjectPtr<UObject>& One : Providers)
		{
			Speakers += One.IsValid() ? 1 : 0;
		}
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		const UBCInteractorComponent* Hand = Player ? Player->FindComponentByClass<UBCInteractorComponent>() : nullptr;
		TArray<FBCThingView> Things;
		if (Hand)
		{
			Hand->FindThings(4000.0, Things);
		}
		Words = FString::Printf(TEXT("%d buildings, %d modules offer something, %d things within 40 m%s"), Places.Num(), Speakers, Things.Num(), Hand ? TEXT("") : TEXT(", and the player has no part that uses the E key"));
		return !Hand || Places.Num() == 0 || Speakers < 4 ? BCReady::EAnswer::No : Things.IsEmpty() ? BCReady::EAnswer::NotNow : BCReady::EAnswer::Yes;
	});
	BCGrowth::Watch(TEXT("sacks"), this, 0, [this] { return static_cast<double>(Bags.Num()); });
}

void UBCInteractionSubsystem::Deinitialize()
{
	Providers.Reset();
	Waiting.Reset();
	Bags.Reset();
	Bodies.Reset();
	Seats.Reset();
	State = nullptr;
	Super::Deinitialize();
}

TStatId UBCInteractionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCInteractionSubsystem, STATGROUP_Tickables);
}

bool UBCInteractionSubsystem::IsServer() const
{
	return GetWorld() && GetWorld()->GetNetMode() != NM_Client;
}

APawn* UBCInteractionSubsystem::GetPerson(const APlayerController* Controller)
{
	if (!Controller)
	{
		return nullptr;
	}
	const IBCPlayerInterface* Player = Cast<IBCPlayerInterface>(Controller);
	APawn* Person = Player ? Player->GetPlayerCharacter() : nullptr;
	return Person ? Person : ToRawPtr(Controller->GetPawn());
}

void UBCInteractionSubsystem::Raise(const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount) const
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(Tag, Instigator, Target, Where, Name, Amount);
	}
}

void UBCInteractionSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!IsServer())
	{
		return;
	}
	if ((PeopleIn -= DeltaTime) <= 0.f)
	{
		PeopleIn = 0.2f;
		ServerPlayers();
		ServerDoors();
	}
}

// ---------------------------------------------------------------- buildings

/** On a worker thread while the world loads: nothing in here may touch an object of the engine. The file has 600,000 values, and is forgotten again at the end. */
static FBCPlaceTables ReadPlaces(const FString& Path)
{
	FBCPlaceTables Out;
	TArray<TSharedPtr<FJsonValue>> Rows;
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogBCInteraction, Warning, TEXT("No data file %s"), *Path);
			return Out;
		}
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Rows))
		{
			UE_LOG(LogBCInteraction, Error, TEXT("Bad JSON in %s: %s"), *Path, *Reader->GetErrorMessage());
			return Out;
		}
	}
	TArray<FBCPlace>& Places = Out.Places;
	Places.Reserve(Rows.Num());
	const auto Name = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Key)
	{
		FString Text;
		return Object->TryGetStringField(Key, Text) && !Text.IsEmpty() ? FName(*Text) : NAME_None;
	};
	const auto Number = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Key, double Default = 0.0)
	{
		double Value = Default;
		Object->TryGetNumberField(Key, Value);
		return Value;
	};
	const auto Flag = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Key)
	{
		bool bValue = false;
		return Object->TryGetBoolField(Key, bValue) && bValue;
	};
	const auto List = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Key, TArray<TSharedPtr<FJsonObject>>& Found)
	{
		Found.Reset();
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object->TryGetArrayField(Key, Values) && Values)
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				// Rows that are no objects keep their place, so that numbers mean the same on every machine.
				Found.Add(Value.IsValid() && Value->TryGetObject(Entry) && Entry ? *Entry : TSharedPtr<FJsonObject>(MakeShared<FJsonObject>()));
			}
		}
	};

	TArray<TSharedPtr<FJsonObject>> Parts;
	for (const TSharedPtr<FJsonValue>& RowValue : Rows)
	{
		const TSharedPtr<FJsonObject>* RowPointer = nullptr;
		if (!RowValue.IsValid() || !RowValue->TryGetObject(RowPointer) || !RowPointer || Places.Num() >= (1 << 19))
		{
			continue;
		}
		const TSharedPtr<FJsonObject>& Row = *RowPointer;
		const int32 Index = Places.Num();
		FBCPlace& Place = Places.AddDefaulted_GetRef();
		Place.Index = Index;
		Place.BuildingId = Name(Row, TEXT("id"));
		Place.LocationId = Name(Row, TEXT("loc"));
		Place.Id = Place.LocationId.IsNone() ? Place.BuildingId : Place.LocationId;
		Row->TryGetStringField(TEXT("name"), Place.Name);
		Place.Use = Name(Row, TEXT("use"));
		Place.Town = Name(Row, TEXT("town"));
		Place.District = Name(Row, TEXT("district"));
		Place.Owner = Name(Row, TEXT("owner"));
		Place.Transform = FTransform(FRotator(0.0, Number(Row, TEXT("yaw")), 0.0), FVector(Number(Row, TEXT("x")), Number(Row, TEXT("y")), Number(Row, TEXT("z"))));
		Place.HalfSize = FVector2D(Number(Row, TEXT("d")) * 0.5, Number(Row, TEXT("w")) * 0.5);
		Place.Height = static_cast<float>(Number(Row, TEXT("h"), 300.0));
		Place.bEnter = Flag(Row, TEXT("enter"));
		Place.bBoarded = Flag(Row, TEXT("boarded"));
		const TArray<TSharedPtr<FJsonValue>>* Hours = nullptr;
		if (Row->TryGetArrayField(TEXT("hours"), Hours) && Hours && Hours->Num() == 2)
		{
			Place.OpenHour = static_cast<float>((*Hours)[0]->AsNumber());
			Place.CloseHour = static_cast<float>((*Hours)[1]->AsNumber());
			Place.bHasHours = !(Place.OpenHour <= 0.f && Place.CloseHour >= 24.f);
		}

		TMap<FName, FName> RoomKinds;
		List(Row, TEXT("rooms"), Parts);
		for (const TSharedPtr<FJsonObject>& Room : Parts)
		{
			RoomKinds.Add(Name(Room, TEXT("id")), Name(Room, TEXT("k")));
		}
		List(Row, TEXT("doors"), Parts);
		for (int32 I = 0; I < Parts.Num() && I < (1 << IndexBits); ++I)
		{
			const TSharedPtr<FJsonObject>& Part = Parts[I];
			FBCDoorInfo& Door = Place.Doors.AddDefaulted_GetRef();
			Door.Id = MakeId(Index, true, I);
			Door.Building = Index;
			Door.Kind = Name(Part, TEXT("k"));
			Door.RoomA = Name(Part, TEXT("a"));
			Door.RoomB = Name(Part, TEXT("b"));
			Door.Local = FVector(Number(Part, TEXT("x")), Number(Part, TEXT("y")), Number(Part, TEXT("z")));
			Door.Location = Place.Transform.TransformPosition(Door.Local);
			Door.bAlongY = Name(Part, TEXT("ax")) != TEXT("x");
			Door.Width = static_cast<float>(FMath::Max(40.0, Number(Part, TEXT("w"), 90.0)));
			Door.Height = static_cast<float>(FMath::Max(100.0, Number(Part, TEXT("h"), 210.0)));
			Door.bLocked = Flag(Part, TEXT("lock"));
			Door.bMain = Flag(Part, TEXT("main"));
			Door.bOutside = Door.RoomA == TEXT("out") || Door.RoomB == TEXT("out");
		}
		List(Row, TEXT("marks"), Parts);
		for (int32 I = 0; I < Parts.Num() && I < (1 << IndexBits); ++I)
		{
			const TSharedPtr<FJsonObject>& Part = Parts[I];
			FBCMark& Mark = Place.Marks.AddDefaulted_GetRef();
			Mark.Id = MakeId(Index, false, I);
			Mark.Building = Index;
			Mark.Name = Name(Part, TEXT("id"));
			Mark.Kind = Name(Part, TEXT("t"));
			Mark.Role = Name(Part, TEXT("role"));
			Mark.Item = Name(Part, TEXT("item"));
			Mark.Room = Name(Part, TEXT("room"));
			Mark.RoomKind = RoomKinds.FindRef(Mark.Room);
			Mark.Location = Place.Transform.TransformPosition(FVector(Number(Part, TEXT("x")), Number(Part, TEXT("y")), Number(Part, TEXT("z"))));
			Mark.Yaw = static_cast<float>(FRotator::NormalizeAxis(Place.Transform.Rotator().Yaw + Number(Part, TEXT("r"))));
		}

		Out.PlaceIds.FindOrAdd(Place.BuildingId, Index);
		Out.PlaceIds.FindOrAdd(Place.Id, Index);
		// Yards reach a few metres past the walls.
		const double Reach = Place.HalfSize.Size() + 1500.0;
		const FVector Centre = Place.Transform.GetLocation();
		const FIntPoint Low = CellOf(Centre - FVector(Reach, Reach, 0.0));
		const FIntPoint High = CellOf(Centre + FVector(Reach, Reach, 0.0));
		for (int32 X = Low.X; X <= High.X; ++X)
		{
			for (int32 Y = Low.Y; Y <= High.Y; ++Y)
			{
				Out.Grid.FindOrAdd(FIntPoint(X, Y)).Add(Index);
			}
		}
	}
	return Out;
}

void UBCInteractionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		const FString Path = FPaths::ProjectContentDir() / TEXT("Data/buildings.json");
		Reading = Async(EAsyncExecution::ThreadPool, [Path]() { return ReadPlaces(Path); });
	}
}

void UBCInteractionSubsystem::LoadPlaces()
{
	if (!Reading.IsValid())
	{
		return;
	}
	// Normally finished long ago: loading the map takes longer.
	FBCPlaceTables Tables = Reading.Consume();
	Places = MoveTemp(Tables.Places);
	PlaceIds = MoveTemp(Tables.PlaceIds);
	Grid = MoveTemp(Tables.Grid);
	UE_LOG(LogBCInteraction, Log, TEXT("%d buildings with doors and use points"), Places.Num());
}


const FBCPlace* UBCInteractionSubsystem::FindPlace(FName Id) const
{
	const int32* Index = PlaceIds.Find(Id);
	return Index ? &Places[*Index] : nullptr;
}

const FBCPlace* UBCInteractionSubsystem::FindPlaceAt(const FVector& Location, float Margin) const
{
	const TArray<int32>* Cell = Grid.Find(CellOf(Location));
	const FBCPlace* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	if (Cell)
	{
		for (const int32 Index : *Cell)
		{
			const FBCPlace& Place = Places[Index];
			// Inside beats beside.
			const double Distance = FVector::DistSquared2D(Location, Place.Transform.GetLocation()) + (Place.Contains(Location) ? 0.0 : 1.e10);
			if (Distance < BestDistance && Place.Contains(Location, Margin))
			{
				BestDistance = Distance;
				Best = &Place;
			}
		}
	}
	return Best;
}

void UBCInteractionSubsystem::GetPlacesNear(const FVector& Location, float Radius, TArray<const FBCPlace*>& Out) const
{
	Out.Reset();
	const FIntPoint Low = CellOf(Location - FVector(Radius, Radius, 0.f));
	const FIntPoint High = CellOf(Location + FVector(Radius, Radius, 0.f));
	TSet<int32> Seen;
	for (int32 X = Low.X; X <= High.X; ++X)
	{
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			if (const TArray<int32>* Cell = Grid.Find(FIntPoint(X, Y)))
			{
				for (const int32 Index : *Cell)
				{
					bool bKnown = false;
					Seen.Add(Index, &bKnown);
					if (!bKnown && FVector::Dist2D(Places[Index].Transform.GetLocation(), Location) < Radius + Places[Index].HalfSize.Size())
					{
						Out.Add(&Places[Index]);
					}
				}
			}
		}
	}
}

const FBCPlace* UBCInteractionSubsystem::PlaceOf(uint32 Fixture) const
{
	const int32 Index = static_cast<int32>(Fixture >> (IndexBits + 1)) - 1;
	return Places.IsValidIndex(Index) ? &Places[Index] : nullptr;
}

const FBCMark* UBCInteractionSubsystem::FindMark(uint32 Fixture) const
{
	const FBCPlace* Place = (Fixture & DoorFlag) ? nullptr : PlaceOf(Fixture);
	const int32 Index = static_cast<int32>(Fixture & (DoorFlag - 1));
	return Place && Place->Marks.IsValidIndex(Index) ? &Place->Marks[Index] : nullptr;
}

const FBCDoorInfo* UBCInteractionSubsystem::FindDoor(uint32 Fixture) const
{
	const FBCPlace* Place = (Fixture & DoorFlag) ? PlaceOf(Fixture) : nullptr;
	const int32 Index = static_cast<int32>(Fixture & (DoorFlag - 1));
	return Place && Place->Doors.IsValidIndex(Index) ? &Place->Doors[Index] : nullptr;
}

void UBCInteractionSubsystem::GetFixturesNear(const FVector& Location, float Radius, TArray<uint32>& Out) const
{
	Out.Reset();
	const TArray<int32>* Cell = Grid.Find(CellOf(Location));
	if (!Cell)
	{
		return;
	}
	const auto IsNear = [&Location, Radius](const FVector& Point)
	{
		return FVector::DistSquared2D(Point, Location) < FMath::Square(Radius) && FMath::Abs(Point.Z + 90.0 - Location.Z) < 170.0;
	};
	for (const int32 Index : *Cell)
	{
		const FBCPlace& Place = Places[Index];
		if (FVector::Dist2D(Place.Transform.GetLocation(), Location) > Place.HalfSize.Size() + 1500.0)
		{
			continue;
		}
		for (const FBCDoorInfo& Door : Place.Doors)
		{
			if (IsNear(Door.Location))
			{
				Out.Add(Door.Id);
			}
		}
		for (const FBCMark& Mark : Place.Marks)
		{
			if (Mark.Kind != TEXT("cover") && IsNear(Mark.Location))
			{
				Out.Add(Mark.Id);
			}
		}
	}
}

// ---------------------------------------------------------------- state

void UBCInteractionSubsystem::SetState(UBCInteractionStateComponent* InState)
{
	State = InState;
}

uint8 UBCInteractionSubsystem::GetMarkBits(uint32 Fixture) const
{
	return State ? State->GetBits(Fixture) : 0;
}

void UBCInteractionSubsystem::SetMarkBits(uint32 Fixture, uint8 Bits)
{
	if (State && IsServer() && (FindMark(Fixture) || FindDoor(Fixture)))
	{
		State->SetBits(Fixture, Bits);
	}
}

// ---------------------------------------------------------------- doors

AActor* UBCInteractionSubsystem::FindDoorActor(const FBCDoorInfo& Door) const
{
	const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	return Buildings && Places.IsValidIndex(Door.Building) ? Buildings->GetDoor(Places[Door.Building].BuildingId, static_cast<int32>(Door.Id & (DoorFlag - 1))) : nullptr;
}

bool UBCInteractionSubsystem::IsDoorOpen(uint32 Fixture) const
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	const IBCDoorInterface* Actor = Door ? Cast<IBCDoorInterface>(FindDoorActor(*Door)) : nullptr;
	return Actor && Actor->IsDoorOpen();
}

bool UBCInteractionSubsystem::IsDoorBroken(uint32 Fixture) const
{
	return (GetMarkBits(Fixture) & BCDoorBits::Broken) != 0;
}

bool UBCInteractionSubsystem::IsDoorLocked(uint32 Fixture) const
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	if (!Door || IsDoorBroken(Fixture))
	{
		return false;
	}
	if (const IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(*Door)))
	{
		return Actor->IsDoorLocked();
	}
	// Not loaded on this machine: as the plan and the clock have it.
	const FBCPlace& Place = Places[Door->Building];
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	return Door->bLocked || (Door->bOutside && Place.bHasHours && Game && !Place.IsOpenAt(Game->Hour));
}

void UBCInteractionSubsystem::SetDoorOpen(uint32 Fixture, bool bOpen, const AActor* By)
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	if (!Door || !IsServer())
	{
		return;
	}
	IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(*Door));
	if (!Actor)
	{
		Waiting.FindOrAdd(Fixture).Open = bOpen ? 1 : 0;
		return;
	}
	if (Actor->IsDoorOpen() == bOpen)
	{
		return;
	}
	AActor* Person = const_cast<AActor*>(By);
	if (bOpen)
	{
		if (Actor->IsDoorLocked() || !Actor->UseDoor(Person))
		{
			Actor->UnlockDoor(Person, true);
		}
		Raise(BCInteractionTags::DoorOpened, Person, nullptr, Door->Location, Places[Door->Building].Id, static_cast<float>(Fixture));
	}
	else
	{
		Actor->UseDoor(Person);
	}
}

void UBCInteractionSubsystem::PredictDoor(uint32 Fixture, const APawn* By) const
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	if (IBCDoorInterface* Actor = Door && !IsServer() ? Cast<IBCDoorInterface>(FindDoorActor(*Door)) : nullptr)
	{
		Actor->PredictUse(By);
	}
}

void UBCInteractionSubsystem::SetDoorLocked(uint32 Fixture, bool bLocked)
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	if (!Door || !IsServer() || IsDoorBroken(Fixture))
	{
		return;
	}
	IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(*Door));
	if (!Actor)
	{
		FWaitingDoor& Later = Waiting.FindOrAdd(Fixture);
		Later.Locked = bLocked ? 1 : 0;
		Later.Open = bLocked ? 0 : Later.Open;
		return;
	}
	if (bLocked && Actor->IsDoorOpen())
	{
		Actor->UseDoor(nullptr);
	}
	Actor->SetDoorLocked(bLocked);
}

void UBCInteractionSubsystem::OnDoorForced(const FBCDoorInfo& Door, AActor* By)
{
	if (!State || IsDoorBroken(Door.Id))
	{
		return;
	}
	State->SetBits(Door.Id, GetMarkBits(Door.Id) | BCDoorBits::Broken);
	Raise(BCInteractionTags::DoorForced, By, nullptr, Door.Location, Places[Door.Building].Id, static_cast<float>(Door.Id));
}

void UBCInteractionSubsystem::MakeNoise(const FVector& Location, AActor* By, float Radius) const
{
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		FBCAIStimulus Noise;
		Noise.Type = EBCAIStimulus::Noise;
		Noise.Position = Location;
		Noise.Radius = Radius;
		Noise.Severity = 0.8f;
		Noise.Source = By;
		Noise.Crime = TEXT("burglary");
		People->ReportStimulus(Noise);
	}
}

void UBCInteractionSubsystem::BreakDoor(uint32 Fixture, const AActor* By)
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	if (!Door || !IsServer() || IsDoorBroken(Fixture))
	{
		return;
	}
	AActor* Person = const_cast<AActor*>(By);
	IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(*Door));
	bool bGave = false;
	for (int32 Try = 0; Actor && Try < 12 && !bGave; ++Try)
	{
		bGave = Actor->KickDoor(Person, 1.f);
	}
	if (bGave)
	{
		OnDoorForced(*Door, Person);
	}
	else
	{
		// Too strong for a boot, or not loaded: at least it no longer keeps anybody out.
		SetDoorOpen(Fixture, true, By);
	}
	MakeNoise(Door->Location, Person, 2800.f);
}

void UBCInteractionSubsystem::ServerDoors()
{
	// What was asked of doors before their part of the map had loaded.
	for (auto It = Waiting.CreateIterator(); It; ++It)
	{
		const FBCDoorInfo* Door = FindDoor(It->Key);
		if (!Door)
		{
			It.RemoveCurrent();
			continue;
		}
		IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(*Door));
		if (!Actor)
		{
			continue;
		}
		const FWaitingDoor Asked = It->Value;
		It.RemoveCurrent();
		if (Asked.Locked == 0)
		{
			Actor->SetDoorLocked(false);
		}
		if (Asked.Open >= 0 && Actor->IsDoorOpen() != (Asked.Open == 1))
		{
			if (Asked.Open == 1)
			{
				Actor->UnlockDoor(nullptr, true);
			}
			else
			{
				Actor->UseDoor(nullptr);
			}
		}
		if (Asked.Locked == 1)
		{
			Actor->SetDoorLocked(true);
		}
	}
}

void UBCInteractionSubsystem::ServerPlayers()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Controller = It->Get();
		if (Controller && Controller->PlayerState && !Controller->FindComponentByClass<UBCInteractorComponent>())
		{
			UBCInteractorComponent* Interactor = NewObject<UBCInteractorComponent>(Controller, TEXT("Interactor"));
			Interactor->SetIsReplicated(true);
			Controller->AddInstanceComponent(Interactor);
			Interactor->RegisterComponent();
		}
		// Whoever draws a gun with full arms lets go of what is in them.
		APawn* Person = GetPerson(Controller);
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (Person && Combatant && !Combatant->IsHolstered() && Combatant->GetEquipped() != TEXT("fists") && !Combatant->GetEquipped().IsNone())
		{
			TArray<AActor*> Carried;
			GetCarried(Person, Carried);
			for (AActor* Thing : Carried)
			{
				if (ABCBag* Bag = Cast<ABCBag>(Thing); Bag && Bag->GetSlot() > 0)
				{
					Bag->DropBag(Person->GetActorForwardVector() * 60.f);
				}
			}
			if (FindBodyOn(Person))
			{
				CarryPerson(Person, nullptr);
			}
		}
	}
	Seats.RemoveAll([](const TObjectPtr<ABCSeatAnchor>& Seat) { return !IsValid(Seat); });
}

// ---------------------------------------------------------------- what can be done

void UBCInteractionSubsystem::RegisterProvider(UObject* Provider)
{
	if (Cast<IBCInteractionProviderInterface>(Provider))
	{
		Providers.AddUnique(Provider);
	}
}

void UBCInteractionSubsystem::UnregisterProvider(UObject* Provider)
{
	Providers.Remove(Provider);
}

bool UBCInteractionSubsystem::CanUse(const APawn* By) const
{
	if (!IsValid(By))
	{
		return false;
	}
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	if (Combatant && (Combatant->GetCondition() != EBCCondition::Able || Combatant->IsBeingHeld()))
	{
		return false;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const APlayerState* Player = By->GetPlayerState();
	return !Law || !Player || Law->GetCustody(Player) != EBCCustody::Held;
}

bool UBCInteractionSubsystem::FindHandle(uint32 Fixture, const FVector& From, FVector& Out) const
{
	const FBCDoorInfo* Door = FindDoor(Fixture);
	const IBCDoorInterface* Leaf = Door ? Cast<IBCDoorInterface>(FindDoorActor(*Door)) : nullptr;
	if (!Leaf)
	{
		return false;
	}
	Out = Leaf->GetHandlePosition(From);
	return true;
}

bool UBCInteractionSubsystem::DescribeTarget(const FBCInteractTarget& Target, const APawn* By, FVector& OutLocation, FText& OutName) const
{
	OutName = FText::GetEmpty();
	if (Target.Fixture != 0)
	{
		if (const FBCDoorInfo* Door = FindDoor(Target.Fixture))
		{
			OutLocation = Door->Location + FVector(0.f, 0.f, 105.f);
			// The name on the sign, for whoever stands outside. A house has none, and a place of the map brings its own.
			const FBCPlace& House = Places[Door->Building];
			if (Door->bOutside && By && !House.Contains(By->GetActorLocation(), -20.f))
			{
				const UBCDataSubsystem* Data = House.LocationId.IsNone() ? nullptr : UBCDataSubsystem::Get(this);
				const FBCLocation* Known = Data ? Data->FindLocation(House.LocationId) : nullptr;
				const FString Sign = Known ? Known->Name : House.Name;
				OutName = Sign == TEXT("House") || Sign == House.BuildingId.ToString() ? FText::GetEmpty() : FText::FromString(Sign);
			}
			return true;
		}
		if (const FBCMark* Mark = FindMark(Target.Fixture))
		{
			OutLocation = Mark->Location + FVector(0.f, 0.f, 100.f);
			return true;
		}
		return false;
	}
	AActor* Actor = Target.Actor;
	if (!IsValid(Actor))
	{
		return false;
	}
	OutLocation = Actor->GetActorLocation();
	if (const IBCTrainInterface* Train = Cast<IBCTrainInterface>(Actor))
	{
		OutLocation = By ? By->GetActorLocation() + By->GetActorForwardVector() * 70.f + FVector(0.f, 0.f, 30.f) : OutLocation;
		OutName = Say(TEXT("Cab"));
		return true;
	}
	if (const IBCInteractableInterface* Thing = BCInteract::Find<IBCInteractableInterface>(Actor))
	{
		Thing->GetInteractLocation(OutLocation);
		OutName = Thing->GetInteractName();
	}
	else if (const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor))
	{
		OutName = FText::FromString(Person->GetPersonName());
	}
	else if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Actor))
	{
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		OutName = FText::FromString(Readout.Name);
		const int32 Seat = By ? Vehicle->FindSeatNear(By->GetActorLocation(), true) : INDEX_NONE;
		OutLocation = Seat != INDEX_NONE ? Vehicle->GetDoorTransform(Seat).GetLocation() + FVector(0.f, 0.f, 90.f) : OutLocation;
	}
	else if (const APawn* Pawn = Cast<APawn>(Actor); Pawn && Pawn->GetPlayerState())
	{
		OutName = FText::FromString(Pawn->GetPlayerState()->GetPlayerName());
	}
	return true;
}

bool UBCInteractionSubsystem::CanReach(const FBCInteractTarget& Target, const APawn* By, float Range, float Slack) const
{
	FVector Location;
	FText Unused;
	if (!By || !DescribeTarget(Target, By, Location, Unused))
	{
		return false;
	}
	const FVector Eye = By->GetPawnViewLocation();
	const FVector Body = By->GetActorLocation();
	const double Reach = Range + Slack;
	if (FVector::DistSquared2D(Body, Location) > FMath::Square(Reach) || FMath::Abs(Body.Z - Location.Z) > 200.0 + Slack)
	{
		// A car is long: near its body counts too.
		const FBox Box = Target.Actor && Cast<IBCVehicleInterface>(Target.Actor.Get()) ? Target.Actor->GetComponentsBoundingBox() : FBox(ForceInit);
		if (!Box.IsValid || Box.ComputeSquaredDistanceToPoint(Body) > FMath::Square(Reach * 0.7))
		{
			return false;
		}
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCReach), false, By);
	if (Target.Actor)
	{
		Params.AddIgnoredActor(Target.Actor);
	}
	TArray<AActor*> Mine;
	GetCarried(By, Mine);
	Params.AddIgnoredActors(Mine);
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Location, ECC_Visibility, Params))
	{
		return true;
	}
	// The counter in front of the till, or the door itself.
	return FVector::DistSquared(Hit.ImpactPoint, Location) < FMath::Square(85.0) || (Hit.GetActor() && Hit.GetActor()->IsA<APawn>()) || (Target.Actor && IsAcrossCounter(Body, Location));
}

bool UBCInteractionSubsystem::IsAcrossCounter(const FVector& Customer, const FVector& Clerk) const
{
	// Bars and brass are there to be spoken through: whoever stands at a counter reaches the person behind it.
	TArray<uint32> Near;
	GetFixturesNear(Customer, 130.f, Near);
	for (const uint32 Fixture : Near)
	{
		const FBCMark* Mark = FindMark(Fixture);
		if (Mark && Mark->Kind == TEXT("counter") && FVector::DistSquared2D(Mark->Location, Clerk) < FMath::Square(270.0))
		{
			return true;
		}
	}
	return false;
}

void UBCInteractionSubsystem::BuildOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	Out.Reset();
	if (!CanUse(By))
	{
		return;
	}
	if (Target.Fixture != 0)
	{
		if (const FBCDoorInfo* Door = FindDoor(Target.Fixture))
		{
			AddDoorOptions(*Door, By, Out);
		}
		else if (const FBCMark* Mark = FindMark(Target.Fixture))
		{
			AddMarkOptions(*Mark, By, Out);
		}
	}
	else if (IsValid(Target.Actor) && Target.Actor != By)
	{
		if (const IBCInteractableInterface* Thing = BCInteract::Find<IBCInteractableInterface>(Target.Actor))
		{
			Thing->GetInteractOptions(By, Out);
		}
		if (const IBCTrainInterface* Train = Cast<IBCTrainInterface>(Target.Actor.Get()))
		{
			// In the cab, whoever stands there has the levers. The vehicle module asks its own server.
			if (Train->FindCarOf(By) == 0)
			{
				const bool bMoving = FMath::Abs(Train->GetTrainSpeed()) > 30.f;
				Add(Out, TEXT("train"), bMoving ? TEXT("Brake") : TEXT("Speed up")).Payload = bMoving ? -1 : 1;
				Add(Out, TEXT("train_whistle"), TEXT("Whistle"), 0.3f, 1);
			}
		}
		else if (Cast<IBCVehicleInterface>(Target.Actor.Get()))
		{
			AddVehicleOptions(Target.Actor, By, Out);
		}
		else if (APawn* Person = Cast<APawn>(Target.Actor.Get()))
		{
			AddPersonOptions(Person, By, Out);
		}
	}
	for (const TWeakObjectPtr<UObject>& Provider : Providers)
	{
		if (const IBCInteractionProviderInterface* Extra = Cast<IBCInteractionProviderInterface>(Provider.Get()))
		{
			Extra->AddOptions(Target, By, Out);
		}
	}
	// Buttons that the small game does without, whoever added them.
	Out.RemoveAll([this](const FBCInteractOption& Option) { return BCTestMap::IsLeftOut(GetWorld(), Option.Action); });
	for (FBCInteractOption& Option : Out)
	{
		// People, cars and things on the ground answer from three metres, like doors. What the hands do at a drawer or a safe keeps its own reach.
		Option.Range = Option.Range >= 200.f ? FMath::Max(Option.Range, DoorRange) : Option.Range;
	}
	Out.StableSort([](const FBCInteractOption& A, const FBCInteractOption& B) { return A.Order < B.Order; });
}

void UBCInteractionSubsystem::AddDoorOptions(const FBCDoorInfo& Door, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const FBCPlace& Place = Places[Door.Building];
	if (!Place.bEnter)
	{
		// There are no rooms behind it, so it can't be opened, kicked in or picked. One knock, one answer, and then it is a wall.
		if (Door.bOutside && !(GetMarkBits(Door.Id) & BCDoorBits::Knocked))
		{
			FBCInteractOption& Knock = Add(Out, TEXT("knock"), TEXT("Knock"));
			Knock.Range = 170.f;
			Knock.Clip = TEXT("reach");
		}
		return;
	}
	const IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(Door));
	if (!Actor || IsDoorBroken(Door.Id))
	{
		return;
	}
	const int32 Level = Actor->GetLockLevel();
	if (Actor->IsDoorOpen())
	{
		if (Level < 3 && Door.Kind != TEXT("cell"))
		{
			Add(Out, TEXT("close_door"), TEXT("Close")).Range = 190.f;
		}
		return;
	}
	// The latch turns from inside.
	const bool bInside = Door.bOutside && Place.Contains(By->GetActorLocation(), -20.f);
	// A mission keeps its shop open whatever the clock says. The lock itself, as on a back door, still counts.
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	const bool bKeptOpen = Door.bOutside && !Door.bLocked && Missions && Missions->KeepsOpen(Place.Id);
	if (!Actor->IsDoorLocked() || (bInside && Level < 3) || bKeptOpen)
	{
		const FString Label = !Door.bOutside ? FString(TEXT("Open")) : bInside ? FString(TEXT("Go outside"))
			: FString::Printf(TEXT("Go into the %s%s"), Place.bBoarded ? TEXT("empty ") : TEXT(""), HouseWord(Place.Use));
		Add(Out, TEXT("open_door"), *Label).Range = Door.bOutside && !bInside ? DoorRange : 190.f;
		return;
	}
	if (Actor->CanBeKicked() && Door.Kind != TEXT("cell"))
	{
		FBCInteractOption& Force = Add(Out, TEXT("force_door"), TEXT("Kick it in"), Level > 1 ? 1.4f : 0.8f, 20);
		Force.Clip = TEXT("kick_door");
		Force.Range = 170.f;
		Force.bCrime = true;
	}
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	FBCInteractOption& Shut = Add(Out, TEXT("locked"), TEXT("Locked"), 0.f, -5);
	Shut.Range = Door.bOutside && !bInside ? DoorRange : 190.f;
	Shut.Refusal = Say(TEXT("This door is locked"));
	if (Door.bOutside && Place.bBoarded)
	{
		Shut.Label = Say(TEXT("Boarded up"));
		Shut.Refusal = Say(TEXT("This place has closed for good"));
	}
	else if (Door.bOutside && Place.bHasHours && !Door.bLocked && Game && !Place.IsOpenAt(Game->Hour))
	{
		Shut.Label = FText::FromString(FString::Printf(TEXT("The %s is closed"), HouseWord(Place.Use)));
		Shut.Refusal = FText::FromString(ClosedUntil(Place.OpenHour));
	}
}

void UBCInteractionSubsystem::AddMarkOptions(const FBCMark& Mark, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	if (Mark.Kind == TEXT("seat"))
	{
		if (!FindSeat(Mark.Id) && Cast<IBCCharacterInterface>(By))
		{
			FBCInteractOption& Sit = Add(Out, TEXT("sit"), TEXT("Sit down"), 0.f, 30);
			Sit.Range = 130.f;
		}
		return;
	}
	if (const TCHAR* Label = PlainLabel(Mark.Kind))
	{
		FBCInteractOption& Use = Add(Out, TEXT("use_mark"), Label, 0.f, 25);
		Use.Range = 150.f;
		Use.Clip = TEXT("use");
	}
}

void UBCInteractionSubsystem::AddPersonOptions(APawn* Person, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const EBCCondition Condition = ConditionOf(Person);
	const IBCCharacterInterface* Member = Cast<IBCCharacterInterface>(Person);
	const bool bCarried = Bodies.ContainsByPredicate([Person](const TObjectPtr<ABCBodyCarry>& Body) { return IsValid(Body) && Body->GetPerson() == Person; });
	if (bCarried)
	{
		return;
	}
	if (Member && Member->IsPlayerSide() && Condition == EBCCondition::Down)
	{
		// The character module keeps the time; this only holds the hand. A little longer, so that letting go never comes first.
		FBCInteractOption& Help = Add(Out, TEXT("help_up"), TEXT("Get them back on their feet"), 4.f / Style(By, TEXT("reviveSpeed")) + 0.4f, -10);
		Help.Clip = TEXT("revive");
		Help.Range = 170.f;
	}
	if (const IBCAIPerson* Other = Cast<IBCAIPerson>(Person))
	{
		struct FKnown
		{
			const TCHAR* Id;
			const TCHAR* Label;
			float Hold;
			int32 Order;
			bool bCrime;
		};
		static const FKnown Known[] = {
			{ TEXT("talk"), TEXT("Talk"), 0.f, 0, false }, { TEXT("rob"), TEXT("Take the wallet"), 0.8f, 5, true }, { TEXT("hostage"), TEXT("Take them hostage"), 0.8f, 15, true },
			{ TEXT("release"), TEXT("Let go"), 0.f, 0, false }, { TEXT("send_away"), TEXT("Tell them to run"), 0.f, 16, false }, { TEXT("revive"), TEXT("Get them back on their feet"), 4.f, -10, false },
			{ TEXT("loot"), TEXT("Search the body"), 1.2f, 5, true }, { TEXT("give"), TEXT("Give a dollar"), 0.f, 10, false }, { TEXT("order_quiet"), TEXT("Keep quiet!"), 0.f, 4, true }
		};
		TArray<FName> Actions;
		Other->GetActions(By, Actions);
		for (const FKnown& Entry : Known)
		{
			if (Actions.Contains(FName(Entry.Id)) && !BCTestMap::IsLeftOut(GetWorld(), FName(Entry.Id)))
			{
				FBCInteractOption& Option = Add(Out, TEXT("person"), Entry.Label, Entry.Hold, Entry.Order);
				Option.Payload = static_cast<int32>(&Entry - Known);
				Option.bCrime = Entry.bCrime;
				Option.Range = 210.f;
				Option.Clip = FName(Entry.Id) == TEXT("give") ? FName(TEXT("give")) : Entry.Hold > 0.f ? FName(TEXT("search")) : NAME_None;
			}
		}
	}
	if (Condition == EBCCondition::Dead || Condition == EBCCondition::KnockedOut || Condition == EBCCondition::Down)
	{
		FBCInteractOption& Lift = Add(Out, TEXT("lift_person"), TEXT("Carry"), 1.f, 18);
		Lift.Clip = TEXT("pickup");
		Lift.Range = 170.f;
		TArray<AActor*> Carried;
		GetCarried(By, Carried);
		if (Carried.Num() > 1 || FindBodyOn(By))
		{
			Lift.Refusal = Say(TEXT("Your arms are full"));
		}
	}
}

void UBCInteractionSubsystem::AddVehicleOptions(AActor* Vehicle, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
	FBCVehicleReadout Readout;
	Car->GetReadout(Readout);
	if (Readout.bWrecked)
	{
		return;
	}
	const int32 Seat = Car->FindSeatNear(By->GetActorLocation(), true);
	if (Seat != INDEX_NONE)
	{
		const EBCSeatRole Role = Car->GetSeatRole(Seat);
		// Behind somebody else's wheel it is theft, and one has to know that before. Not bCrime: then a tap would open the list where there is more than one thing to do.
		FBCVehicleRecord Papers;
		Car->WriteRecord(Papers);
		const bool bTheft = Role == EBCSeatRole::Driver && !Papers.bStolen && (Papers.Owner == TEXT("civilian") || Papers.Owner == TEXT("police"));
		const TCHAR* const Theft = Readout.Engine == TEXT("team") ? TEXT("Steal this wagon") : Readout.Engine == TEXT("twin") ? TEXT("Steal this motorcycle") : TEXT("Steal this car");
		FBCInteractOption& Enter = Add(Out, TEXT("enter_vehicle"), bTheft ? Theft : Role == EBCSeatRole::RunningBoard ? TEXT("Stand on the running board") : TEXT("Get in"), 0.f, -5);
		Enter.Payload = Seat;
		Enter.Range = 260.f;
	}
	if (Seat == INDEX_NONE || Car->GetSeatRole(Seat) == EBCSeatRole::RunningBoard)
	{
		// Four are inside. A second car is safer, and one press shows where it stands.
		const bool bFull = Seat == INDEX_NONE;
		FBCInteractOption& Other = Add(Out, TEXT("other_car"), bFull ? TEXT("The car is full. Show me another one") : TEXT("Show me another car"), bFull ? 0.f : 0.5f, bFull ? -5 : 1);
		Other.Range = 260.f;
	}
	TArray<AActor*> Mine;
	TArray<AActor*> Theirs;
	GetCarried(By, Mine);
	GetCarried(Vehicle, Theirs);
	if (!Mine.IsEmpty())
	{
		FBCInteractOption& Load = Add(Out, TEXT("load_bag"), TEXT("Put the sack in the car"), 0.5f, -10);
		Load.Range = 280.f;
		if (Theirs.Num() >= 9)
		{
			Load.Refusal = Say(TEXT("There's no room left"));
		}
	}
	else if (!Theirs.IsEmpty())
	{
		FBCInteractOption& Unload = Add(Out, TEXT("unload_bag"), TEXT("Take a sack out"), 0.5f, 5);
		Unload.Range = 280.f;
	}
}

// ---------------------------------------------------------------- doing it

bool UBCInteractionSubsystem::Run(const FBCInteractTarget& Target, APawn* By, const FBCInteractOption& Option, FText& OutMessage)
{
	for (const TWeakObjectPtr<UObject>& Entry : TArray<TWeakObjectPtr<UObject>>(Providers))
	{
		bool bWorked = false;
		IBCInteractionProviderInterface* Provider = Cast<IBCInteractionProviderInterface>(Entry.Get());
		if (Provider && Provider->RunAction(Target, By, Option.Action, Option.Payload, OutMessage, bWorked))
		{
			return bWorked;
		}
	}
	if (Target.Fixture != 0)
	{
		if (const FBCDoorInfo* Door = FindDoor(Target.Fixture))
		{
			return RunDoor(*Door, By, Option, OutMessage);
		}
		const FBCMark* Mark = FindMark(Target.Fixture);
		return Mark && RunMark(*Mark, By, Option, OutMessage);
	}
	AActor* Actor = Target.Actor;
	if (!IsValid(Actor))
	{
		return false;
	}
	if (Option.Action == TEXT("load_bag") || Option.Action == TEXT("unload_bag"))
	{
		return RunVehicle(Actor, By, Option, OutMessage);
	}
	if (Option.Action == TEXT("person") || Option.Action == TEXT("help_up") || Option.Action == TEXT("lift_person"))
	{
		return RunPerson(Cast<APawn>(Actor), By, Option, OutMessage);
	}
	IBCInteractableInterface* Thing = BCInteract::Find<IBCInteractableInterface>(Actor);
	return Thing && Thing->OnInteract(By, Option.Action, Option.Payload, OutMessage);
}

void UBCInteractionSubsystem::HoldChanged(const FBCInteractTarget& Target, APawn* By, FName Action, bool bHolding)
{
	if (Action == TEXT("help_up"))
	{
		if (IBCCharacterInterface* Person = IsValid(Target.Actor) ? Cast<IBCCharacterInterface>(Target.Actor.Get()) : nullptr)
		{
			Person->SetRevivedBy(By, bHolding);
		}
		return;
	}
	for (const TWeakObjectPtr<UObject>& Entry : TArray<TWeakObjectPtr<UObject>>(Providers))
	{
		if (IBCInteractionProviderInterface* Provider = Cast<IBCInteractionProviderInterface>(Entry.Get()))
		{
			Provider->HoldChanged(Target, By, Action, bHolding);
		}
	}
	if (IBCInteractableInterface* Thing = Target.Fixture == 0 ? BCInteract::Find<IBCInteractableInterface>(Target.Actor) : nullptr)
	{
		Thing->OnInteractHold(By, Action, bHolding);
	}
}

bool UBCInteractionSubsystem::RunDoor(const FBCDoorInfo& Door, APawn* By, const FBCInteractOption& Option, FText& OutMessage)
{
	if (Option.Action == TEXT("knock"))
	{
		SetMarkBits(Door.Id, GetMarkBits(Door.Id) | BCDoorBits::Knocked);
		OutMessage = Say(TEXT("Nobody answers."));
		return true;
	}
	IBCDoorInterface* Actor = Cast<IBCDoorInterface>(FindDoorActor(Door));
	if (!Actor)
	{
		return false;
	}
	if (Option.Action == TEXT("open_door"))
	{
		SetDoorOpen(Door.Id, true, By);
		return Actor->IsDoorOpen();
	}
	if (Option.Action == TEXT("close_door"))
	{
		return Actor->UseDoor(By);
	}
	if (Option.Action == TEXT("force_door"))
	{
		// A few kicks for most people; Buck needs one.
		const bool bGave = Actor->KickDoor(By, FMath::Clamp(0.55f * Style(By, TEXT("meleeDamage")), 0.2f, 1.f));
		MakeNoise(Door.Location, By, 2400.f);
		if (bGave)
		{
			OnDoorForced(Door, By);
		}
		else
		{
			OutMessage = Say(TEXT("The door is giving way. Kick it once more"));
		}
		if (IBCLawInterface* Law = bGave ? IBCLawInterface::Get(this) : nullptr)
		{
			FBCCrimeReport Report;
			Report.Crime = TEXT("burglary");
			Report.Offender = By;
			Report.Location = Door.Location;
			Report.Severity = 0.7f;
			Report.LocationId = Places[Door.Building].LocationId;
			Law->ReportCrime(Report);
		}
		return bGave;
	}
	return false;
}

ABCSeatAnchor* UBCInteractionSubsystem::FindSeat(uint32 Fixture) const
{
	for (const TObjectPtr<ABCSeatAnchor>& Seat : Seats)
	{
		if (IsValid(Seat) && Seat->Fixture == Fixture)
		{
			return Seat;
		}
	}
	return nullptr;
}

bool UBCInteractionSubsystem::RunMark(const FBCMark& Mark, APawn* By, const FBCInteractOption& Option, FText& OutMessage)
{
	if (Option.Action == TEXT("sit"))
	{
		IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(By);
		if (!Person || FindSeat(Mark.Id))
		{
			OutMessage = Say(TEXT("Somebody sits there"));
			return false;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ABCSeatAnchor* Anchor = GetWorld()->SpawnActor<ABCSeatAnchor>(ABCSeatAnchor::StaticClass(), FTransform(FRotator(0.f, Mark.Yaw, 0.f), Mark.Location), Params);
		if (!Anchor)
		{
			return false;
		}
		Anchor->Fixture = Mark.Id;
		Anchor->Sitter = By;
#if UE_WITH_IRIS
		// Whoever sees the person gets the chair with them, also from beyond its own distance.
		UE::Net::FReplicationSystemUtil::AddDependentActor(By, Anchor);
#endif
		Seats.Add(Anchor);
		FBCSeat Seat;
		Seat.Vehicle = Anchor;
		Seat.Pose = EBCSeatPose::Chair;
		Person->EnterSeat(Seat);
		Raise(BCInteractionTags::Used, By, nullptr, Mark.Location, Mark.Kind, static_cast<float>(Mark.Id));
		return true;
	}
	if (Option.Action == TEXT("use_mark"))
	{
		Raise(BCInteractionTags::Used, By, nullptr, Mark.Location, Mark.Kind, static_cast<float>(Mark.Id));
		OutMessage = Mark.Kind == TEXT("wash") ? Say(TEXT("You wash your hands and your face")) : Say(TEXT("You warm your hands at the stove"));
		return true;
	}
	return false;
}

bool UBCInteractionSubsystem::RunPerson(APawn* Person, APawn* By, const FBCInteractOption& Option, FText& OutMessage)
{
	if (!Person)
	{
		return false;
	}
	if (Option.Action == TEXT("help_up"))
	{
		return true; // done by the character module while the key was held
	}
	if (Option.Action == TEXT("lift_person"))
	{
		return CarryPerson(By, Person);
	}
	static const FName Ids[] = { TEXT("talk"), TEXT("rob"), TEXT("hostage"), TEXT("release"), TEXT("send_away"), TEXT("revive"), TEXT("loot"), TEXT("give"), TEXT("order_quiet") };
	IBCAIPerson* Other = Cast<IBCAIPerson>(Person);
	return Other && Option.Payload >= 0 && Option.Payload < static_cast<int32>(UE_ARRAY_COUNT(Ids)) && Other->DoAction(Ids[Option.Payload], By);
}

bool UBCInteractionSubsystem::RunVehicle(AActor* Vehicle, APawn* By, const FBCInteractOption& Option, FText& OutMessage)
{
	const bool bLoad = Option.Action == TEXT("load_bag");
	TArray<AActor*> Carried;
	GetCarried(bLoad ? static_cast<AActor*>(By) : Vehicle, Carried);
	// The last one in is the first one out.
	ABCBag* Bag = nullptr;
	for (AActor* Thing : Carried)
	{
		ABCBag* Other = Cast<ABCBag>(Thing);
		if (Other && (!Bag || Other->GetSlot() > Bag->GetSlot()))
		{
			Bag = Other;
		}
	}
	if (!Bag)
	{
		return false;
	}
	if (!bLoad && !CanTakeBag(By, Bag->GetBagContents().Weight))
	{
		OutMessage = Say(TEXT("You can't carry any more"));
		return false;
	}
	Bag->SetHolder(bLoad ? Vehicle : By);
	return true;
}

// ---------------------------------------------------------------- things

AActor* UBCInteractionSubsystem::SpawnPrompt(FName Id, const FText& Label, const FVector& Location, float HoldSeconds, float Range, AActor* AttachTo)
{
	if (!IsServer())
	{
		return nullptr;
	}
	const FTransform Where(Location);
	ABCPromptPoint* Prompt = GetWorld()->SpawnActorDeferred<ABCPromptPoint>(ABCPromptPoint::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Prompt)
	{
		Prompt->Setup(Id, Label, HoldSeconds, Range);
		Prompt->FinishSpawning(Where);
		if (IsValid(AttachTo))
		{
			Prompt->SetReplicateMovement(true);
			Prompt->AttachToActor(AttachTo, FAttachmentTransformRules::KeepWorldTransform);
		}
	}
	return Prompt;
}

AActor* UBCInteractionSubsystem::SpawnBag(const FBCBagContents& Contents, const FVector& Location, AActor* Holder)
{
	if (!IsServer() || Contents.IsEmpty())
	{
		return nullptr;
	}
	const FTransform Where(Location);
	ABCBag* Bag = GetWorld()->SpawnActorDeferred<ABCBag>(ABCBag::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Bag)
	{
		Bag->Setup(Contents, Holder);
		Bag->FinishSpawning(Where);
	}
	return Bag;
}

AActor* UBCInteractionSubsystem::SpawnPickup(FName Id, FName Item, int32 Count, const FVector& Location, const FText& Label)
{
	if (!IsServer())
	{
		return nullptr;
	}
	const FTransform Where(Location);
	ABCPickup* Pickup = GetWorld()->SpawnActorDeferred<ABCPickup>(ABCPickup::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Pickup)
	{
		Pickup->Setup(Id, Item, Count, Label);
		Pickup->FinishSpawning(Where);
		if (Id.IsNone())
		{
			// Those with a name belong to somebody who asks for them again.
			Pickup->SetLifeSpan(DroppedThingSeconds);
		}
	}
	return Pickup;
}

void UBCInteractionSubsystem::AddBag(ABCBag* Bag)
{
	Bags.AddUnique(Bag);
	if (IsServer() && Bags.Num() > MostLooseSacks)
	{
		TidyBags();
	}
}

void UBCInteractionSubsystem::TidyBags()
{
	int32 Loose = 0;
	ABCBag* Least = nullptr;
	for (ABCBag* Bag : Bags)
	{
		if (!IsValid(Bag) || Bag->GetBagHolder())
		{
			continue;
		}
		++Loose;
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* Player = It->Get();
			const APawn* Pawn = Player ? ToRawPtr(Player->GetPawn()) : nullptr;
			bNear |= Pawn && FVector::DistSquared(Pawn->GetActorLocation(), Bag->GetActorLocation()) < FMath::Square(20000.0);
		}
		if (!bNear && (!Least || Bag->GetBagContents().Cents < Least->GetBagContents().Cents))
		{
			Least = Bag;
		}
	}
	if (Loose > MostLooseSacks && Least)
	{
		Least->Destroy();
	}
}

void UBCInteractionSubsystem::RemoveBag(ABCBag* Bag)
{
	Bags.Remove(Bag);
}

void UBCInteractionSubsystem::AddBody(ABCBodyCarry* Body)
{
	Bodies.AddUnique(Body);
}

void UBCInteractionSubsystem::RemoveBody(ABCBodyCarry* Body)
{
	Bodies.Remove(Body);
}

ABCBodyCarry* UBCInteractionSubsystem::FindBodyOn(const AActor* Carrier) const
{
	for (const TObjectPtr<ABCBodyCarry>& Body : Bodies)
	{
		if (IsValid(Body) && Carrier && Body->GetCarrier() == Carrier)
		{
			return Body;
		}
	}
	return nullptr;
}

void UBCInteractionSubsystem::GetCarried(const AActor* Holder, TArray<AActor*>& Out) const
{
	Out.Reset();
	for (const TObjectPtr<ABCBag>& Bag : Bags)
	{
		if (IsValid(Bag) && Holder && Bag->GetBagHolder() == Holder)
		{
			Out.Add(Bag);
		}
	}
}

void UBCInteractionSubsystem::GetBags(TArray<AActor*>& Out) const
{
	Out.Reset();
	for (const TObjectPtr<ABCBag>& Bag : Bags)
	{
		if (IsValid(Bag))
		{
			Out.Add(Bag);
		}
	}
}

float UBCInteractionSubsystem::GetCapacity(const APawn* Pawn) const
{
	return UBCInteractionSettings::Get().CarryKilograms * Style(Pawn, TEXT("carry"));
}

bool UBCInteractionSubsystem::CanTakeBag(const APawn* By, float Weight) const
{
	if (!By || FindBodyOn(By))
	{
		return false;
	}
	TArray<AActor*> Carried;
	GetCarried(By, Carried);
	float Load = Weight;
	for (const AActor* Thing : Carried)
	{
		if (const ABCBag* Bag = Cast<ABCBag>(Thing))
		{
			Load += Bag->GetBagContents().Weight;
		}
	}
	const int32 Most = Style(By, TEXT("carry")) >= 1.4f ? 3 : 2;
	// Anybody can lift one, however heavy.
	return Carried.IsEmpty() || (Carried.Num() < Most && Load <= GetCapacity(By));
}

void UBCInteractionSubsystem::DropEverything(AActor* Holder)
{
	if (!IsServer() || !Holder)
	{
		return;
	}
	TArray<AActor*> Carried;
	GetCarried(Holder, Carried);
	for (AActor* Thing : Carried)
	{
		if (ABCBag* Bag = Cast<ABCBag>(Thing))
		{
			Bag->DropBag(FMath::VRand() * 80.f);
		}
	}
	if (ABCBodyCarry* Body = FindBodyOn(Holder))
	{
		Body->Destroy();
	}
}

bool UBCInteractionSubsystem::CarryPerson(APawn* Carrier, APawn* Person)
{
	if (!IsServer() || !Carrier)
	{
		return false;
	}
	ABCBodyCarry* Current = FindBodyOn(Carrier);
	if (!Person)
	{
		if (Current)
		{
			Current->Destroy();
		}
		return Current != nullptr;
	}
	const EBCCondition Condition = ConditionOf(Person);
	const bool bTaken = Bodies.ContainsByPredicate([Person](const TObjectPtr<ABCBodyCarry>& Body) { return IsValid(Body) && Body->GetPerson() == Person; });
	if (Current || bTaken || Person == Carrier || (Condition != EBCCondition::Dead && Condition != EBCCondition::Down && Condition != EBCCondition::KnockedOut))
	{
		return false;
	}
	ABCBodyCarry* Body = GetWorld()->SpawnActorDeferred<ABCBodyCarry>(ABCBodyCarry::StaticClass(), Carrier->GetActorTransform(), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Body)
	{
		return false;
	}
	Body->Setup(Carrier, Person);
	Body->FinishSpawning(Carrier->GetActorTransform());
	RefreshLoad(Carrier);
	Raise(BCInteractionTags::BodyLifted, Carrier, Person, Person->GetActorLocation(), NAME_None, 1.f);
	return true;
}

void UBCInteractionSubsystem::RefreshLoad(AActor* Holder)
{
	IBCCharacterInterface* Person = IsValid(Holder) ? Cast<IBCCharacterInterface>(Holder) : nullptr;
	if (!Person || !IsServer())
	{
		return;
	}
	TArray<AActor*> Carried;
	GetCarried(Holder, Carried);
	float Load = 0.f;
	bool bArms = false;
	for (const AActor* Thing : Carried)
	{
		if (const ABCBag* Bag = Cast<ABCBag>(Thing))
		{
			Load += Bag->GetBagContents().Weight + 2.f;
			bArms |= Bag->GetSlot() > 0;
		}
	}
	const ABCBodyCarry* Body = FindBodyOn(Holder);
	const bool bBody = Body && !Body->IsActorBeingDestroyed();
	if (bBody)
	{
		Load += 70.f / Style(Cast<APawn>(Holder), TEXT("carry"));
	}
	bArms |= bBody;
	const float Capacity = FMath::Max(1.f, GetCapacity(Cast<APawn>(Holder)));
	Person->SetSpeedScale(TEXT("carrying"), FMath::Clamp(1.f - 0.32f * Load / Capacity, 0.55f, 1.f));
	Person->SetHoldStance(bArms ? EBCHoldStance::Carry : EBCHoldStance::None);
	if (bArms)
	{
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Holder))
		{
			Combatant->SetHolstered(true);
		}
	}
}

void UBCInteractionSubsystem::IgnorePeople(FCollisionQueryParams& Params, const FVector& Near, float Radius) const
{
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Near, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (const AActor* Actor = Overlap.GetActor())
		{
			Params.AddIgnoredActor(Actor);
		}
	}
}

void UBCInteractionSubsystem::ApplyArt(UStaticMeshComponent* Mesh, FName Thing, const FVector& DefaultSize) const
{
	const FBCThingArt* Found = Art ? Art->Things.Find(Thing) : nullptr;
	UStaticMesh* Model = Found && Found->Mesh ? Found->Mesh.Get() : Cube.Get();
	if (!Mesh || !Model)
	{
		return;
	}
	Mesh->SetStaticMesh(Model);
	if (Found && Found->Material && Mesh->GetNumMaterials() == 1)
	{
		Mesh->SetMaterial(0, Found->Material);
	}
	const FVector Size = IsStandIn(Model) && !(Found && !Found->Size.IsZero()) ? DefaultSize : Found ? Found->Size : FVector::ZeroVector;
	const FBox Box = Model->GetBoundingBox();
	const FVector Scale = Size.IsZero() ? FVector::OneVector : Size / Box.GetSize().ComponentMax(FVector(0.1));
	Mesh->SetRelativeScale3D(Scale);
	// Middle of the thing on the middle of the actor.
	Mesh->SetRelativeLocation(-Box.GetCenter() * Scale);
}

void UBCInteractionSubsystem::Notify(const APawn* Pawn, const FText& Text, bool bBad)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		if (Controller && Pawn && GetPerson(Controller) == Pawn)
		{
			if (UBCInteractorComponent* Interactor = Controller->FindComponentByClass<UBCInteractorComponent>())
			{
				Interactor->ClientNotice(Text, bBad);
			}
			return;
		}
	}
}
