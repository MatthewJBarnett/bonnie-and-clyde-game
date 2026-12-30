#include "BCBuildingSubsystem.h"

#include "Async/Async.h"
#include "BCBuildingPart.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCLifeInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "TimerManager.h"

static TAutoConsoleVariable<int32> CVarBCShadowedLamps(
	TEXT("bc.Building.ShadowedLamps"),
	-1,
	TEXT("How many lamps in and around buildings cast shadows, nearest first. -1: all of them with MegaLights, 6 without."),
	ECVF_Scalability);

/** Content/Data/buildings.json, read once. */
struct FBCBuildingTable
{
	TArray<FBCBuildingInfo> Buildings;
	/** Same order as Buildings. */
	TArray<TArray<FBCBuildingMarker>> Markers;
	TMap<FName, int32> ById;
	TMap<FName, int32> ByLocation;
	TMap<FName, TArray<int32>> ByLot;
	TMap<FIntPoint, TArray<int32>> Cells;
	/** Largest half diagonal of a building. */
	double Reach = 0.0;

	static constexpr double CellSize = 5000.0;

	static FIntPoint Cell(const FVector& Position)
	{
		return FIntPoint(FMath::FloorToInt32(Position.X / CellSize), FMath::FloorToInt32(Position.Y / CellSize));
	}

	/** Buildings whose middle lies in the cells around a point. */
	template <typename Visitor>
	void Visit(const FVector& Position, double Radius, Visitor&& Do) const
	{
		const FVector Span(Radius + Reach, Radius + Reach, 0.0);
		const FIntPoint Low = Cell(Position - Span);
		const FIntPoint High = Cell(Position + Span);
		for (int32 X = Low.X; X <= High.X; ++X)
		{
			for (int32 Y = Low.Y; Y <= High.Y; ++Y)
			{
				if (const TArray<int32>* Found = Cells.Find(FIntPoint(X, Y)))
				{
					for (const int32 Index : *Found)
					{
						Do(Index);
					}
				}
			}
		}
	}
};

namespace
{
	FName BCName(const FJsonObject& Object, const TCHAR* Field)
	{
		FString Text;
		return Object.TryGetStringField(Field, Text) && !Text.IsEmpty() ? FName(*Text) : NAME_None;
	}

	double BCNumber(const FJsonObject& Object, const TCHAR* Field, double Otherwise = 0.0)
	{
		double Value = Otherwise;
		Object.TryGetNumberField(Field, Value);
		return Value;
	}

	bool BCFlag(const FJsonObject& Object, const TCHAR* Field, bool bOtherwise = false)
	{
		bool bValue = bOtherwise;
		Object.TryGetBoolField(Field, bValue);
		return bValue;
	}

