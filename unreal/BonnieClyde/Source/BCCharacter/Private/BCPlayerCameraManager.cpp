#include "BCPlayerCameraManager.h"

#include "BCAppearanceComponent.h"
#include "BCCarRoofs.h"
#include "BCCharacter.h"
#include "BCFeel.h"
#include "BCPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace
{
	const FName CameraHeadBone(TEXT("head"));

	float Follow(float Rate, float DeltaTime)
	{
		return 1.f - FMath::Exp(-Rate * DeltaTime);
	}
}

ABCPlayerCameraManager::ABCPlayerCameraManager()
{
	DefaultFOV = 82.f;
	ViewPitchMin = -72.f;
	ViewPitchMax = 68.f;
}

void ABCPlayerCameraManager::AddRecoil(float Pitch, float Yaw)
{
	Recoil += FVector2D(Pitch, Yaw);
}

ABCCharacter* ABCPlayerCameraManager::FindPerson(const AActor* Target) const
{
	if (const ABCCharacter* Person = Cast<ABCCharacter>(Target))
	{
		return const_cast<ABCCharacter*>(Person);
	}
	// While driving, the view target is the car.
	const ABCPlayerController* Player = Cast<ABCPlayerController>(GetOwningPlayerController());
	ABCCharacter* Home = Player ? Player->GetHomeCharacter() : nullptr;
	return Home && Target && Home->GetSeat().Vehicle == Target ? Home : nullptr;
}

float ABCPlayerCameraManager::Clear(const FVector& A, const FVector& B, float Radius, const ABCCharacter& Person) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCCamera), false, &Person);
	if (const AActor* Car = Person.GetSeat().Vehicle)
	{
		Params.AddIgnoredActor(Car);
	}
	FHitResult Hit;
	float Free = 1.f;
	if (GetWorld()->SweepSingleByChannel(Hit, A, B, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(Radius), Params))
	{
		Free = Hit.bStartPenetrating ? 0.f : Hit.Time;
	}
	FHitResult Metal;
	if (!Person.GetSeat().Vehicle && GetWorld()->SweepSingleByObjectType(Metal, A, B, FQuat::Identity, FCollisionObjectQueryParams(ECC_Vehicle), FCollisionShape::MakeSphere(Radius), Params) && !Metal.bStartPenetrating)
	{
		// Cars let the channel of the camera through, for the sake of the one who drives. On foot it stays outside of them.
		Free = FMath::Min(Free, Metal.Time);
	}
	return Free;
}

