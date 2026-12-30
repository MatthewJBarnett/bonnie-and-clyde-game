#pragma once

#include "CoreMinimal.h"

class UBCDataSubsystem;
class UWorld;

struct FBCRoadEdge
{
	int32 A = 0;
	int32 B = 0;
	TArray<FVector> Points;
	TArray<float> Along;
	float Length = 0.f;
	float Width = 700.f;
	bool bDirt = false;
	FBox2D Bounds = FBox2D(ForceInit);
};

struct FBCRoadHit
{
	int32 Edge = INDEX_NONE;
	float Along = 0.f;
	float Distance = 0.f;
	FVector Point = FVector::ZeroVector;
	/** Flat, from A towards B. */
	FVector Direction = FVector::ForwardVector;
	float Width = 700.f;

	bool IsValid() const { return Edge != INDEX_NONE; }
};

/** The roads as the law uses them: where to come from, where to wait, how to get there. Centimetres; heights come from the ground. */
class FBCLawRoadNet
{
public:
	/** Straight lines between linked places, until the world generator registers real roads. */
	void BuildFromData(UBCDataSubsystem& Data);
	void Reset();
	void AddRoad(const TArray<FVector>& Points, float Width, bool bDirt);
	/** Splits roads where the end of one meets the middle of another, then links them. */
	void Finish();
	bool IsEmpty() const { return Edges.IsEmpty(); }

	FBCRoadHit Nearest(const FVector& Location, float MaxDistance = 1.0e9f) const;
	FBCRoadHit PointOn(int32 Edge, float Along) const;
	/** Follows the road this heading leads down, straight on at junctions. */
	bool Ahead(const FVector& From, const FVector& Heading, float Distance, FBCRoadHit& Out) const;
	/** Points along the shortest way, ending at To. */
	bool FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out) const;
	/** A road point roughly Distance away, preferably in the given direction. */
	bool RandomNear(const FVector& Around, float Distance, const FVector* Prefer, FBCRoadHit& Out) const;

private:
	struct FNode
	{
		FVector Location = FVector::ZeroVector;
		TArray<int32> Edges;
	};

	int32 NodeAt(const FVector& Location);
	void Link(const TArray<FVector>& Points, float Width, bool bDirt);

	TArray<FNode> Nodes;
	TArray<FBCRoadEdge> Edges;

	struct FRawRoad
	{
		TArray<FVector> Points;
		float Width = 700.f;
		bool bDirt = false;
	};
	TArray<FRawRoad> Raw;
};
