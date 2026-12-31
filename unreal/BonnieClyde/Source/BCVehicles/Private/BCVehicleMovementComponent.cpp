#include "BCVehicleMovementComponent.h"

#include "BCFeel.h"

#include "BCVehicleWheel.h"
#include "ChaosVehicleWheel.h"
#include "Components/PrimitiveComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/World.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Physics/PhysicsInterfaceCore.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace
{
	/** What is left of the radius when a tyre is flat. */
	constexpr float FlatRadius = 0.82f;

	/** So much more do the wheels hold that come last. At 1.03 a second of full key at 50 km/h on dirt turned the car right round; from 1.12 on it straightens by itself. */
	constexpr float TrailingHold = 0.2f;

	/** The physical material when it says something, else what the map knows about the ground here. */
	const BCVehicles::FSurface& SurfaceUnderWheel(const UWorld* World, const UPhysicalMaterial* Material, const FVector& Location)
	{
		static const FName Default(TEXT("DefaultPhysicalMaterial"));
		if (Material && Material->GetFName() != Default)
		{
			return BCVehicles::FindSurface(Material);
		}
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
		if (!Map || !Map->IsReady())
		{
			return BCVehicles::FindSurface(Material);
		}
		switch (Map->GetGround(Location.X, Location.Y))
		{
		case EBCGround::Grass: return BCVehicles::FindSurface(FName(TEXT("grass")));
		case EBCGround::Mud: return BCVehicles::FindSurface(FName(TEXT("mud")));
		case EBCGround::Sand: return BCVehicles::FindSurface(FName(TEXT("sand")));
		case EBCGround::Gravel: return BCVehicles::FindSurface(FName(TEXT("gravel")));
		case EBCGround::Rock: return BCVehicles::FindSurface(FName(TEXT("rock")));
		case EBCGround::Asphalt: return BCVehicles::FindSurface(FName(TEXT("asphalt")));
		case EBCGround::Brick: return BCVehicles::FindSurface(FName(TEXT("brick")));
		case EBCGround::Concrete: return BCVehicles::FindSurface(FName(TEXT("concrete")));
		case EBCGround::Water: return BCVehicles::FindSurface(FName(TEXT("water")));
		default: return BCVehicles::FindSurface(FName(TEXT("dirt")));
		}
	}
}

UBCVehicleMovementComponent::UBCVehicleMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(false);
	SetRequiresControllerForInputs(false);
	bReverseAsBrake = true;
	bThrottleAsBrake = true;
	// Sleeping is ours: ABCVehicle decides when a car is parked.
	SleepThreshold = 0.f;

	SteeringInputRate.RiseRate = 2.4f;
	SteeringInputRate.FallRate = 4.f;
	ThrottleInputRate.RiseRate = 3.f;
	ThrottleInputRate.FallRate = 6.f;
	BrakeInputRate.RiseRate = 6.f;
	BrakeInputRate.FallRate = 8.f;
}

