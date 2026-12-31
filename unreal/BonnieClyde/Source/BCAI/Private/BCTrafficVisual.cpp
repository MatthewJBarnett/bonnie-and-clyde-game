#include "BCTrafficVisual.h"

#include "HAL/IConsoleManager.h"
#include "Animation/AnimSequence.h"
#include "BCAISettings.h"
#include "BCAITypes.h"
#include "BCCarRoofs.h"
#include "BCCollision.h"
#include "BCLaneGraph.h"
#include "BCModelAsset.h"
#include "BCPeopleSubsystem.h"
#include "BCPopulationBubble.h"
#include "BCTrafficSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Interfaces/BCVehiclesInterface.h"

ABCTrafficVisual::ABCTrafficVisual()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	Solid = CreateDefaultSubobject<UBoxComponent>(TEXT("Solid"));
	SetRootComponent(Solid);
	Solid->SetMobility(EComponentMobility::Movable);
	Solid->SetCollisionProfileName(BCCollision::VehicleBody);
	Solid->SetSimulatePhysics(false);
	Solid->SetCanEverAffectNavigation(false);
	Solid->SetGenerateOverlapEvents(false);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Solid);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel%d"), Index));
		Wheel->SetupAttachment(Solid);
		Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wheels.Add(Wheel);
	}
	Driver = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Driver"));
	Driver->SetupAttachment(Body);
	Driver->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Driver->SetVisibility(false);

	// Two acetylene or six-volt lamps, seen as one pool of light on the road.
	Lamps = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(Body);
	Lamps->SetIntensityUnits(ELightUnits::Candelas);
	Lamps->SetIntensity(3800.f);
	Lamps->SetUseTemperature(true);
	Lamps->SetTemperature(2750.f);
	Lamps->SetInnerConeAngle(9.f);
	Lamps->SetOuterConeAngle(27.f);
	Lamps->SetAttenuationRadius(4500.f);
	Lamps->MaxDrawDistance = 12000.f;
	Lamps->MaxDistanceFadeRange = 4000.f;
	Lamps->SetCastShadows(false);
	// The dust of the road shows its beam.
	Lamps->VolumetricScatteringIntensity = 6.f;
	Lamps->SetVisibility(false);
}

/** This model, or the whole one most like it in size when it has no mesh. None: no car has been imported at all. */
static int32 FindWhole(const UBCPopulationAsset& Asset, int32 Wanted)
{
	const auto Is = [&Asset](int32 Index)
	{
		const FBCTrafficModel& Car = Asset.Vehicles[Index];
		if (Car.Body.LoadSynchronous())
		{
			return Car.Wheels.Num() == 0 || Car.Wheel.LoadSynchronous() != nullptr;
		}
		const UBCModelAsset* Parts = Car.Parts.LoadSynchronous();
		const FBCModelPart* Body = Parts ? Parts->FindPart(TEXT("body")) : nullptr;
		return Body && Body->Mesh;
	};
	if (Is(Wanted))
	{
		return Wanted;
	}
	static TSet<FName> Said;
	const FName Id = Asset.Vehicles[Wanted].Id;
	if (!Said.Contains(Id))
	{
		Said.Add(Id);
		UE_LOG(LogBCAI, Error, TEXT("Traffic: %s has no body or no wheels. Another car drives in its place. Run build_all.py: import_art, vehicles, ai"), *Id.ToString());
	}
	int32 Best = INDEX_NONE;
	double Least = UE_DOUBLE_BIG_NUMBER;
	for (int32 Index = 0; Index < Asset.Vehicles.Num(); ++Index)
	{
		const double Off = FVector::Dist(Asset.Vehicles[Index].HalfSize, Asset.Vehicles[Wanted].HalfSize);
		if (Index != Wanted && Off < Least && Is(Index))
		{
			Least = Off;
			Best = Index;
		}
	}
	return Best;
}

