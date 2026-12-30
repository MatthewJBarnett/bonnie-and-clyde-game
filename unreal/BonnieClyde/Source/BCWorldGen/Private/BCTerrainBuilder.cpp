#include "BCWorldBuilder.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "BCWorldBuild.h"
#include "BCWorldMeshWriter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "LandscapeSubsystem.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace BCTerrain
{
	/** Same names as LAYERS in tools/worldgen/cover.py and the layers of the landscape material. */
	const TCHAR* const Layers[] = { TEXT("Grass_Lush"), TEXT("Grass_Dry"), TEXT("Soil_Red"), TEXT("Soil_Brown"), TEXT("Mud"), TEXT("Sand"), TEXT("Gravel"), TEXT("Rock"), TEXT("Leaf_Litter"), TEXT("Pine_Needles"), TEXT("Field"), TEXT("Packed") };

	/** Components of 2 x 2 sections of 63 quads: 40 to a side make 5041 samples. */
	constexpr int32 SectionQuads = 63;
	constexpr int32 SectionsPerComponent = 2;
	constexpr int32 ComponentsPerTile = 4;

	/** Some properties are protected in some engine versions; they all are visible to reflection. */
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

	ULandscapeLayerInfoObject* LayerInfo(const TCHAR* Layer, UPhysicalMaterial* Surface)
	{
		const FString AssetName = FString(TEXT("LI_")) + Layer;
		const FString PackageName = TEXT("/Game/Generated/World/Layers/") + AssetName;
		UPackage* Package = CreatePackage(*PackageName);
		Package->FullyLoad();
		ULandscapeLayerInfoObject* Info = FindObject<ULandscapeLayerInfoObject>(Package, *AssetName);
		if (!Info)
		{
			Info = NewObject<ULandscapeLayerInfoObject>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
			FAssetRegistryModule::AssetCreated(Info);
		}
		Info->SetLayerName(FName(Layer), false);
		Info->SetBlendMethod(ELandscapeTargetLayerBlendMethod::FinalWeightBlending, false);
		Info->SetPhysicalMaterial(Surface, false);
		Info->MarkPackageDirty();
		return Info;
	}
}