void UBCVehicleMovementComponent::Configure(const FBCVehicleSpec& InSpec)
{
	Spec = &InSpec;
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();

	Mass = InSpec.Mass;
	bEnableCenterOfMassOverride = true;
	CenterOfMassOverride = FVector(InSpec.CentreOfMassX, 0.f, InSpec.CentreOfMass);
	InertiaTensorScale = InSpec.bBike ? FVector(1.6f, 1.4f, 1.2f) : FVector(1.25f, 1.15f, 1.1f);
	FrontShare = (InSpec.CentreOfMassX - static_cast<float>(InSpec.Wheels.Last().X)) / FMath::Max(1.f, InSpec.Wheelbase());
	// Sideways pull at which the inner wheels lift, with a fifth off for the lean on the springs and the swing.
	const float HalfTrack = FMath::Lerp(static_cast<float>(FMath::Abs(InSpec.Wheels.Last().Y)), static_cast<float>(FMath::Abs(InSpec.Wheels[0].Y)), FrontShare);
	TipGrip = InSpec.bBike ? 10.f : 0.8f * HalfTrack / InSpec.CentreOfMass;
	ChassisWidth = static_cast<float>(InSpec.Chassis.GetSize().Y);
	ChassisHeight = static_cast<float>(InSpec.Cabin.Max.Z - InSpec.Chassis.Min.Z);
	DragCoefficient = InSpec.bBike ? 0.9f : 0.62f;
	DownforceCoefficient = 0.f;

	EngineSetup.MaxTorque = InSpec.MaxTorque * Settings.TorqueScale;
	EngineSetup.MaxRPM = InSpec.MaxRpm;
	EngineSetup.EngineIdleRPM = InSpec.IdleRpm;
	EngineSetup.EngineBrakeEffect = 0.09f;
	EngineSetup.EngineRevUpMOI = 6.f;
	EngineSetup.EngineRevDownRate = 520.f;
	// Side-valve engines: strong from walking pace, out of breath early.
	FRichCurve* Torque = EngineSetup.TorqueCurve.GetRichCurve();
	Torque->Reset();
	Torque->AddKey(0.f, 0.55f);
	Torque->AddKey(InSpec.IdleRpm, 0.74f);
	Torque->AddKey(InSpec.PeakRpm, 1.f);
	Torque->AddKey(FMath::Lerp(InSpec.PeakRpm, InSpec.MaxRpm, 0.55f), 0.9f);
	Torque->AddKey(InSpec.MaxRpm, 0.66f);

	TransmissionSetup.bUseAutomaticGears = Settings.bAutomaticGears;
	TransmissionSetup.bUseAutoReverse = true;
	TransmissionSetup.FinalRatio = InSpec.FinalRatio;
	TransmissionSetup.ForwardGearRatios = InSpec.Gears;
	TransmissionSetup.ReverseGearRatios = { InSpec.ReverseGear };
	TransmissionSetup.ChangeUpRPM = InSpec.MaxRpm * 0.86f;
	// Below what is left after the longest step up, or the box jumps up and down for ever: the two speeds of a Model T are 2.75 apart.
	float LongestStep = 1.f;
	for (int32 i = 1; i < InSpec.Gears.Num(); ++i)
	{
		LongestStep = FMath::Max(LongestStep, InSpec.Gears[i - 1] / InSpec.Gears[i]);
	}
	TransmissionSetup.ChangeDownRPM = InSpec.MaxRpm * FMath::Min(0.36f, 0.86f / LongestStep * 0.78f);
	TransmissionSetup.GearChangeTime = InSpec.bBike ? 0.35f : 0.55f;
	TransmissionSetup.TransmissionEfficiency = 0.88f;

	DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;

	SteeringSetup.SteeringType = InSpec.bBike ? ESteeringType::SingleAngle : ESteeringType::Ackermann;
	FRichCurve* Steering = SteeringSetup.SteeringCurve.GetRichCurve();
	Steering->Reset();
	Steering->AddKey(0.f, 1.f);
	Steering->AddKey(12.f, 0.8f);
	Steering->AddKey(25.f, 0.48f);
	Steering->AddKey(40.f, 0.3f);
	Steering->AddKey(70.f, 0.18f);

	WheelSetups.Reset();
	for (int32 i = 0; i < InSpec.NumWheels(); ++i)
	{
		FChaosWheelSetup Setup;
		if (InSpec.IsFront(i))
		{
			Setup.WheelClass = UBCVehicleWheelFront::StaticClass();
		}
		else
		{
			Setup.WheelClass = UBCVehicleWheelRear::StaticClass();
		}
		// The hull is no skeletal mesh, but 5.8 refuses to make a vehicle whose wheels have no bone name.
		Setup.BoneName = FName(TEXT("wheel"), WheelSetups.Num() + 1);
		Setup.AdditionalOffset = InSpec.Wheels[i];
		WheelSetups.Add(Setup);
	}

	PowerNow = -1.f;
	RecreatePhysicsState();
}

