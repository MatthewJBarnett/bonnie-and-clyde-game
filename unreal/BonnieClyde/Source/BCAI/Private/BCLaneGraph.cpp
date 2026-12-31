#include "BCLaneGraph.h"

#include "Algo/Reverse.h"
#include "BCAISettings.h"
#include "BCAITypes.h"
#include "BCDataSubsystem.h"
#include "BCTestMap.h"
#include "BCReady.h"
#include "BCWorldFile.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "ZoneGraphData.h"
#include "ZoneGraphSubsystem.h"
#include "ZoneGraphTypes.h"

// ---- paths

void FBCPath::Finish()
{
	// Points on top of each other would give a zero direction.
	for (int32 Index = Points.Num() - 1; Index > 0; --Index)
	{
		if (FVector::DistSquared(Points[Index], Points[Index - 1]) < 1.0)
		{
			Points.RemoveAt(Index);
		}
	}
	Distances.Reset(Points.Num());
	Length = 0.f;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		if (Index > 0)
		{
			Length += static_cast<float>(FVector::Dist(Points[Index - 1], Points[Index]));
		}
		Distances.Add(Length);
	}
}

void FBCPath::Sample(float Distance, FVector& OutPosition, FVector& OutDirection) const
{
	if (Points.Num() < 2)
	{
		OutPosition = Points.Num() ? Points[0] : FVector::ZeroVector;
		OutDirection = FVector::ForwardVector;
		return;
	}
	const float Clamped = FMath::Clamp(Distance, 0.f, Length);
	int32 Low = 0;
	int32 High = Points.Num() - 1;
	while (High - Low > 1)
	{
		const int32 Middle = (Low + High) / 2;
		(Distances[Middle] <= Clamped ? Low : High) = Middle;
	}
	const float Span = FMath::Max(Distances[High] - Distances[Low], 0.01f);
	OutPosition = FMath::Lerp(Points[Low], Points[High], static_cast<double>((Clamped - Distances[Low]) / Span));
	OutDirection = (Points[High] - Points[Low]).GetSafeNormal();
}

FVector FBCPath::At(float Distance) const
{
	FVector Position;
	FVector Direction;
	Sample(Distance, Position, Direction);
	return Position;
}

float FBCPath::Project(const FVector& Position, float& OutDistanceSquared) const
{
	float Best = 0.f;
	double BestSquared = TNumericLimits<double>::Max();
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		// Flat: heights may still be unknown.
		const FVector2D A(Points[Index - 1]);
		const FVector2D AB = FVector2D(Points[Index]) - A;
		const double Alpha = FMath::Clamp(FVector2D::DotProduct(FVector2D(Position) - A, AB) / FMath::Max(AB.SizeSquared(), 1.0), 0.0, 1.0);
		const double Squared = FVector2D::DistSquared(FVector2D(Position), A + AB * Alpha);
		if (Squared < BestSquared)
		{
			BestSquared = Squared;
			Best = FMath::Lerp(Distances[Index - 1], Distances[Index], static_cast<float>(Alpha));
		}
	}
	OutDistanceSquared = static_cast<float>(BestSquared);
	return Best;
}

FBCPath FBCPath::Offset(float Right) const
{
	FBCPath Result;
	const int32 Count = Points.Num();
	Result.Points.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector In = Index > 0 ? (Points[Index] - Points[Index - 1]).GetSafeNormal2D() : FVector::ZeroVector;
		const FVector Out = Index < Count - 1 ? (Points[Index + 1] - Points[Index]).GetSafeNormal2D() : FVector::ZeroVector;
		const FVector Direction = (In + Out).GetSafeNormal2D();
		// Keep the width in bends, within reason.
		const double Stretch = Index > 0 && Index < Count - 1 ? FMath::Min(1.0 / FMath::Max(FVector::DotProduct(Direction, Out), 0.6), 1.6) : 1.0;
		Result.Points.Add(Points[Index] + FVector(-Direction.Y, Direction.X, 0.0) * Right * Stretch);
	}
	Result.Finish();
	return Result;
}

FBCPath FBCPath::Section(float From, float To) const
{
	FBCPath Result;
	From = FMath::Clamp(From, 0.f, Length);
	To = FMath::Clamp(To, From, Length);
	Result.Points.Add(At(From));
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		if (Distances[Index] > From + 1.f && Distances[Index] < To - 1.f)
		{
			Result.Points.Add(Points[Index]);
		}
	}
	Result.Points.Add(At(To));
	Result.Finish();
	return Result;
}

// ---- start

bool UBCLaneGraphSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBCLaneGraphSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency(UZoneGraphSubsystem::StaticClass());
}

void UBCLaneGraphSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	BCReady::Watch(TEXT("streets"), this, [this](FString& Words)
	{
		Words = FString::Printf(TEXT("%d roads, %d lanes, %d pavements, %d doors, %d places to stay"), Edges.Num(), Lanes.Num(), WalkLinks.Num(), Doors.Num(), Spots.Num());
		return bReady && !Lanes.IsEmpty() && !WalkLinks.IsEmpty() && !Doors.IsEmpty() && !Spots.IsEmpty() ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	LoadTowns();
	if (BCTestMap::Is(&InWorld))
	{
		// Streets that are not there: no traffic and no crowd.
		return;
	}
	const TCHAR* Source = TEXT("network.json");
	if (!LoadNetwork())
	{
		TArray<FRawRoad> Roads;
		Source = TEXT("the Zone Graph");
		if (!LoadZoneGraph(Roads))
		{
			Source = TEXT("world.json");
			LoadWorldLinks(Roads);
		}
		SplitRoads(Roads);
	}
	LoadLots();
	BuildLanes();
	BuildWalks();
	BuildDoors();
	BuildParking();
	BuildSpots();

	Checksum = FCrc::MemCrc32(TEXT("BC"), 2);
	for (const FBCDoor& Door : Doors)
	{
		const int32 Values[] = {FMath::RoundToInt32(Door.Position.X / 10.0), FMath::RoundToInt32(Door.Position.Y / 10.0), Door.Link};
		Checksum = FCrc::MemCrc32(Values, sizeof(Values), Checksum);
	}
	const int32 Counts[] = {Lanes.Num(), Nodes.Num(), WalkLinks.Num(), Parking.Num(), Spots.Num()};
	Checksum = FCrc::MemCrc32(Counts, sizeof(Counts), Checksum);
	bReady = Edges.Num() > 0;
	if (!bReady)
	{
		BCReady::Silent(TEXT("streets"), TEXT("No roads were found: the town has neither passers-by nor traffic. Content/Data/World/network.json."));
	}
	UE_LOG(LogBCAI, Log, TEXT("Lane graph from %s: %d roads, %d lanes, %d junctions, %d pavements, %d doors, %d parking spots, %d places to stay, checksum %08x"),
		Source, Edges.Num(), Lanes.Num(), Nodes.Num(), WalkLinks.Num(), Doors.Num(), Parking.Num(), Spots.Num(), Checksum);
}

static TSharedPtr<FJsonObject> LoadWorldFile(const TCHAR* Name)
{
	return BCReadWorldFile(Name);
}

static bool ReadPoint(const TSharedPtr<FJsonValue>& Value, FVector& Out)
{
	const TArray<TSharedPtr<FJsonValue>>* Numbers = nullptr;
	if (!Value.IsValid() || !Value->TryGetArray(Numbers) || Numbers->Num() < 2)
	{
		return false;
	}
	Out = FVector((*Numbers)[0]->AsNumber(), (*Numbers)[1]->AsNumber(), Numbers->Num() > 2 ? (*Numbers)[2]->AsNumber() : 0.0);
	return true;
}

void UBCLaneGraphSubsystem::LoadTowns()
{
	Towns.Reset();
	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	if (const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr)
	{
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			if (Pair.Value.Radius > 0.f)
			{
				FBCTown& Town = Towns.AddDefaulted_GetRef();
				Town.Id = Pair.Key;
				Town.Center = Pair.Value.Position;
				Town.Radius = Pair.Value.Radius;
				Town.bCity = Pair.Key == TEXT("dallas");
			}
		}
	}
	// Grapevine, Stringtown and Kilgore are no towns in the list of places, but they have streets, shops and people. Without this they were open country, and nearly empty.
	const TSharedPtr<FJsonObject> File = LoadWorldFile(TEXT("lots.json"));
	const TArray<TSharedPtr<FJsonValue>>* Lots = nullptr;
	if (File.IsValid() && File->TryGetArrayField(TEXT("lots"), Lots))
	{
		TMap<FName, TArray<FVector>> Hamlets;
		for (const TSharedPtr<FJsonValue>& Value : *Lots)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			FString TownName;
			FVector Front;
			if (Object.IsValid() && Object->TryGetStringField(TEXT("town"), TownName) && TownName != TEXT("country") && ReadPoint(Object->TryGetField(TEXT("front")), Front))
			{
				const FName Id(*TownName);
				if (!Towns.ContainsByPredicate([Id](const FBCTown& Known) { return Known.Id == Id; }))
				{
					Hamlets.FindOrAdd(Id).Add(Front);
				}
			}
		}
		for (const TPair<FName, TArray<FVector>>& Pair : Hamlets)
		{
			const FBox Ground(Pair.Value);
			FBCTown& Town = Towns.AddDefaulted_GetRef();
			Town.Id = Pair.Key;
			Town.Center = Ground.GetCenter();
			for (const FVector& Front : Pair.Value)
			{
				Town.Radius = FMath::Max(Town.Radius, static_cast<float>(FVector::Dist2D(Front, Town.Center)) + 2500.f);
			}
		}
	}
	// Smallest first, so that a small town inside the edge of the city keeps its own name. The ids break ties the same way everywhere.
	Towns.Sort([](const FBCTown& A, const FBCTown& B) { return A.Radius != B.Radius ? A.Radius < B.Radius : A.Id.LexicalLess(B.Id); });
	FBCTown& Country = Towns.AddDefaulted_GetRef();
	Country.Id = TEXT("country");
}

