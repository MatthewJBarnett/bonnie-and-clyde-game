#pragma once

#include "CoreMinimal.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCWorldGenInterface.generated.h"

/**
 * The map as data, for other modules: ground height, water, roads, lots, tunnels, plants. Get it with UBCWorldMapBase::Get(this).
 * Every machine loads the same files, so nothing here is replicated except plants that were knocked down.
 * Queries cost microseconds, need no loaded level and work anywhere on the map, on the server and on clients. Units: cm, Unreal axes.
 * The files themselves are described in docs/unreal/worldgen.md.
 */

UENUM(BlueprintType)
enum class EBCRoadClass : uint8 { Highway, Road, Dirt, Street, Alley };

/** What a wheel, a foot or a bullet meets on open ground. */
UENUM(BlueprintType)
enum class EBCGround : uint8 { Grass, Dirt, Mud, Sand, Gravel, Rock, Asphalt, Brick, Concrete, Water };

USTRUCT(BlueprintType)
struct BCCORE_API FBCWaterSample
{
	GENERATED_BODY()

	/** River or lake id. */
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Id;
	/** World Z of the calm surface. */
	UPROPERTY(BlueprintReadOnly, Category = "World") float SurfaceZ = 0.f;
	/** Ground to surface. */
	UPROPERTY(BlueprintReadOnly, Category = "World") float Depth = 0.f;
	/** Current, cm/s. */
	UPROPERTY(BlueprintReadOnly, Category = "World") FVector Flow = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct BCCORE_API FBCRoadPoint
{
	GENERATED_BODY()

	/** Index into the edges of network.json. */
	UPROPERTY(BlueprintReadOnly, Category = "World") int32 Edge = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "World") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "World") EBCRoadClass Class = EBCRoadClass::Road;
	/** On the middle of the road. */
	UPROPERTY(BlueprintReadOnly, Category = "World") FVector Position = FVector::ZeroVector;
	/** From node a to node b. */
	UPROPERTY(BlueprintReadOnly, Category = "World") FVector Direction = FVector::ForwardVector;
	UPROPERTY(BlueprintReadOnly, Category = "World") float HalfWidth = 0.f;
	/** From the point that was asked about to Position, on the plane. */
	UPROPERTY(BlueprintReadOnly, Category = "World") float Distance = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "World") float SpeedMph = 0.f;
};

/** One entry of lots.json. Yaw is where the front faces. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLot
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "World") FName Id;
	/** None unless it is a named place. */
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Location;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Town;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName District;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Zone;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Kind;
	UPROPERTY(BlueprintReadOnly, Category = "World") FString Street;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Edge;
	UPROPERTY(BlueprintReadOnly, Category = "World") FVector Position = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "World") FVector Front = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "World") float Yaw = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "World") float Width = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "World") float Depth = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "World") int32 Floors = 1;
	UPROPERTY(BlueprintReadOnly, Category = "World") bool bCorner = false;
};

/** A storm drain, mine or cave. Points are on the floor. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCTunnel
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "World") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "World") FName Kind;
	UPROPERTY(BlueprintReadOnly, Category = "World") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "World") float HalfWidth = 150.f;
	UPROPERTY(BlueprintReadOnly, Category = "World") float Height = 250.f;
	UPROPERTY(BlueprintReadOnly, Category = "World") TArray<FVector> Points;
	/** Ways in, on the tunnel floor: open mouths, cellars, manholes. */
	UPROPERTY(BlueprintReadOnly, Category = "World") TArray<FVector> Entrances;
	/** The same ways in, where one stands above ground. */
	UPROPERTY(BlueprintReadOnly, Category = "World") TArray<FVector> Tops;
};