	void BCReadBuilding(const FJsonObject& Row, FBCBuildingTable& Table)
	{
		const int32 Index = Table.Buildings.AddDefaulted();
		FBCBuildingInfo& Info = Table.Buildings[Index];
		TArray<FBCBuildingMarker>& Markers = Table.Markers.AddDefaulted_GetRef();
		Info.Id = BCName(Row, TEXT("id"));
		Row.TryGetStringField(TEXT("name"), Info.Name);
		Info.Use = BCName(Row, TEXT("use"));
		Info.Location = BCName(Row, TEXT("loc"));
		Info.Lot = BCName(Row, TEXT("lot"));
		Info.Town = BCName(Row, TEXT("town"));
		Info.District = BCName(Row, TEXT("district"));
		Info.Owner = BCName(Row, TEXT("owner"));
		Info.Transform = FTransform(FRotator(0.0, BCNumber(Row, TEXT("yaw")), 0.0), FVector(BCNumber(Row, TEXT("x")), BCNumber(Row, TEXT("y")), BCNumber(Row, TEXT("z"))));
		Info.Size = FVector(BCNumber(Row, TEXT("d")), BCNumber(Row, TEXT("w")), BCNumber(Row, TEXT("h")));
		Info.bEnterable = BCFlag(Row, TEXT("enter"));
		Info.bPower = BCFlag(Row, TEXT("power"), true);
		Info.bDerelict = BCFlag(Row, TEXT("boarded"));
		Info.bPhoneLine = BCFlag(Row, TEXT("phone_line"));

		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Row.TryGetArrayField(TEXT("hours"), List) && List->Num() == 2)
		{
			Info.OpenHour = static_cast<float>((*List)[0]->AsNumber());
			Info.CloseHour = static_cast<float>((*List)[1]->AsNumber());
		}
		Info.Entrance = Info.Transform;
		if (Row.TryGetArrayField(TEXT("doors"), List))
		{
			Info.NumDoors = List->Num();
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TSharedPtr<FJsonObject> Door = Value->AsObject();
				if (Door.IsValid() && BCFlag(*Door, TEXT("main")))
				{
					const FVector At(BCNumber(*Door, TEXT("x")), BCNumber(*Door, TEXT("y")), BCNumber(*Door, TEXT("z")));
					// A step outside the wall the door is in, looking in.
					const bool bAlongY = Door->GetStringField(TEXT("ax")) == TEXT("y");
					const FVector Out = bAlongY ? FVector(FMath::Sign(At.X), 0.0, 0.0) : FVector(0.0, FMath::Sign(At.Y), 0.0);
					Info.Entrance = FTransform((-Out).Rotation(), At + Out * 110.0) * Info.Transform;
				}
			}
		}
		if (Row.TryGetArrayField(TEXT("rooms"), List))
		{
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TSharedPtr<FJsonObject> Object = Value->AsObject();
				if (!Object.IsValid())
				{
					continue;
				}
				FBCBuildingRoom& Room = Info.Rooms.AddDefaulted_GetRef();
				Room.Id = BCName(*Object, TEXT("id"));
				Room.Kind = BCName(*Object, TEXT("k"));
				Object->TryGetStringField(TEXT("n"), Room.Name);
				Room.Level = static_cast<int32>(BCNumber(*Object, TEXT("l")));
				const double Z = BCNumber(*Object, TEXT("z"));
				Room.Bounds = FBox(FVector(BCNumber(*Object, TEXT("x0")), BCNumber(*Object, TEXT("y0")), Z), FVector(BCNumber(*Object, TEXT("x1")), BCNumber(*Object, TEXT("y1")), Z + BCNumber(*Object, TEXT("h"))));
			}
		}
		if (Row.TryGetArrayField(TEXT("marks"), List))
		{
			Markers.Reserve(List->Num());
			const FString Prefix = Info.Id.ToString() + TEXT("/");
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TSharedPtr<FJsonObject> Object = Value->AsObject();
				if (!Object.IsValid())
				{
					continue;
				}
				FBCBuildingMarker& Marker = Markers.AddDefaulted_GetRef();
				Marker.Id = FName(*(Prefix + Object->GetStringField(TEXT("id"))));
				Marker.Type = BCName(*Object, TEXT("t"));
				Marker.Role = BCName(*Object, TEXT("role"));
				Marker.Item = BCName(*Object, TEXT("item"));
				Marker.Building = Info.Id;
				Marker.Room = BCName(*Object, TEXT("room"));
				if (Marker.Room == FName(TEXT("out")))
				{
					Marker.Room = NAME_None;
				}
				Marker.bHigh = BCNumber(*Object, TEXT("high")) > 0.0;
				Marker.Transform = FTransform(FRotator(0.0, BCNumber(*Object, TEXT("r")), 0.0), FVector(BCNumber(*Object, TEXT("x")), BCNumber(*Object, TEXT("y")), BCNumber(*Object, TEXT("z")))) * Info.Transform;
			}
		}

		Table.ById.Add(Info.Id, Index);
		if (!Info.Location.IsNone())
		{
			Table.ByLocation.Add(Info.Location, Index);
		}
		TArray<int32>& Lot = Table.ByLot.FindOrAdd(Info.Lot);
		// The main building carries the id of its lot.
		if (Info.Id == Info.Lot)
		{
			Lot.Insert(Index, 0);
		}
		else
		{
			Lot.Add(Index);
		}
		Table.Cells.FindOrAdd(FBCBuildingTable::Cell(Info.Transform.GetLocation())).Add(Index);
		Table.Reach = FMath::Max(Table.Reach, FVector2D(Info.Size.X, Info.Size.Y).Size() * 0.5);
	}

	/** Runs on a worker thread. Uses no objects. */
	TSharedPtr<FBCBuildingTable, ESPMode::ThreadSafe> BCReadTable(const FString& Path)
	{
		TSharedPtr<FBCBuildingTable, ESPMode::ThreadSafe> Table = MakeShared<FBCBuildingTable, ESPMode::ThreadSafe>();
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			UE_LOG(LogBC, Warning, TEXT("No %s: there are no buildings to look up. Run Content/Python/bc/world_buildings_check.py --write"), *Path);
			return Table;
		}
		TArray<TSharedPtr<FJsonValue>> Rows;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Rows))
		{
			UE_LOG(LogBC, Error, TEXT("Bad JSON in %s: %s"), *Path, *Reader->GetErrorMessage());
			return Table;
		}
		Table->Buildings.Reserve(Rows.Num());
		Table->Markers.Reserve(Rows.Num());
		for (const TSharedPtr<FJsonValue>& Row : Rows)
		{
			const TSharedPtr<FJsonObject> Object = Row->AsObject();
			if (Object.IsValid())
			{
				BCReadBuilding(*Object, *Table);
			}
		}
		return Table;
	}

	bool BCInHours(const FBCBuildingInfo& Info, float Hour)
	{
		if (Info.OpenHour < 0.f)
		{
			return true;
		}
		if (Info.OpenHour == Info.CloseHour)
		{
			return false;
		}
		const float Close = FMath::Fmod(Info.CloseHour, 24.f);
		return Info.OpenHour < Info.CloseHour ? Hour >= Info.OpenHour && Hour < Info.CloseHour : Hour >= Info.OpenHour || Hour < Close;
	}

	bool BCIsHome(const FBCBuildingInfo& Info)
	{
		static const TSet<FName> Homes = { FName(TEXT("home")), FName(TEXT("house")), FName(TEXT("safehouse")), FName(TEXT("shed")), FName(TEXT("privy")), FName(TEXT("barn")), FName(TEXT("ranch")) };
		return Homes.Contains(Info.Use);
	}
}

