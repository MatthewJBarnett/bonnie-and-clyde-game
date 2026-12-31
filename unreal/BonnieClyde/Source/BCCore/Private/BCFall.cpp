#include "BCFall.h"

#include "BCLog.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/ConstraintInstance.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "ReferenceSkeleton.h"
#include "UObject/Package.h"

namespace
{
	TAutoConsoleVariable<int32> CVarFallOwnBody(TEXT("bc.Fall.OwnBody"), 1, TEXT("1: the physics of a body is made from the bones of the person. 0: the file of the importer, if it is whole. For bodies that are made afterwards."));
	TAutoConsoleVariable<float> CVarFallMuscles(TEXT("bc.Fall.Muscles"), 1.f, TEXT("How hard a person who lives tries to catch themselves in a fall. 0: limp like the dead."));

	enum class EFallTowards : uint8 { Front, Back, Down };

	/** Centimetres for somebody of 175 cm, kilograms and degrees. */
	struct FFallPart
	{
		const TCHAR* Bone;
		/** Where the part ends. None: it goes on for Length in the direction of the part before it. */
		const TCHAR* EndBone;
		float Length;
		float Radius;
		float Mass;
		/** How the joint bends: from Middle - Reach to Middle + Reach in this direction. 0 is how the body was modelled, standing. */
		EFallTowards Towards;
		float Middle;
		float Reach;
		float Aside;
		float Twist;
	};

	const FFallPart FallParts[] = {
		{ TEXT("hips"), nullptr, 0.f, 11.f, 11.f, EFallTowards::Front, 0.f, 0.f, 0.f, 0.f },
		{ TEXT("spine"), TEXT("chest"), 0.f, 10.5f, 9.f, EFallTowards::Front, 10.f, 25.f, 14.f, 15.f },
		{ TEXT("chest"), TEXT("neck"), 0.f, 12.5f, 17.f, EFallTowards::Front, 8.f, 22.f, 12.f, 15.f },
		{ TEXT("head"), nullptr, 12.f, 8.5f, 5.f, EFallTowards::Front, 5.f, 38.f, 28.f, 50.f },
		{ TEXT("upper_arm_l"), TEXT("lower_arm_l"), 0.f, 4.5f, 2.2f, EFallTowards::Front, 45.f, 80.f, 65.f, 45.f },
		{ TEXT("upper_arm_r"), TEXT("lower_arm_r"), 0.f, 4.5f, 2.2f, EFallTowards::Front, 45.f, 80.f, 65.f, 45.f },
		{ TEXT("lower_arm_l"), TEXT("hand_l"), 0.f, 3.8f, 1.4f, EFallTowards::Front, 48.f, 78.f, 6.f, 35.f },
		{ TEXT("lower_arm_r"), TEXT("hand_r"), 0.f, 3.8f, 1.4f, EFallTowards::Front, 48.f, 78.f, 6.f, 35.f },
		{ TEXT("hand_l"), nullptr, 9.f, 3.6f, 0.7f, EFallTowards::Front, 0.f, 45.f, 20.f, 10.f },
		{ TEXT("hand_r"), nullptr, 9.f, 3.6f, 0.7f, EFallTowards::Front, 0.f, 45.f, 20.f, 10.f },
		{ TEXT("upper_leg_l"), TEXT("lower_leg_l"), 0.f, 7.2f, 7.5f, EFallTowards::Front, 40.f, 58.f, 28.f, 25.f },
		{ TEXT("upper_leg_r"), TEXT("lower_leg_r"), 0.f, 7.2f, 7.5f, EFallTowards::Front, 40.f, 58.f, 28.f, 25.f },
		{ TEXT("lower_leg_l"), TEXT("foot_l"), 0.f, 5.f, 3.6f, EFallTowards::Back, 65.f, 64.f, 5.f, 8.f },
		{ TEXT("lower_leg_r"), TEXT("foot_r"), 0.f, 5.f, 3.6f, EFallTowards::Back, 65.f, 64.f, 5.f, 8.f },
		{ TEXT("foot_l"), TEXT("toe_l"), 0.f, 4.f, 1.1f, EFallTowards::Down, 12.f, 28.f, 12.f, 10.f },
		{ TEXT("foot_r"), TEXT("toe_r"), 0.f, 4.f, 1.1f, EFallTowards::Down, 12.f, 28.f, 12.f, 10.f } };

	FBCFallReport GFallReport;

