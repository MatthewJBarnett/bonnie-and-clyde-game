#pragma once

#include "CoreMinimal.h"

/** One convex piece of a broken thing, in the space of the unbroken one. */
struct FBCShard
{
	/** Flat faces, each a loop seen from outside. */
	TArray<TArray<FVector>> Faces;
	TArray<int32> Neighbours;
	FVector Center = FVector::ZeroVector;
	/** Touches the frame that holds the whole. */
	bool bHeld = false;
};

/** Splits a box into pieces around the point that was hit. The same numbers give the same pieces on every machine, so only the numbers are sent. */
struct FBCFracture
{
	/** Seeds are spread evenly; with bRadial they gather around the impact as cracks in glass do. Grain above 1 makes splinters along Z. */
	static void Cut(const FVector& HalfExtent, const FVector& Impact, int32 Seed, int32 Count, bool bRadial, float Grain, TArray<FBCShard>& Out);

	/** Index of the thinnest side. */
	static int32 ThinAxis(const FVector& HalfExtent);
};
