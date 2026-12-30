#pragma once

#include "AIController.h"
#include "BCVehicleAIController.generated.h"

class ABCVehicle;

/** The scripted driver of a vehicle: mission convoys, getaway drivers, races, chases. Server only. Everyday traffic and police are driven by BCAI and BCLaw. */
UCLASS()
class BCVEHICLES_API ABCVehicleAIController : public AAIController
{
	GENERATED_BODY()

public:
	ABCVehicleAIController();

	/** Along the roads to a place. */
	bool DriveTo(const FVector& Destination, float InSpeed, bool bInAggressive);
	void DriveAlong(const TArray<FVector>& InPath, float InSpeed, bool bInAggressive, bool bInLoop);
	void Chase(AActor* InTarget, float InSpeed);
	void StopDriving(bool bArrived);
	bool IsDriving() const { return bDriving; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void OnUnPossess() override;

private:
	struct FPoint
	{
		FVector Location = FVector::ZeroVector;
		/** cm/s this bend allows, braking for the next one included. */
		float Speed = 0.f;
		float Step = 0.f;
	};

	ABCVehicle* GetCar() const;
	void SetPath(const TArray<FVector>& Points, float Lane);
	void Advance(const FVector& Here);
	const FPoint& Ahead(float Distance) const;
	void Sense(const ABCVehicle& Car, float Speed);

	TArray<FPoint> Path;
	TArray<FVector> Source;
	TWeakObjectPtr<AActor> Target;
	int32 Index = 0;
	float Speed = 1400.f;
	bool bAggressive = false;
	bool bLoop = false;
	bool bDriving = false;

	/** Free road ahead of the bumper and the speed of what ends it. */
	float Gap = 1.0e6f;
	float GapSpeed = 0.f;
	bool bGapPerson = false;
	bool bGapParked = false;
	/** Sideways shift while passing something, now and wanted. Positive is right. */
	float Shift = 0.f;
	float ShiftWanted = 0.f;
	float PassTimer = 0.f;
	float WaitTimer = 0.f;
	float HornTimer = 0.f;
	float HornOff = 0.f;
	float SenseTimer = 0.f;
	float StuckTimer = 0.f;
	float ReverseTimer = 0.f;
	float ReverseSteer = 0.f;
	float PlanTimer = 0.f;
	int32 Attempts = 0;
};
