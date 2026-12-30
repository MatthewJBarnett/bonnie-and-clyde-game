#include "BCTrafficVisual.h"

#include "Animation/AnimSequence.h"
#include "BCAISettings.h"
#include "BCAITypes.h"
#include "BCCollision.h"
#include "BCLaneGraph.h"
#include "BCPeopleSubsystem.h"
#include "BCPopulationBubble.h"
#include "BCTrafficSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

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
	Lamps->SetCastShadows(false);
	Lamps->SetVisibility(false);
}

void ABCTrafficVisual::Dress(const FBCCarView& View, const UBCPopulationAsset& Asset)
{
	if (Model == View.Model && Paint == View.Paint && bParked == View.bParked)
	{
		return;
	}
	const FBCTrafficModel& Shape = Asset.Vehicles[View.Model];
	Model = View.Model;
	Paint = View.Paint;
	bParked = View.bParked;
	WheelRadius = FMath::Max(Shape.WheelRadius, 5.f);
	const FVector Half = Shape.HalfSize;
	Solid->SetBoxExtent(Half);

	UStaticMesh* BodyMesh = Shape.Body.LoadSynchronous();
	UStaticMesh* WheelMesh = Shape.Wheel.LoadSynchronous();
	bStandIn = BodyMesh == nullptr;
	Body->SetStaticMesh(BodyMesh ? BodyMesh : UBCAISettings::Get().StandInCar.LoadSynchronous());
	// The model stands on its origin; the box has its origin in the middle.
	Body->SetRelativeLocation(bStandIn ? FVector::ZeroVector : FVector(0.0, 0.0, -Half.Z));
	Body->SetRelativeScale3D(bStandIn ? Half * 0.02 : FVector::OneVector);
	Body->SetCustomPrimitiveDataFloat(0, View.Paint / 255.f);
	Body->SetCustomPrimitiveDataFloat(1, BCAI::Hash01(View.Paint, 3));	// dust and wear
	Body->SetCustomPrimitiveDataFloat(2, 0.f);							// lamps
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const bool bHas = WheelMesh && Shape.Wheels.IsValidIndex(Index);
		Wheels[Index]->SetStaticMesh(bHas ? WheelMesh : nullptr);
		if (bHas)
		{
			Wheels[Index]->SetRelativeLocation(Shape.Wheels[Index] - FVector(0.0, 0.0, Half.Z));
		}
	}
	Lamps->SetRelativeLocation(FVector(Half.X - 15.0, 0.0, bStandIn ? 0.0 : 85.0));
	Lamps->SetRelativeRotation(FRotator(-5.0, 0.0, 0.0));

	// Somebody at the wheel: the same person the car would have as a real one.
	USkeletalMesh* Person = nullptr;
	const FBCPersonLook* Look = Asset.Looks.Num() ? &Asset.Looks[FMath::Max(Asset.FindLook(TEXT("man_town")), 0)] : nullptr;
	if (!bParked && !bStandIn && Look && Look->Meshes.Num())
	{
		Person = Look->Meshes[View.Paint % Look->Meshes.Num()].LoadSynchronous();
	}
	Driver->SetSkeletalMeshAsset(Person);
	Driver->SetVisibility(Person != nullptr);
	if (Person)
	{
		const TSoftObjectPtr<UAnimSequence>* Clip = Look->Clips.Find(TEXT("drive"));
		Clip = Clip ? Clip : Look->Clips.Find(TEXT("sit"));
		if (UAnimSequence* Sequence = Clip ? Clip->LoadSynchronous() : nullptr)
		{
			Driver->PlayAnimation(Sequence, true);
		}
		// The seat is the hip point and our people have their origin between the feet, half a metre lower when seated.
		Driver->SetRelativeLocationAndRotation(Shape.DriverSeat - FVector(0.0, 0.0, 50.0), FRotator(0.0, Look->MeshYaw, 0.0));
	}
}

void ABCTrafficVisual::Move(const FBCCarView& View, float DeltaTime, double DistanceToEye, bool bFirst)
{
	const FVector Half = Solid->GetUnscaledBoxExtent();
	FTransform Target = View.Transform;
	if (bParked)
	{
		if (!bFirst)
		{
			return;
		}
		FVector Ground = Target.GetLocation();
		GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>()->SnapToGround(Ground);
		SetActorTransform(FTransform(Target.GetRotation(), Ground + FVector(0.0, 0.0, Half.Z)), false, nullptr, ETeleportType::TeleportPhysics);
		Lamps->SetVisibility(false);
		return;
	}

	// Corrections from the server arrive as small steps. Keep the difference and let it melt away.
	const FVector Place = Target.GetLocation();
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
	const FQuat Rotation = bFirst ? Target.GetRotation() : FMath::QInterpTo(GetActorQuat(), Target.GetRotation(), DeltaTime, 9.f);
	SetActorLocationAndRotation(Place + Offset + FVector(0.0, 0.0, Half.Z), Rotation, false, nullptr, bFirst ? ETeleportType::TeleportPhysics : ETeleportType::None);
	if (!bStandIn)
	{
		Body->SetRelativeRotation(FRotator(Pitch + FMath::Sin(Bounce * 2.3f) * 0.25f * Shake, 0.0, FMath::Sin(Bounce * 1.7f + 1.f) * 0.45f * Shake));
	}
	if (DistanceToEye < 12000.0)
	{
		WheelTurn = FMath::Fmod(WheelTurn - FMath::RadiansToDegrees(View.Speed * DeltaTime / WheelRadius), 360.f);
		for (const TObjectPtr<UStaticMeshComponent>& Wheel : Wheels)
		{
			Wheel->SetRelativeRotation(FRotator(WheelTurn, 0.0, 0.0));
		}
	}
	const bool bLights = (View.Flags & BCTrafficFlags::Lights) != 0 && (View.Flags & BCTrafficFlags::Breakdown) == 0;
	Body->SetCustomPrimitiveDataFloat(2, bLights ? 1.f : 0.f);
	Lamps->SetVisibility(bLights && DistanceToEye < 9000.0);
	Driver->SetComponentTickEnabled(DistanceToEye < 3500.0);
}

void ABCTrafficVisual::Retire()
{
	if (RetiredFor <= 0.f)
	{
		Solid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lamps->SetVisibility(false);
	}
}

void ABCTrafficVisual::Reuse()
{
	RetiredFor = 0.f;
	Offset = FVector::ZeroVector;
	Solid->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetActorHiddenInGame(false);
}