	/** Bodies that physics moves now. Whoever rests is not counted. */
	TArray<TWeakObjectPtr<const USkeletalMeshComponent>> GFalling;

	void SetFallDamping(USkeletalMeshComponent& Body, float Linear, float Angular)
	{
		for (FBodyInstance* One : Body.Bodies)
		{
			if (One)
			{
				One->LinearDamping = Linear;
				One->AngularDamping = Angular;
				One->UpdateDampingProperties();
			}
		}
	}

	/** The bones of one mesh as they were modelled, in the space of the mesh. */
	struct FFallBones
	{
		const FReferenceSkeleton& Skeleton;
		TArray<FTransform> Pose;

		explicit FFallBones(const USkeletalMesh& Mesh) : Skeleton(Mesh.GetRefSkeleton())
		{
			const TArray<FTransform>& Local = Skeleton.GetRefBonePose();
			Pose.Reserve(Local.Num());
			for (int32 Index = 0; Index < Local.Num(); ++Index)
			{
				const int32 Parent = Skeleton.GetParentIndex(Index);
				Pose.Add(Pose.IsValidIndex(Parent) ? Local[Index] * Pose[Parent] : Local[Index]);
			}
		}

		int32 Find(const TCHAR* Bone) const { return Bone ? Skeleton.FindBoneIndex(FName(Bone)) : INDEX_NONE; }
		FVector Place(const TCHAR* Bone) const
		{
			const int32 Index = Find(Bone);
			return Pose.IsValidIndex(Index) ? Pose[Index].GetLocation() : FVector::ZeroVector;
		}
	};

