#include "BCFall.h"

#include "BCLog.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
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
		{ TEXT("lower_arm_l"), TEXT("hand_l"), 0.f, 3.8f, 1.4f, EFallTowards::Front, 68.f, 66.f, 6.f, 35.f },
		{ TEXT("lower_arm_r"), TEXT("hand_r"), 0.f, 3.8f, 1.4f, EFallTowards::Front, 68.f, 66.f, 6.f, 35.f },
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
		for (const FFallPart& Part : FallParts)
		{
			const int32 Bone = Bones.Find(Part.Bone);
			if (Bone == INDEX_NONE || (Part.EndBone && Bones.Find(Part.EndBone) == INDEX_NONE) || FMath::Abs(Bones.Pose[Bone].GetScale3D().GetAbsMax() - 1.0) > 0.02)
			{
				return nullptr;
			}
		}
		const FVector Hips = Bones.Place(TEXT("hips"));
		const FVector Up = (Bones.Place(TEXT("head")) - Hips).GetSafeNormal();
		const FVector Legs = Bones.Place(TEXT("upper_leg_r")) - Bones.Place(TEXT("upper_leg_l"));
		const FVector Right = (Legs - Up * FVector::DotProduct(Legs, Up)).GetSafeNormal();
		const FVector Front = FVector::CrossProduct(Right, Up);
		// The head of somebody of 175 cm turns about 150 cm above the ankles.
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
		for (const FFallPart& Part : FallParts)
		{
			const int32 Bone = Bones.Find(Part.Bone);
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
			FVector End = Part.EndBone ? Bones.Place(Part.EndBone) : Start;
			if (bHips)
			{
				Start = Hips - Right * 6.0 * Size;
				End = Hips + Right * 6.0 * Size;
			}
			else if (!Part.EndBone)
			{
				const FVector On = Part.Mass > 3.f ? Up : (Start - Bones.Pose[Before].GetLocation()).GetSafeNormal();
				End = Start + On * Part.Length * Size;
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
			FKSphylElem Capsule(static_cast<float>(Radius), static_cast<float>(FMath::Max(1.0, Long - Radius * (bHips ? 0.0 : 1.0))));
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
			if (bHips)
			{
				continue;
			}

			const FVector Towards = Part.Towards == EFallTowards::Front ? Front : Part.Towards == EFallTowards::Back ? -Front : -Up;
			FVector Hinge = FVector::CrossProduct(Along, Towards).GetSafeNormal();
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
		const auto Trunk = [](int32 Body) { return Body < 4; };
		const auto Upper = [](int32 Body) { return Body == 4 || Body == 5 || Body == 10 || Body == 11; };
		for (int32 One = 0; One < Asset->SkeletalBodySetups.Num(); ++One)
		{
			for (int32 Two = One + 1; Two < Asset->SkeletalBodySetups.Num(); ++Two)
			{
				if ((Trunk(One) || Upper(One)) && (Trunk(Two) || Upper(Two)))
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
	State.bCrowded = GFalling.Num() > 8;
	// Fast limbs go through thin floors otherwise. In a crowd the floor check of the character has to do.
	Body.SetAllUseCCD(!State.bCrowded);
	Body.SetAllBodiesSimulatePhysics(true);
	Body.SetSimulatePhysics(true);
	Body.SetPhysicsBlendWeight(1.f);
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
	if (How == EBCFallHow::Car)
	{
		double Floor = TNumericLimits<double>::Max();
		ForEachPart(Body, [&Floor](int32, FName, const FVector& Place) { Floor = FMath::Min(Floor, Place.Z); });
		ForEachPart(Body, [&Body, &Whole, Floor](int32, FName Bone, const FVector& Place)
		{
			// Below the edge of the hood they go with the car at once. The chest and the head stay behind and come down on it.
			const double Share = FMath::GetMappedRangeValueClamped(FVector2D(60.0, 125.0), FVector2D(1.0, 0.35), Place.Z - Floor);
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
		GFalling.AddUnique(&Body);
	}
	const double Age = Body.GetWorld()->GetTimeSeconds() - State.Since;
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
	State.StillFor = Age > 0.6 && Pace < 12.0 && Body.GetPhysicsLinearVelocity(FName(TEXT("head"))).SizeSquared() < 625.0 ? State.StillFor + DeltaSeconds : 0.f;
	// Whoever is caught in a door or between two cars never lies quite still. Not while they fall or are dragged along.
	const bool bEnough = (Age > 6.0 && Pace < 60.0) || (Age > 12.0 && Pace < 250.0);
	if (State.StillFor < 0.5f && !bEnough)
	{
		return;
	}
	State.bResting = true;
	Body.PutAllRigidBodiesToSleep();
	Body.SetAllUseCCD(false);
	GFalling.Remove(&Body);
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