void ABCTrafficVisual::Dress(const FBCCarView& View, const UBCPopulationAsset& Asset)
{
	if (Key == View.Key && Model == View.Model && Paint == View.Paint && bParked == View.bParked)
	{
		return;
	}
	Key = View.Key;
	const int32 Shows = FindWhole(Asset, View.Model);
	const FBCTrafficModel& Shape = Asset.Vehicles[Shows == INDEX_NONE ? View.Model : Shows];
	const FColor Lacquer = Shape.Paints.Num() ? Shape.Paints[View.Paint % Shape.Paints.Num()] : FColor(38, 36, 34);
	const float Dirt = BCTraffic::DirtOf(View.Paint);
	Driver->SetVisibility(false, true);
	bDriver = false;
	bDriverDressed = false;
	if (Fits(View) && !bStandIn)
	{
		Paint = View.Paint;
		Colour(*Body, Lacquer, Dirt);
		for (const TObjectPtr<UStaticMeshComponent>& Piece : Pieces)
		{
			Colour(*Piece, Lacquer, Dirt);
		}
		return;
	}
	Model = View.Model;
	Drawn = Shows == INDEX_NONE ? View.Model : Shows;
	Paint = View.Paint;
	bParked = View.bParked;
	WheelRadius = FMath::Max(Shape.WheelRadius, 5.f);
	const FVector Half = Shape.HalfSize;
	Solid->SetBoxExtent(Half);

	for (const TObjectPtr<UStaticMeshComponent>& Piece : Pieces)
	{
		if (Piece)
		{
			Piece->DestroyComponent();
		}
	}
	Pieces.Reset();
	UStaticMesh* BodyMesh = Shape.Body.LoadSynchronous();
	const UBCModelAsset* Whole = BodyMesh ? nullptr : Shape.Parts.LoadSynchronous();
	UStaticMesh* WheelMesh = BodyMesh ? Shape.Wheel.LoadSynchronous() : nullptr;
	bStandIn = BodyMesh == nullptr && Whole == nullptr;
	Body->SetStaticMesh(bStandIn ? UBCAISettings::Get().StandInCar.LoadSynchronous() : BodyMesh);
	// From the middle of the box to the origin of the model.
	const FVector Origin = -Shape.Base - FVector(0.0, 0.0, Half.Z);
	Body->SetRelativeLocation(bStandIn ? FVector::ZeroVector : Origin);
	Body->SetRelativeScale3D(bStandIn ? Half * 0.02 : FVector::OneVector);
	if (Whole)
	{
		for (const TPair<FName, UStaticMeshComponent*>& Part : Whole->CreateComponents(this, Body, TEXT("NoCollision")))
		{
			Pieces.Add(Part.Value);
		}
	}
	Colour(*Body, Lacquer, Dirt);
	for (const TObjectPtr<UStaticMeshComponent>& Piece : Pieces)
	{
		Colour(*Piece, Lacquer, Dirt);
	}
	LampGlow = -1.f;
	SetLampGlow(0.f);
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const bool bHas = WheelMesh && Shape.Wheels.IsValidIndex(Index);
		Wheels[Index]->SetStaticMesh(bHas ? WheelMesh : nullptr);
		if (bHas)
		{
			Wheels[Index]->SetRelativeLocation(Shape.Wheels[Index] + Origin);
		}
	}
	Lamps->SetRelativeLocation(FVector(Half.X - 15.0 + (bStandIn ? 0.0 : Shape.Base.X), 0.0, bStandIn ? 0.0 : 85.0));
	Lamps->SetRelativeRotation(FRotator(-5.0, 0.0, 0.0));

	bDriven = !bParked && !bStandIn;
	FarLevel = 0;
}

void ABCTrafficVisual::SetDetail(const UBCPopulationAsset& Asset, double DistanceToEye)
{
	if (!Asset.Vehicles.IsValidIndex(Model) || bStandIn || Pieces.Num() > 0)
	{
		return;
	}
	const FBCTrafficModel& Shape = Asset.Vehicles[Drawn];
	// The third one shows cracks when seen closer than 250 m. A tenth of slack against flicker.
	constexpr double From[] = { 8000.0, 16000.0, 30000.0 };
	static const IConsoleVariable* Levels = IConsoleManager::Get().FindConsoleVariable(TEXT("bc.NoPop.Cars"));
	const double Further = Levels ? FMath::Clamp(static_cast<double>(Levels->GetFloat()), 0.5, 4.0) : 1.0;
	int32 Want = 0;
	for (int32 Level = 0; Level < 3; ++Level)
	{
		Want = DistanceToEye > From[Level] * Further * (FarLevel > Level ? 0.9 : 1.0) ? Level + 1 : Want;
	}
	while (Want > 0 && !(Shape.FarBodies.IsValidIndex(Want - 1) && Shape.FarBodies[Want - 1]))
	{
		--Want;
	}
	if (Want == FarLevel)
	{
		return;
	}
	// Never the far one near by, only because nothing had kept the near one in memory.
	UStaticMesh* Near = Shape.Body.LoadSynchronous();
	UStaticMesh* NearWheel = Shape.Wheel.LoadSynchronous();
	if (Want == 0 && !Near)
	{
		return;
	}
	FarLevel = Want;
	Body->SetStaticMesh(Want == 0 ? Near : Shape.FarBodies[Want - 1].Get());
	UStaticMesh* WheelMesh = Want > 0 && Shape.FarWheels.IsValidIndex(Want - 1) && Shape.FarWheels[Want - 1] ? Shape.FarWheels[Want - 1].Get() : NearWheel;
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		if (WheelMesh && Shape.Wheels.IsValidIndex(Index))
		{
			Wheels[Index]->SetStaticMesh(WheelMesh);
		}
	}
}

