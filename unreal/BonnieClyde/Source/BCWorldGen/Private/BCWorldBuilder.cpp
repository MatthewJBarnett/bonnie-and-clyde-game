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
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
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

namespace
{
	/** Set by the editor script before the steps run. Not valid: the whole map. */
	FBox2D GBuildRegion(ForceInit);

	/** A whole number or a fraction, whichever the engine uses for it. */
	bool BCSetNumber(void* Container, const UStruct* Type, const TCHAR* Name, double Value)
	{
		const FNumericProperty* Property = FindFProperty<FNumericProperty>(Type, Name);
		if (!Property)
		{
			return false;
		}
		void* Address = Property->ContainerPtrToValuePtr<void>(Container);
		if (Property->IsFloatingPoint())
		{
			Property->SetFloatingPointPropertyValue(Address, Value);
		}
		else
		{
			Property->SetIntPropertyValue(Address, static_cast<int64>(Value));
		}
		return true;
	}

	/** The partitions of the runtime hash set, which new maps use, by the names of their properties. */
	struct FBCPartitionRows
	{
		explicit FBCPartitionRows(UObject* InHash)
			: Hash(InHash)
		{
			List = Hash ? FindFProperty<FArrayProperty>(Hash->GetClass(), TEXT("RuntimePartitions")) : nullptr;
			Row = List ? CastField<FStructProperty>(List->Inner) : nullptr;
			Name = Row ? FindFProperty<FNameProperty>(Row->Struct, TEXT("Name")) : nullptr;
			MainLayer = Row ? FindFProperty<FObjectPropertyBase>(Row->Struct, TEXT("MainLayer")) : nullptr;
		}
		bool IsValid() const { return Name && MainLayer; }

		UObject* Hash = nullptr;
		const FArrayProperty* List = nullptr;
		const FStructProperty* Row = nullptr;
		const FNameProperty* Name = nullptr;
		const FObjectPropertyBase* MainLayer = nullptr;
	};

	/** Grids with a range of their own, see bc/world_buildings.py. */
	bool BCIsOwnGrid(FName Name)
	{
		return Name == FName(TEXT("Interior")) || Name == FName(TEXT("Skyline"));
	}
}

bool BCWorldBuild::HasRegion()
{
	return GBuildRegion.bIsValid;
}

const FBox2D& BCWorldBuild::GetRegion()
{
	return GBuildRegion;
}

bool BCWorldBuild::InRegion(const FVector& Location, double Margin)
{
	return !GBuildRegion.bIsValid || (Location.X >= GBuildRegion.Min.X - Margin && Location.X <= GBuildRegion.Max.X + Margin && Location.Y >= GBuildRegion.Min.Y - Margin && Location.Y <= GBuildRegion.Max.Y + Margin);
}

