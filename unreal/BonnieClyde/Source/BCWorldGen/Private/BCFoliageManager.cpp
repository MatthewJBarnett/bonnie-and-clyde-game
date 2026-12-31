#include "BCFoliageManager.h"

#include "BCCsv.h"
#include "BCCollision.h"
#include "BCEventSubsystem.h"
#include "BCFoliageSet.h"
#include "BCGrowth.h"
#include "BCWorldData.h"
#include "BCWorldMapSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Math/RandomStream.h"
#include "Net/UnrealNetwork.h"

namespace
{
	TAutoConsoleVariable<float> CVarGroundDistance(TEXT("bc.GroundCover.Distance"), 90.f, TEXT("Metres round the camera that grow grass, crops and litter."), ECVF_Scalability);
	TAutoConsoleVariable<int32> CVarNoPop(TEXT("bc.NoPop.Grass"), 1, TEXT("1: all grass within 75 m is there and moves. 0: it fills up from the edge to a third of the distance, and is still beyond 50 m."), ECVF_Default);
	TAutoConsoleVariable<int32> CVarGrassSteps(TEXT("bc.NoPop.GrassSteps"), 20, TEXT("In how many steps a square of grass beyond 75 m fills up while one comes near. 5: as before, a fifth of the plants at once."), ECVF_Default);
	TAutoConsoleVariable<float> CVarGroundDensity(TEXT("bc.GroundCover.Density"), 1.f, TEXT("Share of the grass, crops and litter that is made, 0 to 1. foliage.DensityScale is applied on top."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarLowDistance(TEXT("bc.GroundCover.LowDistance"), 0.f, TEXT("Metres round the camera that grow plants under 35 cm; further away nobody sees them. 0: as far as bc.GroundCover.Distance."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarTallShare(TEXT("bc.GroundCover.TallShare"), 1.f, TEXT("Plants over 35 cm, as a share of bc.GroundCover.Density. Few, but far out, instead of many that fill up in front of the player. Below 1 crops keep the full density and the distance of low plants: a thin field looks bare."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarGrow(TEXT("bc.NoPop.GrassGrow"), 0.f, TEXT("Seconds in which new grass closer than 75 m grows out of the ground; try 1.2. 0: it is there at once. Not yet seen on a screen, so off."), ECVF_Default);
	TAutoConsoleVariable<float> CVarAhead(TEXT("bc.NoPop.GrassAhead"), 1.f, TEXT("Seconds that grass is made ahead of a moving camera, at most 25 m. 0: round the camera."), ECVF_Default);
	TAutoConsoleVariable<float> CVarShadowHeight(TEXT("bc.GroundCover.ShadowHeight"), 35.f, TEXT("Centimetres a plant of the ground must stand up to cast a shadow."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarShadowDistance(TEXT("bc.GroundCover.ShadowDistance"), 300.f, TEXT("Metres round the camera within which grass and crops cast shadows."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarGroundCell(TEXT("bc.GroundCover.Cell"), 40.f, TEXT("Side of a square of grass in metres, 20 to 80. Each square has one component for each kind of plant: on a prairie about 2,600 with 20 m and 1,000 with 40."), ECVF_Default);
	TAutoConsoleVariable<float> CVarWindDistance(TEXT("bc.Trees.WindDistance"), 140.f, TEXT("Metres from the camera within which trees move in the wind."), ECVF_Scalability);
	TAutoConsoleVariable<float> CVarBudget(TEXT("bc.Foliage.BudgetMs"), 1.5f, TEXT("Milliseconds a frame for making plants."), ECVF_Scalability);

	constexpr double NearReach = 45000.0;
	constexpr double NearDrop = 52000.0;
	constexpr double SolidReach = 13000.0;
	constexpr double SolidDrop = 17000.0;
	constexpr int32 MostFelled = 800;
	/** Centimetres that divide low plants from tall ones. */
	constexpr float LowPlant = 35.f;
	constexpr int32 MostSprouts = 32;
	/** The last step makes the drawn things of a component anew: no more than these in one frame. */
	constexpr int32 MostGrown = 4;

	float FoliageSmooth(float Low, float High, float Value)
	{
		const float T = FMath::Clamp((Value - Low) / FMath::Max(1.e-4f, High - Low), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** From a point to a square of the given size. */
	double DistanceToSquare(const FVector& Point, const FIntPoint& Key, double Size)
	{
		const double X = FMath::Max3(Key.X * Size - Point.X, 0.0, Point.X - (Key.X + 1) * Size);
		const double Y = FMath::Max3(Key.Y * Size - Point.Y, 0.0, Point.Y - (Key.Y + 1) * Size);
		return FMath::Sqrt(X * X + Y * Y);
	}

	double ClosestToSquare(const TArray<FVector>& Points, const FIntPoint& Key, double Size)
	{
		double Best = TNumericLimits<double>::Max();
		for (const FVector& Point : Points)
		{
			Best = FMath::Min(Best, DistanceToSquare(Point, Key, Size));
		}
		return Best;
	}

	/** Squares of trees.bin start at the corner of the landscape, not at the origin. */
	FVector FromCorner(const FVector& World)
	{
		return FVector(World.X - FBCWorldData::Origin, World.Y - FBCWorldData::Origin, World.Z);
	}
}

void FBCFelledItem::PostReplicatedAdd(const FBCFelledArray& Array)
{
	if (Array.Owner)
	{
		Array.Owner->OnFelled(*this);
	}
}

void FBCFelledItem::PreReplicatedRemove(const FBCFelledArray& Array)
{
	if (Array.Owner)
	{
		Array.Owner->OnRegrown(*this);
	}
}

ABCFoliageManager::ABCFoliageManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	bReplicates = true;
	bAlwaysRelevant = true;
	bNetLoadOnClient = true;
	// Nothing is sent until something falls.
	NetDormancy = DORM_Initial;
	SetNetUpdateFrequency(10.f);
	SetCanBeDamaged(false);

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);
#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;
#endif
}

void ABCFoliageManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCFoliageManager, Felled);
}

void ABCFoliageManager::PreInitializeComponents()
{
	Super::PreInitializeComponents();
	Felled.Owner = this;
}

void ABCFoliageManager::BeginPlay()
{
	Super::BeginPlay();
	Felled.Owner = this;
	const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Shared = FBCWorldData::Get();
	if (!Shared->IsValid() || !Foliage)
	{
		UE_LOG(LogBCWorldGen, Error, TEXT("No plants: %s."), Foliage ? TEXT("Content/Data/World is incomplete") : TEXT("the foliage manager has no foliage set, run bc/world.py"));
		SetActorTickEnabled(false);
		return;
	}
	if (Foliage->Plants.Num() != Shared->Species.Num())
	{
		UE_LOG(LogBCWorldGen, Warning, TEXT("DA_Foliage has %d species and scatter.json has %d. Run bc/world.py again."), Foliage->Plants.Num(), Shared->Species.Num());
	}
	Data = Shared;
	BCGrowth::Watch(TEXT("felled plants"), this, MostFelled, [this] { return static_cast<double>(Felled.Items.Num()); });
	for (const FBCFelledItem& Item : Felled.Items)
	{
		Down.Add(Item.Plant, Item.Yaw);
	}
	if (UWorld* World = GetWorld())
	{
		if (UBCWorldMapSubsystem* Map = World->GetSubsystem<UBCWorldMapSubsystem>())
		{
			Map->SetFoliageManager(this);
		}
	}
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	TSharedRef<FGroundPalette, ESPMode::ThreadSafe> NewPalette = MakeShared<FGroundPalette, ESPMode::ThreadSafe>();
	for (const FBCGroundMix& Mix : Data->Ground)
	{
		TArray<TArray<int32>>& Items = NewPalette->Items.AddDefaulted_GetRef();
		for (const FBCGroundItem& Item : Mix.Items)
		{
			TArray<int32>& Choices = Items.AddDefaulted_GetRef();
			const FBCFoliageModels* Models = Foliage->GroundCover.FindByPredicate([&Item](const FBCFoliageModels& Entry) { return Entry.Id == Item.Model; });
			if (Models)
			{
				for (const TObjectPtr<UStaticMesh>& Mesh : Models->Meshes)
				{
					if (Mesh)
					{
						Choices.Add(GroundMeshes.AddUnique(Mesh));
					}
				}
			}
		}
	}
	Palette = NewPalette;

	const int32 Squares = FMath::DivideAndRoundUp(Data->TilesPerSide, FarTiles);
	for (int32 X = 0; X < Squares; ++X)
	{
		for (int32 Y = 0; Y < Squares; ++Y)
		{
			FSquare& Square = FarSquares.Add(FIntPoint(X, Y));
			GatherSquare(Square, FIntPoint(X, Y), FarTiles, true);
		}
	}
}

void ABCFoliageManager::EndPlay(const EEndPlayReason::Type Reason)
{
	// Tasks still running hold their own references to what they read.
	GroundCells.Empty();
	NearSquares.Empty();
	FarSquares.Empty();
	CollisionTiles.Empty();
	if (UWorld* World = GetWorld())
	{
		if (UBCWorldMapSubsystem* Map = World->GetSubsystem<UBCWorldMapSubsystem>())
		{
			Map->SetFoliageManager(nullptr);
		}
	}
	Super::EndPlay(Reason);
}

void ABCFoliageManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Data.IsValid())
	{
		return;
	}
	SinceSlow += DeltaSeconds;
	SinceSweep += DeltaSeconds;
	SinceEdge += DeltaSeconds;

	if (SinceSlow > 0.1f)
	{
		SinceSlow = 0.f;
		const int32 Wind = FMath::RoundToInt32(CVarWindDistance.GetValueOnGameThread() * 100.f);
		if (Wind != WindTold)
		{
			// The quality in the menu, or BCFrameKeeper: trees that stand already have to hear of it too.
			WindTold = Wind;
			for (const TMap<FIntPoint, FSquare>* Squares : { &FarSquares, &NearSquares })
			{
				for (const TPair<FIntPoint, FSquare>& Pair : *Squares)
				{
					for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Component : Pair.Value.Components)
					{
						if (UInstancedStaticMeshComponent* Trees = Component.Get())
						{
							Trees->SetWorldPositionOffsetDisableDistance(Wind);
						}
					}
				}
			}
		}
		TArray<FVector> Players;
		GetPlayers(Players);
		UpdateCollision(Players);
	}
	if (HasAuthority() && SinceSweep > 0.1f)
	{
		SinceSweep = 0.f;
		ServerSweep();
	}
	if (HasAuthority() && SinceEdge > 1.f)
	{
		SinceEdge = 0.f;
		UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>();
		const FGameplayTag Edge = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.World.EdgeOfMap"), false);
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APawn* Pawn = It->IsValid() ? ToRawPtr((*It)->GetPawn()) : nullptr;
			if (!Pawn)
			{
				continue;
			}
			const FVector Location = Pawn->GetActorLocation();
			const bool bOut = FMath::Abs(Location.X) > FBCWorldData::PlayHalf || FMath::Abs(Location.Y) > FBCWorldData::PlayHalf;
			bool& bWasOut = Outside.FindOrAdd(Pawn, false);
			if (bOut != bWasOut)
			{
				bWasOut = bOut;
				if (Events && Edge.IsValid())
				{
					Events->Broadcast(Edge, nullptr, Pawn, Location, NAME_None, bOut ? 1.f : 0.f);
				}
			}
		}
		for (auto It = Outside.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
	}
	if (GetNetMode() != NM_DedicatedServer)
	{
		TArray<FVector> Cameras;
		GetCameras(Cameras);
		if (Cameras.Num() > 0)
		{
			UpdatePlants(Cameras);
			UpdateGround(Cameras);
		}
		UpdateTopples(DeltaSeconds);
	}
}

void ABCFoliageManager::GetCameras(TArray<FVector>& Out) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		if (Controller && Controller->IsLocalController())
		{
			FVector Location;
			FRotator Rotation;
			Controller->GetPlayerViewPoint(Location, Rotation);
			Out.Add(Location);
		}
	}
}

void ABCFoliageManager::GetPlayers(TArray<FVector>& Out) const
{
	// On a client only the local controller exists. The server has everybody's.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Controller = It->Get();
		if (const APawn* Pawn = Controller ? ToRawPtr(Controller->GetPawn()) : nullptr)
		{
			Out.Add(Pawn->GetActorLocation());
		}
	}
}

// ---------------------------------------------------------------- plants

bool ABCFoliageManager::IsFarSpecies(int32 Species) const
{
	const float Cull = Data->Species[Species].Cull;
	return Cull <= 0.f || Cull > NearReach + 5000.f;
}

UStaticMesh* ABCFoliageManager::MeshOf(const FBCPlant& Plant) const
{
	if (!Foliage || !Foliage->Plants.IsValidIndex(Plant.Species))
	{
		return nullptr;
	}
	const TArray<TObjectPtr<UStaticMesh>>& Meshes = Foliage->Plants[Plant.Species].Meshes;
	return Meshes.Num() ? Meshes[Plant.Variant % Meshes.Num()].Get() : nullptr;
}

FTransform ABCFoliageManager::TransformOf(int32 Index) const
{
	const FBCPlant& Plant = Data->Plants[Index];
	const FBCPlantSpecies& Species = Data->Species[Plant.Species];
	const float Scale = Plant.GetScale();
	FVector Location(Plant.X, Plant.Y, Data->HeightAt(Plant.X, Plant.Y) - Species.Sink * Scale);
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(Plant.GetYaw()));
	const double LeanAngle = FMath::DegreesToRadians(Species.Tilt * (Plant.Tilt / 255.0));
	const double LeanWay = Plant.Seed * (2.0 * UE_DOUBLE_PI / 256.0);
	FQuat Lean(FVector(FMath::Cos(LeanWay), FMath::Sin(LeanWay), 0.0), LeanAngle);
	if (Species.bSolid)
	{
		// Rocks and logs lie on the slope. Trees grow up from it.
		Lean = FQuat::FindBetweenNormals(FVector::UpVector, Data->NormalAt(Plant.X, Plant.Y)) * Lean;
	}
	return FTransform(Lean * Turn, Location, FVector(Scale));
}

const FBCFelledItem* ABCFoliageManager::FindFelled(int32 Plant) const
{
	return Felled.Items.FindByPredicate([Plant](const FBCFelledItem& Item) { return Item.Plant == Plant; });
}

FTransform ABCFoliageManager::FelledTransform(int32 Plant, uint8 Yaw) const
{
	FTransform Transform = TransformOf(Plant);
	if (Data->Species[Data->Plants[Plant].Species].Trunk > 0.f)
	{
		// The falling copy takes its place.
		Transform.SetScale3D(FVector(0.001));
	}
	else
	{
		const FVector Way = FRotator(0.0, Yaw * (360.0 / 256.0), 0.0).Vector();
		Transform.SetRotation(FQuat(FVector::CrossProduct(FVector::UpVector, Way), 0.3) * Transform.GetRotation());
		Transform.SetScale3D(Transform.GetScale3D() * FVector(1.15, 1.15, 0.2));
	}
	return Transform;
}

void ABCFoliageManager::GatherSquare(FSquare& Square, const FIntPoint& Key, int32 TilesPerSquare, bool bFar) const
{
	Square.bFar = bFar;
	TMap<UStaticMesh*, int32> Batches;
	for (int32 TileX = Key.X * TilesPerSquare; TileX < (Key.X + 1) * TilesPerSquare; ++TileX)
	{
		for (int32 TileY = Key.Y * TilesPerSquare; TileY < (Key.Y + 1) * TilesPerSquare; ++TileY)
		{
			if (TileX < 0 || TileY < 0 || TileX >= Data->TilesPerSide || TileY >= Data->TilesPerSide)
			{
				continue;
			}
			const int32 Tile = TileX + TileY * Data->TilesPerSide;
			for (int32 Index = Data->TileStart[Tile]; Index < Data->TileStart[Tile + 1]; ++Index)
			{
				const FBCPlant& Plant = Data->Plants[Index];
				if (IsFarSpecies(Plant.Species) != bFar || !InRegion(Plant.X, Plant.Y))
				{
					continue;
				}
				UStaticMesh* Mesh = MeshOf(Plant);
				if (!Mesh)
				{
					continue;
				}
				const int32* Found = Batches.Find(Mesh);
				const int32 Slot = Found ? *Found : Batches.Add(Mesh, Square.Pending.AddDefaulted());
				FBatch& Batch = Square.Pending[Slot];
				Batch.Mesh = Mesh;
				Batch.Species = Plant.Species;
				Batch.Plants.Add(Index);
			}
		}
	}
}

UInstancedStaticMeshComponent* ABCFoliageManager::NewInstances(UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
	Component->SetMobility(EComponentMobility::Static);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionProfileName(TEXT("NoCollision"));
	Component->SetGenerateOverlapEvents(false);
	Component->SetCanEverAffectNavigation(false);
	Component->SetupAttachment(GetRootComponent());
	return Component;
}

bool ABCFoliageManager::BuildOne(FSquare& Square)
{
	if (Square.Pending.Num() == 0)
	{
		return false;
	}
	// A piece at a time: a component with thousands of trees would take longer than the budget that is asked only between two components.
	constexpr int32 MostInOne = 400;
	FBatch& Waiting = Square.Pending.Last();
	FBatch Batch;
	Batch.Mesh = Waiting.Mesh;
	Batch.Species = Waiting.Species;
	const int32 Kept = FMath::Max(0, Waiting.Plants.Num() - MostInOne);
	Batch.Plants.Append(Waiting.Plants.GetData() + Kept, Waiting.Plants.Num() - Kept);
	if (Kept > 0)
	{
		Waiting.Plants.SetNum(Kept);
	}
	else
	{
		Square.Pending.Pop();
	}
	const FBCPlantSpecies& Species = Data->Species[Batch.Species];
	UInstancedStaticMeshComponent* Component = NewInstances(Batch.Mesh);
	Component->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(CVarWindDistance.GetValueOnGameThread() * 100.f));
	Component->SetCastShadow(true);
	TArray<FTransform> Transforms;
	Transforms.Reserve(Batch.Plants.Num());
	for (int32 Instance = 0; Instance < Batch.Plants.Num(); ++Instance)
	{
		const int32 Index = Batch.Plants[Instance];
		const uint8* Yaw = Species.bCanFall ? Down.Find(Index) : nullptr;
		Transforms.Add(Yaw ? FelledTransform(Index, *Yaw) : TransformOf(Index));
		if (Species.bCanFall)
		{
			Drawn.Add(Index, FPlantRef{ Component, Instance });
			if (Yaw && Species.Trunk > 0.f)
			{
				if (UStaticMeshComponent* Log = AddFallen(Index, *Yaw, false))
				{
					Square.Fallen.Add(Log);
				}
			}
		}
	}
	Component->AddInstances(Transforms, false, true, false);
	Component->RegisterComponent();
	Square.Components.Add(Component);
	return true;
}

