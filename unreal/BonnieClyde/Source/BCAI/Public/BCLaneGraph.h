#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCLaneGraph.generated.h"

/** A line with distances along it. */
struct FBCPath
{
	TArray<FVector> Points;
	TArray<float> Distances;
	float Length = 0.f;

	void Finish();
	/** Position and direction at a distance, clamped to the ends. */
	void Sample(float Distance, FVector& OutPosition, FVector& OutDirection) const;
	FVector At(float Distance) const;
	/** Distance along the path closest to Position. */
	float Project(const FVector& Position, float& OutDistanceSquared) const;
	/** The path moved to its right. */
	FBCPath Offset(float Right) const;
	/** The part between two distances. */
	FBCPath Section(float From, float To) const;
};

enum class EBCRoadKind : uint8 { Highway, Street, Road, Dirt };

/** A road between two junctions. */
struct FBCRoadEdge
{
	int32 A = INDEX_NONE;
	int32 B = INDEX_NONE;
	FBCPath Path;
	float Width = 700.f;
	EBCRoadKind Kind = EBCRoadKind::Road;
	/** Index into GetTowns(), or none in the country. */
	int32 Town = INDEX_NONE;
	bool bPavement = false;
	/** Middle of the pavement, or of the verge people walk on, from the middle of the road. */
	float WalkOffset = 0.f;
	/** How high that pavement lies over the middle of the road; 0 where people walk on the ground. */
	float WalkLift = 0.f;
	int32 ForwardLane = INDEX_NONE;
	int32 BackwardLane = INDEX_NONE;
};

struct FBCRoadNode
{
	FVector Position = FVector::ZeroVector;
	TArray<int32, TInlineAllocator<5>> Edges;
	float Radius = 0.f;
	bool IsJunction() const { return Edges.Num() > 2; }
};

/** One direction of a road, or a turn through a junction. Cars keep right. */
struct FBCLane
{
	FBCPath Path;
	float Width = 300.f;
	/** cm/s */
	float SpeedLimit = 1200.f;
	EBCRoadKind Kind = EBCRoadKind::Road;
	/** INDEX_NONE for turns. */
	int32 Edge = INDEX_NONE;
	/** The junction a turn crosses, or the one this lane leads to. */
	int32 Node = INDEX_NONE;
	bool bTurn = false;
	/** Left turns yield to oncoming traffic. -1 left, 0 straight, 1 right. */
	int8 Turn = 0;
	int32 Town = INDEX_NONE;
	TArray<int32, TInlineAllocator<4>> Next;
};

struct FBCWalkLink
{
	int32 A = INDEX_NONE;
	int32 B = INDEX_NONE;
	FBCPath Path;
	bool bCrossing = false;
	int32 Town = INDEX_NONE;
	bool bPavement = false;
};

struct FBCWalkNode
{
	FVector Position = FVector::ZeroVector;
	TArray<int32, TInlineAllocator<4>> Links;
};

enum class EBCDoorKind : uint8 { Home, Work, Shop, Food, Night, Church, Bank, Station, Law, Open, Count };

/** Somewhere people come from and go to. */
struct FBCDoor
{
	FName Location;
	FVector Position = FVector::ZeroVector;
	EBCDoorKind Kind = EBCDoorKind::Home;
	int32 Town = INDEX_NONE;
	int32 Link = INDEX_NONE;
	float LinkDistance = 0.f;
};

/** What somebody does who stays in the street for a while. */
enum class EBCSpotKind : uint8 { Sit, Lean, Talk, Door, Look, Car, Horse };

/** A place to stay: a bench, a wall, the door of a shop, the pavement for two who talk, beside a parked car. */
struct FBCStreetSpot
{
	/** Where it is and how one walks there. */
	FBCDoor Place;
	EBCSpotKind Kind = EBCSpotKind::Look;
	float Yaw = 0.f;
	/** The place of the one they talk to. */
	int32 Mate = INDEX_NONE;
	/** At a rail: what they do there while a horse stands at it. */
	FName Act;
};

struct FBCTown
{
	FName Id;
	FVector Center = FVector::ZeroVector;
	float Radius = 0.f;
	bool bCity = false;
	TArray<int32> Doors;
	TArray<int32> DoorsByKind[static_cast<int32>(EBCDoorKind::Count)];
	float PavementLength = 0.f;
};

struct FBCParkingSpot
{
	FTransform Transform;
	int32 Town = INDEX_NONE;
	uint32 Seed = 0;
};

