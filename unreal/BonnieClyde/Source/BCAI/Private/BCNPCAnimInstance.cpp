#include "BCNPCAnimInstance.h"
#include "BCCarClips.h"

#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace
{
	/** Clips are made for a man whose hips are 94.1 cm high (`hips` in SourceArt/characters/anim/clips.json). */
	constexpr double ClipHips = 94.1;
	/** Where in a step the left foot stands under the hips. */
	constexpr float PassingLeft = 0.31f;

	const TCHAR* const NPCBoneNames[] = { TEXT("hips"), TEXT("spine"), TEXT("chest"), TEXT("neck"), TEXT("head"), TEXT("eye_l"), TEXT("eye_r"), TEXT("shoulder_l"), TEXT("shoulder_r"),
		TEXT("upper_leg_l"), TEXT("upper_leg_r"), TEXT("lower_leg_l"), TEXT("lower_leg_r"), TEXT("foot_l"), TEXT("foot_r"),
		TEXT("upper_arm_l"), TEXT("upper_arm_r"), TEXT("lower_arm_l"), TEXT("lower_arm_r"), TEXT("hand_l"), TEXT("hand_r"), TEXT("finger2_l"), TEXT("finger2_r") };

	/** In the space of the body: models arrive with their front along +Y. */
	const FVector NPCFront(0.0, 1.0, 0.0);
	const FVector NPCRight(-1.0, 0.0, 0.0);
	const FVector NPCUp(0.0, 0.0, 1.0);

	FQuat TurnAbout(const FVector& Axis, float Degrees)
	{
		return FQuat(Axis, FMath::DegreesToRadians(static_cast<double>(Degrees)));
	}

	/** Bones in the space of the body, read and changed one at a time: a dozen of them are cheaper than turning over the whole pose. */
	struct FBCNPCBend
	{
		FCompactPose& Pose;
		const int32* Bone;

		bool Has(int32 Which) const { return Bone[Which] != INDEX_NONE; }

		FTransform Get(FCompactPoseBoneIndex Index) const
		{
			FTransform Result = Pose[Index];
			for (FCompactPoseBoneIndex Up = Pose.GetParentBoneIndex(Index); Up.GetInt() != INDEX_NONE; Up = Pose.GetParentBoneIndex(Up))
			{
				Result = Result * Pose[Up];
			}
			return Result;
		}
		FTransform Get(int32 Which) const { return Get(FCompactPoseBoneIndex(Bone[Which])); }

		/** Turns a bone in the space of the body, with everything that hangs on it. */
		void Turn(int32 Which, const FQuat& Rotation)
		{
			if (!Has(Which))
			{
				return;
			}
			const FCompactPoseBoneIndex Index(Bone[Which]);
			const FCompactPoseBoneIndex Up = Pose.GetParentBoneIndex(Index);
			const FQuat Parent = Up.GetInt() != INDEX_NONE ? Get(Up).GetRotation() : FQuat::Identity;
			Pose[Index].SetRotation((Parent.Inverse() * Rotation * Parent * Pose[Index].GetRotation()).GetNormalized());
		}

		void Move(int32 Which, const FVector& Offset)
		{
			const FCompactPoseBoneIndex Index(Bone[Which]);
			const FCompactPoseBoneIndex Up = Pose.GetParentBoneIndex(Index);
			const FQuat Parent = Up.GetInt() != INDEX_NONE ? Get(Up).GetRotation() : FQuat::Identity;
			Pose[Index].SetTranslation(Pose[Index].GetTranslation() + Parent.Inverse().RotateVector(Offset));
		}

		/** Thigh and shin put the ankle there; the foot keeps its turn. */
		void Leg(int32 Side, const FVector& Ankle, const FQuat& FootTurn)
		{
			const int32 Thigh = BCNPCBone::ThighL + Side;
			const int32 Shin = BCNPCBone::ShinL + Side;
			const int32 Foot = BCNPCBone::FootL + Side;
			const FVector A = Get(Thigh).GetLocation();
			const FVector B = Get(Shin).GetLocation();
			const FVector C = Get(Foot).GetLocation();
			const double Upper = FMath::Max(1.0, FVector::Dist(A, B));
			const double Lower = FMath::Max(1.0, FVector::Dist(B, C));
			const FVector Way = Ankle - A;
			const double Reach = FMath::Clamp(Way.Size(), FMath::Abs(Upper - Lower) + 1.0, (Upper + Lower) * 0.999);
			const FVector Along = Way.GetSafeNormal();
			// The knee stays on the side where it is.
			FVector Knee = (B - A) - Along * FVector::DotProduct(B - A, Along);
			Knee = Knee.SizeSquared() > 0.5 ? Knee.GetSafeNormal() : (NPCFront - Along * FVector::DotProduct(NPCFront, Along)).GetSafeNormal();
			const double Cos = FMath::Clamp((Upper * Upper + Reach * Reach - Lower * Lower) / (2.0 * Upper * Reach), -1.0, 1.0);
			const FVector Joint = A + Along * (Upper * Cos) + Knee * (Upper * FMath::Sqrt(FMath::Max(0.0, 1.0 - Cos * Cos)));
			Turn(Thigh, FQuat::FindBetweenVectors(B - A, Joint - A));
			const FVector Now = Get(Shin).GetLocation();
			Turn(Shin, FQuat::FindBetweenVectors(Get(Foot).GetLocation() - Now, A + Along * Reach - Now));
			const FCompactPoseBoneIndex Index(Bone[Foot]);
			Pose[Index].SetRotation((Get(Pose.GetParentBoneIndex(Index)).GetRotation().Inverse() * FootTurn).GetNormalized());
		}

		/** The fingers to a point on the door of a car. Hand and elbow stay as the clip has them, and an arm that is too short stays with the clip. */
		void Lead(int32 Side, const FVector& At, float Weight)
		{
			const int32 High = BCNPCBone::UpperArmL + Side;
			const int32 Low = BCNPCBone::LowerArmL + Side;
			const int32 Hand = BCNPCBone::HandL + Side;
			const int32 Knuckle = BCNPCBone::KnuckleL + Side;
			if (!Has(High) || !Has(Low) || !Has(Hand))
			{
				return;
			}
			const FVector A = Get(High).GetLocation();
			const FVector B = Get(Low).GetLocation();
			const FTransform Palm = Get(Hand);
			const FVector C = Palm.GetLocation();
			const double Upper = FMath::Max(1.0, FVector::Dist(A, B));
			const double Lower = FMath::Max(1.0, FVector::Dist(B, C));
			const FVector Wrist = At - (Has(Knuckle) ? Get(Knuckle).GetLocation() - C : FVector::ZeroVector);
			const double Share = Weight * BCCarClips::InReach(FVector::Dist(A, Wrist) / (Upper + Lower));
			if (Share <= 0.001)
			{
				return;
			}
			const FVector Way = FMath::Lerp(C, Wrist, Share) - A;
			const double Reach = FMath::Clamp(Way.Size(), FMath::Abs(Upper - Lower) + 1.0, (Upper + Lower) * 0.998);
			const FVector Along = Way.GetSafeNormal();
			FVector Elbow = (B - A) - Along * FVector::DotProduct(B - A, Along);
			Elbow = Elbow.SizeSquared() > 0.5 ? Elbow.GetSafeNormal() : (-NPCUp + Along * FVector::DotProduct(NPCUp, Along)).GetSafeNormal();
			const double Cos = FMath::Clamp((Upper * Upper + Reach * Reach - Lower * Lower) / (2.0 * Upper * Reach), -1.0, 1.0);
			const FVector Joint = A + Along * (Upper * Cos) + Elbow * (Upper * FMath::Sqrt(FMath::Max(0.0, 1.0 - Cos * Cos)));
			Turn(High, FQuat::FindBetweenVectors(B - A, Joint - A));
			const FVector Now = Get(Low).GetLocation();
			Turn(Low, FQuat::FindBetweenVectors(Get(Hand).GetLocation() - Now, A + Along * Reach - Now));
			const FCompactPoseBoneIndex Index(Bone[Hand]);
			Pose[Index].SetRotation((Get(Pose.GetParentBoneIndex(Index)).GetRotation().Inverse() * Palm.GetRotation()).GetNormalized());
		}

		/** Upper and lower arm bring the wrist there, the elbow down and out. */
		void Arm(int32 Side, const FVector& Wrist)
		{
			const int32 High = BCNPCBone::UpperArmL + Side;
			const int32 Low = BCNPCBone::LowerArmL + Side;
			const int32 Hand = BCNPCBone::HandL + Side;
			const FVector A = Get(High).GetLocation();
			const FVector B = Get(Low).GetLocation();
			const double Upper = FMath::Max(1.0, FVector::Dist(A, B));
			const double Lower = FMath::Max(1.0, FVector::Dist(B, Get(Hand).GetLocation()));
			const FVector Way = Wrist - A;
			const double Reach = FMath::Clamp(Way.Size(), FMath::Abs(Upper - Lower) + 1.0, (Upper + Lower) * 0.995);
			const FVector Along = Way.GetSafeNormal();
			const FVector Out = NPCRight * (Side == 0 ? -0.8 : 0.8) - NPCUp - NPCFront * 0.35;
			const FVector Elbow = (Out - Along * FVector::DotProduct(Out, Along)).GetSafeNormal();
			const double Cos = FMath::Clamp((Upper * Upper + Reach * Reach - Lower * Lower) / (2.0 * Upper * Reach), -1.0, 1.0);
			const FVector Joint = A + Along * (Upper * Cos) + Elbow * (Upper * FMath::Sqrt(FMath::Max(0.0, 1.0 - Cos * Cos)));
			Turn(High, FQuat::FindBetweenVectors(B - A, Joint - A));
			const FVector Now = Get(Low).GetLocation();
			Turn(Low, FQuat::FindBetweenVectors(Get(Hand).GetLocation() - Now, A + Along * Reach - Now));
		}
	};
}

void FBCNPCAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	Frame = CastChecked<UBCNPCAnimInstance>(InAnimInstance)->Frame;
	Passed += DeltaSeconds;
}

void FBCNPCAnimProxy::FindBones(const FBoneContainer& Bones)
{
	static_assert(UE_ARRAY_COUNT(NPCBoneNames) == BCNPCBone::Count, "One name for each bone");
	bBonesKnown = true;
	Serial = Bones.GetSerialNumber();
	const FReferenceSkeleton& Skeleton = Bones.GetReferenceSkeleton();
	for (int32 Index = 0; Index < BCNPCBone::Count; ++Index)
	{
		const int32 InMesh = Skeleton.FindBoneIndex(FName(NPCBoneNames[Index]));
		Bone[Index] = InMesh == INDEX_NONE ? INDEX_NONE : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(InMesh)).GetInt();
	}
	// Everything from the chest up belongs to the arms.
	const int32 Num = Bones.GetCompactPoseNumBones();
	Above.Init(false, Num);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const int32 Parent = Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Index)).GetInt();
		Above[Index] = Index == Bone[BCNPCBone::Chest] || (Parent != INDEX_NONE && Above[Parent]);
	}
	const USkeleton* Asset = Bones.GetSkeletonAsset();
	const int32 Known = Asset ? Asset->GetReferenceSkeleton().FindBoneIndex(FName(NPCBoneNames[BCNPCBone::Hips])) : INDEX_NONE;
	bHipsScaled = Known != INDEX_NONE && Asset->GetBoneTranslationRetargetingMode(Known) == EBoneTranslationRetargetingMode::AnimationScaled;
}

