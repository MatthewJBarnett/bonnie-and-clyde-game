#include "BCAnimGraph.h"
#include "BCCarClips.h"

#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "BCAnimInstance.h"
#include "ReferenceSkeleton.h"

namespace
{
	const FVector UpAxis(0.f, 0.f, 1.f);

	const TCHAR* const BoneNames[] =
	{
		TEXT("hips"), TEXT("spine"), TEXT("chest"), TEXT("neck"), TEXT("head"),
		TEXT("shoulder_l"), TEXT("upper_arm_l"), TEXT("lower_arm_l"), TEXT("hand_l"),
		TEXT("shoulder_r"), TEXT("upper_arm_r"), TEXT("lower_arm_r"), TEXT("hand_r"),
		TEXT("upper_leg_l"), TEXT("lower_leg_l"), TEXT("foot_l"), TEXT("toe_l"),
		TEXT("upper_leg_r"), TEXT("lower_leg_r"), TEXT("foot_r"), TEXT("toe_r"),
		TEXT("eye_l"), TEXT("eye_r")
	};
	static_assert(UE_ARRAY_COUNT(BoneNames) == BCBone::Count, "One name for each bone");

	FQuat Around(const FVector& Axis, float Degrees)
	{
		return FQuat(Axis.GetSafeNormal(), FMath::DegreesToRadians(Degrees));
	}

	float Ease(float Value, float Goal, float DeltaTime, float Rate)
	{
		return FMath::Lerp(Goal, Value, FMath::Exp(-Rate * DeltaTime));
	}

	/** Height of the hips of the average man for whom all clips are made (assets-src/cast/base.py, 1.75 m). */
	constexpr double ClipHips = 94.1;
	/** Where in a step the left foot stands under the hips, in every walking clip. */
	constexpr float PassingLeft = 0.31f;
	/** Steps per second fall to this part of the clip's; below it the steps get shorter. */
	constexpr float SlowestStep = 0.7f;
	/** The seat of get_in, get_out, enter_car and exit_car as seen from the door point, in the space of the mesh: x to the person's left, y ahead. */
	const FVector ClipSeat(12.0, 121.0, 82.0);
	/** Its x in the clips for a door with the hinge at the back. */
	constexpr double ClipSeatRear = 50.0;
	/** The same of climb_down, from the bench of a wagon. */
	const FVector ClipBench(0.0, 125.0, 179.0);

	const int32 ArmChains[2][4] =
	{
		{ BCBone::ShoulderL, BCBone::UpperArmL, BCBone::LowerArmL, BCBone::HandL },
		{ BCBone::ShoulderR, BCBone::UpperArmR, BCBone::LowerArmR, BCBone::HandR }
	};

	/** Hands that rest on a steering wheel, a fore-end, or hang. */
	const FBCFingers RimFingers{ { 38.f, 52.f, 54.f, 54.f, 52.f } };
	/** An open hand that offers something. */
	const FBCFingers OpenFingers{ { 14.f, 16.f, 18.f, 20.f, 22.f } };
	const FBCFingers ForeFingers{ { 24.f, 40.f, 44.f, 46.f, 46.f } };

	/** Where a foot is in one walk cycle: x along the stride -0.5 to 0.5, y lift 0 to 1, z pitch -1 to 1. */
	FVector Step(float Phase, float Stance)
	{
		const float P = FMath::Frac(Phase);
		if (P < Stance)
		{
			const float A = P / Stance;
			return FVector(0.5f - A, 0.f, A < 0.15f ? 1.f - A / 0.15f : (A > 0.7f ? -(A - 0.7f) / 0.3f : 0.f));
		}
		const float A = (P - Stance) / (1.f - Stance);
		return FVector(-0.5f + FMath::SmoothStep(0.f, 1.f, A), FMath::Sin(A * UE_PI), FMath::Lerp(-1.f, 1.f, A));
	}
}

// ---------------------------------------------------------------- bones

FBCBones::FBCBones()
	: Index{ FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE),
		FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) }
{
}

void FBCBones::Cache(const FBoneContainer& Container)
{
	for (int32 Bone = 0; Bone < BCBone::Count; ++Bone)
	{
		const int32 MeshIndex = Container.GetPoseBoneIndexForBoneName(FName(BoneNames[Bone]));
		Index[Bone] = MeshIndex == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Container.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
	}
	const FReferenceSkeleton& Skeleton = Container.GetReferenceSkeleton();
	const auto Rest = [&Container](FCompactPoseBoneIndex Bone)
	{
		FTransform Out = FTransform::Identity;
		for (; Bone.GetInt() != INDEX_NONE; Bone = Container.GetParentBoneIndex(Bone))
		{
			Out = Out * Container.GetRefPoseTransform(Bone);
		}
		return Out;
	};
	if (Has(BCBone::Hips))
	{
		const FTransform HipsAt = Rest(Index[BCBone::Hips]);
		HipsRest = HipsAt.GetLocation();
		HipsRestTurn = HipsAt.GetRotation();
		const USkeleton* Asset = Container.GetSkeletonAsset();
		const int32 Known = Asset ? Asset->GetReferenceSkeleton().FindBoneIndex(FName(BoneNames[BCBone::Hips])) : INDEX_NONE;
		const bool bScaled = Known != INDEX_NONE && Asset->GetBoneTranslationRetargetingMode(Known) == EBoneTranslationRetargetingMode::AnimationScaled;
		HipScale = bScaled ? 1.0 : FMath::Max(1.0, HipsRest.Z) / ClipHips;
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FCompactPoseBoneIndex Foot = Index[Side == 0 ? BCBone::FootL : BCBone::FootR];
		const FCompactPoseBoneIndex Toe = Index[Side == 0 ? BCBone::ToeL : BCBone::ToeR];
		FootRest[Side] = Foot.GetInt() != INDEX_NONE ? Rest(Foot).GetRotation() : FQuat::Identity;
		ToeRest[Side] = Toe.GetInt() != INDEX_NONE ? Container.GetRefPoseTransform(Toe).GetTranslation() : FVector::ZeroVector;
		Fingers[Side].Reset();
		const FCompactPoseBoneIndex Hand = Index[Side == 0 ? BCBone::HandL : BCBone::HandR];
		if (Hand.GetInt() == INDEX_NONE)
		{
			continue;
		}
		HandRest[Side] = Container.GetRefPoseTransform(Hand).GetRotation();
		const FTransform HandAt = Rest(Hand);
		FCompactPoseBoneIndex Knuckle[3] = { FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) };
		const TCHAR* Suffix = Side == 0 ? TEXT("_l") : TEXT("_r");
		for (int32 Compact = 0; Compact < Container.GetCompactPoseNumBones(); ++Compact)
		{
			const FCompactPoseBoneIndex CompactIndex(Compact);
			const FString Name = Skeleton.GetBoneName(Container.MakeMeshPoseIndex(CompactIndex).GetInt()).ToString().ToLower();
			const bool bThumb = Name.StartsWith(TEXT("thumb"));
			if ((!bThumb && !Name.StartsWith(TEXT("finger"))) || !Name.EndsWith(Suffix))
			{
				continue;
			}
			// thumb1_l thumb2_l thumb3_l; finger1_l finger1_2_l finger1_3_l
			const int32 Number = FCString::Atoi(*Name.Mid(bThumb ? 5 : 6, 1));
			FFinger& Item = Fingers[Side].AddDefaulted_GetRef();
			Item.Bone = CompactIndex;
			Item.Finger = bThumb ? 0 : FMath::Clamp(Number, 1, 4);
			Item.Joint = bThumb ? FMath::Clamp(Number - 1, 0, 2) : Name.Len() > 9 ? FMath::Clamp(FCString::Atoi(*Name.Mid(8, 1)) - 1, 0, 2) : 0;
			Item.Rest = Container.GetRefPoseTransform(CompactIndex).GetRotation();
			if (!bThumb && Item.Joint == 0 && Item.Finger != 3)
			{
				Knuckle[Item.Finger == 1 ? 0 : Item.Finger == 2 ? 1 : 2] = CompactIndex;
			}
		}
		if (Knuckle[0].GetInt() == INDEX_NONE || Knuckle[1].GetInt() == INDEX_NONE || Knuckle[2].GetInt() == INDEX_NONE)
		{
			Fingers[Side].Reset();
			continue;
		}
		const FQuat HandFrame = HandAt.GetRotation() * FBCHandShape::FrameOf(Side == 1, HandAt, Rest(Knuckle[1]).GetLocation(), Rest(Knuckle[0]).GetLocation(), Rest(Knuckle[2]).GetLocation());
		for (FFinger& Item : Fingers[Side])
		{
			// Fingers close towards the palm. The thumb lies across, so it closes towards the fingers; mirrored for the other hand.
			const FVector Axis = Item.Finger > 0 ? FVector(-1.0, 0.0, 0.0) : FVector(0.63, Side == 1 ? -0.70 : 0.70, Side == 1 ? 0.33 : -0.33).GetSafeNormal();
			Item.Hinge = Rest(Item.Bone).GetRotation().Inverse().RotateVector(HandFrame.RotateVector(Axis)).GetSafeNormal();
		}
	}
}

FTransform FBCPoseEdit::Get(FCompactPoseBoneIndex Bone) const
{
	if (Bone.GetInt() == INDEX_NONE)
	{
		return FTransform::Identity;
	}
	FTransform Result = Pose[Bone];
	for (FCompactPoseBoneIndex Parent = Pose.GetParentBoneIndex(Bone); Parent.GetInt() != INDEX_NONE; Parent = Pose.GetParentBoneIndex(Parent))
	{
		Result = Result * Pose[Parent];
	}
	return Result;
}

void FBCPoseEdit::Set(FCompactPoseBoneIndex Bone, const FTransform& Transform)
{
	const FCompactPoseBoneIndex Parent = Pose.GetParentBoneIndex(Bone);
	Pose[Bone] = Parent.GetInt() == INDEX_NONE ? Transform : Transform.GetRelativeTransform(Get(Parent));
	Pose[Bone].NormalizeRotation();
}

void FBCPoseEdit::Turn(FCompactPoseBoneIndex Bone, const FQuat& Rotation)
{
	FTransform Now = Get(Bone);
	Now.SetRotation((Rotation * Now.GetRotation()).GetNormalized());
	Set(Bone, Now);
}

void FBCPoseEdit::Move(int32 Bone, const FVector& Offset)
{
	if (Bones.Has(Bone))
	{
		FTransform Now = Get(Bone);
		Now.AddToTranslation(Offset);
		Set(Bones.Index[Bone], Now);
	}
}

void FBCPoseEdit::SetRotation(int32 Bone, const FQuat& Rotation)
{
	if (Bones.Has(Bone))
	{
		FTransform Now = Get(Bone);
		Now.SetRotation(Rotation.GetNormalized());
		Set(Bones.Index[Bone], Now);
	}
}

void FBCPoseEdit::Reach(int32 Upper, int32 Lower, int32 End, const FVector& Target, const FVector& Pole, float Alpha)
{
	if (Alpha <= 0.001f || !Bones.Has(Upper) || !Bones.Has(Lower) || !Bones.Has(End))
	{
		return;
	}
	const FQuat EndRotation = Get(End).GetRotation();
	const FVector A = At(Upper);
	const FVector B = At(Lower);
	const FVector C = At(End);
	const double LengthA = FMath::Max(1.0, FVector::Distance(A, B));
	const double LengthB = FMath::Max(1.0, FVector::Distance(B, C));

	const FVector Goal = FMath::Lerp(C, Target, FMath::Clamp(Alpha, 0.f, 1.f));
	FVector Direction = Goal - A;
	const double Distance = FMath::Clamp(Direction.Size(), FMath::Abs(LengthA - LengthB) + 1.0, (LengthA + LengthB) * 0.998);
	Direction = Direction.GetSafeNormal(UE_SMALL_NUMBER, -UpAxis);
	const FVector Hand = A + Direction * Distance;

	// The joint bends the way it already does, or towards the pole when it is straight.
	FVector Bend = (B - A) - (C - A).GetSafeNormal() * FVector::DotProduct(B - A, (C - A).GetSafeNormal());
	Bend = Bend.SizeSquared() > 4.0 ? Bend.GetSafeNormal() * 0.6 + Pole.GetSafeNormal() * 0.4 : Pole.GetSafeNormal();
	Bend = (Bend - Direction * FVector::DotProduct(Bend, Direction)).GetSafeNormal();
	if (Bend.IsNearlyZero())
	{
		Bend = FVector::CrossProduct(Direction, FVector::RightVector).GetSafeNormal();
	}
	const double Cos = FMath::Clamp((LengthA * LengthA + Distance * Distance - LengthB * LengthB) / (2.0 * LengthA * Distance), -1.0, 1.0);
	const FVector Joint = A + Direction * (LengthA * Cos) + Bend * (LengthA * FMath::Sqrt(FMath::Max(0.0, 1.0 - Cos * Cos)));

	Turn(Upper, FQuat::FindBetweenVectors(B - A, Joint - A));
	const FVector NewB = At(Lower);
	Turn(Lower, FQuat::FindBetweenVectors(At(End) - NewB, Hand - NewB));
	SetRotation(End, EndRotation);
}

void FBCPoseEdit::ReachArm(int32 Side, const FVector& Target, const FVector& Pole, float Alpha)
{
	const int32* Chain = ArmChains[Side];
	if (Alpha <= 0.001f || !Bones.Has(Chain[1]) || !Bones.Has(Chain[2]) || !Bones.Has(Chain[3]))
	{
		return;
	}
	if (Bones.Has(Chain[0]))
	{
		const FVector Collar = At(Chain[0]);
		const FVector Joint = At(Chain[1]);
		const double Length = FMath::Max(1.0, FVector::Dist(Joint, At(Chain[2])) + FVector::Dist(At(Chain[2]), At(Chain[3])));
		const float Far = FMath::Clamp(static_cast<float>(FVector::Dist(Joint, Target) / Length - 0.8) / 0.3f, 0.f, 1.f);
		const float High = FMath::Clamp(static_cast<float>((Target.Z - Joint.Z) / Length), 0.f, 1.f);
		const FVector Axis = FVector::CrossProduct(Joint - Collar, Target - Collar);
		const float Give = FMath::Max(9.f * Far, 14.f * High) * FMath::Clamp(Alpha, 0.f, 1.f);
		if (Give > 0.2f && !Axis.IsNearlyZero(0.01))
		{
			Turn(Chain[0], Around(Axis, Give));
		}
	}
	Reach(Chain[1], Chain[2], Chain[3], Target, Pole, Alpha);
}

void FBCPoseEdit::TurnHand(int32 Side, const FQuat& Rotation, float Alpha)
{
	const int32 Lower = ArmChains[Side][2];
	const int32 Hand = ArmChains[Side][3];
	if (Alpha <= 0.001f || !Bones.Has(Lower) || !Bones.Has(Hand))
	{
		return;
	}
	const FQuat Goal = FQuat::Slerp(Get(Hand).GetRotation(), Rotation, FMath::Clamp(Alpha, 0.f, 1.f)).GetNormalized();
	const FTransform Forearm = Get(Lower);
	const FVector Along = Pose[Bones.Index[Hand]].GetTranslation().GetSafeNormal();
	if (!Along.IsNearlyZero())
	{
		// What the wrist does beyond its resting place, about the length of the forearm
		const FQuat Beyond = Forearm.GetRotation().Inverse() * Goal * Bones.HandRest[Side].Inverse();
		FQuat Swing;
		FQuat Twist;
		Beyond.ToSwingTwist(Along, Swing, Twist);
		FTransform Turned = Forearm;
		Turned.SetRotation((Forearm.GetRotation() * FQuat::Slerp(FQuat::Identity, Twist, 0.5f)).GetNormalized());
		Set(Bones.Index[Lower], Turned);
	}
	SetRotation(Hand, Goal);
}

