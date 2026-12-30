#include "BCLawRoadNet.h"

#include "BCDataSubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace
{
	constexpr float RoadJoinDistance = 1200.f;

	FVector RoadFlat(const FVector& Vector)
	{
		return FVector(Vector.X, Vector.Y, 0.0);
	}
}

void FBCLawRoadNet::Reset()
{
	Nodes.Reset();
	Edges.Reset();
	Raw.Reset();
}

void FBCLawRoadNet::BuildFromData(UBCDataSubsystem& Data)
{
	Reset();
	const TArray<TSharedPtr<FJsonValue>>& World = Data.GetBucket(TEXT("world"));
	const TSharedPtr<FJsonObject> Root = World.Num() > 0 && World[0].IsValid() ? World[0]->AsObject() : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Links = nullptr;
	if (!Root.IsValid() || !Root->TryGetArrayField(TEXT("roads"), Links) || !Links)
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& Link : *Links)
	{
		const TArray<TSharedPtr<FJsonValue>>* Parts = nullptr;
		if (!Link.IsValid() || !Link->TryGetArray(Parts) || !Parts || Parts->Num() < 3)
		{
			continue;
		}
		const FBCLocation* From = Data.FindLocation(FName(*(*Parts)[0]->AsString()));
		const FBCLocation* To = Data.FindLocation(FName(*(*Parts)[1]->AsString()));
		const FString Kind = (*Parts)[2]->AsString();
		if (From && To)
		{
			AddRoad({ From->Position, To->Position }, Kind == TEXT("highway") ? 900.f : Kind == TEXT("dirt") ? 500.f : 700.f, Kind == TEXT("dirt"));
		}
	}
	Finish();
}

void FBCLawRoadNet::AddRoad(const TArray<FVector>& Points, float Width, bool bDirt)
{
	if (Points.Num() >= 2)
	{
		FRawRoad& Road = Raw.AddDefaulted_GetRef();
		Road.Points = Points;
		Road.Width = Width;
		Road.bDirt = bDirt;
	}
}

int32 FBCLawRoadNet::NodeAt(const FVector& Location)
{
	for (int32 Index = 0; Index < Nodes.Num(); ++Index)
	{
		if (FVector::DistSquared2D(Nodes[Index].Location, Location) < FMath::Square(RoadJoinDistance))
		{
			return Index;
		}
	}
	FNode Node;
	Node.Location = Location;
	return Nodes.Add(Node);
}

void FBCLawRoadNet::Link(const TArray<FVector>& Points, float Width, bool bDirt)
{
	if (Points.Num() < 2)
	{
		return;
	}
	FBCRoadEdge Edge;
	Edge.Points = Points;
	Edge.Width = Width;
	Edge.bDirt = bDirt;
	Edge.Along.Add(0.f);
	Edge.Bounds += FVector2D(Points[0].X, Points[0].Y);
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		Edge.Length += static_cast<float>(FVector::Dist2D(Points[Index - 1], Points[Index]));
		Edge.Along.Add(Edge.Length);
		Edge.Bounds += FVector2D(Points[Index].X, Points[Index].Y);
	}
	if (Edge.Length < 100.f)
	{
		return;
	}
	Edge.A = NodeAt(Points[0]);
	Edge.B = NodeAt(Points.Last());
	if (Edge.A == Edge.B && Edge.Length < RoadJoinDistance * 3.f)
	{
		return;
	}
	const int32 Index = Edges.Add(MoveTemp(Edge));
	Nodes[Edges[Index].A].Edges.Add(Index);
	Nodes[Edges[Index].B].Edges.AddUnique(Index);
}

void FBCLawRoadNet::Finish()
{
	Nodes.Reset();
	Edges.Reset();
	TArray<FVector> Ends;
	for (const FRawRoad& Road : Raw)
	{
		Ends.Add(Road.Points[0]);
		Ends.Add(Road.Points.Last());
	}
	for (const FRawRoad& Road : Raw)
	{
		TArray<FVector> Part = { Road.Points[0] };
		for (int32 Index = 1; Index < Road.Points.Num(); ++Index)
		{
			const FVector From = Road.Points[Index - 1];
			const FVector To = Road.Points[Index];
			// Junctions: ends of other roads that touch the inside of this one.
			TArray<FVector> Cuts;
			for (const FVector& End : Ends)
			{
				const FVector Near = FMath::ClosestPointOnSegment(RoadFlat(End), RoadFlat(From), RoadFlat(To));
				if (FVector::DistSquared2D(Near, End) < FMath::Square(600.f) && FVector::DistSquared2D(End, Road.Points[0]) > FMath::Square(RoadJoinDistance) && FVector::DistSquared2D(End, Road.Points.Last()) > FMath::Square(RoadJoinDistance))
				{
					Cuts.Add(FVector(Near.X, Near.Y, End.Z));
				}
			}
			Cuts.Sort([&From](const FVector& Left, const FVector& Right) { return FVector::DistSquared2D(Left, From) < FVector::DistSquared2D(Right, From); });
			for (const FVector& Cut : Cuts)
			{
				if (FVector::DistSquared2D(Part[0], Cut) > FMath::Square(RoadJoinDistance))
				{
					Part.Add(Cut);
					Link(Part, Road.Width, Road.bDirt);
					Part = { Cut };
				}
			}
			Part.Add(To);
		}
		Link(Part, Road.Width, Road.bDirt);
	}
}