bool FBCNPCAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Frame.Base && !Frame.Gait)
	{
		Output.ResetToRefPose();
		return true;
	}
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	if (!bBonesKnown || Serial != Bones.GetSerialNumber() || Above.Num() != Output.Pose.GetNumBones())
	{
		FindBones(Bones);
	}

	// Clips that are hardly seen are not worked out.
	const auto Play = [](FPoseContext& Into, const UAnimSequence* Clip, float Time)
	{
		FAnimationPoseData Data(Into);
		Clip->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time), false));
	};
	const auto PlayTwo = [&Play](FPoseContext& Into, const UAnimSequence* Clip, float Time, const UAnimSequence* Old, float OldTime, float Share)
	{
		if (!Old || Share >= 0.99f)
		{
			Play(Into, Clip, Time);
			return;
		}
		FPoseContext New(Into);
		FPoseContext Before(Into);
		Play(New, Clip, Time);
		Play(Before, Old, OldTime);
		FAnimationPoseData NewData(New);
		FAnimationPoseData BeforeData(Before);
		FAnimationPoseData OutData(Into);
		FAnimationRuntime::BlendTwoPosesTogether(NewData, BeforeData, FMath::SmoothStep(0.f, 1.f, Share), OutData);
	};
	const float Gait = Frame.Gait ? (Frame.Base ? Frame.GaitShare : 1.f) : 0.f;
	if (Gait <= 0.01f)
	{
		PlayTwo(Output, Frame.Base, Frame.BaseTime, Frame.Previous, Frame.PreviousTime, Frame.Blend);
	}
	else if (Gait >= 0.99f)
	{
		PlayTwo(Output, Frame.Gait, Frame.GaitTime, Frame.PreviousGait, Frame.PreviousGaitTime, Frame.GaitBlend);
	}
	else
	{
		FPoseContext Still(Output);
		FPoseContext Going(Output);
		PlayTwo(Still, Frame.Base, Frame.BaseTime, Frame.Previous, Frame.PreviousTime, Frame.Blend);
		PlayTwo(Going, Frame.Gait, Frame.GaitTime, Frame.PreviousGait, Frame.PreviousGaitTime, Frame.GaitBlend);
		FAnimationPoseData StillData(Still);
		FAnimationPoseData GoingData(Going);
		FAnimationPoseData OutData(Output);
		FAnimationRuntime::BlendTwoPosesTogether(GoingData, StillData, Gait, OutData);
	}

	if (Frame.Upper && Frame.UpperWeight > 0.01f)
	{
		FPoseContext Arms(Output);
		Play(Arms, Frame.Upper, Frame.UpperTime);
		for (const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
		{
			if (Above[Index.GetInt()])
			{
				FTransform Mixed;
				Mixed.Blend(Output.Pose[Index], Arms.Pose[Index], Frame.UpperWeight);
				Output.Pose[Index] = Mixed;
			}
		}
	}

	// Everybody keeps the length of their own bones. Without it short people float and tall ones sink.
	for (const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
	{
		const FVector Rest = Bones.GetRefPoseTransform(Index).GetTranslation();
		if (Index.GetInt() != Bone[BCNPCBone::Hips])
		{
			Output.Pose[Index].SetTranslation(Rest);
		}
		else if (!bHipsScaled && Rest.Z > 1.0)
		{
			Output.Pose[Index].SetTranslation(Output.Pose[Index].GetTranslation() * (Rest.Z / ClipHips));
		}
	}
	if (Frame.bBend && Bone[BCNPCBone::Hips] != INDEX_NONE)
	{
		// As for the players, FBCLocomotionNode::PlaceHips: beside the door in the size of the person, on the seat where the seat is.
		const FCompactPoseBoneIndex Hips(Bone[BCNPCBone::Hips]);
		const FVector Sized = Output.Pose[Hips].GetTranslation();
		const FVector Raw = Sized * (ClipHips / FMath::Max(1.0, Bones.GetRefPoseTransform(Hips).GetTranslation().Z));
		const double Share = FMath::SmoothStep(0.0, 1.0, FMath::Clamp(Raw.Y / Frame.BendMade.Y, 0.0, 1.0));
		Output.Pose[Hips].SetTranslation(FMath::Lerp(Sized, Raw + Frame.BendSeat - Frame.BendMade, Share));
		if (Frame.DoorWeight > 0.001f)
		{
			FBCNPCBend{ Output.Pose, Bone }.Lead(Frame.DoorHand, Frame.DoorAt, Frame.DoorWeight);
		}
	}
	if (Frame.From.IsValid() && Frame.FromWeight > 0.01f)
	{
		const float Share = FMath::SmoothStep(0.f, 1.f, Frame.FromWeight);
		for (const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
		{
			const int32 InMesh = Bones.MakeMeshPoseIndex(Index).GetInt();
			if (Frame.From->IsValidIndex(InMesh))
			{
				FTransform Mixed;
				Mixed.Blend(Output.Pose[Index], (*Frame.From)[InMesh], Share);
				Output.Pose[Index] = Mixed;
			}
		}
	}
	if (Frame.bShape)
	{
		Shape(Output.Pose);
	}
	else
	{
		bPlanted = false;
	}
	if (Frame.bPlaced && Bone[BCNPCBone::Hips] != INDEX_NONE)
	{
		const FCompactPoseBoneIndex Hips(Bone[BCNPCBone::Hips]);
		Output.Pose[Hips] = Output.Pose[Hips] * Frame.Placed;
		Output.Pose[Hips].NormalizeRotation();
	}
	Passed = 0.f;
	return true;
}

void FBCNPCAnimProxy::Plant(FTransform (&Feet)[2])
{
	constexpr float StepSeconds = 0.3f;
	const FTransform& ToWorld = GetComponentTransform();
	FTransform Goal[2] = { Feet[0] * ToWorld, Feet[1] * ToWorld };
	const bool bJumped = FVector::DistSquared(Goal[0].GetLocation(), Soles[0].At) > FMath::Square(90.0) || FVector::DistSquared(Goal[1].GetLocation(), Soles[1].At) > FMath::Square(90.0);
	if (!Frame.bPlant || (bPlanted && bJumped))
	{
		// They walk off: what the hold had moved the feet by melts away with the first step.
		for (int32 Side = 0; Side < 2; ++Side)
		{
			FBCNPCSole& Sole = Soles[Side];
			Sole.Rest = bPlanted && !bJumped ? Sole.At - Goal[Side].GetLocation() : Sole.Rest * FMath::Exp(-14.f * Passed);
			Sole.Rest.Z = 0.0;
			if (Sole.Rest.SizeSquared() > 0.04)
			{
				Feet[Side].AddToTranslation(ToWorld.InverseTransformVector(Sole.Rest));
			}
		}
		bPlanted = false;
		return;
	}
	if (!bPlanted)
	{
		bPlanted = true;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Soles[Side].At = Goal[Side].GetLocation() + Soles[Side].Rest;
			Soles[Side].Turn = Goal[Side].GetRotation();
			Soles[Side].Step = -1.f;
			Soles[Side].Rest = FVector::ZeroVector;
		}
	}

	// Whoever is further from where the foot belongs goes first, and only one at a time.
	double Off[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FBCNPCSole& Sole = Soles[Side];
		const double Twist = FMath::RadiansToDegrees(Sole.Turn.AngularDistance(Goal[Side].GetRotation()));
		Off[Side] = FVector::Dist2D(Sole.At, Goal[Side].GetLocation()) + FMath::Max(0.0, Twist - 8.0) * 0.45;
	}
	if (Soles[0].Step < 0.f && Soles[1].Step < 0.f && FMath::Max(Off[0], Off[1]) > 7.0)
	{
		FBCNPCSole& Goes = Soles[Off[0] > Off[1] ? 0 : 1];
		Goes.Step = 0.f;
		Goes.From = Goes.At;
		Goes.FromTurn = Goes.Turn;
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FBCNPCSole& Sole = Soles[Side];
		double Lift = 0.0;
		if (Sole.Step >= 0.f)
		{
			// Quicker when there is far to go, as in a fast turn.
			Sole.Step += Passed / StepSeconds * (Off[Side] > 30.0 ? 1.5f : 1.f);
			const double Share = FMath::SmoothStep(0.0, 1.0, static_cast<double>(FMath::Min(1.f, Sole.Step)));
			Sole.At = FMath::Lerp(Sole.From, Goal[Side].GetLocation(), Share);
			Sole.Turn = FQuat::Slerp(Sole.FromTurn, Goal[Side].GetRotation(), Share);
			Lift = FMath::Sin(Share * UE_DOUBLE_PI) * FMath::Clamp(FVector::Dist2D(Sole.From, Goal[Side].GetLocation()) * 0.28, 3.0, 8.0);
			if (Sole.Step >= 1.f)
			{
				Sole.Step = -1.f;
			}
		}
		// The height is the ground's, not the hold's.
		Sole.At.Z = Goal[Side].GetLocation().Z;
		const FTransform Stands(Sole.Turn, Sole.At + FVector(0.0, 0.0, Lift), Feet[Side].GetScale3D());
		Feet[Side].SetLocation(ToWorld.InverseTransformPosition(Stands.GetLocation()));
		Feet[Side].SetRotation((ToWorld.GetRotation().Inverse() * Sole.Turn).GetNormalized());
	}
}

void FBCNPCAnimProxy::Shape(FCompactPose& Pose)
{
	using namespace BCNPCBone;
	FBCNPCBend Bend{ Pose, Bone };
	if (!Bend.Has(Hips) || !Bend.Has(Spine) || !Bend.Has(Chest) || !Bend.Has(Neck) || !Bend.Has(Head))
	{
		return;
	}

	if (Frame.Sinks > 0.1f)
	{
		// Down and ahead, back against the seat; the knees come up.
		const float Share = Frame.Sinks / 9.f;
		Bend.Move(Hips, NPCUp * -Frame.Sinks + NPCFront * (Frame.Sinks * 0.6));
		Bend.Turn(Spine, TurnAbout(NPCRight, -14.f * Share));
		Bend.Turn(Neck, TurnAbout(NPCRight, 13.f * Share));
		for (int32 Side = 0; Side < 2 && Bend.Has(ThighL) && Bend.Has(ThighR) && Bend.Has(ShinL) && Bend.Has(ShinR); ++Side)
		{
			Bend.Turn(ThighL + Side, TurnAbout(NPCRight, -10.f * Share));
			Bend.Turn(ShinL + Side, TurnAbout(NPCRight, 10.f * Share));
		}
	}

	// The legs go where the person goes, the chest looks where they look.
	const FQuat Lean = TurnAbout(NPCFront, -Frame.LeanSide) * TurnAbout(NPCRight, Frame.LeanForward);
	if (FMath::Abs(Frame.Warp) > 0.5f || FMath::Abs(Frame.LeanSide) > 0.2f || FMath::Abs(Frame.LeanForward) > 0.2f)
	{
		// The whole person leans, from the ground up.
		const FVector Middle = Bend.Get(Hips).GetLocation();
		Bend.Move(Hips, Lean.RotateVector(Middle) - Middle);
		Bend.Turn(Hips, Lean * TurnAbout(NPCUp, Frame.Warp));
		Bend.Turn(Spine, TurnAbout(NPCUp, -Frame.Warp * 0.5f));
		Bend.Turn(Chest, TurnAbout(NPCUp, -Frame.Warp * 0.5f));
	}

	const bool bHeld = Frame.bPlant || bPlanted || !Soles[0].Rest.IsNearlyZero(0.2) || !Soles[1].Rest.IsNearlyZero(0.2);
	const bool bLegs = (bHeld || Frame.Drop > 0.1f || FMath::Abs(Frame.Ground[0]) > 0.1f || FMath::Abs(Frame.Ground[1]) > 0.1f) && Bend.Has(ThighL) && Bend.Has(ThighR) && Bend.Has(ShinL) && Bend.Has(ShinR) && Bend.Has(FootL) && Bend.Has(FootR);
	if (bLegs)
	{
		FTransform Feet[2] = { Bend.Get(FootL), Bend.Get(FootR) };
		if (bHeld)
		{
			Plant(Feet);
		}
		// A leg that would have to stretch takes the hips down with it.
		double Sink = Frame.Drop;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Feet[Side].AddToTranslation(NPCUp * Frame.Ground[Side]);
			const FVector Joint = Bend.Get(ThighL + Side).GetLocation();
			const FVector Knee = Bend.Get(ShinL + Side).GetLocation();
			const double Long = (FVector::Dist(Joint, Knee) + FVector::Dist(Knee, Bend.Get(FootL + Side).GetLocation())) * 0.995;
			const double Flat = FVector::DistSquared2D(Joint, Feet[Side].GetLocation());
			Sink = FMath::Max(Sink, Joint.Z - Feet[Side].GetLocation().Z - FMath::Sqrt(FMath::Max(100.0, Long * Long - Flat)));
		}
		Bend.Move(Hips, NPCUp * -FMath::Min(Sink, 35.0));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			Bend.Leg(Side, Feet[Side].GetLocation(), Feet[Side].GetRotation());
		}
	}

	// Age and habit, a gun that points up or down, a fright. The head stays level through all of it.
	const float Bow = Frame.Stoop + Frame.Flinch * 9.f - Frame.AimPitch * 0.75f;
	Bend.Turn(Spine, TurnAbout(NPCRight, Bow * 0.45f) * TurnAbout(NPCFront, Frame.Tilt * 0.5f));
	Bend.Turn(Chest, TurnAbout(NPCRight, Bow * 0.55f) * TurnAbout(NPCFront, Frame.Tilt * -0.8f));
	if (Frame.Flinch > 0.02f)
	{
		Bend.Turn(ShoulderL, TurnAbout(NPCFront, Frame.Flinch * 14.f));
		Bend.Turn(ShoulderR, TurnAbout(NPCFront, Frame.Flinch * -14.f));
	}

	const float Hurts = FMath::SmoothStep(0.f, 1.f, Frame.Pain);
	if (Hurts > 0.01f || Frame.Hit.SizeSquared() > 0.1)
	{
		const float Forward = FMath::Clamp(static_cast<float>(Frame.Hit.X), -28.f, 28.f);
		const float Sideways = FMath::Clamp(static_cast<float>(Frame.Hit.Y), -28.f, 28.f);
		const FQuat Thrown = TurnAbout(NPCUp, Sideways * 0.45f) * TurnAbout(NPCRight, Forward * 0.5f) * TurnAbout(NPCFront, Sideways * -0.4f);
		const float Side = Frame.PainSide * Hurts;
		Bend.Turn(Spine, Thrown * TurnAbout(NPCRight, (Frame.PainPart == 0 || Frame.PainPart == 3 ? 10.f : 2.f) * Hurts));
		Bend.Turn(Chest, Thrown * TurnAbout(NPCUp, Frame.PainPart == 2 ? Side * 16.f : 0.f));
		Bend.Turn(Neck, TurnAbout(NPCRight, Forward * 0.35f) * TurnAbout(NPCFront, Frame.PainPart == 1 ? Side * -20.f : Sideways * -0.35f));
	}

	const float Clutch = FMath::SmoothStep(0.f, 1.f, Frame.Clutch) * (1.f - Frame.UpperWeight);
	if (Clutch > 0.01f && Bend.Has(UpperArmL) && Bend.Has(UpperArmR) && Bend.Has(LowerArmL) && Bend.Has(LowerArmR) && Bend.Has(HandL) && Bend.Has(HandR) && Bend.Has(ThighL) && Bend.Has(ThighR) && Bend.Has(ShinL) && Bend.Has(ShinR))
	{
		// Belly and chest: the hand of that side. An arm: the other hand. A leg: as far down the thigh as it goes, and the back bends with it.
		const int32 Hurt = Frame.PainSide > 0.f ? 1 : 0;
		const int32 With = Frame.PainPart == 2 ? 1 - Hurt : Hurt;
		Bend.Turn(Spine, TurnAbout(NPCRight, (Frame.PainPart == 3 ? 16.f : 9.f) * Clutch));
		const FVector Outside = NPCRight * (Hurt == 1 ? 1.0 : -1.0);
		const FVector Wound = Frame.PainPart == 2 ? FMath::Lerp(Bend.Get(UpperArmL + Hurt).GetLocation(), Bend.Get(LowerArmL + Hurt).GetLocation(), 0.6) + NPCFront * 8.0
			: Frame.PainPart == 3 ? FMath::Lerp(Bend.Get(ThighL + Hurt).GetLocation(), Bend.Get(ShinL + Hurt).GetLocation(), 0.38) + NPCFront * 13.0 + Outside * 4.0
			: FMath::Lerp(Bend.Get(Spine).GetLocation(), Bend.Get(Chest).GetLocation(), 0.7) + NPCFront * 17.0 + Outside * 9.0;
		Bend.Arm(With, FMath::Lerp(Bend.Get(HandL + With).GetLocation(), Wound, static_cast<double>(Clutch)));
	}

	// A look takes neck and head first, and a little of the chest when it goes far to the side.
	const float Far = FMath::Sign(Frame.HeadYaw) * FMath::Max(0.f, FMath::Abs(Frame.HeadYaw) - 35.f);
	const float Chin = Frame.HeadPitch - Frame.Flinch * 7.f + (Frame.Stoop + Frame.Flinch * 4.f) * 0.85f + Frame.LeanForward * 0.8f;
	if (FMath::Abs(Far) > 0.5f)
	{
		Bend.Turn(Chest, TurnAbout(NPCUp, Far * 0.45f));
	}
	const float Yaw = Frame.HeadYaw - Far * 0.45f;
	Bend.Turn(Neck, TurnAbout(NPCUp, Yaw * 0.42f) * TurnAbout(NPCRight, Chin * -0.45f) * TurnAbout(NPCFront, Frame.LeanSide * 0.5f));
	Bend.Turn(Head, TurnAbout(NPCUp, Yaw * 0.58f) * TurnAbout(NPCRight, Chin * -0.55f) * TurnAbout(NPCFront, Frame.LeanSide * 0.4f + Frame.Tilt * 0.6f));
	if (Bend.Has(EyeL) && Bend.Has(EyeR) && (FMath::Abs(Frame.EyeYaw) > 0.2f || FMath::Abs(Frame.EyePitch) > 0.2f))
	{
		const FQuat Skull = TurnAbout(NPCUp, Frame.HeadYaw);
		const FQuat Glance = TurnAbout(NPCUp, Frame.EyeYaw) * TurnAbout(Skull.RotateVector(NPCRight), -Frame.EyePitch);
		Bend.Turn(EyeL, Glance);
		Bend.Turn(EyeR, Glance);
	}
}