	UPhysicsAsset* MakeFallAsset(const USkeletalMesh& Mesh)
	{
		const FFallBones Bones(Mesh);
		// Without these nobody can be built. A missing spine, hand or foot is left out.
		for (const TCHAR* Needed : { TEXT("hips"), TEXT("chest"), TEXT("neck"), TEXT("head"), TEXT("upper_arm_l"), TEXT("upper_arm_r"), TEXT("lower_arm_l"), TEXT("lower_arm_r"), TEXT("upper_leg_l"), TEXT("upper_leg_r"), TEXT("lower_leg_l"), TEXT("lower_leg_r"), TEXT("foot_l"), TEXT("foot_r") })
		{
			if (Bones.Find(Needed) == INDEX_NONE || Bones.Pose[Bones.Find(Needed)].GetScale3D().GetAbsMin() < 0.0001)
			{
				return nullptr;
			}
		}
		const FVector Hips = Bones.Place(TEXT("hips"));
		const FVector Up = (Bones.Place(TEXT("head")) - Hips).GetSafeNormal();
		const FVector Legs = Bones.Place(TEXT("upper_leg_r")) - Bones.Place(TEXT("upper_leg_l"));
		const FVector Right = (Legs - Up * FVector::DotProduct(Legs, Up)).GetSafeNormal();
		const FVector Front = FVector::CrossProduct(Right, Up);
		// The head of somebody of 175 cm turns about 148 cm above the ankles; measured on default.glb: 150.
		const double Size = FVector::DotProduct(Bones.Place(TEXT("head")) - Bones.Place(TEXT("foot_l")), Up) / 148.0;
		if (Front.IsNearlyZero(0.5) || Size < 0.4 || Size > 1.6)
		{
			return nullptr;
		}

		UPhysicsAsset* Asset = NewObject<UPhysicsAsset>(GetTransientPackage(), NAME_None, RF_Transient);
		UPhysicalMaterial* Skin = NewObject<UPhysicalMaterial>(Asset, NAME_None, RF_Transient);
		// Clothes on a road: they do not slide like soap and do not bounce like a ball.
		Skin->Friction = 0.75f;
		Skin->Restitution = 0.f;
		Skin->bOverrideRestitutionCombineMode = true;
		Skin->RestitutionCombineMode = EFrictionCombineMode::Min;

		TMap<int32, int32> BodyOf;
		TArray<bool> Inner;
		for (const FFallPart& Part : FallParts)
		{
			const int32 Bone = Bones.Find(Part.Bone);
			if (Bone == INDEX_NONE)
			{
				continue;
			}
			const FTransform& Place = Bones.Pose[Bone];
			int32 Before = Bones.Skeleton.GetParentIndex(Bone);
			while (Before != INDEX_NONE && !BodyOf.Contains(Before))
			{
				Before = Bones.Skeleton.GetParentIndex(Before);
			}
			const bool bHips = BodyOf.IsEmpty();
			if (!bHips && Before == INDEX_NONE)
			{
				return nullptr;
			}
			FVector Start = Place.GetLocation();
			const bool bEnds = Bones.Find(Part.EndBone) != INDEX_NONE;
			FVector End = bEnds ? Bones.Place(Part.EndBone) : Start;
			if (bHips)
			{
				Start = Hips - Right * 6.0 * Size;
				End = Hips + Right * 6.0 * Size;
			}
			else if (!bEnds)
			{
				const FVector On = Part.Towards == EFallTowards::Down ? Front : Part.Mass > 3.f ? Up : (Start - Bones.Pose[Before].GetLocation()).GetSafeNormal();
				End = Start + On * FMath::Max(Part.Length, 9.f) * Size;
			}
			const double Long = FVector::Dist(Start, End);
			const FVector Along = Long > 1.0 ? (End - Start) / Long : Up;

			USkeletalBodySetup* Setup = NewObject<USkeletalBodySetup>(Asset, NAME_None, RF_Transient);
			Setup->BoneName = FName(Part.Bone);
			Setup->CollisionTraceFlag = CTF_UseSimpleAsComplex;
			Setup->bNeverNeedsCookedCollisionData = true;
			Setup->bConsiderForBounds = true;
			Setup->PhysMaterial = Skin;
			const double Radius = Part.Radius * Size;
			// Shapes are scaled with their bone, so a skeleton that was made in metres needs them in metres.
			const double Unit = Place.GetScale3D().GetAbsMax();
			FKSphylElem Capsule(static_cast<float>(Radius / Unit), static_cast<float>(FMath::Max(1.0, Long - Radius * (bHips ? 0.0 : 1.0)) / Unit));
			Capsule.Center = Place.InverseTransformPosition((Start + End) * 0.5);
			Capsule.Rotation = FQuat::FindBetweenNormals(FVector::UpVector, Place.InverseTransformVectorNoScale(Along)).Rotator();
			Setup->AggGeom.SphylElems.Add(Capsule);
			Setup->DefaultInstance.SetMassOverride(static_cast<float>(Part.Mass * FMath::Square(Size)), true);
			// Thin limbs beside a heavy trunk tremble otherwise.
			Setup->DefaultInstance.InertiaTensorScale = FVector(Part.Mass < 5.f ? 2.5 : 1.5);
			Setup->DefaultInstance.LinearDamping = 0.05f;
			Setup->DefaultInstance.AngularDamping = 0.8f;
			Setup->CreatePhysicsMeshes();
			const int32 Body = Asset->SkeletalBodySetups.Add(Setup);
			BodyOf.Add(Bone, Body);
			Inner.Add(Part.Mass > 4.f || (Part.EndBone && FString(Part.Bone).StartsWith(TEXT("upper_"))));
			if (bHips)
			{
				continue;
			}

			const FVector Towards = Part.Towards == EFallTowards::Front ? Front : Part.Towards == EFallTowards::Back ? -Front : -Up;
			FVector Hinge = FVector::CrossProduct(Along, Towards).GetSafeNormal();
			if (FString(Part.Bone).StartsWith(TEXT("lower_arm")))
			{
				// Elbows were modelled a little bent: that shows which way they bend, and not towards the front of the body.
				const FVector Bend = FVector::CrossProduct((Start - Bones.Pose[Before].GetLocation()).GetSafeNormal(), Along);
				Hinge = Bend.Size() > 0.15 ? Bend.GetSafeNormal() : Hinge;
			}
			if (Hinge.IsNearlyZero())
			{
				Hinge = Right;
			}
			// Straight in the middle of what the joint can do: limits are the same to both sides, and muscles that pull to the middle bend knees and elbows and lift the arms.
			const FQuat Bent(Hinge, FMath::DegreesToRadians(static_cast<double>(Part.Middle)));
			const FTransform& Other = Bones.Pose[Before];
			UPhysicsConstraintTemplate* Joint = NewObject<UPhysicsConstraintTemplate>(Asset, NAME_None, RF_Transient);
			FConstraintInstance& Limits = Joint->DefaultInstance;
			Limits.JointName = Setup->BoneName;
			Limits.ConstraintBone1 = Setup->BoneName;
			Limits.ConstraintBone2 = Asset->SkeletalBodySetups[BodyOf[Before]]->BoneName;
			Limits.SetRefPosition(EConstraintFrame::Frame1, FVector::ZeroVector);
			Limits.SetRefOrientation(EConstraintFrame::Frame1, Place.InverseTransformVectorNoScale(Along), Place.InverseTransformVectorNoScale(Hinge));
			Limits.SetRefPosition(EConstraintFrame::Frame2, Other.InverseTransformPosition(Place.GetLocation()));
			Limits.SetRefOrientation(EConstraintFrame::Frame2, Other.InverseTransformVectorNoScale(Bent.RotateVector(Along)), Other.InverseTransformVectorNoScale(Hinge));
			// Swing 2 turns about the second axis, which is the hinge.
			Limits.SetAngularSwing2Limit(ACM_Limited, Part.Reach);
			Limits.SetAngularSwing1Limit(ACM_Limited, Part.Aside);
			Limits.SetAngularTwistLimit(ACM_Limited, Part.Twist);
			Limits.ProfileInstance.ConeLimit.bSoftConstraint = false;
			Limits.ProfileInstance.TwistLimit.bSoftConstraint = false;
			Limits.SetDisableCollision(true);
			Limits.SetAngularDriveMode(EAngularDriveMode::SLERP);
			Asset->ConstraintSetup.Add(Joint);
			Asset->DisableCollision(Body, BodyOf[Before]);
		}
		// What overlaps when somebody stands. Forearms and shins still strike the trunk and each other.
		for (int32 One = 0; One < Asset->SkeletalBodySetups.Num(); ++One)
		{
			for (int32 Two = One + 1; Two < Asset->SkeletalBodySetups.Num(); ++Two)
			{
				if (Inner[One] && Inner[Two])
				{
					Asset->DisableCollision(One, Two);
				}
			}
		}
		Asset->UpdateBodySetupIndexMap();
		Asset->UpdateBoundsBodiesArray();
		return Asset;
	}