FBCRoadHit FBCLawRoadNet::Nearest(const FVector& Location, float MaxDistance) const
{
	FBCRoadHit Best;
	double BestSquared = FMath::Square(static_cast<double>(MaxDistance));
	const FVector2D Where(Location.X, Location.Y);
	for (int32 EdgeIndex = 0; EdgeIndex < Edges.Num(); ++EdgeIndex)
	{
		const FBCRoadEdge& Edge = Edges[EdgeIndex];
		if (Edge.Bounds.ComputeSquaredDistanceToPoint(Where) > BestSquared)
		{
			continue;
		}
		for (int32 Index = 1; Index < Edge.Points.Num(); ++Index)
		{
			const FVector From = Edge.Points[Index - 1];
			const FVector To = Edge.Points[Index];
			const FVector Near = FMath::ClosestPointOnSegment(RoadFlat(Location), RoadFlat(From), RoadFlat(To));
			const double Squared = FVector::DistSquared2D(Near, Location);
			if (Squared < BestSquared)
			{
				const float Span = Edge.Along[Index] - Edge.Along[Index - 1];
				const float Part = static_cast<float>(FVector::Dist2D(From, Near));
				BestSquared = Squared;
				Best.Edge = EdgeIndex;
				Best.Along = Edge.Along[Index - 1] + Part;
				Best.Point = FMath::Lerp(From, To, Span > 1.f ? Part / Span : 0.f);
				Best.Direction = (To - From).GetSafeNormal2D();
				Best.Width = Edge.Width;
				Best.Distance = static_cast<float>(FMath::Sqrt(Squared));
			}
		}
	}
	return Best;
}

FBCRoadHit FBCLawRoadNet::PointOn(int32 EdgeIndex, float Along) const
{
	FBCRoadHit Hit;
	if (!Edges.IsValidIndex(EdgeIndex))
	{
		return Hit;
	}
	const FBCRoadEdge& Edge = Edges[EdgeIndex];
	Along = FMath::Clamp(Along, 0.f, Edge.Length);
	int32 Index = 1;
	while (Index < Edge.Points.Num() - 1 && Edge.Along[Index] < Along)
	{
		++Index;
	}
	const float Span = FMath::Max(1.f, Edge.Along[Index] - Edge.Along[Index - 1]);
	Hit.Edge = EdgeIndex;
	Hit.Along = Along;
	Hit.Point = FMath::Lerp(Edge.Points[Index - 1], Edge.Points[Index], (Along - Edge.Along[Index - 1]) / Span);
	Hit.Direction = (Edge.Points[Index] - Edge.Points[Index - 1]).GetSafeNormal2D();
	Hit.Width = Edge.Width;
	return Hit;
}

bool FBCLawRoadNet::Ahead(const FVector& From, const FVector& Heading, float Distance, FBCRoadHit& Out) const
{
	const FBCRoadHit Start = Nearest(From, 1600.f);
	if (!Start.IsValid())
	{
		return false;
	}
	int32 EdgeIndex = Start.Edge;
	bool bForward = FVector::DotProduct(Start.Direction, Heading) >= 0.0;
	float Along = Start.Along;
	float Left = Distance;
	for (int32 Step = 0; Step < 14; ++Step)
	{
		const FBCRoadEdge& Edge = Edges[EdgeIndex];
		const float Room = bForward ? Edge.Length - Along : Along;
		if (Room >= Left)
		{
			Out = PointOn(EdgeIndex, Along + (bForward ? Left : -Left));
			if (!bForward)
			{
				Out.Direction = -Out.Direction;
			}
			return true;
		}
		Left -= Room;
		const int32 NodeIndex = bForward ? Edge.B : Edge.A;
		const FVector Leaving = PointOn(EdgeIndex, bForward ? Edge.Length : 0.f).Direction * (bForward ? 1.0 : -1.0);
		int32 Next = INDEX_NONE;
		bool bNextForward = true;
		double BestDot = 0.15;
		for (const int32 Candidate : Nodes[NodeIndex].Edges)
		{
			if (Candidate == EdgeIndex)
			{
				continue;
			}
			const bool bStarts = Edges[Candidate].A == NodeIndex;
			const FVector Going = PointOn(Candidate, bStarts ? 0.f : Edges[Candidate].Length).Direction * (bStarts ? 1.0 : -1.0);
			const double Dot = FVector::DotProduct(Going, Leaving);
			if (Dot > BestDot)
			{
				BestDot = Dot;
				Next = Candidate;
				bNextForward = bStarts;
			}
		}
		if (Next == INDEX_NONE)
		{
			return false;
		}
		EdgeIndex = Next;
		bForward = bNextForward;
		Along = bForward ? 0.f : Edges[EdgeIndex].Length;
	}
	return false;
}