void ABCFoliageManager::DropSquare(FSquare& Square)
{
	for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Component : Square.Components)
	{
		if (Component.IsValid())
		{
			Component->DestroyComponent();
		}
	}
	for (const TWeakObjectPtr<UStaticMeshComponent>& Log : Square.Fallen)
	{
		if (Log.IsValid())
		{
			Log->DestroyComponent();
		}
	}
	for (auto It = Drawn.CreateIterator(); It; ++It)
	{
		if (!It.Value().Component.IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void ABCFoliageManager::UpdatePlants(const TArray<FVector>& Cameras)
{
	CSV_SCOPED_TIMING_STAT(BC, Trees);
	const double Size = static_cast<double>(Data->TileSize) * NearTiles;
	TArray<FVector> Local;
	for (const FVector& Camera : Cameras)
	{
		Local.Add(FromCorner(Camera));
	}
	for (auto It = NearSquares.CreateIterator(); It; ++It)
	{
		if (ClosestToSquare(Local, It.Key(), Size) > NearDrop)
		{
			DropSquare(It.Value());
			It.RemoveCurrent();
			break;
		}
	}

	const double Start = FPlatformTime::Seconds();
	const double Budget = CVarBudget.GetValueOnGameThread() * 0.001;
	const auto HasTime = [Start](double Allowed) { return FPlatformTime::Seconds() - Start < Allowed; };

	// The closest missing square first.
	const int32 Squares = FMath::DivideAndRoundUp(Data->TilesPerSide, NearTiles);
	const int32 Reach = FMath::CeilToInt32(NearReach / Size);
	FIntPoint Missing(INDEX_NONE, INDEX_NONE);
	double MissingDistance = NearReach;
	for (const FVector& Camera : Local)
	{
		const FIntPoint Center(FMath::FloorToInt32(Camera.X / Size), FMath::FloorToInt32(Camera.Y / Size));
		for (int32 X = FMath::Max(0, Center.X - Reach); X <= FMath::Min(Squares - 1, Center.X + Reach); ++X)
		{
			for (int32 Y = FMath::Max(0, Center.Y - Reach); Y <= FMath::Min(Squares - 1, Center.Y + Reach); ++Y)
			{
				const FIntPoint Key(X, Y);
				const double Distance = DistanceToSquare(Camera, Key, Size);
				if (Distance < MissingDistance && !NearSquares.Contains(Key))
				{
					MissingDistance = Distance;
					Missing = Key;
				}
			}
		}
	}
	if (Missing.X != INDEX_NONE)
	{
		GatherSquare(NearSquares.Add(Missing), Missing, NearTiles, false);
	}
	for (TPair<FIntPoint, FSquare>& Pair : NearSquares)
	{
		while (HasTime(Budget) && BuildOne(Pair.Value)) {}
	}

	// Trees: nearest squares first, with a larger share of the frame, because this only happens after loading.
	const double FarSize = static_cast<double>(Data->TileSize) * FarTiles;
	const double Share = GetGameTimeSinceCreation() < 10.f ? 4.0 : 1.5;
	while (HasTime(Budget * Share))
	{
		FSquare* Next = nullptr;
		double Best = TNumericLimits<double>::Max();
		for (TPair<FIntPoint, FSquare>& Pair : FarSquares)
		{
			if (Pair.Value.Pending.Num() > 0)
			{
				const double Distance = ClosestToSquare(Local, Pair.Key, FarSize);
				if (Distance < Best)
				{
					Best = Distance;
					Next = &Pair.Value;
				}
			}
		}
		if (!Next || !BuildOne(*Next))
		{
			break;
		}
	}
}

void ABCFoliageManager::UpdateCollision(const TArray<FVector>& Players)
{
	CSV_SCOPED_TIMING_STAT(BC, TreeBodies);
	const double Size = Data->TileSize;
	TArray<FVector> Local;
	for (const FVector& Player : Players)
	{
		Local.Add(FromCorner(Player));
	}
	for (auto It = CollisionTiles.CreateIterator(); It; ++It)
	{
		if (ClosestToSquare(Local, It.Key(), Size) > SolidDrop)
		{
			for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Component : It.Value())
			{
				if (Component.IsValid())
				{
					Component->DestroyComponent();
				}
			}
			It.RemoveCurrent();
		}
	}

	const int32 Reach = FMath::CeilToInt32(SolidReach / Size);
	for (const FVector& Player : Local)
	{
		TArray<TPair<double, FIntPoint>> Missing;
		const FIntPoint Center(FMath::FloorToInt32(Player.X / Size), FMath::FloorToInt32(Player.Y / Size));
		for (int32 X = FMath::Max(0, Center.X - Reach); X <= FMath::Min(Data->TilesPerSide - 1, Center.X + Reach); ++X)
		{
			for (int32 Y = FMath::Max(0, Center.Y - Reach); Y <= FMath::Min(Data->TilesPerSide - 1, Center.Y + Reach); ++Y)
			{
				const FIntPoint Key(X, Y);
				const double Distance = DistanceToSquare(Player, Key, Size);
				if (!CollisionTiles.Contains(Key) && Distance <= SolidReach)
				{
					Missing.Emplace(Distance, Key);
				}
			}
		}
		Missing.Sort([](const TPair<double, FIntPoint>& L, const TPair<double, FIntPoint>& R) { return L.Key < R.Key; });
		// Nothing underfoot: the game has just begun, or the player was moved.
		const bool bArrived = Missing.Num() > 0 && Missing[0].Key < 1.0;
		const int32 Most = bArrived ? Missing.Num() : FMath::Min(2, Missing.Num());
		for (int32 Index = 0; Index < Most; ++Index)
		{
			BuildCollisionTile(Missing[Index].Value);
		}
	}
	for (auto It = Solid.CreateIterator(); It; ++It)
	{
		if (!It.Value().Component.IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

void ABCFoliageManager::BuildCollisionTile(const FIntPoint& Key)
{
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>& Components = CollisionTiles.Add(Key);
	TMap<UStaticMesh*, TArray<int32>> Batches;
	const int32 Tile = Key.X + Key.Y * Data->TilesPerSide;
	for (int32 Index = Data->TileStart[Tile]; Index < Data->TileStart[Tile + 1]; ++Index)
	{
		const FBCPlantSpecies& Species = Data->Species[Data->Plants[Index].Species];
		if ((Species.Trunk > 0.f || Species.bSolid) && InRegion(Data->Plants[Index].X, Data->Plants[Index].Y))
		{
			if (UStaticMesh* Mesh = MeshOf(Data->Plants[Index]))
			{
				Batches.FindOrAdd(Mesh).Add(Index);
			}
		}
	}
	for (const TPair<UStaticMesh*, TArray<int32>>& Batch : Batches)
	{
		const bool bCanFall = Data->Species[Data->Plants[Batch.Value[0]].Species].bCanFall;
		UInstancedStaticMeshComponent* Component = NewInstances(Batch.Key);
		Component->SetCollisionProfileName(BCCollision::Building);
		if (bCanFall)
		{
			// Cars go through thin trees and leave them lying.
			Component->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
		}
		Component->SetVisibility(false);
		Component->SetHiddenInGame(true);
		Component->SetCastShadow(false);
		TArray<FTransform> Transforms;
		for (int32 Instance = 0; Instance < Batch.Value.Num(); ++Instance)
		{
			const int32 Index = Batch.Value[Instance];
			FTransform Transform = TransformOf(Index);
			if (bCanFall)
			{
				Solid.Add(Index, FPlantRef{ Component, Instance });
				if (Down.Contains(Index))
				{
					Transform.AddToTranslation(FVector(0.0, 0.0, -50000.0));
				}
			}
			Transforms.Add(Transform);
		}
		Component->AddInstances(Transforms, false, true, false);
		Component->RegisterComponent();
		Components.Add(Component);
	}
}

// ---------------------------------------------------------------- knocked down

int32 ABCFoliageManager::FellInCircle(const FVector& Origin, float Radius, AActor* Cause)
{
	if (!HasAuthority() || !Data.IsValid())
	{
		return 0;
	}
	const FVector Local = FromCorner(Origin);
	const double Size = Data->TileSize;
	const double Reach = FMath::Clamp(Radius, 0.f, 3000.f);
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	const float Now = GameState ? static_cast<float>(GameState->GetServerWorldTimeSeconds()) : GetWorld()->GetTimeSeconds();
	UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>();
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.World.PlantFelled"), false);
	int32 Count = 0;
	for (int32 X = FMath::Max(0, FMath::FloorToInt32((Local.X - Reach) / Size)); X <= FMath::Min(Data->TilesPerSide - 1, FMath::FloorToInt32((Local.X + Reach) / Size)); ++X)
	{
		for (int32 Y = FMath::Max(0, FMath::FloorToInt32((Local.Y - Reach) / Size)); Y <= FMath::Min(Data->TilesPerSide - 1, FMath::FloorToInt32((Local.Y + Reach) / Size)); ++Y)
		{
			const int32 Tile = X + Y * Data->TilesPerSide;
			for (int32 Index = Data->TileStart[Tile]; Index < Data->TileStart[Tile + 1]; ++Index)
			{
				const FBCPlant& Plant = Data->Plants[Index];
				const FBCPlantSpecies& Species = Data->Species[Plant.Species];
				const FVector Position = Plant.GetPosition();
				if (!Species.bCanFall || FVector::DistSquared2D(Position, Origin) > Reach * Reach || FMath::Abs(Position.Z - Origin.Z) > 400.0 || Down.Contains(Index))
				{
					continue;
				}
				FVector Away = (Position - Origin).GetSafeNormal2D();
				if (Cause)
				{
					Away = (Away * 0.4 + Cause->GetVelocity().GetSafeNormal2D()).GetSafeNormal2D();
				}
				FBCFelledItem& Item = Felled.Items.AddDefaulted_GetRef();
				Item.Plant = Index;
				Item.Yaw = static_cast<uint8>(FMath::RoundToInt32(FMath::Fmod(Away.Rotation().Yaw + 360.0, 360.0) * (256.0 / 360.0)) & 255);
				Item.Time = Now;
				Felled.MarkItemDirty(Item);
				++Count;
				const FBCFelledItem Copy = Item;
				OnFelled(Copy);
				if (Events && Tag.IsValid())
				{
					Events->Broadcast(Tag, Cause, nullptr, Position, Species.Id, Species.Trunk);
				}
			}
		}
	}
	if (Count > 0)
	{
		// The oldest grow back, but never where somebody could see it.
		if (Felled.Items.Num() > MostFelled)
		{
			TArray<FVector> Players;
			GetPlayers(Players);
			for (int32 Index = 0; Index < Felled.Items.Num() && Felled.Items.Num() > MostFelled;)
			{
				const FBCFelledItem Old = Felled.Items[Index];
				const FVector Position = Data->Plants[Old.Plant].GetPosition();
				const bool bSeen = Players.ContainsByPredicate([&Position](const FVector& Player) { return FVector::DistSquared2D(Player, Position) < FMath::Square(30000.0); });
				if (bSeen)
				{
					++Index;
					continue;
				}
				Felled.Items.RemoveAt(Index);
				Felled.MarkArrayDirty();
				OnRegrown(Old);
			}
		}
		FlushNetDormancy();
	}
	return Count;
}

void ABCFoliageManager::ServerSweep()
{
	CSV_SCOPED_TIMING_STAT(BC, TreeFalls);
	const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this);
	if (!Service)
	{
		return;
	}
	TArray<APawn*> Vehicles;
	Service->GetVehicles(Vehicles);
	for (APawn* Vehicle : Vehicles)
	{
		if (!Vehicle)
		{
			continue;
		}
		const FVector Velocity = Vehicle->GetVelocity();
		const double Speed = Velocity.Size2D();
		if (Speed < 350.0)
		{
			continue;
		}
		// A little ahead of the bumper: the driver is a few frames further than we are.
		const FVector Way = Velocity.GetSafeNormal2D();
		const FVector Location = Vehicle->GetActorLocation();
		for (const double Ahead : { 0.0, 150.0, 220.0 + Speed * 0.1 })
		{
			FellInCircle(Location + Way * Ahead, 105.f, Vehicle);
		}
	}
}

TArray<FBCFelledPlant> ABCFoliageManager::GetFelled() const
{
	TArray<FBCFelledPlant> Out;
	for (const FBCFelledItem& Item : Felled.Items)
	{
		FBCFelledPlant& Entry = Out.AddDefaulted_GetRef();
		Entry.Plant = Item.Plant;
		Entry.Yaw = Item.Yaw * (360.f / 256.f);
	}
	return Out;
}

void ABCFoliageManager::RestoreFelled(const TArray<FBCFelledPlant>& Plants)
{
	if (!HasAuthority() || !Data.IsValid())
	{
		return;
	}
	const TArray<FBCFelledItem> Old = Felled.Items;
	Felled.Items.Reset();
	for (const FBCFelledItem& Item : Old)
	{
		OnRegrown(Item);
	}
	for (const FBCFelledPlant& Entry : Plants)
	{
		// The save may come from a map with other plants.
		if (!Data->Plants.IsValidIndex(Entry.Plant) || !Data->Species[Data->Plants[Entry.Plant].Species].bCanFall || Down.Contains(Entry.Plant) || Felled.Items.Num() >= MostFelled)
		{
			continue;
		}
		FBCFelledItem& Item = Felled.Items.AddDefaulted_GetRef();
		Item.Plant = Entry.Plant;
		Item.Yaw = static_cast<uint8>(FMath::RoundToInt32(FMath::Fmod(Entry.Yaw + 720.f, 360.f) * (256.f / 360.f)) & 255);
		Item.Time = -1000.f;
		Felled.MarkItemDirty(Item);
		const FBCFelledItem Copy = Item;
		OnFelled(Copy);
	}
	Felled.MarkArrayDirty();
	FlushNetDormancy();
}

void ABCFoliageManager::OnFelled(const FBCFelledItem& Item)
{
	// Numbers from the network are not trusted, and may arrive before BeginPlay, which reads the whole list.
	if (!Data.IsValid() || !Data->Plants.IsValidIndex(Item.Plant) || Down.Contains(Item.Plant))
	{
		return;
	}
	Down.Add(Item.Plant, Item.Yaw);
	ApplyFelled(Item.Plant, Item.Yaw, true);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const AGameStateBase* GameState = GetWorld()->GetGameState();
	const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	const bool bFresh = Now - Item.Time < 1.5;
	const FBCPlantSpecies& Species = Data->Species[Data->Plants[Item.Plant].Species];
	const FPlantRef* Ref = Drawn.Find(Item.Plant);
	if (Species.Trunk > 0.f && Ref && Ref->Component.IsValid())
	{
		if (UStaticMeshComponent* Log = AddFallen(Item.Plant, Item.Yaw, bFresh))
		{
			// It belongs to its square, and goes when the square goes.
			const FVector Local = FromCorner(Data->Plants[Item.Plant].GetPosition());
			const bool bFar = IsFarSpecies(Data->Plants[Item.Plant].Species);
			const double Size = static_cast<double>(Data->TileSize) * (bFar ? FarTiles : NearTiles);
			const FIntPoint Key(FMath::FloorToInt32(Local.X / Size), FMath::FloorToInt32(Local.Y / Size));
			if (FSquare* Square = (bFar ? FarSquares : NearSquares).Find(Key))
			{
				Square->Fallen.Add(Log);
			}
		}
	}
	if (bFresh && Ref)
	{
		if (UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>())
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.WorldFX.PlantFelled"), false);
			if (Tag.IsValid())
			{
				Events->Broadcast(Tag, nullptr, nullptr, Data->Plants[Item.Plant].GetPosition(), Species.Id, Species.Trunk);
			}
		}
	}
}

void ABCFoliageManager::OnRegrown(const FBCFelledItem& Item)
{
	if (!Data.IsValid() || !Data->Plants.IsValidIndex(Item.Plant) || Down.Remove(Item.Plant) == 0)
	{
		return;
	}
	ApplyFelled(Item.Plant, Item.Yaw, false);
	const FName Name(*FString::Printf(TEXT("Fallen_%d"), Item.Plant));
	TArray<UStaticMeshComponent*> Logs;
	GetComponents(Logs);
	for (UStaticMeshComponent* Log : Logs)
	{
		if (Log->ComponentHasTag(Name))
		{
			Log->DestroyComponent();
		}
	}
}

void ABCFoliageManager::ApplyFelled(int32 Plant, uint8 Yaw, bool bFelled)
{
	const FPlantRef* Ref = Drawn.Find(Plant);
	if (Ref && Ref->Component.IsValid())
	{
		Ref->Component->UpdateInstanceTransform(Ref->Instance, bFelled ? FelledTransform(Plant, Yaw) : TransformOf(Plant), true, true, true);
	}
	Ref = Solid.Find(Plant);
	if (Ref && Ref->Component.IsValid())
	{
		FTransform Transform = TransformOf(Plant);
		if (bFelled)
		{
			Transform.AddToTranslation(FVector(0.0, 0.0, -50000.0));
		}
		Ref->Component->UpdateInstanceTransform(Ref->Instance, Transform, true, true, true);
	}
}

UStaticMeshComponent* ABCFoliageManager::AddFallen(int32 Plant, uint8 Yaw, bool bFalling)
{
	UStaticMesh* Mesh = MeshOf(Data->Plants[Plant]);
	if (!Mesh)
	{
		return nullptr;
	}
	const FTransform Standing = TransformOf(Plant);
	const FVector Way = FRotator(0.0, Yaw * (360.0 / 256.0), 0.0).Vector();
	const double Height = FMath::Max(100.0, Mesh->GetBoundingBox().Max.Z * Standing.GetScale3D().Z);
	const FVector Base = Standing.GetLocation();
	const FVector Tip = Base + Way * (Height * 0.6);
	FTopple Topple;
	Topple.Standing = Standing;
	Topple.Axis = FVector::CrossProduct(FVector::UpVector, Way);
	// Down to the ground where the crown lands, less a little for the branches that hold it up.
	Topple.Rest = FMath::Clamp(1.46f + static_cast<float>(FMath::Atan2(Base.Z - Data->HeightAt(Tip.X, Tip.Y), Height * 0.6)), 0.9f, 2.1f);

	UStaticMeshComponent* Log = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
	Log->SetMobility(EComponentMobility::Movable);
	Log->SetStaticMesh(Mesh);
	Log->SetCollisionProfileName(TEXT("NoCollision"));
	Log->SetCanEverAffectNavigation(false);
	Log->ComponentTags.Add(FName(*FString::Printf(TEXT("Fallen_%d"), Plant)));
	Log->SetupAttachment(GetRootComponent());
	const float Angle = bFalling ? Topple.Angle : Topple.Rest;
	Log->SetWorldTransform(FTransform(FQuat(Topple.Axis, Angle) * Standing.GetRotation(), Base, Standing.GetScale3D()));
	Log->RegisterComponent();
	if (bFalling)
	{
		Topple.Component = Log;
		Topple.Speed = 0.35f;
		Topples.Add(Topple);
	}
	return Log;
}

void ABCFoliageManager::UpdateTopples(float DeltaSeconds)
{
	const float Step = FMath::Min(DeltaSeconds, 0.05f);
	for (int32 Index = Topples.Num() - 1; Index >= 0; --Index)
	{
		FTopple& Topple = Topples[Index];
		UStaticMeshComponent* Log = Topple.Component.Get();
		if (!Log || !Log->GetStaticMesh())
		{
			Topples.RemoveAtSwap(Index);
			continue;
		}
		// A rod falling about its foot.
		const float Height = FMath::Max(100.f, static_cast<float>(Log->GetStaticMesh()->GetBoundingBox().Max.Z * Topple.Standing.GetScale3D().Z));
		Topple.Speed += 1.5f * 980.f / Height * FMath::Sin(Topple.Angle) * Step;
		Topple.Angle += Topple.Speed * Step;
		bool bDone = false;
		if (Topple.Angle >= Topple.Rest)
		{
			Topple.Angle = Topple.Rest;
			// The crown gives and pushes back, less each time.
			Topple.Speed *= -0.16f;
			bDone = FMath::Abs(Topple.Speed) < 0.06f;
		}
		Log->SetWorldRotation(FQuat(Topple.Axis, Topple.Angle) * Topple.Standing.GetRotation());
		if (bDone)
		{
			Topples.RemoveAtSwap(Index);
		}
	}
}

float ABCFoliageManager::GetBushCover(const FVector2D& Location) const
{
	if (!Data.IsValid())
	{
		return 0.f;
	}
	const FVector Local = FromCorner(FVector(Location.X, Location.Y, 0.0));
	const int32 X = FMath::FloorToInt32(Local.X / Data->TileSize);
	const int32 Y = FMath::FloorToInt32(Local.Y / Data->TileSize);
	if (X < 0 || Y < 0 || X >= Data->TilesPerSide || Y >= Data->TilesPerSide)
	{
		return 0.f;
	}
	const int32 Tile = X + Y * Data->TilesPerSide;
	for (int32 Index = Data->TileStart[Tile]; Index < Data->TileStart[Tile + 1]; ++Index)
	{
		const FBCPlant& Plant = Data->Plants[Index];
		const FBCPlantSpecies& Species = Data->Species[Plant.Species];
		if (Species.bCanFall && Species.Trunk <= 0.f && FVector2D::DistSquared(FVector2D(Plant.X, Plant.Y), Location) < FMath::Square(130.0 * Plant.GetScale()) && !Down.Contains(Index))
		{
			return 0.8f;
		}
	}
	return 0.f;
}

// ---------------------------------------------------------------- ground cover

TSharedPtr<ABCFoliageManager::FGroundResult> ABCFoliageManager::GrowCell(const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe>& InData, const TSharedRef<const FGroundPalette, ESPMode::ThreadSafe>& InPalette, FIntPoint Key, int32 MeshCount, double Side)
{
	TArray<TArray<FTransform>> ByMesh;
	ByMesh.SetNum(MeshCount);
	TArray<bool> Crops;
	Crops.Init(false, MeshCount);
	const double MinX = Key.X * Side;
	const double MinY = Key.Y * Side;

	TArray<uint8, TInlineAllocator<16>> Classes;
	const int32 Metres = FMath::RoundToInt32(Side / 100.0);
	for (int32 X = 0; X <= Metres; ++X)
	{
		for (int32 Y = 0; Y <= Metres; ++Y)
		{
			Classes.AddUnique(InData->CoverAt(MinX + X * 100.0, MinY + Y * 100.0));
		}
	}

	for (const uint8 Class : Classes)
	{
		const int32 Mix = Class & (FBCWorldData::RowsEastWest - 1);
		if (!InData->Ground.IsValidIndex(Mix))
		{
			continue;
		}
		for (int32 ItemIndex = 0; ItemIndex < InData->Ground[Mix].Items.Num(); ++ItemIndex)
		{
			const FBCGroundItem& Item = InData->Ground[Mix].Items[ItemIndex];
			const TArray<int32>& Choices = InPalette->Items[Mix][ItemIndex];
			if (Choices.Num() == 0 || Item.PerSquareMetre <= 0.f)
			{
				continue;
			}
			FRandomStream Random(static_cast<int32>(HashCombine(HashCombine(GetTypeHash(Key.X), GetTypeHash(Key.Y)), GetTypeHash(Mix * 64 + ItemIndex))));
			const bool bFloats = Item.Model == TEXT("lily_pads");

			const auto Place = [&](double X, double Y, float Yaw, bool bInRow)
			{
				// Edges between kinds of ground are ragged, not stepped by the metre.
				if (InData->CoverAt(X + Random.FRandRange(-45.f, 45.f), Y + Random.FRandRange(-45.f, 45.f)) != Class)
				{
					return;
				}
				if (Item.Patch > 0.f)
				{
					const float Noise = 0.5f + 1.25f * (FMath::PerlinNoise2D(FVector2D(X / 870.0 + ItemIndex * 17.3, Y / 870.0 + Mix * 5.1)) * 0.7f + FMath::PerlinNoise2D(FVector2D(X / 260.0, Y / 260.0 + ItemIndex * 9.7)) * 0.3f);
					const float Chance = FMath::Lerp(1.f, FoliageSmooth(Item.Patch - 0.18f, Item.Patch + 0.18f, Noise), FMath::Min(1.f, Item.Patch * 1.6f));
					if (Random.FRand() > Chance)
					{
						return;
					}
				}
				const FVector Normal = InData->NormalAt(X, Y);
				if (Normal.Z < 0.6)
				{
					return;
				}
				double Z = InData->HeightAt(X, Y);
				if (bFloats)
				{
					FBCWaterSample Water;
					if (!InData->WaterAt(X, Y, Water))
					{
						return;
					}
					Z = Water.SurfaceZ;
				}
				// Litter lies on the slope; stalks mostly grow straight up.
				const FVector Up = bFloats ? FVector::UpVector : FMath::Lerp(FVector::UpVector, Normal, Item.Tilt >= 12.f ? 1.0 : 0.45).GetSafeNormal();
				const double Lean = bFloats ? 0.0 : FMath::DegreesToRadians(Random.FRand() * FMath::Min(Item.Tilt, 12.f));
				const double LeanWay = Random.FRand() * 2.0 * UE_DOUBLE_PI;
				const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector, Up) * FQuat(FVector(FMath::Cos(LeanWay), FMath::Sin(LeanWay), 0.0), Lean) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw));
				const float Scale = Random.FRandRange(Item.MinScale, Item.MaxScale);
				const int32 Chosen = Choices[Random.RandRange(0, Choices.Num() - 1)];
				Crops[Chosen] = Crops[Chosen] || bInRow;
				ByMesh[Chosen].Emplace(Rotation, FVector(X, Y, Z - (bInRow ? 2.0 : 1.0)), FVector(Scale));
			};

			if (Item.Rows > 0.f)
			{
				// Rows keep their places across cells, and run the way the farmer ploughed.
				const bool bEastWest = (Class & FBCWorldData::RowsEastWest) != 0;
				const double Along = 10000.0 / (Item.PerSquareMetre * Item.Rows);
				const double MinAcross = bEastWest ? MinX : MinY;
				const double MinAlong = bEastWest ? MinY : MinX;
				const bool bDrilled = Item.Rows < 70.f;
				for (int32 Row = FMath::CeilToInt32(MinAcross / Item.Rows); Row * Item.Rows < MinAcross + Side; ++Row)
				{
					for (int32 Step = FMath::CeilToInt32(MinAlong / Along); Step * Along < MinAlong + Side; ++Step)
					{
						const double Across = Row * Item.Rows + Random.FRandRange(-4.f, 4.f);
						const double AlongRow = Step * Along + Random.FRandRange(-0.12f, 0.12f) * Along;
						// Models of drilled crops hold short rows along their X axis.
						const float Yaw = bDrilled ? (bEastWest ? 90.f : 0.f) + (Random.FRand() < 0.5f ? 180.f : 0.f) + Random.FRandRange(-3.f, 3.f) : Random.FRand() * 360.f;
						if (Random.FRand() > 0.04f)
						{
							Place(bEastWest ? Across : AlongRow, bEastWest ? AlongRow : Across, Yaw, true);
						}
					}
				}
			}
			else
			{
				const double Expected = Item.PerSquareMetre * Side * Side * 1.e-4;
				const int32 Count = FMath::FloorToInt32(Expected) + (Random.FRand() < FMath::Frac(Expected) ? 1 : 0);
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const double X = MinX + Random.FRand() * Side;
					const double Y = MinY + Random.FRand() * Side;
					Place(X, Y, Random.FRand() * 360.f, false);
				}
			}
		}
	}

	TSharedPtr<FGroundResult> Result = MakeShared<FGroundResult>();
	FRandomStream Shuffle(static_cast<int32>(HashCombine(GetTypeHash(Key.X), GetTypeHash(Key.Y)) ^ 0x5bd1e995u));
	for (int32 Mesh = 0; Mesh < MeshCount; ++Mesh)
	{
		if (ByMesh[Mesh].Num() == 0)
		{
			continue;
		}
		FGroundBatch& Batch = Result->AddDefaulted_GetRef();
		Batch.Mesh = Mesh;
		Batch.bCrop = Crops[Mesh];
		Batch.Transforms = MoveTemp(ByMesh[Mesh]);
		for (int32 Index = Batch.Transforms.Num() - 1; Index > 0; --Index)
		{
			Batch.Transforms.Swap(Index, Shuffle.RandRange(0, Index));
		}
	}
	return Result;
}

