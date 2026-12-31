#include "BCTeamAnimInstance.h"

#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"

namespace
{
	const TCHAR* const TeamBoneNames[] = { TEXT("neck1"), TEXT("yoke"), TEXT("trace_l"), TEXT("trace_r"), TEXT("rein_mid_l"), TEXT("rein_mid_r"), TEXT("rein_hand_l"), TEXT("rein_hand_r") };

	/** The rings of the hames, where the reins run through, from the first bone of the neck. The mesh looks along +Y, its left is +X. */
	const FVector HamesFromNeck(20.0, -5.0, 12.0);
	/** The reins hang through by so much in the middle, cm. */
	constexpr double ReinSlack = 6.0;

	FTransform TeamBoneInMesh(const FCompactPose& Pose, FCompactPoseBoneIndex Index)
	{
		FTransform Result = Pose[Index];
		for (FCompactPoseBoneIndex Up = Pose.GetParentBoneIndex(Index); Up.GetInt() != INDEX_NONE; Up = Pose.GetParentBoneIndex(Up))
		{
			Result = Result * Pose[Up];
		}
		return Result;
	}

	void PutTeamBone(FCompactPose& Pose, int32 Which, const FVector& Place)
	{
		if (Which == INDEX_NONE)
		{
			return;
		}
		const FCompactPoseBoneIndex Index(Which);
		const FCompactPoseBoneIndex Up = Pose.GetParentBoneIndex(Index);
		Pose[Index].SetTranslation(Up.GetInt() != INDEX_NONE ? TeamBoneInMesh(Pose, Up).InverseTransformPosition(Place) : Place);
	}
}

void FBCTeamAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	Frame = CastChecked<UBCTeamAnimInstance>(InAnimInstance)->Frame;
}

void FBCTeamAnimProxy::FindBones(const FBoneContainer& Bones)
{
	static_assert(UE_ARRAY_COUNT(TeamBoneNames) == BCTeamBone::Count, "One name for each bone");
	bBonesKnown = true;
	Serial = Bones.GetSerialNumber();
	const FReferenceSkeleton& Skeleton = Bones.GetReferenceSkeleton();
	for (int32 Index = 0; Index < BCTeamBone::Count; ++Index)
	{
		const int32 InMesh = Skeleton.FindBoneIndex(FName(TeamBoneNames[Index]));
		Bone[Index] = InMesh == INDEX_NONE ? INDEX_NONE : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(InMesh)).GetInt();
	}
	const int32 Num = Bones.GetCompactPoseNumBones();
	bOnNeck.Init(false, Num);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const int32 Parent = Bones.GetParentBoneIndex(FCompactPoseBoneIndex(Index)).GetInt();
		bOnNeck[Index] = Index == Bone[BCTeamBone::Neck] || (Parent != INDEX_NONE && bOnNeck[Parent]);
	}
}

bool FBCTeamAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Frame.Idle)
	{
		Output.ResetToRefPose();
		return true;
	}
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	if (!bBonesKnown || Serial != Bones.GetSerialNumber() || bOnNeck.Num() != Output.Pose.GetNumBones())
	{
		FindBones(Bones);
	}

	// Clips that are hardly seen are not worked out.
	const auto Play = [](FPoseContext& Into, const UAnimSequence* Clip, float Time)
	{
		FAnimationPoseData Data(Into);
		Clip->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Time), false));
	};
	const auto Mix = [](FPoseContext& Into, FPoseContext& New, FPoseContext& Old, float Share)
	{
		FAnimationPoseData NewData(New);
		FAnimationPoseData OldData(Old);
		FAnimationPoseData OutData(Into);
		FAnimationRuntime::BlendTwoPosesTogether(NewData, OldData, Share, OutData);
	};
	const auto Walk = [this, &Play, &Mix](FPoseContext& Into)
	{
		if (!Frame.PreviousGait || Frame.GaitBlend >= 0.99f)
		{
			Play(Into, Frame.Gait, Frame.GaitTime);
			return;
		}
		FPoseContext New(Into);
		FPoseContext Old(Into);
		Play(New, Frame.Gait, Frame.GaitTime);
		Play(Old, Frame.PreviousGait, Frame.PreviousGaitTime);
		Mix(Into, New, Old, FMath::SmoothStep(0.f, 1.f, Frame.GaitBlend));
	};
	const float Share = Frame.Gait ? Frame.GaitShare : 0.f;
	if (Share <= 0.01f)
	{
		Play(Output, Frame.Idle, Frame.IdleTime);
	}
	else if (Share >= 0.99f)
	{
		Walk(Output);
	}
	else
	{
		FPoseContext Still(Output);
		FPoseContext Going(Output);
		Play(Still, Frame.Idle, Frame.IdleTime);
		Walk(Going);
		Mix(Output, Going, Still, Share);
	}

	if (Frame.Act && Frame.ActWeight > 0.01f)
	{
		// On the move only neck and head take part: the legs have work to do.
		FPoseContext Acting(Output);
		Play(Acting, Frame.Act, Frame.ActTime);
		const float Body = Frame.ActWeight * (1.f - Share);
		for (const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
		{
			const float Weight = bOnNeck[Index.GetInt()] ? Frame.ActWeight : Body;
			if (Weight > 0.01f)
			{
				FTransform Mixed;
				Mixed.Blend(Output.Pose[Index], Acting.Pose[Index], Weight);
				Output.Pose[Index] = Mixed;
			}
		}
	}
	if (Frame.bHitched)
	{
		Hitch(Output.Pose);
	}
	return true;
}

void FBCTeamAnimProxy::Hitch(FCompactPose& Pose) const
{
	using namespace BCTeamBone;
	PutTeamBone(Pose, Bone[Yoke], Frame.Yoke);
	const FVector Neck1 = Bone[Neck] != INDEX_NONE ? TeamBoneInMesh(Pose, FCompactPoseBoneIndex(Bone[Neck])).GetLocation() : FVector::ZeroVector;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		PutTeamBone(Pose, Bone[TraceL + Side], Frame.Traces[Side]);
		PutTeamBone(Pose, Bone[ReinHandL + Side], Frame.Hands[Side]);
		if (Bone[Neck] != INDEX_NONE)
		{
			const FVector Hames = Neck1 + FVector(Side == 0 ? HamesFromNeck.X : -HamesFromNeck.X, HamesFromNeck.Y, HamesFromNeck.Z);
			PutTeamBone(Pose, Bone[ReinMidL + Side], (Hames + Frame.Hands[Side]) * 0.5 - FVector(0.0, 0.0, ReinSlack));
		}
	}
}

FAnimInstanceProxy* UBCTeamAnimInstance::CreateAnimInstanceProxy()
{
	return new FBCTeamAnimProxy(this);
}

void UBCTeamAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FBCTeamAnimProxy*>(InProxy);
}
