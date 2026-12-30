#include "BCVehicleRoads.h"

#include "Algo/BinarySearch.h"
#include "BCDataSubsystem.h"
#include "BCVehicleTypes.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	bool ReadPoints(const FJsonObject& Object, TArray<FVector>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Object.TryGetArrayField(TEXT("pts"), List))
		{
			return false;
		}
		Out.Reserve(List->Num());
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TArray<TSharedPtr<FJsonValue>>* Point = nullptr;
			if (Value.IsValid() && Value->TryGetArray(Point) && Point->Num() >= 2)
			{
				Out.Add(FVector((*Point)[0]->AsNumber(), (*Point)[1]->AsNumber(), Point->Num() > 2 ? (*Point)[2]->AsNumber() : 0.0));
			}
		}
		return Out.Num() >= 2;
	}

	FString ReadId(const FJsonObject& Object, const TCHAR* Field)
	{
		FString Text;
		double Number = 0.0;
		if (!Object.TryGetStringField(Field, Text) && Object.TryGetNumberField(Field, Number))
		{
			Text = FString::FromInt(FMath::RoundToInt32(Number));
		}
		return Text;
	}
}

FVector FBCRailLine::Location(double Distance) const
{
	if (Points.Num() < 2)
	{
		return Points.IsEmpty() ? FVector::ZeroVector : Points[0];
	}
	const double S = FMath::Clamp(Distance, 0.0, Length());
	const int32 Upper = FMath::Clamp(Algo::UpperBound(Along, S), 1, Points.Num() - 1);
	const int32 I = Upper - 1;
	const double Span = FMath::Max(0.01, Along[Upper] - Along[I]);
	const double T = (S - Along[I]) / Span;
	const FVector& P1 = Points[I];
	const FVector& P2 = Points[Upper];
	const FVector P0 = I > 0 ? Points[I - 1] : P1 * 2.0 - P2;
	const FVector P3 = Upper + 1 < Points.Num() ? Points[Upper + 1] : P2 * 2.0 - P1;
	return FMath::CubicInterp(P1, (P2 - P0) * 0.5, P2, (P3 - P1) * 0.5, T);
}

double FBCRailLine::Project(const FVector& Location, double& OutGap) const
{
	double Best = TNumericLimits<double>::Max();
	double Result = 0.0;
	for (int32 i = 1; i < Points.Num(); ++i)
	{
		const FVector Near = FMath::ClosestPointOnSegment(Location, Points[i - 1], Points[i]);
		const double Gap = FVector::DistSquared(Near, Location);
		if (Gap < Best)
		{
			Best = Gap;
			Result = Along[i - 1] + FVector::Dist(Points[i - 1], Near);
		}
	}
	OutGap = FMath::Sqrt(Best);
	return Result;
}

void FBCVehicleRoads::Load(UBCDataSubsystem* Data)
{
	Nodes.Reset();
	Edges.Reset();
	Rails.Reset();
	if (!LoadNetwork() && Data)
	{
		LoadLinks(*Data);
	}
	UE_LOG(LogBCVehicles, Log, TEXT("Roads: %d nodes, %d edges, %d railway lines"), Nodes.Num(), Edges.Num(), Rails.Num());
}

void FBCVehicleRoads::AddEdge(FEdge&& Edge)
{
	Edge.Length = 0.f;
	Edge.Bounds = FBox(ForceInit);
	for (int32 i = 0; i < Edge.Points.Num(); ++i)
	{
		Edge.Bounds += Edge.Points[i];
		Edge.Length += i > 0 ? static_cast<float>(FVector::Dist(Edge.Points[i - 1], Edge.Points[i])) : 0.f;
	}
	const int32 Index = Edges.Num();
	Nodes[Edge.A].Edges.Add(Index);
	Nodes[Edge.B].Edges.Add(Index);
	Edges.Add(MoveTemp(Edge));
}