void FBCPoseEdit::Curl(int32 Side, const FBCFingers& Fingers, float Alpha)
{
	if (Alpha <= 0.001f)
	{
		return;
	}
	static const float OfJoint[3] = { 1.f, 1.15f, 0.7f };
	for (const FBCBones::FFinger& Item : Bones.Fingers[Side])
	{
		const float Degrees = Fingers.Bend[Item.Finger] * (Item.Finger == 0 && Item.Joint > 0 ? 1.4f : OfJoint[Item.Joint]);
		const FQuat Goal = Item.Rest * FQuat(Item.Hinge, FMath::DegreesToRadians(Degrees));
		FTransform& Bone = Pose[Item.Bone];
		Bone.SetRotation(FQuat::Slerp(Bone.GetRotation(), Goal, FMath::Clamp(Alpha, 0.f, 1.f)).GetNormalized());
	}
}

FBCBodyShape FBCBodyShape::Mix(const FBCBodyShape& A, const FBCBodyShape& B, float Alpha)
{
	FBCBodyShape Out;
	Out.Hips = FMath::Lerp(A.Hips, B.Hips, Alpha);
	Out.HipsTurn = FQuat::Slerp(A.HipsTurn, B.HipsTurn, Alpha);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Out.Foot[Side] = FMath::Lerp(A.Foot[Side], B.Foot[Side], Alpha);
		Out.FootPitch[Side] = FMath::Lerp(A.FootPitch[Side], B.FootPitch[Side], Alpha);
		Out.Hand[Side] = FMath::Lerp(A.Hand[Side], B.Hand[Side], Alpha);
	}
	Out.ToesOut = FMath::Lerp(A.ToesOut, B.ToesOut, Alpha);
	Out.SpinePitch = FMath::Lerp(A.SpinePitch, B.SpinePitch, Alpha);
	Out.SpineTwist = FMath::Lerp(A.SpineTwist, B.SpineTwist, Alpha);
	Out.SpineSide = FMath::Lerp(A.SpineSide, B.SpineSide, Alpha);
	return Out;
}

// ---------------------------------------------------------------- movement

void FBCLocomotionNode::Initialize_AnyThread(const FAnimationInitializeContext& Context)
{
	FAnimNode_Base::Initialize_AnyThread(Context);
	if (Matcher)
	{
		Matching.Initialize(Context);
	}
	Playing.Reset();
	ShapeBlend = 1.f;
}

void FBCLocomotionNode::CacheBones_AnyThread(const FAnimationCacheBonesContext& Context)
{
	if (Matcher)
	{
		Matching.CacheBones(Context);
	}
}

float FBCLocomotionNode::BodySize() const
{
	return Bones && Bones->HipsRest.Z > 30.0 ? static_cast<float>(Bones->HipsRest.Z / ClipHips) : 1.f;
}

void FBCLocomotionNode::Want(FName Name, float Weight, const FVector2D& Way)
{
	const FBCClip* Clip = Frame->AnimSet ? Frame->AnimSet->Find(Name) : nullptr;
	if (!Clip || Weight <= 0.f)
	{
		return;
	}
	for (FPlaying& Entry : Playing)
	{
		if (Entry.Clip == Clip)
		{
			Entry.Goal += Weight;
			Entry.Mode = Frame->Mode;
			Entry.Way = Way;
			return;
		}
	}
	FPlaying& Entry = Playing.AddDefaulted_GetRef();
	Entry.Clip = Clip;
	Entry.Animation = Clip->Animation;
	Entry.Goal = Weight;
	Entry.Mode = Frame->Mode;
	Entry.Way = Way;
}

void FBCLocomotionNode::Choose()
{
	for (FPlaying& Entry : Playing)
	{
		Entry.Goal = 0.f;
	}
	if (!Frame->AnimSet)
	{
		return;
	}
	const auto Has = [this](const TCHAR* Name) { return Frame->AnimSet->Find(FName(Name)) != nullptr; };

	switch (Frame->Mode)
	{
	case EBCPoseMode::Ground:
	{
		if (!Frame->bMoving)
		{
			if (Frame->bKneel && Has(TEXT("kneel")))
			{
				Want(TEXT("kneel"), 1.f);
				break;
			}
			const bool bLong = Frame->Stance == EBCHoldStance::LongGun;
			const TCHAR* Aim = bLong ? TEXT("aim_rifle") : TEXT("aim_pistol");
			const bool bOwnWay = Frame->bOwnWay && Frame->AnimSet->Find(Frame->PersonalIdle) != nullptr;
			Want(Frame->bCrouched && Has(TEXT("crouch_idle")) ? FName(TEXT("crouch_idle")) : Frame->bAiming && Has(Aim) ? FName(Aim) : bOwnWay ? Frame->PersonalIdle : FName(TEXT("idle")), 1.f);
			break;
		}
		// Direction first: forward, back, left, right; then the two gaits whose speeds lie around ours.
		const float Angle = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Frame->LocalVelocity.Y), static_cast<float>(Frame->LocalVelocity.X)));
		const float Side = FMath::Clamp(FMath::Min(FMath::Abs(Angle), 180.f - FMath::Abs(Angle)) / 90.f, 0.f, 1.f);
		const auto Gait = [this, &Has, Angle, Side](const TCHAR* Base, float Weight)
		{
			const TCHAR* Along = FMath::Abs(Angle) > 90.f ? TEXT("_b") : TEXT("");
			const FString AlongName = FString(Base) + Along;
			const FString SideName = FString(Base) + (Angle > 0.f ? TEXT("_r") : TEXT("_l"));
			const bool bSide = Has(*SideName);
			const FVector2D Ahead(FMath::Abs(Angle) > 90.f && Has(*AlongName) ? -1.0 : 1.0, 0.0);
			Want(FName(*(Has(*AlongName) ? AlongName : FString(Base))), Weight * (bSide ? 1.f - Side : 1.f), Ahead);
			if (bSide)
			{
				Want(FName(*SideName), Weight * Side, FVector2D(0.0, Angle > 0.f ? 1.0 : -1.0));
			}
		};
		if (Frame->bCrouched)
		{
			const FBCClip* Low = Frame->AnimSet->Find(FName(TEXT("crouch_walk")));
			const float Steps = Low && Low->Speed > 0.f && Has(TEXT("crouch_idle")) ? FMath::Clamp(Frame->Speed / (Low->Speed * BodySize() * SlowestStep), 0.f, 1.f) : 1.f;
			Want(FName(TEXT("crouch_idle")), 1.f - Steps);
			Gait(TEXT("crouch_walk"), Steps);
			break;
		}
		const TCHAR* Names[] = { TEXT("idle"), TEXT("walk"), TEXT("run"), TEXT("sprint") };
		const float Defaults[] = { 0.f, 150.f, 390.f, 600.f };
		float LowSpeed = 0.f;
		const TCHAR* Low = Names[0];
		for (int32 Index = 1; Index < 4; ++Index)
		{
			const FBCClip* Clip = Frame->AnimSet->Find(FName(Names[Index]));
			if (!Clip)
			{
				continue;
			}
			const float HighSpeed = Clip->Speed > 0.f ? Clip->Speed : Defaults[Index];
			if (Frame->Speed <= HighSpeed || Index == 3)
			{
				const float A = FMath::Clamp((Frame->Speed - LowSpeed) / FMath::Max(1.f, HighSpeed - LowSpeed), 0.f, 1.f);
				if (Low == Names[0])
				{
					// The slower, the shorter the steps; their number per second falls only so far.
					const float Steps = FMath::Clamp(Frame->Speed / (HighSpeed * BodySize() * SlowestStep), 0.f, 1.f);
					Want(FName(Low), 1.f - Steps);
					Gait(Names[Index], Steps);
				}
				else
				{
					Gait(Low, 1.f - A);
					Gait(Names[Index], A);
				}
				Low = nullptr;
				break;
			}
			Low = Names[Index];
			LowSpeed = HighSpeed;
		}
		if (Low && Low != Names[0])
		{
			Gait(Low, 1.f);
		}
		break;
	}
	case EBCPoseMode::Air: Want(Frame->LocalVelocity.Z > 60.f && Has(TEXT("jump")) ? TEXT("jump") : TEXT("fall"), 1.f); break;
	case EBCPoseMode::Swim: Want(Frame->Speed > 40.f ? TEXT("swim") : TEXT("swim_idle"), 1.f); break;
	case EBCPoseMode::Ladder: Want(TEXT("ladder"), 1.f); break;
	case EBCPoseMode::Cover: Want(Frame->bLowCover ? TEXT("cover_low") : TEXT("cover_high"), 1.f); break;
	case EBCPoseMode::Traverse:
		Want(Frame->Traverse == EBCTraverse::Climb ? TEXT("climb") : Frame->Traverse == EBCTraverse::Slide && Has(TEXT("slide")) ? TEXT("slide")
			: Frame->Traverse == EBCTraverse::Step && Has(TEXT("step")) ? TEXT("step") : TEXT("vault"), 1.f);
		break;
	case EBCPoseMode::Seat:
		switch (Frame->SeatPose)
		{
		case EBCSeatPose::Drive:
			if (Frame->bTeam && Has(TEXT("wagon_drive")))
			{
				const float Pull = Has(TEXT("wagon_stop")) ? Frame->ReinPull : 0.f;
				const bool bFlick = Frame->bReinFlick && Has(TEXT("wagon_go"));
				Want(TEXT("wagon_go"), bFlick ? 1.f : 0.f);
				Want(TEXT("wagon_stop"), bFlick ? 0.f : Pull);
				Want(TEXT("wagon_drive"), bFlick ? 0.f : 1.f - Pull);
				break;
			}
			Want(Frame->bHighSeat && Has(TEXT("drive_high")) ? TEXT("drive_high") : TEXT("drive"), 1.f); break;
		case EBCSeatPose::Stand: Want(TEXT("idle"), 1.f); break;
		case EBCSeatPose::LeanOut: Want(TEXT("lean_out"), 1.f); break;
		case EBCSeatPose::Motorcycle: Want(TEXT("ride_motorcycle"), 1.f); break;
		case EBCSeatPose::Horse: Want(TEXT("ride_horse"), 1.f); break;
		// In a car the legs reach ahead, the floor is close below the seat.
		default: Want(Frame->bTeam && Has(TEXT("wagon_sit")) ? TEXT("wagon_sit") : Has(TEXT("sit_car")) ? TEXT("sit_car") : TEXT("sit"), 1.f); break;
		}
		break;
	case EBCPoseMode::Down: Want(Frame->Speed > 10.f && Has(TEXT("crawl")) ? TEXT("crawl") : TEXT("down"), 1.f); break;
	case EBCPoseMode::Board: Want(Frame->Board.Clip, 1.f); break;
	}
}

float FBCLocomotionNode::CycleLength() const
{
	return Frame->bCrouched ? 100.f : FMath::GetMappedRangeValueClamped(FVector2f(80.f, 620.f), FVector2f(105.f, 360.f), Frame->Speed);
}

void FBCLocomotionNode::Update_AnyThread(const FAnimationUpdateContext& Context)
{
	const float DeltaTime = Context.GetDeltaTime();
	Clock += DeltaTime;

	// Stride grows with speed: 1.35 m for a walk of 1.5 m/s, 3.6 m for a sprint of 6 m/s, two steps each.
	const float Stride = CycleLength();
	const float Pace = Frame->Mode == EBCPoseMode::Swim ? FMath::Max(0.45f, Frame->Speed / 210.f)
		: Frame->Mode == EBCPoseMode::Ladder ? static_cast<float>(Frame->LocalVelocity.Z) / 62.f
		: Frame->Mode == EBCPoseMode::Down ? Frame->Speed / 70.f
		: Frame->Speed / FMath::Max(50.f, Stride);

	// Motion matching
	const bool bMatch = Matcher && Frame->bUseMatching && Frame->AnimSet;
	MatchWeight = FMath::FInterpConstantTo(MatchWeight, bMatch ? 1.f : 0.f, DeltaTime, 4.f);
	if (Matcher && MatchWeight > 0.f)
	{
		if (Frame->AnimSet)
		{
			UPoseSearchDatabase* Crouched = Frame->AnimSet->CrouchedDatabase;
			Matcher->SetDatabase(Frame->bCrouched && Crouched ? Crouched : Frame->AnimSet->StandingDatabase.Get());
		}
		Matching.Update(Context.FractionalWeight(MatchWeight));
	}

	// Clips
	const bool bWalked = Playing.ContainsByPredicate([](const FPlaying& Entry) { return Entry.Clip->Speed > 0.f; });
	Choose();
	float Total = 0.f;
	float Cadence = 0.f;
	float Shown = 0.f;
	float Walking = 0.f;
	FVector2D Covered = FVector2D::ZeroVector;
	// Into the seat in 0.15 s; from one way of standing to another without hurry.
	// In a start and a stop the steps grow and shrink with the speed, which is smooth by itself.
	const bool bGoing = Frame->Mode == EBCPoseMode::Ground && (Frame->bMoving || Frame->StillTime < 0.3f);
	const float BlendRate = Frame->Mode == EBCPoseMode::Seat ? 6.7f : Frame->bKneelEnds && !Frame->bMoving ? 3.6f : bGoing && Frame->Speed < 200.f ? 14.f : Frame->Mode == EBCPoseMode::Ground && Frame->StillTime > 2.5f ? 2.f : 5.f;
	for (int32 Index = Playing.Num() - 1; Index >= 0; --Index)
	{
		FPlaying& Entry = Playing[Index];
		Entry.Weight = FMath::FInterpConstantTo(Entry.Weight, FMath::Min(1.f, Entry.Goal), DeltaTime, BlendRate);
		if (Entry.Weight <= 0.f && Entry.Goal <= 0.f)
		{
			Playing.RemoveAtSwap(Index);
			continue;
		}
		Total += Entry.Goal;
		Shown += Entry.Weight;
		if (Entry.Clip->Speed > 0.f)
		{
			// Ground covered in one cycle, and cycles per second as the clip was made.
			const float Length = FMath::Max(0.1f, Entry.Animation->GetPlayLength());
			const float Rate = FMath::Max(1, Entry.Clip->Cycles) / Length;
			Covered += Entry.Way * static_cast<double>(Entry.Weight * Entry.Clip->Speed * BodySize() / Rate);
			Cadence += Entry.Weight * Rate;
			Walking += Entry.Weight;
		}
	}
	if (Walking > 0.001f)
	{
		// As many steps as the ground asks for with the mixture that is seen now, within what legs can do.
		const float Made = Cadence / Walking;
		const float Reach = static_cast<float>(Covered.Size()) / FMath::Max(Shown, 0.01f);
		Cadence = Reach > 1.f ? FMath::Clamp(Frame->Speed / Reach, Made * 0.5f, Made * 1.7f) : Made * FMath::Clamp(Frame->Speed / 150.f, 0.5f, 1.6f);
	}
	if (Frame->Mode == EBCPoseMode::Ground && Frame->bMoving && !bStepped && !bWalked)
	{
		// From standing: one foot under the body, the other goes first. Not the same one every time.
		Phase = PassingLeft + (FMath::Frac(Clock * 7.31f) < 0.5f ? 0.f : 0.5f);
	}
	bStepped = Frame->Mode == EBCPoseMode::Ground && Frame->bMoving;
	const float OldPhase = Phase;
	Phase = FMath::Frac(Phase + DeltaTime * (Cadence > 0.f ? Cadence : Pace) + 1.f);
	for (FPlaying& Entry : Playing)
	{
		const float Length = FMath::Max(0.1f, Entry.Animation->GetPlayLength());
		if (Entry.Mode == EBCPoseMode::Board)
		{
			// One that fades out goes on by itself: the time belongs to the one that follows, which may begin anywhere.
			Entry.Time = FMath::Clamp(Entry.Goal > 0.f || Entry.Time < 0.f ? Frame->Board.Time : Entry.Time + DeltaTime, 0.f, Length * 0.999f);
		}
		else if (Frame->Mode == EBCPoseMode::Traverse && Entry.Goal > 0.f)
		{
			Entry.Time = Frame->TraverseAlpha * Length * 0.999f;
		}
		else if (Entry.Mode == EBCPoseMode::Traverse)
		{
			// Over it: the end stays while the walk comes in. Begun again it would be seen crouching for a moment.
			Entry.Time = FMath::Clamp(Entry.Time, 0.f, Length * 0.999f);
		}
		else if (Entry.Clip->Speed > 0.f)
		{
			// All walking clips share one phase, whichever foot is where.
			const float Advance = FMath::Frac(Phase - OldPhase + 1.f) / FMath::Max(1, Entry.Clip->Cycles);
			Entry.Time = Entry.Time < 0.f ? Phase / FMath::Max(1, Entry.Clip->Cycles) * Length : FMath::Fmod(Entry.Time + Advance * Length, Length);
		}
		else
		{
			Entry.Time = FMath::Fmod(FMath::Max(0.f, Entry.Time) + DeltaTime, Length);
		}
	}
	ShapeWeight = FMath::FInterpConstantTo(ShapeWeight, Total > 0.01f ? 0.f : 1.f, DeltaTime, 5.f);

	ShapeBlend = FMath::Min(1.f, ShapeBlend + DeltaTime / 0.28f);
	if (ShapeMode != Frame->Mode || bShapeCrouched != Frame->bCrouched)
	{
		ShapeMode = Frame->Mode;
		bShapeCrouched = Frame->bCrouched;
		ShapeFrom = ShapeLast;
		// Nothing to blend from while clips were shown; the weights of the clips do it then.
		ShapeBlend = bShapeShown ? 0.f : 1.f;
	}
}

