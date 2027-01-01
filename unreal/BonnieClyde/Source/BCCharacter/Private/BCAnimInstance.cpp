#include "BCAnimInstance.h"
#include "BCCarClips.h"

#include "BCCarRoofs.h"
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
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace
{
	const FName HandRight(TEXT("hand_r"));
	const FName HolderBone(TEXT("weapon"));
	const FName FootNames[2] = { TEXT("foot_l"), TEXT("foot_r") };
	constexpr float GetUpSeconds = 0.7f;
	/** Reaching for the gear lever, moving it, and back to the wheel. */
	constexpr float ShiftSeconds = 0.85f;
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
	MeasuredMesh = nullptr;
	bYawKnown = false;
}

void UBCAnimInstance::NotifyHit(const FVector& From, float Amount, EBCBodyPart Part)
{
	const FVector Direction = From.GetSafeNormal();
	const float Strength = FMath::Clamp(Amount, 0.f, 1.f);
	// Blows without a side of their own turn one shoulder back, not always the same one. The knees give a little.
	const double Aside = FMath::Abs(Direction.Y) > 0.15 ? 0.0 : FMath::FRandRange(-0.55, 0.55);
	HitSpeed += FVector2D(Direction.X, Direction.Y + Aside) * (90.f + 170.f * Strength);
	LandDip = FMath::Max(LandDip, (Part == EBCBodyPart::Leg ? 0.5f : 0.28f) * Strength);
	Pain = FMath::Clamp(0.55f + 0.6f * Strength, 0.f, 1.f);
	PainPart = static_cast<int32>(Part);
	// A blow that travels to the left has met the right side.
	PainSide = FMath::Abs(Direction.Y) > 0.2 ? (Direction.Y < 0.0 ? 1.f : -1.f) : FMath::FRand() < 0.5f ? 1.f : -1.f;

	const AActor* Person = GetOwningActor();
	if (Person && Strength > 0.3f && Frame->bNear && Frame->Mode == EBCPoseMode::Ground)
	{
		const FVector Way = Person->GetActorTransform().TransformVectorNoScale(FVector(Direction.X, Direction.Y, 0.0));
		const FVector Start = Person->GetActorLocation() + FVector(0.0, 0.0, 30.0);
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByChannel(Wall, Start, Start + Way * 85.0, ECC_WorldStatic, FCollisionQueryParams(SCENE_QUERY_STAT(BCBrace), false, Person)) && FMath::Abs(Wall.ImpactNormal.Z) < 0.3)
		{
			// Against the wall: it stops the body, and a hand looks for hold.
			HitSpeed *= 0.7;
			BraceAt = Wall.ImpactPoint + Wall.ImpactNormal * 3.0 + FVector(0.0, 0.0, 12.0);
			BraceUntil = GetWorld()->GetTimeSeconds() + 0.75;
		}
	}
}

void UBCAnimInstance::NotifyVoice(AActor* Speaker, float Seconds)
{
	if (Speaker && Speaker != GetOwningActor())
	{
		Voice = Speaker;
		VoiceUntil = GetWorld()->GetTimeSeconds() + Seconds + 0.4;
	}
}

