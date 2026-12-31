#pragma once

#include "BCAITypes.h"
#include "BCLaneGraph.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCTrafficSubsystem.generated.h"

class ABCNPCCharacter;
class ABCPopulationBubble;
class ABCTrafficVisual;
class UBCPopulationAsset;
struct FBCAIPlayer;

/** What a picture and the real car it turns into must have in common, on every machine. */
namespace BCTraffic
{
	inline uint32 DriverSeed(int32 CarId) { return (BCAI::Hash(static_cast<uint32>(CarId), 41) & 0x7FFFFFFFu) | 1u; }
	inline FName DriverLook(int32 CarId, FName Model) { return BCAI::Hash01(static_cast<uint32>(CarId), 5) < 0.2f ? FName(TEXT("woman_town")) : Model.ToString().Contains(TEXT("truck")) ? FName(TEXT("worker")) : FName(TEXT("man_town")); }
	inline float DirtOf(uint8 Paint) { return BCAI::HashRange(Paint, 3, 0.15f, 0.65f); }
}

/** A car as it is now on this machine, whoever worked it out. */
struct FBCCarView
{
	int32 Key = 0;
	int32 Model = 0;
	uint8 Paint = 0;
	uint8 Flags = 0;
	bool bParked = false;
	float Speed = 0.f;
	/** On the road surface, X forward. */
	FTransform Transform;
};

/**
 * Cars that drive by. The server drives them along the lane graph with a few numbers each; every player is sent the ones nearby and
 * draws them locally. As soon as somebody could touch, stop, steal or shoot one, it becomes a real vehicle with a real driver.
 */
UCLASS()
class BCAI_API UBCTrafficSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
	/** Every car that should be seen on this computer is drawn. */
	bool IsDrawn() const { return bDrawn; }
	virtual TStatId GetStatId() const override;

	void SetWeather(float InRain, float InDust) { Rain = InRain; Dust = InDust; }
	void CloseRoad(const FVector& Position, float Radius, float Seconds);
	/** See IBCAIService. */
	/** Server. The first moving picture of a car on a line becomes real. */
	APawn* PromoteOnRay(const FVector& Start, const FVector& End);
	void KeepParkingFree(const FVector& Position, float Radius, float Seconds, const TArray<TObjectPtr<APlayerState>>& Watching);
	/** Shots and blasts: drivers put their foot down. */
	void Frighten(const FVector& Position, float Radius);

	void GetTraffic(const FVector& Position, float Radius, TArray<FBCAITrafficCar>& Out) const;

	/** Paint with alpha 0 lets the vehicle module choose. */
	APawn* SpawnDrivenVehicle(FName Model, const FTransform& Transform, const FBCAISpawn& Driver, FColor Paint = FColor(0, 0, 0, 0), float Dirt = 0.25f);
	bool DriveTo(APawn* Vehicle, const FVector& Destination, AActor* Chase, float Speed, bool bSiren);
	void StopDriving(APawn* Vehicle);