void FBCLocomotionNode::PlaceHips(FCompactPose& Pose, const FPlaying& Entry) const
{
	if (!Bones->Has(BCBone::Hips))
	{
		return;
	}
	FBCPoseEdit Edit(Pose, *Bones);
	FTransform Now = Edit.Get(BCBone::Hips);
	// As the clip was made, for the average man
	const double Size = FMath::Max(1.0, Bones->HipsRest.Z) / ClipHips;
	const FVector Raw = Now.GetLocation() * (Bones->HipScale / Size);
	if (Entry.Mode == EBCPoseMode::Board)
	{
		const FBCBoardFrame& Board = Frame->Board;
		// Getting in runs away from the origin to the seat, getting out from the seat behind it to the origin. The nose of the car is on the
		// left of somebody who faces the left door.
		const double Ahead = Board.bLeaving ? -1.0 : 1.0;
		const FVector& From = Board.bFromBench ? ClipBench : ClipSeat;
		const FVector Made((Board.bRear ? ClipSeatRear : From.X) * (Board.bLeftSide ? -1.0 : 1.0) * Ahead, From.Y * Ahead, From.Z);
		const double Share = Board.bStays ? 0.0 : FMath::SmoothStep(0.0, 1.0, FMath::Clamp(Raw.Y * Ahead / From.Y, 0.0, 1.0));
		Now.SetLocation(FMath::Lerp(Raw * Size, Raw + Board.Seat - Made, Share));
		Now = Now * Board.ToComponent;
	}
	else if (Entry.Mode == EBCPoseMode::Seat)
	{
		// Made with the hips where they are when standing; here they belong on the seat.
		Now.SetLocation(Frame->SeatPoint + (Raw - FVector(0.0, 0.0, ClipHips)) * Size);
	}
	else if (Entry.Mode == EBCPoseMode::Traverse)
	{
		// These clips carry the body over the wall, and here the capsule does that already: both together went twice as far and as high, and then back in one frame.
		Now.SetLocation(FVector(Raw.X, 0.0, FMath::Min(Raw.Z, static_cast<double>(ClipHips))) * Size);
	}
	else
	{
		Now.SetLocation(Raw * Size);
	}
	Edit.Set(Bones->Index[BCBone::Hips], Now);
	if (Entry.Mode == EBCPoseMode::Board && Entry.Goal > 0.f && Frame->Board.HandWeight > 0.001f)
	{
		// The hand to the door of this car. Its turn stays that of the clip.
		const int32 Side = Frame->Board.Hand;
		const int32* Chain = ArmChains[Side];
		if (Bones->Has(Chain[1]) && Bones->Has(Chain[2]) && Bones->Has(Chain[3]))
		{
			const FVector Wrist = Frame->Hands.Wrist(Side, Frame->Board.HandAt, Edit.Get(Chain[3]).GetRotation());
			const FVector Joint = Edit.At(Chain[1]);
			const double Length = FMath::Max(1.0, FVector::Dist(Joint, Edit.At(Chain[2])) + FVector::Dist(Edit.At(Chain[2]), Edit.At(Chain[3])));
			Edit.ReachArm(Side, Wrist, -UpAxis, Frame->Board.HandWeight * BCCarClips::InReach(FVector::Dist(Joint, Wrist) / Length));
		}
	}
}

void FBCLocomotionNode::EvaluateClips(FPoseContext& Output)
{
	float Sum = 0.f;
	for (const FPlaying& Entry : Playing)
	{
		if (Entry.Weight <= 0.001f)
		{
			continue;
		}
		const FAnimExtractContext Extract(static_cast<double>(Entry.Time), false, FDeltaTimeRecord(), true);
		if (Sum <= 0.f)
		{
			FAnimationPoseData Data(Output);
			Entry.Animation->GetAnimationPose(Data, Extract);
			PlaceHips(Output.Pose, Entry);
			Sum = Entry.Weight;
			continue;
		}
		FPoseContext Next(Output);
		Next.ResetToRefPose();
		FAnimationPoseData NextData(Next);
		Entry.Animation->GetAnimationPose(NextData, Extract);
		PlaceHips(Next.Pose, Entry);

		FPoseContext Before(Output);
		Before.Pose.CopyBonesFrom(Output.Pose);
		Before.Curve.CopyFrom(Output.Curve);
		const FAnimationPoseData BeforeData(Before);
		FAnimationPoseData OutData(Output);
		FAnimationRuntime::BlendTwoPosesTogether(BeforeData, NextData, Sum / (Sum + Entry.Weight), OutData);
		Sum += Entry.Weight;
	}
}

FBCBodyShape FBCLocomotionNode::Shape(const FBCPoseEdit& Reference) const
{
	using namespace BCBone;
	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;
	const FVector HipsRef = Frame->Mode == EBCPoseMode::Seat ? Frame->SeatPoint : Reference.At(Hips);
	const FVector FootRef[2] = { Reference.At(FootL), Reference.At(FootR) };
	const float SideSign[2] = { -1.f, 1.f };
	const float Leg = FMath::Max(40.f, static_cast<float>(Reference.At(UpperLegL).Z - FootRef[0].Z));
	const float ShoulderZ = static_cast<float>(Reference.At(UpperArmL).Z);
	const float Breath = FMath::Sin(Clock * 1.6f + Frame->Seed);
	// -1 to 1: who is left-handed, whose feet stand wider, on which leg the weight is now
	const float Odd = FMath::Sin(Frame->Seed * 7.3f);

	FBCBodyShape S;
	S.Hips = HipsRef;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		S.Foot[Side] = FootRef[Side];
		S.Hand[Side] = HipsRef + R * (SideSign[Side] * 25.f) + F * 5.f - UpAxis * 8.f;
	}

	switch (Frame->Mode)
	{
	case EBCPoseMode::Ground:
	case EBCPoseMode::Board:
	case EBCPoseMode::Cover:
	{
		const float Run = FMath::GetMappedRangeValueClamped(FVector2f(180.f, 560.f), FVector2f(0.f, 1.f), Frame->Speed);
		const float Move = FMath::Clamp(Frame->Speed / 90.f, 0.f, 1.f);
		const bool bLow = Frame->bCrouched || (Frame->Mode == EBCPoseMode::Cover && Frame->bLowCover);
		// A foot on the ground must travel back exactly as far as the body goes ahead meanwhile, or it slides.
		const float Stance = FMath::Lerp(0.62f, 0.26f, FMath::Pow(Run, 0.6f));
		const float Stride = Stance * CycleLength() * Move;
		const float Rest = 1.f - Move;
		// Everybody has a leg to stand on, and shifts now and then.
		const float Leaning = Odd >= 0.f ? 1.f : -1.f;
		const float Weight = Leaning * (0.72f + 0.28f * FMath::PerlinNoise1D(Clock * 0.13f + Frame->Seed * 3.f)) * Rest * (bLow ? 0.3f : 1.f);
		// The models are made with their legs apart. Ankles 20 cm apart when standing, under the hips when walking, almost on one line when running.
		const float Width = bLow ? 14.f : FMath::Lerp(10.f, FMath::Lerp(6.5f, 4.f, Run), Move);
		S.ToesOut = 9.f * Rest;
		const float Lift = FMath::Lerp(11.f, 34.f, Run) * Move;
		const FVector Way = Frame->Speed > 5.f ? (F * Frame->LocalVelocity.X + R * Frame->LocalVelocity.Y).GetSafeNormal() : F;
		const float Bob = FMath::Cos(Phase * 4.f * UE_PI) * FMath::Lerp(1.6f, 4.5f, Run) * Move;

		S.Hips.Z -= (bLow ? Leg * 0.36f : FMath::Lerp(1.5f, 7.f, Run)) + Bob - Breath * 0.25f;
		S.Hips += R * (FMath::Sin(Phase * 2.f * UE_PI) * -1.8f * Move);
		// Standing: the weight wanders from one leg to the other, the hip on that side rises, the shoulders balance.
		S.Hips += R * (Weight * 4.8f) - UpAxis * (FMath::Abs(Weight) * 1.f) + F * (0.6f * FMath::PerlinNoise1D(Clock * 0.21f + Frame->Seed) * Rest);
		S.HipsTurn = Around(UpAxis, FMath::Cos(Phase * 2.f * UE_PI) * 5.f * Move + Odd * 3.f * Rest) * Around(F, Weight * 3.2f);
		S.SpineSide = Weight * 3.5f;
		S.SpinePitch = FMath::Lerp(1.f, 13.f, Run) + (bLow ? 24.f : 0.f) + Breath * 0.6f;
		S.SpineTwist = -FMath::Cos(Phase * 2.f * UE_PI) * FMath::Lerp(6.f, 11.f, Run) * Move;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FVector P = Step(Phase + (Side == 0 ? 0.f : 0.5f), Stance);
			S.Foot[Side] += R * (SideSign[Side] * Width - static_cast<float>(FVector::DotProduct(FootRef[Side] - HipsRef, R)));
			S.Foot[Side] += Way * (P.X * Stride) + UpAxis * (P.Y * Lift);
			S.FootPitch[Side] = static_cast<float>(P.Z) * FMath::Lerp(18.f, 38.f, Run) * Move;
			// The leg without weight stands a little ahead, its knee loose.
			S.Foot[Side] += F * ((SideSign[Side] * Leaning > 0.f ? -2.f : 5.5f) * Rest);
			if (bLow && Frame->Speed < 10.f)
			{
				S.Foot[Side] += F * (Side == 0 ? 22.f : -14.f);
			}
			// The arms come a moment after the legs, and one always swings wider.
			const float Swing = FMath::Cos(Phase * 2.f * UE_PI - 0.25f) * (Side == 0 ? -1.f : 1.f) * Move * (1.f + 0.14f * Odd * SideSign[Side]);
			const FVector Shoulder = HipsRef + R * (SideSign[Side] * 21.f) + UpAxis * (ShoulderZ - static_cast<float>(HipsRef.Z));
			S.Hand[Side] = Shoulder + UpAxis * (S.Hips.Z - HipsRef.Z)
				+ F * (FMath::Lerp(6.f, 20.f, Run) + Swing * FMath::Lerp(20.f, 32.f, Run) + S.SpinePitch * 0.7f)
				- UpAxis * (FMath::Lerp(53.f, 27.f, Run) - Swing * FMath::Lerp(3.f, 14.f, Run) - (bLow ? 6.f : 0.f))
				+ R * (SideSign[Side] * FMath::Lerp(3.f, 2.f, Run));
		}
		break;
	}
	case EBCPoseMode::Air:
	{
		const float Drop = FMath::Clamp(-static_cast<float>(Frame->LocalVelocity.Z) / 900.f, -0.4f, 1.f);
		S.SpinePitch = 8.f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			S.Foot[Side] += UpAxis * (Side == 0 ? 26.f : 12.f) * (1.f - Drop * 0.5f) + F * (Side == 0 ? 16.f : -12.f);
			S.FootPitch[Side] = -20.f;
			S.Hand[Side] = HipsRef + R * (SideSign[Side] * (34.f + 14.f * Drop)) + F * 16.f + UpAxis * (18.f + 22.f * Drop);
		}
		break;
	}
	case EBCPoseMode::Swim:
	{
		const float Along = FMath::Clamp(Frame->Speed / 120.f, 0.f, 1.f);
		S.HipsTurn = Around(R, FMath::Lerp(8.f, 74.f, Along));
		S.Hips.Z += FMath::Lerp(0.f, 24.f, Along) + FMath::Sin(Clock * 2.2f) * 2.f;
		S.SpinePitch = FMath::Lerp(4.f, -14.f, Along);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float Angle = (Phase + (Side == 0 ? 0.f : 0.5f)) * 2.f * UE_PI;
			const FVector Down = FMath::Lerp(-UpAxis, -F * 0.96f - UpAxis * 0.28f, Along).GetSafeNormal();
			const float Kick = FMath::Sin(Angle * 3.f) * FMath::Lerp(9.f, 14.f, Along);
			S.Foot[Side] = S.Hips + R * (SideSign[Side] * 10.f) + Down * (Leg * 0.93f) + UpAxis * Kick + F * (Kick * (1.f - Along));
			S.FootPitch[Side] = -55.f * Along - 20.f;
			const FVector Stroke = F * (FMath::Cos(Angle) * 55.f + 42.f) + UpAxis * (FMath::Sin(Angle) * 26.f - 4.f) + R * (SideSign[Side] * (20.f + 10.f * FMath::Sin(Angle)));
			const FVector Scull = R * (SideSign[Side] * (48.f + 10.f * FMath::Sin(Angle))) + F * (22.f + 8.f * FMath::Cos(Angle)) + UpAxis * 30.f;
			S.Hand[Side] = S.Hips + FMath::Lerp(Scull, Stroke, Along);
		}
		break;
	}
	case EBCPoseMode::Ladder:
	{
		S.Hips += F * 6.f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float Rise = FMath::Cos((Phase + (Side == 0 ? 0.f : 0.5f)) * 2.f * UE_PI);
			S.Foot[Side] += F * 22.f + UpAxis * (24.f + 17.f * Rise);
			S.Hand[Side] = FVector(HipsRef.X, HipsRef.Y, ShoulderZ) + F * 36.f + R * (SideSign[Side] * 20.f) + UpAxis * (22.f - 17.f * Rise);
		}
		break;
	}
	case EBCPoseMode::Traverse:
	{
		const float A = Frame->TraverseAlpha;
		const float Tuck = FMath::Sin(A * UE_PI);
		S.SpinePitch = 16.f + 26.f * Tuck;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			S.Foot[Side] += UpAxis * (Leg * (Side == 0 ? 0.42f : 0.3f) * Tuck) + F * ((Side == 0 ? 24.f : -10.f) * Tuck);
			S.FootPitch[Side] = -15.f * Tuck;
			const FVector Reach = FVector(HipsRef.X, HipsRef.Y, ShoulderZ) + F * 46.f + UpAxis * FMath::Lerp(28.f, -52.f, FMath::SmoothStep(0.f, 0.6f, A));
			S.Hand[Side] = Reach + R * (SideSign[Side] * 22.f);
		}
		break;
	}
	case EBCPoseMode::Seat:
	{
		if (Frame->SeatPose == EBCSeatPose::Stand)
		{
			// On the running board: knees a little bent, feet apart along the board
			S.SpinePitch = 4.f + Breath * 0.6f;
			for (int32 Side = 0; Side < 2; ++Side)
			{
				S.Foot[Side] = HipsRef + R * (SideSign[Side] * 9.f) + F * (SideSign[Side] * -17.f) - UpAxis * (Leg * 0.95f);
				S.Hand[Side] = HipsRef + R * (SideSign[Side] * 27.f) + F * 8.f - UpAxis * 4.f;
			}
			break;
		}
		const bool bAstride = Frame->SeatPose == EBCSeatPose::Horse || Frame->SeatPose == EBCSeatPose::Motorcycle;
		S.HipsTurn = Around(R, bAstride ? 0.f : -12.f);
		S.SpinePitch = (Frame->SeatPose == EBCSeatPose::Motorcycle ? 22.f : bAstride ? 4.f : -2.f) + (Frame->bDead ? 38.f : 0.f) + Breath * 0.6f;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			S.Foot[Side] = bAstride
				? HipsRef + R * (SideSign[Side] * 32.f) + F * 22.f - UpAxis * (Leg * 0.72f)
				: HipsRef + R * (SideSign[Side] * 13.f) + F * (Leg * 0.72f + (Side == 0 ? 0.f : 8.f)) - UpAxis * (Leg * 0.42f);
			S.FootPitch[Side] = bAstride ? 8.f : 14.f;
			S.Hand[Side] = Frame->SeatPose == EBCSeatPose::Drive || bAstride
				? HipsRef + F * 44.f + UpAxis * 26.f + R * (SideSign[Side] * (bAstride ? 26.f : 17.f))
				: HipsRef + F * 30.f + UpAxis * 8.f + R * (SideSign[Side] * 14.f);
		}
		break;
	}
	case EBCPoseMode::Down:
	{
		// On the side, one arm pulling
		const float Pull = FMath::Sin(Phase * 2.f * UE_PI);
		S.Hips = FVector(HipsRef.X, HipsRef.Y, 17.f + Breath * 0.4f) - F * 20.f;
		S.HipsTurn = Around(F, 24.f) * Around(R, 82.f);
		S.SpinePitch = -10.f + Breath * 1.5f;
		S.Foot[0] = S.Hips - F * (Leg * 0.92f) - R * 10.f - UpAxis * 6.f;
		S.Foot[1] = S.Hips - F * (Leg * (0.62f + 0.12f * Pull)) + R * 22.f - UpAxis * 6.f;
		S.FootPitch[0] = S.FootPitch[1] = -60.f;
		S.Hand[0] = S.Hips + F * (68.f + 14.f * Pull) - R * 24.f - UpAxis * 12.f;
		S.Hand[1] = S.Hips + F * 16.f + R * 14.f - UpAxis * 4.f;
		break;
	}
	}
	return S;
}