FAnimInstanceProxy* UBCNPCAnimInstance::CreateAnimInstanceProxy()
{
	return new FBCNPCAnimProxy(this);
}

void UBCNPCAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FBCNPCAnimProxy*>(InProxy);
}

float UBCNPCAnimInstance::Advance(const UAnimSequence* Clip, float Time, float Step, bool bLoop)
{
	const float Length = Clip ? Clip->GetPlayLength() : 0.f;
	if (Length <= 0.f)
	{
		return 0.f;
	}
	const float Next = Time + Step;
	return bLoop ? FMath::Fmod(Next, Length) : FMath::Min(Next, Length);
}

float UBCNPCAnimInstance::GetBodySize() const
{
	const USkeletalMeshComponent* Body = GetSkelMeshComponent();
	const USkeletalMesh* Asset = Body ? Body->GetSkeletalMeshAsset() : nullptr;
	const int32 Hips = Asset ? Asset->GetRefSkeleton().FindBoneIndex(FName(NPCBoneNames[BCNPCBone::Hips])) : INDEX_NONE;
	const double Own = Hips != INDEX_NONE ? Asset->GetRefSkeleton().GetRefBonePose()[Hips].GetTranslation().Z : ClipHips;
	return static_cast<float>(Own > 30.0 ? Own / ClipHips * Body->GetComponentScale().Z : 1.0);
}