// ---------------------------------------------------------------- life
bool UBCBuildingSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UBCBuildingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/buildings.json");
	Loading = Async(EAsyncExecution::ThreadPool, [Path]() { return BCReadTable(Path); });
}

void UBCBuildingSubsystem::Deinitialize()
{
	if (Loading.IsValid())
	{
		Loading.Wait();
	}
	Loading.Reset();
	Loaded.Reset();
	Super::Deinitialize();
}

const FBCBuildingTable& UBCBuildingSubsystem::Table() const
{
	if (!Loaded.IsValid())
	{
		if (Loading.IsValid())
		{
			Loaded = Loading.Get();
			Loading.Reset();
		}
		if (!Loaded.IsValid())
		{
			Loaded = MakeShared<FBCBuildingTable, ESPMode::ThreadSafe>();
		}
	}
	return *Loaded;
}

void UBCBuildingSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	InWorld.GetTimerManager().SetTimer(LookTimer, this, &UBCBuildingSubsystem::Look, 0.5f, true, 0.1f);
}

float UBCBuildingSubsystem::GetHour() const
{
	const UWorld* World = GetWorld();
	const ABCGameState* State = World ? World->GetGameState<ABCGameState>() : nullptr;
	return State ? State->Hour : 12.f;
}

void UBCBuildingSubsystem::Look()
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (World->GetNetMode() != NM_Client)
	{
		ShareSpots();
		for (auto It = Reserved.CreateIterator(); It; ++It)
		{
			if (!It->Value.IsValid())
			{
				It.RemoveCurrent();
			}
		}
	}
	if (World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const float Hour = GetHour();
	for (ABCBuildingPart* Part : Parts)
	{
		if (IsValid(Part))
		{
			ApplyTo(*Part, Hour, false);
		}
	}
	BudgetShadows();
}