	void SetMuscles(USkeletalMeshComponent& Body, FBCFallState& State, float Muscle)
	{
		State.Muscle = Muscle;
		for (FConstraintInstance* Joint : Body.Constraints)
		{
			if (Joint)
			{
				Joint->SetOrientationDriveSLERP(Muscle > 0.02f);
				// The dead too have some stiffness: arms without any whirl about.
				Joint->SetAngularVelocityDriveSLERP(true);
				Joint->SetAngularDriveParams(130.f * Muscle, 3.f + 13.f * Muscle, 0.f);
			}
		}
	}

	/** A blow of this speed, cm/s: the body may keep it for a while, and not make more of it. */
	void Allow(const USkeletalMeshComponent& Body, FBCFallState& State, double Speed)
	{
		const double Now = Body.GetWorld()->GetTimeSeconds();
		State.Most = FMath::Max(State.Most - 500.0 * FMath::Max(0.0, Now - State.Struck), Speed);
		State.Struck = Now;
		State.Slide = -1.0;
		State.bCounted = false;
	}

	/**
	 * A car pushes whoever lies half in it, and at 90 km/h they went on for 50 m without coming to rest (31 December).
	 * To the sides and up no part is faster than what sent them over, a third more for the arms; and a body that slides on a road loses at least 5 m/s every second. Down it falls as it likes.
	 */
	void Brake(USkeletalMeshComponent& Body, FBCFallState& State, float DeltaSeconds)
	{
		const double Since = Body.GetWorld()->GetTimeSeconds() - State.Struck;
		const FVector Hips = Body.GetPhysicsLinearVelocity(FName(TEXT("hips")));
		FVector Less = FVector::ZeroVector;
		// Not while a bumper pushes them to the side: held back, they would stay before it.
		if (State.Most > 600.0 && Since > 0.9 && FMath::Abs(Hips.Z) < 200.0 && Body.GetWorld()->GetTimeSeconds() - State.PushedAt > 0.3)
		{
			// Whatever the road is made of, 9 m/s are gone every second, and after four seconds they lie. All parts together, so that arms and legs still fall as they like.
			const double Pace = Hips.Size2D();
			State.Slide = FMath::Max(0.0, (State.Slide < 0.0 ? Pace : FMath::Min(State.Slide, Pace)) - 900.0 * DeltaSeconds);
			const double Allowed = FMath::Min(State.Slide, Since > 2.5 ? FMath::Max(0.0, 4.0 - Since) * 530.0 : 2600.0);
			Less = Pace > Allowed + 1.0 ? FVector(Hips.X, Hips.Y, 0.0) * (1.0 - Allowed / Pace) : FVector::ZeroVector;
		}
		const double Most = Since < 8.0 ? FMath::Max(400.0, State.Most * 1.3 + 150.0 - 500.0 * FMath::Max(0.0, Since - 0.3)) : 2600.0;
		for (FBodyInstance* One : Body.Bodies)
		{
			if (!One || !One->IsInstanceSimulatingPhysics())
			{
				continue;
			}
			const FVector Speed = One->GetUnrealWorldVelocity();
			const FVector Flat = FVector(Speed.X - Less.X, Speed.Y - Less.Y, 0.0).GetClampedToMaxSize(Most);
			const FVector Kept(Flat.X, Flat.Y, FMath::Clamp(Speed.Z, -3500.0, Most));
			if (!Kept.Equals(Speed, 1.0))
			{
				One->SetLinearVelocity(Kept, false);
			}
		}
	}

