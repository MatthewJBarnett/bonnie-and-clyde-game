#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCWorldGenInterface.h"

class FJsonObject;

BCWORLDGEN_API DECLARE_LOG_CATEGORY_EXTERN(LogBCWorldGen, Log, All);

/** A grid from Content/Data/World/<name>.bcz in landscape order: index = ix + iy * Width, ix north, iy east. */
struct BCWORLDGEN_API FBCGrid
{
	int32 Width = 0;
	int32 Height = 0;
	int32 BytesPerSample = 0;
	TArray<uint8> Bytes;

	bool Load(const FString& Name);
	bool IsValid() const { return Bytes.Num() > 0; }
	FORCEINLINE uint8 At8(int32 X, int32 Y) const { return Bytes[X + Y * Width]; }
	FORCEINLINE uint16 At16(int32 X, int32 Y) const { return reinterpret_cast<const uint16*>(Bytes.GetData())[X + Y * Width]; }
};

/** One record of trees.bin. */
struct FBCPlant
{
	float X;
	float Y;
	uint16 Height;
	uint8 Species;
	uint8 Variant;
	uint8 Yaw;
	uint8 Scale;
	uint8 Tilt;
	uint8 Seed;

	FVector GetPosition() const { return FVector(X, Y, Height * (100.0 / 256.0)); }
	float GetScale() const { return Scale * 0.01f; }
	float GetYaw() const { return Yaw * (360.f / 256.f); }
};
static_assert(sizeof(FBCPlant) == 16, "trees.bin records are 16 bytes");

struct FBCRoadEdgeData
{
	FName Id;
	FString Name;
	FString Surface;
	FName Town;
	EBCRoadClass Class = EBCRoadClass::Road;
	int32 A = INDEX_NONE;
	int32 B = INDEX_NONE;
	float Half = 300.f;
	float Walk = 0.f;
	float SpeedMph = 25.f;
	TArray<FVector> Points;
	float Length = 0.f;
};

struct FBCRoadNodeData
{
	FVector Position = FVector::ZeroVector;
	FName Place;
	TArray<int32, TInlineAllocator<4>> Edges;
};

struct FBCRailData
{
	FName Id;
	TArray<FVector> Points;
	TArray<TPair<FName, float>> Stations;
};

struct FBCRiverData
{
	FName Id;
	FString Name;
	FName Color;
	bool bDry = false;
	TArray<FVector> Points;
	TArray<float> Half;
	TArray<float> Depth;
	TArray<float> Speed;
};

struct FBCLakeData
{
	FName Id;
	FString Name;
	FName Color;
	bool bSwamp = false;
	float Level = 0.f;
	float Depth = 0.f;
	TArray<FVector> Points;
	FBox2D Bounds = FBox2D(ForceInit);
};

/** Fences, footpaths and levees. */
struct FBCLineData
{
	FName Id;
	FName Kind;
	float Half = 0.f;
	TArray<FVector> Points;
};

struct FBCBridgeData
{
	FName Id;
	FName Type;
	/** Every road that runs over it. */
	TArray<FName> Edges;
	FName Rail;
	float Half = 300.f;
	/** Water below. */
	float WaterZ = 0.f;
	TArray<FVector> Points;
};

struct FBCCrossingData
{
	FVector Position = FVector::ZeroVector;
	float Yaw = 0.f;
	FName Edge;
	FName Rail;
};

struct FBCPortalData
{
	FName Type;
	FVector Position = FVector::ZeroVector;
	FVector Top = FVector::ZeroVector;
	float Yaw = 0.f;
};

struct FBCTunnelData
{
	FBCTunnel Info;
	FName Joins;
	TArray<FBCPortalData> Portals;
	/** Bottom and top of each ladder. */
	TArray<TPair<FVector, FVector>> Ladders;
	/** Middle of the floor and radius. */
	TArray<TPair<FVector, float>> Chambers;
};

