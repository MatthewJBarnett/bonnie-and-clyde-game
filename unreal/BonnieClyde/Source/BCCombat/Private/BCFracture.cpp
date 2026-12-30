#include "BCFracture.h"

#include "Math/RandomStream.h"

namespace
{
	/** Keeps the part of a convex body behind a plane. Tags[i] tells which neighbour made face i. Returns false when nothing is left. */
	bool BCClip(TArray<TArray<FVector>>& Faces, TArray<int32>& Tags, const FVector& Point, const FVector& Normal, int32 Tag)
	{
		constexpr double Tolerance = 0.001;
		TArray<TArray<FVector>> Kept;
		TArray<int32> KeptTags;
		TArray<FVector> Cap;
		bool bCut = false;
		for (int32 FaceIndex = 0; FaceIndex < Faces.Num(); ++FaceIndex)
		{
			const TArray<FVector>& Face = Faces[FaceIndex];
			TArray<FVector> Loop;
			for (int32 Index = 0; Index < Face.Num(); ++Index)
			{
				const FVector& A = Face[Index];
				const FVector& B = Face[(Index + 1) % Face.Num()];
				const double DA = FVector::DotProduct(A - Point, Normal);
				const double DB = FVector::DotProduct(B - Point, Normal);
				if (DA <= Tolerance)
				{
					Loop.Add(A);
				}
				else
				{
					bCut = true;
				}
				if ((DA > Tolerance) != (DB > Tolerance))
				{
					const FVector Cross = A + (B - A) * (DA / (DA - DB));
					if (Loop.Num() == 0 || !Loop.Last().Equals(Cross, 0.0005))
					{
						Loop.Add(Cross);
					}
					Cap.Add(Cross);
				}
			}
			if (Loop.Num() >= 3)
			{
				Kept.Add(MoveTemp(Loop));
				KeptTags.Add(Tags[FaceIndex]);
			}
		}
		if (!bCut)
		{
			return true;
		}
		if (Kept.Num() < 3)
		{
			return false;
		}
		// The new side: all crossing points, sorted around their middle.
		TArray<FVector> Unique;
		for (const FVector& P : Cap)
		{
			if (!Unique.ContainsByPredicate([&P](const FVector& Q) { return Q.Equals(P, 0.01); }))
			{
				Unique.Add(P);
			}
		}
		if (Unique.Num() >= 3)
		{
			FVector Middle = FVector::ZeroVector;
			for (const FVector& P : Unique)
			{
				Middle += P;
			}
			Middle /= Unique.Num();
			const FVector Side = (Unique[0] - Middle).GetSafeNormal();
			const FVector Other = FVector::CrossProduct(Normal, Side);
			Unique.Sort([&](const FVector& A, const FVector& B)
			{
				return FMath::Atan2(FVector::DotProduct(A - Middle, Other), FVector::DotProduct(A - Middle, Side)) < FMath::Atan2(FVector::DotProduct(B - Middle, Other), FVector::DotProduct(B - Middle, Side));
			});
			Kept.Add(MoveTemp(Unique));
			KeptTags.Add(Tag);
		}
		Faces = MoveTemp(Kept);
		Tags = MoveTemp(KeptTags);
		return true;
	}

	double BCArea(const TArray<FVector>& Loop)
	{
		FVector Sum = FVector::ZeroVector;
		for (int32 Index = 1; Index + 1 < Loop.Num(); ++Index)
		{
			Sum += FVector::CrossProduct(Loop[Index] - Loop[0], Loop[Index + 1] - Loop[0]);
		}
		return Sum.Size() * 0.5;
	}
}

int32 FBCFracture::ThinAxis(const FVector& HalfExtent)
{
	return HalfExtent.X <= HalfExtent.Y && HalfExtent.X <= HalfExtent.Z ? 0 : HalfExtent.Y <= HalfExtent.Z ? 1 : 2;
}

