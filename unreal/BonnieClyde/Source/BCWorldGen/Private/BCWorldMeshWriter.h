#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"

class UStaticMesh;

/** Collects triangles and turns them into a Nanite static mesh asset. Faces are given by where they should look, never by winding. */
class FBCMeshWriter
{
public:
	/** Everything is stored relative to this point, which becomes the actor's position. */
	explicit FBCMeshWriter(const FVector& InPivot) : Pivot(InPivot) {}

	/** Color: what the road, rail and tunnel materials expect, see docs/unreal/worldgen.md. A zero normal is worked out from the faces. */
	int32 Vertex(const FVector& World, const FVector2D& UV, const FLinearColor& Color = FLinearColor::Black, const FVector& Normal = FVector::ZeroVector);
	void Triangle(int32 A, int32 B, int32 C, const FVector& Facing, FName Material);
	/** Corners in order round the edge. */
	void Quad(int32 A, int32 B, int32 C, int32 D, const FVector& Facing, FName Material);
	/** A flat face with corners of its own. */
	void Face(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Facing, FName Material, const FLinearColor& Color = FLinearColor::Black, float MetresPerTile = 1.f);
	/** A bevelled bar from A to B. Width runs sideways, Height along Up. */
	void Beam(const FVector& A, const FVector& B, float Width, float Height, FName Material, const FVector& Up = FVector::UpVector, const FLinearColor& Color = FLinearColor::Black);
	/** A square bar along a line of points, with its corners cut to fit: arches, kerbs. */
	void Sweep(const TArray<FVector>& Points, float Width, float Height, FName Material, const FLinearColor& Color = FLinearColor::Black);
	void Cylinder(const FVector& A, const FVector& B, float RadiusA, float RadiusB, int32 Sides, FName Material, const FLinearColor& Color = FLinearColor::Black, bool bCaps = true);
	/** Rows x Columns vertices, already added row by row, joined into a sheet. */
	void Sheet(int32 First, int32 Rows, int32 Columns, const FVector& Facing, FName Material);

	bool IsEmpty() const { return Triangles.Num() == 0; }
	int32 NumTriangles() const { return Triangles.Num(); }
	const FVector& GetPivot() const { return Pivot; }

	/**
	 * Creates or replaces /Game/Generated/World/Meshes/<Name>. Materials are looked up as /Game/Generated/World/Materials/MI_World_<slot>.
	 * FallbackError: cm the collision may differ from what is seen.
	 */
	UStaticMesh* Save(const FString& Name, bool bCollision, float FallbackError = 1.f) const;

private:
	struct FVertex
	{
		FVector3f Position;
		FVector3f Normal;
		FVector2f UV;
		FVector4f Color;
	};
	struct FTriangleData
	{
		int32 V[3];
		int32 Slot;
	};

	int32 SlotOf(FName Material);

	FVector Pivot;
	TArray<FVertex> Vertices;
	TArray<FTriangleData> Triangles;
	TArray<FName> Slots;
};

#endif