void UBCWorldBuilder::SetRegion(double MinX, double MinY, double MaxX, double MaxY)
{
	GBuildRegion = FBox2D(ForceInit);
	if (MaxX > MinX && MaxY > MinY)
	{
		constexpr double Component = 12600.0;
		constexpr double Origin = FBCWorldData::Origin;
		const auto Down = [](double Value) { return Origin + FMath::Clamp(FMath::FloorToDouble((Value - Origin) / Component + 0.001), 0.0, 39.0) * Component; };
		const auto Up = [](double Value) { return Origin + FMath::Clamp(FMath::CeilToDouble((Value - Origin) / Component - 0.001), 1.0, 40.0) * Component; };
		GBuildRegion = FBox2D(FVector2D(Down(MinX), Down(MinY)), FVector2D(Up(MaxX), Up(MaxY)));
	}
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
	if (BCWorldBuild::HasRegion())
	{
		Manager->RegionMin = BCWorldBuild::GetRegion().Min;
		Manager->RegionMax = BCWorldBuild::GetRegion().Max;
	}
	BCWorldBuild::Finish(Manager, Step, TEXT("FoliageManager"), false);

	// The wall stands 40 m inside the end of the landscape, 270 m beyond the playfield.
	const FVector2D Middle = BCWorldBuild::HasRegion() ? BCWorldBuild::GetRegion().GetCenter() : FVector2D::ZeroVector;
	const FVector2D Half = BCWorldBuild::HasRegion() ? BCWorldBuild::GetRegion().GetExtent() - FVector2D(1000.0, 1000.0) : FVector2D(248000.0, 248000.0);
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FVector Direction = FRotator(0.0, Side * 90.0, 0.0).Vector();
		const bool bNorthSouth = Side % 2 == 0;
		const FTransform Place(FRotator(0.0, Side * 90.0, 0.0), FVector(Middle.X, Middle.Y, 20000.0) + Direction * (bNorthSouth ? Half.X : Half.Y));
		AActor* Actor = World->SpawnActor<AActor>(AActor::StaticClass(), Place, Parameters);
		if (!Actor)
		{
			continue;
		}
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor, TEXT("Wall"), RF_Transactional);
		Box->SetMobility(EComponentMobility::Static);
		Actor->SetRootComponent(Box);
		Actor->AddInstanceComponent(Box);
		Box->SetWorldTransform(Place);
		Box->SetBoxExtent(FVector(100.0, (bNorthSouth ? Half.Y : Half.X) + 100.0, 40000.0));
		// Stops people and cars. Trains are moved along their rails and pass.
		Box->SetCollisionProfileName(TEXT("InvisibleWallDynamic"));
		Box->SetCanEverAffectNavigation(false);
		Box->RegisterComponent();
		BCWorldBuild::Finish(Actor, Step, FString::Printf(TEXT("EdgeOfMap_%d"), Side), false);
	}

	// Outside the Barrow filling station, or in a part of the map before the first named place there. The game mode decides where players really appear.
	const FBCLot* First = nullptr;
	for (const FBCLot& Lot : Data->Lots)
	{
		if (!Lot.Location.IsNone() && BCWorldBuild::InRegion(Lot.Position) && (!First || Lot.Location == TEXT("barrow_station")))
		{
			First = &Lot;
		}
	}
	if (First)
	{
		const FBCLot& Lot = *First;
		const FVector Out = FRotator(0.0, Lot.Yaw, 0.0).Vector();
		for (int32 Player = 0; Player < 6; ++Player)
		{
			const FVector At = Lot.Front + Out * 150.0 + FVector(-Out.Y, Out.X, 0.0) * ((Player - 2.5) * 160.0);
			APlayerStart* Start = World->SpawnActor<APlayerStart>(FVector(At.X, At.Y, Data->HeightAt(At.X, At.Y) + 120.0), FRotator(0.0, Lot.Yaw, 0.0), Parameters);
			BCWorldBuild::Finish(Start, Step, FString::Printf(TEXT("PlayerStart_%d"), Player), false);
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
	bool bChanged = false;
	UObject* Hash = Partition->RuntimeHash.Get();
	Hash->Modify();
	const FBCPartitionRows Rows(Hash);
	if (Rows.IsValid())
	{
		FScriptArrayHelper Array(Rows.List, Rows.List->ContainerPtrToValuePtr<void>(Hash));
		for (int32 Index = 0; Index < Array.Num(); ++Index)
		{
			UObject* Layer = Rows.MainLayer->GetObjectPropertyValue_InContainer(Array.GetRawPtr(Index));
			if (Layer && !BCIsOwnGrid(Rows.Name->GetPropertyValue_InContainer(Array.GetRawPtr(Index))))
			{
				Layer->Modify();
				bChanged |= BCSetNumber(Layer, Layer->GetClass(), TEXT("LoadingRange"), LoadingRange);
			}
		}
	}
	else if (const FArrayProperty* Grids = FindFProperty<FArrayProperty>(Hash->GetClass(), TEXT("Grids")))
	{
		// The older spatial hash keeps its grids as plain structs.
		if (const FStructProperty* Grid = CastField<FStructProperty>(Grids->Inner))
		{
			FScriptArrayHelper Array(Grids, Grids->ContainerPtrToValuePtr<void>(Hash));
			for (int32 Index = 0; Index < Array.Num(); ++Index)
			{
				bChanged |= BCSetNumber(Array.GetRawPtr(Index), Grid->Struct, TEXT("LoadingRange"), LoadingRange);
			}
		}
	}
	if (!bChanged)
	{
		// Neither: look for the property by name in whatever hangs below the hash.
		TArray<UObject*> Objects;
		GetObjectsWithOuter(Hash, Objects, EGetObjectsFlags::IncludeNestedObjects);
		for (UObject* Object : Objects)
		{
			const FNameProperty* Name = FindFProperty<FNameProperty>(Object->GetClass(), TEXT("Name"));
			if (!Name || !BCIsOwnGrid(Name->GetPropertyValue_InContainer(Object)))
			{
				bChanged |= BCSetNumber(Object, Object->GetClass(), TEXT("LoadingRange"), LoadingRange);
			}
		}
	}
	Partition->MarkPackageDirty();
	return bChanged;
}

bool UBCWorldBuilder::ConfigureDistantModels(UObject* HLODLayer, int32 CellSize, int32 LoadingRange)
{
	UWorld* World = BCWorldBuild::GetWorld();
	UWorldPartition* Partition = World ? World->GetWorldPartition() : nullptr;
	UObject* Hash = Partition ? Partition->RuntimeHash.Get() : nullptr;
	const FBCPartitionRows Rows(Hash);
	UClass* GridClass = FindObject<UClass>(nullptr, TEXT("/Script/Engine.RuntimePartitionLHGrid"));
	const FArrayProperty* Setups = Rows.IsValid() ? FindFProperty<FArrayProperty>(Rows.Row->Struct, TEXT("HLODSetups")) : nullptr;
	const FStructProperty* Setup = Setups ? CastField<FStructProperty>(Setups->Inner) : nullptr;
	const FNameProperty* SetupName = Setup ? FindFProperty<FNameProperty>(Setup->Struct, TEXT("Name")) : nullptr;
	const FArrayProperty* SetupLayers = Setup ? FindFProperty<FArrayProperty>(Setup->Struct, TEXT("HLODLayers")) : nullptr;
	const FObjectPropertyBase* SetupLayer = SetupLayers ? CastField<FObjectPropertyBase>(SetupLayers->Inner) : nullptr;
	const FObjectPropertyBase* SetupGrid = Setup ? FindFProperty<FObjectPropertyBase>(Setup->Struct, TEXT("PartitionLayer")) : nullptr;
	const FBoolProperty* SetupSpatial = Setup ? FindFProperty<FBoolProperty>(Setup->Struct, TEXT("bIsSpatiallyLoaded")) : nullptr;
	if (!HLODLayer || !GridClass || !SetupName || !SetupLayer || !SetupGrid || !HLODLayer->IsA(SetupLayer->PropertyClass))
	{
		return false;
	}
	Hash->Modify();
	FScriptArrayHelper Array(Rows.List, Rows.List->ContainerPtrToValuePtr<void>(Hash));
	for (int32 Index = 0; Index < Array.Num(); ++Index)
	{
		void* Main = Array.GetRawPtr(Index);
		if (BCIsOwnGrid(Rows.Name->GetPropertyValue_InContainer(Main)))
		{
			continue;
		}
		static const FName LevelName(TEXT("HLOD_Towns"));
		FScriptArrayHelper Levels(Setups, Setups->ContainerPtrToValuePtr<void>(Main));
		Levels.EmptyValues();
		void* Level = Levels.GetRawPtr(Levels.AddValue());
		UObject* Grid = NewObject<UObject>(Hash, GridClass, NAME_None, RF_Transactional);
		if (const FNameProperty* GridName = FindFProperty<FNameProperty>(GridClass, TEXT("Name")))
		{
			GridName->SetPropertyValue_InContainer(Grid, LevelName);
		}
		BCSetNumber(Grid, GridClass, TEXT("HLODIndex"), 0.0);
		const bool bSized = BCSetNumber(Grid, GridClass, TEXT("CellSize"), CellSize);
		const bool bRanged = BCSetNumber(Grid, GridClass, TEXT("LoadingRange"), LoadingRange);
		SetupName->SetPropertyValue_InContainer(Level, LevelName);
		if (SetupSpatial)
		{
			SetupSpatial->SetPropertyValue_InContainer(Level, true);
		}
		FScriptArrayHelper Layers(SetupLayers, SetupLayers->ContainerPtrToValuePtr<void>(Level));
		Layers.EmptyValues();
		SetupLayer->SetObjectPropertyValue(Layers.GetRawPtr(Layers.AddValue()), HLODLayer);
		SetupGrid->SetObjectPropertyValue_InContainer(Level, Grid);
		Partition->MarkPackageDirty();
		return bSized && bRanged;
	}
	return false;
}

float UBCWorldBuilder::CheckGround()
{
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return 0.f;
	}
	const FBox2D Area = BCWorldBuild::HasRegion() ? BCWorldBuild::GetRegion() : FBox2D(FVector2D(-FBCWorldData::PlayHalf, -FBCWorldData::PlayHalf), FVector2D(FBCWorldData::PlayHalf, FBCWorldData::PlayHalf));
	constexpr int32 Side = 24;
	int32 Good = 0;
	int32 Asked = 0;
	for (int32 IX = 0; IX < Side; ++IX)
	{
		for (int32 IY = 0; IY < Side; ++IY)
		{
			const double X = FMath::Lerp(Area.Min.X, Area.Max.X, (IX + 0.37) / Side);
			const double Y = FMath::Lerp(Area.Min.Y, Area.Max.Y, (IY + 0.61) / Side);
			const double Z = Data->HeightAt(X, Y);
			TArray<FHitResult> Hits;
			World->LineTraceMultiByObjectType(Hits, FVector(X, Y, Z + 30000.0), FVector(X, Y, Z - 30000.0), FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects));
			bool bThere = false;
			for (const FHitResult& Hit : Hits)
			{
				bThere |= FMath::Abs(Hit.ImpactPoint.Z - Z) < 40.0;
			}
			Good += bThere ? 1 : 0;
			++Asked;
		}
	}
	return static_cast<float>(Good) / Asked;
}

