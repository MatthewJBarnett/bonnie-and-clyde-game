#include "BCStandInBody.h"

#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "BCLog.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	// The same figure as in BCSandbox, which was tried on the build computer. It faces its own Y axis and has one walk.
	const TCHAR* const FigurePath = TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/TutorialTPP.TutorialTPP");
	const TCHAR* const WalkPath = TEXT("/Engine/Tutorial/SubEditors/TutorialAssets/Character/NewBlendSpace1D.NewBlendSpace1D");
	const TCHAR* const ShapeMaterialPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
	const FName FigureHead(TEXT("head"));

	template <typename T>
	T* FindAsset(const TCHAR* Path)
	{
		return LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

UBCStandInBody::UBCStandInBody()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(false);
}

ACharacter* UBCStandInBody::GetPerson() const
{
	return Cast<ACharacter>(GetOwner());
}

UBCStandInBody* UBCStandInBody::Show(ACharacter* Person, const FLinearColor& HatColour)
{
	if (!Person || !Person->GetMesh())
	{
		return nullptr;
	}
	if (UBCStandInBody* Existing = Person->FindComponentByClass<UBCStandInBody>())
	{
		return Existing;
	}
	UBCStandInBody* Made = NewObject<UBCStandInBody>(Person, NAME_None, RF_Transient);
	Made->RegisterComponent();
	Made->Build(HatColour);
	return Made;
}

void UBCStandInBody::Build(const FLinearColor& HatColour)
{
	ACharacter* Person = GetPerson();
	USkeletalMeshComponent* Mesh = Person->GetMesh();
	RealAnimation = Mesh->GetAnimClass();
	USkeletalMesh* Figure = FindAsset<USkeletalMesh>(FigurePath);
	bFigure = Figure != nullptr;
	if (bFigure)
	{
		StandToWalk = FindAsset<UBlendSpace>(WalkPath);
		// Before the mesh: our own animation graph expects our own skeleton.
		Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Mesh->SetSkeletalMeshAsset(Figure);
		if (StandToWalk)
		{
			Mesh->PlayAnimation(StandToWalk, true);
		}
	}
	SetPose(EPose::Standing);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FVector Middle = Person->GetActorLocation();
	const float Half = Person->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FQuat Turn = Person->GetActorQuat();
	const auto Place = [&](const FVector& FromFeet, const FVector& Metres)
	{
		return FTransform(Turn, Middle - FVector(0.0, 0.0, Half) + Turn.RotateVector(FromFeet), Metres);
	};
	double Crown = 178.0;
	if (bFigure && Mesh->GetBoneIndex(FigureHead) != INDEX_NONE)
	{
		// The bone sits where the neck ends.
		Crown = FMath::Clamp(Mesh->GetBoneLocation(FigureHead).Z - (Middle.Z - Half) + 15.0, 150.0, 190.0);
	}
	else
	{
		AddShape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), Place(FVector(0.0, 0.0, 75.0), FVector(0.4, 0.4, 1.5)), FLinearColor(0.06f, 0.055f, 0.05f));
		AddShape(TEXT("/Engine/BasicShapes/Sphere.Sphere"), Place(FVector(0.0, 0.0, 163.0), FVector(0.22, 0.2, 0.25)), FLinearColor(0.45f, 0.28f, 0.2f));
		// A nose, so that it shows which way they look.
		AddShape(TEXT("/Engine/BasicShapes/Cube.Cube"), Place(FVector(12.0, 0.0, 162.0), FVector(0.06, 0.03, 0.05)), FLinearColor(0.45f, 0.28f, 0.2f));
	}
	AddShape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), Place(FVector(0.0, 0.0, Crown), FVector(0.36, 0.32, 0.015)), HatColour);
	AddShape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), Place(FVector(0.0, 0.0, Crown + 6.0), FVector(0.2, 0.17, 0.12)), HatColour);
}

void UBCStandInBody::AddShape(const TCHAR* MeshPath, const FTransform& World, const FLinearColor& Colour)
{
	ACharacter* Person = GetPerson();
	UStaticMesh* Asset = FindAsset<UStaticMesh>(MeshPath);
	if (!Asset)
	{
		return;
	}
	UStaticMeshComponent* Shape = NewObject<UStaticMeshComponent>(Person, NAME_None, RF_Transient);
	Shape->SetStaticMesh(Asset);
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shape->SetGenerateOverlapEvents(false);
	Shape->SetCanEverAffectNavigation(false);
	Shape->SetWorldTransform(World);
	Shape->RegisterComponent();
	USkeletalMeshComponent* Mesh = Person->GetMesh();
	const bool bOnHead = bFigure && Mesh->GetBoneIndex(FigureHead) != INDEX_NONE;
	Shape->AttachToComponent(Mesh, FAttachmentTransformRules::KeepWorldTransform, bOnHead ? FigureHead : NAME_None);
	if (UMaterialInterface* Material = FindAsset<UMaterialInterface>(ShapeMaterialPath))
	{
		if (UMaterialInstanceDynamic* Painted = Shape->CreateDynamicMaterialInstance(0, Material))
		{
			Painted->SetVectorParameterValue(TEXT("Color"), Colour);
		}
	}
	Shapes.Add(Shape);
}

