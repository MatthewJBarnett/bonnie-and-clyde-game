#include "BCAnimInstance.h"

#include "BCAnimGraph.h"
#include "BCAppearanceComponent.h"
#include "BCCharacter.h"
#include "BCFaceComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace
{
	const FName HandRight(TEXT("hand_r"));
	const FName FootNames[2] = { TEXT("foot_l"), TEXT("foot_r") };
	constexpr float GetUpSeconds = 0.7f;
}

UBCAnimInstance::UBCAnimInstance()
	: Frame(MakeShared<FBCAnimFrame>())
{
}

FAnimInstanceProxy* UBCAnimInstance::CreateAnimInstanceProxy()
{
	return new FBCAnimProxy(this);
}

void UBCAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FBCAnimProxy*>(InProxy);
}

const UBCAnimSet* UBCAnimInstance::FindAnimSet() const
{
	const ABCCharacter* Person = Cast<ABCCharacter>(GetOwningActor());
	return Person && Person->GetAppearance() ? Person->GetAppearance()->GetAnimSet() : nullptr;
}

void UBCAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	SeenSteps[0] = SeenSteps[1] = 0;
	LastVelocity = FVector::ZeroVector;
}

void UBCAnimInstance::NotifyHit(const FVector& From, float Amount)
{
	const FVector Direction = From.GetSafeNormal();
	HitSpeed += FVector2D(Direction.X, Direction.Y) * (90.f + 170.f * FMath::Clamp(Amount, 0.f, 1.f));
}

void UBCAnimInstance::NotifyLanded(float FallSpeed)
{
	LandDip = FMath::Max(LandDip, FMath::Clamp(FallSpeed / 900.f, 0.f, 1.f));
}

void UBCAnimInstance::NotifyGotUp()
{
	bNewRagdollPose = RagdollPose.bIsValid;
	GetUpTime = GetUpSeconds;
}

bool UBCAnimInstance::TakeRagdollPose(FPoseSnapshot& Out)
{
	if (!bNewRagdollPose)
	{
		return false;
	}
	bNewRagdollPose = false;
	Out = RagdollPose;
	return true;
}

void UBCAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	ABCCharacter* Person = Cast<ABCCharacter>(GetOwningActor());
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	if (!Person || !Mesh || !Person->GetBCMovement() || DeltaSeconds <= 0.f)
	{
		return;
	}
	const UBCCharacterMovement& Movement = *Person->GetBCMovement();
	const FBCSeat& Seat = Person->GetSeat();
	const FTransform& ToWorld = Mesh->GetComponentTransform();
	FBCAnimFrame& F = *Frame;

	F.AnimSet = FindAnimSet();
	F.Time += DeltaSeconds;
	F.Forward = ToWorld.InverseTransformVectorNoScale(Person->GetActorForwardVector());
	F.Right = ToWorld.InverseTransformVectorNoScale(Person->GetActorRightVector());
	F.bDead = Person->GetCondition() == EBCCondition::Dead;

	const FVector Velocity = Seat.Vehicle ? Seat.Vehicle->GetVelocity() : Person->GetVelocity();
	const FVector Local = Person->GetActorTransform().InverseTransformVectorNoScale(Velocity);
	const FVector Change = (Velocity - LastVelocity) / DeltaSeconds;
	LastVelocity = Velocity;
	const FVector LocalChange = Person->GetActorTransform().InverseTransformVectorNoScale(Change);
	F.Acceleration = FMath::Vector2DInterpTo(F.Acceleration, FVector2D(FMath::Clamp(LocalChange.X, -2000.0, 2000.0), FMath::Clamp(LocalChange.Y, -2000.0, 2000.0)), DeltaSeconds, 7.f);
	F.LocalVelocity = Seat.Vehicle ? FVector::ZeroVector : Local;
	F.Speed = static_cast<float>(F.LocalVelocity.Size2D());
	F.bMoving = F.Speed > 12.f;

	// Mode
	EBCPoseMode Mode = EBCPoseMode::Ground;
	if (Seat.Vehicle)
	{
		Mode = EBCPoseMode::Seat;
	}
	else if (Person->IsDowned())
	{
		Mode = EBCPoseMode::Down;
	}
	else
	{
		switch (Movement.GetBCMode())
		{
		case EBCMoveMode::Cover: Mode = EBCPoseMode::Cover; break;
		case EBCMoveMode::Traverse: Mode = EBCPoseMode::Traverse; break;
		case EBCMoveMode::Ladder: Mode = EBCPoseMode::Ladder; break;
		case EBCMoveMode::Swim: Mode = EBCPoseMode::Swim; break;
		default: Mode = Movement.IsFalling() ? EBCPoseMode::Air : EBCPoseMode::Ground; break;
		}
	}
	F.Mode = Mode;
	F.SeatPose = Seat.Pose;
	F.Stance = Person->GetHoldStance();
	F.Traverse = Person->GetTraverseKind();
	F.TraverseAlpha = Person->GetTraverseAlpha();
	F.bCrouched = Person->bIsCrouched;
	F.bAiming = Person->IsAimingNow() && Person->GetCondition() == EBCCondition::Able;
	F.bSprinting = Person->IsSprintingNow();
	F.bLowCover = Movement.State.bLowCover;
	F.CoverSide = Movement.State.CoverSide;
	F.bUseMatching = Mode == EBCPoseMode::Ground && F.AnimSet && F.AnimSet->StandingDatabase && (!F.bCrouched || F.AnimSet->CrouchedDatabase);

	// Style
	const FBCPlayStyle& Style = Person->GetStyle();
	const IBCCombatantInterface* Combatant = Person->GetCombatant();
	const float Hurt = Combatant ? FMath::Clamp(1.f - Combatant->GetMoveScale(), 0.f, 1.f) : 0.f;
	F.Limp = FMath::Clamp(Style.Limp + (Person->IsLimping() ? 0.55f : 0.f) + Hurt * 1.6f, 0.f, 1.5f);
	F.Sway = Style.Sway;
	F.Swagger = Style.Swagger * (1.f - Hurt);
	F.Stoop = FMath::Clamp(Style.Stoop + Hurt * 0.5f, 0.f, 1.f);

	// Near the camera?
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const bool bDrawn = Person->GetNetMode() != NM_DedicatedServer && Viewer && Viewer->PlayerCameraManager;
	F.bNear = bDrawn && FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), Person->GetActorLocation()) < FMath::Square(4000.0);

	// Aim
	F.AimDirection = ToWorld.InverseTransformVectorNoScale(Person->GetViewDirection().Vector());
	FindGaze(*Person, DeltaSeconds);
	F.EyeOffset = Person->GetFace()->GetEyeOffset();

	// Springs
	Recoil = FMath::Min(1.5f, Recoil + Person->TakeRecoilPose());
	Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaSeconds, 13.f);
	F.Recoil = Recoil;
	const float Step = FMath::Min(DeltaSeconds, 1.f / 30.f);
	HitSpeed += (HitLean * -130.f - HitSpeed * 13.f) * Step;
	HitLean += HitSpeed * Step;
	F.HitLean = HitLean * (28.0 / FMath::Max(28.0, HitLean.Size()));
	LandDip = FMath::FInterpTo(LandDip, 0.f, DeltaSeconds, 5.f);
	F.LandDip = LandDip;
	GetUpTime = FMath::Max(0.f, GetUpTime - DeltaSeconds);
	F.GetUpWeight = GetUpTime / GetUpSeconds;

	TraceFeet(*Person, DeltaSeconds);
	FindHandTargets(*Person);
	ReportSteps(*Person);
}

void UBCAnimInstance::TraceFeet(const ABCCharacter& Person, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const bool bWant = F.bNear && (F.Mode == EBCPoseMode::Ground || F.Mode == EBCPoseMode::Cover) && !Person.IsRagdoll() && Mesh->GetSkeletalMeshAsset();
	F.bFootTraced = bWant;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		float Offset = 0.f;
		FVector Normal(0.f, 0.f, 1.f);
		if (bWant)
		{
			const FVector Foot = Mesh->GetSocketLocation(FootNames[Side]);
			const double FloorZ = Mesh->GetComponentLocation().Z;
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCFoot), true, &Person);
			Params.bReturnPhysicalMaterial = true;
			if (GetWorld()->LineTraceSingleByChannel(Hit, FVector(Foot.X, Foot.Y, FloorZ + 45.0), FVector(Foot.X, Foot.Y, FloorZ - 50.0), ECC_Visibility, Params) && Hit.ImpactNormal.Z > 0.6)
			{
				Offset = FMath::Clamp(static_cast<float>(Hit.ImpactPoint.Z - FloorZ), -38.f, 38.f);
				Normal = Hit.ImpactNormal;
				const EPhysicalSurface Surface = UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get());
				FootSurface[Side] = FName(*StaticEnum<EPhysicalSurface>()->GetNameStringByValue(static_cast<int64>(Surface)));
			}
		}
		F.FootOffset[Side] = FMath::FInterpTo(F.FootOffset[Side], Offset, DeltaSeconds, 16.f);
		const FVector LocalNormal = Mesh->GetComponentTransform().InverseTransformVectorNoScale(Normal);
		F.FootNormal[Side] = FMath::VInterpTo(F.FootNormal[Side], LocalNormal, DeltaSeconds, 14.f);
	}
}