void FBCLocomotionNode::EvaluateShape(FPoseContext& Output)
{
	using namespace BCBone;
	Output.ResetToRefPose();
	FBCPoseEdit Edit(Output.Pose, *Bones);
	if (!Bones->Has(Hips) || !Bones->Has(FootL) || !Bones->Has(FootR) || !Bones->Has(UpperArmL) || !Bones->Has(UpperLegL))
	{
		return;
	}
	const FBCBodyShape Goal = Shape(Edit);
	const FBCBodyShape S = ShapeBlend >= 1.f ? Goal : FBCBodyShape::Mix(ShapeFrom, Goal, FMath::SmoothStep(0.f, 1.f, ShapeBlend));
	ShapeLast = S;
	bShapeShown = true;

	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;
	const FQuat FootTurn[2] = { Edit.Get(FootL).GetRotation(), Edit.Get(FootR).GetRotation() };

	Edit.Move(Hips, S.Hips - Edit.At(Hips));
	Edit.Turn(Hips, S.HipsTurn);
	const FVector BodyRight = S.HipsTurn.RotateVector(R);
	const FVector BodyUp = S.HipsTurn.RotateVector(UpAxis);
	const FQuat Side = Around(F, -S.SpineSide * 0.5f);
	Edit.Turn(Spine, Side * Around(BodyRight, S.SpinePitch * 0.45f) * Around(BodyUp, S.SpineTwist * 0.4f));
	Edit.Turn(Chest, Side * Around(BodyRight, S.SpinePitch * 0.55f) * Around(BodyUp, S.SpineTwist * 0.6f));
	Edit.Turn(Neck, Around(BodyRight, -S.SpinePitch * 0.5f));
	Edit.Turn(Head, Around(BodyRight, -S.SpinePitch * 0.35f));

	FBCFingers Loose;
	Loose.Bend[1] += 6.f * FMath::Sin(Frame->Seed * 5.f);
	Loose.Bend[4] += 8.f * FMath::Sin(Frame->Seed * 3.f);
	Edit.Curl(0, Loose, 1.f);
	Edit.Curl(1, Loose, 1.f);

	Edit.Reach(UpperLegL, LowerLegL, FootL, S.Foot[0], F, 1.f);
	Edit.Reach(UpperLegR, LowerLegR, FootR, S.Foot[1], F, 1.f);
	Edit.SetRotation(FootL, Around(R, -S.FootPitch[0]) * Around(UpAxis, -S.ToesOut) * FootTurn[0]);
	Edit.SetRotation(FootR, Around(R, -S.FootPitch[1]) * Around(UpAxis, S.ToesOut) * FootTurn[1]);

	// Elbows point back and a little out. The hand follows the forearm, so its own rotation goes with it.
	for (int32 Hand = 0; Hand < 2; ++Hand)
	{
		const int32* Chain = ArmChains[Hand];
		if (!Bones->Has(Chain[2]) || !Bones->Has(Chain[3]))
		{
			continue;
		}
		// The models are made with raised arms. Collarbones sink when the arms hang: about 11 degrees, 3 when the hand is at shoulder height,
		// and they rise with a hand that goes higher.
		if (Bones->Has(Chain[0]))
		{
			const FVector Joint = Edit.At(Chain[1]);
			const double Length = FMath::Max(1.0, FVector::Dist(Joint, Edit.At(Chain[2])) + FVector::Dist(Edit.At(Chain[2]), Edit.At(Chain[3])));
			const float Hang = FMath::Clamp(static_cast<float>((Joint.Z - S.Hand[Hand].Z) / Length), -1.f, 1.f);
			const FVector Down = FVector::CrossProduct(Joint - Edit.At(Chain[0]), -UpAxis);
			if (!Down.IsNearlyZero(0.01))
			{
				Edit.Turn(Chain[0], Around(Down, Hang >= 0.f ? FMath::Lerp(3.f, 11.f, Hang) : FMath::Lerp(3.f, -12.f, -Hang)));
			}
		}
		const FTransform HandLocal = Output.Pose[Bones->Index[Chain[3]]];
		Edit.Reach(Chain[1], Chain[2], Chain[3], S.Hand[Hand], -F + R * (Hand == 0 ? -0.35f : 0.35f) - UpAxis * 0.4f, 1.f);
		Output.Pose[Bones->Index[Chain[3]]] = HandLocal;
	}
}

void FBCLocomotionNode::Evaluate_AnyThread(FPoseContext& Output)
{
	const bool bMatchOnly = MatchWeight >= 0.999f;
	if (Matcher && bMatchOnly)
	{
		Matching.Evaluate(Output);
		return;
	}

	// Clips and computed pose
	bShapeShown = false;
	Output.ResetToRefPose();
	if (ShapeWeight < 0.999f)
	{
		EvaluateClips(Output);
	}
	if (ShapeWeight > 0.001f)
	{
		if (ShapeWeight >= 0.999f)
		{
			EvaluateShape(Output);
		}
		else
		{
			FPoseContext Computed(Output);
			EvaluateShape(Computed);
			for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
			{
				Output.Pose[Bone].BlendWith(Computed.Pose[Bone], ShapeWeight);
			}
		}
	}
	// Back to the measure of the clips: action clips and matched poses come in it, and FBCBodyNode turns all of it into this person's own.
	if (Bones->Has(BCBone::Hips))
	{
		FBCPoseEdit Edit(Output.Pose, *Bones);
		FTransform Now = Edit.Get(BCBone::Hips);
		Now.SetLocation(Now.GetLocation() * (1.0 / Bones->HipScale));
		Edit.Set(Bones->Index[BCBone::Hips], Now);
	}

	if (Matcher && MatchWeight > 0.001f)
	{
		FPoseContext Matched(Output);
		Matching.Evaluate(Matched);
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			Output.Pose[Bone].BlendWith(Matched.Pose[Bone], MatchWeight);
		}
	}
}

// ---------------------------------------------------------------- upper body actions

void FBCHeldPoseNode::Evaluate_AnyThread(FPoseContext& Output)
{
	if (Held)
	{
		Output.Pose.CopyBonesFrom(Held->Pose);
		Output.Curve.CopyFrom(Held->Curve);
	}
	else
	{
		Output.ResetToRefPose();
	}
}

void FBCUpperBodyNode::Initialize_AnyThread(const FAnimationInitializeContext& Context)
{
	FAnimNode_Base::Initialize_AnyThread(Context);
	Base.Initialize(Context);
	Upper.Initialize(Context);
}

void FBCUpperBodyNode::CacheBones_AnyThread(const FAnimationCacheBonesContext& Context)
{
	Base.CacheBones(Context);
	Upper.CacheBones(Context);

	const FBoneContainer& Container = Context.AnimInstanceProxy->GetRequiredBones();
	Weights.Init(0.f, Container.GetCompactPoseNumBones());
	const int32 Spine = Bones->Index[BCBone::Spine].GetInt();
	const int32 Chest = Bones->Index[BCBone::Chest].GetInt();
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		const int32 Parent = Container.GetParentBoneIndex(FCompactPoseBoneIndex(Index)).GetInt();
		Weights[Index] = Index == Chest ? 1.f : Index == Spine ? 0.5f : Parent != INDEX_NONE ? Weights[Parent] : 0.f;
	}
}

void FBCUpperBodyNode::Update_AnyThread(const FAnimationUpdateContext& Context)
{
	Base.Update(Context);
	Upper.Update(Context);
}

void FBCUpperBodyNode::Evaluate_AnyThread(FPoseContext& Output)
{
	Base.Evaluate(Output);

	FPoseContext Action(Output);
	Holder->Held = &Output;
	Upper.Evaluate(Action);
	Holder->Held = nullptr;
	for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
	{
		const float Weight = Weights.IsValidIndex(Bone.GetInt()) ? Weights[Bone.GetInt()] : 0.f;
		if (Weight > 0.f)
		{
			Output.Pose[Bone].BlendWith(Action.Pose[Bone], Weight);
		}
	}
}

// ---------------------------------------------------------------- the body in the world

void FBCBodyNode::Initialize_AnyThread(const FAnimationInitializeContext& Context)
{
	FAnimNode_Base::Initialize_AnyThread(Context);
	Source.Initialize(Context);
}

void FBCBodyNode::CacheBones_AnyThread(const FAnimationCacheBonesContext& Context)
{
	const FBoneContainer& Container = Context.AnimInstanceProxy->GetRequiredBones();
	const_cast<FBCBones*>(Bones)->Cache(Container);
	Source.CacheBones(Context);

	// Height of the ankle when standing
	if (Bones->Has(BCBone::FootL))
	{
		FTransform Foot = FTransform::Identity;
		for (FCompactPoseBoneIndex Bone = Bones->Index[BCBone::FootL]; Bone.GetInt() != INDEX_NONE; Bone = Container.GetParentBoneIndex(Bone))
		{
			Foot = Foot * Container.GetRefPoseTransform(Bone);
		}
		AnkleHeight = FMath::Clamp(static_cast<float>(Foot.GetLocation().Z), 3.f, 20.f);
	}
}

void FBCBodyNode::Update_AnyThread(const FAnimationUpdateContext& Context)
{
	const float DeltaTime = Context.GetDeltaTime();
	const bool bGun = Frame->Stance == EBCHoldStance::Pistol || Frame->Stance == EBCHoldStance::LongGun;
	const bool bFree = Frame->Mode != EBCPoseMode::Traverse && Frame->Mode != EBCPoseMode::Ladder && Frame->Mode != EBCPoseMode::Swim && Frame->Mode != EBCPoseMode::Board;
	AimWeight = Ease(AimWeight, Frame->bAiming && bGun && bFree ? 1.f : 0.f, DeltaTime, 13.f);
	HoldWeight = Ease(HoldWeight, bGun && bFree && (Frame->Mode != EBCPoseMode::Down || Frame->bAiming) ? 1.f : 0.f, DeltaTime, 9.f);
	FistWeight = Ease(FistWeight, Frame->Stance != EBCHoldStance::None && Frame->Stance != EBCHoldStance::Carry ? 1.f : 0.f, DeltaTime, 14.f);
	PressWeight = Ease(PressWeight, Frame->bPressing ? 1.f : 0.f, DeltaTime, 6.f);
	PointWeight = Ease(PointWeight, Frame->bPointing ? 1.f : 0.f, DeltaTime, 7.f);
	BendWeight = Ease(BendWeight, Frame->bDragging ? 1.f : 0.f, DeltaTime, 5.f);
	ClipWeight = Ease(ClipWeight, Frame->bClipHands ? 1.f : 0.f, DeltaTime, 11.f);
	const bool bStanding = Frame->Mode == EBCPoseMode::Ground || Frame->Mode == EBCPoseMode::Cover;
	FootWeight = Ease(FootWeight, bStanding && Frame->bFootTraced ? 1.f : 0.f, DeltaTime, 10.f);
	Gaze = Ease(Gaze, Frame->GazeWeight, DeltaTime, 5.f);
	GazeNow = FMath::Lerp(Frame->GazeDirection, GazeNow, FMath::Exp(-9.f * DeltaTime)).GetSafeNormal(UE_SMALL_NUMBER, Frame->Forward);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Frame->bHandTarget[Side])
		{
			TargetAt[Side] = Frame->HandTarget[Side];
			bWheelTarget = Frame->bOnWheel;
			PalmNow = Frame->bReaching ? Frame->ReachPalm : 0;
		}
		TargetWeight[Side] = Ease(TargetWeight[Side], Frame->bHandTarget[Side] ? 1.f : 0.f, DeltaTime, 12.f);
	}
	HornNow = Ease(HornNow, Frame->HornWeight, DeltaTime, 15.f);
	SillNow = Ease(SillNow, Frame->SillWeight, DeltaTime, Frame->SillWeight > 0.5f ? 2.6f : 8.f);
	RimNow[0] = Frame->RimTurn[0];
	RimNow[1] = Frame->RimTurn[1];
	ReachBend = Ease(ReachBend, Frame->bReaching ? Frame->ReachBend : 0.f, DeltaTime, 6.f);
	ReachDrop = Ease(ReachDrop, Frame->bReaching ? Frame->ReachDrop : 0.f, DeltaTime, 6.f);
	BreathClock = FMath::Fmod(BreathClock + DeltaTime * FMath::Lerp(1.5f, 4.6f, Frame->Exertion), 2.f * UE_PI);
	Breath = FMath::Sin(BreathClock + Frame->Seed) * FMath::Lerp(0.5f, 2.6f, Frame->Exertion);
	UpdateTurn(DeltaTime);
	Source.Update(Context);
}