void UBCBuildingSubsystem::ApplyTo(ABCBuildingPart& Part, float Hour, bool bForce) const
{
	const FBCBuildingInfo* Info = Part.BuildingId.IsNone() ? nullptr : FindBuilding(Part.BuildingId);
	FBCPlaceState Place;
	if (Info && !Info->Lot.IsNone())
	{
		if (const IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			Life->GetPlaceState(Info->Lot, Place);
		}
	}
	Part.ApplyPlace(Place.bBoarded, Place.bShut, Place.bBurnt);
	Part.ApplyHour(Hour, Info ? Info->OpenHour : -1.f, Info ? Info->CloseHour : -1.f, bForce);
}

void UBCBuildingSubsystem::BudgetShadows() const
{
	int32 Budget = CVarBCShadowedLamps.GetValueOnGameThread();
	if (Budget < 0)
	{
		const IConsoleVariable* Project = IConsoleManager::Get().FindConsoleVariable(TEXT("r.MegaLights.EnableForProject"));
		const IConsoleVariable* Allow = IConsoleManager::Get().FindConsoleVariable(TEXT("r.MegaLights.Allow"));
		const bool bMegaLights = Project && Project->GetInt() != 0 && (!Allow || Allow->GetInt() != 0);
		Budget = bMegaLights ? MAX_int32 : 6;
	}
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;

	TArray<TPair<double, UPointLightComponent*>> Burning;
	for (const ABCBuildingPart* Part : Parts)
	{
		if (!IsValid(Part))
		{
			continue;
		}
		for (const FBCBuildingLamp& Lamp : Part->GetLamps())
		{
			if (Lamp.Light && Lamp.Light->GetVisibleFlag())
			{
				Burning.Emplace(FVector::DistSquared(Lamp.Light->GetComponentLocation(), Eye), Lamp.Light.Get());
			}
		}
	}
	if (Burning.Num() > Budget)
	{
		Burning.Sort([](const TPair<double, UPointLightComponent*>& A, const TPair<double, UPointLightComponent*>& B) { return A.Key < B.Key; });
	}
	for (int32 Index = 0; Index < Burning.Num(); ++Index)
	{
		const bool bShadow = Index < Budget;
		if (static_cast<bool>(Burning[Index].Value->CastShadows) != bShadow)
		{
			Burning[Index].Value->SetCastShadows(bShadow);
		}
	}
}