void UBCNPCAnimInstance::SetBase(UAnimSequence* Clip, float Rate, bool bLoop, float Seconds)
{
	if (Clip == BaseClip || !Clip)
	{
		BaseRate = Rate;
		return;
	}
	PreviousClip = BaseClip;
	PreviousRate = BaseRate;
	BaseRate = Rate;
	bPreviousLoops = bBaseLoops;
	Frame.PreviousTime = Frame.BaseTime;
	// Two who sit side by side do not breathe together.
	Frame.BaseTime = bLoop ? Habit.Phase * Clip->GetPlayLength() : 0.f;
	Frame.Blend = PreviousClip ? 0.f : 1.f;
	BlendSeconds = FMath::Max(0.05f, Seconds);
	BaseClip = Clip;
	bBaseLoops = bLoop;
}

void UBCNPCAnimInstance::SetGait(UAnimSequence* Clip, float ClipSpeed, float Turned)
{
	bGaitWanted = Clip != nullptr;
	if (!Clip)
	{
		return;
	}
	GaitSpeed = FMath::Max(20.f, ClipSpeed);
	GaitTurned = Turned;
	if (Clip == GaitClip)
	{
		return;
	}
	if (GaitClip && Frame.GaitShare > 0.05f)
	{
		// A walk that becomes a run keeps its step.
		PreviousGaitClip = GaitClip;
		Frame.PreviousGaitTime = Frame.GaitTime;
		Frame.GaitTime = Frame.GaitTime / FMath::Max(GaitClip->GetPlayLength(), 0.01f) * Clip->GetPlayLength();
		Frame.GaitBlend = 0.f;
	}
	else
	{
		PreviousGaitClip = nullptr;
		Frame.GaitBlend = 1.f;
	}
	GaitClip = Clip;
}

