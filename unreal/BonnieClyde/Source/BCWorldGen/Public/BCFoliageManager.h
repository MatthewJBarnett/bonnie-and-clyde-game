#pragma once

#include "Interfaces/BCWorldGenInterface.h"
#include "GameFramework/Actor.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "Tasks/Task.h"
#include "BCFoliageManager.generated.h"

class ABCFoliageManager;
class FBCWorldData;
class UBCFoliageSet;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FBCPlant;

/** A plant that was knocked down. Its number is its place in trees.bin, which is the same on every machine. */
USTRUCT()
struct FBCFelledItem : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() int32 Plant = INDEX_NONE;
	/** Which way it fell, 256 steps to the circle. */
	UPROPERTY() uint8 Yaw = 0;
	/** Server time of the fall in seconds. Late joiners see it lying, not falling. */
	UPROPERTY() float Time = 0.f;

	void PostReplicatedAdd(const struct FBCFelledArray& Array);
	void PreReplicatedRemove(const struct FBCFelledArray& Array);
};

USTRUCT()
struct FBCFelledArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCFelledItem> Items;
	UPROPERTY(Transient, NotReplicated) TObjectPtr<ABCFoliageManager> Owner = nullptr;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Params)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBCFelledItem, FBCFelledArray>(Items, Params, *this);
	}
};

template <>
struct TStructOpsTypeTraits<FBCFelledArray> : public TStructOpsTypeTraitsBase2<FBCFelledArray>
{
	enum { WithNetDeltaSerializer = true };
};

/**
 * Grows everything in trees.bin and the ground cover of scatter.json. One stands in the map, always loaded.
 * Every machine builds the same plants from the same files. Only what was knocked down travels over the network.
 *
 * Trees and big rocks are always there, in 512 m squares. Bushes, logs and stumps exist within 450 m of a camera. Grass, crops and litter exist
 * within about 90 m of a camera and are made on worker threads. Collision exists within 130 m of players, on the server round every player.
 */
UCLASS(NotBlueprintable)
class BCWORLDGEN_API ABCFoliageManager : public AActor
{
	GENERATED_BODY()

public:
	ABCFoliageManager();

	UPROPERTY(EditAnywhere, Category = "BC") TObjectPtr<UBCFoliageSet> Foliage;
	/** A map that is only a part of the world: nothing grows outside of it. Both zero: everywhere. */
	UPROPERTY(EditAnywhere, Category = "BC") FVector2D RegionMin = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, Category = "BC") FVector2D RegionMax = FVector2D::ZeroVector;

	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server. Cause may be null. */
	int32 FellInCircle(const FVector& Origin, float Radius, AActor* Cause);
	TArray<FBCFelledPlant> GetFelled() const;
	/** Server. */
	void RestoreFelled(const TArray<FBCFelledPlant>& Plants);
	/** 0 to 1: how well a bush at this spot hides a crouching person. */
	float GetBushCover(const FVector2D& Location) const;

	/** Squares of grass, bushes and trees that are not made yet. */
	int32 CountWaiting() const;

	void OnFelled(const FBCFelledItem& Item);
	void OnRegrown(const FBCFelledItem& Item);

