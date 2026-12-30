#include "BCWorldBuilder.h"

#if WITH_EDITOR

#include "BCWorldBuild.h"
#include "Components/SplineComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UnrealType.h"
#include "WaterBodyActor.h"
#include "WaterBodyComponent.h"
#include "WaterBodyLakeActor.h"
#include "WaterBodyRiverActor.h"
#include "WaterBodyRiverComponent.h"
#include "WaterSplineComponent.h"
#include "WaterZoneActor.h"

namespace BCWaterBuild
{
	void SetFlag(UObject* Object, const TCHAR* Name, bool bValue)
	{
		if (const FBoolProperty* Property = FindFProperty<FBoolProperty>(Object->GetClass(), Name))
		{
			Property->SetPropertyValue_InContainer(Object, bValue);
		}
		else
		{
			UE_LOG(LogBCWorldGen, Warning, TEXT("%s has no property %s in this engine version."), *Object->GetClass()->GetName(), Name);
		}
	}

	/** Spline points in world space, and everything rivers and lakes share. */
	void Shape(AWaterBody* Body, const TArray<FVector>& Points, UMaterialInterface* Material)
	{
		UWaterSplineComponent* Spline = Body->GetWaterSpline();
		Spline->SetSplinePoints(Points, ESplineCoordinateSpace::World, false);
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			Spline->SetSplinePointType(Index, ESplinePointType::Curve, false);
		}
		Spline->UpdateSpline();
		UWaterBodyComponent* Component = Body->GetWaterBodyComponent();
		// The beds are already in the landscape, dug to a tenth of a metre. The plugin must not dig them again.
		SetFlag(Component, TEXT("bAffectsLandscape"), false);
		if (Material)
		{
			Component->SetWaterMaterial(Material);
		}
	}

	void Refresh(AWaterBody* Body)
	{
		Body->GetWaterSpline()->K2_SynchronizeAndBroadcastDataChange();
		Body->GetWaterBodyComponent()->PostEditChange();
		Body->PostEditChange();
	}
}

int32 UBCWorldBuilder::BuildWater(const TMap<FName, UMaterialInterface*>& Materials)
{
	static const FName Step(TEXT("water"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	BCWorldBuild::Clear(World, Step);

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AWaterZone* Zone = World->SpawnActor<AWaterZone>(FVector(0.0, 0.0, 6000.0), FRotator::ZeroRotator, Parameters);
	if (Zone)
	{
		Zone->SetZoneExtent(FVector2D(510000.0, 510000.0));
		// Only the water near the camera is a fine grid; the data texture follows it, so narrow creeks keep their banks.
		BCWaterBuild::SetFlag(Zone, TEXT("bEnableLocalOnlyTessellation"), true);
		if (const FStructProperty* Property = FindFProperty<FStructProperty>(Zone->GetClass(), TEXT("LocalTessellationExtent")))
		{
			if (Property->Struct == TBaseStructure<FVector>::Get())
			{
				*Property->ContainerPtrToValuePtr<FVector>(Zone) = FVector(120000.0, 120000.0, 40000.0);
			}
		}
		Zone->SetRenderTargetResolution(FIntPoint(2048, 2048));
		BCWorldBuild::Finish(Zone, Step, TEXT("WaterZone"), false);
		Zone->PostEditChange();
	}

	int32 Made = 0;
	const auto MaterialFor = [&Materials](FName Color) -> UMaterialInterface*
	{
		UMaterialInterface* const* Found = Materials.Find(Color);
		return Found ? *Found : nullptr;
	};
	for (const FBCRiverData& River : Data->Rivers)
	{
		if (River.bDry)
		{
			continue;
		}
		// A point every 24 m follows the channel; more would only cost time.
		TArray<FVector> Points;
		TArray<int32> Sources;
		for (int32 Index = 0; Index < River.Points.Num(); Index += 3)
		{
			Points.Add(River.Points[Index]);
			Sources.Add(Index);
		}
		if (Sources.Last() != River.Points.Num() - 1)
		{
			Points.Add(River.Points.Last());
			Sources.Add(River.Points.Num() - 1);
		}
		AWaterBodyRiver* Body = World->SpawnActor<AWaterBodyRiver>(River.Points[0], FRotator::ZeroRotator, Parameters);
		if (!Body)
		{
			continue;
		}
		BCWaterBuild::Shape(Body, Points, MaterialFor(River.Color));
		if (UWaterBodyRiverComponent* Component = Cast<UWaterBodyRiverComponent>(Body->GetWaterBodyComponent()))
		{
			for (int32 Index = 0; Index < Sources.Num(); ++Index)
			{
				const int32 Source = Sources[Index];
				// Wider than the channel: the landscape cuts the shore, so there is never a gap at the bank.
				Component->SetRiverWidthAtSplineInputKey(static_cast<float>(Index), River.Half[Source] * 2.f * 1.22f + 200.f);
				Component->SetRiverDepthAtSplineInputKey(static_cast<float>(Index), River.Depth[Source]);
				Component->SetWaterVelocityAtSplineInputKey(static_cast<float>(Index), River.Speed[Source]);
			}
		}
		BCWaterBuild::Refresh(Body);
		BCWorldBuild::Finish(Body, Step, TEXT("River_") + River.Id.ToString(), false);
		++Made;
	}
	for (const FBCLakeData& Lake : Data->Lakes)
	{
		FVector Center = FVector::ZeroVector;
		for (const FVector& Point : Lake.Points)
		{
			Center += Point / Lake.Points.Num();
		}
		TArray<FVector> Points;
		for (const FVector& Point : Lake.Points)
		{
			const FVector Outward = (Point - Center).GetSafeNormal2D();
			Points.Add(FVector(Point.X, Point.Y, Lake.Level) + Outward * 250.0);
		}
		Center.Z = Lake.Level;
		AWaterBodyLake* Body = World->SpawnActor<AWaterBodyLake>(Center, FRotator::ZeroRotator, Parameters);
		if (!Body)
		{
			continue;
		}
		BCWaterBuild::Shape(Body, Points, MaterialFor(Lake.Color));
		BCWaterBuild::Refresh(Body);
		BCWorldBuild::Finish(Body, Step, TEXT("Lake_") + Lake.Id.ToString(), false);
		++Made;
	}
	return Made;
}

#endif
