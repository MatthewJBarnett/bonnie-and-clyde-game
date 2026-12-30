#pragma once

#include "CoreMinimal.h"

class UBCWorldMapBase;
class UWorld;

struct FBCRoadHit
{
	bool bFound = false;
	bool bDirt = false;
	float Distance = 0.f;
	/** Middle of the road, on its surface. */
	FVector Point = FVector::ZeroVector;
	/** Flat, along the road. */
	FVector Direction = FVector::ForwardVector;
	float Width = 700.f;

	bool IsValid() const { return bFound; }
};

/** The questions the law asks about roads, answered by the world map of BCWorldGen. */
class FBCLawRoadNet
{
public:
	explicit FBCLawRoadNet(UWorld* InWorld) : World(InWorld) {}

	FBCRoadHit Nearest(const FVector& Location, float MaxDistance = 100000.f) const;
	/** Follows the road this heading leads down, straight on at junctions. Direction points the way of travel. */
	bool Ahead(const FVector& From, const FVector& Heading, float Distance, FBCRoadHit& Out) const;
	/** Points along the shortest way, ending at To, thinned to what a driver needs. */
	bool FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out) const;
	/** A road point roughly Distance away, preferably in the given direction. */
	bool RandomNear(const FVector& Around, float Distance, const FVector* Prefer, FBCRoadHit& Out) const;

private:
	const UBCWorldMapBase* Map() const;
	TWeakObjectPtr<UWorld> World;
};