int32 UBCLaneGraphSubsystem::FindTown(const FVector& Position) const
{
	for (int32 Index = 0; Index < Towns.Num() - 1; ++Index)
	{
		if (FVector::DistSquaredXY(Position, Towns[Index].Center) < FMath::Square(Towns[Index].Radius))
		{
			return Index;
		}
	}
	return Towns.Num() - 1;
}

static EBCDoorKind DoorKindFor(const FString& Type)
{
	static const TMap<FString, EBCDoorKind> Kinds = {
		{TEXT("house"), EBCDoorKind::Home}, {TEXT("safehouse"), EBCDoorKind::Home}, {TEXT("hotel"), EBCDoorKind::Home}, {TEXT("motel"), EBCDoorKind::Home}, {TEXT("camp"), EBCDoorKind::Home},
		{TEXT("cafe"), EBCDoorKind::Food}, {TEXT("speakeasy"), EBCDoorKind::Night}, {TEXT("dancehall"), EBCDoorKind::Night}, {TEXT("theatre"), EBCDoorKind::Night}, {TEXT("gym"), EBCDoorKind::Night},
		{TEXT("church"), EBCDoorKind::Church}, {TEXT("bank"), EBCDoorKind::Bank}, {TEXT("train_station"), EBCDoorKind::Station}, {TEXT("docks"), EBCDoorKind::Work},
		{TEXT("police"), EBCDoorKind::Law}, {TEXT("prison"), EBCDoorKind::Law}, {TEXT("courthouse"), EBCDoorKind::Law}, {TEXT("armory"), EBCDoorKind::Law},
		{TEXT("store"), EBCDoorKind::Shop}, {TEXT("market"), EBCDoorKind::Shop}, {TEXT("clothing"), EBCDoorKind::Shop}, {TEXT("jewelry"), EBCDoorKind::Shop}, {TEXT("barber"), EBCDoorKind::Shop},
		{TEXT("gunsmith"), EBCDoorKind::Shop}, {TEXT("fence"), EBCDoorKind::Shop}, {TEXT("doctor"), EBCDoorKind::Shop}, {TEXT("hospital"), EBCDoorKind::Shop}, {TEXT("bathhouse"), EBCDoorKind::Shop},
		{TEXT("roadside"), EBCDoorKind::Open}, {TEXT("bridge"), EBCDoorKind::Open}, {TEXT("lake"), EBCDoorKind::Open}, {TEXT("cave"), EBCDoorKind::Open}, {TEXT("ruin"), EBCDoorKind::Open}, {TEXT("still"), EBCDoorKind::Open}};
	const EBCDoorKind* Found = Kinds.Find(Type.ToLower());
	return Found ? *Found : EBCDoorKind::Work;
}

// ---- road sources

/** Ids are written as text or as numbers. */
static FString ReadId(const FJsonObject& Object, const TCHAR* Field)
{
	const TSharedPtr<FJsonValue> Value = Object.TryGetField(Field);
	FString Text;
	double Number = 0.0;
	if (Value.IsValid() && !Value->TryGetString(Text) && Value->TryGetNumber(Number))
	{
		Text = FString::FromInt(static_cast<int32>(Number));
	}
	return Text;
}

bool UBCLaneGraphSubsystem::LoadNetwork()
{
	const TSharedPtr<FJsonObject> File = LoadWorldFile(TEXT("network.json"));
	const TArray<TSharedPtr<FJsonValue>>* FileNodes = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* FileEdges = nullptr;
	if (!File.IsValid() || !File->TryGetArrayField(TEXT("nodes"), FileNodes) || !File->TryGetArrayField(TEXT("edges"), FileEdges))
	{
		return false;
	}
	TMap<FString, int32> NodeOf;
	for (const TSharedPtr<FJsonValue>& Value : *FileNodes)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		FVector Position;
		if (Object.IsValid() && ReadPoint(Object->TryGetField(TEXT("pos")), Position))
		{
			const int32 Index = Nodes.AddDefaulted();
			Nodes[Index].Position = Position;
			NodeOf.Add(ReadId(*Object, TEXT("id")), Index);
		}
	}
	for (const TSharedPtr<FJsonValue>& Value : *FileEdges)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
		if (!Object.IsValid() || !Object->TryGetArrayField(TEXT("pts"), Points))
		{
			continue;
		}
		const int32* A = NodeOf.Find(ReadId(*Object, TEXT("a")));
		const int32* B = NodeOf.Find(ReadId(*Object, TEXT("b")));
		if (!A || !B)
		{
			continue;
		}
		FBCRoadEdge Edge;
		Edge.A = *A;
		Edge.B = *B;
		FVector Last = FVector::ZeroVector;
		for (int32 Index = 0; Index < Points->Num(); ++Index)
		{
			FVector Point;
			FVector Next;
			if (!ReadPoint((*Points)[Index], Point))
			{
				continue;
			}
			// Straight stretches do not need a point every four metres.
			const bool bEnd = Index == 0 || Index == Points->Num() - 1;
			const bool bBend = !bEnd && ReadPoint((*Points)[Index + 1], Next) && FVector::DotProduct((Point - Last).GetSafeNormal(), (Next - Point).GetSafeNormal()) < 0.9993;
			if (bEnd || bBend || FVector::DistSquared(Point, Last) > FMath::Square(1900.0))
			{
				Edge.Path.Points.Add(Point);
				Last = Point;
			}
		}
		Edge.Path.Finish();
		if (Edge.Path.Points.Num() < 2 || Edge.Path.Length < 200.f)
		{
			continue;
		}
		FString Kind;
		double Half = 350.0;
		double Walk = 0.0;
		Object->TryGetStringField(TEXT("kind"), Kind);
		Object->TryGetNumberField(TEXT("half"), Half);
		Object->TryGetNumberField(TEXT("walk"), Walk);
		// Alleys are for people on foot and for escapes; traffic keeps out, but they are lanes like any other for a driver with a reason.
		Edge.Kind = Kind == TEXT("highway") ? EBCRoadKind::Highway : Kind == TEXT("street") ? EBCRoadKind::Street : Kind == TEXT("dirt") || Kind == TEXT("alley") ? EBCRoadKind::Dirt : EBCRoadKind::Road;
		Edge.Width = static_cast<float>(FMath::Clamp(Half * 2.0, 350.0, 2400.0));
		Edge.Town = FindTown(Edge.Path.At(Edge.Path.Length * 0.5f));
		Edge.bPavement = Walk > 60.0 || (Edge.Town != Towns.Num() - 1 && Kind != TEXT("highway"));
		Edge.WalkOffset = Edge.Width * 0.5f + (Walk > 60.0 ? static_cast<float>(Walk) * 0.5f : 80.f);
		// Slabs 16 cm, boards 18, Grapevine's own 14.5 (AddPavement in BCRoadBuilder.cpp, KERB in bc/slice.py): never more than 2 cm wrong before anybody has looked for the ground.
		Edge.WalkLift = Walk > 60.0 ? 16.f : 0.f;
		const int32 EdgeIndex = Edges.Add(MoveTemp(Edge));
		Nodes[*A].Edges.Add(EdgeIndex);
		if (*A != *B)
		{
			Nodes[*B].Edges.Add(EdgeIndex);
		}
	}
	return Edges.Num() > 0;
}