UInstancedStaticMeshComponent* ABCFoliageManager::TakeGroundComponent(UStaticMesh* Mesh, float ShadowFrom)
{
	UInstancedStaticMeshComponent* Component = nullptr;
	while (!Component && GroundPool.Num() > 0)
	{
		Component = GroundPool.Pop(EAllowShrinking::No).Get();
	}
	if (!Component)
	{
		Component = NewInstances(nullptr);
		Component->bAffectDistanceFieldLighting = false;
		Component->SetVisibleInRayTracing(false);
		Component->SetWorldPositionOffsetDisableDistance(CVarNoPop.GetValueOnGameThread() != 0 ? 7000 : 5000);
	}
	// A static component only takes a new mesh while it is not registered.
	Component->SetStaticMesh(Mesh);
	// Litter and short grass lie in the shade of nothing: only plants that stand up cast a shadow worth its price.
	Component->SetCastShadow(Mesh->GetBoundingBox().Max.Z > (ShadowFrom >= 0.f ? ShadowFrom : CVarShadowHeight.GetValueOnGameThread()));
	Component->RegisterComponent();
	return Component;
}

void ABCFoliageManager::UpdateGround(const TArray<FVector>& Cameras)
{
	CSV_SCOPED_TIMING_STAT(BC, Grass);
	static const IConsoleVariable* EngineScale = IConsoleManager::Get().FindConsoleVariable(TEXT("foliage.DensityScale"));
	const float Density = FMath::Clamp(CVarGroundDensity.GetValueOnGameThread() * (EngineScale ? EngineScale->GetFloat() : 1.f), 0.f, 1.f);
	const double Radius = Density > 0.01f ? FMath::Clamp(CVarGroundDistance.GetValueOnGameThread(), 0.f, 300.f) * 100.0 : 0.0;
	if (!Palette.IsValid() || GroundMeshes.Num() == 0)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const double Start = FPlatformTime::Seconds();
	GrowSprouts();

	// The point the grass is made for lies ahead of a moving camera, so that it is there before one is.
	const double Passed = Now - GroundTime;
	if (GroundCameras.Num() != Cameras.Num())
	{
		GroundCameras = Cameras;
		GroundSpeeds.Init(FVector::ZeroVector, Cameras.Num());
	}
	TArray<FVector> Ahead = Cameras;
	for (int32 Index = 0; Index < Cameras.Num(); ++Index)
	{
		if (Passed > 1.e-3)
		{
			const FVector Speed = (Cameras[Index] - GroundCameras[Index]) / Passed;
			// Faster than any car: a cut of the camera or a journey by map.
			GroundSpeeds[Index] = Speed.SizeSquared() > FMath::Square(7000.0) ? FVector::ZeroVector : FMath::Lerp(GroundSpeeds[Index], Speed, FMath::Min(1.0, Passed * 3.0));
		}
		const FVector Way = GroundSpeeds[Index] * FMath::Clamp(CVarAhead.GetValueOnGameThread(), 0.f, 3.f);
		Ahead[Index] += FVector(Way.X, Way.Y, 0.0).GetClampedToMaxSize(2500.0);
	}
	GroundCameras = Cameras;
	GroundTime = Now;

	const double Steps = FMath::Clamp(CVarGrassSteps.GetValueOnGameThread(), 2, 50);
	const double LowDistance = CVarLowDistance.GetValueOnGameThread() * 100.0;
	const double LowRadius = LowDistance > 0.0 ? FMath::Min(LowDistance, Radius) : Radius;
	const float TallShare = FMath::Clamp(CVarTallShare.GetValueOnGameThread(), 0.f, 1.f);
	// Low plants, tall ones, crops.
	const double Radii[3] = { LowRadius, Radius, TallShare < 0.99f ? LowRadius : Radius };
	const float Densities[3] = { Density, Density * TallShare, Density };
	const auto Share = [&Densities, &Radii, Steps, this](double Distance, int32 Kind)
	{
		const float Most = Densities[Kind];
		const double Far = Radii[Kind];
		// In steps, each too small to be seen as a square of forty metres that fills up; a tenth where they come up at the edge. A quarter of the square is
		// added to the distance of its nearest corner, or large squares would hold a third more plants than small ones.
		const double Away = Distance + CellSize * 0.25;
		// All of it is there at 75 m: what stands nearer does not get company while one looks at it.
		const double In = FMath::Clamp((Far - Away) / (CVarNoPop.GetValueOnGameThread() != 0 ? FMath::Max(1000.0, Far - 7500.0) : Far * 0.65), 0.0, 1.0);
		return Distance > Far ? 0.f : Away > Far * 0.92 ? Most * 0.1f : Most * static_cast<float>(FMath::RoundToDouble((0.2 + 0.8 * FMath::Pow(In, 1.8)) * Steps) / Steps);
	};

	const float ShadowHeight = CVarShadowHeight.GetValueOnGameThread();
	const double ShadowReach = CVarShadowDistance.GetValueOnGameThread() * 100.0;
	if (const double Side = FMath::Clamp(FMath::RoundToDouble(CVarGroundCell.GetValueOnGameThread()), 20.0, 80.0) * 100.0; Side != CellSize)
	{
		for (TPair<FIntPoint, FGroundCell>& Pair : GroundCells)
		{
			// Tasks still running keep what they read, and nobody asks for their result any more.
			EmptyCell(Pair.Value);
		}
		GroundCells.Reset();
		CellSize = Side;
	}
	int32 Emptied = 0;
	for (auto It = GroundCells.CreateIterator(); It; ++It)
	{
		const double Here = ClosestToSquare(Cameras, It.Key(), CellSize);
		// What lies behind stays: one may brake or turn round.
		const double Distance = FMath::Min(Here, ClosestToSquare(Ahead, It.Key(), CellSize));
		FGroundCell& Cell = It.Value();
		if (Distance > Radius + 1000.0 && (Cell.bReady || !Cell.Task.IsValid() || Cell.Task.IsCompleted()))
		{
			// Two squares go now, the rest in the next frames: driving fast leaves a dozen behind at once.
			if (++Emptied > 2)
			{
				Cell.Wanted[0] = Cell.Wanted[1] = Cell.Wanted[2] = 0.f;
				continue;
			}
			EmptyCell(Cell);
			It.RemoveCurrent();
			continue;
		}
		Cell.Wanted[0] = Share(Distance, 0);
		Cell.Wanted[1] = Share(Distance, 1);
		Cell.Wanted[2] = Share(Distance, 2);
		// A tenth of slack, because each change makes the drawn things of the cell anew.
		const float Tall = Here < ShadowReach * (Cell.ShadowFrom < 1.0e6f ? 1.1 : 1.0) ? ShadowHeight : 1.0e6f;
		if (Tall != Cell.ShadowFrom)
		{
			Cell.ShadowFrom = Tall;
			for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Weak : Cell.Components)
			{
				UInstancedStaticMeshComponent* Component = Weak.Get();
				if (Component && Component->GetStaticMesh())
				{
					// Does nothing when it is so already.
					Component->SetCastShadow(Component->GetStaticMesh()->GetBoundingBox().Max.Z > Tall);
				}
			}
		}
	}

	// New cells, the closest first, a few at a time.
	const int32 Reach = FMath::CeilToInt32(Radius / CellSize);
	TArray<TPair<double, FIntPoint>> Missing;
	for (const FVector& Camera : Ahead)
	{
		// From an aeroplane there is no grass to see.
		if (Camera.Z - Data->HeightAt(Camera.X, Camera.Y) > Radius * 1.5)
		{
			continue;
		}
		const FIntPoint Center(FMath::FloorToInt32(Camera.X / CellSize), FMath::FloorToInt32(Camera.Y / CellSize));
		for (int32 X = Center.X - Reach; X <= Center.X + Reach; ++X)
		{
			for (int32 Y = Center.Y - Reach; Y <= Center.Y + Reach; ++Y)
			{
				const FIntPoint Key(X, Y);
				const double Distance = DistanceToSquare(Camera, Key, CellSize);
				if (Distance <= Radius && !GroundCells.Contains(Key) && InRegion((X + 0.5) * CellSize, (Y + 0.5) * CellSize))
				{
					Missing.Emplace(Distance, Key);
				}
			}
		}
	}
	Missing.Sort([](const TPair<double, FIntPoint>& L, const TPair<double, FIntPoint>& R) { return L.Key < R.Key; });
	GroundMissing = Missing.Num();
	int32 Running = 0;
	for (const TPair<FIntPoint, FGroundCell>& Pair : GroundCells)
	{
		Running += Pair.Value.bReady ? 0 : 1;
	}
	for (const TPair<double, FIntPoint>& Entry : Missing)
	{
		if (Running >= 12)
		{
			break;
		}
		if (GroundCells.Contains(Entry.Value))
		{
			continue;
		}
		FGroundCell& Cell = GroundCells.Add(Entry.Value);
		Cell.Wanted[0] = Share(Entry.Key, 0);
		Cell.Wanted[1] = Share(Entry.Key, 1);
		Cell.Wanted[2] = Share(Entry.Key, 2);
		Cell.Task = UE::Tasks::Launch(UE_SOURCE_LOCATION, [SharedData = Data.ToSharedRef(), SharedPalette = Palette.ToSharedRef(), Key = Entry.Value, MeshCount = GroundMeshes.Num(), Side = CellSize]()
		{
			return GrowCell(SharedData, SharedPalette, Key, MeshCount, Side);
		}, UE::Tasks::ETaskPriority::BackgroundNormal);
		++Running;
	}

	// The closest first: when time runs out, what is far away waits.
	const double Budget = CVarBudget.GetValueOnGameThread() * 0.001;
	TArray<TPair<double, FIntPoint>> Order;
	Order.Reserve(GroundCells.Num());
	for (const TPair<FIntPoint, FGroundCell>& Pair : GroundCells)
	{
		Order.Emplace(ClosestToSquare(Ahead, Pair.Key, CellSize), Pair.Key);
	}
	Order.Sort([](const TPair<double, FIntPoint>& L, const TPair<double, FIntPoint>& R) { return L.Key < R.Key; });
	const float GrowSeconds = CVarGrow.GetValueOnGameThread();
	for (const TPair<double, FIntPoint>& Entry : Order)
	{
		FGroundCell& Cell = GroundCells[Entry.Value];
		if (!Cell.bReady)
		{
			if (!Cell.Task.IsCompleted())
			{
				continue;
			}
			Cell.Result = Cell.Task.GetResult();
			Cell.Task = UE::Tasks::TTask<TSharedPtr<FGroundResult>>();
			Cell.bReady = true;
			Cell.Built[0] = Cell.Built[1] = Cell.Built[2] = 0.f;
			Cell.Shown.Init(0, Cell.Result.IsValid() ? Cell.Result->Num() : 0);
			Cell.Components.SetNum(Cell.Shown.Num());
		}
		// Thinning waits until it is worth it: taking plants away in view is noticed more than having too many.
		bool bGrow[3], bThin[3], bAny = false;
		for (int32 Kind = 0; Kind < 3; ++Kind)
		{
			bGrow[Kind] = Cell.Wanted[Kind] > Cell.Built[Kind] + 0.01f;
			bThin[Kind] = Cell.Wanted[Kind] < Cell.Built[Kind] * 0.5f;
			bAny |= bGrow[Kind] || bThin[Kind];
		}
		if (!bAny)
		{
			continue;
		}
		// After loading everything is simply there.
		const bool bSprout = GrowSeconds > 0.f && GetGameTimeSinceCreation() > 10.f && ClosestToSquare(Cameras, Entry.Value, CellSize) < 7500.0;
		bool bDone = true;
		for (int32 Index = 0; Index < Cell.Shown.Num(); ++Index)
		{
			// Asked for each kind of plant and not only for each square: a square is several milliseconds. What is missing comes in the next frame.
			if (FPlatformTime::Seconds() - Start > Budget)
			{
				bDone = false;
				break;
			}
			const FGroundBatch& Batch = (*Cell.Result)[Index];
			const int32 Kind = Batch.bCrop ? 2 : GroundMeshes[Batch.Mesh]->GetBoundingBox().Max.Z > LowPlant ? 1 : 0;
			if (!bGrow[Kind] && !bThin[Kind])
			{
				continue;
			}
			UInstancedStaticMeshComponent* Component = Cell.Components[Index].Get();
			if (!Component)
			{
				Component = TakeGroundComponent(GroundMeshes[Batch.Mesh], Cell.ShadowFrom);
				Cell.Components[Index] = Component;
				Cell.Shown[Index] = 0;
			}
			const int32 Target = FMath::Clamp(FMath::CeilToInt32(Batch.Transforms.Num() * Cell.Wanted[Kind]), 0, Batch.Transforms.Num());
			if (bThin[Kind] && Cell.Shown[Index] > Target)
			{
				DropSprouts(Component);
				Component->ClearInstances();
				Cell.Shown[Index] = 0;
			}
			if (Target > Cell.Shown[Index])
			{
				TArray<FTransform> More(Batch.Transforms.GetData() + Cell.Shown[Index], Target - Cell.Shown[Index]);
				if (bSprout && Sprouts.Num() < MostSprouts)
				{
					FSprout& Sprout = Sprouts.AddDefaulted_GetRef();
					Sprout.Component = Component;
					Sprout.First = Cell.Shown[Index];
					Sprout.Full = More;
					Sprout.Born = Now;
					for (FTransform& Plant : More)
					{
						Plant.SetScale3D(Plant.GetScale3D() * 0.05);
					}
				}
				Component->AddInstances(More, false, true, false);
				Cell.Shown[Index] = Target;
			}
		}
		if (!bDone)
		{
			// Half made counts as something, so that it is thinned like the others when it is wanted no more.
			for (int32 Kind = 0; Kind < 3; ++Kind)
			{
				Cell.Built[Kind] = bGrow[Kind] ? FMath::Max(Cell.Built[Kind], Cell.Wanted[Kind] * 0.5f) : Cell.Built[Kind];
			}
			break;
		}
		for (int32 Kind = 0; Kind < 3; ++Kind)
		{
			// The other kind may still hold more than is wanted.
			Cell.Built[Kind] = bGrow[Kind] || bThin[Kind] ? Cell.Wanted[Kind] : Cell.Built[Kind];
		}
	}
}