void UBCVehicleMovementComponent::CreateWheels()
{
	Super::CreateWheels();
	if (!Spec)
	{
		return;
	}

	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const int32 Count = FMath::Min(Wheels.Num(), Spec->NumWheels());
	const float Share = Spec->Mass / Spec->NumWheels();
	const float OnAxle = Spec->bBike ? 1.f : 0.5f;
	const float Omega = UE_TWO_PI * Spec->RideFrequency;
	for (int32 i = 0; i < Count; ++i)
	{
		UChaosVehicleWheel* Wheel = Wheels[i];
		if (!Wheel)
		{
			continue;
		}
		const bool bFront = Spec->IsFront(i);
		// The weight this wheel carries at rest, so that every car stands level.
		const float Load = Spec->Mass * OnAxle * (bFront ? FrontShare : 1.f - FrontShare);
		Wheel->WheelRadius = Spec->Radius(i) * (((FlatMask >> i) & 1) ? FlatRadius : 1.f);
		Wheel->WheelWidth = Spec->WheelWidth;
		Wheel->WheelMass = Spec->bBike ? 12.f : 0.016f * Spec->Mass;
		Wheel->MaxSteerAngle = bFront ? Spec->SteerDegrees : 0.f;
		Wheel->CorneringStiffness = Settings.CorneringStiffness * Load / 300.f;
		// The engine's spring unit is a hundred newtons per metre. At rest the wheel sits where it does in the model.
		Wheel->SpringRate = Load * Omega * Omega / 100.f * Settings.SpringScale;
		Wheel->SpringPreload = 0.f;
		Wheel->SuspensionDampingRatio = Settings.Damping;
		Wheel->SuspensionMaxDrop = 981.f / (Omega * Omega) / Settings.SpringScale;
		Wheel->SuspensionMaxRaise = Spec->bBike ? 6.f : 9.f;
		Wheel->RollbarScaling = Spec->bBike ? 0.f : 0.12f;
		const float Torque = Share * Spec->Braking * Settings.BrakeScale * Spec->Radius(i) / 100.f;
		Wheel->MaxBrakeTorque = Torque * (bFront ? 1.15f : 0.85f);
		Wheel->MaxHandBrakeTorque = bFront ? 0.f : Share * 10.f * Spec->Radius(i) / 100.f;
	}

	// These wheels are new: what the road, the driver and the damage set at run time has to be sent again.
	PowerNow = -1.f;
	for (float& Grip : WheelGrip)
	{
		Grip = -1.f;
	}
	for (float& Torque : WheelBrake)
	{
		Torque = -1.f;
	}

	// Chaos sets its wheels up from the class defaults, and all cars share those. Hand each wheel of the simulation the numbers of this car instead.
	FBodyInstance* Body = UpdatedPrimitive ? UpdatedPrimitive->GetBodyInstance() : nullptr;
	if (!Body || !VehicleSimulationPT || !VehicleSimulationPT->PVehicle)
	{
		return;
	}
	FPhysicsCommand::ExecuteWrite(Body->GetPhysicsActor(), [this, Count](const FPhysicsActorHandle&)
	{
		TUniquePtr<Chaos::FSimpleWheeledVehicle>& Simulated = VehicleSimulationPT->PVehicle;
		for (int32 i = 0; i < FMath::Min3(Count, Simulated->Wheels.Num(), Simulated->Suspension.Num()); ++i)
		{
			if (!Wheels[i])
			{
				continue;
			}
			const bool bPowered = Simulated->Wheels[i].Setup().EngineEnabled;
			const float TorqueRatio = Simulated->Wheels[i].Setup().TorqueRatio;
			// Made anew, because a wheel keeps copies of its brake, steering and tyre numbers from when it was made.
			Simulated->Wheels[i] = Chaos::FSimpleWheelSim(&Wheels[i]->GetPhysicsWheelConfig());
			Simulated->Wheels[i].SetWheelIndex(i);
			VehicleSimulationPT->InitializeSuspension(i, &Wheels[i]->GetPhysicsSuspensionConfig());
			Simulated->Wheels[i].AccessSetup().EngineEnabled = bPowered;
			Simulated->Wheels[i].EngineEnabled = bPowered;
			Simulated->Wheels[i].AccessSetup().TorqueRatio = TorqueRatio;
		}
		// Damping and the load at rest follow from the springs.
		SetupSuspension(Simulated);
	});
}