void UBCAnimInstance::NotifyBang(const FVector& Where, float Strength)
{
	if (Frame->Stance != EBCHoldStance::None || Frame->bAiming)
	{
		return;
	}
	// The third shot in a row frightens less than the first.
	const double Now = GetWorld()->GetTimeSeconds();
	const float Used = FMath::Clamp(1.f - static_cast<float>(Now - LastBang) / 6.f, 0.f, 1.f);
	LastBang = Now;
	BangStrength = Strength * (1.f - 0.75f * Used);
	BangWaits = FMath::FRandRange(0.07f, 0.17f);
	BangAt = Where;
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
	// Quick into the lean, for a start is over in a quarter of a second; slowly out of it.
	const FVector2D Push(FMath::Clamp(LocalChange.X, -2000.0, 2000.0), FMath::Clamp(LocalChange.Y, -2000.0, 2000.0));
	F.Acceleration = FMath::Vector2DInterpTo(F.Acceleration, Push, DeltaSeconds, Push.SizeSquared() > F.Acceleration.SizeSquared() ? 17.f : 5.5f);
	F.LocalVelocity = Seat.Vehicle ? FVector::ZeroVector : Local;
	F.Speed = static_cast<float>(F.LocalVelocity.Size2D());
	F.bMoving = F.Speed > 12.f;
	FindStop(*Person, Change, DeltaSeconds);

	FallFor = !Seat.Vehicle && Movement.IsFalling() ? FallFor + DeltaSeconds : 0.f;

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
		default: Mode = Movement.IsFalling() && (FallFor > 0.14f || Velocity.Z > 60.0 || Velocity.Z < -330.0) ? EBCPoseMode::Air : EBCPoseMode::Ground; break;
		}
	}
	F.Mode = Mode;
	F.SeatPose = Seat.Pose;
	const IBCVehicleInterface* DrivenCar = Seat.Pose == EBCSeatPose::Drive ? Cast<IBCVehicleInterface>(Seat.Vehicle.Get()) : nullptr;
	F.bHighSeat = DrivenCar && DrivenCar->HasHighSeat();
	const IBCVehicleInterface* Wagon = Mode == EBCPoseMode::Seat ? Cast<IBCVehicleInterface>(Seat.Vehicle.Get()) : nullptr;
	F.bTeam = Wagon && Wagon->IsTeam();
	HoldReins(F.bTeam && DrivenCar ? DrivenCar : nullptr, DeltaSeconds);
	F.Stance = Person->GetHoldStance();
	F.Traverse = Person->GetTraverseKind();
	F.TraverseAlpha = Person->GetTraverseAlpha();
	F.bCrouched = Person->bIsCrouched;
	const IBCCombatantInterface* Arms = Person->GetCombatant();
	// A friend stands before the muzzle: down with it, until the player means it.
	const bool bSpares = Arms && Arms->GetSight() == EBCSight::Spared;
	F.bAiming = (Person->IsAimingNow() && !bSpares && Person->GetCondition() == EBCCondition::Able) || Person->IsShootingDown();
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
	const double FromCamera = bDrawn ? FVector::Dist(Viewer->PlayerCameraManager->GetCameraLocation(), Person->GetActorLocation()) : MAX_dbl;
	F.bNear = FromCamera < 4000.0;
	F.bMid = FromCamera < 12000.0;
	const FName CastId = Person->GetCastId();
	F.Seed = static_cast<float>((CastId.IsNone() ? Person->GetUniqueID() : GetTypeHash(CastId.ToString())) % 1000u) * 0.01f;

	// Turning
	const float Yaw = static_cast<float>(ToWorld.GetRotation().Rotator().Yaw);
	F.YawDelta = bYawKnown && !Seat.Vehicle ? FMath::FindDeltaAngleDegrees(LastYaw, Yaw) : 0.f;
	LastYaw = Yaw;
	bYawKnown = true;
	F.TurnRate = FMath::FInterpTo(F.TurnRate, FMath::Clamp(F.YawDelta / DeltaSeconds, -360.f, 360.f), DeltaSeconds, 9.f);
	F.Exertion = FMath::Clamp(F.Exertion + DeltaSeconds * (F.bSprinting ? 0.14f : F.bMoving && F.Speed > 300.f ? 0.03f : -0.055f), 0.f, 1.f);

	// Aim
	FVector AimWay = Person->GetViewDirection().Vector();
	if (F.bAiming && Mode == EBCPoseMode::Seat && Seat.Pose != EBCSeatPose::Stand)
	{
		// The shot goes where the mark is. The arm stays at the window of its own seat, not through the glass in front, the roof or whoever sits beside.
		const IBCVehicleInterface* Cabin = Cast<IBCVehicleInterface>(Seat.Vehicle.Get());
		float Window = 0.f;
		float Half = 180.f;
		if (Cabin && Cabin->GetFireArc(Seat.Index, Window, Half) && Half < 179.f && FMath::IsNearlyEqual(FMath::Abs(Window), 90.f))
		{
			const FTransform CabinPose = Seat.Vehicle->GetActorTransform();
			FRotator Way = CabinPose.InverseTransformVectorNoScale(AimWay).Rotation();
			// From the window towards the front, in degrees. Whoever aims over to the other side holds the arm as far forward as it goes.
			const double Front = (90.0 - FMath::Clamp(Way.Yaw * FMath::Sign(Window), 0.0, 180.0));
			Way.Yaw = Window - FMath::Sign(Window) * FMath::Clamp(Front, -45.0, 50.0);
			Way.Pitch = FMath::Clamp(Way.Pitch, -30.0, 20.0);
			Way.Roll = 0.0;
			AimWay = CabinPose.TransformVectorNoScale(Way.Vector());
		}
	}
	F.AimDirection = ToWorld.InverseTransformVectorNoScale(AimWay);
	FindGaze(*Person, DeltaSeconds);
	F.EyeOffset = Person->GetFace()->GetEyeOffset();
	F.HeadMood = Person->GetFace()->GetHeadMood();

	// Springs
	Recoil = FMath::Min(1.5f, Recoil + Person->TakeRecoilPose());
	// A heavy blow takes longer to come back from than a light one.
	Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaSeconds, Recoil > 0.5f ? 8.f : 13.f);
	F.Recoil = Recoil;
	if (BangWaits >= 0.f)
	{
		BangWaits -= DeltaSeconds;
		if (BangWaits < 0.f && F.Mode == EBCPoseMode::Ground)
		{
			// Away from it, and the knees give.
			const FVector Off = Person->GetActorTransform().InverseTransformVectorNoScale((Person->GetActorLocation() - BangAt).GetSafeNormal2D());
			HitSpeed += FVector2D(Off.X, Off.Y) * (75.f * BangStrength);
			LandDip = FMath::Max(LandDip, 0.2f * BangStrength);
		}
	}
	const float Step = FMath::Min(DeltaSeconds, 1.f / 30.f);
	HitSpeed += (HitLean * -130.f - HitSpeed * 13.f) * Step;
	HitLean += HitSpeed * Step;
	Pain = FMath::Max(0.f, Pain - DeltaSeconds * 1.5f);
	F.Pain = Pain;
	F.PainPart = PainPart;
	F.PainSide = PainSide;
	F.HitLean = HitLean * (28.0 / FMath::Max(28.0, HitLean.Size()));
	if (Mode == EBCPoseMode::Ground && !F.bAiming)
	{
		// Weight: the knees give under the first push and under the last step.
		const double Along = F.Acceleration.X;
		LandDip = FMath::Max(LandDip, F.Speed < 260.f && Along > 700.0 ? 0.26f * static_cast<float>(FMath::Min(1.0, Along / 1500.0)) : F.Speed > 60.f && Along < -700.0 ? 0.3f * static_cast<float>(FMath::Min(1.0, -Along / 1500.0)) : 0.f);
	}
	LandDip = FMath::FInterpTo(LandDip, 0.f, DeltaSeconds, 5.f);
	F.LandDip = LandDip;
	F.bFirstPerson = Person->GetAppearance()->IsHeadHidden();
	GetUpTime = FMath::Max(0.f, GetUpTime - DeltaSeconds);
	F.GetUpWeight = GetUpTime / GetUpSeconds;

	FindBoard(*Person);
	F.SeatPoint = Seat.Vehicle ? ToWorld.InverseTransformPosition(Person->GetActorLocation() + Person->GetSeatSlip()) : FVector::ZeroVector;
	FindRoof(*Person, DeltaSeconds);
	// Recoil has no clip of its own, so whatever plays moves the arms.
	F.bClipHands = IsAnyMontagePlaying();
	FindIdle(*Person, DeltaSeconds);

	// A kerb or a stair lifts the capsule within one frame. A slope does it little by little, and that is left alone.
	const double FloorNow = ToWorld.GetLocation().Z;
	const double Rise = FloorNow - LastFloorZ;
	if (bFloorKnown && F.Mode == EBCPoseMode::Ground && !Movement.IsFalling() && FMath::Abs(Rise) > F.Speed * DeltaSeconds * 0.9 + 1.5 && FMath::Abs(Rise) < 46.0)
	{
		F.StepSum += static_cast<float>(Rise);
		for (float& Offset : F.FootOffset)
		{
			Offset = FMath::Clamp(Offset - static_cast<float>(Rise), -45.f, 45.f);
		}
	}
	LastFloorZ = FloorNow;
	bFloorKnown = F.Mode == EBCPoseMode::Ground;
	TraceFeet(*Person, DeltaSeconds);
	FindWeapon(*Person);
	WatchGears(*Person, DeltaSeconds);
	FindHandTargets(*Person);
	FindReach(*Person);
	ReportSteps(*Person);
}