void ABCFoliageManager::GrowSprouts()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const double Seconds = FMath::Max(0.05, static_cast<double>(CVarGrow.GetValueOnGameThread()));
	++SproutTurn;
	int32 Grown = 0;
	for (int32 Index = Sprouts.Num() - 1; Index >= 0; --Index)
	{
		FSprout& Sprout = Sprouts[Index];
		UInstancedStaticMeshComponent* Component = Sprout.Component.Get();
		if (!Component || Component->GetInstanceCount() < Sprout.First + Sprout.Full.Num())
		{
			Sprouts.RemoveAtSwap(Index);
			continue;
		}
		const double Part = (Now - Sprout.Born) / Seconds;
		const bool bGrown = Part >= 1.0 && Grown < MostGrown;
		// A third of them each frame: from forty metres nobody sees the steps.
		if (!bGrown && (SproutTurn + Index) % 3 != 0)
		{
			continue;
		}
		TArray<FTransform> Plants = Sprout.Full;
		if (!bGrown)
		{
			const double Size = 0.05 + 0.95 * FoliageSmooth(0.f, 1.f, static_cast<float>(Part));
			for (FTransform& Plant : Plants)
			{
				Plant.SetScale3D(Plant.GetScale3D() * Size);
			}
		}
		Component->BatchUpdateInstancesTransforms(Sprout.First, Plants, true, bGrown, true);
		if (bGrown)
		{
			++Grown;
			Sprouts.RemoveAtSwap(Index);
		}
	}
}