void UBCLaneGraphSubsystem::LoadLots()
{
	const TSharedPtr<FJsonObject> File = LoadWorldFile(TEXT("lots.json"));
	const TArray<TSharedPtr<FJsonValue>>* Lots = nullptr;
	if (!File.IsValid() || !File->TryGetArrayField(TEXT("lots"), Lots))
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Value : *Lots)
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		FBCDoor Door;
		if (!Object.IsValid() || !ReadPoint(Object->TryGetField(TEXT("front")), Door.Position))
		{
			continue;
		}
		FString Kind;
		FString Zone;
		FString Location;
		Object->TryGetStringField(TEXT("kind"), Kind);
		Object->TryGetStringField(TEXT("zone"), Zone);
		Object->TryGetStringField(TEXT("location"), Location);
		if (Kind == TEXT("billboard") || Kind == TEXT("windmill") || Kind == TEXT("derrick"))
		{
			continue;
		}
		Door.Location = Location.IsEmpty() ? NAME_None : FName(*Location);
		Door.Kind = DoorKindFor(Kind);
		if (Location.IsEmpty() && Door.Kind == EBCDoorKind::Work)
		{
			// Unnamed buildings follow their zone.
			if (Zone == TEXT("residential") || Zone == TEXT("mansion") || Zone == TEXT("shack") || Zone == TEXT("farm"))
			{
				Door.Kind = EBCDoorKind::Home;
			}
			else if (Kind == TEXT("shop") || Zone == TEXT("commercial"))
			{
				Door.Kind = Kind == TEXT("office") ? EBCDoorKind::Work : EBCDoorKind::Shop;
			}
		}
		FileDoors.Add(Door);
	}
}

bool UBCLaneGraphSubsystem::LoadZoneGraph(TArray<FRawRoad>& OutRoads) const
{
	const UZoneGraphSubsystem* ZoneGraph = GetWorld()->GetSubsystem<UZoneGraphSubsystem>();
	if (!ZoneGraph)
	{
		return false;
	}
	const FZoneGraphTag Vehicles = ZoneGraph->GetTagByName(TEXT("Vehicles"));
	for (const FRegisteredZoneGraphData& Registered : ZoneGraph->GetRegisteredZoneGraphData())
	{
		const AZoneGraphData* ZoneData = Registered.ZoneGraphData;
		// Streamed data would differ between machines, and the crowd would with it.
#if WITH_EDITOR
		const bool bStreamed = ZoneData && ZoneData->GetIsSpatiallyLoaded();
#else
		// The flag exists only in the editor. In the packed game, what is always there lies in the persistent level.
		const bool bStreamed = ZoneData && ZoneData->GetLevel() != GetWorld()->PersistentLevel;
#endif
		if (!Registered.bInUse || !ZoneData || (GetWorld()->IsPartitionedWorld() && bStreamed))
		{
			continue;
		}
		const FZoneGraphStorage& Storage = ZoneData->GetStorage();
		for (const FZoneData& Zone : Storage.Zones)
		{
			// The road is rebuilt from its first car lane: the middle line lies on the left of a lane that keeps right.
			for (int32 LaneIndex = Zone.LanesBegin; LaneIndex < Zone.LanesEnd; ++LaneIndex)
			{
				const FZoneLaneData& Lane = Storage.Lanes[LaneIndex];
				const float Length = Storage.LanePointProgressions[Lane.PointsEnd - 1];
				if ((Vehicles.IsValid() && !Lane.Tags.Contains(Vehicles)) || Length < 2500.f)
				{
					continue;
				}
				FBCPath Path;
				for (int32 Point = Lane.PointsBegin; Point < Lane.PointsEnd; ++Point)
				{
					Path.Points.Add(Storage.LanePoints[Point]);
				}
				Path.Finish();
				FRawRoad Road;
				Road.Path = Path.Offset(-Lane.Width * 0.5f);
				Road.Width = Lane.Width * 2.f;
				Road.Kind = Lane.Width > 330.f ? EBCRoadKind::Highway : EBCRoadKind::Street;
				if (Road.Path.Points.Num() > 1)
				{
					OutRoads.Add(MoveTemp(Road));
				}
				break;
			}
		}
	}
	return OutRoads.Num() > 0;
}

void UBCLaneGraphSubsystem::LoadWorldLinks(TArray<FRawRoad>& OutRoads) const
{
	UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr;
	if (!Data)
	{
		return;
	}
	const TArray<TSharedPtr<FJsonValue>>& WorldBucket = Data->GetBucket(TEXT("world"));
	const TSharedPtr<FJsonObject> WorldObject = WorldBucket.Num() ? WorldBucket[0]->AsObject() : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Links = nullptr;
	if (WorldObject.IsValid() && WorldObject->TryGetArrayField(TEXT("roads"), Links))
	{
		for (const TSharedPtr<FJsonValue>& Link : *Links)
		{
			const TArray<TSharedPtr<FJsonValue>>& Entry = Link->AsArray();
			if (Entry.Num() < 3)
			{
				continue;
			}
			const FBCLocation* From = Data->FindLocation(FName(*Entry[0]->AsString()));
			const FBCLocation* To = Data->FindLocation(FName(*Entry[1]->AsString()));
			if (!From || !To)
			{
				continue;
			}
			const FString Kind = Entry[2]->AsString();
			FRawRoad Road;
			Road.Kind = Kind == TEXT("highway") ? EBCRoadKind::Highway : Kind == TEXT("dirt") ? EBCRoadKind::Dirt : EBCRoadKind::Road;
			Road.Width = Road.Kind == EBCRoadKind::Highway ? 900.f : Road.Kind == EBCRoadKind::Dirt ? 520.f : 700.f;
			const FVector Along = To->Position - From->Position;
			const FVector Side = FVector(-Along.Y, Along.X, 0.0).GetSafeNormal();
			const uint32 Seed = FCrc::StrCrc32(*Entry[0]->AsString()) ^ FCrc::StrCrc32(*Entry[1]->AsString());
			const double Bend = BCAI::HashRange(Seed, 3, -0.07f, 0.07f) * Along.Size2D();
			const int32 Steps = FMath::Max(4, FMath::CeilToInt32(Along.Size2D() / 2500.0));
			for (int32 Step = 0; Step <= Steps; ++Step)
			{
				const double Alpha = static_cast<double>(Step) / Steps;
				Road.Path.Points.Add(From->Position + Along * Alpha + Side * (FMath::Sin(Alpha * UE_DOUBLE_PI) + 0.4 * FMath::Sin(Alpha * UE_DOUBLE_PI * 3.0)) * Bend);
			}
			Road.Path.Finish();
			OutRoads.Add(MoveTemp(Road));
		}
	}
	// Plain blocks in the towns, turned a little so that no two look alike.
	for (int32 TownIndex = 0; TownIndex < Towns.Num() - 1; ++TownIndex)
	{
		const FBCTown& Town = Towns[TownIndex];
		const double Block = Town.bCity ? 9000.0 : 7500.0;
		const double Angle = BCAI::HashRange(FCrc::StrCrc32(*Town.Id.ToString().ToLower()), 5, -0.35f, 0.35f);
		const FVector Forward(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
		const FVector Right(-Forward.Y, Forward.X, 0.0);
		const double Reach = Town.Radius * 0.82;
		const int32 Count = FMath::FloorToInt32(Reach / Block);
		for (int32 Line = -Count; Line <= Count; ++Line)
		{
			const double Across = Line * Block;
			const double Half = FMath::Sqrt(FMath::Max(Reach * Reach - Across * Across, 0.0));
			if (Half < Block)
			{
				continue;
			}
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				const FVector Along = Pass ? Right : Forward;
				const FVector Side = Pass ? Forward : Right;
				FRawRoad Road;
				Road.Kind = EBCRoadKind::Street;
				Road.Width = Line == 0 ? 1100.f : 800.f;
				const int32 Steps = FMath::Max(2, FMath::CeilToInt32(Half * 2.0 / 3000.0));
				for (int32 Step = 0; Step <= Steps; ++Step)
				{
					Road.Path.Points.Add(Town.Center + Side * Across + Along * FMath::Lerp(-Half, Half, static_cast<double>(Step) / Steps));
				}
				Road.Path.Finish();
				OutRoads.Add(MoveTemp(Road));
			}
		}
	}
}