void UBCAnimInstance::FindStop(const ABCCharacter& Person, const FVector& Change, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	const UBCCharacterMovement& Movement = *Person.GetBCMovement();
	const FVector Way = Person.GetVelocity().GetSafeNormal2D();
	const float Brake = static_cast<float>(-FVector::DotProduct(Change, Way));
	SlowFor = F.bMoving && Brake > 550.f ? SlowFor + DeltaSeconds : 0.f;
	F.bStops = false;
	F.StopDistance = 0.f;
	if (!F.bMoving || Person.GetSeat().Vehicle || Movement.IsFalling())
	{
		return;
	}
	// Whoever steers knows it at once. Of the others only the speed is known, which comes in steps: two frames of hard braking are a stop.
	const bool bKnows = Person.GetLocalRole() != ROLE_SimulatedProxy;
	F.bStops = bKnows ? Movement.GetCurrentAcceleration().IsNearlyZero(1.0) && Brake > 0.f : SlowFor > 0.03f;
	if (F.bStops)
	{
		// v' = -(b + f v): the way that is left until v is zero.
		const float Friction = FMath::Max(0.05f, Movement.BrakingFriction * Movement.BrakingFrictionFactor);
		const float Constant = FMath::Max(100.f, Movement.GetMaxBrakingDeceleration());
		F.StopDistance = F.Speed / Friction - Constant / FMath::Square(Friction) * FMath::Loge(1.f + Friction * F.Speed / Constant);
	}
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
	F.bOnWheel = false;

	// The other hand of a gun is found by FindWeapon; here only crates, handles and the like.
	F.bPressing = F.Mode == EBCPoseMode::Down && Person.GetHelpless().bPressing;
	FVector Place;
	F.bPointing = F.Mode == EBCPoseMode::Down && Person.GetPointing(Place);
	if (F.bPointing)
	{
		F.PointAt = ToWorld.InverseTransformPosition(Place);
	}
	const ABCCharacter* Dragged = Person.GetDragging();
	F.bDragging = Dragged && Dragged->GetMesh() && F.Mode == EBCPoseMode::Ground;
	if (F.bDragging)
	{
		static const FName Collar(TEXT("neck"));
		F.bHandTarget[0] = true;
		F.HandTarget[0] = ToWorld.InverseTransformPosition(Dragged->GetMesh()->GetSocketLocation(Collar) + FVector(0.0, 0.0, 4.0));
	}

	FName Socket;
	const USceneComponent* Grip = Person.GetLeftHandGrip(Socket);
	if (Grip && !F.bDragging && F.Stance != EBCHoldStance::Pistol && F.Stance != EBCHoldStance::LongGun)
	{
		F.bHandTarget[0] = true;
		F.HandTarget[0] = ToWorld.InverseTransformPosition(Grip->GetSocketLocation(Socket));
	}
	if ((NextSackLook -= GetDeltaSeconds()) <= 0.f)
	{
		NextSackLook = 0.4f;
		bSackOnBack = false;
		Person.ForEachAttachedActors([this](AActor* Thing)
		{
			bSackOnBack |= Cast<IBCBagInterface>(Thing) != nullptr;
			return !bSackOnBack;
		});
	}
	if (bSackOnBack && F.bNear && F.Mode == EBCPoseMode::Ground && !F.bAiming && !F.bHandTarget[0] && F.Stance != EBCHoldStance::LongGun && F.Stance != EBCHoldStance::Carry)
	{
		// The left hand has the neck of the sack, over the shoulder.
		F.bHandTarget[0] = true;
		F.HandTarget[0] = F.Forward * 15.0 - F.Right * 17.0 + FVector(0.0, 0.0, 134.0 - (F.bCrouched ? 34.0 : 0.0));
	}
	if (Person.IsDrivingVehicle())
	{
		const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Person.GetSeat().Vehicle.Get());
		// The clips hold the reins; without them the hands go where the vehicle says, as before.
		const bool bReins = F.bTeam && F.AnimSet && F.AnimSet->Find(TEXT("wagon_drive"));
		if (Vehicle && !bReins && !TurnWheel(Person, FMath::Max(0.001f, GetDeltaSeconds())))
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FVector Wheel = Vehicle->GetWheelGrip(Side == 0).GetLocation();
				// A vehicle without a wheel in reach gives nothing useful.
				if (FVector::DistSquared(Wheel, Person.GetActorLocation()) < FMath::Square(140.0))
				{
					F.bHandTarget[Side] = true;
					F.bOnWheel = F.SeatPose == EBCSeatPose::Drive;
					F.HandTarget[Side] = ToWorld.InverseTransformPosition(Wheel);
				}
			}
		}
	}
	if (F.Mode == EBCPoseMode::Seat && F.SeatPose == EBCSeatPose::Stand && F.Stance != EBCHoldStance::LongGun)
	{
		// The hand on the side of the car holds on to the edge of the roof, unless there is a gun in it.
		const AActor* Car = Person.GetSeat().Vehicle.Get();
		const bool bRightBoard = Car && Car->GetActorTransform().InverseTransformPosition(Person.GetActorLocation()).Y > 0.0;
		const int32 Inner = bRightBoard ? 0 : 1;
		if (Car && (Inner == 0 || F.Stance != EBCHoldStance::Pistol))
		{
			F.bHandTarget[Inner] = true;
			F.HandTarget[Inner] = F.SeatPoint + F.Right * (Inner == 0 ? -42.0 : 42.0) + F.Forward * 20.0 + FVector(0.0, 0.0, 50.0);
		}
	}
	// A clip that needs the hands gets them.
	if (F.bClipHands)
	{
		F.bHandTarget[0] = F.bHandTarget[1] = false;
	}
}