bool UBCVehicleMovementComponent::ShouldCreatePhysicsState() const
{
	return bSimulated && Spec != nullptr && Super::ShouldCreatePhysicsState();
}

int32 UBCVehicleMovementComponent::GetFunctionCallspace(UFunction* Function, FFrame* Stack)
{
	return FunctionCallspace::Local;
}

void UBCVehicleMovementComponent::SetSimulated(bool bOn)
{
	if (bSimulated == bOn)
	{
		return;
	}
	bSimulated = bOn;
	PowerNow = -1.f;
	RecreatePhysicsState();
	SetComponentTickEnabled(bOn);
	if (bOn)
	{
		SetUseAutomaticGears(UBCVehicleSettings::Get().bAutomaticGears);
	}
	else
	{
		Skid = 0.f;
	}
}

void UBCVehicleMovementComponent::SetDrive(float Throttle, float Brake, float Steer, bool bHandbrake, bool bHuman)
{
	SteerWanted = Steer;
	bHandbrakeOn = bHandbrake;
	DriveWanted = bHuman && !bHandbrake ? Throttle : 0.f;
	if (Spec && bHuman)
	{
		// Quick at walking pace, calm at speed, and slower the heavier the car. A stick has already been moved by a thumb: hardly any delay on top of that.
		// Letting go centres faster than turning in, and a sliding car takes the counter-steering sooner.
		const float Pace = FMath::Clamp(FMath::Abs(GetForwardSpeed()) / 2500.f, 0.f, 1.f);
		const float Weight = FMath::Clamp(FMath::Sqrt(1100.f / Spec->Mass), 0.55f, 1.15f);
		const bool bStick = FMath::Abs(Steer) > 0.02f && FMath::Abs(Steer) < 0.98f;
		const float Feel = BCFeel::Get(BCFeel::Steer);
		SteeringInputRate.RiseRate = FMath::Max(0.3f, ((bStick ? 7.f : FMath::Lerp(3.2f, 1.3f, Pace)) + Skid * 1.5f) * Weight * Feel);
		SteeringInputRate.FallRate = FMath::Max(0.6f, (bStick ? 8.f : FMath::Lerp(4.5f, 5.5f, Pace)) * FMath::Max(0.7f, Weight) * Feel);
		// A key is a whole foot on the pedal: there in a sixth of a second, not in a third.
		ThrottleInputRate.RiseRate = 6.f;
		// Backwards the wheels in front swing the car round like a door: from walking pace on they turn less.
		Steer /= 1.f + 0.35f * FMath::Max(0.f, -GetForwardSpeed() / 100.f - 3.f);
	}
	else
	{
		SteeringInputRate.RiseRate = 2.4f;
		SteeringInputRate.FallRate = 4.f;
		ThrottleInputRate.RiseRate = 3.f;
	}
	if (!HasValidPhysicsState())
	{
		return;
	}
	// A parked car sleeps, and the engine wakes only skeletal meshes by itself.
	const bool bWanted = FMath::Abs(Throttle) > 0.01f || Brake > 0.01f || FMath::Abs(Steer) > 0.01f;
	if (bWanted && UpdatedPrimitive && !UpdatedPrimitive->IsAnyRigidBodyAwake())
	{
		UpdatedPrimitive->WakeAllRigidBodies();
	}
	// To Chaos a brake held at a standstill means reverse. Only a negative throttle may do that; a plain brake becomes the handbrake.
	const bool bStanding = Brake > 0.05f && Throttle >= 0.f && GetForwardSpeed() < 60.f;
	SetThrottleInput(bStanding ? 0.f : FMath::Clamp(Throttle, 0.f, 1.f));
	SetBrakeInput(bStanding ? 0.f : FMath::Clamp(FMath::Max(Brake, -Throttle), 0.f, 1.f));
	// Flat front tyres drag the wheel to their own side.
	float Pull = 0.f;
	if (Spec && !Spec->bBike)
	{
		const float Speed = FMath::Min(1.f, FMath::Abs(GetForwardSpeed()) / 900.f);
		Pull = ((FlatMask & 2) ? 0.16f : 0.f) - ((FlatMask & 1) ? 0.16f : 0.f);
		Pull *= Speed;
	}
	SetSteeringInput(FMath::Clamp(Steer + Pull, -1.f, 1.f));
	SetHandbrakeInput(bHandbrake || bStanding);
}

