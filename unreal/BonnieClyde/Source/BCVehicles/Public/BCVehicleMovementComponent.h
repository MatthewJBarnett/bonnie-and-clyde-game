#pragma once

#include "BCVehicleTypes.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "BCVehicleMovementComponent.generated.h"

/**
 * The Chaos wheeled vehicle with 1930s engines, tyres and roads on top. It runs only on the machine that simulates the car (its driver's, or the
 * server's) and sends nothing by itself: ABCVehicle does the networking.
 */
UCLASS()
class BCVEHICLES_API UBCVehicleMovementComponent : public UChaosWheeledVehicleMovementComponent
{
	GENERATED_BODY()

public:
	UBCVehicleMovementComponent(const FObjectInitializer& ObjectInitializer);

	/** Call before the physics state exists, or again to rebuild it. */
	void Configure(const FBCVehicleSpec& InSpec);
	void SetSimulated(bool bOn);
	bool IsSimulated() const { return bSimulated; }

	/** What the driver wants. Throttle -1 (brake, then reverse) to 1. */
	/** bHuman: keys and sticks turn the wheel at a pace that suits the speed and the weight; the computer keeps its own. */
	void SetDrive(float Throttle, float Brake, float Steer, bool bHandbrake, bool bHuman = false);
	/** 0 stops the engine from pulling; 1 is a healthy one. */
	void SetPower(float Power);
	/** Extra grip of the driver's play style, and rain. */
	void SetGripFactors(float Style, float Wetness);
	void SetFlat(int32 Wheel, bool bFlat);
	void SetManualGears(bool bManual);

	/** Tyres, ruts, washboard roads, the motorcycle's balance. Once per frame while simulated. */
	void TickRoad(float DeltaSeconds);

	const BCVehicles::FSurface& GetSurface() const { return BCVehicles::SurfaceAt(SurfaceUnder); }
	/** 0 to 1: how much the tyres slide. */
	float GetSkid() const { return Skid; }
	float GetRpm() const;

	virtual bool ShouldCreatePhysicsState() const override;
	/** The engine's own input RPC runs here instead of being sent. */
	virtual int32 GetFunctionCallspace(UFunction* Function, FFrame* Stack) override;

protected:
	virtual void CreateWheels() override;

private:
	/** A car that hangs on its belly, or is wedged so that neither pedal moves it, is pushed until it is free. */
	void HelpOut(float DeltaSeconds, int32 DrivenOnGround);

	const FBCVehicleSpec* Spec = nullptr;
	bool bSimulated = false;
	float PowerNow = -1.f;
	float StyleGrip = 1.f;
	float Wet = 0.f;
	/** Part of the weight on the front axle. */
	float FrontShare = 0.5f;
	/** The most grip this car can use sideways without tipping over. */
	float TipGrip = 10.f;
	uint8 FlatMask = 0;
	uint8 SurfaceUnder = 0;
	float Skid = 0.f;
	float WheelGrip[4] = { 1.f, 1.f, 1.f, 1.f };
	float SteerWanted = 0.f;
	bool bHandbrakeOn = false;
	/** The pedals of a human driver, -1 to 1. 0 for the computer, which frees itself. */
	float DriveWanted = 0.f;
	/** Where the car last moved freely, and the seconds of standing there on full throttle: forwards, backwards, without ground under a driven wheel. */
	FVector FreeAt = FVector::ZeroVector;
	float TriedFor[2] = { 0.f, 0.f };
	float HangsFor = 0.f;
	/** Brake torque last handed to each wheel. */
	float WheelBrake[4] = { -1.f, -1.f, -1.f, -1.f };
};