bool ABCTrafficVisual::Fits(const FBCCarView& View) const
{
	return Model == View.Model && bParked == View.bParked;
}

void ABCTrafficVisual::ShowDriver(bool bShow)
{
	bDriver = bShow;
	if (!bShow || bDriverDressed)
	{
		Driver->SetVisibility(bShow, true);
		return;
	}
	bDriverDressed = true;
	const UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	const UBCPopulationAsset* Asset = People ? People->GetPopulation() : nullptr;
	if (!Asset || !Asset->Vehicles.IsValidIndex(Model))
	{
		return;
	}
	const FBCTrafficModel& Shape = Asset->Vehicles[Drawn];
	// Somebody at the wheel: the same person the car would have as a real one.
	const FBCPersonLook* Look = People->FindDressedLook(BCTraffic::DriverLook(Key, Asset->Vehicles[Model].Id));
	const bool bThere = Look && People->Dress(*Driver, *Look, BCTraffic::DriverSeed(Key), DriverClothes);
	Driver->SetVisibility(bThere, true);
	if (bThere)
	{
		// DriverSeat is the top of the cushion, about 6 cm above the hips.
		const bool bHigh = Shape.DriverSeat.Z - 6.0 >= BCHighSeat;
		const TSoftObjectPtr<UAnimSequence>* Clip = bHigh ? Look->Clips.Find(TEXT("drive_high")) : nullptr;
		Clip = Clip ? Clip : Look->Clips.Find(TEXT("drive"));
		Clip = Clip ? Clip : Look->Clips.Find(TEXT("sit"));
		if (UAnimSequence* Sequence = Clip ? Clip->LoadSynchronous() : nullptr)
		{
			Driver->PlayAnimation(Sequence, true);
		}
		// The seat is the middle of the cushion, on top. The hips belong 10 cm behind that and a little sunk in; the clip has them 94 cm above the origin, as when standing.
		// Under a low roof they sit deeper, and without a hat.
		const float Roof = BCCarRoofs::GetHeight(Shape.Id);
		const double Sinks = Roof > 0.f ? FMath::Clamp(BCCarRoofs::Crown + 1.f - Roof, 0.f, 9.f) : 0.0;
		Driver->SetRelativeLocationAndRotation(Shape.DriverSeat - FVector(10.5 - Sinks * 0.5, 0.0, 100.0 + Sinks), FRotator(0.0, Look->MeshYaw, 0.0));
		People->TakeHat(*Driver, Roof > 0.f);
		for (const TObjectPtr<USkeletalMeshComponent>& Piece : DriverClothes)
		{
			if (Piece)
			{
				People->TakeHat(*Piece, Roof > 0.f);
			}
		}
	}
}

void ABCTrafficVisual::Colour(UStaticMeshComponent& Mesh, FColor Lacquer, float Dirt) const
{
	const FLinearColor Linear(Lacquer);
	Mesh.SetCustomPrimitiveDataFloat(1, Dirt * 0.55f);
	Mesh.SetCustomPrimitiveDataFloat(2, 0.f);	// damage: none, as on the real car it may become
	Mesh.SetCustomPrimitiveDataVector3(4, FVector(Linear.R, Linear.G, Linear.B));
	Mesh.SetCustomPrimitiveDataFloat(7, 1.f);
	Mesh.SetCustomPrimitiveDataFloat(34, 1.f);	// white dust, as on a dry road
}

void ABCTrafficVisual::SetLampGlow(float Glow)
{
	if (FMath::IsNearlyEqual(Glow, LampGlow))
	{
		return;
	}
	LampGlow = Glow;
	Body->SetCustomPrimitiveDataFloat(3, Glow);
	for (const TObjectPtr<UStaticMeshComponent>& Piece : Pieces)
	{
		if (Piece)
		{
			Piece->SetCustomPrimitiveDataFloat(3, Glow);
		}
	}
}