void UBCBuildingSubsystem::ShareSpots()
{
	if (bSpotsShared)
	{
		return;
	}
	IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	if (!Life)
	{
		return;
	}
	bSpotsShared = true;
	static const TMap<FName, FName> Activities = {
		{ FName(TEXT("seat")), FName(TEXT("sit")) }, { FName(TEXT("work")), FName(TEXT("work")) }, { FName(TEXT("bed")), FName(TEXT("sleep")) }, { FName(TEXT("stove")), FName(TEXT("cook")) },
		{ FName(TEXT("stand")), FName(TEXT("talk")) }, { FName(TEXT("counter")), FName(TEXT("talk")) } };
	const FBCBuildingTable& Data = Table();
	for (int32 Index = 0; Index < Data.Buildings.Num(); ++Index)
	{
		// Residents live at named places; the outbuildings of a place belong to it.
		const FName Place = Data.Buildings[Index].Lot;
		if (!Data.ByLocation.Contains(Place))
		{
			continue;
		}
		for (const FBCBuildingMarker& Marker : Data.Markers[Index])
		{
			if (const FName* Activity = Activities.Find(Marker.Type))
			{
				FTransform Spot = Marker.Transform;
				if (Marker.Type == FName(TEXT("seat")) || Marker.Type == FName(TEXT("bed")))
				{
					// They want the floor below it.
					Spot.AddToTranslation(FVector(0.0, 0.0, Marker.Type == FName(TEXT("bed")) ? -55.0 : -45.0));
				}
				const bool bPraying = Marker.Role == FName(TEXT("worshipper"));
				const bool bDrinking = Marker.Role == FName(TEXT("patron"));
				Life->RegisterSpot(Place, bPraying ? FName(TEXT("pray")) : bDrinking ? FName(TEXT("drink")) : *Activity, Spot);
			}
		}
	}
}

// ---------------------------------------------------------------- the plan
const FBCBuildingInfo* UBCBuildingSubsystem::FindBuilding(FName Id) const
{
	const FBCBuildingTable& Data = Table();
	const int32* Index = Data.ById.Find(Id);
	if (!Index)
	{
		Index = Data.ByLocation.Find(Id);
	}
	return Index ? &Data.Buildings[*Index] : nullptr;
}

void UBCBuildingSubsystem::GetBuildingsOf(FName LotOrLocation, TArray<const FBCBuildingInfo*>& Out) const
{
	const FBCBuildingTable& Data = Table();
	if (const TArray<int32>* Lot = Data.ByLot.Find(LotOrLocation))
	{
		for (const int32 Index : *Lot)
		{
			Out.Add(&Data.Buildings[Index]);
		}
	}
}

void UBCBuildingSubsystem::GetBuildingsNear(const FVector& Position, float Radius, TArray<const FBCBuildingInfo*>& Out) const
{
	const FBCBuildingTable& Data = Table();
	Data.Visit(Position, Radius, [&](int32 Index)
	{
		const FBCBuildingInfo& Info = Data.Buildings[Index];
		const FVector Local = Info.Transform.InverseTransformPositionNoScale(Position);
		const FVector2D Off(FMath::Max(0.0, FMath::Abs(Local.X) - Info.Size.X * 0.5), FMath::Max(0.0, FMath::Abs(Local.Y) - Info.Size.Y * 0.5));
		if (Off.SizeSquared() <= FMath::Square(static_cast<double>(Radius)))
		{
			Out.Add(&Info);
		}
	});
}

const FBCBuildingInfo* UBCBuildingSubsystem::GetBuildingAt(const FVector& Position, FName* OutRoom) const
{
	const FBCBuildingTable& Data = Table();
	const FBCBuildingInfo* Found = nullptr;
	Data.Visit(Position, 0.0, [&](int32 Index)
	{
		const FBCBuildingInfo& Info = Data.Buildings[Index];
		if (Found)
		{
			return;
		}
		const FVector Local = Info.Transform.InverseTransformPositionNoScale(Position);
		if (FMath::Abs(Local.X) > Info.Size.X * 0.5 || FMath::Abs(Local.Y) > Info.Size.Y * 0.5 || Local.Z > Info.Size.Z)
		{
			return;
		}
		for (const FBCBuildingRoom& Room : Info.Rooms)
		{
			// Storeys touch, so a little below the floor still counts as the room.
			if (Local.X >= Room.Bounds.Min.X && Local.X <= Room.Bounds.Max.X && Local.Y >= Room.Bounds.Min.Y && Local.Y <= Room.Bounds.Max.Y && Local.Z >= Room.Bounds.Min.Z - 15.0 && Local.Z < Room.Bounds.Max.Z + 15.0)
			{
				Found = &Info;
				if (OutRoom)
				{
					*OutRoom = Room.Id;
				}
				return;
			}
		}
	});
	return Found;
}

