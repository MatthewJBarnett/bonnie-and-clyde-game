#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"
#include "BCWorldData.h"

class AActor;
class FBCMeshWriter;
class UStaticMesh;
class UWorld;

/** Shared by the build steps. */
namespace BCWorldBuild
{
	/** The level open in the editor, or null. */
	UWorld* GetWorld();
	FName TagOf(FName Step);
	int32 Clear(UWorld* World, FName Step);
	/** Tags, names and files the actor away. bSpatial: loaded only near players. */
	void Finish(AActor* Actor, FName Step, const FString& Label, bool bSpatial);
	AActor* PlaceMesh(UWorld* World, UStaticMesh* Mesh, const FVector& Location, FName Step, bool bSpatial, bool bCollision = true, bool bCastShadow = true);
	/** Saves the writer's mesh and places it at its pivot. False when there was nothing in it. */
	bool SaveAndPlace(UWorld* World, const FBCMeshWriter& Writer, const FString& Name, FName Step, bool bSpatial, bool bCollision, float FallbackError = 1.f);

	/** The part of the map that is being built. Without a region: everything. */
	bool HasRegion();
	const FBox2D& GetRegion();
	bool InRegion(const FVector& Location, double Margin = 0.0);

	/** 0 to 1, the same for the same numbers. */
	float Hash(int32 A, int32 B, int32 C);
	/** -1 to 1. Scale is the size of a feature in cm. */
	float Noise(double X, double Y, double Scale);
	/** 0 below Low, 1 above High. */
	float Step01(float Low, float High, float Value);
}

/** A smooth curve through the points of a road, railway or tunnel, by distance in cm. */
struct FBCCurve
{
	explicit FBCCurve(const TArray<FVector>& InPoints);
	void At(double Distance, FVector& OutPosition, FVector& OutDirection) const;
	/** Distance along the curve of the point nearest to Location, to about 10 cm. */
	double Project(const FVector& Location) const;

	TArray<FVector> Points;
	TArray<double> Distances;
	double Length = 0.0;
};

#endif
