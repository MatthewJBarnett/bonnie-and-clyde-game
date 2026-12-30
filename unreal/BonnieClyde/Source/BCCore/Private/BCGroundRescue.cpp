#include "BCGroundRescue.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Interfaces/BCWorldGenInterface.h"

bool BCGroundRescue::IsLost(const UWorld* World, const FVector& Location)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	const double Below = Map->GetGroundHeight(Location.X, Location.Y) - Location.Z;
	if (Below < 200.0 || Map->FindTunnelAt(Location))
	{
		return false;
	}
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCGroundRescue), true);
	FHitResult Hit;
	if (Below < 700.0)
	{
		// The floor of a cellar is close under the feet.
		return !World->LineTraceSingleByObjectType(Hit, Location + FVector(0.0, 0.0, 30.0), Location - FVector(0.0, 0.0, 450.0), Solid, Query);
	}
	// Deeper than any cellar, perhaps on the safety floor of a test map: a room has a ceiling.
	return !World->LineTraceSingleByObjectType(Hit, Location + FVector(0.0, 0.0, 30.0), Location + FVector(0.0, 0.0, 450.0), Solid, Query);
}

bool BCGroundRescue::FindRoad(const UWorld* World, const FVector& Location, FTransform& Out)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	const auto Stands = [World](FVector& Point)
	{
		FHitResult Hit;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCGroundRescue), true);
		if (!World->LineTraceSingleByObjectType(Hit, Point + FVector(0.0, 0.0, 250.0), Point - FVector(0.0, 0.0, 300.0), FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.7)
		{
			return false;
		}
		Point = Hit.ImpactPoint;
		return true;
	};
	FBCRoadPoint Road;
	if (Map->FindNearestRoad(Location, 100000.f, Road))
	{
		// The hole may be right there: then a little further along.
		const FVector Along = Road.Direction.GetSafeNormal2D();
		for (const double Step : { 0.0, 600.0, -600.0, 1500.0, -1500.0, 3000.0, -3000.0 })
		{
			FBCRoadPoint There;
			if (!Map->FindNearestRoad(Road.Position + Along * Step, 2000.f, There))
			{
				continue;
			}
			FVector Point = There.Position;
			if (Stands(Point))
			{
				Out = FTransform(FRotator(0.0, There.Direction.Rotation().Yaw, 0.0), Point);
				return true;
			}
		}
	}
	FVector Point(Location.X, Location.Y, Map->GetGroundHeight(Location.X, Location.Y));
	if (Stands(Point))
	{
		Out = FTransform(Point);
		return true;
	}
	return false;
}