void FBCBodyNode::UpdateTurn(float DeltaTime)
{
	// The capsule goes round in a fifth of a second, so that the hand feels no delay. A body cannot: what is faster than a tight curve it makes up for in the next steps.
	if (Frame->Mode == EBCPoseMode::Ground && Frame->bMoving && Frame->bMid && !Frame->bAiming && FMath::Abs(Frame->YawDelta) < 60.f)
	{
		const float Curve = 220.f * DeltaTime;
		PivotYaw = FMath::Clamp(PivotYaw - (Frame->YawDelta - FMath::Clamp(Frame->YawDelta, -Curve, Curve)), -120.f, 120.f);
	}
	PivotYaw = Ease(PivotYaw, 0.f, DeltaTime, Frame->bAiming ? 20.f : 7.5f);
	const bool bOnSpot = Frame->Mode == EBCPoseMode::Ground && !Frame->bMoving && Frame->bMid && FMath::Abs(Frame->YawDelta) < 60.f;
	if (!bOnSpot)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			FootYaw[Side] = Ease(FootYaw[Side], 0.f, DeltaTime, 11.f);
			FootLift[Side] = Ease(FootLift[Side], 0.f, DeltaTime, 14.f);
		}
		StepSide = -1;
		return;
	}
	for (float& Yaw : FootYaw)
	{
		Yaw = FMath::Clamp(Yaw - Frame->YawDelta, -88.f, 88.f);
	}
	SinceTurn = FMath::Abs(Frame->YawDelta) > 12.f * DeltaTime ? 0.f : SinceTurn + DeltaTime;
	if (StepSide < 0)
	{
		// Turning right the right foot goes first. Small rests are put right once the turn is over.
		const float Behind = (FootYaw[0] + FootYaw[1]) * 0.5f;
		const int32 First = Behind < 0.f ? 1 : 0;
		const float Limit = SinceTurn > 0.45f ? 7.f : 40.f;
		const int32 Next = FMath::Abs(FootYaw[First]) > Limit ? First : FMath::Abs(FootYaw[1 - First]) > Limit ? 1 - First : -1;
		if (Next >= 0)
		{
			StepSide = Next;
			StepTime = 0.f;
			StepFrom = FootYaw[Next];
		}
	}
	if (StepSide >= 0)
	{
		StepFrom -= Frame->YawDelta;
		StepTime += DeltaTime / FMath::Lerp(0.34f, 0.19f, FMath::Clamp(FMath::Abs(StepFrom) / 80.f, 0.f, 1.f));
		const float Share = FMath::Clamp(StepTime, 0.f, 1.f);
		FootYaw[StepSide] = StepFrom * (1.f - FMath::SmoothStep(0.f, 1.f, Share));
		FootLift[StepSide] = FMath::Sin(Share * UE_PI) * FMath::Lerp(3.f, 7.f, FMath::Clamp(FMath::Abs(StepFrom) / 45.f, 0.f, 1.f));
		if (Share >= 1.f)
		{
			FootLift[StepSide] = 0.f;
			// The other foot follows without a pause.
			const int32 Other = 1 - StepSide;
			StepSide = FMath::Abs(FootYaw[Other]) > 7.f ? Other : -1;
			StepTime = 0.f;
			StepFrom = FootYaw[Other];
		}
	}
}

void FBCBodyNode::OwnLengths(FCompactPose& Pose) const
{
	const FBoneContainer& Container = Pose.GetBoneContainer();
	const FCompactPoseBoneIndex HipsIndex = Bones->Index[BCBone::Hips];
	for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
	{
		if (Bone != HipsIndex)
		{
			Pose[Bone].SetTranslation(Container.GetRefPoseTransform(Bone).GetTranslation());
		}
	}
	FBCPoseEdit Edit(Pose, *Bones);
	FTransform Now = Edit.Get(BCBone::Hips);
	Now.SetLocation(Now.GetLocation() * Bones->HipScale);
	Edit.Set(HipsIndex, Now);
}

void FBCBodyNode::Turning(FBCPoseEdit& Edit, FVector (&FootAt)[2], FQuat (&FootTurn)[2])
{
	const float HipYaw = FMath::Clamp((FootYaw[0] + FootYaw[1]) * 0.5f, -50.f, 50.f);
	if (FMath::Abs(FootYaw[0]) + FMath::Abs(FootYaw[1]) < 0.3f && FootLift[0] + FootLift[1] < 0.05f)
	{
		return;
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FQuat Turn = Around(UpAxis, FootYaw[Side]);
		FootAt[Side] = Turn.RotateVector(FootAt[Side]) + UpAxis * FootLift[Side];
		FootTurn[Side] = Turn * FootTurn[Side];
	}
	// Hips half way with the feet and over the one that stands; the back makes up for it, so that the chest keeps facing ahead.
	const FQuat Turn = Around(UpAxis, HipYaw);
	const FVector HipsAt = Edit.At(BCBone::Hips);
	const float Over = (FootLift[0] - FootLift[1]) * 0.45f;
	Edit.Move(BCBone::Hips, Turn.RotateVector(HipsAt) - HipsAt + Frame->Right * Over - UpAxis * (FMath::Abs(Over) * 0.3f));
	Edit.Turn(BCBone::Hips, Turn);
	Edit.Turn(BCBone::Spine, Around(UpAxis, HipYaw * -0.5f));
	Edit.Turn(BCBone::Chest, Around(UpAxis, HipYaw * -0.5f));
}

void FBCBodyNode::Pivot(FBCPoseEdit& Edit, FVector (&FootAt)[2], FQuat (&FootTurn)[2])
{
	if (FMath::Abs(PivotYaw) < 1.f)
	{
		return;
	}
	// Feet and hips last, then the chest; the head is there first. The knees give while the weight goes over the outer foot.
	const FQuat Turn = Around(UpAxis, PivotYaw);
	const float Hard = FMath::Min(1.f, FMath::Abs(PivotYaw) / 80.f);
	const float Side = PivotYaw > 0.f ? 1.f : -1.f;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FootAt[Index] = Turn.RotateVector(FootAt[Index]);
		FootTurn[Index] = Turn * FootTurn[Index];
	}
	const FVector HipsAt = Edit.At(BCBone::Hips);
	Edit.Move(BCBone::Hips, Turn.RotateVector(HipsAt) - HipsAt - UpAxis * (6.0 * Hard));
	Edit.Turn(BCBone::Hips, Turn);
	Edit.Turn(BCBone::Spine, Around(UpAxis, PivotYaw * -0.2f) * Around(Frame->Right, 5.f * Hard));
	Edit.Turn(BCBone::Chest, Around(UpAxis, PivotYaw * -0.22f) * Around(Frame->Right, 4.f * Hard) * Around(Frame->Forward, Side * -5.f * Hard));
	Edit.Turn(BCBone::Neck, Around(UpAxis, PivotYaw * -0.2f) * Around(Frame->Right, -6.f * Hard));
	Edit.Turn(BCBone::Head, Around(UpAxis, PivotYaw * -0.18f));
}

void FBCBodyNode::Character(FBCPoseEdit& Edit, const FVector (&FootAt)[2])
{
	using namespace BCBone;
	if (Frame->Mode != EBCPoseMode::Ground)
	{
		return;
	}
	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;
	const float Move = FMath::Clamp(Frame->Speed / 120.f, 0.f, 1.f) * (1.f - 0.5f * FMath::Clamp((Frame->Speed - 350.f) / 250.f, 0.f, 1.f));

	// The walk itself tells where it is: which foot is ahead, and which one carries the weight.
	const float Ahead = FMath::Clamp(static_cast<float>(FVector::DotProduct(FootAt[1] - FootAt[0], F)) / 45.f, -1.f, 1.f);
	const float OnRight = FMath::Clamp(static_cast<float>(FootAt[0].Z - FootAt[1].Z) / 8.f, -1.f, 1.f);

	// Acceleration leans the whole person, from the feet: into a start, back in a stop, into a curve. Uphill as well.
	const float LeanForward = FMath::Clamp(static_cast<float>(Frame->Acceleration.X) * 0.0105f, -14.f, 17.f) * (Frame->bCrouched || Frame->bAiming ? 0.45f : 1.f);
	const float LeanSide = FMath::Clamp(static_cast<float>(Frame->Acceleration.Y) * 0.013f, -13.f, 13.f);
	const FVector Slope = Frame->FootNormal[0] + Frame->FootNormal[1];
	const float Uphill = Frame->bFootTraced ? FMath::Clamp(static_cast<float>(-FVector::DotProduct(Slope, F)) * 14.f, -5.f, 8.f) * FMath::Clamp(Frame->Speed / 150.f, 0.f, 1.f) : 0.f;

	const FVector Shift = R * (OnRight * 2.2f * Frame->Sway * Move + LeanSide * 0.55f) + F * (LeanForward * 1.1f) - UpAxis * (FMath::Abs(LeanForward) * 0.22f + FMath::Max(0.f, OnRight) * 3.8f * Frame->Limp * Move);
	Edit.Move(Hips, Shift);
	// The movement answers at once; what shows the effort is the body, which falls into the first step and sits back into the last one.
	Edit.Turn(Hips, Around(R, LeanForward * 0.6f) * Around(F, OnRight * (3.f * Frame->Sway + 2.f * Frame->Limp) * Move - LeanSide * 0.35f) * Around(UpAxis, Ahead * 4.f * Frame->Sway * Move));

	// Shoulders against hips, chest out for a swagger, bent for age.
	const float Pitch = Frame->Stoop * 22.f - Frame->Swagger * 3.5f + LeanForward * 0.4f + Uphill + OnRight * 3.f * Frame->Limp * Move;
	Edit.Turn(Spine, Around(R, Pitch * 0.5f) * Around(F, -LeanSide * 0.35f - OnRight * 2.f * Frame->Swagger * Move));
	Edit.Turn(Chest, Around(R, Pitch * 0.5f) * Around(F, -LeanSide * 0.3f + OnRight * 5.f * Frame->Swagger * Move) * Around(UpAxis, -Ahead * (4.f * Frame->Swagger + 3.f * Frame->Sway) * Move));
	// The head stays level.
	Edit.Turn(Neck, Around(R, -Pitch * 0.6f - LeanForward * 0.45f) * Around(F, LeanSide * 0.6f));
}

void FBCBodyNode::Riding(FBCPoseEdit& Edit)
{
	if (Frame->Duck > 0.01f)
	{
		// Down and ahead on the seat, back against it, chin in; the knees come up, so that the feet stay on the floor.
		const float Duck = Frame->Duck;
		Edit.Move(BCBone::Hips, Frame->Forward * (4.0 * Duck) - UpAxis * (6.0 * Duck));
		Edit.Turn(BCBone::Spine, Around(Frame->Right, -9.f * Duck));
		Edit.Turn(BCBone::Chest, Around(Frame->Right, -9.f * Duck));
		Edit.Turn(BCBone::Neck, Around(Frame->Right, 16.f * Duck));
		const int32 Thighs[2] = { BCBone::UpperLegL, BCBone::UpperLegR };
		const int32 Shins[2] = { BCBone::LowerLegL, BCBone::LowerLegR };
		for (int32 Leg = 0; Leg < 2; ++Leg)
		{
			if (Bones->Has(Thighs[Leg]) && Bones->Has(Shins[Leg]))
			{
				Edit.Turn(Thighs[Leg], Around(Frame->Right, -8.f * Duck));
				Edit.Turn(Shins[Leg], Around(Frame->Right, 8.f * Duck));
			}
		}
	}
	// A curve presses people outwards, the brake throws them forward, and the head follows a little more.
	const float Side = FMath::Clamp(static_cast<float>(Frame->Acceleration.Y) * 0.008f, -8.f, 8.f);
	const float Nod = FMath::Clamp(static_cast<float>(-Frame->Acceleration.X) * 0.007f, -4.f, 8.f);
	// Shoulders go with a wheel that is turned far.
	const float Shoulders = Frame->bOnWheel ? FMath::Clamp(Frame->WheelDegrees * 0.05f, -9.f, 9.f) : 0.f;
	const FQuat Lean = Around(UpAxis, Shoulders * 0.5f) * Around(Frame->Forward, Side * 0.5f) * Around(Frame->Right, Nod * 0.5f);
	Edit.Turn(BCBone::Spine, Lean);
	Edit.Turn(BCBone::Chest, Lean);
	Edit.Turn(BCBone::Neck, Around(Frame->Forward, Side * -0.6f) * Around(Frame->Right, Nod * 0.5f));
}

void FBCBodyNode::Lying(FBCPoseEdit& Edit)
{
	if (PressWeight > 0.001f && Bones->Has(BCBone::Chest))
	{
		// Belly and sides as the body lies now
		const FQuat Lies = Edit.Get(BCBone::Hips).GetRotation() * Bones->HipsRestTurn.Inverse();
		const FVector Front = Lies.RotateVector(Frame->Forward);
		const FVector Aside = Lies.RotateVector(Frame->Right);
		const FVector Wound = FMath::Lerp(Edit.At(BCBone::Hips), Edit.At(BCBone::Chest), 0.45) + Front * 12.0;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// The left hand below, the right one on top of it, unless there is a pistol in it
			const float Weight = PressWeight * (Side == 1 ? 1.f - FMath::Max(FistWeight, PointWeight) : 1.f);
			const FQuat Turn = Frame->Hands.Turn(Side, Aside * (Side == 0 ? 1.0 : -1.0), -Front);
			Edit.ReachArm(Side, Frame->Hands.Wrist(Side, Wound + Front * (Side == 1 ? 3.0 : 0.0), Turn), Aside * (Side == 0 ? -1.0 : 1.0), Weight);
			Edit.TurnHand(Side, Turn, Weight);
		}
	}
	const int32 Side = FistWeight > 0.5f ? 0 : 1;
	const int32* Chain = ArmChains[Side];
	if (PointWeight > 0.001f && Bones->Has(Chain[1]) && Bones->Has(Chain[2]) && Bones->Has(Chain[3]))
	{
		const FVector Joint = Edit.At(Chain[1]);
		const FVector Way = (Frame->PointAt - Joint).GetSafeNormal(UE_SMALL_NUMBER, Frame->Forward);
		const double Length = FVector::Dist(Joint, Edit.At(Chain[2])) + FVector::Dist(Edit.At(Chain[2]), Edit.At(Chain[3]));
		// Off the ground at least, or the arm would lie in the dust.
		const FVector At = Joint + (Way + UpAxis * 0.12).GetSafeNormal() * (Length * 0.96);
		Edit.ReachArm(Side, At, -UpAxis, PointWeight);
		Edit.TurnHand(Side, Frame->Hands.Turn(Side, Way, -UpAxis), PointWeight);
		Edit.Curl(Side, FBCFingers{ { 40.f, 0.f, 64.f, 66.f, 66.f } }, PointWeight);
	}
}