void ABCPlayerCameraManager::UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime)
{
	ABCCharacter* Person = FindPerson(OutVT.Target);
	if (!Person)
	{
		for (const TWeakObjectPtr<AActor>& Old : InsideOf)
		{
			if (PCOwner)
			{
				PCOwner->HiddenActors.Remove(Old.Get());
			}
		}
		InsideOf.Reset();
		Super::UpdateViewTarget(OutVT, DeltaTime);
		return;
	}

	// Another character: start from where the camera was.
	if (LastPerson.Get() != Person)
	{
		if (LastPerson.IsValid())
		{
			LastPerson->GetAppearance()->SetFirstPerson(false);
			bHeadHidden = false;
			const float Far = static_cast<float>(FVector::Distance(LastPerson->GetActorLocation(), Person->GetActorLocation()));
			SweepFrom = GetCameraCacheView();
			SweepTime = 0.f;
			SweepLength = FMath::Clamp(0.8f + Far / 30000.f, 0.8f, 3.2f);
			bCarSweep = false;
			SweepHeight = Far < 1500.f ? 0.f : FMath::Clamp(Far * 0.3f, 300.f, 14000.f);
			if (PCOwner)
			{
				PCOwner->SetControlRotation(FRotator(-6.f, Person->GetActorRotation().Yaw, 0.f));
			}
		}
		LastPerson = Person;
		bFresh = true;
	}

	SinceLook += DeltaTime;
	Clock += DeltaTime;
	FMinimalViewInfo View;
	View.FOV = BaseFov + FovOffset;
	View.bConstrainAspectRatio = false;
	AActor* Car = Person->GetSeat().Vehicle;
	if (bWasInCar != (Car != nullptr))
	{
		bWasInCar = Car != nullptr;
		if (!bFresh)
		{
			SweepFrom = GetCameraCacheView();
			SweepTime = 0.f;
			SweepLength = bFirstPerson ? 0.45f : 0.9f;
			SweepHeight = 0.f;
			bCarSweep = true;
		}
		bFresh = true;
	}

	TalkLeft = FMath::Max(0.f, TalkLeft - DeltaTime);
	if (TalkLeft > 0.f && PCOwner && !Car && SinceLook > 0.05f && TalkWith.IsValid())
	{
		// Beside the shoulder of the player, not behind their back and not in the middle.
		FRotator Now = PCOwner->GetControlRotation();
		const FVector To = TalkWith->GetActorLocation() - Person->GetActorLocation();
		const double Off = FMath::FindDeltaAngleDegrees(static_cast<double>(Now.Yaw), static_cast<double>(To.Rotation().Yaw));
		const double Free = bFirstPerson ? 4.0 : 18.0;
		const double Share = Follow(7.f, DeltaTime);
		const double Pitch = FRotator::NormalizeAxis(Now.Pitch);
		Now.Yaw += (Off - FMath::Clamp(Off, -Free, Free)) * Share;
		Now.Pitch = Pitch + (FMath::Clamp(Pitch, -16.0, 2.0) - Pitch) * Share;
		PCOwner->SetControlRotation(Now);
	}
	const bool bFirst = bFirstPerson && !Person->IsDowned() && !Person->IsRagdoll() && Person->GetCondition() == EBCCondition::Able && (!IsSweeping() || bCarSweep);
	if (bFirst)
	{
		FirstPerson(*Person, DeltaTime, View);
	}
	else if (Car)
	{
		Vehicle(*Person, *Car, DeltaTime, View);
	}
	else
	{
		ThirdPerson(*Person, DeltaTime, View);
	}
	// The wall behind leaves no room: their own body goes from this eye alone, with what it carries. Not as in the first person, which moves the gun as well.
	bBodyInWay = !bFirst && !Car && !IsSweeping() && DistanceNow < (bBodyInWay ? 85.f : 70.f);
	// In a room one looks down at the floor, not from the ceiling. The gun may point anywhere.
	const float Lowest = bFirst || Car ? -72.f : FMath::Lerp(-72.f, -38.f, Room * (1.f - Aim));
	// Whoever looks lower than that already, after aiming at somebody on the floor, is not turned up again.
	ViewPitchMin = PCOwner ? FMath::Clamp(static_cast<float>(FRotator::NormalizeAxis(PCOwner->GetControlRotation().Pitch)), -72.f, Lowest) : Lowest;
	const bool bHide = bFirst;
	if (bHide != bHeadHidden)
	{
		bHeadHidden = bHide;
		Person->GetAppearance()->SetFirstPerson(bHide);
	}
	Lens = View.FOV;

	// Recoil settles by itself; shaking is noise that dies away.
	Recoil *= FMath::Exp(-11.f * DeltaTime);
	Shake = FMath::Max(0.f, Shake - DeltaTime * 1.7f);
	const float Power = Shake * Shake;
	// Bullets follow the camera: while aiming it rolls and hardly turns, or every blow would throw the shot.
	const float Throw = FMath::Lerp(3.2f, 0.9f, Aim);
	View.Rotation.Pitch += Recoil.X + Power * Throw * FMath::PerlinNoise1D(Clock * 21.f);
	View.Rotation.Yaw += Recoil.Y + Power * Throw * FMath::PerlinNoise1D(Clock * 23.f + 100.f);
	View.Rotation.Roll += Power * 2.4f * FMath::PerlinNoise1D(Clock * 19.f + 200.f);

	Sweep(DeltaTime, View);
	bFresh = false;

	View.PerspectiveNearClipPlane = bFirst ? 6.f : -1.f;
	OutVT.POV = View;
	ApplyCameraModifiers(DeltaTime, OutVT.POV);
	SetActorLocationAndRotation(OutVT.POV.Location, OutVT.POV.Rotation, false);
	HideWhatWeAreIn(*Person, OutVT.POV.Location);
	UpdateCameraLensEffects(OutVT);
}