void UBCVehicleMovementComponent::SetPower(float Power)
{
	if (!HasValidPhysicsState() || !Spec || FMath::IsNearlyEqual(Power, PowerNow, 0.01f))
	{
		return;
	}
	PowerNow = Power;
	SetMaxEngineTorque(FMath::Max(0.f, Power) * Spec->MaxTorque * UBCVehicleSettings::Get().TorqueScale);
}

void UBCVehicleMovementComponent::SetGripFactors(float Style, float Wetness)
{
	StyleGrip = FMath::Clamp(Style, 0.3f, 2.f);
	Wet = FMath::Clamp(Wetness, 0.f, 1.f);
}

void UBCVehicleMovementComponent::SetFlat(int32 Wheel, bool bFlat)
{
	const uint8 Bit = static_cast<uint8>(1 << Wheel);
	const bool bWas = (FlatMask & Bit) != 0;
	if (bWas == bFlat)
	{
		return;
	}
	FlatMask = static_cast<uint8>(bFlat ? (FlatMask | Bit) : (FlatMask & ~Bit));
	if (Spec && HasValidPhysicsState() && Wheels.IsValidIndex(Wheel))
	{
		SetWheelRadius(Wheel, Spec->Radius(Wheel) * (bFlat ? FlatRadius : 1.f));
	}
}

void UBCVehicleMovementComponent::SetManualGears(bool bManual)
{
	if (HasValidPhysicsState())
	{
		SetUseAutomaticGears(!bManual);
	}
}