bool FBCVehicleRoads::LoadNetwork()
{
	FString Text;
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/World/network.json");
	if (!FFileHelper::LoadFileToString(Text, *Path, FFileHelper::EHashOptions::None, FILEREAD_Silent))
	{
		UE_LOG(LogBCVehicles, Warning, TEXT("No %s: vehicles use straight lines between places, and there are no trains"), *Path);
		return false;
	}
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		UE_LOG(LogBCVehicles, Error, TEXT("Bad JSON in %s"), *Path);
		return false;
	}

	TMap<FString, int32> Ids;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Root->TryGetArrayField(TEXT("nodes"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			const TArray<TSharedPtr<FJsonValue>>* Position = nullptr;
			if (Object.IsValid() && Object->TryGetArrayField(TEXT("pos"), Position) && Position->Num() >= 2)
			{
				Ids.Add(ReadId(*Object, TEXT("id")), Nodes.Num());
				FNode Node;
				Node.Location = FVector((*Position)[0]->AsNumber(), (*Position)[1]->AsNumber(), Position->Num() > 2 ? (*Position)[2]->AsNumber() : 0.0);
				Nodes.Add(Node);
			}
		}
	}
	if (Root->TryGetArrayField(TEXT("edges"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			FEdge Edge;
			if (!Object.IsValid() || !ReadPoints(*Object, Edge.Points))
			{
				continue;
			}
			const int32* A = Ids.Find(ReadId(*Object, TEXT("a")));
			const int32* B = Ids.Find(ReadId(*Object, TEXT("b")));
			if (!A || !B)
			{
				continue;
			}
			Edge.A = *A;
			Edge.B = *B;
			FString Kind;
			Object->TryGetStringField(TEXT("kind"), Kind);
			Edge.Speed = Kind == TEXT("highway") ? 2000.f : Kind == TEXT("road") ? 1500.f : Kind == TEXT("street") ? 1000.f : Kind == TEXT("alley") ? 450.f : 1000.f;
			AddEdge(MoveTemp(Edge));
		}
	}
	if (Root->TryGetArrayField(TEXT("rail"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject> Object = Value->AsObject();
			FBCRailLine Line;
			if (!Object.IsValid() || !ReadPoints(*Object, Line.Points))
			{
				continue;
			}
			Line.Id = FName(*ReadId(*Object, TEXT("id")));
			Object->TryGetStringField(TEXT("name"), Line.Name);
			double Total = 0.0;
			for (int32 i = 0; i < Line.Points.Num(); ++i)
			{
				Total += i > 0 ? FVector::Dist(Line.Points[i - 1], Line.Points[i]) : 0.0;
				Line.Along.Add(Total);
			}
			const TArray<TSharedPtr<FJsonValue>>* Stops = nullptr;
			if (Object->TryGetArrayField(TEXT("stations"), Stops))
			{
				for (const TSharedPtr<FJsonValue>& Stop : *Stops)
				{
					const TSharedPtr<FJsonObject> Entry = Stop->AsObject();
					FBCRailStation Station;
					if (Entry.IsValid() && Entry->TryGetNumberField(TEXT("s"), Station.Along))
					{
						Station.Place = FName(*ReadId(*Entry, TEXT("place")));
						Line.Stations.Add(Station);
					}
				}
				Line.Stations.Sort([](const FBCRailStation& L, const FBCRailStation& R) { return L.Along < R.Along; });
			}
			Rails.Add(MoveTemp(Line));
		}
	}
	return Edges.Num() > 0;
}

void FBCVehicleRoads::LoadLinks(UBCDataSubsystem& Data)
{
	const TArray<TSharedPtr<FJsonValue>>& World = Data.GetBucket(TEXT("world"));
	const TSharedPtr<FJsonObject> Root = World.Num() > 0 ? World[0]->AsObject() : nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Links = nullptr;
	if (!Root.IsValid() || !Root->TryGetArrayField(TEXT("roads"), Links))
	{
		return;
	}
	TMap<FName, int32> Ids;
	auto NodeFor = [&](const FString& Id)
	{
		const FName Name(*Id);
		if (const int32* Found = Ids.Find(Name))
		{
			return *Found;
		}
		const FBCLocation* Place = Data.FindLocation(Name);
		if (!Place)
		{
			return static_cast<int32>(INDEX_NONE);
		}
		FNode Node;
		Node.Location = Place->Position;
		const int32 Index = Nodes.Add(Node);
		Ids.Add(Name, Index);
		return Index;
	};
	for (const TSharedPtr<FJsonValue>& Value : *Links)
	{
		const TArray<TSharedPtr<FJsonValue>>* Link = nullptr;
		if (!Value->TryGetArray(Link) || Link->Num() < 2)
		{
			continue;
		}
		FEdge Edge;
		Edge.A = NodeFor((*Link)[0]->AsString());
		Edge.B = NodeFor((*Link)[1]->AsString());
		if (Edge.A == INDEX_NONE || Edge.B == INDEX_NONE)
		{
			continue;
		}
		Edge.Points = { Nodes[Edge.A].Location, Nodes[Edge.B].Location };
		AddEdge(MoveTemp(Edge));
	}
}

FBCVehicleRoads::FSpot FBCVehicleRoads::Nearest(const FVector& Location) const
{
	FSpot Best;
	Best.DistanceSquared = TNumericLimits<double>::Max();
	for (int32 e = 0; e < Edges.Num(); ++e)
	{
		if (Edges[e].Bounds.ComputeSquaredDistanceToPoint(Location) > Best.DistanceSquared)
		{
			continue;
		}
		const TArray<FVector>& Points = Edges[e].Points;
		for (int32 i = 1; i < Points.Num(); ++i)
		{
			const FVector Near = FMath::ClosestPointOnSegment(Location, Points[i - 1], Points[i]);
			const double Distance = FVector::DistSquared(Near, Location);
			if (Distance < Best.DistanceSquared)
			{
				Best.Edge = e;
				Best.Segment = i;
				Best.Location = Near;
				Best.DistanceSquared = Distance;
			}
		}
	}
	return Best;
}

void FBCVehicleRoads::Append(TArray<FVector>& Out, const FVector& Point)
{
	if (Out.IsEmpty() || FVector::DistSquared(Out.Last(), Point) > 10000.0)
	{
		Out.Add(Point);
	}
}

bool FBCVehicleRoads::FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	Out.Reset();
	const FSpot Start = Nearest(From);
	const FSpot End = Nearest(To);
	if (Start.Edge == INDEX_NONE || End.Edge == INDEX_NONE)
	{
		return false;
	}
	Append(Out, Start.Location);

	if (Start.Edge == End.Edge)
	{
		const TArray<FVector>& Points = Edges[Start.Edge].Points;
		if (Start.Segment <= End.Segment)
		{
			for (int32 i = Start.Segment; i < End.Segment; ++i)
			{
				Append(Out, Points[i]);
			}
		}
		else
		{
			for (int32 i = Start.Segment - 1; i >= End.Segment; --i)
			{
				Append(Out, Points[i]);
			}
		}
		Append(Out, End.Location);
		return true;
	}

	// Length of the piece of an edge between a spot and one of its ends.
	auto PieceLength = [this](const FSpot& Spot, bool bToB)
	{
		const TArray<FVector>& Points = Edges[Spot.Edge].Points;
		double Length = FVector::Dist(Spot.Location, bToB ? Points[Spot.Segment] : Points[Spot.Segment - 1]);
		if (bToB)
		{
			for (int32 i = Spot.Segment + 1; i < Points.Num(); ++i)
			{
				Length += FVector::Dist(Points[i - 1], Points[i]);
			}
		}
		else
		{
			for (int32 i = Spot.Segment - 1; i > 0; --i)
			{
				Length += FVector::Dist(Points[i - 1], Points[i]);
			}
		}
		return Length;
	};

	// Dijkstra by driving time. The whole map is a few hundred nodes.
	TArray<double> Cost;
	TArray<int32> CameBy;
	TArray<bool> Done;
	Cost.Init(TNumericLimits<double>::Max(), Nodes.Num());
	CameBy.Init(INDEX_NONE, Nodes.Num());
	Done.Init(false, Nodes.Num());
	const FEdge& First = Edges[Start.Edge];
	const FEdge& Last = Edges[End.Edge];
	Cost[First.A] = PieceLength(Start, false) / First.Speed;
	Cost[First.B] = FMath::Min(Cost[First.B], PieceLength(Start, true) / First.Speed);
	const double EndA = PieceLength(End, false) / Last.Speed;
	const double EndB = PieceLength(End, true) / Last.Speed;
	while (true)
	{
		int32 Current = INDEX_NONE;
		for (int32 i = 0; i < Nodes.Num(); ++i)
		{
			if (!Done[i] && Cost[i] < TNumericLimits<double>::Max() && (Current == INDEX_NONE || Cost[i] < Cost[Current]))
			{
				Current = i;
			}
		}
		if (Current == INDEX_NONE || (Done[Last.A] && Done[Last.B]))
		{
			break;
		}
		Done[Current] = true;
		for (const int32 e : Nodes[Current].Edges)
		{
			const FEdge& Edge = Edges[e];
			const int32 Other = Edge.A == Current ? Edge.B : Edge.A;
			const double Next = Cost[Current] + Edge.Length / Edge.Speed;
			if (!Done[Other] && Next < Cost[Other])
			{
				Cost[Other] = Next;
				CameBy[Other] = e;
			}
		}
	}

	const bool bByA = Cost[Last.A] < TNumericLimits<double>::Max() && (Cost[Last.B] == TNumericLimits<double>::Max() || Cost[Last.A] + EndA <= Cost[Last.B] + EndB);
	int32 Node = bByA ? Last.A : Last.B;
	if (Cost[Node] == TNumericLimits<double>::Max())
	{
		return false;
	}
	const int32 Exit = Node;
	TArray<TPair<int32, int32>> Steps;
	int32 Guard = Nodes.Num();
	while (CameBy[Node] != INDEX_NONE && Guard-- > 0)
	{
		const int32 e = CameBy[Node];
		const int32 Before = Edges[e].A == Node ? Edges[e].B : Edges[e].A;
		Steps.Emplace(e, Before);
		Node = Before;
	}

	// From the start to its first node, over the edges, and into the last edge.
	const TArray<FVector>& FirstPoints = First.Points;
	if (Node == First.B)
	{
		for (int32 i = Start.Segment; i < FirstPoints.Num(); ++i)
		{
			Append(Out, FirstPoints[i]);
		}
	}
	else
	{
		for (int32 i = Start.Segment - 1; i >= 0; --i)
		{
			Append(Out, FirstPoints[i]);
		}
	}
	for (int32 s = Steps.Num() - 1; s >= 0; --s)
	{
		const FEdge& Edge = Edges[Steps[s].Key];
		const bool bForward = Edge.A == Steps[s].Value;
		for (int32 i = 0; i < Edge.Points.Num(); ++i)
		{
			Append(Out, Edge.Points[bForward ? i : Edge.Points.Num() - 1 - i]);
		}
	}
	const TArray<FVector>& LastPoints = Last.Points;
	if (Exit == Last.A)
	{
		for (int32 i = 0; i < End.Segment; ++i)
		{
			Append(Out, LastPoints[i]);
		}
	}
	else
	{
		for (int32 i = LastPoints.Num() - 1; i >= End.Segment; --i)
		{
			Append(Out, LastPoints[i]);
		}
	}
	Append(Out, End.Location);
	return Out.Num() >= 2;
}