void ABCPlayerCameraManager::HideWhatWeAreIn(const ABCCharacter& Person, const FVector& Eye)
{
	if (!PCOwner)
	{
		return;
	}
	for (const TWeakObjectPtr<AActor>& Old : InsideOf)
	{
		PCOwner->HiddenActors.Remove(Old.Get());
	}
	InsideOf.Reset();
	if (bBodyInWay)
	{
		AActor* Self = const_cast<ABCCharacter*>(&Person);
		TArray<AActor*> Mine;
		Self->GetAttachedActors(Mine, true, true);
		Mine.Add(Self);
		for (AActor* One : Mine)
		{
			if (One && !PCOwner->HiddenActors.Contains(One))
			{
				PCOwner->HiddenActors.Add(One);
				InsideOf.Add(One);
			}
		}
	}
	// Nobody sees the inside of a head, a hat or the car behind: for this eye alone they are not there while it is in them.
	TArray<FOverlapResult> Found;
	FCollisionObjectQueryParams Kinds(ECC_Pawn);
	Kinds.AddObjectTypesToQuery(ECC_Vehicle);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCCameraInside), false, &Person);
	if (const AActor* Car = Person.GetSeat().Vehicle ? Person.GetSeat().Vehicle.Get() : Person.GetBoard().bActive ? Person.GetBoard().Vehicle.Get() : nullptr)
	{
		// Also while they climb in: the car must not vanish in that moment.
		Params.AddIgnoredActor(Car);
	}
	GetWorld()->OverlapMultiByObjectType(Found, Eye, FQuat::Identity, Kinds, FCollisionShape::MakeSphere(14.f), Params);
	const auto Hide = [this](AActor* One)
	{
		if (One && !PCOwner->HiddenActors.Contains(One))
		{
			PCOwner->HiddenActors.Add(One);
			InsideOf.Add(One);
		}
	};
	for (const FOverlapResult& Result : Found)
	{
		AActor* One = Result.GetActor();
		if (!One || One == Person.GetAttachParentActor() || (One->GetAttachParentActor() && One->GetAttachParentActor() == Person.GetSeat().Vehicle))
		{
			continue;
		}
		Hide(One);
		// Whoever sits in it, and what they carry
		TArray<AActor*> With;
		One->GetAttachedActors(With, true, true);
		for (AActor* Other : With)
		{
			if (Other != &Person)
			{
				Hide(Other);
			}
		}
	}
}