void FBCBodyNode::Upper(FBCPoseEdit& Edit)
{
	using namespace BCBone;
	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;

	// Breathing: the chest opens and the collarbones rise. Hardly to be seen at rest, heavy after a sprint.
	if (!Frame->bDead)
	{
		Edit.Turn(Chest, Around(R, -Breath * 0.8f));
		Edit.Turn(Neck, Around(R, Breath * 0.6f));
		Edit.Turn(ShoulderL, Around(F, Breath * -0.9f));
		Edit.Turn(ShoulderR, Around(F, Breath * 0.9f));
	}

	// Blows and the kick of the gun. The head is thrown a moment longer than the chest.
	if (!Frame->HitLean.IsNearlyZero(0.05))
	{
		const float Forward = static_cast<float>(Frame->HitLean.X);
		const float Sideways = static_cast<float>(Frame->HitLean.Y);
		const FQuat Lean = Around(UpAxis, Sideways * 0.45f) * Around(R, Forward * 0.5f) * Around(F, -Sideways * 0.4f);
		Edit.Turn(Spine, Lean);
		Edit.Turn(Chest, Lean);
		Edit.Turn(Neck, Around(R, Forward * 0.35f) * Around(F, -Sideways * 0.35f));
	}

	if (Frame->Pain > 0.01f)
	{
		// Quick to come, slow to go.
		const float Hurts = FMath::SmoothStep(0.f, 1.f, Frame->Pain) * (1.f - 0.6f * AimWeight);
		const int32 Shoulder = Frame->PainSide > 0.f ? ShoulderR : ShoulderL;
		switch (Frame->PainPart)
		{
		case 1:
			// Head: thrown away from it, chin to the shoulder.
			Edit.Turn(Neck, Around(F, Frame->PainSide * -13.f * Hurts) * Around(R, 9.f * Hurts));
			Edit.Turn(Head, Around(F, Frame->PainSide * -15.f * Hurts) * Around(UpAxis, Frame->PainSide * -12.f * Hurts));
			break;
		case 2:
			// Arm: that shoulder goes back and up, the body turns round it.
			Edit.Turn(Chest, Around(UpAxis, Frame->PainSide * 16.f * Hurts) * Around(F, Frame->PainSide * -5.f * Hurts));
			Edit.Turn(Shoulder, Around(F, Frame->PainSide * -13.f * Hurts));
			Edit.Turn(Neck, Around(UpAxis, Frame->PainSide * -7.f * Hurts));
			break;
		case 3:
			// Leg: down over it.
			Edit.Turn(Spine, Around(R, 9.f * Hurts) * Around(F, Frame->PainSide * 8.f * Hurts));
			Edit.Turn(Neck, Around(R, 7.f * Hurts));
			break;
		default:
			// Trunk: folds, shoulders in.
			Edit.Turn(Spine, Around(R, 9.f * Hurts));
			Edit.Turn(Chest, Around(R, 7.f * Hurts) * Around(F, Frame->PainSide * 4.f * Hurts));
			Edit.Turn(ShoulderL, Around(UpAxis, 7.f * Hurts));
			Edit.Turn(ShoulderR, Around(UpAxis, -7.f * Hurts));
			break;
		}
	}

	const float AimPitch = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(Frame->AimDirection.Z), -1.f, 1.f)));
	const float AimYaw = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(FVector::DotProduct(Frame->AimDirection, R)), static_cast<float>(FVector::DotProduct(Frame->AimDirection, F))));
	if (AimWeight > 0.001f)
	{
		// In a seat the shoulders do all the turning.
		const float YawLimit = Frame->Mode == EBCPoseMode::Seat ? 95.f : 70.f;
		const float Yaw = FMath::Clamp(AimYaw, -YawLimit, YawLimit) * AimWeight;
		const float Pitch = FMath::Clamp(AimPitch, -65.f, 65.f) * AimWeight;
		// Positive rotation about R tips forward, so looking up is negative.
		const FQuat Half = Around(UpAxis, Yaw * 0.45f) * Around(R, -Pitch * 0.28f - Frame->Recoil * 1.6f);
		Edit.Turn(Spine, Half);
		Edit.Turn(Chest, Half);
	}

	// Head and eyes. The eyes are there at once, the head comes after them.
	if (Gaze > 0.001f)
	{
		const auto Angles = [&F, &R](const FVector& Look)
		{
			return FVector2f(
				FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(FVector::DotProduct(Look, R)), static_cast<float>(FVector::DotProduct(Look, F)))),
				FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(Look.Z), -1.f, 1.f))));
		};
		const FVector2f Slow = Angles(GazeNow);
		const FVector2f Quick = Angles(Frame->GazeDirection);
		// Someone behind is not stared at through the shoulder blades.
		const float Weight = Gaze * (1.f - FMath::Clamp((FMath::Abs(Slow.X) - 105.f) / 40.f, 0.f, 1.f));
		const float DoneYaw = FMath::Clamp(AimYaw, -70.f, 70.f) * 0.9f * AimWeight;
		const float DonePitch = FMath::Clamp(AimPitch, -65.f, 65.f) * 0.56f * AimWeight;
		const float HeadYaw = FMath::Clamp(Slow.X - DoneYaw, -68.f, 68.f) * Weight * 0.9f;
		const float Free = 1.f - AimWeight;
		const float HeadPitch = FMath::Clamp(Slow.Y - DonePitch, -38.f, 42.f) * Weight * 0.9f + static_cast<float>(Frame->HeadMood.X) * Free;
		Edit.Turn(Neck, Around(UpAxis, HeadYaw * 0.4f) * Around(R, -HeadPitch * 0.4f));
		// A head that turns also tips a little.
		Edit.Turn(Head, Around(F, HeadYaw * -0.07f + static_cast<float>(Frame->HeadMood.Y) * Free) * Around(UpAxis, HeadYaw * 0.6f) * Around(R, -HeadPitch * 0.6f));
		const float EyeYaw = FMath::Clamp((Quick.X - DoneYaw) * Weight - HeadYaw + static_cast<float>(Frame->EyeOffset.X), -28.f, 28.f);
		const float EyePitch = FMath::Clamp((Quick.Y - DonePitch) * Weight - HeadPitch + static_cast<float>(Frame->EyeOffset.Y), -18.f, 16.f);
		const FQuat Eyes = Around(UpAxis, EyeYaw) * Around(R, -EyePitch);
		Edit.Turn(EyeL, Eyes);
		Edit.Turn(EyeR, Eyes);
	}

	// The cheek goes down to the stock.
	const float Cheek = Frame->Grip && Frame->Grip->Stock > 0.f ? AimWeight * HoldWeight * (1.f - ClipWeight) * (Frame->bFirstPerson ? 1.f : 0.45f) : 0.f;
	if (Cheek > 0.001f)
	{
		Edit.Turn(Neck, Around(R, 9.f * Cheek) * Around(F, -10.f * Cheek));
		Edit.Turn(Head, Around(F, -8.f * Cheek) * Around(R, -6.f * Cheek));
	}
}

void FBCBodyNode::HoldGun(FBCPoseEdit& Edit)
{
	using namespace BCBone;
	if (HoldWeight <= 0.001f || !Frame->Grip || !Bones->Has(UpperArmR) || !Bones->Has(LowerArmR) || !Bones->Has(HandR))
	{
		return;
	}
	const FBCGrip& Grip = *Frame->Grip;
	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;
	const FVector Elbow = -UpAxis - F * 0.25f;
	const bool bLong = Frame->Stance == EBCHoldStance::LongGun;
	const float Kick = Frame->Recoil;
	const float Free = 1.f - ClipWeight;
	/** A person with short arms has the butt a little further back. */
	float Back = 0.f;
	/** And the other hand holds nearer, in the line of the barrel. */
	float Slide = 0.f;
	// Through the sights the comb lies at the cheek. From behind one sees whether the butt is in the hollow of the shoulder or goes through the collar.
	const double ButtAhead = Frame->bFirstPerson ? 3.0 : 6.0;
	// High up it moves outwards, off the neck and the hat.
	const double Steep = Frame->bFirstPerson ? 0.0 : FMath::Clamp(FVector::DotProduct(Frame->AimDirection.GetSafeNormal(UE_SMALL_NUMBER, F), UpAxis), 0.0, 1.0);
	const double ButtUp = Frame->bFirstPerson ? 11.0 : 5.5;
	const double ButtIn = Frame->bFirstPerson ? 5.0 : -5.0 * Steep;

	const FVector Aim = Frame->AimDirection.GetSafeNormal(UE_SMALL_NUMBER, F);
	const FVector AimRight = FVector::CrossProduct(UpAxis, Aim).GetSafeNormal(UE_SMALL_NUMBER, R);
	const FVector AimUp = FVector::CrossProduct(Aim, AimRight).GetSafeNormal(UE_SMALL_NUMBER, UpAxis);
	if (Grip.Stock > 0.f && AimWeight > 0.01f && Bones->Has(UpperArmL))
	{
		// Nobody shoots a rifle with square shoulders: the left one goes ahead, or its arm would not reach the fore-end.
		const FVector Across = Edit.At(UpperArmR) - Edit.At(UpperArmL);
		const float Bladed = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(-FVector::DotProduct(Across, Aim)), static_cast<float>(FVector::DotProduct(Across, AimRight))));
		// Further still for a gun whose fore-end is far away.
		const float More = FMath::Clamp(30.f + Grip.ForeBack * 1.6f - Bladed, 0.f, 44.f) * AimWeight * HoldWeight * Free;
		Edit.Turn(Spine, Around(UpAxis, More * 0.4f));
		Edit.Turn(Chest, Around(UpAxis, More * 0.6f));
		Edit.Turn(Neck, Around(UpAxis, More * -0.5f));
		Edit.Turn(Head, Around(UpAxis, More * -0.5f));
		// Where the other hand belongs may still be too far for a short arm: round a little more, until it is there and not beside the wood.
		const FVector Hold = (bLong ? Frame->ForeGrip : Grip.Fore) - FVector(Grip.ForeBack, 0.0, 0.0);
		const FVector ForeAt = Edit.At(UpperArmR) - AimRight * ButtIn + Aim * (ButtAhead + Grip.Stock + Hold.X) + AimUp * (ButtUp + Hold.Z);
		const double Arm = FVector::Dist(Edit.At(UpperArmL), Edit.At(LowerArmL)) + FVector::Dist(Edit.At(LowerArmL), Edit.At(HandL));
		const float Short = static_cast<float>(FVector::Dist(Edit.At(UpperArmL), ForeAt) - Arm * 0.97 - 5.0);
		const float Extra = FMath::Clamp(Short * 2.f, 0.f, 34.f) * AimWeight * HoldWeight * Free;
		// The blow goes into the shoulder and takes it back.
		const float Round = Extra + Kick * 5.f * AimWeight * Free;
		Edit.Turn(Spine, Around(UpAxis, Round * 0.4f));
		Edit.Turn(Chest, Around(UpAxis, Round * 0.6f) * Around(R, Kick * -2.f * AimWeight * Free));
		Edit.Turn(Neck, Around(UpAxis, Round * -0.5f));
		Edit.Turn(Head, Around(UpAxis, Round * -0.5f));
		// Only a little: further back the butt would come out behind the shoulder.
		Back = FMath::Clamp(Short - Extra * 0.5f, 0.f, 1.5f);
		Slide = FMath::Clamp(Short - Extra * 0.5f - Back, 0.f, 9.f);
	}
	const FVector Shoulder = Edit.At(UpperArmR);
	const double ArmLength = FVector::Dist(Shoulder, Edit.At(LowerArmR)) + FVector::Dist(Edit.At(LowerArmR), Edit.At(HandR));

	// Where the gun is comes first; the hands follow from it. Butt in the hollow of the shoulder, or sights before the eye.
	FVector Aimed;
	if (Grip.Stock > 0.f)
	{
		Aimed = Shoulder - AimRight * ButtIn + Aim * (ButtAhead + Grip.Stock - Back - FMath::Min(Kick * 4.5, 2.5)) + AimUp * ButtUp;
	}
	else if (bLong)
	{
		Aimed = Shoulder + Aim * (ArmLength * 0.72 - Kick * 6.0) - AimRight * 8.0 - AimUp * 5.0;
	}
	else if (Frame->Mode == EBCPoseMode::Down)
	{
		// From the ground, over the elbow
		Aimed = Shoulder + Aim * (ArmLength * 0.95 - Kick * 6.0) + UpAxis * 6.0;
	}
	else
	{
		const FVector Eye = Edit.At(Head) + F * 8.0 + UpAxis * 4.0;
		// High up the elbows bend and the hands stay before the brim of the hat, or the arms seem to grow out of it.
		const double High = Frame->bFirstPerson ? 0.0 : FMath::Clamp(Aim.Z, 0.0, 1.0);
		Aimed = Eye + Aim * (ArmLength * (0.80 - 0.24 * High) - Kick * 6.0) + F * (16.0 * High) + AimRight * (Frame->bFirstPerson ? 2.0 : 11.0 - 4.0 * High) - AimUp * ((Frame->bFirstPerson ? 6.0 : 10.0) - Kick * 3.0);
	}
	// Ready: across the body, muzzle low and to the left. A pistol simply hangs from the arm.
	const double Reach = FMath::Clamp(ArmLength / 53.0, 0.7, 1.15);
	// Before the chest, also when it bends forward in a crouch. Seen from the own eyes it stays where it was.
	const FVector Ready = Edit.At(Spine) + (Frame->bFirstPerson ? F * 20.0 + R * 13.0 + UpAxis * 13.0
		: F * (26.0 * Reach + FMath::Max(0.0, FVector::DotProduct(Edit.At(Chest) - Edit.At(Spine), F))) + R * (20.0 * Reach) + UpAxis * (10.0 * Reach));
	const FVector ReadyWay = (F * 0.75 - R * 0.62 - UpAxis * 0.12).GetSafeNormal();
	const FVector AimedWay = (Aim + AimUp * (Kick * (Grip.Stock > 0.f ? 0.07 : 0.2))).GetSafeNormal();
	const float Up = bLong ? AimWeight : 1.f;
	const FVector Barrel = FMath::Lerp(ReadyWay, AimedWay, Up).GetSafeNormal(UE_SMALL_NUMBER, F);
	const FTransform Gun(FRotationMatrix::MakeFromXZ(Barrel, UpAxis).ToQuat(), FMath::Lerp(Ready, Aimed, Up));
	const FTransform Wrist = Frame->GunInHand.Inverse() * Gun;
	const float Weight = FMath::Clamp((bLong ? HoldWeight : AimWeight) * Free, 0.f, 1.f);
	Edit.ReachArm(1, Wrist.GetLocation(), Elbow + R * (Grip.Stock > 0.f && Frame->bFirstPerson ? 0.9f : 0.5f), Weight);
	Edit.TurnHand(1, Wrist.GetRotation(), Weight);

	if (bLong && ClipWeight > 0.01f)
	{
		// Reloading clips are made with the barrel in line with the hand. Turn the wrist so that the gun lies as they expect.
		const FQuat Straight = Frame->GunInHand.GetRotation() * FQuat(FVector::RightVector, FMath::DegreesToRadians(Grip.Pitch));
		Edit.TurnHand(1, Edit.Get(HandR).GetRotation() * Straight * Frame->GunInHand.GetRotation().Inverse(), ClipWeight * HoldWeight);
	}

	// The left hand holds the real gun, wherever the right arm could bring it.
	const float LeftWeight = Frame->Mode == EBCPoseMode::Down ? 0.f : Weight * (1.f - TargetWeight[0]);
	if (LeftWeight > 0.001f && Bones->Has(HandL))
	{
		const FTransform Held = Frame->GunInHand * Edit.Get(HandR);
		const FVector X = Held.GetRotation().GetAxisX();
		const FVector Y = Held.GetRotation().GetAxisY();
		const FVector Z = Held.GetRotation().GetAxisZ();
		const bool bUnder = bLong && !Grip.bFrontGrip;
		// The mark lies on the underside of the wood; the middle of the hand is a little above the skin of the palm.
		const FVector At = Held.TransformPosition((bLong ? Frame->ForeGrip : Grip.Fore) + FVector(-Grip.ForeBack - Slide, 0.0, bUnder ? 1.6 : 0.0));
		// Under the fore-end, fingers up on the far side; or closed round the front grip, or round the fist that holds the pistol.
		// The wrist stays below and beside the gun, so that the forearm goes neither through the drum nor through the tube.
		const FQuat Turn = bLong && Grip.bFrontGrip ? Frame->Hands.Turn(0, X * 0.2 + Y * 0.5 + Z, Y * 0.2 - X * 0.5)
			: bLong ? Frame->Hands.Turn(0, X * (0.5 - 0.5 * Up) + Y * (0.75 - 0.25 * Up) + Z * (0.35 + 0.5 * Up), Z * (1.0 - 0.5 * Up) - Y * (0.25 + 0.6 * Up)) : Frame->Hands.Turn(0, X * 0.6 + Y * 0.75 - Z * 0.1, Y * 0.75 - X * 0.6);
		Edit.ReachArm(0, Frame->Hands.Wrist(0, At, Turn), Elbow - R * 0.5f, LeftWeight);
		Edit.TurnHand(0, Turn, LeftWeight);
	}
}

