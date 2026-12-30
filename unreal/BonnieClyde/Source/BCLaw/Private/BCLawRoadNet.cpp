#include "BCLawRoadNet.h"

#include "Engine/World.h"
#include "Interfaces/BCWorldGenInterface.h"

const UBCWorldMapBase* FBCLawRoadNet::Map() const
{
	const UBCWorldMapBase* Found = UBCWorldMapBase::Get(World.Get());
	return Found && Found->IsReady() ? Found : nullptr;
}

FBCRoadHit FBCLawRoadNet::Nearest(const FVector& Location, float MaxDistance) const
{
	FBCRoadHit Hit;
	FBCRoadPoint Road;
	const UBCWorldMapBase* Data = Map();
	if (Data && Data->FindNearestRoad(Location, MaxDistance, Road))
	{
		Hit.bFound = true;
		Hit.bDirt = Road.Class == EBCRoadClass::Dirt || Road.Class == EBCRoadClass::Alley;
		Hit.Distance = Road.Distance;
		Hit.Point = Road.Position;
		Hit.Direction = Road.Direction.GetSafeNormal2D();
		Hit.Width = FMath::Max(300.f, Road.HalfWidth * 2.f);
	}
	return Hit;
}

bool FBCLawRoadNet::Ahead(const FVector& From, const FVector& Heading, float Distance, FBCRoadHit& Out) const
{
	FBCRoadHit Here = Nearest(From, 1600.f);
	FVector Going = Heading.GetSafeNormal2D();
	if (!Here.IsValid() || Going.IsNearlyZero())
	{
		return false;
	}
	// Walk along the road in steps of 12 m, always taking the piece that bends least.
	const float Step = 1200.f;
	for (float Done = 0.f; Done < Distance; Done += Step)
	{
		Going = Here.Direction * (FVector::DotProduct(Here.Direction, Going) >= 0.0 ? 1.0 : -1.0);
		const FBCRoadHit Next = Nearest(Here.Point + Going * Step, 900.f);
		if (!Next.IsValid() || FVector::DotProduct(Next.Point - Here.Point, Going) < Step * 0.3 || FMath::Abs(FVector::DotProduct(Next.Direction, Going)) < 0.3)
		{
			// End of the road, or a sharp corner: nobody can say which way they will turn.
			return false;
		}
		Here = Next;
	}
	if (FVector::DotProduct(Here.Direction, Going) < 0.0)
	{
		Here.Direction = -Here.Direction;
	}
	Out = Here;
	return true;
}

bool FBCLawRoadNet::FindPath(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	Out.Reset();
	TArray<FVector> Fine;
	const UBCWorldMapBase* Data = Map();
	if (!Data || !Data->FindRoute(From, To, Fine) || Fine.Num() < 2)
	{
		return false;
	}
	// Points come every 4 m. Keep the bends and one point every 40 m of straight.
	Out.Add(Fine[0]);
	for (int32 Index = 1; Index < Fine.Num() - 1; ++Index)
	{
		const FVector Before = (Fine[Index] - Out.Last()).GetSafeNormal2D();
		const FVector After = (Fine[Index + 1] - Fine[Index]).GetSafeNormal2D();
		if (FVector::DotProduct(Before, After) < 0.985 || FVector::DistSquared2D(Fine[Index], Out.Last()) > FMath::Square(4000.0))
		{
			Out.Add(Fine[Index]);
		}
	}
	Out.Add(Fine.Last());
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