void UBCBuildingSubsystem::GetMarkers(FName Id, FName Type, TArray<FBCBuildingMarker>& Out) const
{
	const FBCBuildingTable& Data = Table();
	TArray<int32, TInlineAllocator<8>> Which;
	if (const int32* One = Data.ById.Find(Id); One && !Data.ByLot.Contains(Id))
	{
		Which.Add(*One);
	}
	else if (const TArray<int32>* Lot = Data.ByLot.Find(Id))
	{
		Which.Append(*Lot);
	}
	for (const int32 Index : Which)
	{
		for (const FBCBuildingMarker& Marker : Data.Markers[Index])
		{
			if (Type.IsNone() || Marker.Type == Type)
			{
				Out.Add(Marker);
			}
		}
	}
}

bool UBCBuildingSubsystem::FindMarker(FName MarkerId, FBCBuildingMarker& Out) const
{
	FString Building;
	FString Rest;
	if (!MarkerId.ToString().Split(TEXT("/"), &Building, &Rest))
	{
		return false;
	}
	const FBCBuildingTable& Data = Table();
	if (const int32* Index = Data.ById.Find(FName(*Building)))
	{
		for (const FBCBuildingMarker& Marker : Data.Markers[*Index])
		{
			if (Marker.Id == MarkerId)
			{
				Out = Marker;
				return true;
			}
		}
	}
	return false;
}

bool UBCBuildingSubsystem::FindNearestMarker(const FVector& Position, FName Type, float Radius, FBCBuildingMarker& Out, FName Role) const
{
	const FBCBuildingTable& Data = Table();
	double Best = FMath::Square(static_cast<double>(Radius));
	const FBCBuildingMarker* Found = nullptr;
	Data.Visit(Position, Radius, [&](int32 Index)
	{
		for (const FBCBuildingMarker& Marker : Data.Markers[Index])
		{
			if (Marker.Type != Type || (!Role.IsNone() && Marker.Role != Role))
			{
				continue;
			}
			const double Distance = FVector::DistSquared(Marker.Transform.GetLocation(), Position);
			const TWeakObjectPtr<AActor>* Holder = Reserved.Find(Marker.Id);
			if (Distance < Best && !(Holder && Holder->IsValid()))
			{
				Best = Distance;
				Found = &Marker;
			}
		}
	});
	if (Found)
	{
		Out = *Found;
	}
	return Found != nullptr;
}

bool UBCBuildingSubsystem::IsOpen(FName BuildingId) const
{
	const FBCBuildingInfo* Info = FindBuilding(BuildingId);
	if (!Info || !Info->bEnterable || Info->bDerelict || BCIsHome(*Info) || !BCInHours(*Info, GetHour()))
	{
		return false;
	}
	FBCPlaceState Place;
	const IBCLifeInterface* Life = Info->Lot.IsNone() ? nullptr : IBCLifeInterface::Get(this);
	return !(Life && Life->GetPlaceState(Info->Lot, Place) && (Place.bShut || Place.bBoarded || Place.bBurnt));
}

bool UBCBuildingSubsystem::IsShutForCustomers(FName BuildingId) const
{
	const FBCBuildingInfo* Info = FindBuilding(BuildingId);
	if (!Info || BCIsHome(*Info) || Info->bDerelict)
	{
		return false;
	}
	return !IsOpen(BuildingId);
}

// ---------------------------------------------------------------- parts and doors
void UBCBuildingSubsystem::AddPart(ABCBuildingPart* Part)
{
	Parts.Add(Part);
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		ApplyTo(*Part, GetHour(), true);
	}
}

void UBCBuildingSubsystem::RemovePart(ABCBuildingPart* Part)
{
	Parts.Remove(Part);
}