// ---- junctions

int32 UBCLaneGraphSubsystem::FindOrAddNode(const FVector& Position)
{
	constexpr double Merge = 700.0;
	const FIntPoint Cell = CellOf(Position);
	int32 Best = INDEX_NONE;
	double BestSquared = Merge * Merge;
	for (int32 X = -1; X <= 1; ++X)
	{
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			if (const TArray<int32>* Found = NodeCells.Find(Cell + FIntPoint(X, Y)))
			{
				for (const int32 Index : *Found)
				{
					const double Squared = FVector::DistSquaredXY(Nodes[Index].Position, Position);
					if (Squared < BestSquared && FMath::Abs(Nodes[Index].Position.Z - Position.Z) < 450.0)
					{
						BestSquared = Squared;
						Best = Index;
					}
				}
			}
		}
	}
	if (Best == INDEX_NONE)
	{
		Best = Nodes.AddDefaulted();
		Nodes[Best].Position = Position;
		NodeCells.FindOrAdd(Cell).Add(Best);
	}
	return Best;
}

void UBCLaneGraphSubsystem::SplitRoads(TArray<FRawRoad>& Roads)
{
	struct FSegment
	{
		int32 Road;
		int32 Point;
	};
	TMap<FIntPoint, TArray<FSegment>> Cells;
	TArray<TArray<float>> Cuts;
	Cuts.SetNum(Roads.Num());
	for (int32 RoadIndex = 0; RoadIndex < Roads.Num(); ++RoadIndex)
	{
		const FBCPath& Path = Roads[RoadIndex].Path;
		Cuts[RoadIndex].Add(0.f);
		Cuts[RoadIndex].Add(Path.Length);
		for (int32 Point = 1; Point < Path.Points.Num(); ++Point)
		{
			const FIntPoint A = CellOf(Path.Points[Point - 1].ComponentMin(Path.Points[Point]) - FVector(700.0));
			const FIntPoint B = CellOf(Path.Points[Point - 1].ComponentMax(Path.Points[Point]) + FVector(700.0));
			for (int32 X = A.X; X <= B.X; ++X)
			{
				for (int32 Y = A.Y; Y <= B.Y; ++Y)
				{
					Cells.FindOrAdd(FIntPoint(X, Y)).Add({RoadIndex, Point});
				}
			}
		}
	}

	const auto TestPair = [&Roads, &Cuts](const FSegment& One, const FSegment& Two)
	{
		const FBCPath& PathOne = Roads[One.Road].Path;
		const FBCPath& PathTwo = Roads[Two.Road].Path;
		const FVector A = PathOne.Points[One.Point - 1];
		const FVector B = PathOne.Points[One.Point];
		const FVector C = PathTwo.Points[Two.Point - 1];
		const FVector D = PathTwo.Points[Two.Point];
		const FVector AB = B - A;
		const FVector CD = D - C;
		const double Cross = AB.X * CD.Y - AB.Y * CD.X;
		if (FMath::Abs(Cross) > 0.05 * AB.Size2D() * CD.Size2D())
		{
			const FVector AC = C - A;
			const double S = (AC.X * CD.Y - AC.Y * CD.X) / Cross;
			const double T = (AC.X * AB.Y - AC.Y * AB.X) / Cross;
			// A little beyond the ends counts, so that roads which almost meet are joined.
			const double SlackS = 600.0 / FMath::Max(AB.Size2D(), 1.0);
			const double SlackT = 600.0 / FMath::Max(CD.Size2D(), 1.0);
			const bool bEndS = One.Point == 1 || One.Point == PathOne.Points.Num() - 1;
			const bool bEndT = Two.Point == 1 || Two.Point == PathTwo.Points.Num() - 1;
			if (S > (bEndS ? -SlackS : -0.001) && S < 1.0 + (bEndS ? SlackS : 0.001) && T > (bEndT ? -SlackT : -0.001) && T < 1.0 + (bEndT ? SlackT : 0.001))
			{
				// Bridges cross without meeting.
				const double HeightOne = FMath::Lerp(A.Z, B.Z, FMath::Clamp(S, 0.0, 1.0));
				const double HeightTwo = FMath::Lerp(C.Z, D.Z, FMath::Clamp(T, 0.0, 1.0));
				if (FMath::Abs(HeightOne - HeightTwo) < 450.0)
				{
					Cuts[One.Road].Add(FMath::Lerp(PathOne.Distances[One.Point - 1], PathOne.Distances[One.Point], static_cast<float>(FMath::Clamp(S, 0.0, 1.0))));
					Cuts[Two.Road].Add(FMath::Lerp(PathTwo.Distances[Two.Point - 1], PathTwo.Distances[Two.Point], static_cast<float>(FMath::Clamp(T, 0.0, 1.0))));
				}
			}
		}
	};

	TSet<uint64> Tested;
	const auto SegmentKey = [](const FSegment& Segment) { return (static_cast<uint32>(Segment.Road) << 14) ^ static_cast<uint32>(Segment.Point); };
	for (const TPair<FIntPoint, TArray<FSegment>>& Cell : Cells)
	{
		for (int32 I = 0; I < Cell.Value.Num(); ++I)
		{
			for (int32 J = I + 1; J < Cell.Value.Num(); ++J)
			{
				FSegment One = Cell.Value[I];
				FSegment Two = Cell.Value[J];
				if (One.Road == Two.Road)
				{
					continue;
				}
				if (One.Road > Two.Road)
				{
					Swap(One, Two);
				}
				bool bAlready = false;
				Tested.Add((static_cast<uint64>(SegmentKey(One)) << 32) | SegmentKey(Two), &bAlready);
				if (!bAlready)
				{
					TestPair(One, Two);
				}
			}
		}
	}

	for (int32 RoadIndex = 0; RoadIndex < Roads.Num(); ++RoadIndex)
	{
		const FRawRoad& Road = Roads[RoadIndex];
		TArray<float>& Cut = Cuts[RoadIndex];
		Cut.Sort();
		TArray<float> Clean;
		for (const float Distance : Cut)
		{
			if (Clean.Num() == 0 || Distance - Clean.Last() > 700.f)
			{
				Clean.Add(Distance);
			}
			else if (Distance >= Road.Path.Length - 1.f && Clean.Num() > 1)
			{
				Clean.Last() = Distance;
			}
		}
		for (int32 Index = 1; Index < Clean.Num(); ++Index)
		{
			FBCRoadEdge Edge;
			Edge.Path = Road.Path.Section(Clean[Index - 1], Clean[Index]);
			if (Edge.Path.Points.Num() < 2)
			{
				continue;
			}
			Edge.A = FindOrAddNode(Edge.Path.Points[0]);
			Edge.B = FindOrAddNode(Edge.Path.Points.Last());
			if (Edge.A == Edge.B)
			{
				continue;
			}
			// Meet exactly in the middle of the junction.
			Edge.Path.Points[0] = Nodes[Edge.A].Position;
			Edge.Path.Points.Last() = Nodes[Edge.B].Position;
			Edge.Path.Finish();
			Edge.Width = Road.Width;
			Edge.Kind = Road.Kind;
			Edge.Town = FindTown(Edge.Path.At(Edge.Path.Length * 0.5f));
			Edge.bPavement = Edge.Town != Towns.Num() - 1;
			Edge.WalkOffset = Edge.Width * 0.5f + (Edge.bPavement ? 170.f : 90.f);
			const int32 EdgeIndex = Edges.Add(MoveTemp(Edge));
			Nodes[Edges[EdgeIndex].A].Edges.Add(EdgeIndex);
			Nodes[Edges[EdgeIndex].B].Edges.Add(EdgeIndex);
		}
	}
}