void UBCAnimInstance::FindReach(const ABCCharacter& Person)
{
	FBCAnimFrame& F = *Frame;
	F.bReaching = false;
	F.ReachBend = 0.f;
	F.ReachDrop = 0.f;
	F.bKneel = false;
	F.bKneelEnds = GetWorld()->GetTimeSeconds() - KneeledAt < 0.6;
	if (GetWorld()->GetTimeSeconds() < BraceUntil && F.Mode == EBCPoseMode::Ground && Person.GetCondition() == EBCCondition::Able)
	{
		const FVector Hold = GetSkelMeshComponent()->GetComponentTransform().InverseTransformPosition(BraceAt);
		// The free hand first; the one with a gun stays with the gun.
		const int32 Side = F.Stance == EBCHoldStance::Pistol || FVector::DotProduct(Hold, F.Right) < 0.0 ? 0 : 1;
		if (F.Stance != EBCHoldStance::LongGun && Hold.SizeSquared2D() < FMath::Square(95.0))
		{
			F.bReaching = true;
			F.ReachPalm = 0;
			F.bHandTarget[Side] = true;
			F.HandTarget[Side] = Hold + F.Right * (Side == 0 ? -16.0 : 16.0);
			return;
		}
	}
	const FBCReach& Reach = Person.GetReach();
	const float Age = static_cast<float>(GetWorld()->GetTimeSeconds() - Reach.Start);
	if (!Reach.bActive || !F.bNear || F.Mode != EBCPoseMode::Ground || F.bAiming || F.bDragging || F.Speed > 180.f || Person.GetCondition() != EBCCondition::Able)
	{
		return;
	}
	static const FName Give(TEXT("give"));
	static const FName Feet[] = { TEXT("fix_wheel"), TEXT("kick_door"), TEXT("revive"), TEXT("bandage"), TEXT("shout"), TEXT("eat"), TEXT("drink") };
	static const FName Both[] = { TEXT("grab_money"), TEXT("search") };
	static const FName Tools[] = { TEXT("pry"), TEXT("repair"), TEXT("work") };
	static const FName Fine[] = { TEXT("crack_safe"), TEXT("pick_lock") };
	const auto Is = [&Reach](TArrayView<const FName> Names) { return Names.Contains(Reach.Clip); };
	// There by 0.1 s, back from 0.5 s on; the easing of the hands makes a movement of it.
	static const FName Kneel(TEXT("kneel"));
	const double Height = Reach.At.Z - GetSkelMeshComponent()->GetComponentLocation().Z;
	const bool bLow = Height < 66.0 && !F.bCrouched && F.AnimSet && F.AnimSet->Find(Kneel);
	const float Ends = Reach.Clip == Give ? 1.f : bLow ? 0.62f : 0.48f;
	if (Is(Feet) || (!Reach.bLoop && Age > Ends))
	{
		return;
	}
	const FTransform& ToWorld = GetSkelMeshComponent()->GetComponentTransform();
	FVector At = ToWorld.InverseTransformPosition(Reach.At);
	const double Ahead = FVector::DotProduct(At, F.Forward);
	if (Ahead < -10.0 || At.SizeSquared2D() > FMath::Square(170.0))
	{
		// They have turned away or walked on.
		return;
	}
	// As far as arms and a bent back reach. What lies low they get down on one knee for, as soon as they stand before it.
	F.bKneel = bLow;
	F.bKneelEnds |= bLow;
	KneeledAt = bLow ? GetWorld()->GetTimeSeconds() : KneeledAt;
	At.Z = FMath::Max(At.Z, bLow ? 9.0 : 25.0);
	F.ReachDrop = bLow ? FMath::Clamp(static_cast<float>(30.0 - At.Z) * 0.4f, 0.f, 9.f) : FMath::Clamp(static_cast<float>(86.0 - At.Z) * 0.85f, 0.f, 40.f);
	const FVector Shoulder = bLow ? F.Forward * 12.0 + FVector(0.0, 0.0, 86.0) : F.Forward * (4.0 - F.ReachDrop * 0.28) + FVector(0.0, 0.0, 138.0 - F.ReachDrop);
	const double Far = FVector::Dist(At, Shoulder);
	F.ReachBend = bLow ? FMath::Clamp(static_cast<float>(Far - 48.0) * 1.35f, 0.f, 58.f) : FMath::Clamp(static_cast<float>(Far - 58.0) * 0.9f + static_cast<float>(95.0 - At.Z) * 0.35f, 0.f, 38.f);
	At = Shoulder + (At - Shoulder).GetClampedToMaxSize(bLow ? 110.0 : 72.0 + F.ReachBend * 0.8);
	F.bReaching = true;
	F.ReachPalm = Reach.Clip == Give ? 2 : Is(Both) ? 1 : 0;
	F.bHandTarget[1] = true;
	F.HandTarget[1] = At;
	if (Is(Both))
	{
		// One hand after the other between the drawer and the bag at the left hip.
		const FVector Bag = bLow ? At - F.Forward * 16.0 + FVector(0.0, 0.0, 9.0) : F.Forward * 20.0 - F.Right * 16.0 + FVector(0.0, 0.0, 96.0);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float Beat = Age * 4.6f + (Side == 0 ? UE_PI : 0.f);
			const float There = FMath::SmoothStep(0.f, 1.f, 0.5f + 0.65f * FMath::Cos(Beat));
			const FVector Spot = At + F.Right * ((Side == 0 ? -9.0 : 9.0) + 4.0 * FMath::Sin(Age * 1.7f + Side)) + F.Forward * (3.0 * FMath::Sin(Age * 2.3f + Side * 2.f));
			F.bHandTarget[Side] = true;
			F.HandTarget[Side] = FMath::Lerp(Bag, Spot, static_cast<double>(There)) + FVector(0.0, 0.0, 7.0 * FMath::Sin(There * UE_PI));
		}
	}
	else if (Is(Tools))
	{
		// The weight of the body on the bar, let go, again.
		const float Push = FMath::Pow(0.5f + 0.5f * FMath::Sin(Age * 4.4f), 2.f);
		F.HandTarget[1] = At + F.Forward * (-9.0 + 6.0 * Push) + FVector(0.0, 0.0, 5.0 - 9.0 * Push);
		F.bHandTarget[0] = true;
		F.HandTarget[0] = At - F.Right * 15.0 + F.Forward * (-13.0 + 8.0 * Push) + FVector(0.0, 0.0, 10.0 - 13.0 * Push);
	}
	else if (Is(Fine))
	{
		// Two fingers that turn a little and wait, the other hand flat beside it.
		const float Turns = FMath::Sin(Age * 2.1f) * (0.4f + 0.6f * FMath::PerlinNoise1D(Age * 0.8f));
		F.HandTarget[1] = At + F.Right * (1.8 * Turns) + FVector(0.0, 0.0, 1.2 * Turns);
		F.bHandTarget[0] = true;
		F.HandTarget[0] = At - F.Right * 19.0 + FVector(0.0, 0.0, 7.0);
	}
	if (F.GazeWeight < 0.95f && !Person.GetGazeTarget())
	{
		F.GazeDirection = (At - FVector(0.0, 0.0, 160.0)).GetSafeNormal();
		F.GazeWeight = 0.8f;
	}
}