	/** A car that drives on would push whoever lies before its bumper along for 50 m. They slide off it, to the side they are nearer to and a little up. The metal stays solid. */
	void PushAside(USkeletalMeshComponent& Body, FBCFallState& State)
	{
		const UWorld* World = Body.GetWorld();
		const double Now = World->GetTimeSeconds();
		if (Now - State.Struck > 3.0)
		{
			State.bByCar = false;
			return;
		}
		if (Now < State.AsideAt)
		{
			return;
		}
		constexpr double Step = 0.05;
		State.AsideAt = Now + Step;
		const FVector Here = Body.GetBoneLocation(FName(TEXT("hips")));
		TArray<FOverlapResult> Found;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCFallAside), false, Body.GetOwner());
		World->OverlapMultiByObjectType(Found, Here, FQuat::Identity, FCollisionObjectQueryParams(ECC_Vehicle), FCollisionShape::MakeSphere(60.f), Query);
		for (const FOverlapResult& One : Found)
		{
			const AActor* Car = One.GetActor();
			const FVector Drives = Car ? Car->GetVelocity() * FVector(1.0, 1.0, 0.0) : FVector::ZeroVector;
			const FVector Ahead = Drives.GetSafeNormal();
			// Only one that comes on, and only before it.
			if (Drives.SizeSquared() < FMath::Square(200.0) || FVector::DotProduct(Here - Car->GetActorLocation(), Ahead) < 0.0)
			{
				continue;
			}
			State.PushedAt = Now;
			State.Slide = -1.0;
			const FVector Right(-Ahead.Y, Ahead.X, 0.0);
			const FVector Off = FVector::DotProduct(Here - Car->GetActorLocation(), Right) >= 0.0 ? Right : -Right;
			if (FVector::DotProduct(Body.GetPhysicsLinearVelocity(FName(TEXT("hips"))), Off) < 450.0)
			{
				Body.SetAllPhysicsLinearVelocity((Off * 1400.0 + FVector(0.0, 0.0, 500.0)) * Step, true);
			}
			return;
		}
	}

	/** Bones that have a body, with their place in the world. */
	template <typename TDo>
	void ForEachPart(const USkeletalMeshComponent& Body, TDo Do)
	{
		const UPhysicsAsset* Asset = Body.GetPhysicsAsset();
		for (int32 Index = 0; Asset && Index < Asset->SkeletalBodySetups.Num(); ++Index)
		{
			if (Asset->SkeletalBodySetups[Index])
			{
				const FName Bone = Asset->SkeletalBodySetups[Index]->BoneName;
				Do(Index, Bone, Body.GetBoneLocation(Bone));
			}
		}
	}
}

bool BCFall::IsWhole(const UPhysicsAsset* Asset)
{
	return Asset && Asset->FindBodyIndex(FName(TEXT("hips"))) != INDEX_NONE && Asset->SkeletalBodySetups.Num() >= 8 && Asset->ConstraintSetup.Num() >= 7;
}