// ---- car lanes

/** Cars stand at both kerbs here, see BuildParking. */
static bool HasParking(const FBCRoadEdge& Edge)
{
	return Edge.bPavement && Edge.Width >= 780.f;
}

/** Nose in to the kerb, as in the photographs, where two cars still pass between the tails: 14 m. */
static bool IsParkingAngled(const FBCRoadEdge& Edge)
{
	return Edge.Width >= 1400.f;
}

/** From the middle of the road to the middle of the lane, cm. */
static float LaneOffset(const FBCRoadEdge& Edge)
{
	const float Usual = Edge.Width * 0.24f;
	if (!HasParking(Edge))
	{
		return Usual;
	}
	// A parked car takes 189 cm from the kerb, one at an angle 439. A quarter of the road out, as elsewhere, the traffic of Main Street (9.6 m) drove up to 33 cm deep through the parked cars, or stopped behind each.
	// Half a car (94) and 40 cm of air; never nearer to the middle than 120, so that two cars can meet.
	const float Clear = Edge.Width * 0.5f - (IsParkingAngled(Edge) ? 439.f : 189.f) - 134.f;
	return FMath::Min(Usual, FMath::Max(Clear, 120.f));
}

void UBCLaneGraphSubsystem::BuildLanes()
{
	for (FBCRoadNode& Node : Nodes)
	{
		float Widest = 0.f;
		for (const int32 EdgeIndex : Node.Edges)
		{
			Widest = FMath::Max(Widest, Edges[EdgeIndex].Width);
		}
		Node.Radius = Node.IsJunction() ? Widest * 0.5f + 350.f : 120.f;
	}

	TArray<TArray<int32>> Arriving;
	TArray<TArray<int32>> Leaving;
	Arriving.SetNum(Nodes.Num());
	Leaving.SetNum(Nodes.Num());
	for (int32 EdgeIndex = 0; EdgeIndex < Edges.Num(); ++EdgeIndex)
	{
		FBCRoadEdge& Edge = Edges[EdgeIndex];
		const float Trim = FMath::Min(1.f, Edge.Path.Length * 0.35f / FMath::Max(Nodes[Edge.A].Radius, Nodes[Edge.B].Radius));
		const FBCPath Middle = Edge.Path.Section(Nodes[Edge.A].Radius * Trim, Edge.Path.Length - Nodes[Edge.B].Radius * Trim);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			FBCLane Lane;
			FBCPath Line = Middle;
			if (Side == 1)
			{
				Algo::Reverse(Line.Points);
				Line.Finish();
			}
			Lane.Path = Line.Offset(LaneOffset(Edge));
			Lane.Width = Edge.Width * 0.45f;
			Lane.Kind = Edge.Kind;
			Lane.Edge = EdgeIndex;
			Lane.Town = Edge.Town;
			Lane.Node = Side == 0 ? Edge.B : Edge.A;
			const bool bInTown = Edge.Town != Towns.Num() - 1;
			Lane.SpeedLimit = bInTown ? (Edge.Kind == EBCRoadKind::Highway ? 1250.f : 1000.f) : Edge.Kind == EBCRoadKind::Highway ? 2000.f : Edge.Kind == EBCRoadKind::Dirt ? 1050.f : 1550.f;
			if (Lane.Path.Points.Num() < 2)
			{
				continue;
			}
			const int32 LaneIndex = Lanes.Add(MoveTemp(Lane));
			(Side == 0 ? Edge.ForwardLane : Edge.BackwardLane) = LaneIndex;
			Arriving[Lanes[LaneIndex].Node].Add(LaneIndex);
			Leaving[Side == 0 ? Edge.A : Edge.B].Add(LaneIndex);
		}
	}

	for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
	{
		for (const int32 From : Arriving[NodeIndex])
		{
			for (const int32 To : Leaving[NodeIndex])
			{
				const bool bSameRoad = Lanes[From].Edge == Lanes[To].Edge;
				if (bSameRoad && Nodes[NodeIndex].Edges.Num() > 1)
				{
					continue;
				}
				FVector Start;
				FVector StartDirection;
				FVector End;
				FVector EndDirection;
				Lanes[From].Path.Sample(Lanes[From].Path.Length, Start, StartDirection);
				Lanes[To].Path.Sample(0.f, End, EndDirection);
				FBCLane Turn;
				const double Reach = FMath::Max(FVector::Dist(Start, End) * (bSameRoad ? 1.3 : 0.42), 60.0);
				const FVector ControlOne = Start + StartDirection * Reach;
				const FVector ControlTwo = End - EndDirection * Reach;
				constexpr int32 Steps = 9;
				for (int32 Step = 0; Step <= Steps; ++Step)
				{
					const double T = static_cast<double>(Step) / Steps;
					const double U = 1.0 - T;
					Turn.Path.Points.Add(Start * U * U * U + ControlOne * 3.0 * U * U * T + ControlTwo * 3.0 * U * T * T + End * T * T * T);
				}
				Turn.Path.Finish();
				if (Turn.Path.Points.Num() < 2)
				{
					continue;
				}
				const double Cross = StartDirection.X * EndDirection.Y - StartDirection.Y * EndDirection.X;
				const double Dot = FVector::DotProduct(StartDirection, EndDirection);
				Turn.Turn = Dot > 0.75 ? 0 : Cross > 0.0 ? 1 : -1;
				Turn.bTurn = true;
				Turn.Node = NodeIndex;
				Turn.Kind = Lanes[To].Kind;
				Turn.Width = FMath::Min(Lanes[From].Width, Lanes[To].Width);
				Turn.Town = Lanes[From].Town;
				Turn.SpeedLimit = Dot > 0.93 ? FMath::Min(Lanes[From].SpeedLimit, Lanes[To].SpeedLimit) : bSameRoad ? 250.f : Turn.Turn == 1 ? 380.f : 480.f;
				Turn.Next.Add(To);
				const int32 TurnIndex = Lanes.Add(MoveTemp(Turn));
				Lanes[From].Next.Add(TurnIndex);
			}
		}
	}

	for (int32 LaneIndex = 0; LaneIndex < Lanes.Num(); ++LaneIndex)
	{
		if (Lanes[LaneIndex].bTurn)
		{
			continue;
		}
		const FBCPath& Path = Lanes[LaneIndex].Path;
		for (float Distance = 0.f; Distance <= Path.Length; Distance += static_cast<float>(CellSize) * 0.4f)
		{
			LaneCells.FindOrAdd(CellOf(Path.At(Distance))).AddUnique(LaneIndex);
		}
		LaneCells.FindOrAdd(CellOf(Path.Points.Last())).AddUnique(LaneIndex);
	}
}

// ---- pavements

int32 UBCLaneGraphSubsystem::AddWalkNode(const FVector& Position)
{
	const int32 Index = WalkNodes.AddDefaulted();
	WalkNodes[Index].Position = Position;
	return Index;
}

