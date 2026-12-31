#include "BCWorldMapSubsystem.h"

#include "Algo/Reverse.h"
#include "BCFoliageManager.h"
#include "BCWorldData.h"

namespace
{
	constexpr double LotCellSize = 6400.0;

	FIntPoint LotCell(double X, double Y)
	{
		return FIntPoint(FMath::FloorToInt32(X / LotCellSize), FMath::FloorToInt32(Y / LotCellSize));
	}
}

bool UBCWorldMapSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBCWorldMapSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Data = FBCWorldData::Get();

	for (int32 Index = 0; Index < Data->Lots.Num(); ++Index)
	{
		const FBCLot& Lot = Data->Lots[Index];
		LotIndex.Add(Lot.Id, Index);
		if (!Lot.Location.IsNone())
		{
			LotIndex.Add(Lot.Location, Index);
		}
		const double Reach = 0.5 * FMath::Sqrt(FMath::Square(Lot.Width) + FMath::Square(Lot.Depth));
		const FIntPoint Min = LotCell(Lot.Position.X - Reach, Lot.Position.Y - Reach);
		const FIntPoint Max = LotCell(Lot.Position.X + Reach, Lot.Position.Y + Reach);
		for (int32 CellX = Min.X; CellX <= Max.X; ++CellX)
		{
			for (int32 CellY = Min.Y; CellY <= Max.Y; ++CellY)
			{
				LotCells.FindOrAdd(FIntPoint(CellX, CellY)).Add(Index);
			}
		}
	}

	struct FClass { const TCHAR* Id; EBCGround Ground; float Hiding; };
	static const FClass Classes[] = {
		{ TEXT("bare"), EBCGround::Dirt, 0.f }, { TEXT("road"), EBCGround::Dirt, 0.f }, { TEXT("water"), EBCGround::Water, 0.f }, { TEXT("town"), EBCGround::Dirt, 0.f },
		{ TEXT("prairie"), EBCGround::Grass, 0.3f }, { TEXT("dust"), EBCGround::Sand, 0.f }, { TEXT("meadow"), EBCGround::Grass, 0.35f }, { TEXT("cotton"), EBCGround::Dirt, 0.45f },
		{ TEXT("corn"), EBCGround::Dirt, 0.95f }, { TEXT("wheat"), EBCGround::Dirt, 0.5f }, { TEXT("hay"), EBCGround::Grass, 0.1f }, { TEXT("oak_wood"), EBCGround::Grass, 0.45f },
		{ TEXT("pine_wood"), EBCGround::Grass, 0.4f }, { TEXT("swamp"), EBCGround::Mud, 0.6f }, { TEXT("riverbank"), EBCGround::Mud, 0.5f }, { TEXT("scrub"), EBCGround::Dirt, 0.15f },
		{ TEXT("dune"), EBCGround::Sand, 0.f }, { TEXT("rock"), EBCGround::Rock, 0.1f }, { TEXT("yard"), EBCGround::Grass, 0.05f }, { TEXT("ploughed"), EBCGround::Dirt, 0.f },
		{ TEXT("verge"), EBCGround::Grass, 0.3f }, { TEXT("blown_field"), EBCGround::Sand, 0.05f }, { TEXT("pasture"), EBCGround::Grass, 0.05f }, { TEXT("orchard"), EBCGround::Grass, 0.2f }, { TEXT("bed_shallow"), EBCGround::Water, 0.1f },
	};
	GroundOfClass.Init(EBCGround::Dirt, Data->Ground.Num());
	HidingOfClass.Init(0.f, Data->Ground.Num());
	for (const FClass& Entry : Classes)
	{
		const int32 Index = Data->CoverClass(FName(Entry.Id));
		if (Index != INDEX_NONE)
		{
			GroundOfClass[Index] = Entry.Ground;
			HidingOfClass[Index] = Entry.Hiding;
		}
	}
}

void UBCWorldMapSubsystem::Deinitialize()
{
	Data.Reset();
	Super::Deinitialize();
}

bool UBCWorldMapSubsystem::IsReady() const
{
	return Data.IsValid() && Data->IsValid();
}

float UBCWorldMapSubsystem::GetGroundHeight(double X, double Y) const
{
	return Data.IsValid() ? Data->HeightAt(X, Y) : 0.f;
}

