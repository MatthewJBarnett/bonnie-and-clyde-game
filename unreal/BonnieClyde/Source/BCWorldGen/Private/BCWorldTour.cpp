#include "BCWorldTour.h"

#include "BCBuildingPart.h"
#include "BCWorldData.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/Package.h"

namespace
{
	/** Longest wait for the ground, and how long one stays to see what else arrives. */
	constexpr double TourPatience = 40.0;
	constexpr double TourStay = 6.0;
}

bool UBCWorldTour::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game;
}

bool UBCWorldTour::ShouldCreateSubsystem(UObject* Outer) const
{
	return FParse::Param(FCommandLine::Get(), TEXT("BCWorldTour")) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UBCWorldTour::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCWorldTour, STATGROUP_Tickables);
}

void UBCWorldTour::Plan()
{
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	TMap<FName, int32> PerTown;
	for (const FBCLot& Lot : Data->Lots)
	{
		// Two named places in every town are enough to see that it is there.
		if (Lot.Location.IsNone() || PerTown.FindOrAdd(Lot.Town) >= 2)
		{
			continue;
		}
		++PerTown.FindOrAdd(Lot.Town);
		const FVector At = Lot.Front + FRotator(0.0, Lot.Yaw, 0.0).Vector() * 250.0;
		FStop& Stop = Stops.AddDefaulted_GetRef();
		Stop.Name = Lot.Location.ToString();
		Stop.Place = FVector(At.X, At.Y, Data->HeightAt(At.X, At.Y));
		Stop.bHouses = true;
	}
	for (const FBCBridgeData& Bridge : Data->Bridges)
	{
		if (Bridge.Rail.IsNone() && Bridge.Points.Num() > 0)
		{
			FStop& Stop = Stops.AddDefaulted_GetRef();
			Stop.Name = Bridge.Id.ToString();
			Stop.Place = Bridge.Points[Bridge.Points.Num() / 2];
			Stop.bBridge = true;
		}
	}
	for (const FBCRiverData& River : Data->Rivers)
	{
		if (!River.bDry && River.Points.Num() > 0)
		{
			const FVector& Middle = River.Points[River.Points.Num() / 3];
			FStop& Stop = Stops.AddDefaulted_GetRef();
			Stop.Name = TEXT("river ") + River.Id.ToString();
			Stop.Place = FVector(Middle.X, Middle.Y, Data->HeightAt(Middle.X, Middle.Y));
			Stop.bWater = true;
		}
	}
}

void UBCWorldTour::Arrive(const FStop& Stop)
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	APawn* Pawn = Controller ? ToRawPtr(Controller->GetPawn()) : nullptr;
	if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
	{
		Person->TeleportCharacter(Stop.Place + FVector(0.0, 0.0, 150.0), Pawn->GetActorRotation());
	}
	Since = FPlatformTime::Seconds();
	GroundAfter = -1.0;
	HousesAfter = -1.0;
	LongestFrame = 0.0;
}

int32 UBCWorldTour::PartsNear(const FVector& Place) const
{
	int32 Parts = 0;
	for (TActorIterator<ABCBuildingPart> It(GetWorld()); It; ++It)
	{
		Parts += FVector::Dist2D(It->GetActorLocation(), Place) < 12000.0 ? 1 : 0;
	}
	return Parts;
}

void UBCWorldTour::Judge(const FStop& Stop)
{
	const int32 Parts = PartsNear(Stop.Place);
	FString Deep;
	bool bGood = GroundAfter >= 0.0;
	if (Stop.bWater)
	{
		FBCWaterSample Water;
		const bool bWet = FBCWorldData::Get()->WaterAt(Stop.Place.X, Stop.Place.Y, Water);
		Deep = bWet ? FString::Printf(TEXT(", water %.1f m deep"), (Water.SurfaceZ - Stop.Place.Z) / 100.0) : FString(TEXT(", no water"));
		bGood &= bWet && Water.SurfaceZ > Stop.Place.Z;
	}
	if (Stop.bHouses)
	{
		// The ground of a far town may stand before its houses do.
		Deep = HousesAfter >= 0.0 ? FString::Printf(TEXT(", houses after %.1f s"), HousesAfter) : FString(TEXT(", NO HOUSES"));
		bGood &= HousesAfter >= 0.0;
	}
	Wrong += bGood ? 0 : 1;
	Slowest = FMath::Max(Slowest, GroundAfter);
	UE_LOG(LogBCWorldGen, Display, TEXT("TOUR %s %s: %s, %d parts of buildings within 120 m, longest frame %.0f ms%s"), bGood ? TEXT("yes") : TEXT("NO"), *Stop.Name,
		GroundAfter >= 0.0 ? *FString::Printf(TEXT("ground after %.1f s"), GroundAfter) : TEXT("no ground"), Parts, LongestFrame * 1000.0, *Deep);
}

void UBCWorldTour::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || !World->GetOutermost()->GetName().StartsWith(TEXT("/Game/Generated/World/")))
	{
		return;
	}
	const APlayerController* Controller = World->GetFirstPlayerController();
	if (!Controller || !Controller->GetPawn())
	{
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (Current == INDEX_NONE)
	{
		if (Stops.IsEmpty())
		{
			Plan();
			Since = Now;
		}
		// The start of the game itself is not measured.
		if (Now - Since < 15.0)
		{
			return;
		}
		if (Stops.IsEmpty())
		{
			UE_LOG(LogBCWorldGen, Error, TEXT("TOUR NO: the map data is not here"));
			FPlatformMisc::RequestExit(false);
			return;
		}
		Current = 0;
		Arrive(Stops[Current]);
		return;
	}
	if (!Stops.IsValidIndex(Current))
	{
		return;
	}
	const FStop& Stop = Stops[Current];
	LongestFrame = FMath::Max(LongestFrame, static_cast<double>(DeltaTime));
	if (GroundAfter < 0.0)
	{
		TArray<FHitResult> Hits;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(BCWorldTour), false, Controller->GetPawn());
		World->LineTraceMultiByObjectType(Hits, Stop.Place + FVector(0.0, 0.0, 200.0), Stop.Place - FVector(0.0, 0.0, 200.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
		for (const FHitResult& Hit : Hits)
		{
			if (FMath::Abs(Hit.ImpactPoint.Z - Stop.Place.Z) < (Stop.bBridge ? 60.0 : 80.0))
			{
				GroundAfter = Now - Since;
				break;
			}
		}
	}
	if (Stop.bHouses && HousesAfter < 0.0 && PartsNear(Stop.Place) > 0)
	{
		HousesAfter = Now - Since;
	}
	const bool bArrived = GroundAfter >= 0.0 && (!Stop.bHouses || HousesAfter >= 0.0);
	const bool bThrough = bArrived ? Now - Since > FMath::Max(GroundAfter, HousesAfter) + TourStay : Now - Since > TourPatience;
	if (!bThrough)
	{
		return;
	}
	Judge(Stop);
	if (++Current < Stops.Num())
	{
		Arrive(Stops[Current]);
		return;
	}
	UE_LOG(LogBCWorldGen, Display, TEXT("TOUR end: %d of %d places wrong, slowest ground %.1f s"), Wrong, Stops.Num(), Slowest);
	FPlatformMisc::RequestExit(false);
}