int32 UBCLaneGraphSubsystem::AddWalkLink(int32 A, int32 B, FBCPath&& Path, bool bCrossing, int32 Town, bool bPavement)
{
	if (A == B || Path.Points.Num() < 2)
	{
		return INDEX_NONE;
	}
	const int32 Index = WalkLinks.AddDefaulted();
	FBCWalkLink& Link = WalkLinks[Index];
	Link.A = A;
	Link.B = B;
	Link.Path = MoveTemp(Path);
	Link.bCrossing = bCrossing;
	Link.Town = Town;
	Link.bPavement = bPavement;
	WalkNodes[A].Links.Add(Index);
	WalkNodes[B].Links.Add(Index);
	return Index;
}

void UBCLaneGraphSubsystem::BuildWalks()
{
	// The two pavement ends of a road at a junction, seen looking away from it.
	struct FEnd
	{
		double Angle;
		int32 Left;
		int32 Right;
		int32 Town;
		float Lift;
	};
	TArray<TArray<FEnd>> Ends;
	Ends.SetNum(Nodes.Num());
	for (const FBCRoadEdge& Edge : Edges)
	{
		const float Trim = FMath::Min(1.f, Edge.Path.Length * 0.35f / FMath::Max(Nodes[Edge.A].Radius, Nodes[Edge.B].Radius));
		const FBCPath Middle = Edge.Path.Section(Nodes[Edge.A].Radius * Trim, Edge.Path.Length - Nodes[Edge.B].Radius * Trim);
		const float Side = Edge.WalkOffset;
		FBCPath Right = Middle.Offset(Side);
		FBCPath Left = Middle.Offset(-Side);
		for (FVector& Point : Right.Points)
		{
			Point.Z += Edge.WalkLift;
		}
		for (FVector& Point : Left.Points)
		{
			Point.Z += Edge.WalkLift;
		}
		if (Right.Points.Num() < 2 || Left.Points.Num() < 2)
		{
			continue;
		}
		const int32 RightA = AddWalkNode(Right.Points[0]);
		const int32 RightB = AddWalkNode(Right.Points.Last());
		const int32 LeftA = AddWalkNode(Left.Points[0]);
		const int32 LeftB = AddWalkNode(Left.Points.Last());
		const FVector Out = Middle.Points[1] - Middle.Points[0];
		const FVector Back = Middle.Points.Last(1) - Middle.Points.Last();
		Ends[Edge.A].Add({FMath::Atan2(Out.Y, Out.X), LeftA, RightA, Edge.Town, Edge.WalkLift});
		Ends[Edge.B].Add({FMath::Atan2(Back.Y, Back.X), RightB, LeftB, Edge.Town, Edge.WalkLift});
		if (Edge.bPavement)
		{
			Towns[Edge.Town].PavementLength += Right.Length + Left.Length;
		}
		AddWalkLink(RightA, RightB, MoveTemp(Right), false, Edge.Town, Edge.bPavement);
		AddWalkLink(LeftA, LeftB, MoveTemp(Left), false, Edge.Town, Edge.bPavement);
	}

	const auto Straight = [this](int32 A, int32 B)
	{
		FBCPath Path;
		Path.Points = {WalkNodes[A].Position, WalkNodes[B].Position};
		Path.Finish();
		return Path;
	};
	for (TArray<FEnd>& Around : Ends)
	{
		Around.Sort([](const FEnd& A, const FEnd& B) { return A.Angle < B.Angle; });
		for (int32 Index = 0; Index < Around.Num(); ++Index)
		{
			const FEnd& End = Around[Index];
			FBCPath Across = Straight(End.Left, End.Right);
			if (End.Lift > 0.f && Across.Length > 400.f)
			{
				// Down from one kerb and up the other, not through the air.
				const FVector From = Across.Points[0];
				const FVector To = Across.Points[1];
				const FVector Way = (To - From).GetSafeNormal();
				const FVector Down(0.0, 0.0, End.Lift);
				Across.Points = {From, From + Way * 95.0, From + Way * 115.0 - Down, To - Way * 115.0 - Down, To - Way * 95.0, To};
				Across.Finish();
			}
			AddWalkLink(End.Left, End.Right, MoveTemp(Across), true, End.Town, false);
			if (Around.Num() > 1)
			{
				// Angles grow clockwise here, so our right side is next to the following road's left side.
				const FEnd& Following = Around[(Index + 1) % Around.Num()];
				AddWalkLink(End.Right, Following.Left, Straight(End.Right, Following.Left), false, End.Town, false);
			}
		}
	}

	for (int32 LinkIndex = 0; LinkIndex < WalkLinks.Num(); ++LinkIndex)
	{
		const FBCPath& Path = WalkLinks[LinkIndex].Path;
		for (float Distance = 0.f; Distance <= Path.Length; Distance += static_cast<float>(CellSize) * 0.4f)
		{
			WalkCells.FindOrAdd(CellOf(Path.At(Distance))).AddUnique(LinkIndex);
		}
	}
}

// ---- doors

bool UBCLaneGraphSubsystem::Attach(FBCDoor& Door) const
{
	float BestSquared = FMath::Square(14000.f);
	const FIntPoint Cell = CellOf(Door.Position);
	for (int32 X = -2; X <= 2; ++X)
	{
		for (int32 Y = -2; Y <= 2; ++Y)
		{
			if (const TArray<int32>* Found = WalkCells.Find(Cell + FIntPoint(X, Y)))
			{
				for (const int32 LinkIndex : *Found)
				{
					if (WalkLinks[LinkIndex].bCrossing)
					{
						continue;
					}
					float Squared = 0.f;
					const float Along = WalkLinks[LinkIndex].Path.Project(Door.Position, Squared);
					if (Squared < BestSquared)
					{
						BestSquared = Squared;
						Door.Link = LinkIndex;
						Door.LinkDistance = Along;
					}
				}
			}
		}
	}
	if (Door.Link == INDEX_NONE)
	{
		return false;
	}
	if (FMath::IsNearlyZero(Door.Position.Z))
	{
		Door.Position.Z = WalkLinks[Door.Link].Path.At(Door.LinkDistance).Z;
	}
	Door.Town = FindTown(Door.Position);
	return true;
}

void UBCLaneGraphSubsystem::AddDoor(FName Location, const FVector& Position, EBCDoorKind Kind)
{
	FBCDoor Door;
	Door.Location = Location;
	Door.Position = Position;
	Door.Kind = Kind;
	if (!Attach(Door))
	{
		return;
	}
	const int32 Index = Doors.Add(Door);
	Towns[Door.Town].Doors.Add(Index);
	Towns[Door.Town].DoorsByKind[static_cast<int32>(Kind)].Add(Index);
}

/** Benches, walls, doors and corners from street_spots.json (tools/street-spots.py), and the near side of parked cars. */
void UBCLaneGraphSubsystem::BuildSpots()
{
	static const TMap<FString, EBCSpotKind> Kinds = { { TEXT("sit"), EBCSpotKind::Sit }, { TEXT("lean"), EBCSpotKind::Lean }, { TEXT("talk"), EBCSpotKind::Talk }, { TEXT("door"), EBCSpotKind::Door }, { TEXT("look"), EBCSpotKind::Look },
		{ TEXT("hitch"), EBCSpotKind::Horse }, { TEXT("horse_pet"), EBCSpotKind::Horse }, { TEXT("horse_hold"), EBCSpotKind::Horse } };
	const TSharedPtr<FJsonObject> File = LoadWorldFile(TEXT("street_spots.json"));
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (File.IsValid() && File->TryGetArrayField(TEXT("spots"), Rows))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			// Every row keeps its number, because those who talk know each other by it.
			FBCStreetSpot& Spot = Spots.AddDefaulted_GetRef();
			const TArray<TSharedPtr<FJsonValue>>* Row = nullptr;
			if (!Value.IsValid() || !Value->TryGetArray(Row) || Row->Num() < 7)
			{
				continue;
			}
			const EBCSpotKind* Kind = Kinds.Find((*Row)[1]->AsString());
			Spot.Kind = Kind ? *Kind : EBCSpotKind::Look;
			if (Spot.Kind == EBCSpotKind::Horse)
			{
				if (!UBCAISettings::Get().bHorses)
				{
					// Nobody ties up a horse that is not there. The row keeps its number.
					continue;
				}
				Spot.Act = FName(*(*Row)[1]->AsString());
			}
			Spot.Place.Position = FVector((*Row)[2]->AsNumber(), (*Row)[3]->AsNumber(), (*Row)[4]->AsNumber());
			Spot.Yaw = static_cast<float>((*Row)[5]->AsNumber());
			Spot.Mate = static_cast<int32>((*Row)[6]->AsNumber());
			Attach(Spot.Place);
		}
	}
	for (const FBCParkingSpot& Car : Parking)
	{
		if (BCAI::Hash01(Car.Seed, 71) < 0.3f)
		{
			// On the side of the kerb, looking at the car.
			FBCStreetSpot& Spot = Spots.AddDefaulted_GetRef();
			Spot.Kind = EBCSpotKind::Car;
			Spot.Place.Position = Car.Transform.TransformPosition(FVector(BCAI::HashRange(Car.Seed, 72, -40.f, 120.f), 138.0, 0.0));
			Spot.Yaw = static_cast<float>(Car.Transform.Rotator().Yaw) - 90.f;
			Attach(Spot.Place);
		}
	}
}