/**
 * Roads for cars and pavements for people, the same on every machine. Built once from Content/Data/World/network.json
 * and lots.json, else from a Zone Graph that is always loaded, else from the links in world.json. The crowd is a function of time on this graph, so the server and all clients must agree on it.
 */
UCLASS()
class BCAI_API UBCLaneGraphSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	bool IsReady() const { return bReady; }
	/** Equal on machines that built the same graph. */
	uint32 GetChecksum() const { return Checksum; }

	const TArray<FBCLane>& GetLanes() const { return Lanes; }
	const TArray<FBCRoadNode>& GetNodes() const { return Nodes; }
	const TArray<FBCRoadEdge>& GetEdges() const { return Edges; }
	const TArray<FBCWalkLink>& GetWalkLinks() const { return WalkLinks; }
	const TArray<FBCWalkNode>& GetWalkNodes() const { return WalkNodes; }
	const TArray<FBCDoor>& GetDoors() const { return Doors; }
	/** The last entry is the open country and has no centre. */
	const TArray<FBCTown>& GetTowns() const { return Towns; }
	const TArray<FBCParkingSpot>& GetParking() const { return Parking; }
	/** Those without a way to them have no link. */
	const TArray<FBCStreetSpot>& GetSpots() const { return Spots; }

	int32 FindTown(const FVector& Position) const;
	/** Road lanes only, not turns. */
	int32 FindNearestLane(const FVector& Position, float MaxDistance, float& OutDistanceAlong, const FVector* Facing = nullptr) const;
	void FindLanesInRadius(const FVector& Position, float Radius, TArray<int32>& OutLanes) const;
	int32 FindNearestDoor(const FVector& Position, float MaxDistance) const;

	/** Door to door along the pavements. Deterministic. False when there is no way, or it is longer than MaxLength. */
	bool FindWalk(int32 FromDoor, int32 ToDoor, float MaxLength, FBCPath& OutPath) const;
	/** The same between any two places that know their link. */
	bool FindWay(const FBCDoor& From, const FBCDoor& To, float MaxLength, FBCPath& OutPath) const;
	/** Lanes from one to another, turns included. */
	bool FindDrive(int32 FromLane, int32 ToLane, TArray<int32>& OutLanes) const;

	/** Height of the loaded ground below a point; keeps InOut.Z when nothing is loaded there. */
	bool SnapToGround(FVector& InOut) const;

private:
	struct FRawRoad
	{
		FBCPath Path;
		float Width = 700.f;
		EBCRoadKind Kind = EBCRoadKind::Road;
	};

	void LoadTowns();
	bool LoadNetwork();
	void LoadLots();
	bool LoadZoneGraph(TArray<FRawRoad>& OutRoads) const;
	void LoadWorldLinks(TArray<FRawRoad>& OutRoads) const;
	void SplitRoads(TArray<FRawRoad>& Roads);
	int32 FindOrAddNode(const FVector& Position);
	void BuildLanes();
	void BuildWalks();
	void BuildDoors();
	void BuildSpots();
	/** Finds the pavement next to a place. */
	bool Attach(FBCDoor& Door) const;
	void BuildParking();
	void AddDoor(FName Location, const FVector& Position, EBCDoorKind Kind);
	int32 AddWalkNode(const FVector& Position);
	int32 AddWalkLink(int32 A, int32 B, FBCPath&& Path, bool bCrossing, int32 Town, bool bPavement);
	static FIntPoint CellOf(const FVector& Position) { return FIntPoint(FMath::FloorToInt32(Position.X / CellSize), FMath::FloorToInt32(Position.Y / CellSize)); }

	static constexpr double CellSize = 6000.0;

	TArray<FBCLane> Lanes;
	TArray<FBCRoadNode> Nodes;
	TArray<FBCRoadEdge> Edges;
	TArray<FBCWalkLink> WalkLinks;
	TArray<FBCWalkNode> WalkNodes;
	TArray<FBCDoor> Doors;
	TArray<FBCTown> Towns;
	TArray<FBCStreetSpot> Spots;
	TArray<FBCParkingSpot> Parking;
	TArray<FBCDoor> FileDoors;
	TMap<FIntPoint, TArray<int32>> LaneCells;
	TMap<FIntPoint, TArray<int32>> WalkCells;
	TMap<FIntPoint, TArray<int32>> NodeCells;
	uint32 Checksum = 0;
	bool bReady = false;
};