void FBCFracture::Cut(const FVector& HalfExtent, const FVector& Impact, int32 Seed, int32 Count, bool bRadial, float Grain, TArray<FBCShard>& Out)
{
	Out.Reset();
	FRandomStream Random(Seed);
	const int32 Thin = ThinAxis(HalfExtent);
	const int32 U = Thin == 0 ? 1 : 0;
	const int32 V = Thin == 2 ? 1 : 2;
	const bool bPlate = HalfExtent[Thin] < 0.3 * FMath::Min(HalfExtent[U], HalfExtent[V]);

	TArray<FVector> Seeds;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FVector P = FVector::ZeroVector;
		if (bRadial && bPlate)
		{
			// Rings that widen outwards, eight cracks each.
			const int32 Ring = Index / 8;
			const double Reach = FMath::Max(HalfExtent[U], HalfExtent[V]) * 1.6;
			const double Rings = FMath::Max(1, (Count + 7) / 8);
			const double Radius = Reach * FMath::Square((Ring + 0.45 + 0.4 * Random.GetFraction()) / Rings);
			const double Angle = ((Index % 8) + 0.35 * Random.GetFraction() + 0.5 * (Ring % 2)) * UE_DOUBLE_TWO_PI / 8.0;
			P[U] = Impact[U] + FMath::Cos(Angle) * Radius;
			P[V] = Impact[V] + FMath::Sin(Angle) * Radius;
			if (FMath::Abs(P[U]) > HalfExtent[U] || FMath::Abs(P[V]) > HalfExtent[V])
			{
				continue;
			}
		}
		else
		{
			P[U] = Random.FRandRange(-1.f, 1.f) * HalfExtent[U];
			P[V] = Random.FRandRange(-1.f, 1.f) * HalfExtent[V];
			P[Thin] = bPlate ? 0.0 : Random.FRandRange(-1.f, 1.f) * HalfExtent[Thin];
			// Every third piece is small and near the hole.
			if (Index % 3 == 0)
			{
				P[U] = FMath::Clamp(FMath::Lerp(Impact[U], P[U], 0.25), -HalfExtent[U], HalfExtent[U]);
				P[V] = FMath::Clamp(FMath::Lerp(Impact[V], P[V], 0.25), -HalfExtent[V], HalfExtent[V]);
			}
		}
		Seeds.Add(P);
	}

	// Distances across the grain count for more, which leaves long splinters along Z.
	const FVector Stretch(Grain, Grain, 1.0);
	const FVector E = HalfExtent;
	const TArray<TArray<FVector>> Box = {
		{ FVector(E.X, -E.Y, -E.Z), FVector(E.X, E.Y, -E.Z), FVector(E.X, E.Y, E.Z), FVector(E.X, -E.Y, E.Z) },
		{ FVector(-E.X, E.Y, -E.Z), FVector(-E.X, -E.Y, -E.Z), FVector(-E.X, -E.Y, E.Z), FVector(-E.X, E.Y, E.Z) },
		{ FVector(E.X, E.Y, -E.Z), FVector(-E.X, E.Y, -E.Z), FVector(-E.X, E.Y, E.Z), FVector(E.X, E.Y, E.Z) },
		{ FVector(-E.X, -E.Y, -E.Z), FVector(E.X, -E.Y, -E.Z), FVector(E.X, -E.Y, E.Z), FVector(-E.X, -E.Y, E.Z) },
		{ FVector(-E.X, -E.Y, E.Z), FVector(E.X, -E.Y, E.Z), FVector(E.X, E.Y, E.Z), FVector(-E.X, E.Y, E.Z) },
		{ FVector(-E.X, E.Y, -E.Z), FVector(E.X, E.Y, -E.Z), FVector(E.X, -E.Y, -E.Z), FVector(-E.X, -E.Y, -E.Z) }
	};

	TArray<int32> ShardOfSeed;
	ShardOfSeed.Init(INDEX_NONE, Seeds.Num());
	for (int32 A = 0; A < Seeds.Num(); ++A)
	{
		TArray<TArray<FVector>> Faces = Box;
		TArray<int32> Tags;
		Tags.Init(INDEX_NONE, Faces.Num());
		bool bAlive = true;
		for (int32 B = 0; B < Seeds.Num() && bAlive; ++B)
		{
			if (A == B)
			{
				continue;
			}
			const FVector Normal = ((Seeds[B] - Seeds[A]) * Stretch * Stretch).GetSafeNormal();
			if (Normal.IsNearlyZero())
			{
				// Two seeds in one place: the first keeps it.
				bAlive = A < B;
				continue;
			}
			bAlive = BCClip(Faces, Tags, (Seeds[A] + Seeds[B]) * 0.5, Normal, B);
		}
		if (!bAlive || Faces.Num() < 4)
		{
			continue;
		}
		FBCShard Shard;
		int32 Points = 0;
		for (int32 Index = 0; Index < Faces.Num(); ++Index)
		{
			for (const FVector& P : Faces[Index])
			{
				Shard.Center += P;
				++Points;
				if (FMath::Abs(P[U]) > HalfExtent[U] - 0.05 || P[V] > HalfExtent[V] - 0.05 || P[V] < -HalfExtent[V] + 0.05)
				{
					Shard.bHeld = true;
				}
			}
			if (Tags[Index] != INDEX_NONE && BCArea(Faces[Index]) > 0.5)
			{
				Shard.Neighbours.Add(Tags[Index]);
			}
		}
		Shard.Center /= FMath::Max(1, Points);
		Shard.Faces = MoveTemp(Faces);
		ShardOfSeed[A] = Out.Add(MoveTemp(Shard));
	}
	for (FBCShard& Shard : Out)
	{
		TArray<int32> Real;
		for (const int32 SeedIndex : Shard.Neighbours)
		{
			if (ShardOfSeed[SeedIndex] != INDEX_NONE)
			{
				Real.Add(ShardOfSeed[SeedIndex]);
			}
		}
		Shard.Neighbours = MoveTemp(Real);
	}
}
