#include "BCWorldBuilder.h"

#if WITH_EDITOR

#include "BCWorldBuild.h"
#include "BCWorldMeshWriter.h"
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

	/** Stretches of a river inside of the part of the map that is built, as first and last point. */
	TArray<FIntPoint> Stretches(const TArray<FVector>& Points)
	{
		TArray<FIntPoint> Out;
		int32 First = INDEX_NONE;
		for (int32 Index = 0; Index <= Points.Num(); ++Index)
		{
			const bool bIn = Index < Points.Num() && BCWorldBuild::InRegion(Points[Index]);
			if (bIn && First == INDEX_NONE)
			{
				First = Index;
			}
			else if (!bIn && First != INDEX_NONE)
			{
				if (Index - First > 3)
				{
					// One point beyond the edge, or a dry gap would show there.
					Out.Add(FIntPoint(FMath::Max(0, First - 1), FMath::Min(Index, Points.Num() - 1)));
				}
				First = INDEX_NONE;
			}
		}
		return Out;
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
	const FVector2D ZoneMiddle = BCWorldBuild::HasRegion() ? BCWorldBuild::GetRegion().GetCenter() : FVector2D::ZeroVector;
	const FVector2D ZoneSize = BCWorldBuild::HasRegion() ? BCWorldBuild::GetRegion().GetExtent() * 2.0 : FVector2D(510000.0, 510000.0);
	AWaterZone* Zone = World->SpawnActor<AWaterZone>(FVector(ZoneMiddle.X, ZoneMiddle.Y, 6000.0), FRotator::ZeroRotator, Parameters);
	if (Zone)
	{
		Zone->SetZoneExtent(ZoneSize);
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
		int32 Part = 0;
		for (const FIntPoint& Stretch : BCWaterBuild::Stretches(River.Points))
		{
			// A point every 24 m follows the channel; more would only cost time.
			TArray<FVector> Points;
			TArray<int32> Sources;
			for (int32 Index = Stretch.X; Index <= Stretch.Y; Index += 3)
			{
				Points.Add(River.Points[Index]);
				Sources.Add(Index);
			}
			if (Sources.Last() != Stretch.Y)
			{
				Points.Add(River.Points[Stretch.Y]);
				Sources.Add(Stretch.Y);
			}
			AWaterBodyRiver* Body = World->SpawnActor<AWaterBodyRiver>(Points[0], FRotator::ZeroRotator, Parameters);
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
			BCWorldBuild::Finish(Body, Step, FString::Printf(TEXT("River_%s_%d"), *River.Id.ToString(), Part++), false);
			++Made;
		}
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
		if (!BCWorldBuild::InRegion(Center))
		{
			continue;
		}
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

int32 UBCWorldBuilder::BuildWaterSheets()
{
	static const FName Step(TEXT("water"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0;
	}
	BCWorldBuild::Clear(World, Step);
	int32 Made = 0;
	for (const FBCRiverData& River : Data->Rivers)
	{
		if (River.bDry)
		{
			continue;
		}
		const FName Material(*(TEXT("Water_") + River.Color.ToString()));
		int32 Part = 0;
		for (const FIntPoint& Stretch : BCWaterBuild::Stretches(River.Points))
		{
			// Pieces of about 400 m, so that a long river is not one mesh.
			for (int32 From = Stretch.X; From < Stretch.Y; From += 50)
			{
				const int32 To = FMath::Min(From + 50, Stretch.Y);
				FBCMeshWriter Writer(River.Points[(From + To) / 2]);
				int32 First = INDEX_NONE;
				for (int32 Index = From; Index <= To; ++Index)
				{
					const FVector Along = (River.Points[FMath::Min(Index + 1, River.Points.Num() - 1)] - River.Points[FMath::Max(Index - 1, 0)]).GetSafeNormal2D();
					const FVector Right(-Along.Y, Along.X, 0.0);
					// Wider than the channel, as with the plugin: the ground cuts the shore.
					const double HalfWidth = River.Half[Index] * 1.22 + 100.0;
					for (int32 Column = 0; Column <= 4; ++Column)
					{
						const FVector At = River.Points[Index] + Right * (HalfWidth * (Column * 0.5 - 1.0));
						const int32 New = Writer.Vertex(At, FVector2D(At.X, At.Y) * 0.01, FLinearColor::Black, FVector::UpVector);
						First = First == INDEX_NONE ? New : First;
					}
				}
				Writer.Sheet(First, To - From + 1, 5, FVector::UpVector, Material);
				Made += BCWorldBuild::SaveAndPlace(World, Writer, FString::Printf(TEXT("River_%s_%d"), *River.Id.ToString(), Part++), Step, false, false, 1.f) ? 1 : 0;
			}
		}
	}
	for (const FBCLakeData& Lake : Data->Lakes)
	{
		FVector Center = FVector::ZeroVector;
		for (const FVector& Point : Lake.Points)
		{
			Center += Point / Lake.Points.Num();
		}
		Center.Z = Lake.Level;
		if (Lake.Points.Num() < 3 || !BCWorldBuild::InRegion(Center))
		{
			continue;
		}
		FBCMeshWriter Writer(Center);
		const FName Material(*(TEXT("Water_") + Lake.Color.ToString()));
		const int32 Hub = Writer.Vertex(Center, FVector2D(Center.X, Center.Y) * 0.01, FLinearColor::Black, FVector::UpVector);
		TArray<int32> Rim;
		for (const FVector& Point : Lake.Points)
		{
			const FVector At = FVector(Point.X, Point.Y, Lake.Level) + (Point - Center).GetSafeNormal2D() * 250.0;
			Rim.Add(Writer.Vertex(At, FVector2D(At.X, At.Y) * 0.01, FLinearColor::Black, FVector::UpVector));
		}
		for (int32 Index = 0; Index < Rim.Num(); ++Index)
		{
			Writer.Triangle(Hub, Rim[Index], Rim[(Index + 1) % Rim.Num()], FVector::UpVector, Material);
		}
		Made += BCWorldBuild::SaveAndPlace(World, Writer, TEXT("Lake_") + Lake.Id.ToString(), Step, false, false, 1.f) ? 1 : 0;
	}
	return Made;
}

#endif