#else

bool UBCWorldBuilder::ReloadData() { return false; }
int32 UBCWorldBuilder::ClearStep(FName) { return 0; }
bool UBCWorldBuilder::PlaceManagers(UBCFoliageSet*) { return false; }
bool UBCWorldBuilder::ConfigurePartition(int32) { return false; }
void UBCWorldBuilder::SetRegion(double, double, double, double) {}
bool UBCWorldBuilder::ConfigureDistantModels(UObject*, int32, int32) { return false; }
float UBCWorldBuilder::CheckGround() { return 0.f; }
bool UBCWorldBuilder::BuildLandscape(UMaterialInterface*, UMaterialInterface*, const TMap<FName, UPhysicalMaterial*>&, const TArray<int32>&) { return false; }
int32 UBCWorldBuilder::BuildGroundMeshes(const TArray<int32>&) { return 0; }
int32 UBCWorldBuilder::BuildWaterSheets() { return 0; }
bool UBCWorldBuilder::BuildHorizon() { return false; }
int32 UBCWorldBuilder::BuildRoads() { return 0; }
int32 UBCWorldBuilder::BuildRail() { return 0; }
int32 UBCWorldBuilder::BuildBridges() { return 0; }
int32 UBCWorldBuilder::BuildTunnels() { return 0; }
int32 UBCWorldBuilder::BuildFences() { return 0; }
int32 UBCWorldBuilder::BuildWater(const TMap<FName, UMaterialInterface*>&) { return 0; }

#endif