void ABCPlayerCameraManager::ThirdPerson(ABCCharacter& Person, float DeltaTime, FMinimalViewInfo& View)
{
	const UBCCharacterMovement& Movement = *Person.GetBCMovement();
	const FRotator Control = PCOwner ? PCOwner->GetControlRotation() : Person.GetActorRotation();
	const bool bAiming = Movement.bWantsAim && !Person.IsDowned();
	const bool bSwim = Movement.IsBCMode(EBCMoveMode::Swim);
	const bool bCover = Movement.IsBCMode(EBCMoveMode::Cover);

	Aim = FMath::Lerp(Aim, bAiming ? 1.f : 0.f, Follow(bAiming ? 18.f / FMath::Max(0.1f, BCFeel::Get(BCFeel::AimTime)) : 12.f, DeltaTime));
	Sprint = FMath::Lerp(Sprint, Movement.State.bSprinting ? 1.f : 0.f, Follow(4.f, DeltaTime));

	// In cover the camera looks past the open side.
	if (bCover)
	{
		const FVector WallRight = FVector::CrossProduct(Movement.State.Normal, FVector::UpVector);
		const float Facing = FVector::DotProduct(Control.Vector(), -Movement.State.Normal) > -0.2 ? 1.f : -1.f;
		if (!WallRight.IsNearlyZero())
		{
			Side = Movement.State.CoverSide * Facing;
		}
	}

	const UBCBuildingService* Houses = UBCBuildingService::Get(this);
	const float Indoors = Houses && Houses->GetBuildingAt(Person.GetActorLocation()) ? 1.f : 0.f;
	Room = bFresh ? Indoors : FMath::Lerp(Room, Indoors, Follow(4.f, DeltaTime));
	const bool bLies = Person.IsDowned() || Person.IsRagdoll();

	// Feet do not jerk the camera when the capsule shrinks.
	const float Half = Person.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Eye = Person.IsDowned() || Person.IsRagdoll() ? 70.f : bSwim ? 155.f : Person.bIsCrouched ? 112.f : FMath::Lerp(152.f, 134.f, Room);
	PivotHeight = bFresh ? Eye : FMath::Lerp(PivotHeight, Eye, Follow(9.f, DeltaTime));
	const FVector Base = Person.IsRagdoll() ? Person.GetMesh()->GetBoneLocation(TEXT("hips")) - FVector(0.f, 0.f, 20.f) : Person.GetMesh()->GetComponentLocation();
	const FVector Want = (Person.IsRagdoll() ? Base : Person.GetActorLocation() - FVector(0.f, 0.f, Half)) + FVector(0.f, 0.f, PivotHeight);
	if (bFresh || FVector::DistSquared(Pivot, Want) > FMath::Square(300.0))
	{
		Pivot = Want;
	}
	const float Flat = Follow(FMath::Lerp(17.f, 26.f, Aim), DeltaTime);
	Pivot.X = FMath::Lerp(Pivot.X, Want.X, static_cast<double>(Flat));
	Pivot.Y = FMath::Lerp(Pivot.Y, Want.Y, static_cast<double>(Flat));
	Pivot.Z = FMath::Lerp(Pivot.Z, Want.Z, static_cast<double>(Follow(11.f, DeltaTime)));

	FRotator Rotation = Control;
	if (bLookBack && !bAiming)
	{
		Rotation.Yaw += 180.f;
	}
	if (Person.IsDowned() || Person.IsRagdoll())
	{
		Rotation.Pitch = FMath::Min(FRotator::NormalizeAxis(Rotation.Pitch), -30.0);
	}
	const FVector Right = FRotationMatrix(FRotator(0.f, Rotation.Yaw, 0.f)).GetUnitAxis(EAxis::Y);

	// Without room behind it looks over the shoulder, further out, so that the back is not in the way.
	const float Tight = Room * FMath::GetMappedRangeValueClamped(FVector2f(80.f, 140.f), FVector2f(1.f, 0.f), DistanceNow);
	SideNow = FMath::Lerp(SideNow, FMath::Lerp(Shoulder, AimShoulder, FMath::Max(Aim, Tight)) * Side, Follow(bAiming ? 16.f : 9.f, DeltaTime));
	FVector Arm = Pivot + Right * SideNow + FVector(0.f, 0.f, 6.f + 6.f * Aim);
	Arm = FMath::Lerp(Pivot, Arm, static_cast<double>(Clear(Pivot, Arm, 14.f, Person)));

	const IBCCombatantInterface* Combatant = Person.GetCombatant();
	const float Zoom = Combatant ? FMath::Max(1.f, Combatant->GetAimZoom()) : 1.f;
	const float Outdoors = Distance * DistanceShare + 70.f * Sprint + (bCover ? 35.f : 0.f) + (Person.IsDowned() ? 90.f : 0.f);
	float Length = FMath::Lerp(FMath::Lerp(Outdoors, RoomDistance * FMath::Clamp(DistanceShare, 0.8f, 1.15f), Room), AimDistance, Aim);
	const float Pitch = static_cast<float>(FRotator::NormalizeAxis(Rotation.Pitch));
	if (Pitch > 6.f && !bAiming)
	{
		// Looking up from close to the ground
		Length *= 1.f - 0.35f * FMath::Clamp(Pitch / 57.f, 0.f, 1.f);
	}
	// In a room the eye stays at the height of the shoulders, whichever way it looks: never up under the ceiling, never down on the boards.
	FRotator Boom = Rotation;
	Boom.Pitch = FMath::Lerp(Pitch, FMath::Clamp(Pitch, -10.f, 8.f), bLies ? 0.f : Room);
	const FVector Back = Boom.Vector();
	const float Free = Length * Clear(Arm, Arm - Back * Length, 13.f, Person);
	// In at once, out gently.
	DistanceNow = bFresh || Free < DistanceNow ? FMath::Max(Free, 12.f) : FMath::Lerp(DistanceNow, Free, Follow(5.f, DeltaTime));

	View.Location = Arm - Back * DistanceNow;
	View.Rotation = Rotation;
	View.FOV = FMath::Lerp(BaseFov + FovOffset + (SprintFov - BaseFov) * Sprint, AimFov / Zoom, Aim);
}

