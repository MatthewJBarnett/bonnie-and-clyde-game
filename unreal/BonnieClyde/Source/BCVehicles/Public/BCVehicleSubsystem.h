#pragma once

#include "BCVehicleRoads.h"
#include "BCVehicleTypes.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "BCVehicleSubsystem.generated.h"

class ABCTrain;
class ABCVehicle;
class ABCVehicleAIController;
class ABCVehicleEffects;
struct FStreamableHandle;

/** Keeps track of every vehicle and train on this machine; makes and routes them on the server. Other modules use UBCVehicleServiceBase. */
UCLASS()
class BCVEHICLES_API UBCVehicleSubsystem : public UBCVehicleServiceBase, public IBCSaveable
{
	GENERATED_BODY()

public:
	static UBCVehicleSubsystem* Get(const UObject* WorldContext);

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- IBCSaveable: the trains. Cars of the crew are saved by BCOnline.
	virtual FName GetSaveName() const override { return TEXT("trains"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	// ---- UBCVehicleServiceBase
	virtual APawn* SpawnVehicle(const FBCVehicleSpawn& Spawn) override;
	virtual APawn* RestoreVehicle(const FBCVehicleRecord& Record) override;
	virtual APawn* FindVehicle(const FVector& Location, float Radius) const override;
	virtual void GetVehicles(TArray<APawn*>& Out) const override;
	virtual void GetTrains(TArray<AActor*>& Out) const override;
	virtual void GetModels(TArray<FName>& Out) const override;
	virtual int32 GetValue(FName Model) const override;
	virtual bool FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const override;
	virtual void RequestEnter(APawn* Vehicle, int32 Seat) override;
	virtual void RequestExit() override;
	virtual void RequestSeat(int32 Seat) override;
	virtual void RequestBreakOff() override;
	virtual void SetLocalDriveInput(float Throttle, float Brake, float Steer, bool bHandbrake) override;
	virtual void RequestTrain(AActor* Train, float Regulator, bool bWhistle) override;
	virtual bool DriveAlong(APawn* Vehicle, const TArray<FVector>& Path, float Speed, bool bAggressive, bool bLoop) override;
	virtual bool Chase(APawn* Vehicle, AActor* Target, float Speed) override;
	virtual void StopDriving(APawn* Vehicle) override;

	// ---- For this module
	void Register(ABCVehicle* Vehicle);
	void Unregister(ABCVehicle* Vehicle);
	void RegisterTrain(ABCTrain* Train);
	void UnregisterTrain(ABCTrain* Train);
	const TArray<TWeakObjectPtr<ABCVehicle>>& GetAll() const { return Vehicles; }
	const FBCVehicleRoads& GetRoads() const { return Roads; }
	/** Null on a dedicated server. */
	ABCVehicleEffects* GetEffects() const { return Effects; }
	/** True when something that moves will soon be near this parked car: on the server any vehicle or train, on a client the one driven here. */
	bool IsThreatened(const ABCVehicle& Vehicle) const;
	bool IsPlayerWithin(const FVector& Location, float Distance) const;
	bool IsLookedAt(const FVector& Location) const;
	/** Another vehicle whose centre is within Radius. */
	const ABCVehicle* FindOther(const ABCVehicle* Self, const FVector& Location, float Radius) const;
	bool GetWaterAt(const FVector& Location, float& OutSurfaceZ) const;
	float GetViewDistance(const FVector& Location) const;
	bool MayCastLampShadows(const ABCVehicle* Vehicle) const;
	static ABCVehicle* FindVehicleOf(const APawn* Pawn);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** World time: when the player last asked to break off getting in. */
	double BrokeOffAt = -10.0;
	/** Ground a car can stand on, not a porch, and nothing where it would be. OutStreetCars: parked cars of the street are no hindrance, and named here. */
	bool IsFreePlace(const FTransform& Place, FName Model, FVector& OutFloor, TArray<ABCVehicle*>* OutStreetCars = nullptr) const;
	/** Where a car comes back out of a saved game: where it stood, or the nearest place at the kerb if that is taken. */
	FTransform FindFreePlace(const FTransform& Wanted, FName Model) const;

	struct FMover
	{
		FVector Location;
		FVector Velocity;
		TWeakObjectPtr<const AActor> Actor;
	};

	void GiveUserComponents();
	/** Server, every five seconds: takes away what nobody will come back for. */
	void TidyUp();
	void SpawnTrains();
	ABCVehicleAIController* GetDriverFor(APawn* Vehicle) const;

	TArray<TWeakObjectPtr<ABCVehicle>> Vehicles;
	TArray<TWeakObjectPtr<ABCTrain>> Trains;
	TArray<FMover> Movers;
	TArray<FVector> Players;
	FBCVehicleRoads Roads;
	UPROPERTY(Transient) TObjectPtr<ABCVehicleEffects> Effects;
	UPROPERTY(Transient) TObjectPtr<UObject> WaterProvider;
	FVector ViewLocation = FVector::ZeroVector;
	TWeakObjectPtr<const ABCVehicle> ShadowCars[2];
	float SlowTimer = 0.f;
	float TidyTimer = 0.f;
	/** When somebody last sat in it, by server time. */
	TMap<TWeakObjectPtr<ABCVehicle>, double> LastUsed;
	/** Keeps the bodies of all kinds of cars, so that a new car never waits for one. */
	TSharedPtr<FStreamableHandle> Stock;
	bool bReady = false;
};
