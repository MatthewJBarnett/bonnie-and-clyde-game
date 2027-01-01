#include "BCBuildingSubsystem.h"

#include "BCCsv.h"
#include "Async/Async.h"
#include "BCBuildingPart.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCTestMap.h"
#include "BCWholeWorld.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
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

static TAutoConsoleVariable<float> CVarBCNearBodies(
	TEXT("bc.Building.NearBodies"),
	80.f,
	TEXT("Metres round every player within which window panes and the walls of closed houses are solid piece by piece. Further away one box stands for a closed house."));

static TAutoConsoleVariable<float> CVarBCNearBudget(
	TEXT("bc.Building.NearBudgetMs"),
	0.7f,
	TEXT("Milliseconds for giving bodies to pieces, twenty times a second. An estimate, not measured."));

namespace
{
	/** Bodies go away this much further out than they came. */
	constexpr double GNearSlack = 3000.0;
	/** An aimed gun reaches this far. */
	constexpr double GAimReach = 35000.0;
	constexpr int32 GMostAimed = 3;
	constexpr double GAwakeSeconds = 20.0;
	/** The parts are looked after in this many steps, each part twice a second. */
	constexpr int32 GLookSteps = 10;
}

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
	InWorld.GetTimerManager().SetTimer(LookTimer, this, &UBCBuildingSubsystem::Look, 0.5f / GLookSteps, true, 0.1f);
	InWorld.GetTimerManager().SetTimer(NearTimer, this, &UBCBuildingSubsystem::StepNear, 0.05f, true, 0.05f);
	if (!InWorld.GetWorldPartition())
	{
		// The sheets of ground and street, made by bc/slice.py.
		for (TActorIterator<AStaticMeshActor> It(&InWorld); It; ++It)
		{
			const UStaticMesh* Sheet = It->GetStaticMeshComponent() ? It->GetStaticMeshComponent()->GetStaticMesh() : nullptr;
			if (Sheet && Sheet->GetPathName().StartsWith(TEXT("/Game/Generated/Slice/")))
			{
				FBCWholeWorld::AddHouse(**It);
			}
		}
		FTimerHandle Once;
		InWorld.GetTimerManager().SetTimer(Once, this, &UBCBuildingSubsystem::CountHouses, 1.f, false);
	}
}