bool BCFall::Prepare(USkeletalMeshComponent& Body)
{
	const USkeletalMesh* Mesh = Body.GetSkeletalMeshAsset();
	if (!Mesh)
	{
		return false;
	}
	if (CVarFallOwnBody.GetValueOnGameThread() == 0 && IsWhole(Body.GetPhysicsAsset()))
	{
		return true;
	}
	// One for each mesh, so that everybody has limbs of their own length. It goes when nobody uses it any more.
	static TMap<TWeakObjectPtr<const USkeletalMesh>, TWeakObjectPtr<UPhysicsAsset>> Made;
	UPhysicsAsset* Asset = Made.FindRef(Mesh).Get();
	if (!Asset)
	{
		Asset = MakeFallAsset(*Mesh);
		if (!Asset)
		{
			UE_LOG(LogBC, Warning, TEXT("FALL: the bones of %s are not those of a person, so the file of the importer has to do (%s)"), *Mesh->GetName(), IsWhole(Body.GetPhysicsAsset()) ? TEXT("whole") : TEXT("NOT whole"));
			return IsWhole(Body.GetPhysicsAsset());
		}
		for (auto It = Made.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || !It.Value().IsValid())
			{
				It.RemoveCurrent();
			}
		}
		Made.Add(Mesh, Asset);
	}
	if (Body.GetPhysicsAsset() != Asset)
	{
		Body.SetPhysicsAsset(Asset);
	}
	return true;
}

void BCFall::Begin(USkeletalMeshComponent& Body, FBCFallState& State, const FVector& Going)
{
	State = FBCFallState();
	State.Since = Body.GetWorld()->GetTimeSeconds();
	State.From = Body.GetBoneLocation(FName(TEXT("hips")));
	Body.SetCollisionProfileName(TEXT("Ragdoll"));
	GFalling.RemoveAll([](const TWeakObjectPtr<const USkeletalMeshComponent>& One) { return !One.IsValid() || !One->IsSimulatingPhysics(); });
	GFalling.AddUnique(&Body);
	// A player is never one of the crowd: without the exact check a car pressed them through the ground, which is a sheet without thickness.
	const APawn* Who = Cast<APawn>(Body.GetOwner());
	State.bCrowded = GFalling.Num() > 8 && !(Who && Who->IsPlayerControlled());
	// Fast limbs go through thin floors otherwise. In a crowd the floor check of the character has to do.
	Body.SetAllUseCCD(!State.bCrowded);
	Body.SetAllBodiesSimulatePhysics(true);
	Body.SetSimulatePhysics(true);
	Body.SetPhysicsBlendWeight(1.f);
	for (FBodyInstance* One : Body.Bodies)
	{
		if (One)
		{
			// Out of a car or a wall they come slowly, not like a cork.
			One->SetMaxDepenetrationVelocity(150.f);
			One->SetMaxAngularVelocityInRadians(25.f, false);
		}
	}
	Allow(Body, State, Going.Size());
	Body.WakeAllRigidBodies();
	Body.SetAllPhysicsLinearVelocity(Going.GetClampedToMaxSize(2600.0));
	SetMuscles(Body, State, 0.8f * FMath::Clamp(CVarFallMuscles.GetValueOnGameThread(), 0.f, 3.f));
}

void BCFall::Strike(USkeletalMeshComponent& Body, FBCFallState& State, const FVector& Speed, const FVector& At, EBCFallHow How)
{
	if (!Body.IsSimulatingPhysics() || Speed.IsNearlyZero(1.0))
	{
		return;
	}
	State.StillFor = 0.f;
	State.bResting = false;
	Body.WakeAllRigidBodies();
	const FVector Whole = Speed.GetClampedToMaxSize(2600.0);
	// A bullet moves one part more than the rest.
	Allow(Body, State, How == EBCFallHow::Bullet ? FMath::Max(Whole.Size(), 450.0) : Whole.Size());
	if (How == EBCFallHow::Car)
	{
		State.bByCar = true;
		double Floor = TNumericLimits<double>::Max();
		ForEachPart(Body, [&Floor](int32, FName, const FVector& Place) { Floor = FMath::Min(Floor, Place.Z); });
		ForEachPart(Body, [&Body, &Whole, Floor](int32, FName Bone, const FVector& Place)
		{
			// Below the edge of the hood they go with the car at once. The chest and the head stay behind and come down on it.
			// Not much: with a third of the speed the car drove into them and pushed them along for 48 m.
			const double Share = FMath::GetMappedRangeValueClamped(FVector2D(60.0, 125.0), FVector2D(1.0, 0.7), Place.Z - Floor);
			Body.SetPhysicsLinearVelocity(FVector(Whole.X * Share, Whole.Y * Share, Whole.Z * (0.5 + 0.5 * Share)), false, Bone);
		});
	}
	else if (How == EBCFallHow::Bullet && !At.IsZero())
	{
		FName Struck;
		double Best = TNumericLimits<double>::Max();
		ForEachPart(Body, [&Struck, &Best, &At](int32, FName Bone, const FVector& Place)
		{
			const double Away = FVector::DistSquared(Place, At);
			if (Away < Best)
			{
				Best = Away;
				Struck = Bone;
			}
		});
		// As much as this part can take without being torn off; the others get the rest.
		constexpr double Weight = 72.0;
		const double Mass = FMath::Max(1.0, static_cast<double>(Body.GetBodyInstance(Struck) ? Body.GetBodyInstance(Struck)->GetBodyMass() : 10.f));
		const FVector Push = (Whole * Weight).GetClampedToMaxSize(Mass * 420.0);
		Body.AddImpulseAtLocation(Push, At, Struck);
		Body.SetAllPhysicsLinearVelocity((Whole * Weight - Push) / Weight, true);
	}
	else if (How == EBCFallHow::Blast)
	{
		ForEachPart(Body, [&Body, &Whole](int32 Index, FName Bone, const FVector&)
		{
			// Not all at once, but the same on every machine.
			Body.SetPhysicsLinearVelocity(Whole * (0.75 + 0.17 * (Index % 4)), true, Bone);
		});
	}
	else
	{
		Body.SetAllPhysicsLinearVelocity(Whole, true);
	}
}