bool UBCWorldBuilder::BuildLandscape(UMaterialInterface* Material, UMaterialInterface* HoleMaterial, const TMap<FName, UPhysicalMaterial*>& LayerSurfaces)
{
	using namespace BCTerrain;
	static const FName Step(TEXT("landscape"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	if (!World || !Data->IsValid())
	{
		return false;
	}
	BCWorldBuild::Clear(World, Step);

	constexpr int32 Size = FBCWorldData::GridSize;
	TArray<uint16> Heights;
	Heights.SetNumUninitialized(Size * Size);
	FMemory::Memcpy(Heights.GetData(), Data->HeightGrid.Bytes.GetData(), static_cast<int64>(Size) * Size * sizeof(uint16));

	TArray<FLandscapeImportLayerInfo> Imports;
	for (const TCHAR* Layer : Layers)
	{
		FBCGrid Weights;
		if (!Weights.Load(FString(TEXT("weight_")) + Layer) || Weights.Width != Size || Weights.Height != Size || Weights.BytesPerSample != 1)
		{
			return false;
		}
		UPhysicalMaterial* const* Surface = LayerSurfaces.Find(FName(Layer));
		FLandscapeImportLayerInfo& Import = Imports.Add_GetRef(FLandscapeImportLayerInfo(FName(Layer)));
		Import.LayerInfo = LayerInfo(Layer, Surface ? *Surface : nullptr);
		Import.LayerData = MoveTemp(Weights.Bytes);
	}
	if (ULandscapeLayerInfoObject* Visibility = ALandscapeProxy::VisibilityLayer)
	{
		FBCGrid Holes;
		if (Holes.Load(TEXT("hole")) && Holes.Width == Size && Holes.Height == Size && Holes.BytesPerSample == 1)
		{
			FLandscapeImportLayerInfo& Import = Imports.Add_GetRef(FLandscapeImportLayerInfo(Visibility->GetLayerName()));
			Import.LayerInfo = Visibility;
			Import.LayerData = MoveTemp(Holes.Bytes);
		}
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// Height 32768 is the actor's own Z. With a Z scale of 50 one step is 1/256 m, which is the unit of the file.
	ALandscape* Landscape = World->SpawnActor<ALandscape>(FVector(FBCWorldData::Origin, FBCWorldData::Origin, 12800.0), FRotator::ZeroRotator, Parameters);
	if (!Landscape)
	{
		return false;
	}
	Landscape->SetActorRelativeScale3D(FVector(100.0, 100.0, 50.0));
	Landscape->LandscapeMaterial = Material;
	Landscape->LandscapeHoleMaterial = HoleMaterial;
	SetFlag(Landscape, TEXT("bEnableNanite"), true);

	TMap<FGuid, TArray<uint16>> HeightLayers;
	HeightLayers.Add(FGuid(), MoveTemp(Heights));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> PaintLayers;
	PaintLayers.Add(FGuid(), Imports);
	Landscape->Import(FGuid::NewGuid(), 0, 0, Size - 1, Size - 1, SectionsPerComponent, SectionQuads, HeightLayers, nullptr, PaintLayers, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());

	ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
	if (!Info)
	{
		Info = Landscape->CreateLandscapeInfo();
	}
	for (const FLandscapeImportLayerInfo& Import : Imports)
	{
		if (Import.LayerInfo && Import.LayerInfo != ALandscapeProxy::VisibilityLayer && !Landscape->HasTargetLayer(Import.LayerName))
		{
			Landscape->AddTargetLayer(Import.LayerName, FLandscapeTargetLayerSettings(Import.LayerInfo, FString()), false);
		}
	}
	Info->UpdateLayerInfoMap(Landscape);
	BCWorldBuild::Finish(Landscape, Step, TEXT("Landscape"), false);
	Landscape->PostEditChange();

	if (World->GetWorldPartition())
	{
		if (ULandscapeSubsystem* Subsystem = World->GetSubsystem<ULandscapeSubsystem>())
		{
			Subsystem->ChangeGridSize(Info, ComponentsPerTile);
		}
	}
	// The whole ground is always loaded: 5 km of it is small for Nanite, players may be anywhere, and there is never a hole on the horizon.
	int32 Tiles = 0;
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
	{
		if (It->GetLandscapeGuid() == Landscape->GetLandscapeGuid())
		{
			if (*It != Landscape)
			{
				BCWorldBuild::Finish(*It, Step, FString::Printf(TEXT("LandscapeTile_%03d"), Tiles++), false);
			}
			It->MarkPackageDirty();
		}
	}
	UE_LOG(LogBCWorldGen, Log, TEXT("Landscape imported: %d samples a side, %d tiles."), Size, Tiles);
	return true;
}

bool UBCWorldBuilder::BuildHorizon()
{
	static const FName Step(TEXT("horizon"));
	UWorld* World = BCWorldBuild::GetWorld();
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Data = FBCWorldData::Get();
	FBCGrid Far;
	if (!World || !Data->IsValid() || !Far.Load(TEXT("horizon")) || Far.BytesPerSample != 2)
	{
		return false;
	}
	BCWorldBuild::Clear(World, Step);

	constexpr double FarCell = 12500.0;
	const double FarHalf = (Far.Width - 1) * FarCell * 0.5;
	const auto FarHeight = [&](double X, double Y)
	{
		const double U = FMath::Clamp((X + FarHalf) / FarCell, 0.0, Far.Width - 1.001);
		const double V = FMath::Clamp((Y + FarHalf) / FarCell, 0.0, Far.Height - 1.001);
		const int32 IX = static_cast<int32>(U);
		const int32 IY = static_cast<int32>(V);
		// Smooth between samples 125 m apart, or the hills would have facets.
		const double FX = (U - IX) * (U - IX) * (3.0 - 2.0 * (U - IX));
		const double FY = (V - IY) * (V - IY) * (3.0 - 2.0 * (V - IY));
		const double Near = FMath::Lerp<double>(Far.At16(IX, IY), Far.At16(IX + 1, IY), FX);
		const double Next = FMath::Lerp<double>(Far.At16(IX, IY + 1), Far.At16(IX + 1, IY + 1), FX);
		return FMath::Lerp(Near, Next, FY) * (100.0 / 32.0);
	};

	// Square rings that start exactly on the edge of the landscape and widen as they go out.
	constexpr double Inner = -FBCWorldData::Origin;
	constexpr double Outer = 3900000.0;
	constexpr int32 Rings = 150;
	constexpr int32 PerSide = 420;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FVector Out = FRotator(0.0, Side * 90.0, 0.0).Vector();
		const FVector Along(-FMath::RoundToDouble(Out.Y), FMath::RoundToDouble(Out.X), 0.0);
		const FVector Forward(FMath::RoundToDouble(Out.X), FMath::RoundToDouble(Out.Y), 0.0);
		FBCMeshWriter Writer(Forward * Inner);
		int32 First = INDEX_NONE;
		for (int32 Ring = 0; Ring <= Rings; ++Ring)
		{
			const double T = static_cast<double>(Ring) / Rings;
			const double Half = Inner * FMath::Pow(Outer / Inner, T);
			for (int32 Column = 0; Column <= PerSide; ++Column)
			{
				const double Across = FMath::Lerp(-1.0, 1.0, static_cast<double>(Column) / PerSide);
				const FVector At = Forward * Half + Along * (Across * Half);
				const double EdgeX = FMath::Clamp(At.X, -Inner, Inner);
				const double EdgeY = FMath::Clamp(At.Y, -Inner, Inner);
				const double Blend = FMath::Clamp((Half - Inner) / 90000.0, 0.0, 1.0);
				double Z = FMath::Lerp(static_cast<double>(Data->HeightAt(EdgeX, EdgeY)), FarHeight(At.X, At.Y), Blend * Blend * (3.0 - 2.0 * Blend));
				Z += Blend * (420.0 * FMath::PerlinNoise2D(FVector2D(At.X, At.Y) / 41000.0) + 160.0 * FMath::PerlinNoise2D(FVector2D(At.X, At.Y) / 13000.0));
				// A little under the landscape at the seam, and falling with the curve of the earth far out.
				Z -= Ring == 0 ? 25.0 : 0.0;
				const double Distance = FVector2D(At.X, At.Y).Size();
				Z -= Distance * Distance / (2.0 * 637100000.0 * 1.17);
				const int32 New = Writer.Vertex(FVector(At.X, At.Y, Z), FVector2D(At.X, At.Y) * 0.01, FLinearColor(static_cast<float>(Blend), 0.f, 0.f, 0.f));
				First = First == INDEX_NONE ? New : First;
			}
		}
		Writer.Sheet(First, Rings + 1, PerSide + 1, FVector::UpVector, TEXT("Horizon"));
		BCWorldBuild::SaveAndPlace(World, Writer, FString::Printf(TEXT("Horizon_%d"), Side), Step, false, false);
	}
	return true;
}

#endif