void ABCTrafficVisual::Move(const FBCCarView& View, float DeltaTime, double DistanceToEye, bool bFirst)
{
	const FVector Half = Solid->GetUnscaledBoxExtent();
	FTransform Target = View.Transform;
	if (bParked)
	{
		GroundTimer -= DeltaTime;
		if (!bFirst && (bStands || GroundTimer > 0.f))
		{
			return;
		}
		// The street may come later than the car: until it is there, ask again each second.
		GroundTimer = 1.f;
		FVector Ground = Target.GetLocation();
		bStands = GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->SnapToGround(Ground);
		FQuat Turn = Target.GetRotation();
		if (bStands)
		{
			// On all four wheels: a street falls to its gutters, and a car across it leans.
			const FQuat Level(FVector::UpVector, FMath::DegreesToRadians(Turn.Rotator().Yaw));
			const FVector Ahead = Level.GetAxisX() * (Half.X * 0.6);
			const FVector Aside = Level.GetAxisY() * (Half.Y * 0.8);
			FVector Wheel[4] = { Ground + Ahead - Aside, Ground + Ahead + Aside, Ground - Ahead - Aside, Ground - Ahead + Aside };
			double Height = 0.0;
			for (FVector& At : Wheel)
			{
				FHitResult Hit;
				const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCParkedWheel), false, this);
				// A kerb, a crate or a hole is not what the wheel stands on.
				if (GetWorld()->LineTraceSingleByObjectType(Hit, At + FVector(0.0, 0.0, 45.0), At - FVector(0.0, 0.0, 45.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params) && !Hit.bStartPenetrating && FMath::Abs(Hit.ImpactPoint.Z - Ground.Z) < 28.0)
				{
					At.Z = Hit.ImpactPoint.Z;
				}
				Height += At.Z * 0.25;
			}
			Ground.Z = Height;
			Turn = FRotationMatrix::MakeFromXY(Wheel[0] + Wheel[1] - Wheel[2] - Wheel[3], Wheel[1] + Wheel[3] - Wheel[0] - Wheel[2]).ToQuat();
		}
		SetActorTransform(FTransform(Turn, Ground + Turn.GetUpVector() * Half.Z), false, nullptr, ETeleportType::TeleportPhysics);
		Lamps->SetVisibility(false);
		return;
	}

	// Beyond 120 m every second frame will do.
	Owed += DeltaTime;
	if (!bFirst && DistanceToEye > 12000.0 && ((GFrameCounter + static_cast<uint64>(View.Key)) & 1) != 0)
	{
		return;
	}
	DeltaTime = Owed;
	Owed = 0.f;

	// Corrections from the server arrive as small steps. Keep the difference and let it melt away.
	const FVector Place = Target.GetLocation();
	bool bStill = !bFirst && View.Speed <= 0.f && LastSpeed <= 0.f && FVector::DistSquared(LastTarget, Place) < 0.01 && Offset.SizeSquared() < 0.05 && FMath::Abs(Pitch) < 0.02f;
	if (bFirst)
	{
		Offset = FVector::ZeroVector;
	}
	else
	{
		const FVector Expected = LastTarget + Target.GetUnitAxis(EAxis::X) * View.Speed * DeltaTime;
		const FVector Jump = Expected - Place;
		if (Jump.SizeSquared() > FMath::Square(12.0))
		{
			Offset = Jump.SizeSquared() < FMath::Square(1500.0) ? Offset + Jump : FVector::ZeroVector;
		}
		Offset *= FMath::Exp(-3.2 * DeltaTime);
	}
	LastTarget = Place;

	// The body leans back when it pulls away, dips when it brakes, and shivers on a bad road.
	const float Acceleration = bFirst || DeltaTime <= 0.f ? 0.f : FMath::Clamp((View.Speed - LastSpeed) / DeltaTime, -700.f, 500.f);
	LastSpeed = View.Speed;
	Pitch = FMath::FInterpTo(Pitch, Acceleration * 0.004f, DeltaTime, 4.f);
	Bounce += View.Speed * DeltaTime * 0.011f;
	const float Shake = FMath::Min(View.Speed / 1500.f, 1.f);

	// Lanes are straight between points up to 19 metres apart, the road is not. Near the eye the axles look for it five times a second, from just above the lane: a bridge stays a bridge.
	const FVector Along = Target.GetUnitAxis(EAxis::X);
	const double Axle = Half.X * 0.6;
	GroundTimer -= DeltaTime;
	if (DistanceToEye > 7000.0)
	{
		GroundFound[0] = GroundFound[1] = 0.0;
	}
	else if (bFirst || GroundTimer <= 0.f)
	{
		GroundTimer = 0.2f + 0.01f * static_cast<float>(View.Key % 5);
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const FVector Point = Place + Offset + Along * (Index == 0 ? Axle : -Axle);
			FHitResult Hit;
			const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCTrafficAxle), false, this);
			const bool bHit = GetWorld()->LineTraceSingleByObjectType(Hit, Point + FVector(0.0, 0.0, 80.0), Point - FVector(0.0, 0.0, 150.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params);
			GroundFound[Index] = bHit && !Hit.bStartPenetrating && Hit.ImpactNormal.Z > 0.7 ? Hit.ImpactPoint.Z - Point.Z : 0.0;
		}
	}
	for (int32 Index = 0; Index < 2; ++Index)
	{
		GroundShown[Index] = bFirst ? GroundFound[Index] : FMath::FInterpTo(GroundShown[Index], GroundFound[Index], static_cast<double>(DeltaTime), 8.0);
	}
	const double Rise = (GroundShown[0] + GroundShown[1]) * 0.5;
	const double Slope = FMath::RadiansToDegrees(FMath::Atan2(GroundShown[0] - GroundShown[1], FMath::Max(Axle * 2.0, 1.0)));
	const FQuat Wanted = Target.GetRotation() * FQuat(FRotator(Slope, 0.0, 0.0));
	const FQuat Rotation = bFirst ? Wanted : FMath::QInterpTo(GetActorQuat(), Wanted, DeltaTime, 9.f);
	// Somebody who waits at a corner does not have to be put there again in every frame, with all the parts.
	bStill &= FMath::Abs(GroundShown[0] - GroundFound[0]) < 0.2 && FMath::Abs(GroundShown[1] - GroundFound[1]) < 0.2 && GetActorQuat().Equals(Wanted, 0.0005);
	if (!bStill)
	{
		SetActorLocationAndRotation(Place + Offset + FVector(0.0, 0.0, Half.Z + Rise), Rotation, false, nullptr, bFirst ? ETeleportType::TeleportPhysics : ETeleportType::None);
	}
	if (!bStandIn && !bStill)
	{
		Body->SetRelativeRotation(FRotator(Pitch + FMath::Sin(Bounce * 2.3f) * 0.25f * Shake, 0.0, FMath::Sin(Bounce * 1.7f + 1.f) * 0.45f * Shake));
	}
	if (DistanceToEye < 12000.0 && !bStill)
	{
		WheelTurn = FMath::Fmod(WheelTurn - FMath::RadiansToDegrees(View.Speed * DeltaTime / WheelRadius), 360.f);
		for (const TObjectPtr<UStaticMeshComponent>& Wheel : Wheels)
		{
			Wheel->SetRelativeRotation(FRotator(WheelTurn, 0.0, 0.0));
		}
	}
	const bool bLights = (View.Flags & BCTrafficFlags::Lights) != 0 && (View.Flags & BCTrafficFlags::Breakdown) == 0;
	SetLampGlow(bLights ? 1.f : 0.f);
	Lamps->SetVisibility(bLights && DistanceToEye < 12500.0);
	const bool bSeen = bDriven && DistanceToEye < (bDriver ? 9500.0 : 8000.0);
	if (bSeen != bDriver)
	{
		ShowDriver(bSeen);
	}
	Driver->SetComponentTickEnabled(bDriver && DistanceToEye < 3500.0);
}

void ABCTrafficVisual::Retire()
{
	if (RetiredFor <= 0.f)
	{
		Solid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lamps->SetVisibility(false);
	}
}

void ABCTrafficVisual::AgeRetired(float DeltaTime)
{
	RetiredFor += DeltaTime;
	if (!bParked && LastSpeed > 0.f)
	{
		// A guest waits a moment for the real car. Meanwhile this one drives on instead of standing in the road.
		AddActorWorldOffset(GetActorForwardVector() * LastSpeed * DeltaTime);
	}
}

void ABCTrafficVisual::Reuse()
{
	RetiredFor = 0.f;
	Offset = FVector::ZeroVector;
	Solid->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorHiddenInGame(false);
}