void UBCBuildingSubsystem::CountHouses()
{
	const UWorld* World = GetWorld();
	FString Text;
	TSharedPtr<FJsonObject> Root;
	const TArray<TSharedPtr<FJsonValue>>* Wanted = nullptr;
	if (!World || !FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/town_houses.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()
		|| !Root->TryGetArrayField(UWorld::RemovePIEPrefix(World->GetMapName()), Wanted) || !Wanted)
	{
		// Not one of the small maps.
		return;
	}
	TSet<FName> There;
	for (const ABCBuildingPart* Part : Parts)
	{
		if (IsValid(Part) && Part->Layer == EBCBuildingLayer::Shell)
		{
			There.Add(Part->BuildingId);
		}
	}
	TArray<FName> Missing;
	for (const TSharedPtr<FJsonValue>& Item : *Wanted)
	{
		const FName Id(*Item->AsString());
		if (!There.Contains(Id))
		{
			Missing.Add(Id);
		}
	}
	FBCWholeWorld::SetNeverBuilt(*World, Wanted->Num(), Missing);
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
	LookStep = (LookStep + 1) % GLookSteps;
	if (LookStep == 0 && World->GetNetMode() != NM_Client)
	{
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
	LightRooms();
	const float Hour = GetHour();
	const int32 Count = FMath::DivideAndRoundUp(Parts.Num(), GLookSteps);
	for (int32 Step = 0; Step < Count; ++Step)
	{
		LookCursor = LookCursor + 1 < Parts.Num() ? LookCursor + 1 : 0;
		if (ABCBuildingPart* Part = Parts[LookCursor]; IsValid(Part))
		{
			ApplyTo(*Part, Hour, false);
		}
	}
	if (LookStep == 0)
	{
		BudgetShadows();
	}
}

void UBCBuildingSubsystem::LightRooms()
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!State)
	{
		return;
	}
	for (const APlayerState* Player : State->PlayerArray)
	{
		const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}
		const FVector Where = Pawn->GetActorLocation();
		const FBCBuildingInfo* Info = GetBuildingAt(Where);
		const TArray<TWeakObjectPtr<ABCBuildingPart>>* Lit = Info ? LitParts.Find(Info->Id) : nullptr;
		if (!Lit)
		{
			continue;
		}
		for (const TWeakObjectPtr<ABCBuildingPart>& Part : *Lit)
		{
			if (Part.IsValid())
			{
				Part->LightFor(Where);
			}
		}
	}
	if (LookStep != 0)
	{
		return;
	}
	// Twice a second: whoever works in a shop, a bar or the bank does not stand in the dark. At home people sleep.
	const APlayerController* Local = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Local && Local->PlayerCameraManager ? Local->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		if (It->GetPlayerState() || FVector::DistSquared2D(It->GetActorLocation(), Eye) > FMath::Square(9000.0))
		{
			continue;
		}
		const FBCBuildingInfo* Info = GetBuildingAt(It->GetActorLocation());
		const TArray<TWeakObjectPtr<ABCBuildingPart>>* Lit = Info && !BCIsHome(*Info) && !Info->bDerelict ? LitParts.Find(Info->Id) : nullptr;
		for (int32 Index = 0; Lit && Index < Lit->Num(); ++Index)
		{
			if (ABCBuildingPart* Part = (*Lit)[Index].Get())
			{
				Part->LightFor(It->GetActorLocation());
			}
		}
	}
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
		// Both spellings, as in UBCGameUserSettings. When neither exists nobody can say that they are on.
		const IConsoleVariable* Allow = IConsoleManager::Get().FindConsoleVariable(TEXT("r.MegaLights.Allowed"));
		Allow = Allow ? Allow : IConsoleManager::Get().FindConsoleVariable(TEXT("r.MegaLights.Allow"));
		const bool bMegaLights = Project && Project->GetInt() != 0 && Allow && Allow->GetInt() != 0;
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
	if (const IBCEconomyInterface* Tills = BCTestMap::IsTownGame(GetWorld()) ? IBCEconomyInterface::Get(this) : nullptr)
	{
		// Robbed today: closed until the next morning.
		const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
		const FName Known = Info->Lot.IsNone() ? BuildingId : Info->Lot;
		const FBCPlaceNote* Note = Tills->GetPlaceNotes().FindByPredicate([Known](const FBCPlaceNote& One) { return One.Place == Known; });
		if (Note && Game && Note->ClosedUntil > Game->GetTotalHours())
		{
			return false;
		}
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
	Parts.AddUnique(Part);
	if (Part->Layer == EBCBuildingLayer::Shell)
	{
		FBCWholeWorld::AddHouse(*Part);
	}
	if (!Part->BuildingId.IsNone() && Part->GetLamps().Num() > 0)
	{
		LitParts.FindOrAdd(Part->BuildingId).AddUnique(Part);
	}
	FNearSet Near;
	TInlineComponentArray<UInstancedStaticMeshComponent*> Pieces(Part);
	for (UInstancedStaticMeshComponent* Piece : Pieces)
	{
		const FName Profile = ABCBuildingPart::GetNearProfile(Piece);
		if (!Profile.IsNone())
		{
			Near.Pieces.Add(Piece);
			Near.Profiles.Add(Profile);
			Near.Bounds += Piece->Bounds.GetBox();
		}
	}
	if (Near.Pieces.Num() > 0)
	{
		Near.Part = Part;
		NearSets.Add(MoveTemp(Near));
	}
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		ApplyTo(*Part, GetHour(), true);
	}
}

void UBCBuildingSubsystem::RemovePart(ABCBuildingPart* Part)
{
	Parts.RemoveSwap(Part);
	if (Part->Layer == EBCBuildingLayer::Shell)
	{
		FBCWholeWorld::RemoveHouse(*Part);
	}
	if (TArray<TWeakObjectPtr<ABCBuildingPart>>* Lit = LitParts.Find(Part->BuildingId))
	{
		Lit->RemoveAllSwap([Part](const TWeakObjectPtr<ABCBuildingPart>& Other) { return !Other.IsValid() || Other.Get() == Part; });
	}
	NearSets.RemoveAllSwap([Part](const FNearSet& Set) { return !Set.Part.IsValid() || Set.Part.Get() == Part; });
}