void ABCPlayerCameraManager::FirstPerson(ABCCharacter& Person, float DeltaTime, FMinimalViewInfo& View)
{
	const UBCCharacterMovement& Movement = *Person.GetBCMovement();
	const AActor* Car = Person.GetSeat().Vehicle;
	if (Car)
	{
		FollowCar(Person, *Car, DeltaTime, true);
	}
	const FRotator Control = PCOwner ? PCOwner->GetControlRotation() : Person.GetActorRotation();
	const bool bAiming = Person.IsAimingNow();
	Aim = FMath::Lerp(Aim, bAiming ? 1.f : 0.f, Follow(16.f, DeltaTime));

	const FVector HeadAt = Person.GetMesh()->GetSocketLocation(CameraHeadBone);
	const FVector Yaw = FRotator(0.f, Control.Yaw, 0.f).Vector();
	FVector Want = HeadAt + FVector(0.f, 0.f, 9.f) + Yaw * 13.f;
	if (!Car && Movement.GetBCMode() == EBCMoveMode::None)
	{
		// The head of the animation swings more than eyes notice: take only a third of it.
		FVector Calm = Person.GetPawnViewLocation() + Yaw * 15.f;
		// Kerbs and stairs lift the body in one frame, the eyes take a moment.
		const double Feet = Person.GetActorLocation().Z - Person.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		FeetZ = bFresh || Movement.IsFalling() || FMath::Abs(Feet - FeetZ) > 60.0 ? Feet : FMath::Lerp(FeetZ, Feet, static_cast<double>(Follow(13.f, DeltaTime)));
		Calm.Z += FeetZ - Feet;
		// On the way into a car or out of it the eyes go with the head, all of it: they were left standing at the door and then jumped onto the seat.
		const FBCBoard& Board = Person.GetBoard();
		BoardEyes = FMath::FInterpConstantTo(BoardEyes, Board.bActive ? 1.f : 0.f, DeltaTime, 3.5f);
		Want = FMath::Lerp(Calm, Want, FMath::Lerp(0.33, 1.0, static_cast<double>(FMath::SmoothStep(0.f, 1.f, BoardEyes))));
	}
	if (Car)
	{
		if (RoofOf.Get() != Car)
		{
			RoofOf = Car;
			FBCVehicleReadout Readout;
			if (const IBCVehicleInterface* Metal = Cast<IBCVehicleInterface>(Car))
			{
				Metal->GetReadout(Readout);
			}
			EyesInCar = BCCarRoofs::GetEyes(Readout.Model);
		}
		if (EyesInCar > 0.f)
		{
			// Below the visor of a closed car, or one sees only the hood and no street. The head is hidden, nobody notices that it is higher.
			static const FName HipsBone(TEXT("hips"));
			Want.Z = FMath::Min(Want.Z, Person.GetMesh()->GetSocketLocation(HipsBone).Z + EyesInCar);
		}
	}
	const FVector Neck = HeadAt - Yaw * 4.f;
	Want = FMath::Lerp(Neck, Want, static_cast<double>(Clear(Neck, Want, 7.f, Person)));

	FRotator Rotation = Control;
	if (bLookBack)
	{
		Rotation.Yaw += 160.f;
	}
	const IBCCombatantInterface* Combatant = Person.GetCombatant();
	const float Zoom = Combatant ? FMath::Max(1.f, Combatant->GetAimZoom()) : 1.f;
	View.Location = Want;
	View.Rotation = Rotation;
	View.FOV = FMath::Lerp(FirstPersonFov + FovOffset, AimFov * 1.05f / Zoom, Aim);
	Pivot = Person.GetActorLocation();
	DistanceNow = 60.f;
}

