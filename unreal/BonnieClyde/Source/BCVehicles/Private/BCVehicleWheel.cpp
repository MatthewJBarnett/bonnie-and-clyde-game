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
		Wheel.SideSlipModifier = 0.85f;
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
