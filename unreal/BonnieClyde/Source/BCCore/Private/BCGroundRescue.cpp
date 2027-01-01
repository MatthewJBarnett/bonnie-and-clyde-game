#include "BCGroundRescue.h"

#include "BCLog.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionStreamingSource.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

namespace
{
	TAutoConsoleVariable<int32> CVarGroundWait(TEXT("bc.Ground.Wait"), 1,
		TEXT("People and cars wait until the pieces of the map are there, and a car slows down before a road that is not there yet. 0: as before."));

	/** Room for a car, a little above the ground. */
	bool HasRoomForCar(const UWorld* World, const FTransform& Place)
	{
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCGroundRescueRoom), false);
		return !World->OverlapAnyTestByObjectType(Place.GetLocation() + FVector(0.0, 0.0, 120.0), Place.GetRotation(), FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeBox(FVector(260.0, 100.0, 70.0)), Query);
	}
}

void FBCGoodGround::Note(const FTransform& Here, double Time)
{
	if (!bKnown)
	{
		Place = Here;
		bKnown = true;
	}
	else if (Time - NewestAt < 1.0)
	{
		return;
	}
	else
	{
		Place = Newest;
	}
	Newest = Here;
	NewestAt = Time;
	Slowest = 0.f;
}

static bool BCIsLoaded(const UWorld* World, const FVector& Location, bool bAround)
{
	if (!World || CVarGroundWait.GetValueOnGameThread() == 0 || !World->GetWorldPartition())
	{
		return true;
	}
	const UWorldPartitionSubsystem* Partition = World->GetSubsystem<UWorldPartitionSubsystem>();
	if (!Partition)
	{
		return true;
	}
	FWorldPartitionStreamingQuerySource Query;
	Query.Location = Location;
	Query.Radius = 50.f;
	Query.bUseGridLoadingRange = bAround;
	Query.bDataLayersOnly = false;
	Query.bSpatialQuery = true;
	return Partition->IsStreamingCompleted(EWorldPartitionRuntimeCellState::Activated, { Query }, false);
}

bool BCGroundRescue::IsLoaded(const UWorld* World, const FVector& Location)
{
	return BCIsLoaded(World, Location, false);
}

bool BCGroundRescue::IsLoadedAround(const UWorld* World, const FVector& Location)
{
	return BCIsLoaded(World, Location, true);
}

bool BCGroundRescue::IsSolid(const UWorld* World, const FVector& Location, double Above, double Below, const AActor* Without, FVector* OutFloor)
{
	// By channel and against the simple shapes: only what really stops a body. A search by kind of object also finds things that nothing can stand on.
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCGroundSolid), false, Without);
	FHitResult Hit;
	if (!World || !World->LineTraceSingleByChannel(Hit, Location + FVector(0.0, 0.0, Above), Location - FVector(0.0, 0.0, Below), ECC_WorldStatic, Query))
	{
		return false;
	}
	if (OutFloor)
	{
		*OutFloor = Hit.ImpactPoint;
	}
	return true;
}

bool BCGroundRescue::FindGap(const UWorld* World, const FVector& Location, const FVector& Direction, const AActor* Without, bool bOnlyHoles, FVector& OutGap)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	FBCRoadPoint Road;
	if (CVarGroundWait.GetValueOnGameThread() == 0 || !Map || !Map->IsReady() || !Map->FindNearestRoad(Location, 1500.f, Road) || FMath::Abs(Road.Position.Z - Location.Z) > 400.0)
	{
		return false;
	}
	const FVector Along = Direction.GetSafeNormal2D();
	for (const double Metres : { 8.0, 25.0, 50.0, 100.0, 150.0, 200.0 })
	{
		if (!Map->FindNearestRoad(Location + Along * Metres * 100.0, 2000.f, Road))
		{
			continue;
		}
		// No bridge there. Or only the land, a hand below the road: then the road counts as missing when its piece is known to be on its way.
		FVector Floor;
		const bool bFloor = IsSolid(World, Road.Position, 300.0, 300.0, Without, &Floor);
		// A hole in a piece that is there never fills: a driver of the computer, who waits however long, must not wait for that.
		if (bFloor ? !bOnlyHoles && Floor.Z < Road.Position.Z - 12.0 && !IsLoaded(World, Road.Position) : !bOnlyHoles || !IsLoaded(World, Road.Position))
		{
			OutGap = Road.Position;
			return true;
		}
	}
	return false;
}

bool BCGroundRescue::FindPlace(const UWorld* World, const FVector& From, FBCGoodGround& Good, double Reach, bool bCar, FTransform& Out, const TCHAR*& OutWhere)
{
	const double Time = World->GetTimeSeconds();
	FVector Floor;
	// Not twice to the same place: the hole may be right there.
	if (Good.bKnown && Time - Good.LastRescue > 20.0 && FVector::DistSquared2D(Good.Place.GetLocation(), From) < FMath::Square(Reach) && !IsLost(World, Good.Place.GetLocation())
		&& IsLoaded(World, Good.Place.GetLocation()) && IsSolid(World, Good.Place.GetLocation(), 60.0, 250.0, nullptr, &Floor))
	{
		Out = FTransform(FRotator(0.0, Good.Place.Rotator().Yaw, 0.0), Floor);
		if (!bCar || HasRoomForCar(World, Out))
		{
			Good.LastRescue = Time;
			OutWhere = TEXT("where they stood last");
			return true;
		}
	}
	if (FindRoad(World, From, Out))
	{
		Good.LastRescue = Time;
		OutWhere = TEXT("on the road");
		return true;
	}
	return false;
}

