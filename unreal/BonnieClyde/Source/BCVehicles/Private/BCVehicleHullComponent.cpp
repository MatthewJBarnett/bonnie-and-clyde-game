#include "BCVehicleHullComponent.h"

#include "Engine/StaticMesh.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BoxElem.h"
#include "UObject/ConstructorHelpers.h"

UBCVehicleHullComponent::UBCVehicleHullComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		SetStaticMesh(Cube.Object);
	}
	SetMobility(EComponentMobility::Movable);
	SetVisibility(false);
	SetCastShadow(false);
	bCastHiddenShadow = false;
	SetCanEverAffectNavigation(false);
	// Nail boards and barriers wait for this.
	SetGenerateOverlapEvents(true);
	CanCharacterStepUpOn = ECB_No;

	// Physical contact with the world and other vehicles only. People, bullets and the camera meet the shell and the visible parts.
	SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetCollisionObjectType(ECC_Vehicle);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
	SetCollisionResponseToChannel(ECC_Vehicle, ECR_Block);
	SetCollisionResponseToChannel(ECC_Destructible, ECR_Block);
}

void UBCVehicleHullComponent::SetBoxes(const FBox& Chassis, const FBox& Cabin)
{
	ChassisBox = Chassis;
	CabinBox = Cabin;

	HullSetup = NewObject<UBodySetup>(this, NAME_None, RF_Transient);
	HullSetup->BodySetupGuid = FGuid::NewGuid();
	HullSetup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	for (const FBox& Box : { ChassisBox, CabinBox })
	{
		if (Box.IsValid)
		{
			const FVector Size = Box.GetSize();
			FKBoxElem Element(static_cast<float>(Size.X), static_cast<float>(Size.Y), static_cast<float>(Size.Z));
			Element.Center = Box.GetCenter();
			HullSetup->AggGeom.BoxElems.Add(Element);
		}
	}
	HullSetup->CreatePhysicsMeshes();
	if (!Smooth)
	{
		// Along a wall the body slides, whatever the wall is made of. With the engine's 0.7 and a bounce of 0.3 every wall and every other car held it fast or threw it back.
		Smooth = NewObject<UPhysicalMaterial>(this, NAME_None, RF_Transient);
		Smooth->Friction = 0.25f;
		Smooth->StaticFriction = 0.25f;
		Smooth->Restitution = 0.05f;
		Smooth->bOverrideFrictionCombineMode = true;
		Smooth->FrictionCombineMode = EFrictionCombineMode::Min;
		Smooth->bOverrideRestitutionCombineMode = true;
		Smooth->RestitutionCombineMode = EFrictionCombineMode::Min;
	}
	SetPhysMaterialOverride(Smooth);
	if (IsRegistered())
	{
		RecreatePhysicsState();
	}
}

UBodySetup* UBCVehicleHullComponent::GetBodySetup()
{
	return HullSetup ? HullSetup.Get() : Super::GetBodySetup();
}