void UBCNPCAnimInstance::SetUpper(UAnimSequence* Clip, bool bLoop)
{
	bWantsUpper = Clip != nullptr;
	if (Clip && Clip != UpperClip)
	{
		UpperClip = Clip;
		Frame.UpperTime = 0.f;
	}
	bUpperLoops = bLoop;
}

void UBCNPCAnimInstance::StartFrom(const TArray<FTransform>& Pose, float Seconds)
{
	Frame.From = MakeShared<const TArray<FTransform>, ESPMode::ThreadSafe>(Pose);
	Frame.FromWeight = 1.f;
	FromSeconds = FMath::Max(0.05f, Seconds);
}

void UBCNPCAnimInstance::Startle(float Strength)
{
	if (Strength > Frame.Flinch * 0.8f)
	{
		FlinchGoal = FMath::Clamp(Strength, 0.f, 1.f);
		FlinchLeft = 0.12f + 0.25f * FlinchGoal;
	}
}

void UBCNPCAnimInstance::Knock(const FVector2D& Way, float Strength, int32 Part)
{
	HitSpeed += Way * (100.0 + 150.0 * Strength);
	Frame.Pain = FMath::Clamp(0.55f + 0.6f * Strength, 0.f, 1.f);
	Frame.PainPart = Part;
	Frame.PainSide = Way.Y < 0.0 ? 1.f : -1.f;
	if (Part != 1)
	{
		HoldWound(2.6f);
	}
}