void UBCStandInBody::Remove()
{
	for (UMeshComponent* Shape : Shapes)
	{
		if (Shape)
		{
			Shape->DestroyComponent();
		}
	}
	Shapes.Reset();
	if (ACharacter* Person = GetPerson())
	{
		USkeletalMeshComponent* Mesh = Person->GetMesh();
		const USkeletalMeshComponent* Original = GetDefault<ACharacter>(Person->GetClass())->GetMesh();
		if (bFigure)
		{
			Mesh->SetSkeletalMeshAsset(nullptr);
			Mesh->SetAnimInstanceClass(RealAnimation);
			Mesh->SetOwnerNoSee(false);
		}
		FVector Location = Original->GetRelativeLocation();
		if (Person->bIsCrouched)
		{
			Location.Z = Mesh->GetRelativeLocation().Z;
		}
		Mesh->SetRelativeLocationAndRotation(Location, Original->GetRelativeRotation());
		Person->CacheInitialMeshOffset(Location, Original->GetRelativeRotation());
	}
	DestroyComponent();
}

void UBCStandInBody::SetLying(bool bNewLying)
{
	bLying = bNewLying;
}

void UBCStandInBody::SetHiddenFromOwner(bool bHide)
{
	if (const ACharacter* Person = GetPerson(); Person && bFigure)
	{
		Person->GetMesh()->SetOwnerNoSee(bHide);
	}
	for (UMeshComponent* Shape : Shapes)
	{
		if (Shape)
		{
			Shape->SetOwnerNoSee(bHide);
		}
	}
}

void UBCStandInBody::SetPose(EPose NewPose)
{
	ACharacter* Person = GetPerson();
	if (!Person)
	{
		return;
	}
	Pose = NewPose;
	bWasCrouched = Person->bIsCrouched;
	const ACharacter* Original = GetDefault<ACharacter>(Person->GetClass());
	const double Half = Person->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	FVector Location = Original->GetMesh()->GetRelativeLocation();
	Location.Z += Original->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - Half;
	FQuat Rotation = FRotator(0.0, -90.0, 0.0).Quaternion();
	if (Pose == EPose::Lying)
	{
		// On the back, with the middle of the body where the middle of the capsule is.
		Rotation = FRotator(90.0, 0.0, 0.0).Quaternion() * Rotation;
		Location = FVector(85.0, 0.0, 14.0 - Half);
	}
	else if (Pose == EPose::Seated)
	{
		// It cannot sit: sink it until the head is below the roof.
		Location.Z -= 40.0;
	}
	Person->GetMesh()->SetRelativeLocationAndRotation(Location, Rotation);
	// The smoothing of other people's movement puts the mesh back to this offset.
	Person->CacheInitialMeshOffset(Location, Rotation.Rotator());
}

void UBCStandInBody::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ACharacter* Person = GetPerson();
	if (!Person)
	{
		return;
	}
	const EPose Wanted = bLying ? EPose::Lying : Person->GetAttachParentActor() ? EPose::Seated : EPose::Standing;
	if (Wanted != Pose || bWasCrouched != Person->bIsCrouched)
	{
		SetPose(Wanted);
	}
	if (UAnimSingleNodeInstance* Animation = bFigure && StandToWalk ? Person->GetMesh()->GetSingleNodeInstance() : nullptr)
	{
		// There is no run, so running is a fast walk. At 190 cm/s the feet do not slide.
		const float Speed = Pose == EPose::Standing ? static_cast<float>(Person->GetVelocity().Size2D()) : 0.f;
		const float Walking = FMath::Clamp(Speed / 150.f, 0.f, 1.f);
		const bool bFalling = Person->GetCharacterMovement() && Person->GetCharacterMovement()->IsFalling();
		Animation->SetBlendSpacePosition(FVector(125.f * Walking, 0.f, 0.f));
		Animation->SetPlayRate(bFalling ? 0.2f : FMath::Lerp(1.f, Speed / 190.f, Walking));
	}
}