void UBCVehicleMovementComponent::TickRoad(float DeltaSeconds)
{
	UPrimitiveComponent* Body = UpdatedPrimitive;
	if (!Spec || !Body || !Body->IsSimulatingPhysics() || !HasValidPhysicsState())
	{
		return;
	}

	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const int32 Count = FMath::Min3(Wheels.Num(), Spec->NumWheels(), 4);
	const FTransform Pose = Body->GetComponentTransform();
	const FVector Motion = Body->GetPhysicsLinearVelocity();
	const float Speed = static_cast<float>(Motion.Size());
	const float LoadPerWheel = Spec->Mass * 981.f / Spec->NumWheels();
	const float DryGrip = Spec->Grip * StyleGrip * Settings.GripScale * BCFeel::Get(BCFeel::Grip);

	float Sliding = 0.f;
	float Roll = 0.f;
	int32 Grounded = 0;
	int32 Driven = 0;
	const bool bBackwards = GetForwardSpeed() < -150.f;
	const float Hold = 1.f + TrailingHold * BCFeel::Get(BCFeel::CarHold);
	// Small bumps that lie closer together than the frames would come out as one long, wrong swell.
	const float Fine = 1.f - FMath::Clamp((Speed * DeltaSeconds * 0.011f - 0.25f) / 0.35f, 0.f, 1.f);
	for (int32 i = 0; i < Count; ++i)
	{
		const FWheelStatus& Status = GetWheelState(i);
		if (!Status.bInContact)
		{
			continue;
		}
		++Grounded;
		const UPhysicalMaterial* Material = Status.PhysMaterial.Get();
		const BCVehicles::FSurface& Surface = SurfaceUnderWheel(GetWorld(), Material, Status.ContactPoint);
		SurfaceUnder = BCVehicles::SurfaceIndex(Surface);
		const bool bFlat = ((FlatMask >> i) & 1) != 0;

		float Grip = Surface.Grip * (1.f - Surface.WetLoss * Wet) * DryGrip;
		float Resistance = Surface.Roll + Surface.Mud * Wet * 0.06f;
		if (bFlat)
		{
			Grip *= 0.5f;
			Resistance += 0.075f;
		}
		if (Spec->bTractor)
		{
			Grip = FMath::Max(Grip, 0.75f);
			Resistance *= 0.5f;
		}
		// Tyres let go before the car tips over, whatever the driver's style and a boost add. Kerbs and ditches can still turn it over.
		Grip = FMath::Min(Grip, TipGrip);
		const bool bFront = Spec->IsFront(i);
		Driven += bFront ? 0 : 1;
		// As much brake as the road holds here, and less in a bend: wheels that lock do not steer. The handbrake alone may lock the rear ones.
		const float Load = Spec->Mass * (Spec->bBike ? 1.f : 0.5f) * (bFront ? FrontShare : 1.f - FrontShare);
		const float Holds = Grip * 9.81f * Load * (bFront ? 1.1f : 0.8f) * (FMath::Abs(SteerWanted) > 0.25f ? 0.75f : 0.95f);
		const float Strong = Spec->Mass / Spec->NumWheels() * Spec->Braking * Settings.BrakeScale * BCFeel::Get(BCFeel::Brake) * (bFront ? 1.15f : 0.85f);
		const float Torque = FMath::Min(Holds, Strong) * Spec->Radius(i) / 100.f;
		if (FMath::Abs(Torque - WheelBrake[i]) > Torque * 0.03f)
		{
			WheelBrake[i] = Torque;
			SetWheelMaxBrakeTorque(i, Torque);
		}
		// With the handbrake on the tail comes round; without it the car would rather run wide than spin. Backwards the front wheels are the tail.
		if (!bFront && bHandbrakeOn)
		{
			// One second of it at 40 km/h turns the car by about 100 degrees; 0.8 gave 60, less than the street corner it is meant for.
			Grip *= 0.65f;
		}
		else if (bFront == bBackwards)
		{
			Grip = FMath::Min(Grip * Hold, TipGrip * 1.15f);
		}
		// The engine multiplies by the material's own friction as well; take that out so that the table above is what counts.
		const float Wanted = Grip / FMath::Max(0.1f, Material ? Material->Friction : 1.f);
		if (FMath::Abs(Wanted - WheelGrip[i]) > 0.01f)
		{
			WheelGrip[i] = Wanted;
			SetWheelFrictionMultiplier(i, Wanted);
		}

		Roll += Resistance;
		Sliding = FMath::Max(Sliding, FMath::Max(Status.bIsSkidding ? FMath::Clamp(Status.SkidMagnitude / 450.f, 0.f, 1.f) : 0.f, Status.bIsSlipping ? FMath::Clamp(Status.SlipMagnitude / 450.f, 0.f, 1.f) : 0.f));

		// Washboard, ruts and stones. The bumps belong to the place, so the same stretch always feels the same.
		if (Speed > 120.f && Settings.RoadShake > 0.f)
		{
			const FVector Point = Status.ContactPoint;
			const float Small = FMath::PerlinNoise2D(FVector2D(Point.X, Point.Y) * 0.011);
			const float Large = FMath::PerlinNoise2D(FVector2D(Point.X, Point.Y) * 0.0024 + FVector2D(31.7, 11.3));
			const float Pace = FMath::Clamp(Speed / 1500.f, 0.1f, 1.f);
			const float Bump = (Small * 0.55f * Fine + Large * 0.75f) * (Surface.Rough + (bFlat ? 0.35f : 0.f)) * Pace * Settings.RoadShake;
			Body->AddForceAtLocation(FVector::UpVector * Bump * LoadPerWheel, Pose.TransformPosition(Spec->Wheels[i]));
		}
	}
	Skid = FMath::FInterpTo(Skid, Sliding, DeltaSeconds, 12.f);

	if (Grounded > 0 && Speed > 20.f)
	{
		// Rolling resistance fades out at walking pace so that it never pushes the car backwards.
		const float Fade = FMath::Clamp(Speed / 150.f, 0.f, 1.f);
		Body->AddForce(-Motion.GetSafeNormal() * Roll * LoadPerWheel * Fade);
	}
	HelpOut(DeltaSeconds, Driven);

	if (Spec->bBike)
	{
		// The rider keeps it up: lean into the bend, sit upright when slow, give up when it lies on its side.
		const FVector Forward = Pose.GetUnitAxis(EAxis::X);
		const FVector Up = Pose.GetUnitAxis(EAxis::Z);
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal();
		const float RollNow = static_cast<float>(FMath::Atan2(FVector::DotProduct(Up, Right), FVector::DotProduct(Up, FVector::UpVector)));
		if (FMath::Abs(RollNow) < 1.1f)
		{
			const FVector Spin = Body->GetPhysicsAngularVelocityInRadians();
			const float YawRate = static_cast<float>(Spin.Z);
			const float Turn = FMath::Atan(GetForwardSpeed() * YawRate / 981.f);
			const float LeanWanted = FMath::Clamp(Turn + SteerWanted * 0.12f * FMath::Clamp(Speed / 600.f, 0.f, 1.f), -0.72f, 0.72f);
			// Positive rotation about the forward axis tips the top to the left; RollNow counts to the right.
			const float RollRate = -static_cast<float>(FVector::DotProduct(Spin, Forward));
			const float Accel = (LeanWanted - RollNow) * 62.f - RollRate * 14.f;
			Body->AddTorqueInRadians(-Forward * Accel, NAME_None, true);
		}
	}
}