void ABCPlayerCameraManager::FollowCar(const ABCCharacter& Person, const AActor& Car, float DeltaTime, bool bInside)
{
	const FRotator Pose = Car.GetActorRotation();
	const double Turned = bFresh ? 0.0 : FMath::FindDeltaAngleDegrees(CarYaw, Pose.Yaw);
	CarYaw = Pose.Yaw;
	const FVector Velocity = Car.GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size());
	const double Ahead = FVector::DotProduct(Velocity, Car.GetActorForwardVector());
	BackFor = Ahead < -150.0 ? BackFor + DeltaTime : 0.f;
	if (!PCOwner || Person.IsAimingNow())
	{
		return;
	}
	if (bFresh && Cast<IBCVehicleInterface>(&Car))
	{
		// Just got in, and not onto a chair: look where the car points, or without a mouse the first metres are driven looking at a door.
		PCOwner->SetControlRotation(FRotator(-9.0, Pose.Yaw, 0.0));
		return;
	}
	if (bInside)
	{
		// The head sits in the car and turns with it, also while the hand looks about.
		PCOwner->SetControlRotation(PCOwner->GetControlRotation() + FRotator(0.0, Turned, 0.0));
	}
	// Hands off the mouse: swing round behind the car.
	// Who does not steer looks where they like, and for longer.
	const bool bDrives = Person.GetSeat().Pose == EBCSeatPose::Drive || Person.GetSeat().Pose == EBCSeatPose::Motorcycle;
	if (SinceLook > (bDrives ? 0.9f : 5.f) && Speed > 100.f && !bLookBack)
	{
		// Backing out of a corner takes two seconds. The view stays where it is for that and turns round only for a longer way.
		const bool bReverse = BackFor > 2.5f && !bInside;
		double Yaw = Pose.Yaw + (bReverse ? 180.0 : 0.0);
		if (Ahead > 400.0 && !bInside)
		{
			// In a slide the eye wants to see where the car goes, not only where its nose points.
			Yaw += 0.4 * FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, Velocity.Rotation().Yaw), -50.0, 50.0);
		}
		const FRotator Behind(FMath::Clamp(static_cast<float>(FRotator::NormalizeAxis(Pose.Pitch)) * 0.6f - (bInside ? 3.f : 9.f), -30.f, 15.f), Yaw, 0.f);
		PCOwner->SetControlRotation(FMath::RInterpTo(PCOwner->GetControlRotation(), Behind, DeltaTime, BCFeel::Get(BCFeel::CarCamera) * FMath::GetMappedRangeValueClamped(FVector2f(100.f, 1500.f), FVector2f(1.4f, 3.2f), Speed)));
	}
}