FVector BCFall::ThrownByCar(const FVector& Ahead, const FVector& Aside, float Metres)
{
	// By numbers, with the shares of Strike and 0.75 of friction: 3 m at 15 km/h, 8 at 40, 15 at 65, 22 at 90. The table is in docs/unreal/vehicles.md.
	const double Speed = FMath::Max(0.f, Metres);
	const double Along = FMath::Min(3.6 + 0.6 * Speed, 1.4 * Speed);
	const double Up = FMath::GetMappedRangeValueClamped(FVector2D(4.0, 25.0), FVector2D(1.2, 4.6), Speed);
	const double Across = FMath::GetMappedRangeValueClamped(FVector2D(3.0, 11.0), FVector2D(2.6, 3.4), Speed);
	return Ahead * Along + Aside * Across + FVector(0.0, 0.0, Up);
}

void BCFall::Tick(USkeletalMeshComponent& Body, FBCFallState& State, float DeltaSeconds, bool bAlive)
{
	if (!Body.IsSimulatingPhysics())
	{
		return;
	}
	const FName Hips(TEXT("hips"));
	const double Pace = Body.GetPhysicsLinearVelocity(Hips).Size();
	if (State.bResting)
	{
		if (Pace < 60.0)
		{
			return;
		}
		// Somebody has pushed them, or the car they lay on drove off.
		State.bResting = false;
		State.StillFor = 0.f;
		State.Since = Body.GetWorld()->GetTimeSeconds() - 1.0;
		// A second and a half, and they lie again.
		State.Struck = Body.GetWorld()->GetTimeSeconds() - 2.5;
		State.Slide = -1.0;
		GFalling.AddUnique(&Body);
	}
	// Not before this: whoever lies is left alone.
	Brake(Body, State, DeltaSeconds);
	if (State.bByCar)
	{
		PushAside(Body, State);
	}
	const double Age = Body.GetWorld()->GetTimeSeconds() - State.Since;
	if ((State.WaterIn -= DeltaSeconds) <= 0.f)
	{
		State.WaterIn = 0.25f;
		const FVector Here = Body.GetBoneLocation(Hips);
		const UBCWorldMapBase* Map = UBCWorldMapBase::Get(Body.GetWorld());
		FBCWaterSample Sample;
		State.Water = Map && Map->IsReady() && Map->GetWater(Here, Sample) ? static_cast<float>(Sample.SurfaceZ - Here.Z) : 0.f;
	}
	if (State.Water > 5.f)
	{
		// A body floats, just under the surface, and the water brakes it.
		const FVector Drift = Body.GetPhysicsLinearVelocity(Hips);
		Body.AddForceToAllBodiesBelow(FVector(0.0, 0.0, 980.0 * FMath::Clamp(State.Water / 20.0, 0.0, 1.3)) - Drift * 2.0, Hips, true, true);
	}
	const float Power = FMath::Clamp(CVarFallMuscles.GetValueOnGameThread(), 0.f, 3.f);
	const float Want = bAlive ? (Age < 0.4 || Pace > 150.0 ? 1.f : 0.3f) * Power : 0.f;
	// Out cold or dead the strength goes within half a second, not from one frame to the next.
	const float Muscle = Want < State.Muscle ? FMath::Max(Want, State.Muscle - DeltaSeconds * 1.8f) : Want;
	if (FMath::Abs(Muscle - State.Muscle) > 0.08f || (Muscle != State.Muscle && Muscle == Want))
	{
		SetMuscles(Body, State, Muscle);
	}
	if (Age > (State.bCrowded ? 1.4 : 2.6) && !State.bHeavy && Pace < 120.0)
	{
		// What still trembles or rolls down a slope by now is braked.
		State.bHeavy = true;
		SetFallDamping(Body, 1.5f, 8.f);
	}
	const FName Head(TEXT("head"));
	const FVector HeadSpeed = Body.GetPhysicsLinearVelocity(Head);
	// Whoever lies flat only has to be slow. Whoever sits or leans has to be quite still, or they would stop halfway down.
	const bool bFlat = Body.GetBoneLocation(Head).Z - Body.GetBoneLocation(Hips).Z < 40.0;
	const bool bStill = Pace < 12.0 && HeadSpeed.SizeSquared() < 625.0;
	State.StillFor = Age > 0.6 && (bStill || (bFlat && Pace < 60.0 && HeadSpeed.SizeSquared() < FMath::Square(90.0))) ? State.StillFor + DeltaSeconds : 0.f;
	// Whoever is caught in a door or between two cars never lies quite still. Not while they fall or are dragged along.
	const double Struck = Body.GetWorld()->GetTimeSeconds() - State.Struck;
	const bool bEnough = (Struck > 4.0 && FMath::Abs(Body.GetPhysicsLinearVelocity(Hips).Z) < 150.0) || (Age > 12.0 && Pace < 250.0);
	if (State.StillFor < 0.4f && !bEnough)
	{
		return;
	}
	State.bResting = true;
	SetMuscles(Body, State, 0.f);
	Body.SetAllUseCCD(false);
	// Without this they would go on with their old speed when something wakes them. Last of all the sleep: each of these wakes them.
	Body.SetAllPhysicsLinearVelocity(FVector::ZeroVector);
	Body.SetAllPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	Body.PutAllRigidBodiesToSleep();
	GFalling.Remove(&Body);
	if (State.bCounted)
	{
		// Pushed a little and at rest again: the same fall.
		return;
	}
	State.bCounted = true;
	GFallReport.Who = GetNameSafe(Body.GetOwner());
	GFallReport.Metres = FVector::Dist2D(Body.GetBoneLocation(Hips), State.From) / 100.0;
	GFallReport.RestAfter = Age - State.StillFor;
	++GFallReport.Falls;
	UE_LOG(LogBC, Display, TEXT("FALL %s: %s, %.1f m, at rest after %.1f s"), *GFallReport.Who, bAlive ? TEXT("lives") : TEXT("dead or out cold"), GFallReport.Metres, GFallReport.RestAfter);
}