void UBCNPCAnimInstance::UpdateGait(float DeltaSeconds)
{
	float Share = 0.f;
	float Cadence = 1.f;
	const float Turning = FMath::Abs(Motion.YawRate);
	if (bGaitWanted && Motion.Speed > 4.f)
	{
		// The feet must cover exactly the ground that the person covers: length of the step times number of steps. Slow means both shorter and less often.
		const float Whole = Motion.Speed / (GaitSpeed * GetBodySize());
		Cadence = FMath::Clamp(Whole / Habit.Stride, 0.7f, 1.7f);
		Share = FMath::Clamp(Whole / Cadence, 0.f, 1.f);
	}
	else if (bGaitWanted && Turning > 35.f && GaitTurned == 0.f && !Motion.bNear)
	{
		// Turning on the spot: small steps instead of a turntable.
		Share = FMath::GetMappedRangeValueClamped(FVector2f(35.f, 240.f), FVector2f(0.16f, 0.34f), Turning);
		Cadence = FMath::GetMappedRangeValueClamped(FVector2f(35.f, 360.f), FVector2f(0.85f, 1.5f), Turning);
	}
	if (Frame.GaitShare < 0.03f && Share > 0.f && GaitClip)
	{
		// All clips on the move have the left foot under the body here and the right one half a turn later: from standing, the other foot goes first and nothing slides.
		Frame.GaitTime = GaitClip->GetPlayLength() * (Habit.Phase < 0.5f ? PassingLeft : PassingLeft + 0.5f);
	}
	// The movement itself speeds up and slows down gently; the steps follow it at once, and only the last bit is smoothed.
	Frame.GaitShare = bGaitBegun ? FMath::FInterpTo(Frame.GaitShare, Share, DeltaSeconds, 16.f) : Share;
	bGaitBegun = true;
	Frame.GaitTime = Advance(GaitClip, Frame.GaitTime, DeltaSeconds * Cadence, true);
	Frame.PreviousGaitTime = Advance(PreviousGaitClip, Frame.PreviousGaitTime, DeltaSeconds * Cadence, true);
	Frame.GaitBlend = FMath::Min(1.f, Frame.GaitBlend + DeltaSeconds / 0.28f);
	Frame.Gait = GaitClip;
	Frame.PreviousGait = PreviousGaitClip;
}