void BCGroundRescue::Report(const UWorld* World, const FString& Who, const FVector& From, const FVector& To, const TCHAR* Where, const FBCGoodGround& Good)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	const bool bMap = Map && Map->IsReady();
	const FVector Land(From.X, From.Y, bMap ? Map->GetGroundHeight(From.X, From.Y) : From.Z);
	const TCHAR* Why = !IsLoaded(World, From) ? TEXT("the piece of the map is not there yet") : !bMap ? TEXT("no map data")
		: IsSolid(World, Land, 300.0, 300.0, nullptr) ? TEXT("the ground is there and solid, so it went through or started below it") : TEXT("the piece is there but has a hole");
	UE_LOG(LogBC, Warning, TEXT("Fell through the ground: %s at %s, put back %s at %s. Why: %s. Good ground %.1f s before at %s, longest frame since %.0f ms."), *Who, *From.ToCompactString(), Where, *To.ToCompactString(), Why,
		Good.bKnown ? World->GetTimeSeconds() - Good.NewestAt : -1.0, *Good.Newest.GetLocation().ToCompactString(), Good.Slowest * 1000.f);
}

bool BCGroundRescue::FindLandAbove(const UWorld* World, const FVector& Feet, const AActor* Without, FVector& OutFloor)
{
	const UBCWorldMapBase* Map = World ? UBCWorldMapBase::Get(World) : nullptr;
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	const double Land = Map->GetGroundHeight(Feet.X, Feet.Y);
	if (Feet.Z > Land - 70.0 || Map->FindTunnelAt(Feet))
	{
		return false;
	}
	// Only what is built or grown: a car that fell along is no floor, and the roof of the car above is no ground.
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCGroundRescue), true, Without);
	const FVector Top(Feet.X, Feet.Y, Land + 120.0);
	FHitResult Hit;
	if (World->LineTraceSingleByObjectType(Hit, Feet + FVector(0.0, 0.0, 30.0), Feet - FVector(0.0, 0.0, 450.0), Solid, Query)
		|| !World->LineTraceSingleByObjectType(Hit, Top, Top - FVector(0.0, 0.0, 240.0), Solid, Query) || Hit.bStartPenetrating)
	{
		return false;
	}
	OutFloor = Hit.ImpactPoint;
	return true;
}

bool BCGroundRescue::IsLost(const UWorld* World, const FVector& Location, double Deep)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	const double Below = Map->GetGroundHeight(Location.X, Location.Y) - Location.Z;
	if (Below < Deep || Map->FindTunnelAt(Location))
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

bool BCGroundRescue::HasFooting(const UWorld* World, FVector& InOut, double Half, const AActor* Without)
{
	if (!IsLoaded(World, InOut))
	{
		return true;
	}
	FVector Floor;
	if (IsSolid(World, InOut, 60.0, 400.0, Without, &Floor) && !IsLost(World, Floor + FVector(0.0, 0.0, Half)))
	{
		return true;
	}
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	FBCWaterSample Water;
	if (Map->GetWater(InOut, Water))
	{
		return true;
	}
	const FVector Land(InOut.X, InOut.Y, Map->GetGroundHeight(InOut.X, InOut.Y));
	if (IsSolid(World, Land, 250.0, 300.0, Without, &Floor))
	{
		InOut = Floor + FVector(0.0, 0.0, Half + 5.0);
		return true;
	}
	return false;
}

bool BCGroundRescue::FindRoad(const UWorld* World, const FVector& Location, FTransform& Out)
{
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	if (!Map || !Map->IsReady())
	{
		return false;
	}
	const auto Stands = [World, Map](FVector& Point)
	{
		FHitResult Hit;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCGroundRescue), true);
		if (!World->LineTraceSingleByObjectType(Hit, Point + FVector(0.0, 0.0, 250.0), Point - FVector(0.0, 0.0, 300.0), FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.7)
		{
			return false;
		}
		const FVector Floor = Hit.ImpactPoint;
		// Through the same hole again, or into the river. A bridge over the water is dry.
		FBCWaterSample Water;
		if (Floor.Z < Map->GetGroundHeight(Floor.X, Floor.Y) - 100.0 || (Map->GetWater(Floor, Water) && Water.SurfaceZ - Floor.Z > 40.0))
		{
			return false;
		}
		Point = Floor;
		return true;
	};
	// Better a tight place than none.
	bool bTight = false;
	FBCRoadPoint Road;
	if (Map->FindNearestRoad(Location, 100000.f, Road))
	{
		// The hole may be right there: then a little further along.
		const FVector Along = Road.Direction.GetSafeNormal2D();
		for (const double Step : { 0.0, 600.0, -600.0, 1500.0, -1500.0, 3000.0, -3000.0, 4500.0, -4500.0 })
		{
			FBCRoadPoint There;
			if (!Map->FindNearestRoad(Road.Position + Along * Step, 2000.f, There))
			{
				continue;
			}
			FVector Point = There.Position;
			if (Stands(Point))
			{
				const FTransform Place(FRotator(0.0, There.Direction.Rotation().Yaw, 0.0), Point);
				if (HasRoomForCar(World, Place))
				{
					Out = Place;
					return true;
				}
				Out = bTight ? Out : Place;
				bTight = true;
			}
		}
	}
	if (bTight)
	{
		return true;
	}
	FVector Point(Location.X, Location.Y, Map->GetGroundHeight(Location.X, Location.Y));
	if (Stands(Point))
	{
		Out = FTransform(Point);
		return true;
	}
	return false;
}