void ABCPlayerCameraManager::Vehicle(ABCCharacter& Person, AActor& Car, float DeltaTime, FMinimalViewInfo& View)
{
	FVector Centre, Extent;
	Car.GetActorBounds(true, Centre, Extent);
	const FVector Velocity = Car.GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size());
	const float Size = FMath::Clamp(static_cast<float>(FMath::Max(Extent.X, Extent.Y)), 90.f, 450.f);
	const bool bAiming = Person.IsAimingNow();
	Aim = FMath::Lerp(Aim, bAiming ? 1.f : 0.f, Follow(15.f, DeltaTime));

	FollowCar(Person, Car, DeltaTime, false);

	FRotator Rotation = PCOwner ? PCOwner->GetControlRotation() : Car.GetActorRotation();
	if (bLookBack)
	{
		Rotation.Yaw += 180.f;
	}
	const FVector Forward = Rotation.Vector();
	const FVector Right = FRotationMatrix(FRotator(0.f, Rotation.Yaw, 0.f)).GetUnitAxis(EAxis::Y);

	// Sits on the car, not on its shaking body: height is smoothed, the plane follows exactly.
	const FVector Seat = Person.GetActorLocation() + FVector(0.f, 0.f, 62.f);
	FVector Top(Car.GetActorLocation().X, Car.GetActorLocation().Y, Centre.Z + Extent.Z * 0.55);
	if (Person.GetSeat().Pose == EBCSeatPose::Stand)
	{
		// Outside on the running board: the person is what one wants to see, and the road past them.
		Top = FMath::Lerp(Top, Seat, 0.55);
	}
	const FVector Want = FMath::Lerp(Top, Seat + Right * 48.f, static_cast<double>(Aim));
	if (bFresh)
	{
		Pivot = Want;
	}
	Pivot.X = Want.X;
	Pivot.Y = Want.Y;
	Pivot.Z = FMath::Lerp(Pivot.Z, Want.Z, static_cast<double>(Follow(9.f, DeltaTime)));

	// Smoothed, because an open door makes the car wider and a crash takes all its speed, both from one frame to the next.
	const float Close = (Size * 1.75f + 190.f) * DistanceShare;
	// Further back the faster it goes, two metres more at 80 km/h, and higher with it: one sees the next corner over the roof.
	const float Length = FMath::Lerp(Close + FMath::Clamp(Speed * 0.09f, 0.f, 210.f), 240.f, Aim);
	ArmNow = bFresh ? Length : FMath::Lerp(ArmNow, Length, Follow(5.f, DeltaTime));
	const FVector Rise(0.f, 0.f, 25.f + 0.24f * FMath::Clamp(ArmNow - Close, 0.f, 210.f));
	const FVector End = Pivot - Forward * ArmNow + Rise;
	float Way = Clear(Pivot, End, 20.f, Person);
	if (Way < 1.f && Speed > 200.f)
	{
		// A pole or a trunk between the eye and the car is gone in a tenth of a second. Without this the view jumped to the car at each one and crept back.
		const FVector Aside = Right * 75.0;
		Way = Clear(Pivot, End + Aside, 5.f, Person) >= 1.f && Clear(Pivot, End - Aside, 5.f, Person) >= 1.f ? 1.f : Way;
	}
	const float Free = ArmNow * Way;
	DistanceNow = bFresh || Free < DistanceNow ? FMath::Max(Free, 60.f) : FMath::Lerp(DistanceNow, Free, Follow(3.5f, DeltaTime));

	View.Location = Pivot - Forward * DistanceNow + Rise;
	View.Rotation = Rotation;
	View.FOV = FMath::Lerp(BaseFov + FovOffset + FMath::Clamp((Speed - 1200.f) * 0.006f, 0.f, 10.f), AimFov, Aim);
	SideNow = 0.f;
}

void ABCPlayerCameraManager::Sweep(float DeltaTime, FMinimalViewInfo& View)
{
	if (SweepLength <= 0.f)
	{
		return;
	}
	// One long frame is not the whole way, or the view would jump there after all.
	SweepTime += FMath::Min(DeltaTime, 0.1f);
	const float A = FMath::Clamp(SweepTime / SweepLength, 0.f, 1.f);
	if (A >= 1.f)
	{
		SweepLength = 0.f;
		return;
	}
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, A, 2.6f);
	const float Arc = FMath::Sin(A * UE_PI);
	View.Location = FMath::Lerp(SweepFrom.Location, View.Location, static_cast<double>(Eased)) + FVector(0.f, 0.f, Arc * SweepHeight);

	FRotator Rotation = FQuat::Slerp(SweepFrom.Rotation.Quaternion(), View.Rotation.Quaternion(), Eased).Rotator();
	// Looks down on the country while it flies over it.
	const float Down = Arc * FMath::Clamp(SweepHeight / 3000.f, 0.f, 1.f);
	Rotation.Pitch = FMath::Lerp(FRotator::NormalizeAxis(Rotation.Pitch), -62.0, static_cast<double>(Down));
	Rotation.Roll = 0.f;
	View.Rotation = Rotation;
	View.FOV = FMath::Lerp(SweepFrom.FOV, View.FOV, Eased) - Down * 14.f;
}