void ABCFoliageManager::DropSprouts(const UInstancedStaticMeshComponent* Component)
{
	Sprouts.RemoveAllSwap([Component](const FSprout& Sprout) { return Sprout.Component.Get() == Component; });
}

int32 ABCFoliageManager::CountWaiting() const
{
	int32 Count = GroundMissing;
	for (const TPair<FIntPoint, FGroundCell>& Pair : GroundCells)
	{
		Count += !Pair.Value.bReady || Pair.Value.Wanted[0] > Pair.Value.Built[0] + 0.01f || Pair.Value.Wanted[1] > Pair.Value.Built[1] + 0.01f || Pair.Value.Wanted[2] > Pair.Value.Built[2] + 0.01f ? 1 : 0;
	}
	for (const TMap<FIntPoint, FSquare>* Squares : { &FarSquares, &NearSquares })
	{
		for (const TPair<FIntPoint, FSquare>& Pair : *Squares)
		{
			Count += Pair.Value.Pending.Num() > 0 ? 1 : 0;
		}
	}
	return Count;
}

void ABCFoliageManager::EmptyCell(FGroundCell& Cell)
{
	for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& Weak : Cell.Components)
	{
		if (UInstancedStaticMeshComponent* Component = Weak.Get())
		{
			DropSprouts(Component);
			Component->ClearInstances();
			Component->UnregisterComponent();
			GroundPool.Add(Component);
		}
	}
	Cell.Components.Reset();
}
