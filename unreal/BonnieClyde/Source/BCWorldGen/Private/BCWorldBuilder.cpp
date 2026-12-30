#include "BCWorldBuilder.h"

#include "BCWorldData.h"

#if WITH_EDITOR

#include "Algo/BinarySearch.h"
#include "BCFoliageManager.h"
#include "BCFoliageSet.h"
#include "BCWorldBuild.h"
#include "BCWorldMeshWriter.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectHash.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"

UWorld* BCWorldBuild::GetWorld()
{
	return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
}

FName BCWorldBuild::TagOf(FName Step)
{
	return FName(*(TEXT("BCGenerated:world.") + Step.ToString()));
}

int32 BCWorldBuild::Clear(UWorld* World, FName Step)
{
	const FName Tag = TagOf(Step);
	TArray<AActor*> Old;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			Old.Add(*It);
		}
	}
	for (AActor* Actor : Old)
	{
		World->EditorDestroyActor(Actor, true);
	}
	return Old.Num();
}

void BCWorldBuild::Finish(AActor* Actor, FName Step, const FString& Label, bool bSpatial)
{
	if (!Actor)
	{
		return;
	}
	Actor->Tags.AddUnique(TagOf(Step));
	Actor->SetActorLabel(Label);
	Actor->SetFolderPath(FName(*(TEXT("World/") + Step.ToString())));
	if (Actor->CanChangeIsSpatiallyLoadedFlag())
	{
		Actor->SetIsSpatiallyLoaded(bSpatial);
	}
	Actor->MarkPackageDirty();
}

AActor* BCWorldBuild::PlaceMesh(UWorld* World, UStaticMesh* Mesh, const FVector& Location, FName Step, bool bSpatial, bool bCollision, bool bCastShadow)
{
	if (!Mesh)
	{
		return nullptr;
	}
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator, Parameters);
	if (!Actor)
	{
		return nullptr;
	}
	UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
	Component->SetMobility(EComponentMobility::Static);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionProfileName(FName(bCollision ? TEXT("BCBuilding") : TEXT("NoCollision")));
	Component->SetCastShadow(bCastShadow);
	Finish(Actor, Step, Mesh->GetName().RightChop(3), bSpatial);
	return Actor;
}

bool BCWorldBuild::SaveAndPlace(UWorld* World, const FBCMeshWriter& Writer, const FString& Name, FName Step, bool bSpatial, bool bCollision, float FallbackError)
{
	UStaticMesh* Mesh = Writer.Save(Name, bCollision, FallbackError);
	return PlaceMesh(World, Mesh, Writer.GetPivot(), Step, bSpatial, bCollision) != nullptr;
}

float BCWorldBuild::Hash(int32 A, int32 B, int32 C)
{
	uint32 H = static_cast<uint32>(A) * 374761393u + static_cast<uint32>(B) * 668265263u + static_cast<uint32>(C) * 974634777u;
	H = (H ^ (H >> 13)) * 1274126177u;
	H = (H ^ (H >> 16)) * 2246822519u;
	H ^= H >> 15;
	return static_cast<float>(H >> 8) / 16777216.f;
}

float BCWorldBuild::Noise(double X, double Y, double Scale)
{
	return FMath::PerlinNoise2D(FVector2D(X / Scale + 1000.37, Y / Scale + 1000.71));
}

float BCWorldBuild::Step01(float Low, float High, float Value)
{
	const float T = FMath::Clamp((Value - Low) / (High - Low), 0.f, 1.f);
	return T * T * (3.f - 2.f * T);
}

FBCCurve::FBCCurve(const TArray<FVector>& InPoints)
	: Points(InPoints)
{
	Distances.SetNumZeroed(Points.Num());
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		Length += FVector::Dist(Points[Index - 1], Points[Index]);
		Distances[Index] = Length;
	}
}

void FBCCurve::At(double Distance, FVector& OutPosition, FVector& OutDirection) const
{
	if (Points.Num() < 2)
	{
		OutPosition = Points.Num() ? Points[0] : FVector::ZeroVector;
		OutDirection = FVector::ForwardVector;
		return;
	}
	const int32 Last = Points.Num() - 1;
	const int32 Index = FMath::Clamp(static_cast<int32>(Algo::UpperBound(Distances, Distance)) - 1, 0, Last - 1);
	const double Span = FMath::Max(1.0, Distances[Index + 1] - Distances[Index]);
	const double T = FMath::Clamp((Distance - Distances[Index]) / Span, 0.0, 1.0);
	const FVector& P1 = Points[Index];
	const FVector& P2 = Points[Index + 1];
	const FVector M1 = Index > 0 ? (P2 - Points[Index - 1]) * 0.5 : P2 - P1;
	const FVector M2 = Index + 2 <= Last ? (Points[Index + 2] - P1) * 0.5 : P2 - P1;
	const double T2 = T * T;
	const double T3 = T2 * T;
	OutPosition = P1 * (2.0 * T3 - 3.0 * T2 + 1.0) + M1 * (T3 - 2.0 * T2 + T) + P2 * (3.0 * T2 - 2.0 * T3) + M2 * (T3 - T2);
	OutDirection = (P1 * (6.0 * T2 - 6.0 * T) + M1 * (3.0 * T2 - 4.0 * T + 1.0) + P2 * (6.0 * T - 6.0 * T2) + M2 * (3.0 * T2 - 2.0 * T)).GetSafeNormal();
	if (OutDirection.IsNearlyZero())
	{
		OutDirection = (P2 - P1).GetSafeNormal();
	}
}