void UBCBuildingSubsystem::AddDoor(ABCBuildingDoor* Door)
{
	Doors.FindOrAdd(Door->GetDoorBuilding()).Add(Door->GetDoorIndex(), Door);
}

void UBCBuildingSubsystem::RemoveDoor(ABCBuildingDoor* Door)
{
	if (TMap<int32, TWeakObjectPtr<ABCBuildingDoor>>* Found = Doors.Find(Door->GetDoorBuilding()))
	{
		const TWeakObjectPtr<ABCBuildingDoor>* Known = Found->Find(Door->GetDoorIndex());
		// The same door may already have been loaded again.
		if (Known && Known->Get() == Door)
		{
			Found->Remove(Door->GetDoorIndex());
		}
		if (Found->Num() == 0)
		{
			Doors.Remove(Door->GetDoorBuilding());
		}
	}
}

AActor* UBCBuildingSubsystem::GetDoor(FName BuildingId, int32 Index) const
{
	const FBCBuildingInfo* Info = FindBuilding(BuildingId);
	const TMap<int32, TWeakObjectPtr<ABCBuildingDoor>>* Found = Doors.Find(Info ? Info->Id : BuildingId);
	const TWeakObjectPtr<ABCBuildingDoor>* Door = Found ? Found->Find(Index) : nullptr;
	return Door ? Door->Get() : nullptr;
}

void UBCBuildingSubsystem::KeepDoor(FName BuildingId, int32 Index, bool bOutside, const FBCDoorState& State)
{
	FBCKeptDoor& Kept = KeptDoors.FindOrAdd(BuildingId).FindOrAdd(Index);
	Kept.State = State;
	Kept.bOutside = bOutside;
}

bool UBCBuildingSubsystem::RecallDoor(FName BuildingId, int32 Index, bool bOutside, FBCDoorState& Out) const
{
	const TMap<int32, FBCKeptDoor>* Found = KeptDoors.Find(BuildingId);
	if (const FBCKeptDoor* Kept = Found ? Found->Find(Index) : nullptr)
	{
		Out = Kept->State;
		return true;
	}
	if (const bool* Lock = bOutside ? KeptLocks.Find(BuildingId) : nullptr)
	{
		Out = FBCDoorState();
		Out.bLocked = *Lock;
		return true;
	}
	return false;
}

void UBCBuildingSubsystem::SetLocked(FName BuildingId, bool bLocked)
{
	const UWorld* World = GetWorld();
	const FBCBuildingInfo* Info = FindBuilding(BuildingId);
	if (!World || World->GetNetMode() == NM_Client || !Info)
	{
		return;
	}
	KeptLocks.Add(Info->Id, bLocked);
	if (TMap<int32, FBCKeptDoor>* Kept = KeptDoors.Find(Info->Id))
	{
		for (TPair<int32, FBCKeptDoor>& Pair : *Kept)
		{
			if (Pair.Value.bOutside && Pair.Value.State.Pose != EBCDoorPose::Broken)
			{
				Pair.Value.State.bLocked = bLocked;
				Pair.Value.State.Pose = bLocked ? EBCDoorPose::Closed : Pair.Value.State.Pose;
			}
		}
	}
	for (ABCBuildingDoor* Door : LoadedDoors(Info->Id))
	{
		if (Door->IsOutsideDoor())
		{
			Door->SetDoorLocked(bLocked);
		}
	}
}

TArray<ABCBuildingDoor*> UBCBuildingSubsystem::LoadedDoors(FName BuildingId) const
{
	// A copy, because changing a door may touch the lists.
	TArray<ABCBuildingDoor*> Out;
	if (const TMap<int32, TWeakObjectPtr<ABCBuildingDoor>>* Found = Doors.Find(BuildingId))
	{
		for (const TPair<int32, TWeakObjectPtr<ABCBuildingDoor>>& Pair : *Found)
		{
			if (ABCBuildingDoor* Door = Pair.Value.Get())
			{
				Out.Add(Door);
			}
		}
	}
	return Out;
}