void UBCAnimInstance::FindHandTargets(const ABCCharacter& Person)
{
	FBCAnimFrame& F = *Frame;
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const FTransform& ToWorld = Mesh->GetComponentTransform();
	F.bHandTarget[0] = F.bHandTarget[1] = false;
	F.bWeapon = false;

	// The gun is whatever static or skinned mesh hangs on the right hand.
	if (F.Stance == EBCHoldStance::Pistol || F.Stance == EBCHoldStance::LongGun)
	{
		for (const USceneComponent* Child : Mesh->GetAttachChildren())
		{
			if (Child && Child->IsA<UMeshComponent>() && Child->IsVisible() && Mesh->GetSocketBoneName(Child->GetAttachSocketName()) == HandRight)
			{
				F.WeaponInHand = Child->GetComponentTransform().GetRelativeTransform(Mesh->GetSocketTransform(HandRight)).GetRotation();
				F.bWeapon = true;
				break;
			}
		}
	}

	FName Socket;
	const USceneComponent* Grip = Person.GetLeftHandGrip(Socket);
	if (Grip)
	{
		F.bHandTarget[0] = true;
		F.HandTarget[0] = ToWorld.InverseTransformPosition(Grip->GetSocketLocation(Socket));
	}
	if (Person.IsDrivingVehicle())
	{
		if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Person.GetSeat().Vehicle.Get()))
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FVector Wheel = Vehicle->GetWheelGrip(Side == 0).GetLocation();
				// A vehicle without a wheel in reach gives nothing useful.
				if (FVector::DistSquared(Wheel, Person.GetActorLocation()) < FMath::Square(140.0))
				{
					F.bHandTarget[Side] = true;
					F.HandTarget[Side] = ToWorld.InverseTransformPosition(Wheel);
				}
			}
		}
	}
	// A clip that needs the hands gets them.
	if (IsAnyMontagePlaying())
	{
		F.bHandTarget[0] = F.bHandTarget[1] = false;
	}
}

void UBCAnimInstance::FindGaze(const ABCCharacter& Person, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	const FTransform& ToWorld = GetSkelMeshComponent()->GetComponentTransform();
	const FVector Eyes = Person.GetPawnViewLocation();
	F.GazeWeight = 0.f;
	if (Person.GetCondition() != EBCCondition::Able && Person.GetCondition() != EBCCondition::Surrendered)
	{
		return;
	}

	const AActor* Target = Person.GetGazeTarget();
	const bool bPlayer = Cast<APlayerController>(Person.GetController()) || Person.IsPlayerControlled();
	if (!Target && !bPlayer && F.bNear && !F.bAiming)
	{
		// People glance at whoever is close, for a moment, and then away again.
		NextLookAround -= DeltaSeconds;
		if (NextLookAround <= 0.f)
		{
			NextLookAround = FMath::FRandRange(1.5f, 5.f);
			CuriousAbout = nullptr;
			if (FMath::FRand() < 0.65f)
			{
				TArray<FOverlapResult> Near;
				FCollisionQueryParams Params(SCENE_QUERY_STAT(BCGaze), false, &Person);
				GetWorld()->OverlapMultiByObjectType(Near, Eyes, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(500.f), Params);
				double Best = MAX_dbl;
				for (const FOverlapResult& Entry : Near)
				{
					AActor* Other = Entry.GetActor();
					const double Distance = Other ? FVector::DistSquared(Other->GetActorLocation(), Eyes) : MAX_dbl;
					if (Cast<ACharacter>(Other) && Distance < Best)
					{
						Best = Distance;
						CuriousAbout = Other;
					}
				}
			}
		}
		Target = CuriousAbout.Get();
	}

	if (Target)
	{
		FVector Point = Target->GetActorLocation();
		if (const APawn* Other = Cast<APawn>(Target))
		{
			Point = Other->GetPawnViewLocation();
		}
		F.GazeDirection = ToWorld.InverseTransformVectorNoScale((Point - Eyes).GetSafeNormal());
		F.GazeWeight = 0.9f;
	}
	else if (bPlayer || F.bAiming)
	{
		// Where the player looks; running people look where they go.
		F.GazeDirection = F.AimDirection;
		F.GazeWeight = F.bAiming ? 1.f : F.bSprinting ? 0.25f : 0.75f;
	}
	else
	{
		F.GazeDirection = F.Forward;
		F.GazeWeight = 0.3f;
	}
}

void UBCAnimInstance::ReportSteps(ABCCharacter& Person)
{
	// Counted by the last evaluation, which has finished.
	const FBCAnimProxy& Proxy = GetProxyOnGameThread<FBCAnimProxy>();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Now = Proxy.GetSteps(Side);
		if (Now != SeenSteps[Side])
		{
			SeenSteps[Side] = Now;
			if (Frame->bNear)
			{
				const float Loudness = FMath::Clamp(Frame->Speed / 600.f, 0.1f, 1.f) * (Frame->bCrouched ? 0.35f : 1.f);
				Person.OnFootstep(Side == 0, GetSkelMeshComponent()->GetSocketLocation(FootNames[Side]), Loudness, FootSurface[Side]);
			}
		}
	}
}