private:
	enum class EMode : uint8 { Drive, PullOver, Broken };

	/** Server. */
	struct FCar
	{
		uint16 Id = 0;
		int32 Model = 0;
		uint8 Paint = 0;
		uint32 Seed = 0;
		int32 Lane = INDEX_NONE;
		int32 NextLane = INDEX_NONE;
		float Distance = 0.f;
		float Speed = 0.f;
		float Lateral = 0.f;
		/** Going round something: how far to the left of the lane, negative. 0 when not. */
		float Pass = 0.f;
		/** Until it is out far enough it only creeps, cm/s. */
		float PassSpeed = 0.f;
		float HalfLength = 210.f;
		/** This driver's own idea of the speed limit. */
		float Pace = 1.f;
		float TopSpeed = 2400.f;
		EMode Mode = EMode::Drive;
		float ModeUntil = 0.f;
		float ScaredUntil = 0.f;
		float StoppedFor = 0.f;
		float HornUntil = 0.f;
		int32 Reserved = INDEX_NONE;	// junction
		uint8 Flags = 0;
		float ObstacleGap = 1.0e6f;
		float Wet = 0.f;
		float Soil = 0.f;
	};
	/** Server: the computer at the wheel of a real vehicle. */
	struct FDriver
	{
		TWeakObjectPtr<APawn> Vehicle;
		TWeakObjectPtr<ABCNPCCharacter> Person;
		TWeakObjectPtr<AActor> Chase;
		FVector Destination = FVector::ZeroVector;
		TArray<int32> Route;
		int32 Step = 0;
		float Speed = 1200.f;
		float NextPlan = 0.f;
		float StuckFor = 0.f;
		float ReverseUntil = 0.f;
		bool bSiren = false;
		/** Came from the ambient traffic and may return to it. */
		bool bAmbient = false;
		/** What it was as a picture, and will be again: number, colour, temper. */
		uint16 Id = 0;
		uint8 Paint = 0;
		float Pace = 1.f;
		float ScaredUntil = 0.f;
		float HornUntil = 0.f;
		float NextHorn = 0.f;
		bool bArrived = false;
		/** Not back to a picture before this: near the edge it went to and fro ten times a second. */
		float RealUntil = 0.f;
	};
	struct FClosure
	{
		FVector Position;
		float Radius;
		float Until;
	};
	struct FReservation
	{
		uint16 Car;
		int32 Turn;
	};
	struct FObstacle
	{
		FVector Position;
		FVector Velocity;
		float Radius;
		/** Weak: the list is up to a tenth of a second old, and passers-by come and go. */
		TWeakObjectPtr<const AActor> Actor;
		/** Something long: from its middle to the middle of the round end. Zero for a circle. */
		FVector Axis = FVector::ZeroVector;
	};
	/** Whether a vehicle that stands still stands near a road. Asked again only when it has moved. */
	struct FStanding
	{
		FVector At;
		bool bNearRoad;
	};

	bool IsServer() const;
	float Now() const;

	// Server
	void ReadWeather(const TArray<FBCAIPlayer>& Players);
	void Populate(const TArray<FBCAIPlayer>& Players);
	bool AddCar(int32 Lane, float Distance);
	void RemoveCar(int32 Index);
	void Drive(float DeltaTime);
	int32 ChooseNext(const FCar& Car) const;
	bool MayCross(FCar& Car);
	bool TurnsConflict(int32 A, int32 B);
	void Release(FCar& Car);
	void GatherObstacles();
	/** Lane: the one it drives in. What stands beside that is not in the way, even when the nose points at it for a moment. */
	float FindGap(const FVector& Position, const FVector& Direction, float HalfLength, float Reach, const AActor* Self, const FObstacle** OutBlocker = nullptr, const FBCPath* Lane = nullptr) const;
	/** The same for the cars that are only pictures, for a real one that comes up behind them. */
	float FindGapToPictures(const FVector& Position, const FVector& Direction, float HalfLength, float Reach) const;
	/** And for passers-by without a body of their own. */
	float FindGapToCrowd(const FVector& Position, const FVector& Forward, float HalfLength, float Reach) const;
	/** Free kerb beside and before this car. */
	bool CanPullOver(const FCar& Car) const;
	/** Seconds that a driver waits behind this before going round it, negative for never. */
	float PatienceWith(const FObstacle& Thing, const FVector& Forward) const;
	/** Room to go round: nothing standing within Near, nobody driving within Far. */
	bool IsWayFree(const FVector& Position, const FVector& Forward, float Near, float Far, const FCar* Me, const AActor* Self) const;
	void PlanPass(FCar& Car, const FVector& Middle, const FVector& Forward, float Reach) const;
	bool IsClosed(int32 Lane) const;
	void MakeReal(const TArray<FBCAIPlayer>& Players);
	bool WantsReal(const FBCAIPlayer& Player, const FVector& Position, const FVector& Direction, float CarSpeed) const;
	/** The real car, or null when it stays a picture. */
	APawn* PromoteCar(int32 Index);
	/** Real cars of the traffic and at the kerb, counted ten times a second. */
	int32 RealNear = 0;
	void PromoteParked(int32 Spot);
	/** Some other car stands where one is parked in the plan. */
	bool IsSpotBlocked(const FTransform& Spot) const;
	void ReturnParked(const TArray<FBCAIPlayer>& Players);
	void UpdateDrivers(float DeltaTime);
	void SendCars(const TArray<FBCAIPlayer>& Players);
	float GetDensity(const FVector& Position) const;

	// Everywhere there is a screen
	void GatherViews(TArray<FBCCarView>& Out);
	void UpdateVisuals(float DeltaTime);
	bool bDrawn = false;
	void PoseOnLane(int32 Lane, int32 NextLane, float Distance, float Lateral, float HalfLength, FTransform& Out) const;
	static bool Extrapolate(const TArray<FBCLane>& Lanes, int32& Lane, int32& NextLane, float& Distance);

	UBCPopulationAsset* GetAsset() const;
	const UBCLaneGraphSubsystem* GetGraph() const;

	UPROPERTY(Transient) TMap<int32, TObjectPtr<ABCTrafficVisual>> Visuals;
	UPROPERTY(Transient) TArray<TObjectPtr<ABCTrafficVisual>> Pool;

	/** What was drawn last. */
	TArray<FBCCarView> Shown;
	TArray<FCar> Cars;
	TArray<FDriver> Drivers;
	TArray<FClosure> Closures;
	TArray<FObstacle> Obstacles;
	TMap<TWeakObjectPtr<const APawn>, FStanding> Standing;
	TMap<int32, TArray<FReservation>> Junctions;
	TMap<uint64, bool> Conflicts;
	/** Parking spots whose car is real now. */
	TMap<int32, TWeakObjectPtr<APawn>> RealParked;
	TMap<int32, float> TakenUntil;
	TArray<int32> NearParking;
	/** Server: parking spots within reach of any player, looked up twice a second. */
	TArray<int32> WatchedParking;
	float WatchedTimer = 0.f;
	TWeakObjectPtr<ABCPopulationBubble> LocalBubble;
	uint16 NextId = 1;
	float SpawnTimer = 0.f;
	float ObstacleTimer = 0.f;
	float RealTimer = 0.f;
	float SendTimer = 0.f;
	float ParkingTimer = 0.f;
	float DriverTimer = 0.f;
	float DriverElapsed = 0.f;
	float Rain = 0.f;
	float Dust = 0.f;
	float WeatherTimer = 0.f;
	bool bNight = false;
	bool bFirstFill = true;
};
