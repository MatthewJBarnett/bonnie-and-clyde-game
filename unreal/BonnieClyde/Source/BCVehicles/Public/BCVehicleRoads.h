#pragma once

#include "CoreMinimal.h"

class UBCDataSubsystem;

struct FBCRailStation
{
	FName Place;
	/** Centimetres along the line. */
	double Along = 0.0;
};

/** A railway line: a Catmull-Rom spline through the points of network.json, measured by length. Identical on every machine. */
struct BCVEHICLES_API FBCRailLine
{
	FName Id;
	FString Name;
	TArray<FVector> Points;
	TArray<double> Along;
	TArray<FBCRailStation> Stations;

	double Length() const { return Along.IsEmpty() ? 0.0 : Along.Last(); }
	FVector Location(double Distance) const;
	/** Nearest place on the line. */
	double Project(const FVector& Location, double& OutGap) const;
};

/** Roads and rails from Content/Data/World/network.json, or straight lines between places when the world has not been generated. */
class BCVEHICLES_API FBCVehicleRoads
{
public:
	void Load(UBCDataSubsystem* Data);

	bool FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const;
	const TArray<FBCRailLine>& GetRails() const { return Rails; }
	bool HasRoads() const { return Edges.Num() > 0; }

private:
	struct FEdge
	{
		int32 A = INDEX_NONE;
		int32 B = INDEX_NONE;
		float Length = 0.f;
		/** cm/s people drive here. */
		float Speed = 1300.f;
		TArray<FVector> Points;
		FBox Bounds = FBox(ForceInit);
	};
	struct FNode
	{
		FVector Location = FVector::ZeroVector;
		TArray<int32> Edges;
	};
	struct FSpot
	{
		int32 Edge = INDEX_NONE;
		int32 Segment = 0;
		FVector Location = FVector::ZeroVector;
		double DistanceSquared = 0.0;
	};

	bool LoadNetwork();
	void LoadLinks(UBCDataSubsystem& Data);
	void AddEdge(FEdge&& Edge);
	FSpot Nearest(const FVector& Location) const;
	static void Append(TArray<FVector>& Out, const FVector& Point);

	TArray<FNode> Nodes;
	TArray<FEdge> Edges;
	TArray<FBCRailLine> Rails;
};