// ---------------------------------------------------------------- what is solid only close by
void UBCBuildingSubsystem::StepNear()
{
	CSV_SCOPED_TIMING_STAT(BC, Houses);
	const UWorld* World = GetWorld();
	if (!World || NearSets.Num() == 0)
	{
		return;
	}
	// The host does this for everybody, a guest for itself: people and cars are predicted against the same walls that way.
	TArray<FVector, TInlineAllocator<8>> Players;
	TArray<TPair<FVector, FVector>, TInlineAllocator<8>> Aims;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		const APawn* Pawn = Controller ? ToRawPtr(Controller->GetPawn()) : nullptr;
		if (!Pawn)
		{
			continue;
		}
		Players.Add(Pawn->GetActorLocation());
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Pawn);
		if (Combatant && Combatant->IsAimingWeapon())
		{
			FVector Eye;
			FRotator View;
			Controller->GetPlayerViewPoint(Eye, View);
			Aims.Emplace(Eye, Eye + View.Vector() * GAimReach);
		}
	}

	const double Now = World->GetTimeSeconds();
	const double Reach = FMath::Clamp(static_cast<double>(CVarBCNearBodies.GetValueOnGameThread()), 20.0, 400.0) * 100.0;
	for (FNearSet& Set : NearSets)
	{
		Set.Distance = TNumericLimits<double>::Max();
		for (const FVector& Player : Players)
		{
			Set.Distance = FMath::Min(Set.Distance, FMath::Sqrt(Set.Bounds.ComputeSquaredDistanceToPoint(Player)));
		}
	}
	for (const TPair<FVector, FVector>& Aim : Aims)
	{
		// The first few houses along the barrel. Those behind are hidden by them.
		TArray<TPair<double, int32>, TInlineAllocator<32>> Hit;
		for (int32 Index = 0; Index < NearSets.Num(); ++Index)
		{
			if (NearSets[Index].Distance > Reach && FMath::LineBoxIntersection(NearSets[Index].Bounds, Aim.Key, Aim.Value, Aim.Value - Aim.Key))
			{
				Hit.Emplace(NearSets[Index].Bounds.ComputeSquaredDistanceToPoint(Aim.Key), Index);
			}
		}
		Hit.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		for (int32 Rank = 0; Rank < FMath::Min(Hit.Num(), GMostAimed); ++Rank)
		{
			NearSets[Hit[Rank].Value].KeepUntil = Now + GAwakeSeconds;
		}
	}

	const double Start = FPlatformTime::Seconds();
	const double Budget = FMath::Max(0.1, static_cast<double>(CVarBCNearBudget.GetValueOnGameThread())) * 0.001;
	const auto HasTime = [Start, Budget]() { return FPlatformTime::Seconds() - Start < Budget; };
	const auto Change = [](FNearSet& Set, int32 Index, bool bSolid)
	{
		if (UInstancedStaticMeshComponent* Piece = Set.Pieces[Index].Get())
		{
			if (bSolid)
			{
				Piece->SetCollisionProfileName(Set.Profiles[Index]);
			}
			else
			{
				Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
			Piece->RecreatePhysicsState();
		}
	};
	// Nearest first. At least one component in each step, or a large one would never get its turn.
	bool bAny = false;
	while (!bAny || HasTime())
	{
		FNearSet* Next = nullptr;
		for (FNearSet& Set : NearSets)
		{
			if (Set.Awake < Set.Pieces.Num() && (Set.Distance < Reach || Now < Set.KeepUntil) && (!Next || Set.Distance < Next->Distance))
			{
				Next = &Set;
			}
		}
		if (!Next)
		{
			break;
		}
		Change(*Next, Next->Awake++, true);
		bAny = true;
	}
	for (FNearSet& Set : NearSets)
	{
		while (Set.Awake > 0 && Set.Distance > Reach + GNearSlack && Now >= Set.KeepUntil && HasTime())
		{
			Change(Set, --Set.Awake, false);
		}
	}
}

void UBCBuildingSubsystem::WakeAt(const FVector& Location)
{
	const UWorld* World = GetWorld();
	for (FNearSet& Set : NearSets)
	{
		if (World && Set.Bounds.ExpandBy(100.0).IsInside(Location))
		{
			Set.KeepUntil = World->GetTimeSeconds() + GAwakeSeconds;
		}
	}
}

UInstancedStaticMeshComponent* UBCBuildingSubsystem::FindPiece(const FVector& Location, FName Tag, int32& OutItem) const
{
	OutItem = INDEX_NONE;
	for (const FNearSet& Set : NearSets)
	{
		if (!Set.Bounds.ExpandBy(50.0).IsInside(Location))
		{
			continue;
		}
		for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Weak : Set.Pieces)
		{
			UInstancedStaticMeshComponent* Piece = Weak.Get();
			if (!Piece || !Piece->GetStaticMesh() || !Piece->ComponentHasTag(Tag) || !Piece->Bounds.GetBox().ExpandBy(50.0).IsInside(Location))
			{
				continue;
			}
			const FVector Middle = Piece->GetStaticMesh()->GetBounds().Origin;
			for (int32 Item = 0; Item < Piece->GetInstanceCount(); ++Item)
			{
				FTransform At;
				if (Piece->GetInstanceTransform(Item, At, true) && FVector::DistSquared(At.TransformPosition(Middle), Location) < 16.0)
				{
					OutItem = Item;
					return Piece;
				}
			}
		}
	}
	return nullptr;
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