void UBCAnimInstance::FindWeapon(const ABCCharacter& Person)
{
	FBCAnimFrame& F = *Frame;
	const USkeletalMeshComponent* Mesh = GetSkelMeshComponent();
	const USkeletalMesh* Asset = Mesh->GetSkeletalMeshAsset();
	if (Asset && MeasuredMesh.Get() != Asset)
	{
		MeasuredMesh = Asset;
		F.Hands.Read(Asset->GetRefSkeleton());
	}
	F.Grip = nullptr;
	if (!Asset || F.Stance == EBCHoldStance::None || F.Stance == EBCHoldStance::Carry)
	{
		return;
	}
	const IBCCombatantInterface* Combatant = Person.GetCombatant();
	F.Grip = FBCGrip::Find(Combatant ? Combatant->GetEquipped() : NAME_None, F.Stance);
	F.GunInHand = F.Hands.Hold(*F.Grip);
	F.ForeGrip = F.Grip->Fore;

	// The weapon is the model that hangs on the right hand, or on the bone "weapon" in it.
	for (USceneComponent* Child : Mesh->GetAttachChildren())
	{
		if (!Child || !Child->IsA<UMeshComponent>() || !Child->IsVisible())
		{
			continue;
		}
		const FName Holder = Mesh->GetSocketBoneName(Child->GetAttachSocketName());
		if (Holder != HandRight && Holder != HolderBone)
		{
			continue;
		}
		if (!Child->GetRelativeScale3D().Equals(FVector::OneVector, 0.01))
		{
			// A box in place of a model that is not there. BCCombat moves it itself.
			continue;
		}
		// Whoever attached it puts it at the zero point of the bone, whose axes are not those of a gun.
		const FTransform Lies = Holder == HandRight ? F.GunInHand : F.GunInHand.GetRelativeTransform(F.Hands.WeaponBone);
		if (!Child->GetRelativeLocation().Equals(Lies.GetLocation(), 0.05) || !Child->GetRelativeRotation().Quaternion().Equals(Lies.GetRotation(), 0.002))
		{
			Child->SetRelativeLocationAndRotation(Lies.GetLocation(), Lies.GetRotation());
		}
		FName Socket;
		const USceneComponent* Fore = Person.GetLeftHandGrip(Socket);
		if (Fore)
		{
			// In the space of the gun, so that the hand does not run a frame behind it.
			const FVector At = Child->GetComponentTransform().InverseTransformPosition(Fore->GetSocketLocation(Socket));
			if (At.SizeSquared() < FMath::Square(70.0))
			{
				F.ForeGrip = At;
			}
		}
		break;
	}
}