void UBCLaneGraphSubsystem::BuildDoors()
{
	for (const FBCDoor& Door : FileDoors)
	{
		AddDoor(Door.Location, Door.Position, Door.Kind);
	}
	const bool bHaveRealDoors = FileDoors.Num() > 40;

	const UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	if (const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr)
	{
		TArray<FName> Ids;
		Data->GetLocations().GetKeys(Ids);
		Ids.Sort(FNameLexicalLess());
		for (const FName Id : Ids)
		{
			const FBCLocation& Location = *Data->FindLocation(Id);
			if (Location.Radius <= 0.f && !FileDoors.ContainsByPredicate([Id](const FBCDoor& Door) { return Door.Location == Id; }))
			{
				AddDoor(Id, Location.Position, DoorKindFor(Location.Type.ToString()));
			}
		}
	}

	// Homes, offices and workshops along the pavements, where no list of real doors says better.
	if (!bHaveRealDoors)
	{
		const int32 LinkCount = WalkLinks.Num();
		for (int32 LinkIndex = 0; LinkIndex < LinkCount; ++LinkIndex)
		{
			if (!WalkLinks[LinkIndex].bPavement)
			{
				continue;
			}
			const FBCPath& Path = WalkLinks[LinkIndex].Path;
			int32 Number = 0;
			for (float Distance = 1100.f; Distance < Path.Length - 1000.f; Distance += 2400.f)
			{
				const uint32 Seed = BCAI::Hash(LinkIndex, 77 + Number++);
				FVector Position;
				FVector Direction;
				Path.Sample(Distance + BCAI::HashRange(Seed, 1, -500.f, 500.f), Position, Direction);
				// The pavements were made right side first, then left side, so the houses lie on the outer side of each.
				const FVector Right(-Direction.Y, Direction.X, 0.0);
				const FVector ToRoad = [&]()
				{
					float Along = 0.f;
					const int32 Lane = FindNearestLane(Position, 3000.f, Along);
					return Lane == INDEX_NONE ? -Right : Lanes[Lane].Path.At(Along) - Position;
				}();
				const FVector Outward = FVector::DotProduct(ToRoad, Right) > 0.0 ? -Right : Right;
				const float Roll = BCAI::Hash01(Seed, 2);
				AddDoor(NAME_None, Position + Outward * 260.0, Roll < 0.5f ? EBCDoorKind::Home : Roll < 0.8f ? EBCDoorKind::Work : Roll < 0.93f ? EBCDoorKind::Shop : EBCDoorKind::Food);
			}
		}
	}
}

void UBCLaneGraphSubsystem::BuildParking()
{
	for (int32 LaneIndex = 0; LaneIndex < Lanes.Num(); ++LaneIndex)
	{
		const FBCLane& Lane = Lanes[LaneIndex];
		if (Lane.bTurn || Lane.Edge == INDEX_NONE || !HasParking(Edges[Lane.Edge]))
		{
			continue;
		}
		const float Spacing = FMath::Max(UBCAISettings::Get().ParkedSpacing, 6.f) * 100.f * (Towns[Lane.Town].bCity ? 1.f : 2.f);
		int32 Number = 0;
		for (float Distance = 1200.f; Distance < Lane.Path.Length - 1200.f; Distance += Spacing)
		{
			FBCParkingSpot Spot;
			Spot.Seed = BCAI::Hash(LaneIndex, 911 + Number++);
			if (BCAI::Hash01(Spot.Seed, 1) > 0.62f)
			{
				continue;
			}
			FVector Position;
			FVector Direction;
			Lane.Path.Sample(Distance + BCAI::HashRange(Spot.Seed, 2, -600.f, 600.f), Position, Direction);
			const FVector Right(-Direction.Y, Direction.X, 0.0);
			const bool bAngled = IsParkingAngled(Edges[Lane.Edge]);
			const double ToKerb = Edges[Lane.Edge].Width * 0.5 - LaneOffset(Edges[Lane.Edge]) - (bAngled ? 230.0 : 95.0);
			FRotator Rotation = Direction.Rotation();
			Rotation.Yaw += bAngled ? 48.0 : BCAI::HashRange(Spot.Seed, 3, -2.5f, 2.5f);
			Spot.Transform = FTransform(Rotation, Position + Right * ToKerb);
			Spot.Town = Lane.Town;
			Parking.Add(Spot);
		}
	}
}

// ---- questions

int32 UBCLaneGraphSubsystem::FindNearestLane(const FVector& Position, float MaxDistance, float& OutDistanceAlong, const FVector* Facing) const
{
	int32 Best = INDEX_NONE;
	float BestScore = FMath::Square(MaxDistance);
	const int32 Reach = FMath::CeilToInt32(MaxDistance / CellSize);
	const FIntPoint Cell = CellOf(Position);
	for (int32 X = -Reach; X <= Reach; ++X)
	{
		for (int32 Y = -Reach; Y <= Reach; ++Y)
		{
			const TArray<int32>* Found = LaneCells.Find(Cell + FIntPoint(X, Y));
			if (!Found)
			{
				continue;
			}
			for (const int32 LaneIndex : *Found)
			{
				float Squared = 0.f;
				const float Along = Lanes[LaneIndex].Path.Project(Position, Squared);
				if (Facing)
				{
					FVector Point;
					FVector Direction;
					Lanes[LaneIndex].Path.Sample(Along, Point, Direction);
					if (FVector::DotProduct(Direction, *Facing) < 0.0)
					{
						Squared = FMath::Square(FMath::Sqrt(Squared) + 900.f);
					}
				}
				if (Squared < BestScore)
				{
					BestScore = Squared;
					Best = LaneIndex;
					OutDistanceAlong = Along;
				}
			}
		}
	}
	return Best;
}

void UBCLaneGraphSubsystem::FindLanesInRadius(const FVector& Position, float Radius, TArray<int32>& OutLanes) const
{
	OutLanes.Reset();
	const int32 Reach = FMath::CeilToInt32(Radius / CellSize);
	const FIntPoint Cell = CellOf(Position);
	for (int32 X = -Reach; X <= Reach; ++X)
	{
		for (int32 Y = -Reach; Y <= Reach; ++Y)
		{
			if (const TArray<int32>* Found = LaneCells.Find(Cell + FIntPoint(X, Y)))
			{
				for (const int32 LaneIndex : *Found)
				{
					OutLanes.AddUnique(LaneIndex);
				}
			}
		}
	}
}

int32 UBCLaneGraphSubsystem::FindNearestDoor(const FVector& Position, float MaxDistance) const
{
	int32 Best = INDEX_NONE;
	double BestSquared = FMath::Square(static_cast<double>(MaxDistance));
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const double Squared = FVector::DistSquaredXY(Doors[Index].Position, Position);
		if (Squared < BestSquared)
		{
			BestSquared = Squared;
			Best = Index;
		}
	}
	return Best;
}

