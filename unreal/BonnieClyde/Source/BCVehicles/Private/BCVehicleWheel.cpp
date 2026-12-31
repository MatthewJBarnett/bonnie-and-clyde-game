#include "BCVehicleWheel.h"

namespace
{
	void SetCommon(UChaosVehicleWheel& Wheel)
	{
		Wheel.WheelRadius = 37.f;
		Wheel.WheelWidth = 13.f;
		Wheel.bABSEnabled = false;
		Wheel.bTractionControlEnabled = false;
		Wheel.FrictionForceMultiplier = 1.f;
		// What is left sideways once a tyre slides. At 0.85 a key held too long made the car run wider than a key held right.
		Wheel.SideSlipModifier = 0.93f;
		Wheel.WheelLoadRatio = 0.7f;
		Wheel.bAffectedByBrake = true;
	}
}

UBCVehicleWheelFront::UBCVehicleWheelFront(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetCommon(*this);
	AxleType = EAxleType::Front;
	bAffectedBySteering = true;
	bAffectedByHandbrake = false;
	bAffectedByEngine = false;
	MaxSteerAngle = 34.f;
}

UBCVehicleWheelRear::UBCVehicleWheelRear(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetCommon(*this);
	AxleType = EAxleType::Rear;
	bAffectedBySteering = false;
	bAffectedByHandbrake = true;
	bAffectedByEngine = true;
	MaxSteerAngle = 0.f;
}