void UBCAnimInstance::FindBoard(const ABCCharacter& Person)
{
	FBCAnimFrame& F = *Frame;
	const FBCBoard& Board = Person.GetBoard();
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Board.Vehicle.Get());
	const double Now = GetWorld()->GetTimeSeconds();
	// A little longer than it lasts: the clip still fades out while the person already sits or walks.
	if (!Vehicle || (!Board.bActive && Now - Board.Ended > 0.6))
	{
		return;
	}
	const FTransform& ToWorld = GetSkelMeshComponent()->GetComponentTransform();
	const FTransform Point = Board.bLeaving ? ToWorld : Board.Door * Board.Vehicle->GetActorTransform();
	F.Board.Clip = Board.Clip;
	F.Board.bLeaving = Board.bLeaving;
	F.Board.bLeftSide = Board.bLeftSide;
	F.Board.bFromBench = Board.bFromBench;
	F.Board.bStays = Board.bStays;
	F.Board.bRear = Board.bRear;
	F.Board.Time = Board.Time;
	F.Board.ToComponent = FTransform::Identity;
	if (!Board.bLeaving)
	{
		// From where they stood to the door point, not there at once: on other machines the capsule comes later than the clip.
		F.Board.ToComponent.Blend(FTransform::Identity, Point.GetRelativeTransform(ToWorld), Board.Share());
	}
	F.Board.Seat = Point.InverseTransformPosition(Vehicle->GetSeatTransform(Board.Seat).GetLocation());
	EBCDoorPoint On = EBCDoorPoint::Handle;
	FVector HandAt = FVector::ZeroVector;
	F.Board.HandWeight = BCCarClips::FindTouch(Board.Clip, Board.Time, Board.bLeftSide, Board.bRear, F.Board.Hand, On);
	if (F.Board.HandWeight > 0.f && Vehicle->GetDoorPoint(Board.Seat, Board.bLeftSide, On, HandAt))
	{
		F.Board.HandAt = ToWorld.InverseTransformPosition(HandAt);
	}
	else
	{
		F.Board.HandWeight = 0.f;
	}
	// Without the clip people stand at the door as before, and sit when they sit.
	if (Board.bActive && F.Mode != EBCPoseMode::Seat && F.Mode != EBCPoseMode::Down && F.AnimSet && F.AnimSet->Find(Board.Clip))
	{
		F.Mode = EBCPoseMode::Board;
		F.bUseMatching = false;
	}
}

void UBCAnimInstance::FindIdle(const ABCCharacter& Person, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	const FName Id = Person.GetCastId();
	if (F.PersonalIdle.IsNone() || IdleOwner != Id)
	{
		IdleOwner = Id;
		F.PersonalIdle = Id.IsNone() ? NAME_None : FName(*(TEXT("idle_") + Id.ToString().ToLower()));
		if (!F.AnimSet || !F.AnimSet->Find(F.PersonalIdle))
		{
			// The rest of the world shares two ways of waiting.
			F.PersonalIdle = F.Seed < 5.f ? FName(TEXT("idle_2")) : FName(TEXT("idle_3"));
			IdleOwner = F.AnimSet ? Id : FName(TEXT("?"));
		}
	}
	const bool bStill = F.Mode == EBCPoseMode::Ground && !F.bMoving && !F.bAiming && !F.bCrouched && !F.bClipHands && F.Stance == EBCHoldStance::None
		&& Person.GetCondition() == EBCCondition::Able && FMath::Abs(F.TurnRate) < 25.f && F.HitLean.SizeSquared() < 4.0;
	F.StillTime = bStill ? F.StillTime + DeltaSeconds : 0.f;
	if (!bStill)
	{
		OwnFrom = FMath::FRandRange(3.5f, 7.f);
		OwnTo = OwnFrom;
	}
	else if (F.StillTime >= OwnTo)
	{
		// Once through, then they simply stand for a while: the same gesture again and again is a doll.
		if (OwnTo > OwnFrom)
		{
			OwnFrom = OwnTo + FMath::FRandRange(9.f, 24.f);
		}
		const FBCClip* Own = F.AnimSet ? F.AnimSet->Find(F.PersonalIdle) : nullptr;
		OwnTo = OwnFrom + (Own && Own->Animation ? FMath::Clamp(Own->Animation->GetPlayLength() - 0.4f, 1.f, 14.f) : 5.f);
	}
	F.bOwnWay = bStill && F.StillTime > OwnFrom && F.StillTime < OwnTo;
}