struct FBCPlantSpecies
{
	FName Id;
	TArray<FString> Models;
	/** Radius of the trunk at scale 1, cm. 0 for bushes. */
	float Trunk = 0.f;
	/** 0: seen from anywhere. Else plants exist only this close to a player. */
	float Cull = 0.f;
	float Sink = 0.f;
	float Tilt = 0.f;
	bool bCanFall = false;
	/** Collides with its own shape: rocks and logs. */
	bool bSolid = false;
};

struct FBCGroundItem
{
	FName Model;
	float PerSquareMetre = 0.f;
	float MinScale = 1.f;
	float MaxScale = 1.f;
	float Patch = 0.f;
	float Rows = 0.f;
	float Tilt = 0.f;
};

struct FBCGroundMix
{
	FName Id;
	TArray<FBCGroundItem> Items;
};

/**
 * Everything in Content/Data/World, read once and shared by every world in the process: server and clients in one editor use the same copy.
 * Read only after loading, so worker threads may use it freely while they hold the shared pointer.
 */
class BCWORLDGEN_API FBCWorldData
{
public:
	/** Loads on first use (about a second), on the game thread. Never null, but IsValid is false when files are missing. */
	static TSharedRef<const FBCWorldData, ESPMode::ThreadSafe> Get();
	/** Drops the shared copy so that the next Get reads the files again. For the editor. */
	static void Reload();

	static constexpr int32 GridSize = 5041;
	/** Unreal X and Y of sample 0. */
	static constexpr double Origin = -252000.0;
	static constexpr double PlayHalf = 220000.0;
	/** Added to a crop's cover class when its rows run east and west. */
	static constexpr uint8 RowsEastWest = 64;

	bool IsValid() const { return bValid; }

	float HeightAt(double X, double Y) const;
	FVector NormalAt(double X, double Y) const;
	/** Cover class with the row bit still in it. */
	uint8 CoverAt(double X, double Y) const;
	bool WaterAt(double X, double Y, FBCWaterSample& Out) const;
	bool NearestRoad(const FVector& Location, float MaxDistance, FBCRoadPoint& Out) const;
	int32 FindEdge(FName Id) const;
	int32 CoverClass(FName Id) const;

	TArray<FBCRoadNodeData> Nodes;
	TArray<FBCRoadEdgeData> Edges;
	TArray<FBCRailData> Rail;
	TArray<FBCRiverData> Rivers;
	TArray<FBCLineData> Paths;
	TArray<FBCLineData> Fences;
	TArray<FBCLot> Lots;
	TArray<FBCBridgeData> Bridges;
	TArray<FBCLineData> Levees;
	TArray<FBCCrossingData> Crossings;
	TArray<FBCTunnelData> Tunnels;
	TArray<FBCTunnel> TunnelInfos;
	TArray<FBCLakeData> Lakes;
	TArray<FBCPlantSpecies> Species;
	TArray<FBCGroundMix> Ground;

	TArray<FBCPlant> Plants;
	/** Plants of tile t are TileStart[t] to TileStart[t + 1] - 1; t = tx + ty * TilesPerSide, tx north. */
	TArray<int32> TileStart;
	int32 TileSize = 6400;
	int32 TilesPerSide = 0;

	FBCGrid HeightGrid;
	FBCGrid CoverGrid;

private:
	/** A stretch of road or river filed under the 64 m cells it touches. */
	struct FSegment
	{
		int32 Line;
		int32 Point;
	};
	static constexpr double CellSize = 6400.0;
	static FIntPoint CellOf(double X, double Y) { return FIntPoint(FMath::FloorToInt32(X / CellSize), FMath::FloorToInt32(Y / CellSize)); }
	static void AddSegment(TMap<FIntPoint, TArray<FSegment>>& Cells, const FVector& From, const FVector& To, float Reach, int32 Line, int32 Point);

	void Load();
	bool LoadNetwork();
	bool LoadLots();
	bool LoadStructures();
	bool LoadScatter();
	bool LoadPlants();

	TMap<FIntPoint, TArray<FSegment>> RoadCells;
	TMap<FIntPoint, TArray<FSegment>> RiverCells;
	TMap<FName, int32> EdgeIndex;
	bool bValid = false;

	friend struct FBCWorldDataHolder;
};