FVector UBCWorldMapSubsystem::GetGroundNormal(double X, double Y) const
{
	return Data.IsValid() ? Data->NormalAt(X, Y) : FVector::UpVector;
}

EBCGround UBCWorldMapSubsystem::GetGround(double X, double Y) const
{
	if (!IsReady())
	{
		return EBCGround::Dirt;
	}
	FBCRoadPoint Road;
	if (Data->NearestRoad(FVector(X, Y, 0.0), 1200.f, Road))
	{
		const FBCRoadEdgeData& Edge = Data->Edges[Road.Edge];
		if (Road.Distance <= Edge.Half)
		{
			if (Edge.Surface == TEXT("asphalt")) { return EBCGround::Asphalt; }
			if (Edge.Surface == TEXT("brick")) { return EBCGround::Brick; }
			if (Edge.Surface == TEXT("concrete")) { return EBCGround::Concrete; }
			if (Edge.Surface == TEXT("gravel")) { return EBCGround::Gravel; }
			return EBCGround::Dirt;
		}
		if (Road.Distance <= Edge.Half + Edge.Walk)
		{
			return EBCGround::Concrete;
		}
	}
	const int32 Class = Data->CoverAt(X, Y) & (FBCWorldData::RowsEastWest - 1);
	return GroundOfClass.IsValidIndex(Class) ? GroundOfClass[Class] : EBCGround::Dirt;
}

float UBCWorldMapSubsystem::GetConcealment(double X, double Y) const
{
	if (!IsReady())
	{
		return 0.f;
	}
	const int32 Class = Data->CoverAt(X, Y) & (FBCWorldData::RowsEastWest - 1);
	float Result = HidingOfClass.IsValidIndex(Class) ? HidingOfClass[Class] : 0.f;
	if (const ABCFoliageManager* Manager = Foliage.Get())
	{
		Result = FMath::Max(Result, Manager->GetBushCover(FVector2D(X, Y)));
	}
	return Result;
}

bool UBCWorldMapSubsystem::GetWater(const FVector& Location, FBCWaterSample& Out) const
{
	return IsReady() && Data->WaterAt(Location.X, Location.Y, Out);
}

bool UBCWorldMapSubsystem::FindNearestRoad(const FVector& Location, float MaxDistance, FBCRoadPoint& Out) const
{
	return IsReady() && Data->NearestRoad(Location, MaxDistance, Out);
}