bool UBCAnimInstance::TurnWheel(const ABCCharacter& Person, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Person.GetSeat().Vehicle.Get());
	FTransform Hub;
	float Radius = 0.f;
	float Degrees = 0.f;
	F.HornWeight = F.SillWeight = 0.f;
	if (!Vehicle || F.SeatPose != EBCSeatPose::Drive || !Vehicle->GetSteeringWheel(Hub, Radius, Degrees) || FVector::DistSquared(Hub.GetLocation(), Person.GetActorLocation()) > FMath::Square(140.0))
	{
		return false;
	}
	// Ten to two. Every hand keeps to its own half and never goes so low that it meets a thigh.
	static const float Home[2] = { 168.f, 12.f };
	static const float Low[2] = { 100.f, -20.f };
	static const float High[2] = { 200.f, 80.f };
	constexpr float RegripSeconds = 0.2f;
	if (!bRimKnown)
	{
		bRimKnown = true;
		LastWheel = Degrees;
		WheelRate = WheelQuiet = Cruising = 0.f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Rim[Side] = FRimHand();
			Rim[Side].At = Home[Side];
		}
	}
	// To the right is with the clock, and the angle gets smaller.
	const float Moved = LastWheel - Degrees;
	LastWheel = Degrees;
	WheelRate = FMath::FInterpTo(WheelRate, Moved / DeltaSeconds, DeltaSeconds, 12.f);
	WheelQuiet = FMath::Abs(WheelRate) < 25.f ? WheelQuiet + DeltaSeconds : 0.f;
	Cruising = F.LocalVelocity.IsZero() && Person.GetSeat().Vehicle->GetVelocity().SizeSquared() > FMath::Square(900.0) && FMath::Abs(Degrees) < 22.f && WheelQuiet > 0.5f && GearTime < 0.f ? Cruising + DeltaSeconds : 0.f;

	for (int32 Side = 0; Side < 2; ++Side)
	{
		FRimHand& Hand = Rim[Side];
		const FRimHand& Other = Rim[1 - Side];
		if (Hand.Moves >= 0.f)
		{
			Hand.Moves += DeltaSeconds / RegripSeconds;
			Hand.At = FMath::Lerp(Hand.From, Hand.To, FMath::SmoothStep(0.f, 1.f, FMath::Min(1.f, Hand.Moves)));
			Hand.Moves = Hand.Moves >= 1.f ? -1.f : Hand.Moves;
			continue;
		}
		Hand.At += Moved;
		const bool bOut = Hand.At < Low[Side] || Hand.At > High[Side];
		// Quiet again: back to where they rest, one after the other.
		const bool bBack = WheelQuiet > 0.45f + 0.3f * Side && FMath::Abs(Hand.At - Home[Side]) > 14.f;
		if ((bOut || bBack) && Other.Moves < 0.f)
		{
			Hand.From = Hand.At;
			Hand.To = !bOut ? Home[Side] : Hand.At < Low[Side] ? High[Side] - 8.f : Low[Side] + 8.f;
			Hand.Moves = 0.f;
		}
		else if (bOut)
		{
			// The other hand is in the air: the rim runs through this one.
			Hand.At = FMath::Clamp(Hand.At, Low[Side], High[Side]);
		}
	}

	const FTransform& ToWorld = GetSkelMeshComponent()->GetComponentTransform();
	const FVector Driver = Hub.GetRotation().GetAxisX() * -1.0;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const double Angle = FMath::DegreesToRadians(static_cast<double>(Rim[Side].At));
		const double Lift = Rim[Side].Moves >= 0.f ? FMath::Sin(Rim[Side].Moves * UE_PI) * 5.0 : 0.0;
		const FVector Place = Hub.TransformPositionNoScale(FVector(0.0, FMath::Cos(Angle), FMath::Sin(Angle)) * (Radius + Lift * 0.4)) + Driver * Lift;
		F.bHandTarget[Side] = true;
		F.HandTarget[Side] = ToWorld.InverseTransformPosition(Place);
		F.RimTurn[Side] = Rim[Side].At - Home[Side];
	}
	F.bOnWheel = true;
	F.WheelDegrees = Degrees;
	F.HornAt = ToWorld.InverseTransformPosition(Hub.GetLocation() + Driver * 3.0);
	F.HornWeight = bHornNow && GearTime < 0.f ? 1.f : 0.f;
	// A long straight road: the left arm goes into the window. Some do it soon, some hardly ever.
	F.SillWeight = Cruising > 5.f + F.Seed * 1.3f && !F.bAiming ? 1.f : 0.f;
	F.SillAt = F.SeatPoint + F.Forward * 24.0 - F.Right * 30.0 + FVector(0.0, 0.0, 41.0);
	return true;
}