/** Plants on the ground for good, small enough to save and to send. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCFelledPlant
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "World") int32 Plant = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category = "World") float Yaw = 0.f;
};

UCLASS(Abstract)
class BCCORE_API UBCWorldMapBase : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null on test maps, which are not the world the data describes: see BCTestMap.h. */
	static UBCWorldMapBase* Get(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		UBCWorldMapBase* Map = World ? World->GetSubsystem<UBCWorldMapBase>() : nullptr;
		return Map && !Map->bOtherMap ? Map : nullptr;
	}

	virtual void Initialize(FSubsystemCollectionBase& Collection) override
	{
		Super::Initialize(Collection);
		bOtherMap = BCTestMap::Is(GetWorld());
	}

	/** False if Content/Data/World is missing. Everything below then returns empty answers. */
	virtual bool IsReady() const PURE_VIRTUAL(UBCWorldMapBase::IsReady, return false;);

	// ---- Any machine.
	/** Landscape height. Bridges, floors and tunnels are not part of it. */
	virtual float GetGroundHeight(double X, double Y) const PURE_VIRTUAL(UBCWorldMapBase::GetGroundHeight, return 0.f;);
	virtual FVector GetGroundNormal(double X, double Y) const PURE_VIRTUAL(UBCWorldMapBase::GetGroundNormal, return FVector::UpVector;);
	/** Roads and pavements count. */
	virtual EBCGround GetGround(double X, double Y) const PURE_VIRTUAL(UBCWorldMapBase::GetGround, return EBCGround::Dirt;);
	/** Tall crops, reeds and woods: 0 open to 1 hidden when crouched. For the eyes of the law. */
	virtual float GetConcealment(double X, double Y) const PURE_VIRTUAL(UBCWorldMapBase::GetConcealment, return 0.f;);
	/** False on dry land. Location.Z is ignored: compare it with SurfaceZ. */
	virtual bool GetWater(const FVector& Location, FBCWaterSample& Out) const PURE_VIRTUAL(UBCWorldMapBase::GetWater, return false;);
	/** False when no road is that close. */
	virtual bool FindNearestRoad(const FVector& Location, float MaxDistance, FBCRoadPoint& Out) const PURE_VIRTUAL(UBCWorldMapBase::FindNearestRoad, return false;);
	/** Shortest drive along the roads, fast roads preferred. Out starts and ends on a road, about 4 m apart. */
	virtual bool FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const PURE_VIRTUAL(UBCWorldMapBase::FindRoute, return false;);
	virtual const TArray<FBCLot>& GetLots() const PURE_VIRTUAL(UBCWorldMapBase::GetLots, static TArray<FBCLot> None; return None;);
	virtual const FBCLot* FindLot(FName IdOrLocation) const PURE_VIRTUAL(UBCWorldMapBase::FindLot, return nullptr;);
	virtual const FBCLot* FindLotAt(const FVector& Location) const PURE_VIRTUAL(UBCWorldMapBase::FindLotAt, return nullptr;);
	virtual const TArray<FBCTunnel>& GetTunnels() const PURE_VIRTUAL(UBCWorldMapBase::GetTunnels, static TArray<FBCTunnel> None; return None;);
	/** The tunnel this point is inside, or null. Weather, sky light and police radio stop there. */
	virtual const FBCTunnel* FindTunnelAt(const FVector& Location) const PURE_VIRTUAL(UBCWorldMapBase::FindTunnelAt, return nullptr;);
	/** Inside the 4.4 km playfield. Past it the land goes on for 300 m, then an invisible wall. */
	/** Squares of grass and trees round the camera that are still being made. 0: all there. */
	virtual int32 GetPlantsWaiting() const { return 0; }
	virtual bool IsInPlayfield(const FVector& Location) const PURE_VIRTUAL(UBCWorldMapBase::IsInPlayfield, return true;);

	// ---- Server. Clients see the result.
	/** Knocks down bushes and thin trees in a circle. They fall away from Origin. Returns how many. */
	virtual int32 FellPlants(const FVector& Origin, float Radius) PURE_VIRTUAL(UBCWorldMapBase::FellPlants, return 0;);
	/** For the save file. */
	virtual TArray<FBCFelledPlant> GetFelledPlants() const PURE_VIRTUAL(UBCWorldMapBase::GetFelledPlants, return TArray<FBCFelledPlant>(););
	virtual void SetFelledPlants(const TArray<FBCFelledPlant>& Plants) PURE_VIRTUAL(UBCWorldMapBase::SetFelledPlants, );

private:
	bool bOtherMap = false;
};