bool UBCWorldMapSubsystem::FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	Out.Reset();
	FBCRoadPoint Start;
	FBCRoadPoint End;
	if (!IsReady() || !Data->NearestRoad(From, 60000.f, Start) || !Data->NearestRoad(To, 60000.f, End))
	{
		return false;
	}

	// Distance along an edge of the point closest to a position on it.
	const auto Along = [this](const FBCRoadPoint& Point, int32& OutIndex)
	{
		const TArray<FVector>& Points = Data->Edges[Point.Edge].Points;
		double Best = TNumericLimits<double>::Max();
		double Distance = 0.0;
		double Result = 0.0;
		OutIndex = 0;
		for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
		{
			const double Gap = FMath::PointDistToSegmentSquared(Point.Position, Points[Index], Points[Index + 1]);
			if (Gap < Best)
			{
				Best = Gap;
				OutIndex = Index;
				Result = Distance + FVector::Dist(Points[Index], Point.Position);
			}
			Distance += FVector::Dist(Points[Index], Points[Index + 1]);
		}
		return Result;
	};
	int32 StartIndex = 0;
	int32 EndIndex = 0;
	const double StartAlong = Along(Start, StartIndex);
	const double EndAlong = Along(End, EndIndex);
	const auto Cost = [this](int32 Edge, double Length) { return Length / FMath::Max(8.f, Data->Edges[Edge].SpeedMph); };

	struct FOpen
	{
		double Total;
		int32 Node;
		bool operator<(const FOpen& Other) const { return Total < Other.Total; }
	};
	TArray<double> Best;
	TArray<int32> Via;
	Best.Init(TNumericLimits<double>::Max(), Data->Nodes.Num());
	Via.Init(INDEX_NONE, Data->Nodes.Num());
	TArray<FOpen> Open;
	// Never longer than the truth: no road is faster than 60.
	const auto Guess = [&](int32 Node) { return FVector::Dist2D(Data->Nodes[Node].Position, End.Position) / 60.0; };
	const auto Offer = [&](int32 Node, double Value, int32 Edge)
	{
		if (Value < Best[Node])
		{
			Best[Node] = Value;
			Via[Node] = Edge;
			Open.HeapPush(FOpen{ Value + Guess(Node), Node });
		}
	};
	const FBCRoadEdgeData& First = Data->Edges[Start.Edge];
	const FBCRoadEdgeData& Last = Data->Edges[End.Edge];
	double Finish = Start.Edge == End.Edge ? Cost(Start.Edge, FMath::Abs(StartAlong - EndAlong)) : TNumericLimits<double>::Max();
	int32 FinishNode = INDEX_NONE;
	Offer(First.A, Cost(Start.Edge, StartAlong), INDEX_NONE);
	Offer(First.B, Cost(Start.Edge, First.Length - StartAlong), INDEX_NONE);
	while (Open.Num() > 0)
	{
		FOpen Top;
		Open.HeapPop(Top);
		if (Top.Total >= Finish)
		{
			break;
		}
		const double Here = Best[Top.Node];
		if (Top.Total > Here + Guess(Top.Node) + 1.e-6)
		{
			continue;
		}
		if (Top.Node == Last.A || Top.Node == Last.B)
		{
			double Rest = TNumericLimits<double>::Max();
			if (Top.Node == Last.A) { Rest = FMath::Min(Rest, Cost(End.Edge, EndAlong)); }
			if (Top.Node == Last.B) { Rest = FMath::Min(Rest, Cost(End.Edge, Last.Length - EndAlong)); }
			if (Here + Rest < Finish)
			{
				Finish = Here + Rest;
				FinishNode = Top.Node;
			}
		}
		for (const int32 EdgeIndex : Data->Nodes[Top.Node].Edges)
		{
			const FBCRoadEdgeData& Edge = Data->Edges[EdgeIndex];
			Offer(Edge.A == Top.Node ? Edge.B : Edge.A, Here + Cost(EdgeIndex, Edge.Length), EdgeIndex);
		}
	}
	if (Finish == TNumericLimits<double>::Max())
	{
		return false;
	}

	Out.Add(Start.Position);
	if (FinishNode == INDEX_NONE)
	{
		const int32 Step = EndIndex > StartIndex ? 1 : -1;
		for (int32 Index = StartIndex; Index != EndIndex; Index += Step)
		{
			Out.Add(First.Points[Step > 0 ? Index + 1 : Index]);
		}
		Out.Add(End.Position);
		return true;
	}

	TArray<int32> Chain;
	int32 Node = FinishNode;
	while (Via[Node] != INDEX_NONE)
	{
		Chain.Add(Via[Node]);
		const FBCRoadEdgeData& Edge = Data->Edges[Via[Node]];
		Node = Edge.A == Node ? Edge.B : Edge.A;
	}
	Algo::Reverse(Chain);
	// From the start to the first node.
	if (Node == First.A && (First.A != First.B || StartAlong < First.Length * 0.5))
	{
		for (int32 Index = StartIndex; Index >= 0; --Index) { Out.Add(First.Points[Index]); }
	}
	else
	{
		for (int32 Index = StartIndex + 1; Index < First.Points.Num(); ++Index) { Out.Add(First.Points[Index]); }
	}
	for (const int32 EdgeIndex : Chain)
	{
		const FBCRoadEdgeData& Edge = Data->Edges[EdgeIndex];
		if (Edge.A == Node)
		{
			for (int32 Index = 1; Index < Edge.Points.Num(); ++Index) { Out.Add(Edge.Points[Index]); }
			Node = Edge.B;
		}
		else
		{
			for (int32 Index = Edge.Points.Num() - 2; Index >= 0; --Index) { Out.Add(Edge.Points[Index]); }
			Node = Edge.A;
		}
	}
	if (Node == Last.A)
	{
		for (int32 Index = 1; Index <= EndIndex; ++Index) { Out.Add(Last.Points[Index]); }
	}
	else
	{
		for (int32 Index = Last.Points.Num() - 2; Index > EndIndex; --Index) { Out.Add(Last.Points[Index]); }
	}
	Out.Add(End.Position);
	return true;
}

