#include "BCAudioSubsystem.h"

#include "BCDataSubsystem.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/ReverbEffect.h"

/** What kind of room the ears are in: from the building plans when there are any, otherwise from one ray a frame. */
void UBCAudioSubsystem::UpdateSpace(float DeltaTime)
{
	static const FVector Ways[] = { FVector(1.0, 0.0, 0.05), FVector(0.7071, 0.7071, 0.05), FVector(0.0, 1.0, 0.05), FVector(-0.7071, 0.7071, 0.05), FVector(-1.0, 0.0, 0.05), FVector(-0.7071, -0.7071, 0.05), FVector(0.0, -1.0, 0.05), FVector(0.7071, -0.7071, 0.05),
		FVector(0.0, 0.0, 1.0), FVector(0.5, 0.0, 0.866) };
	static_assert(UE_ARRAY_COUNT(Ways) == UE_ARRAY_COUNT(Rays), "One result per ray");

	const UWorld* World = GetWorld();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCAudioSpace), false);
	if (Person.IsValid())
	{
		Query.AddIgnoredActor(Person.Get());
	}
	if (Vehicle.IsValid())
	{
		Query.AddIgnoredActor(Vehicle.Get());
	}
	FHitResult Hit;
	Rays[NextRay] = World->LineTraceSingleByObjectType(Hit, Ears.Location, Ears.Location + Ways[NextRay] * 6000.0, FCollisionObjectQueryParams(ECC_WorldStatic), Query) ? static_cast<float>(Hit.Distance) : 6000.f;
	NextRay = (NextRay + 1) % static_cast<int32>(UE_ARRAY_COUNT(Rays));

	// Gliding, so that a doorway is not a switch
	const bool bRoom = Space.Name == TEXT("room") || Space.Name == TEXT("hall") || Space.Name == TEXT("cave");
	Space.Inside = FMath::FInterpConstantTo(Space.Inside, bRoom ? 1.f : 0.f, DeltaTime, 2.5f);

	SpaceIn -= DeltaTime;
	if (SpaceIn > 0.f)
	{
		return;
	}
	SpaceIn = 0.2f;

	int32 Near = 0;
	float Mean = 0.f;
	for (int32 At = 0; At < 8; ++At)
	{
		Near += Rays[At] < 2500.f ? 1 : 0;
		Mean += Rays[At] / 8.f;
	}
	const float Roof = FMath::Min(Rays[8], Rays[9]);

	// Places
	if (const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this))
	{
		if (const FBCLocation* Nearest = Data->FindNearestLocation(Ears.Location))
		{
			Space.Region = Nearest->Region;
		}
		Space.Town = NAME_None;
		if (const FBCLocation* Town = Data->FindNearestLocation(Ears.Location, TEXT("town")))
		{
			if (FVector::Dist2D(Town->Position, Ears.Location) < Town->Radius)
			{
				Space.Town = Town->Id;
			}
		}
	}

	bool bInBuilding = false;
	bool bHall = Mean > 800.f || Roof > 550.f;
	Space.Use = NAME_None;
	Space.Building = NAME_None;
	if (const UBCBuildingService* Buildings = UBCBuildingService::Get(this))
	{
		FName Room;
		if (const FBCBuildingInfo* Info = Buildings->GetBuildingAt(Ears.Location, &Room))
		{
			bInBuilding = true;
			Space.Use = Info->Use;
			Space.Building = Info->Location.IsNone() ? Info->Id : Info->Location;
			for (const FBCBuildingRoom& Plan : Info->Rooms)
			{
				if (Plan.Id == Room)
				{
					const FVector Size = Plan.Bounds.GetSize();
					bHall = Size.X * Size.Y > 1000.0 * 1000.0 || Size.Z > 480.0;
					break;
				}
			}
		}
	}

	bool bTunnel = false;
	Space.bUnderwater = false;
	float Trees = 0.f;
	if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this))
	{
		if (Map->IsReady())
		{
			bTunnel = Map->FindTunnelAt(Ears.Location) != nullptr;
			FBCWaterSample Pool;
			Space.bUnderwater = !bTunnel && Map->GetWater(Ears.Location, Pool) && Ears.Location.Z < Pool.SurfaceZ - 5.0 && Ears.Location.Z > Pool.SurfaceZ - Pool.Depth - 200.0;
			Trees = Map->GetConcealment(Ears.Location.X, Ears.Location.Y);
		}
	}

	FName Now;
	float Level = 1.f;
	const bool bWalls = Roof < 900.f && Rays[8] < 1200.f && Near >= 6;
	if (bTunnel)
	{
		Now = TEXT("cave");
	}
	else if (Vehicle.IsValid())
	{
		Now = TEXT("car");
		Level = 0.7f;
	}
	else if (bInBuilding || bWalls)
	{
		Now = bHall ? TEXT("hall") : TEXT("room");
		Level = bHall ? 0.75f : 0.9f;
	}
	else if (Near >= 3 && (Near >= 4 || !Space.Town.IsNone()))
	{
		Now = TEXT("street");
		Level = Space.Town.IsNone() ? 0.5f : 0.85f;
	}
	else if (Trees > 0.4f && Space.Town.IsNone())
	{
		Now = TEXT("woods");
		Level = 0.6f;
	}
	else if (Space.Region == TEXT("missouri") || Space.Region == TEXT("arkansas"))
	{
		Now = TEXT("hills");
		Level = 0.6f;
	}
	else
	{
		Now = TEXT("open");
		Level = 0.5f;
	}

	// Twice the same answer before anything changes
	WantedFor = Now == WantedSpace ? WantedFor + 1 : 0;
	WantedSpace = Now;
	if (WantedFor < 1 || Now == Space.Name)
	{
		return;
	}
	Space.Name = Now;
	if (const TObjectPtr<UReverbEffect>* Effect = Bank->Spaces.Find(Now))
	{
		if (*Effect)
		{
			UGameplayStatics::ActivateReverbEffect(this, *Effect, TEXT("BCSpace"), 1.f, Level, 0.4f);
		}
	}
}