void UBCVehicleMovementComponent::HelpOut(float DeltaSeconds, int32 DrivenOnGround)
{
	const FTransform Pose = UpdatedPrimitive->GetComponentTransform();
	if (FVector::DistSquared2D(Pose.GetLocation(), FreeAt) > FMath::Square(150.0))
	{
		FreeAt = Pose.GetLocation();
		TriedFor[0] = TriedFor[1] = HangsFor = 0.f;
	}
	const double Pace = UpdatedPrimitive->GetPhysicsLinearVelocity().Size();
	const FVector Up = Pose.GetUnitAxis(EAxis::Z);
	if (FMath::Abs(DriveWanted) < 0.5f || Pace > 250.0 || Up.Z < 0.5)
	{
		return;
	}
	const bool bInTheAir = DrivenOnGround < (Spec->bBike ? 1 : 2);
	if (Pace < 40.0)
	{
		TriedFor[DriveWanted < 0.f ? 1 : 0] += DeltaSeconds;
		HangsFor += bInTheAir ? DeltaSeconds : 0.f;
	}
	// On its belly over a kerb or a rail: a push is enough. Wedged, when both pedals have been tried: nearly lifted out.
	const bool bWedged = TriedFor[0] > 1.5f && TriedFor[1] > 1.5f;
	if (bWedged || (bInTheAir && HangsFor > 0.7f))
	{
		const FVector Way = Pose.GetUnitAxis(EAxis::X) * (DriveWanted < 0.f ? -1.0 : 1.0);
		UpdatedPrimitive->AddForce(Way * 550.0 + FVector::UpVector * (bWedged ? 800.0 : 350.0), NAME_None, true);
	}
}

float UBCVehicleMovementComponent::GetRpm() const
{
	return bSimulated ? GetEngineRotationSpeed() : 0.f;
}