double FBCCurve::Project(const FVector& Location) const
{
	double Best = TNumericLimits<double>::Max();
	double Result = 0.0;
	for (int32 Index = 0; Index + 1 < Points.Num(); ++Index)
	{
		const FVector Along = Points[Index + 1] - Points[Index];
		const double Alpha = FMath::Clamp(FVector::DotProduct(Location - Points[Index], Along) / FMath::Max(1.0, Along.SizeSquared()), 0.0, 1.0);
		const double Distance = FVector::DistSquared(Location, Points[Index] + Along * Alpha);
		if (Distance < Best)
		{
			Best = Distance;
			Result = FMath::Lerp(Distances[Index], Distances[Index + 1], Alpha);
		}
	}
	return Result;
}

bool UBCWorldBuilder::ReloadData()
{
	FBCWorldData::Reload();
	return FBCWorldData::Get()->IsValid();
}

int32 UBCWorldBuilder::ClearStep(FName Step)
{
	UWorld* World = BCWorldBuild::GetWorld();
	return World ? BCWorldBuild::Clear(World, Step) : 0;
}

bool UBCWorldBuilder::PlaceManagers(UBCFoliageSet* Foliage)
{
	static const FName Step(TEXT("managers"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return false;
	}
	BCWorldBuild::Clear(World, Step);

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABCFoliageManager* Manager = World->SpawnActor<ABCFoliageManager>(FVector::ZeroVector, FRotator::ZeroRotator, Parameters);
	if (!Manager)
	{
		return false;
	}
	Manager->Foliage = Foliage;
	BCWorldBuild::Finish(Manager, Step, TEXT("FoliageManager"), false);

	// The wall stands 40 m inside the end of the landscape, 270 m beyond the playfield.
	constexpr double Wall = 248000.0;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FVector Direction = FRotator(0.0, Side * 90.0, 0.0).Vector();
		AActor* Actor = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FRotator(0.0, Side * 90.0, 0.0), Direction * Wall + FVector(0.0, 0.0, 20000.0)), Parameters);
		if (!Actor)
		{
			continue;
		}
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor, TEXT("Wall"), RF_Transactional);
		Box->SetMobility(EComponentMobility::Static);
		Actor->SetRootComponent(Box);
		Actor->AddInstanceComponent(Box);
		Box->SetWorldTransform(FTransform(FRotator(0.0, Side * 90.0, 0.0), Direction * Wall + FVector(0.0, 0.0, 20000.0)));
		Box->SetBoxExtent(FVector(100.0, Wall + 100.0, 40000.0));
		// Stops people and cars. Trains are moved along their rails and pass.
		Box->SetCollisionProfileName(TEXT("InvisibleWallDynamic"));
		Box->SetCanEverAffectNavigation(false);
		Box->RegisterComponent();
		BCWorldBuild::Finish(Actor, Step, FString::Printf(TEXT("EdgeOfMap_%d"), Side), false);
	}

	// Outside the Barrow filling station. The game mode decides where players really appear.
	for (const FBCLot& Lot : Data->Lots)
	{
		if (Lot.Location == TEXT("barrow_station"))
		{
			const FVector Out = FRotator(0.0, Lot.Yaw, 0.0).Vector();
			for (int32 Player = 0; Player < 6; ++Player)
			{
				const FVector At = Lot.Front + Out * 150.0 + FVector(-Out.Y, Out.X, 0.0) * ((Player - 2.5) * 160.0);
				APlayerStart* Start = World->SpawnActor<APlayerStart>(FVector(At.X, At.Y, Data->HeightAt(At.X, At.Y) + 120.0), FRotator(0.0, Lot.Yaw, 0.0), Parameters);
				BCWorldBuild::Finish(Start, Step, FString::Printf(TEXT("PlayerStart_%d"), Player), false);
			}
			break;
		}
	}
	return true;
}

bool UBCWorldBuilder::ConfigurePartition(int32 LoadingRange)
{
	UWorld* World = BCWorldBuild::GetWorld();
	UWorldPartition* Partition = World ? World->GetWorldPartition() : nullptr;
	if (!Partition || !Partition->RuntimeHash)
	{
		return false;
	}
	// The class that holds the range differs between kinds of grid, so look for the property by name.
	TArray<UObject*> Objects;
	GetObjectsWithOuter(Partition->RuntimeHash, Objects, true);
	Objects.Add(Partition->RuntimeHash);
	bool bChanged = false;
	for (UObject* Object : Objects)
	{
		if (const FIntProperty* Property = FindFProperty<FIntProperty>(Object->GetClass(), TEXT("LoadingRange")))
		{
			Object->Modify();
			Property->SetPropertyValue_InContainer(Object, LoadingRange);
			bChanged = true;
		}
	}
	Partition->MarkPackageDirty();
	return bChanged;
}

#else

bool UBCWorldBuilder::ReloadData() { return false; }
int32 UBCWorldBuilder::ClearStep(FName) { return 0; }
bool UBCWorldBuilder::PlaceManagers(UBCFoliageSet*) { return false; }
bool UBCWorldBuilder::ConfigurePartition(int32) { return false; }
bool UBCWorldBuilder::BuildLandscape(UMaterialInterface*, UMaterialInterface*, const TMap<FName, UPhysicalMaterial*>&) { return false; }
bool UBCWorldBuilder::BuildHorizon() { return false; }
int32 UBCWorldBuilder::BuildRoads() { return 0; }
int32 UBCWorldBuilder::BuildRail() { return 0; }
int32 UBCWorldBuilder::BuildBridges() { return 0; }
int32 UBCWorldBuilder::BuildTunnels() { return 0; }
int32 UBCWorldBuilder::BuildFences() { return 0; }
int32 UBCWorldBuilder::BuildWater(const TMap<FName, UMaterialInterface*>&) { return 0; }

#endif