void UBCNPCAnimInstance::UpdateShape(float DeltaSeconds)
{
	FlinchLeft -= DeltaSeconds;
	Frame.Flinch = FMath::FInterpTo(Frame.Flinch, FlinchLeft > 0.f ? FlinchGoal : 0.f, DeltaSeconds, FlinchLeft > 0.f ? 26.f : 3.2f);
	const float Step = FMath::Min(DeltaSeconds, 1.f / 30.f);
	HitSpeed += (Frame.Hit * -130.0 - HitSpeed * 13.0) * Step;
	Frame.Hit += HitSpeed * Step;
	Frame.Pain = FMath::Max(0.f, Frame.Pain - DeltaSeconds * 1.5f);
	ClutchLeft = FMath::Max(0.f, ClutchLeft - DeltaSeconds);
	Frame.Clutch = FMath::FInterpTo(Frame.Clutch, ClutchLeft > 0.f && Motion.bOnFeet ? 1.f : 0.f, DeltaSeconds, ClutchLeft > 0.f ? 7.f : 2.5f);
	Frame.bShape = Motion.bNear;
	// In a stop the feet hold before the body has come to rest: it swings over them, and the last step puts them together.
	Frame.bPlant = Motion.bFeet && Motion.bNear && Motion.bOnFeet && (Motion.Speed < 25.f || (Motion.Speed < 110.f && Motion.Acceleration < -200.f));
	if (!Motion.bNear)
	{
		return;
	}
	const auto Ease = [DeltaSeconds](float& Value, float Goal, float Rate) { Value = FMath::FInterpTo(Value, Goal, DeltaSeconds, Rate); };

	// Into a start, back in a stop, into a curve: as far as the push of the ground asks for, a little less than physics would.
	const float Curve = Motion.bOnFeet ? FMath::RadiansToDegrees(FMath::Atan2(Motion.Speed * FMath::DegreesToRadians(Motion.YawRate), 981.f)) : 0.f;
	Ease(Frame.LeanSide, FMath::Clamp(Curve * 0.6f, -11.f, 11.f), 7.f);
	Ease(Frame.LeanForward, Motion.bOnFeet ? FMath::Clamp(Motion.Acceleration * 0.008f, -5.f, 7.f) + FMath::GetMappedRangeValueClamped(FVector2f(250.f, 500.f), FVector2f(0.f, 2.5f), Motion.Speed) : 0.f, 6.f);
	const float Off = FMath::FindDeltaAngleDegrees(GaitTurned, Motion.Direction);
	Ease(Frame.Warp, Motion.bOnFeet && Motion.Speed > 25.f ? FMath::Clamp(Off, -50.f, 50.f) : 0.f, 9.f);
	Ease(Frame.Stoop, Motion.bOnFeet ? Habit.Stoop : Habit.Stoop * 0.5f, 4.f);
	Ease(Frame.Tilt, Habit.Tilt + Motion.MoodTilt, 4.f);
	Ease(Frame.Sinks, Motion.Sinks, 5.f);
	Ease(Frame.AimPitch, FMath::Clamp(Motion.AimPitch, -50.f, 50.f), 14.f);

	// The eyes jump, the head follows and never quite arrives: the eyes keep the rest.
	const float Yaw = Motion.bLook ? FMath::Clamp(Motion.LookYaw, -95.f, 95.f) : 0.f;
	const float Pitch = Motion.bLook ? FMath::Clamp(Motion.LookPitch, -35.f, 40.f) : 0.f;
	const float HeadYaw = FMath::Clamp(Yaw * 0.82f, -76.f, 76.f);
	const float HeadPitch = FMath::Clamp(Pitch * 0.7f + Motion.MoodNod, -24.f, 26.f);
	const float Speed = Motion.bLook ? 6.5f : 3.f;
	Ease(Frame.HeadYaw, HeadYaw, Speed);
	Ease(Frame.HeadPitch, HeadPitch, Speed);
	Ease(Frame.EyeYaw, FMath::Clamp(Yaw - Frame.HeadYaw, -30.f, 30.f) + Motion.DartYaw, 38.f);
	Ease(Frame.EyePitch, FMath::Clamp(Pitch - Frame.HeadPitch, -20.f, 18.f) + Motion.DartPitch, 38.f);

	// A kerb or a step lifts the capsule within one frame: the body comes after.
	const double FloorNow = GetSkelMeshComponent() ? GetSkelMeshComponent()->GetComponentLocation().Z : LastFloorZ;
	const double Rise = FloorNow - LastFloorZ;
	LastFloorZ = FloorNow;
	if (Motion.bOnFeet && FMath::Abs(Rise) > Motion.Speed * DeltaSeconds * 0.9 + 1.5 && FMath::Abs(Rise) < 46.0)
	{
		Frame.Ground[0] = FMath::Clamp(Frame.Ground[0] - static_cast<float>(Rise), -40.f, 40.f);
		Frame.Ground[1] = FMath::Clamp(Frame.Ground[1] - static_cast<float>(Rise), -40.f, 40.f);
		Frame.Drop = FMath::Clamp(Frame.Drop + static_cast<float>(Rise), 0.f, 40.f);
	}
	// The lower foot decides how far the hips go down; a fright bends the knees.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Ease(Frame.Ground[Side], Motion.bOnFeet ? FMath::Clamp(Motion.Ground[Side], -28.f, 28.f) : 0.f, 12.f);
	}
	Ease(Frame.Drop, FMath::Max(0.f, -FMath::Min(Frame.Ground[0], Frame.Ground[1])) + (Motion.bOnFeet ? Frame.Flinch * 5.f + Frame.Pain * (Frame.PainPart == 3 ? 11.f : 4.f) : 0.f), 14.f);
}

void UBCNPCAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	Frame.BaseTime = Advance(BaseClip, Frame.BaseTime, DeltaSeconds * BaseRate, bBaseLoops);
	Frame.PreviousTime = Advance(PreviousClip, Frame.PreviousTime, DeltaSeconds * PreviousRate, bPreviousLoops);
	Frame.UpperTime = Advance(UpperClip, Frame.UpperTime, DeltaSeconds, bUpperLoops);
	Frame.Blend = FMath::Min(1.f, Frame.Blend + DeltaSeconds / BlendSeconds);
	Frame.UpperWeight = FMath::FInterpConstantTo(Frame.UpperWeight, bWantsUpper ? 1.f : 0.f, DeltaSeconds, 5.f);
	Frame.FromWeight = FMath::Max(0.f, Frame.FromWeight - DeltaSeconds / FromSeconds);
	if (Frame.FromWeight <= 0.f)
	{
		Frame.From.Reset();
	}
	Frame.Base = BaseClip;
	Frame.Previous = PreviousClip;
	Frame.Upper = UpperClip;
	UpdateGait(DeltaSeconds);
	UpdateShape(DeltaSeconds);
}