void BCFall::End(USkeletalMeshComponent& Body, FBCFallState& State)
{
	for (FConstraintInstance* Joint : Body.Constraints)
	{
		if (Joint)
		{
			Joint->SetOrientationDriveSLERP(false);
			Joint->SetAngularVelocityDriveSLERP(false);
		}
	}
	if (State.bHeavy)
	{
		SetFallDamping(Body, 0.05f, 0.8f);
	}
	GFalling.Remove(&Body);
	State = FBCFallState();
}

FVector BCFall::PlaceOf(const USkeletalMeshComponent& Body, EBCBodyPart Part, const FVector& Way)
{
	if (Part == EBCBodyPart::Arm || Part == EBCBodyPart::Leg)
	{
		const bool bArm = Part == EBCBodyPart::Arm;
		const FVector Left = Body.GetBoneLocation(bArm ? FName(TEXT("lower_arm_l")) : FName(TEXT("lower_leg_l")));
		const FVector Right = Body.GetBoneLocation(bArm ? FName(TEXT("lower_arm_r")) : FName(TEXT("lower_leg_r")));
		return FVector::DotProduct(Left - Right, Way) < 0.0 ? Left : Right;
	}
	return Body.GetBoneLocation(Part == EBCBodyPart::Head ? FName(TEXT("head")) : FName(TEXT("chest")));
}

const FBCFallReport& BCFall::GetLast()
{
	return GFallReport;
}