namespace
{
	struct FOpenNode
	{
		float Cost;
		int32 Node;
		bool operator<(const FOpenNode& Other) const { return Cost != Other.Cost ? Cost < Other.Cost : Node < Other.Node; }
	};
	struct FVisit
	{
		float Cost;
		int32 FromLink;
		bool bClosed;
	};
}

bool UBCLaneGraphSubsystem::FindWalk(int32 FromDoor, int32 ToDoor, float MaxLength, FBCPath& OutPath) const
{
	return Doors.IsValidIndex(FromDoor) && Doors.IsValidIndex(ToDoor) && FromDoor != ToDoor && FindWay(Doors[FromDoor], Doors[ToDoor], MaxLength, OutPath);
}

bool UBCLaneGraphSubsystem::FindWay(const FBCDoor& From, const FBCDoor& To, float MaxLength, FBCPath& OutPath) const
{
	if (!WalkLinks.IsValidIndex(From.Link) || !WalkLinks.IsValidIndex(To.Link) || FVector::Dist2D(From.Position, To.Position) > MaxLength)
	{
		return false;
	}
	const FBCWalkLink& FirstLink = WalkLinks[From.Link];
	const FBCWalkLink& LastLink = WalkLinks[To.Link];
	OutPath = FBCPath();
	OutPath.Points.Add(From.Position);

	const auto AppendSection = [&OutPath](const FBCPath& Path, float Start, float End)
	{
		if (Start <= End)
		{
			OutPath.Points.Append(Path.Section(Start, End).Points);
		}
		else
		{
			TArray<FVector> Points = Path.Section(End, Start).Points;
			Algo::Reverse(Points);
			OutPath.Points.Append(Points);
		}
	};

	if (From.Link == To.Link)
	{
		AppendSection(FirstLink.Path, From.LinkDistance, To.LinkDistance);
	}
	else
	{
		TMap<int32, FVisit> Visits;
		TArray<FOpenNode> Open;
		const auto Heuristic = [this, &To](int32 Node) { return static_cast<float>(FVector::Dist2D(WalkNodes[Node].Position, To.Position)); };
		const auto Reach = [&Visits, &Open, &Heuristic](int32 Node, float Cost, int32 Link)
		{
			FVisit& Visit = Visits.FindOrAdd(Node, FVisit{TNumericLimits<float>::Max(), INDEX_NONE, false});
			if (!Visit.bClosed && Cost < Visit.Cost)
			{
				Visit.Cost = Cost;
				Visit.FromLink = Link;
				Open.HeapPush(FOpenNode{Cost + Heuristic(Node), Node});
			}
		};
		Reach(FirstLink.A, From.LinkDistance, INDEX_NONE);
		Reach(FirstLink.B, FirstLink.Path.Length - From.LinkDistance, INDEX_NONE);
		int32 Goal = INDEX_NONE;
		while (Open.Num() > 0)
		{
			FOpenNode Current{0.f, 0};
			Open.HeapPop(Current);
			FVisit& Visit = Visits.FindChecked(Current.Node);
			if (Visit.bClosed)
			{
				continue;
			}
			Visit.bClosed = true;
			const float Cost = Visit.Cost;
			if (Current.Cost > MaxLength * 1.3f)
			{
				return false;
			}
			if (Current.Node == LastLink.A || Current.Node == LastLink.B)
			{
				Goal = Current.Node;
				break;
			}
			for (const int32 LinkIndex : WalkNodes[Current.Node].Links)
			{
				const FBCWalkLink& Link = WalkLinks[LinkIndex];
				// People would rather not cross, and rather keep to the pavement.
				const float LinkCost = Link.Path.Length * (Link.bPavement ? 1.f : 1.25f) + (Link.bCrossing ? 900.f : 0.f);
				Reach(Link.A == Current.Node ? Link.B : Link.A, Cost + LinkCost, LinkIndex);
			}
		}
		if (Goal == INDEX_NONE)
		{
			return false;
		}
		TArray<TPair<int32, int32>> Steps;	// link, node it ends at
		int32 Node = Goal;
		while (true)
		{
			const int32 LinkIndex = Visits.FindChecked(Node).FromLink;
			if (LinkIndex == INDEX_NONE)
			{
				break;
			}
			Steps.Add(TPair<int32, int32>(LinkIndex, Node));
			Node = WalkLinks[LinkIndex].A == Node ? WalkLinks[LinkIndex].B : WalkLinks[LinkIndex].A;
		}
		AppendSection(FirstLink.Path, From.LinkDistance, Node == FirstLink.A ? 0.f : FirstLink.Path.Length);
		for (int32 Index = Steps.Num() - 1; Index >= 0; --Index)
		{
			const FBCWalkLink& Link = WalkLinks[Steps[Index].Key];
			const bool bForward = Link.B == Steps[Index].Value;
			AppendSection(Link.Path, bForward ? 0.f : Link.Path.Length, bForward ? Link.Path.Length : 0.f);
		}
		AppendSection(LastLink.Path, Goal == LastLink.A ? 0.f : LastLink.Path.Length, To.LinkDistance);
	}
	OutPath.Points.Add(To.Position);
	OutPath.Finish();
	return OutPath.Points.Num() > 1 && OutPath.Length <= MaxLength;
}

bool UBCLaneGraphSubsystem::FindDrive(int32 FromLane, int32 ToLane, TArray<int32>& OutLanes) const
{
	OutLanes.Reset();
	if (!Lanes.IsValidIndex(FromLane) || !Lanes.IsValidIndex(ToLane))
	{
		return false;
	}
	if (FromLane == ToLane)
	{
		OutLanes.Add(FromLane);
		return true;
	}
	const FVector Target = Lanes[ToLane].Path.Points[0];
	TMap<int32, FVisit> Visits;
	TArray<FOpenNode> Open;
	Visits.Add(FromLane, FVisit{0.f, INDEX_NONE, false});
	Open.HeapPush(FOpenNode{0.f, FromLane});
	while (Open.Num() > 0)
	{
		FOpenNode Current{0.f, 0};
		Open.HeapPop(Current);
		FVisit& Visit = Visits.FindChecked(Current.Node);
		if (Visit.bClosed)
		{
			continue;
		}
		Visit.bClosed = true;
		const float Cost = Visit.Cost;
		if (Current.Node == ToLane)
		{
			for (int32 Lane = ToLane; Lane != INDEX_NONE; Lane = Visits.FindChecked(Lane).FromLink)
			{
				OutLanes.Add(Lane);
			}
			Algo::Reverse(OutLanes);
			return true;
		}
		for (const int32 Next : Lanes[Current.Node].Next)
		{
			const float NextCost = Cost + Lanes[Next].Path.Length * (Lanes[Next].Kind == EBCRoadKind::Dirt ? 1.3f : 1.f);
			FVisit& Other = Visits.FindOrAdd(Next, FVisit{TNumericLimits<float>::Max(), INDEX_NONE, false});
			if (!Other.bClosed && NextCost < Other.Cost)
			{
				Other.Cost = NextCost;
				Other.FromLink = Current.Node;
				Open.HeapPush(FOpenNode{NextCost + static_cast<float>(FVector::Dist2D(Lanes[Next].Path.Points.Last(), Target)), Next});
			}
		}
	}
	return false;
}

bool UBCLaneGraphSubsystem::SnapToGround(FVector& InOut) const
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCGround), false);
	FCollisionObjectQueryParams Objects(ECC_WorldStatic);
	// First from the height of a person: people stay under awnings now, and must not stand on them.
	if (GetWorld()->LineTraceSingleByObjectType(Hit, InOut + FVector(0.0, 0.0, 130.0), InOut - FVector(0.0, 0.0, 200.0), Objects, Params) && !Hit.bStartPenetrating)
	{
		InOut.Z = Hit.ImpactPoint.Z;
		return true;
	}
	if (GetWorld()->LineTraceSingleByObjectType(Hit, InOut + FVector(0.0, 0.0, 450.0), InOut - FVector(0.0, 0.0, 6000.0), Objects, Params))
	{
		InOut.Z = Hit.ImpactPoint.Z;
		return true;
	}
	return false;
}