// ---------------------------------------------------------------- reservations
bool UBCBuildingSubsystem::ReserveMarker(FName MarkerId, AActor* By)
{
	const UWorld* World = GetWorld();
	if (!By || !World || World->GetNetMode() == NM_Client)
	{
		return false;
	}
	TWeakObjectPtr<AActor>& Holder = Reserved.FindOrAdd(MarkerId);
	if (Holder.IsValid() && Holder.Get() != By)
	{
		return false;
	}
	Holder = By;
	return true;
}

void UBCBuildingSubsystem::ReleaseMarker(FName MarkerId, const AActor* By)
{
	const TWeakObjectPtr<AActor>* Holder = Reserved.Find(MarkerId);
	if (Holder && (!Holder->IsValid() || Holder->Get() == By))
	{
		Reserved.Remove(MarkerId);
	}
}

// ---------------------------------------------------------------- saving
FString UBCBuildingSubsystem::ExportSave() const
{
	// One line per building: id;L0 or L1 when its outside doors were locked or unlocked;door:pose:locked:outside ...
	TSet<FName> Ids;
	KeptDoors.GetKeys(Ids);
	for (const TPair<FName, bool>& Pair : KeptLocks)
	{
		Ids.Add(Pair.Key);
	}
	FString Text;
	for (const FName& Id : Ids)
	{
		Text += Id.ToString();
		if (const bool* Lock = KeptLocks.Find(Id))
		{
			Text += *Lock ? TEXT(";L1") : TEXT(";L0");
		}
		if (const TMap<int32, FBCKeptDoor>* Found = KeptDoors.Find(Id))
		{
			for (const TPair<int32, FBCKeptDoor>& Pair : *Found)
			{
				Text += FString::Printf(TEXT(";%d:%d:%d:%d"), Pair.Key, static_cast<int32>(Pair.Value.State.Pose), Pair.Value.State.bLocked ? 1 : 0, Pair.Value.bOutside ? 1 : 0);
			}
		}
		Text += TEXT("\n");
	}
	return Text;
}

bool UBCBuildingSubsystem::ImportSave(const FString& Text)
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return false;
	}
	KeptDoors.Reset();
	KeptLocks.Reset();
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	for (const FString& Line : Lines)
	{
		TArray<FString> Fields;
		Line.ParseIntoArray(Fields, TEXT(";"));
		if (Fields.Num() < 2)
		{
			continue;
		}
		const FName Id(*Fields[0]);
		for (int32 Index = 1; Index < Fields.Num(); ++Index)
		{
			if (Fields[Index].StartsWith(TEXT("L")))
			{
				KeptLocks.Add(Id, Fields[Index] == TEXT("L1"));
				continue;
			}
			TArray<FString> Values;
			Fields[Index].ParseIntoArray(Values, TEXT(":"));
			if (Values.Num() == 4)
			{
				FBCKeptDoor& Kept = KeptDoors.FindOrAdd(Id).FindOrAdd(FCString::Atoi(*Values[0]));
				Kept.State.Pose = static_cast<EBCDoorPose>(FMath::Clamp(FCString::Atoi(*Values[1]), 0, static_cast<int32>(EBCDoorPose::Broken)));
				Kept.State.bLocked = FCString::Atoi(*Values[2]) != 0;
				Kept.bOutside = FCString::Atoi(*Values[3]) != 0;
			}
		}
	}
	// Doors that are standing here already take over what was saved.
	TArray<FName> Ids;
	Doors.GetKeys(Ids);
	for (const FName& Id : Ids)
	{
		for (ABCBuildingDoor* Door : LoadedDoors(Id))
		{
			FBCDoorState State;
			if (RecallDoor(Id, Door->GetDoorIndex(), Door->IsOutsideDoor(), State))
			{
				Door->RestoreDoor(State);
			}
		}
	}
	return true;
}