private:
	struct FPlantRef
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Component;
		int32 Instance = INDEX_NONE;
	};

	/** Instances of one mesh, waiting to become a component. */
	struct FBatch
	{
		UStaticMesh* Mesh = nullptr;
		int32 Species = 0;
		TArray<int32> Plants;
	};

	/** A square of plants. Far squares are never unloaded. */
	struct FSquare
	{
		TArray<FBatch> Pending;
		TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Components;
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Fallen;
		bool bFar = false;
	};

	struct FGroundBatch
	{
		int32 Mesh = INDEX_NONE;
		/** Stands in rows on a field. */
		bool bCrop = false;
		/** In random order, so that any first part of it is an even, thinner cover. */
		TArray<FTransform> Transforms;
	};
	typedef TArray<FGroundBatch> FGroundResult;

	struct FGroundCell
	{
		UE::Tasks::TTask<TSharedPtr<FGroundResult>> Task;
		TSharedPtr<FGroundResult> Result;
		/** Plants of the cell taller than this cast shadows; -1: as they were made. */
		float ShadowFrom = -1.f;
		TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Components;
		TArray<int32> Shown;
		/** Share of the plants that is wanted, and that is there: low plants, tall ones, crops. */
		float Wanted[3] = { 0.f, 0.f, 0.f };
		float Built[3] = { 0.f, 0.f, 0.f };
		bool bReady = false;
	};

	/** What the worker threads need to know about meshes: for each class and item, the meshes to choose from. */
	struct FGroundPalette
	{
		TArray<TArray<TArray<int32>>> Items;
	};

	/** Plants of the ground that came while somebody may be looking. They start small and grow to their size. */
	struct FSprout
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Component;
		int32 First = 0;
		TArray<FTransform> Full;
		double Born = 0.0;
	};

	struct FTopple
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		FTransform Standing;
		FVector Axis = FVector::RightVector;
		float Angle = 0.05f;
		float Speed = 0.12f;
		float Rest = 1.5f;
	};

	static constexpr int32 FarTiles = 8;
	static constexpr int32 NearTiles = 2;

	bool InRegion(double X, double Y) const { return RegionMax.X <= RegionMin.X || (X >= RegionMin.X && X <= RegionMax.X && Y >= RegionMin.Y && Y <= RegionMax.Y); }
	bool IsFarSpecies(int32 Species) const;
	UStaticMesh* MeshOf(const FBCPlant& Plant) const;
	FTransform TransformOf(int32 Index) const;
	const FBCFelledItem* FindFelled(int32 Plant) const;
	FTransform FelledTransform(int32 Plant, uint8 Yaw) const;

	void GatherSquare(FSquare& Square, const FIntPoint& Key, int32 TilesPerSquare, bool bFar) const;
	/** Makes one component. False when nothing is waiting. */
	bool BuildOne(FSquare& Square);
	void DropSquare(FSquare& Square);
	UStaticMeshComponent* AddFallen(int32 Plant, uint8 Yaw, bool bFalling);
	void ApplyFelled(int32 Plant, uint8 Yaw, bool bFelled);

	void GetCameras(TArray<FVector>& Out) const;
	void GetPlayers(TArray<FVector>& Out) const;
	void UpdatePlants(const TArray<FVector>& Cameras);
	/** At most two new squares a call for each player, the nearest first; all of them for somebody who has just arrived. */
	void UpdateCollision(const TArray<FVector>& Players);
	void BuildCollisionTile(const FIntPoint& Key);
	void UpdateGround(const TArray<FVector>& Cameras);
	void UpdateTopples(float DeltaSeconds);
	void ServerSweep();

	UInstancedStaticMeshComponent* NewInstances(UStaticMesh* Mesh);
	UInstancedStaticMeshComponent* TakeGroundComponent(UStaticMesh* Mesh, float ShadowFrom);
	/** Gives the components of a cell back to the pool. */
	void EmptyCell(FGroundCell& Cell);

	static TSharedPtr<FGroundResult> GrowCell(const TSharedRef<const FBCWorldData, ESPMode::ThreadSafe>& InData, const TSharedRef<const FGroundPalette, ESPMode::ThreadSafe>& InPalette, FIntPoint Key, int32 MeshCount, double Side);

	UPROPERTY(Replicated) FBCFelledArray Felled;

	/** Keeps every mesh loaded and alive. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> GroundMeshes;

	TSharedPtr<const FBCWorldData, ESPMode::ThreadSafe> Data;
	TSharedPtr<const FGroundPalette, ESPMode::ThreadSafe> Palette;
	TMap<FIntPoint, FSquare> FarSquares;
	TMap<FIntPoint, FSquare> NearSquares;
	TMap<FIntPoint, FGroundCell> GroundCells;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> GroundPool;
	TMap<FIntPoint, TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>> CollisionTiles;
	/** Where the drawn instance of a plant that can fall is. */
	TMap<int32, FPlantRef> Drawn;
	/** The same for its collision. */
	TMap<int32, FPlantRef> Solid;
	/** Plants that are down, for quick questions. */
	TMap<int32, uint8> Down;
	TArray<FTopple> Topples;
	TMap<TWeakObjectPtr<AActor>, bool> Outside;
	float SinceSlow = 0.f;
	/** What bc.Trees.WindDistance said when the trees were told. */
	int32 WindTold = 0;
	/** Side of a square of grass, cm: bc.GroundCover.Cell. */
	double CellSize = 4000.0;
	/** Squares of grass in reach that nobody works on yet. */
	int32 GroundMissing = 0;
	TArray<FSprout> Sprouts;
	uint32 SproutTurn = 0;
	/** Where the cameras were at the last update, and how fast they go: grass is made for where one will be. */
	TArray<FVector> GroundCameras;
	TArray<FVector> GroundSpeeds;
	double GroundTime = 0.0;
	void GrowSprouts();
	void DropSprouts(const UInstancedStaticMeshComponent* Component);
	float SinceSweep = 0.f;
	float SinceEdge = 0.f;
};