bool FBCLawRoadNet::FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	Out.Reset();
	const FBCRoadHit Start = Nearest(From);
	const FBCRoadHit End = Nearest(To);
	if (!Start.IsValid() || !End.IsValid())
	{
		return false;
	}
	const auto AddSpan = [this, &Out](int32 EdgeIndex, float A, float B)
	{
		const FBCRoadEdge& Edge = Edges[EdgeIndex];
		Out.Add(PointOn(EdgeIndex, A).Point);
		if (A <= B)
		{
			for (int32 Index = 0; Index < Edge.Points.Num(); ++Index)
			{
				if (Edge.Along[Index] > A && Edge.Along[Index] < B)
				{
					Out.Add(Edge.Points[Index]);
				}
			}
		}
		else
		{
			for (int32 Index = Edge.Points.Num() - 1; Index >= 0; --Index)
			{
				if (Edge.Along[Index] < A && Edge.Along[Index] > B)
				{
					Out.Add(Edge.Points[Index]);
				}
			}
		}
		Out.Add(PointOn(EdgeIndex, B).Point);
	};
	if (Start.Edge == End.Edge)
	{
		AddSpan(Start.Edge, Start.Along, End.Along);
		Out.Add(To);
		return true;
	}

	// Dijkstra over at most a few hundred nodes.
	TArray<float> Cost;
	TArray<int32> Via;
	TArray<bool> Done;
	Cost.Init(TNumericLimits<float>::Max(), Nodes.Num());
	Via.Init(INDEX_NONE, Nodes.Num());
	Done.Init(false, Nodes.Num());
	const FBCRoadEdge& First = Edges[Start.Edge];
	const FBCRoadEdge& Last = Edges[End.Edge];
	Cost[First.A] = Start.Along;
	Cost[First.B] = FMath::Min(Cost[First.B], First.Length - Start.Along);
	for (;;)
	{
		int32 Current = INDEX_NONE;
		for (int32 Index = 0; Index < Nodes.Num(); ++Index)
		{
			if (!Done[Index] && Cost[Index] < TNumericLimits<float>::Max() && (Current == INDEX_NONE || Cost[Index] < Cost[Current]))
			{
				Current = Index;
			}
		}
		if (Current == INDEX_NONE)
		{
			break;
		}
		Done[Current] = true;
		for (const int32 EdgeIndex : Nodes[Current].Edges)
		{
			const FBCRoadEdge& Edge = Edges[EdgeIndex];
			const int32 Other = Edge.A == Current ? Edge.B : Edge.A;
			const float Next = Cost[Current] + Edge.Length * (Edge.bDirt ? 1.4f : 1.f);
			if (Next < Cost[Other])
			{
				Cost[Other] = Next;
				Via[Other] = EdgeIndex;
			}
		}
	}
	const float ByA = Cost[Last.A] < TNumericLimits<float>::Max() ? Cost[Last.A] + End.Along : TNumericLimits<float>::Max();
	const float ByB = Cost[Last.B] < TNumericLimits<float>::Max() ? Cost[Last.B] + Last.Length - End.Along : TNumericLimits<float>::Max();
	if (FMath::Min(ByA, ByB) >= TNumericLimits<float>::Max())
	{
		return false;
	}
	const bool bByA = ByA <= ByB;
	int32 Node = bByA ? Last.A : Last.B;
	TArray<TPair<int32, bool>> Chain;
	while (Via[Node] != INDEX_NONE && Chain.Num() < Nodes.Num())
	{
		const FBCRoadEdge& Edge = Edges[Via[Node]];
		const bool bForward = Edge.B == Node;
		Chain.Add(TPair<int32, bool>(Via[Node], bForward));
		Node = bForward ? Edge.A : Edge.B;
	}
	AddSpan(Start.Edge, Start.Along, Node == First.A ? 0.f : First.Length);
	for (int32 Index = Chain.Num() - 1; Index >= 0; --Index)
	{
		const float Length = Edges[Chain[Index].Key].Length;
		AddSpan(Chain[Index].Key, Chain[Index].Value ? 0.f : Length, Chain[Index].Value ? Length : 0.f);
	}
	AddSpan(End.Edge, bByA ? 0.f : Last.Length, End.Along);
	Out.Add(To);
	return true;
}

bool FBCLawRoadNet::RandomNear(const FVector& Around, float Distance, const FVector* Prefer, FBCRoadHit& Out) const
{
	double Angle = FMath::FRandRange(-UE_DOUBLE_PI, UE_DOUBLE_PI);
	if (Prefer && !Prefer->IsNearlyZero())
	{
		Angle = FMath::Atan2(Prefer->Y, Prefer->X) + FMath::FRandRange(-0.6, 0.6);
	}
	const FVector Guess = Around + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Distance;
	Out = Nearest(Guess, Distance);
	if (!Out.IsValid())
	{
		return false;
	}
	const double Real = FVector::Dist2D(Out.Point, Around);
	return Real > Distance * 0.6 && Real < Distance * 1.8;
}