void UBCBuildingSubsystem::KeepDoor(FName BuildingId, int32 Index, bool bOutside, const FBCDoorState& State, bool bAsInMap)
{
	if (bAsInMap && !(bOutside && KeptLocks.Contains(BuildingId)))
	{
		if (TMap<int32, FBCKeptDoor>* Found = KeptDoors.Find(BuildingId))
		{
			Found->Remove(Index);
			if (Found->Num() == 0)
			{
				KeptDoors.Remove(BuildingId);
			}
		}
		return;
	}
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
	// Always in the same order, so that an unchanged world gives an unchanged save.
	TArray<FName> Sorted;
	for (const FName& Id : Ids)
	{
		Sorted.Add(Id);
	}
	Sorted.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	for (const FName& Id : Sorted)
	{
		Text += Id.ToString();
		if (const bool* Lock = KeptLocks.Find(Id))
		{
			Text += *Lock ? TEXT(";L1") : TEXT(";L0");
		}
		if (const TMap<int32, FBCKeptDoor>* Found = KeptDoors.Find(Id))
		{
			TArray<int32> Indices;
			Found->GetKeys(Indices);
			Indices.Sort([](int32 A, int32 B) { return A < B; });
			for (const int32 Index : Indices)
			{
				const FBCKeptDoor& Kept = (*Found)[Index];
				Text += FString::Printf(TEXT(";%d:%d:%d:%d"), Index, static_cast<int32>(Kept.State.Pose), Kept.State.bLocked ? 1 : 0, Kept.bOutside ? 1 : 0);
			}
		}
		Text += TEXT("\n");
	}
	// Never empty: an empty answer leaves the last one in the saved game, with doors open that have long been closed.
	return Text.IsEmpty() ? FString(TEXT("\n")) : Text;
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

// ---------------------------------------------------------------- a test for every room
namespace BCRoomLight
{
	/** Lux on the darkest of four walls, straight from the lamps; what walls and ceiling send back comes on top. Below this a room is dark. */
	constexpr double LeastLux = 4.0;

	static double DarkestWall(const ABCBuildingPart& Part, const FBCBuildingInfo& Info, const FBCBuildingRoom& Room)
	{
		const FVector Middle = Room.Bounds.GetCenter();
		const FVector Half = Room.Bounds.GetExtent();
		double Least = TNumericLimits<double>::Max();
		for (const FVector& Side : { FVector(Half.X - 30.0, 0.0, 0.0), FVector(30.0 - Half.X, 0.0, 0.0), FVector(0.0, Half.Y - 30.0, 0.0), FVector(0.0, 30.0 - Half.Y, 0.0) })
		{
			const FVector Point = Info.Transform.TransformPosition(FVector(Middle.X + Side.X, Middle.Y + Side.Y, Room.Bounds.Min.Z + 150.0));
			double Lux = 0.0;
			for (int32 Index = 0; Index < Part.GetLamps().Num(); ++Index)
			{
				const UPointLightComponent* Light = Part.GetLamps()[Index].Light;
				// By the room and not by a line of sight, because the fixture itself is in the way of a line.
				if (!Light || !Part.IsLampBurning(Index) || !Room.Bounds.ExpandBy(10.0).IsInside(Info.Transform.InverseTransformPosition(Light->GetComponentLocation())))
				{
					continue;
				}
				const double Away = FVector::Dist(Light->GetComponentLocation(), Point);
				const double Edge = FMath::Square(FMath::Clamp(1.0 - FMath::Pow(Away / Light->AttenuationRadius, 4.0), 0.0, 1.0));
				Lux += Part.GetLumens(Index) / (4.0 * UE_DOUBLE_PI) / FMath::Square(FMath::Max(Away, 50.0) * 0.01) * Edge;
			}
			Least = FMath::Min(Least, Lux);
		}
		return Least;
	}

	/**
	 * BC.Rooms.Light [town]: into every house that is loaded, at noon, at dusk, at midnight and at its closing time. From outside: lamps and glass agree, and an open business is lit.
	 * Through the door: nothing goes out. Inside: every room is lit, and stays lit when the clock says that it is time to close.
	 */
	static void Measure(const TArray<FString>& Args, UWorld* World)
	{
		const UBCBuildingService* Service = World ? UBCBuildingService::Get(World) : nullptr;
		if (!Service)
		{
			return;
		}
		int32 Houses = 0;
		int32 Rooms = 0;
		int32 Bad = 0;
		const auto Say = [&Bad](const FBCBuildingInfo& Info, float Hour, const FString& What)
		{
			++Bad;
			UE_LOG(LogBC, Warning, TEXT("ROOMS NO %s at %.1f: %s"), *Info.Id.ToString(), Hour, *What);
		};
		const ABCGameState* State = World->GetGameState<ABCGameState>();
		for (TActorIterator<ABCBuildingPart> It(World); It; ++It)
		{
			ABCBuildingPart* Part = *It;
			const int32 Lamps = Part->GetLamps().Num();
			const FBCBuildingInfo* Info = Lamps > 0 && !Part->BuildingId.IsNone() ? Service->FindBuilding(Part->BuildingId) : nullptr;
			if (!Info || !Info->bEnterable || (Args.Num() > 0 && Info->Town != FName(*Args[0])))
			{
				continue;
			}
			++Houses;
			const bool bHasHours = Info->OpenHour >= 0.f && Info->OpenHour != Info->CloseHour;
			for (const float Hour : { 12.5f, 19.5f, 0.5f, bHasHours ? FMath::Fmod(Info->CloseHour - 0.05f + 24.f, 24.f) : 21.f })
			{
				Part->ForgetGuests();
				Part->ApplyHour(Hour, Info->OpenHour, Info->CloseHour, true);
				TArray<bool> Before;
				int32 Burning = 0;
				for (int32 Index = 0; Index < Lamps; ++Index)
				{
					Before.Add(Part->IsLampBurning(Index));
					Burning += Before.Last() ? 1 : 0;
				}
				if (Part->IsGlassBurning(false) && Burning == 0)
				{
					Say(*Info, Hour, TEXT("the glass glows, and no lamp burns"));
				}
				const bool bOpen = bHasHours && (Info->OpenHour < Info->CloseHour ? Hour > Info->OpenHour && Hour < Info->CloseHour : Hour > Info->OpenHour || Hour < Info->CloseHour);
				if (bOpen && !Info->bDerelict && Service->IsOpen(Info->Id) && Burning < Lamps)
				{
					Say(*Info, Hour, FString::Printf(TEXT("open, and only %d of %d lamps burn"), Burning, Lamps));
				}
				for (const FBCBuildingRoom& Room : Info->Rooms)
				{
					const FVector Middle = Room.Bounds.GetCenter();
					Part->LightFor(Info->Transform.TransformPosition(FVector(Middle.X, Middle.Y, Room.Bounds.Min.Z + 95.0)));
					// The guest comes in, and an hour later is still there.
					for (const float Later : { Hour, FMath::Fmod(Hour + 1.f, 24.f) })
					{
						Part->ApplyHour(Later, Info->OpenHour, Info->CloseHour, true);
						for (int32 Index = 0; Index < Lamps; ++Index)
						{
							if (Before[Index] && !Part->IsLampBurning(Index))
							{
								Say(*Info, Later, TEXT("a lamp went out when somebody was in the house"));
								Before[Index] = false;
							}
						}
						const double Lux = DarkestWall(*Part, *Info, Room);
						if (Lux < LeastLux)
						{
							Say(*Info, Later, FString::Printf(TEXT("%s (%s) is dark, %.1f lux on the darkest wall, wanted %.1f"), *Room.Id.ToString(), *Room.Kind.ToString(), Lux, LeastLux));
						}
					}
					++Rooms;
				}
				if (!Part->IsGlassBurning(true))
				{
					Say(*Info, Hour, TEXT("the lamps burn, and the glass is dark"));
				}
			}
			Part->ForgetGuests();
			Part->ApplyHour(State ? State->Hour : 12.f, Info->OpenHour, Info->CloseHour, true);
		}
		UE_LOG(LogBC, Display, TEXT("ROOMS result: %d faults in %d houses, %d visits to a room"), Bad, Houses, Rooms);
	}

	static FAutoConsoleCommandWithWorldAndArgs Command(TEXT("BC.Rooms.Light"), TEXT("BC.Rooms.Light [town]: goes into every room that is loaded, at noon, dusk, midnight and closing time, and compares outside, door and inside. Writes ROOMS result into the log."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Measure));
}