void FBCBodyNode::HoldTargets(FBCPoseEdit& Edit)
{
	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;
	const FVector Elbow = -UpAxis - F * 0.25f;
	if (ReachDrop > 0.3f)
	{
		// Feet() puts the knees right afterwards.
		Edit.Move(BCBone::Hips, UpAxis * -ReachDrop - F * (ReachDrop * 0.28f));
	}
	if (ReachBend > 0.3f)
	{
		// The back goes along, the eyes stay on the hands.
		Edit.Turn(BCBone::Spine, Around(R, ReachBend * 0.55f));
		Edit.Turn(BCBone::Chest, Around(R, ReachBend * 0.45f));
		Edit.Turn(BCBone::Neck, Around(R, ReachBend * -0.45f));
	}
	// The rim leans away from the driver. A hand turns with the place it holds, though a wrist does not follow all the way.
	const FVector RimUp = F * 0.53 + UpAxis * 0.85;
	const FVector RimAxis = FVector::CrossProduct(R, RimUp).GetSafeNormal();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const float Out = Side == 0 ? -1.f : 1.f;
		float Weight = TargetWeight[Side] * (Side == 1 ? 1.f - FMath::Clamp(AimWeight * 2.f, 0.f, 1.f) : 1.f);
		if (Weight <= 0.001f)
		{
			continue;
		}
		FVector At = TargetAt[Side];
		FQuat Turn;
		float OutElbow = 0.45f;
		if (bWheelTarget)
		{
			const FQuat Turned = Around(RimAxis, FMath::Clamp(RimNow[Side] * 0.72f, -70.f, 70.f));
			Turn = Frame->Hands.Turn(Side, Turned.RotateVector(F * 0.75 - R * (0.35 * Out) + UpAxis * 0.5), Turned.RotateVector(F * 0.45 - R * (0.75 * Out) - UpAxis * 0.35));
		}
		else if (Frame->Mode == EBCPoseMode::Seat)
		{
			// Handlebars and reins: over them from above
			Turn = Frame->Hands.Turn(Side, F * 0.9 - R * (0.15 * Out) - UpAxis * 0.1, -UpAxis);
		}
		else if (PalmNow == 1)
		{
			Turn = Frame->Hands.Turn(Side, F * 0.9 - R * (0.2 * Out) - UpAxis * 0.25, -UpAxis - F * 0.2);
		}
		else if (PalmNow == 2)
		{
			Turn = Frame->Hands.Turn(Side, F - R * (0.15 * Out), UpAxis - R * (0.35 * Out));
		}
		else
		{
			// A handle or something carried: palms towards each other and up
			Turn = Frame->Hands.Turn(Side, F - UpAxis * 0.2, R * (-0.8 * Out) + UpAxis * 0.4);
		}
		if (bWheelTarget && Side == 1 && HornNow > 0.001f)
		{
			// The ball of the hand on the button in the middle
			At = FMath::Lerp(At, Frame->HornAt, HornNow);
			Turn = FQuat::Slerp(Turn, Frame->Hands.Turn(1, UpAxis * 0.8 + F * 0.35 - R * 0.35, F * 0.8 - UpAxis * 0.5), HornNow);
		}
		if (bWheelTarget && Side == 0 && SillNow > 0.001f)
		{
			// Forearm along the sill, the hand hangs over its end
			const float Share = FMath::SmoothStep(0.f, 1.f, SillNow);
			At = FMath::Lerp(At, Frame->SillAt, Share);
			Turn = FQuat::Slerp(Turn, Frame->Hands.Turn(0, F * 0.95 - UpAxis * 0.25, -UpAxis - R * 0.15), Share);
			OutElbow = FMath::Lerp(0.45f, 1.9f, Share);
		}
		if (Side == 1 && Frame->GearWeight > 0.001f)
		{
			// Across to the lever, palm on the knob, and back
			const float Share = FMath::SmoothStep(0.f, 1.f, Frame->GearWeight);
			At = FMath::Lerp(At, Frame->GearKnob, Share) + UpAxis * (FMath::Sin(Share * UE_PI) * 3.f);
			Turn = FQuat::Slerp(Turn, Frame->Hands.Turn(1, F * 0.9 - UpAxis * 0.35, -UpAxis - F * 0.3), Share);
		}
		Edit.ReachArm(Side, Frame->Hands.Wrist(Side, At, Turn), Elbow + R * (OutElbow * Out), Weight);
		Edit.TurnHand(Side, Turn, Weight);
	}
}

void FBCBodyNode::Hands(FBCPoseEdit& Edit)
{
	HoldGun(Edit);
	HoldTargets(Edit);

	const FVector F = Frame->Forward;
	const FVector R = Frame->Right;
	const bool bCarry = Frame->Stance == EBCHoldStance::Carry && Frame->Mode != EBCPoseMode::Seat && Bones->Has(BCBone::Chest);
	const float CarryWeight = bCarry ? 1.f - ClipWeight : 0.f;
	if (CarryWeight > 0.001f)
	{
		const FVector Middle = Edit.At(BCBone::Spine) + F * 38.0 + UpAxis * 10.0;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float Out = Side == 0 ? -1.f : 1.f;
			const float Weight = CarryWeight * (1.f - TargetWeight[Side]);
			const FQuat Turn = Frame->Hands.Turn(Side, F * 0.9 - R * (0.4 * Out), UpAxis * 0.8 - R * (0.5 * Out));
			Edit.ReachArm(Side, Middle + R * (20.0 * Out) - F * 8.0, -UpAxis - F * 0.25f + R * (0.5f * Out), Weight);
			Edit.TurnHand(Side, Turn, Weight);
		}
	}

	if (!Frame->bNear)
	{
		return;
	}
	// Fingers. Without anything to hold they stay as the clip or the computed pose has them.
	if (Frame->Grip && FistWeight > 0.001f)
	{
		FBCFingers Fist = Frame->Grip->Fingers;
		if (HoldWeight > 0.5f)
		{
			// Off the trigger until it is time.
			Fist.Bend[1] = FMath::Lerp(8.f, Fist.Bend[1] + 10.f * Frame->Recoil, AimWeight);
		}
		Edit.Curl(1, Fist, FistWeight);
	}
	const float Support = (Frame->Stance == EBCHoldStance::LongGun ? HoldWeight : AimWeight) * (1.f - ClipWeight);
	Edit.Curl(0, ForeFingers, FMath::Max(Support, CarryWeight) * (1.f - TargetWeight[0]));
	Edit.Curl(1, ForeFingers, CarryWeight);
	const FBCFingers& Closed = PalmNow == 2 ? OpenFingers : RimFingers;
	Edit.Curl(0, Closed, TargetWeight[0]);
	Edit.Curl(1, Closed, TargetWeight[1] * (1.f - FMath::Max(AimWeight, FistWeight * 0.5f)));
}

void FBCBodyNode::Rest(int32 Side, FVector (&FootAt)[2], FQuat (&FootTurn)[2], const FTransform& ComponentToWorld)
{
	const int32 Other = 1 - Side;
	const FVector Clip = FootAt[Side];
	bPlanted[Side] = true;
	if (StopWeight < 0.01f && (FootLift[Side] > 0.05f || StepSide == Side || FVector::DistSquared2D(PlantedAt[Side], ComponentToWorld.TransformPosition(Clip)) > FMath::Square(90.0)))
	{
		// Turning on the spot takes steps of its own.
		PlantShift[Side] = PlantShift[Side] * FMath::Exp(-16.f * Frame->DeltaTime);
		FootAt[Side] += PlantShift[Side];
		PlantedAt[Side] = ComponentToWorld.TransformPosition(FootAt[Side]);
		RestStep[Side] = -1.f;
		return;
	}

	// Where the foot belongs in the end: under the place where the body will stand. That place is known as soon as the brakes are on.
	const FVector Way = (Frame->Forward * Frame->LocalVelocity.X + Frame->Right * Frame->LocalVelocity.Y).GetSafeNormal(1.0, FVector::ZeroVector);
	const double Left = Frame->bStops ? Frame->StopDistance : 0.0;
	FVector Place = SinceStop < 0.3f ? StandAt[Side] : FMath::Lerp(Clip, StandAt[Side], static_cast<double>(StopWeight));
	const float Remaining = FMath::Max(0.f, 1.f - FMath::Max(0.f, RestStep[Side])) * RestSeconds[Side];
	const double Soon = FMath::Min(Left, static_cast<double>(Frame->Speed * Remaining));
	// No further ahead than a leg reaches when the foot comes down.
	Place += Way * FMath::Min(Left, Soon + 40.0);
	const FVector Goal = ComponentToWorld.TransformPosition(FVector(Place.X, Place.Y, Clip.Z));

	const FVector Now = ComponentToWorld.InverseTransformPosition(PlantedAt[Side]);
	const double Behind = FVector::DotProduct(StandAt[Side] - Now, Way);
	const double Off = FVector::Dist2D(PlantedAt[Side], Goal);
	if (RestStep[Side] < 0.f && StepSide < 0 && Off > 5.0 && (Frame->bStops ? Behind > 36.0 || (RestStep[Other] < 0.f && Behind > 14.0) : RestStep[Other] < 0.f))
	{
		RestStep[Side] = 0.f;
		RestSeconds[Side] = FMath::GetMappedRangeValueClamped(FVector2f(120.f, 420.f), FVector2f(0.28f, 0.2f), Frame->Speed);
		if (RestStep[Other] >= 0.f)
		{
			// One after the other: two feet that come down together are a hop.
			RestSeconds[Side] = FMath::Max(RestSeconds[Side], (1.f - RestStep[Other]) * RestSeconds[Other] + 0.1f);
		}
		RestFrom[Side] = FVector(PlantedAt[Side].X, PlantedAt[Side].Y, 0.0);
		RestTurn[Side] = ComponentToWorld.GetRotation() * FootTurn[Side];
		if (bRolled[Side])
		{
			// Off the toes, heel first.
			const FVector Heel = ComponentToWorld.TransformPosition(Rolled[Side].GetLocation());
			RestFrom[Side] = FVector(Heel.X, Heel.Y, FMath::Max(0.0, Rolled[Side].GetLocation().Z - AnkleHeight));
			RestTurn[Side] = ComponentToWorld.GetRotation() * Rolled[Side].GetRotation();
		}
	}
	double Lift = 0.0;
	double Share = 1.0;
	if (RestStep[Side] >= 0.f)
	{
		RestStep[Side] += Frame->DeltaTime / RestSeconds[Side];
		// Over its place before it comes down: a foot that still travels when it touches the ground slides.
		const double Part = FMath::Min(1.f, RestStep[Side]);
		Share = FMath::SmoothStep(0.0, 1.0, FMath::Clamp((Part - (RestFrom[Side].Z > 12.0 ? 0.0 : 0.14)) / 0.7, 0.0, 1.0));
		const FVector From(RestFrom[Side].X, RestFrom[Side].Y, Goal.Z);
		PlantedAt[Side] = FMath::Lerp(From, Goal, Share);
		// RestFrom.Z: how high it already was when the stop caught it in the air.
		Lift = FMath::Sin(Part * UE_DOUBLE_PI) * FMath::Clamp(FVector::Dist2D(From, Goal) * 0.16, 2.5, 12.0) + RestFrom[Side].Z * FMath::Square(1.0 - Part);
		if (RestStep[Side] >= 1.f)
		{
			RestStep[Side] = -1.f;
			Lift = 0.0;
		}
	}
	FVector Shift = ComponentToWorld.InverseTransformPosition(PlantedAt[Side]) - Clip;
	Shift.Z = 0.0;
	PlantShift[Side] = Shift;
	FootAt[Side] = Clip + Shift + UpAxis * (Lift * (1.0 - StopWeight));
	if (StopWeight > 0.01f)
	{
		// The clip still runs: its feet leave the ground when ours stand.
		FQuat Turn = FQuat::Slerp(ComponentToWorld.GetRotation().Inverse() * RestTurn[Side], StandTurn[Side], Share);
		FVector At = FootAt[Side];
		At.Z = AnkleHeight + Lift;
		bRolled[Side] = RestStep[Side] < 0.f;
		if (bRolled[Side] && Behind > 10.0)
		{
			// The body has gone over it: up on the toes, which stay where they are.
			const FQuat Heel = Around(FVector::CrossProduct(UpAxis, Way), static_cast<float>(FMath::Min(46.0, (Behind - 10.0) * 1.5) * FMath::Max(0.0, FVector::DotProduct(Way, Frame->Forward))));
			const FVector Toes = Turn.RotateVector(Bones->ToeRest[Side]);
			At += Toes - Heel.RotateVector(Toes);
			Turn = Heel * Turn;
		}
		Rolled[Side] = FTransform(Turn, At);
		FootAt[Side].X = At.X;
		FootAt[Side].Y = At.Y;
		FootAt[Side].Z = FMath::Lerp(FootAt[Side].Z, At.Z, static_cast<double>(StopWeight));
		FootTurn[Side] = FQuat::Slerp(FootTurn[Side], Turn, StopWeight).GetNormalized();
	}
}

