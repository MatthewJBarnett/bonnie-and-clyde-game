#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "BCTrain.generated.h"

class UBCModelAsset;
class UBoxComponent;
class USpotLightComponent;
class UStaticMeshComponent;
struct FBCRailLine;
struct FStreamableHandle;

/** What the train is made of. Sent once. */
USTRUCT()
struct FBCTrainLayout
{
	GENERATED_BODY()

	/** Index into the railway lines of network.json. */
	UPROPERTY() uint8 Line = 0;
	/** Front to back: locomotive, tender, cars. */
	UPROPERTY() TArray<FName> Cars;
	UPROPERTY() int32 Seed = 0;
};

/**
 * How it moves, from one moment on. Every machine works out the place of the train from this and the server's clock, so it is sent only when the
 * regulator or the brake changes, and a late joiner has everything.
 */
USTRUCT()
struct FBCTrainMotion
{
	GENERATED_BODY()

	/** Server world time. */
	UPROPERTY() double Since = 0.0;
	/** Front coupler, centimetres along the line. */
	UPROPERTY() double Place = 0.0;
	/** cm/s, negative when it backs up. */
	UPROPERTY() float Speed = 0.f;
	/** The speed it is changing to, and how fast. */
	UPROPERTY() float Goal = 0.f;
	UPROPERTY() float Accel = 30.f;
	/** Bit 0 whistle, bit 1 stopped by somebody, bit 2 brakes on. */
	UPROPERTY() uint8 Bits = 0;

	void At(double Time, double& OutPlace, float& OutSpeed) const;
};

/**
 * A steam train. The cars are moving ground: floors, walls and roofs are default subobjects, so character movement keeps people on them on every
 * machine, and a move made on a car is compared with the server relative to that car. Between termini it runs ahead one way and backs up the other.
 */
UCLASS()
class BCVEHICLES_API ABCTrain : public AActor, public IBCTrainInterface
{
	GENERATED_BODY()

public:
	ABCTrain();

	static constexpr int32 MaxCars = 10;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual FVector GetVelocity() const override;

	/** Server, before FinishSpawning. */
	void InitTrain(int32 Line, bool bPassengers, int32 Count, int32 Seed);
	/** Server, for saved games: line, place, next station, direction. It stands still for a while after loading, so that riders find the floor under their feet. */
	FString WriteRecord() const;
	bool ReadRecord(const FString& Text);

	// ---- IBCTrainInterface
	virtual float GetTrainSpeed() const override { return ShownSpeed; }
	virtual int32 GetNumCars() const override { return Layout.Cars.Num(); }
	virtual FName GetCarModel(int32 Car) const override;
	virtual FTransform GetCarTransform(int32 Car) const override;
	virtual FTransform GetFloorTransform(int32 Car) const override;
	virtual int32 FindCarOf(const AActor* Actor) const override;
	virtual float GetSecondsTo(const FVector& Location) const override;
	virtual void Hold(float Seconds) override;
	virtual void Release() override;
	virtual void SetRegulator(APawn* By, float Regulator) override;
	virtual void SetWhistle(bool bOn) override;

protected:
	/** One per car: where it stands. Everything of the car hangs on it. */
	UPROPERTY(VisibleAnywhere, Category = "Train") TArray<TObjectPtr<USceneComponent>> CarRoots;
	/** BoxesPerCar for each car: floor, roof, side walls either side of the doors, ends. */
	UPROPERTY(VisibleAnywhere, Category = "Train") TArray<TObjectPtr<UBoxComponent>> Boxes;
	/** One per car: what other vehicles run into. */
	UPROPERTY(VisibleAnywhere, Category = "Train") TArray<TObjectPtr<UBoxComponent>> Bodies;

	UPROPERTY(ReplicatedUsing = OnRep_Layout) FBCTrainLayout Layout;
	UPROPERTY(ReplicatedUsing = OnRep_Motion) FBCTrainMotion Motion;

	UFUNCTION() void OnRep_Layout();
	UFUNCTION() void OnRep_Motion();

private:
	enum { BoxesPerCar = 8 };

	enum class EDuty : uint8 { Running, Braking, Station, Held, Manual };

	struct FMoving
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		FTransform Rest;
		FName Name;
		/** Radius of a wheel, 0 for anything else. */
		float Radius = 0.f;
	};

	struct FCar
	{
		bool bDressed = false;
		bool bLoading = false;
		TArray<FMoving> Moving;
		TSharedPtr<FStreamableHandle> Handle;
	};

	const FBCRailLine* GetLine() const;
	double Clock(float DeltaSeconds);
	double TrainLength() const;
	/** Distance of the middle of a car behind the front coupler. */
	double CarOffset(int32 Car) const;
	void BuildShape();
	void PlaceCars(double Front, float DeltaSeconds);
	void SetMotion(float Goal, float Accel);
	void TickDuty(float DeltaSeconds);
	void TickHits();
	void TickRiders();
	void Dress(int32 Car);
	void AddParts(int32 Car, const UBCModelAsset* Art);
	void TickParts(int32 Car);
	void TickSteam(float DeltaSeconds);
	void Announce(const TCHAR* Tag, AActor* Who, FName Name, float Amount) const;

	TArray<FCar> Cars;
	bool bShaped = false;
	double SmoothClock = 0.0;
	bool bClockSet = false;
	double ShownPlace = 0.0;
	float ShownSpeed = 0.f;

	// Server
	EDuty Duty = EDuty::Station;
	double DutyUntil = 0.0;
	int32 NextStation = 0;
	int32 Heading = 1;
	float HitTimer = 0.f;
	float RiderTimer = 0.f;
	TMap<TWeakObjectPtr<AActor>, int32> Riders;
	TMap<TWeakObjectPtr<AActor>, double> RecentlyHit;
	double WhistleUntil = 0.0;
	/** Server: a player on the track, up to 200 m before the front. */
	bool IsSomebodyAhead(float Speed) const;

	// Cosmetic
	UPROPERTY(Transient) TObjectPtr<USpotLightComponent> HeadLamp;
	float SteamDebt = 0.f;
	float ChuffAngle = 0.f;
	bool bWhistled = false;
};