const TArray<FBCLot>& UBCWorldMapSubsystem::GetLots() const
{
	static const TArray<FBCLot> None;
	return Data.IsValid() ? Data->Lots : None;
}

const FBCLot* UBCWorldMapSubsystem::FindLot(FName IdOrLocation) const
{
	const int32* Index = LotIndex.Find(IdOrLocation);
	return Index && Data.IsValid() ? &Data->Lots[*Index] : nullptr;
}

const FBCLot* UBCWorldMapSubsystem::FindLotAt(const FVector& Location) const
{
	const TArray<int32>* Cell = Data.IsValid() ? LotCells.Find(LotCell(Location.X, Location.Y)) : nullptr;
	if (Cell)
	{
		for (const int32 Index : *Cell)
		{
			const FBCLot& Lot = Data->Lots[Index];
			const FVector Local = FRotator(0.0, Lot.Yaw, 0.0).UnrotateVector(Location - Lot.Position);
			if (FMath::Abs(Local.X) <= Lot.Depth * 0.5 && FMath::Abs(Local.Y) <= Lot.Width * 0.5)
			{
				return &Lot;
			}
		}
	}
	return nullptr;
}

const TArray<FBCTunnel>& UBCWorldMapSubsystem::GetTunnels() const
{
	static const TArray<FBCTunnel> None;
	return Data.IsValid() ? Data->TunnelInfos : None;
}

const FBCTunnel* UBCWorldMapSubsystem::FindTunnelAt(const FVector& Location) const
{
	// Cheap way out for nearly every question: nothing above the ground is in a tunnel.
	if (!Data.IsValid() || Location.Z > Data->HeightAt(Location.X, Location.Y) - 20.f)
	{
		return nullptr;
	}
	for (int32 Index = 0; Index < Data->Tunnels.Num(); ++Index)
	{
		const FBCTunnelData& Tunnel = Data->Tunnels[Index];
		const TArray<FVector>& Points = Tunnel.Info.Points;
		for (int32 Point = 0; Point + 1 < Points.Num(); ++Point)
		{
			const FVector Closest = FMath::ClosestPointOnSegment(Location, Points[Point], Points[Point + 1]);
			if (FVector::DistSquared2D(Closest, Location) < FMath::Square(Tunnel.Info.HalfWidth + 60.0) && Location.Z > Closest.Z - 80.0 && Location.Z < Closest.Z + Tunnel.Info.Height + 80.0)
			{
				return &Data->TunnelInfos[Index];
			}
		}
		for (const TPair<FVector, float>& Chamber : Tunnel.Chambers)
		{
			if (FVector::DistSquared2D(Chamber.Key, Location) < FMath::Square(Chamber.Value) && Location.Z > Chamber.Key.Z - 80.0 && Location.Z < Chamber.Key.Z + Tunnel.Info.Height + Chamber.Value)
			{
				return &Data->TunnelInfos[Index];
			}
		}
	}
	return nullptr;
}

bool UBCWorldMapSubsystem::IsInPlayfield(const FVector& Location) const
{
	return FMath::Abs(Location.X) <= FBCWorldData::PlayHalf && FMath::Abs(Location.Y) <= FBCWorldData::PlayHalf;
}

void UBCWorldMapSubsystem::SetFoliageManager(ABCFoliageManager* Manager)
{
	Foliage = Manager;
}

int32 UBCWorldMapSubsystem::GetPlantsWaiting() const
{
	const ABCFoliageManager* Manager = Foliage.Get();
	return Manager ? Manager->CountWaiting() : 0;
}

int32 UBCWorldMapSubsystem::FellPlants(const FVector& Origin, float Radius)
{
	ABCFoliageManager* Manager = Foliage.Get();
	return Manager ? Manager->FellInCircle(Origin, Radius, nullptr) : 0;
}

TArray<FBCFelledPlant> UBCWorldMapSubsystem::GetFelledPlants() const
{
	const ABCFoliageManager* Manager = Foliage.Get();
	return Manager ? Manager->GetFelled() : TArray<FBCFelledPlant>();
}

void UBCWorldMapSubsystem::SetFelledPlants(const TArray<FBCFelledPlant>& Plants)
{
	if (ABCFoliageManager* Manager = Foliage.Get())
	{
		Manager->RestoreFelled(Plants);
	}
}