void FBCBodyNode::Feet(FBCPoseEdit& Edit, FVector (&FootAt)[2], FQuat (&FootTurn)[2], const FTransform& ComponentToWorld)
{
	using namespace BCBone;
	const int32 Legs[2][3] = { { UpperLegL, LowerLegL, FootL }, { UpperLegR, LowerLegR, FootR } };

	// In a stop the feet hold before the body has come to rest: it swings over them, and the last step puts them together. New input lets them go at once.
	const float Slowing = (LastSpeed - Frame->Speed) / FMath::Max(Frame->DeltaTime, 0.001f);
	LastSpeed = Frame->Speed;
	const bool bCan = Frame->Mode == EBCPoseMode::Ground && Frame->bNear && FootWeight > 0.5f;
	const bool bHold = bCan && (!Frame->bMoving || Frame->bStops || (Frame->Speed < 190.f && (Slowing > 200.f || (bStopping && Slowing > -50.f))));
	if (!bStandKnown)
	{
		// Until they have been seen standing: a hand's breadth on either side.
		for (int32 Side = 0; Side < 2; ++Side)
		{
			StandAt[Side] = Frame->Right * (Side == 0 ? -10.0 : 10.0) + UpAxis * AnkleHeight;
			StandTurn[Side] = Bones->FootRest[Side];
		}
	}
	if (bHold && !bStopping)
	{
		// A foot that is in the air goes on to where it belongs.
		const int32 High = FootAt[0].Z > FootAt[1].Z ? 0 : 1;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			PlantedAt[Side] = ComponentToWorld.TransformPosition(FootAt[Side] + PlantShift[Side]);
			RestFrom[Side] = FVector(PlantedAt[Side].X, PlantedAt[Side].Y, FMath::Max(0.0, FootAt[Side].Z - AnkleHeight));
			RestTurn[Side] = ComponentToWorld.GetRotation() * FootTurn[Side];
			// The foot in front catches the weight, the one behind comes down beside it a tenth of a second later.
			const bool bFront = FVector::DotProduct(FootAt[Side] - FootAt[1 - Side], Frame->Forward * Frame->LocalVelocity.X + Frame->Right * Frame->LocalVelocity.Y) > 0.0;
			RestSeconds[Side] = (Frame->Speed > 300.f ? 0.17f : 0.24f) + (bFront ? 0.f : 0.11f);
			RestStep[Side] = FootAt[Side].Z - AnkleHeight > 4.0 && (Side == High || Frame->Speed > 200.f) ? 0.f : -1.f;
		}
	}
	bStopping = bHold;
	bRolled[0] = bRolled[0] && StopWeight > 0.01f;
	bRolled[1] = bRolled[1] && StopWeight > 0.01f;
	SinceStop = Frame->bStops && bHold ? 0.f : bHold ? SinceStop + Frame->DeltaTime : 10.f;
	// Until the clip under it stands as well.
	StopWeight = Ease(StopWeight, SinceStop < 0.3f ? 1.f : 0.f, Frame->DeltaTime, SinceStop < 0.3f ? 40.f : 14.f);
	Stood = !Frame->bMoving && bCan && FMath::Abs(FootYaw[0]) + FMath::Abs(FootYaw[1]) + FootLift[0] + FootLift[1] < 0.1f ? Stood + Frame->DeltaTime : 0.f;
	if (Stood > 0.6f && StopWeight < 0.01f && RestStep[0] < 0.f && RestStep[1] < 0.f)
	{
		bStandKnown = true;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			StandAt[Side] = FootAt[Side];
			StandTurn[Side] = FootTurn[Side];
		}
	}

	// Steps, and feet that stay where they were put down
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Low is not enough: in short steps a foot that swings ahead hardly leaves the ground.
		const FVector InWorld = ComponentToWorld.TransformPosition(FootAt[Side]);
		const bool bSwings = FVector::DistSquared2D(InWorld, ClipFootAt[Side]) > FMath::Square((Frame->Speed * 0.45 + 15.0) * Frame->DeltaTime);
		ClipFootAt[Side] = InWorld;
		const float Height = static_cast<float>(FootAt[Side].Z) - AnkleHeight;
		if (Height > 5.5f)
		{
			bLifted[Side] = true;
		}
		else if (Height < 3.2f && bLifted[Side])
		{
			bLifted[Side] = false;
			++Steps[Side];
		}

		if (bHold)
		{
			Rest(Side, FootAt, FootTurn, ComponentToWorld);
			continue;
		}
		RestStep[Side] = -1.f;
		const bool bPlant = Height < 3.f && !bSwings && Frame->bNear && FootWeight > 0.5f;
		if (bPlant && !bPlanted[Side])
		{
			PlantedAt[Side] = ComponentToWorld.TransformPosition(FootAt[Side] + PlantShift[Side]);
		}
		bPlanted[Side] = bPlant;
		FVector Drift = FVector::ZeroVector;
		if (bPlant)
		{
			Drift = ComponentToWorld.InverseTransformPosition(PlantedAt[Side]) - FootAt[Side];
			Drift.Z = 0.0;
			if (Drift.SizeSquared() > FMath::Square(15.0))
			{
				// Too far from where the leg wants to be: let it go and put it down anew.
				Drift = FVector::ZeroVector;
				bPlanted[Side] = false;
			}
		}
		const double Far = PlantShift[Side].Size2D();
		if (Far > 15.0 && !bPlanted[Side])
		{
			// Off again out of a stop: a quick step to where the walk wants the foot.
			PlantShift[Side] *= FMath::Exp(-12.f * Frame->DeltaTime);
			FootAt[Side] += PlantShift[Side] + UpAxis * FMath::Min(9.0, Far * 0.25);
			continue;
		}
		// Never a jump: a foot that is let go glides back at walking pace.
		PlantShift[Side] += (Drift - PlantShift[Side]).GetClampedToMaxSize(170.0 * Frame->DeltaTime);
		FootAt[Side] += PlantShift[Side];
	}

	// Slopes and stairs: the lower foot decides how far the hips go down.
	const float Lowest = FMath::Clamp(FMath::Min(Frame->FootOffset[0], Frame->FootOffset[1]), -38.f, 0.f);
	const float Dip = Frame->LandDip * 26.f;
	HipDrop = FMath::Clamp(HipDrop - (Frame->StepSum - StepSeen), -40.f, 14.f);
	StepSeen = Frame->StepSum;
	HipDrop = Ease(HipDrop, Lowest * FootWeight, Frame->DeltaTime, 12.f);
	// The leg that was hit gives way.
	const float Gives = Frame->PainPart == 3 ? FMath::SmoothStep(0.f, 1.f, Frame->Pain) : 0.f;
	Edit.Move(Hips, UpAxis * (HipDrop - Dip - 9.f * Gives) + Frame->Right * (Frame->PainSide * 3.f * Gives));
	if (StopWeight > 0.01f)
	{
		// Knees give when the weight is caught, and a leg that would have to stretch takes the hips down with it.
		float Sink = 5.f * FMath::Clamp(Frame->Speed / 400.f, 0.f, 1.f);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (Bones->Has(Legs[Side][0]) && Bones->Has(Legs[Side][1]) && Bones->Has(Legs[Side][2]))
			{
				const FVector Joint = Edit.At(Legs[Side][0]);
				const FVector Bent = Edit.At(Legs[Side][1]);
				const double Long = (FVector::Dist(Joint, Bent) + FVector::Dist(Bent, Edit.At(Legs[Side][2]))) * 0.995;
				// A foot in the air may fall short; only when it comes down it has to be there.
				const float Bears = RestStep[Side] < 0.f ? 1.f : FMath::SmoothStep(0.35f, 1.f, RestStep[Side]);
				Sink = FMath::Max(Sink, Bears * static_cast<float>(Joint.Z - FootAt[Side].Z - FMath::Sqrt(FMath::Max(100.0, Long * Long - FVector::DistSquared2D(Joint, FootAt[Side])))));
			}
		}
		StopSink = Ease(StopSink, FMath::Min(Sink, 15.f), Frame->DeltaTime, 24.f);
		Edit.Move(Hips, UpAxis * (StopSink * -StopWeight));
	}
	else
	{
		StopSink = 0.f;
	}

	const FVector Knee = Around(UpAxis, (FootYaw[0] + FootYaw[1]) * 0.5f).RotateVector(Frame->Forward);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (!Bones->Has(Legs[Side][2]))
		{
			continue;
		}
		const FQuat Flat = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(UpAxis, Frame->FootNormal[Side].GetSafeNormal(UE_SMALL_NUMBER, UpAxis)), FootWeight * FMath::Clamp(1.f - (static_cast<float>(FootAt[Side].Z) - AnkleHeight) / 14.f, 0.f, 1.f));
		Edit.Reach(Legs[Side][0], Legs[Side][1], Legs[Side][2], FootAt[Side] + UpAxis * (Frame->FootOffset[Side] * FootWeight), Knee, 1.f);
		// As it was before the hips above it moved
		Edit.SetRotation(Legs[Side][2], Flat * FootTurn[Side]);
	}
}

void FBCBodyNode::GetUp(FCompactPose& Pose)
{
	if (Frame->GetUpWeight <= 0.001f || !GetUpPose.bIsValid || GetUpPose.LocalTransforms.Num() != GetUpPose.BoneNames.Num())
	{
		return;
	}
	const float Weight = FMath::SmoothStep(0.f, 1.f, Frame->GetUpWeight);
	const FBoneContainer& Container = Pose.GetBoneContainer();
	for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
	{
		// The snapshot is in the order of the mesh.
		const int32 MeshBone = Container.MakeMeshPoseIndex(Bone).GetInt();
		if (GetUpPose.LocalTransforms.IsValidIndex(MeshBone))
		{
			Pose[Bone].BlendWith(GetUpPose.LocalTransforms[MeshBone], Weight);
		}
	}
}

void FBCBodyNode::Evaluate_AnyThread(FPoseContext& Output)
{
	Source.Evaluate(Output);
	if (!Bones->Has(BCBone::Hips) || !Bones->Has(BCBone::FootL) || !Bones->Has(BCBone::FootR))
	{
		return;
	}
	OwnLengths(Output.Pose);
	if (!Frame->bMid && AimWeight <= 0.001f)
	{
		GetUp(Output.Pose);
		return;
	}
	FBCPoseEdit Edit(Output.Pose, *Bones);
	const FTransform FootNow[2] = { Edit.Get(BCBone::FootL), Edit.Get(BCBone::FootR) };
	FVector FootAt[2] = { FootNow[0].GetLocation(), FootNow[1].GetLocation() };
	FQuat FootTurn[2] = { FootNow[0].GetRotation(), FootNow[1].GetRotation() };

	if (Frame->Mode == EBCPoseMode::Ground)
	{
		Turning(Edit, FootAt, FootTurn);
		Pivot(Edit, FootAt, FootTurn);
	}
	Character(Edit, FootAt);
	if (Frame->Mode == EBCPoseMode::Seat)
	{
		Riding(Edit);
	}
	if (BendWeight > 0.001f && Frame->Mode == EBCPoseMode::Ground)
	{
		// Low enough to reach a collar, back rounded, head up to see where they go
		Edit.Move(BCBone::Hips, Frame->Forward * (-20.0 * BendWeight) - UpAxis * (27.0 * BendWeight));
		Edit.Turn(BCBone::Hips, Around(Frame->Right, 26.f * BendWeight));
		Edit.Turn(BCBone::Spine, Around(Frame->Right, 20.f * BendWeight));
		Edit.Turn(BCBone::Chest, Around(Frame->Right, 18.f * BendWeight) * Around(Frame->Forward, 12.f * BendWeight));
		Edit.Turn(BCBone::Neck, Around(Frame->Right, -38.f * BendWeight));
	}
	if (Frame->bNear || AimWeight > 0.001f)
	{
		if (Frame->Mode != EBCPoseMode::Down)
		{
			Upper(Edit);
		}
		Hands(Edit);
		if (Frame->Mode == EBCPoseMode::Down)
		{
			Lying(Edit);
		}
	}
	if (Frame->Mode == EBCPoseMode::Ground || Frame->Mode == EBCPoseMode::Cover)
	{
		Feet(Edit, FootAt, FootTurn, Output.AnimInstanceProxy->GetComponentTransform());
	}
	GetUp(Output.Pose);
}

// ---------------------------------------------------------------- the graph

FBCAnimProxy::FBCAnimProxy(UAnimInstance* Instance)
	: FAnimInstanceProxy(Instance)
{
	Link(nullptr);
}

FBCAnimProxy::~FBCAnimProxy()
{
}

void FBCAnimProxy::Link(const UBCAnimSet* Set)
{
	if (Set && Set->StandingDatabase && !Matcher)
	{
		Matcher = IBCMotionMatcher::Make();
	}
	const bool bMatching = Set && Set->StandingDatabase && Matcher;

	Locomotion.Frame = &Frame;
	Locomotion.Bones = &Bones;
	Locomotion.Matcher = bMatching ? Matcher.Get() : nullptr;
	if (bMatching)
	{
		Locomotion.Matching.SetLinkNode(Matcher->GetMatching());
	}

	FullBodySlot.SlotName = TEXT("DefaultSlot");
	FullBodySlot.bAlwaysUpdateSourcePose = true;
	FAnimNode_Base* Movement = &Locomotion;
	FullBodySlot.Source.SetLinkNode(bMatching ? Matcher->LinkHistory(Movement) : Movement);

	UpperBodySlot.SlotName = TEXT("UpperBody");
	UpperBodySlot.bAlwaysUpdateSourcePose = true;
	UpperBodySlot.Source.SetLinkNode(&Holder);

	UpperBody.Holder = &Holder;
	UpperBody.Bones = &Bones;
	UpperBody.Base.SetLinkNode(&FullBodySlot);
	UpperBody.Upper.SetLinkNode(&UpperBodySlot);

	Body.Frame = &Frame;
	Body.Bones = &Bones;
	Body.Source.SetLinkNode(&UpperBody);
}

void FBCAnimProxy::Initialize(UAnimInstance* InAnimInstance)
{
	const UBCAnimInstance* Instance = Cast<UBCAnimInstance>(InAnimInstance);
	Link(Instance ? Instance->FindAnimSet() : nullptr);
	FAnimInstanceProxy::Initialize(InAnimInstance);
}

void FBCAnimProxy::GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes)
{
	OutNodes.Add(&Body);
	OutNodes.Add(&UpperBody);
	OutNodes.Add(&Holder);
	OutNodes.Add(&UpperBodySlot);
	OutNodes.Add(&FullBodySlot);
	OutNodes.Add(&Locomotion);
	if (Locomotion.Matcher)
	{
		OutNodes.Add(Locomotion.Matcher->GetMatching());
	}
}

void FBCAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	if (UBCAnimInstance* Instance = Cast<UBCAnimInstance>(InAnimInstance))
	{
		Frame = Instance->GetFrame();
		Frame.DeltaTime = DeltaSeconds;
		if (Instance->TakeRagdollPose(Body.GetUpPose))
		{
			Frame.GetUpWeight = 1.f;
		}
	}
}