void UBCAnimInstance::FindRoof(ABCCharacter& Person, float DeltaSeconds)
{
	using namespace BCCarRoofs;
	/** How much ducking saves. */
	constexpr float DuckSaves = 8.5f;

	FBCAnimFrame& F = *Frame;
	const AActor* Car = F.Mode == EBCPoseMode::Seat && (F.SeatPose == EBCSeatPose::Drive || F.SeatPose == EBCSeatPose::Passenger) ? Person.GetSeat().Vehicle.Get() : nullptr;
	if (!Car)
	{
		// Also when the car was destroyed under them: then the pointer is empty by itself.
		RoofOf = nullptr;
		Roof = 0.f;
	}
	else if (RoofOf.Get() != Car)
	{
		RoofOf = Car;
		Roof = 0.f;
		if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car))
		{
			FBCVehicleReadout Readout;
			Vehicle->GetReadout(Readout);
			if (Readout.Model.IsNone())
			{
				// The look of the car has not arrived on this machine yet: asked again.
				RoofOf = nullptr;
			}
			Roof = GetHeight(Readout.Model);
		}
	}
	const float Wanted = Roof > 0.f ? FMath::Clamp((Crown + HatRoom + 1.f - Roof) / DuckSaves, 0.f, 1.f) : 0.f;
	Duck = FMath::FInterpTo(Duck, Wanted, DeltaSeconds, 5.f);
	F.Duck = Duck;
	// Where even that is not enough the hat comes off, as it did in those cars.
	Person.GetAppearance()->SetHatOff(Roof > 0.f && Roof + DuckSaves * Wanted < Crown + HatRoom - 1.f);
}

void UBCAnimInstance::HoldReins(const IBCVehicleInterface* Wagon, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	float Going = 0.f;
	if (Wagon)
	{
		FBCVehicleReadout Readout;
		Wagon->GetReadout(Readout);
		Going = FMath::Abs(Readout.Speed);
	}
	// Seen from the wagon alone, so it is right for everybody else's driver too: off with a flick, slower with a pull.
	const float Change = Wagon ? (Going - TeamSpeed) / FMath::Max(DeltaSeconds, 0.001f) : 0.f;
	FlickLeft = Wagon && TeamSpeed < 25.f && Going >= 25.f && FlickLeft < -2.f ? 0.85f : FMath::Max(-10.f, FlickLeft - DeltaSeconds);
	TeamSpeed = Going;
	const float Wanted = Wagon && Going > 15.f && Change < -60.f ? FMath::GetMappedRangeValueClamped(FVector2f(60.f, 260.f), FVector2f(0.35f, 1.f), -Change) : 0.f;
	ReinPull = FMath::FInterpTo(ReinPull, Wanted, DeltaSeconds, Wanted > ReinPull ? 7.f : 2.2f);
	F.ReinPull = ReinPull < 0.02f ? 0.f : ReinPull;
	F.bReinFlick = FlickLeft > 0.f;
}

void UBCAnimInstance::WatchGears(const ABCCharacter& Person, float DeltaSeconds)
{
	FBCAnimFrame& F = *Frame;
	F.GearWeight = 0.f;
	const IBCVehicleInterface* Vehicle = F.bNear && !F.bTeam && F.SeatPose == EBCSeatPose::Drive && Person.IsDrivingVehicle() ? Cast<IBCVehicleInterface>(Person.GetSeat().Vehicle.Get()) : nullptr;
	if (!Vehicle)
	{
		LastGear = 0;
		GearTime = -1.f;
		bHornNow = false;
		bRimKnown = false;
		return;
	}
	NextGearLook -= DeltaSeconds;
	if (NextGearLook <= 0.f)
	{
		NextGearLook = 0.12f;
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		bHornNow = Readout.bHorn;
		if (Readout.Gear != LastGear && Readout.Gear != 0 && LastGear != 0 && GearTime < 0.f)
		{
			GearTime = 0.f;
		}
		LastGear = Readout.Gear != 0 ? Readout.Gear : LastGear;
	}
	if (GearTime >= 0.f)
	{
		GearTime += DeltaSeconds;
		F.GearWeight = FMath::Clamp(FMath::Min(GearTime / 0.24f, (ShiftSeconds - GearTime) / 0.28f), 0.f, 1.f);
		if (GearTime > ShiftSeconds)
		{
			GearTime = -1.f;
		}
	}
	// A long lever from the floor, between driver and passenger; it is pushed ahead and pulled back.
	F.GearKnob = F.SeatPoint + F.Forward * (45.0 + 5.0 * FMath::Sin(GearTime * 9.f)) + F.Right * 27.0 + FVector(0.0, 0.0, 5.0);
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
	if (!Target && !F.bAiming && F.Speed < 250.f && F.bNear && GetWorld()->GetTimeSeconds() < VoiceUntil)
	{
		// Only as far as a neck turns: nobody listens over the shoulder for long.
		const AActor* Other = Voice.Get();
		const FVector Way = Other ? (Other->GetActorLocation() - Eyes).GetSafeNormal2D() : FVector::ZeroVector;
		Target = FVector::DotProduct(Way, Person.GetActorForwardVector()) > -0.2 ? Other : nullptr;
	}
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
		// Where the player looks; running people look where they go. Left alone for a while, they look about in their own way.
		F.GazeDirection = F.AimDirection;
		F.GazeWeight = F.bAiming ? 1.f : F.bSprinting ? 0.25f : F.StillTime > 3.f ? 0.2f : 0.75f;
	}
	else
	{
		// Into the curve, before the body comes round.
		const float Lead = FMath::Clamp(F.TurnRate * 0.25f, -40.f, 40.f);
		F.GazeDirection = FRotator(0.0, Lead, 0.0).RotateVector(F.Forward);
		F.GazeWeight = FMath::Clamp(0.3f + FMath::Abs(Lead) / 50.f, 0.f, 0.95f);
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
