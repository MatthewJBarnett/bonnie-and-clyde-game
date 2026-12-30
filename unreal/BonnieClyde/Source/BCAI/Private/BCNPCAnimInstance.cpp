#include "BCNPCAnimInstance.h"

#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/Skeleton.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"

namespace
{
	/** Clips are made for a man whose hips are 94.1 cm high (`hips` in SourceArt/characters/anim/clips.json). Without this, short people float and tall ones sink. */
	void KeepOwnSize(FCompactPose& Pose)
	{
		constexpr double ClipHips = 94.1;
		static const FName HipsName(TEXT("hips"));
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		const FReferenceSkeleton& Skeleton = Bones.GetReferenceSkeleton();
		const USkeleton* Asset = Bones.GetSkeletonAsset();
		const int32 Known = Asset ? Asset->GetReferenceSkeleton().FindBoneIndex(HipsName) : INDEX_NONE;
		const bool bScaled = Known != INDEX_NONE && Asset->GetBoneTranslationRetargetingMode(Known) == EBoneTranslationRetargetingMode::AnimationScaled;
		for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
		{
			const FVector Rest = Bones.GetRefPoseTransform(Bone).GetTranslation();
			if (Skeleton.GetBoneName(Bones.MakeMeshPoseIndex(Bone).GetInt()) != HipsName)
			{
				Pose[Bone].SetTranslation(Rest);
			}
			else if (!bScaled && Rest.Z > 1.0)
			{
				Pose[Bone].SetTranslation(Pose[Bone].GetTranslation() * (Rest.Z / ClipHips));
			}
		}
	}
}

void FBCNPCAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	Frame = CastChecked<UBCNPCAnimInstance>(InAnimInstance)->Frame;
}

bool FBCNPCAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Frame.Base)
	{
		Output.ResetToRefPose();
		return true;
	}
	{
		FAnimationPoseData Data(Output);
		Frame.Base->GetAnimationPose(Data, FAnimExtractContext(static_cast<double>(Frame.BaseTime), false));
	}
	if (Frame.Previous && Frame.Blend < 1.f)
	{
		FPoseContext Now(Output);
		FPoseContext Before(Output);
		Now = Output;
		FAnimationPoseData NowData(Now);
		FAnimationPoseData BeforeData(Before);
		Frame.Previous->GetAnimationPose(BeforeData, FAnimExtractContext(static_cast<double>(Frame.PreviousTime), false));
		FAnimationPoseData OutData(Output);
		FAnimationRuntime::BlendTwoPosesTogether(NowData, BeforeData, FMath::SmoothStep(0.f, 1.f, Frame.Blend), OutData);
	}
	if (Frame.Upper && Frame.UpperWeight > 0.01f)
	{
		FPoseContext Arms(Output);
		FAnimationPoseData ArmsData(Arms);
		Frame.Upper->GetAnimationPose(ArmsData, FAnimExtractContext(static_cast<double>(Frame.UpperTime), false));

		// Everything from the chest up.
		static const FName ChestNames[] = {TEXT("chest"), TEXT("spine_02"), TEXT("spine2")};
		const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
		const FReferenceSkeleton& Skeleton = Bones.GetReferenceSkeleton();
		TArray<bool, TInlineAllocator<128>> Above;
		Above.Init(false, Output.Pose.GetNumBones());
		for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
		{
			const FCompactPoseBoneIndex Parent = Output.Pose.GetParentBoneIndex(Bone);
			bool bAbove = Parent.IsValid() && Above[Parent.GetInt()];
			if (!bAbove)
			{
				const FName Name = Skeleton.GetBoneName(Bones.MakeMeshPoseIndex(Bone).GetInt());
				bAbove = Name == ChestNames[0] || Name == ChestNames[1] || Name == ChestNames[2];
			}
			Above[Bone.GetInt()] = bAbove;
			if (bAbove)
			{
				FTransform Mixed;
				Mixed.Blend(Output.Pose[Bone], Arms.Pose[Bone], Frame.UpperWeight);
				Output.Pose[Bone] = Mixed;
			}
		}
	}
	KeepOwnSize(Output.Pose);
	return true;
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

void UBCNPCAnimInstance::SetBase(UAnimSequence* Clip, float Rate, bool bLoop)
{
	BaseRate = Rate;
	if (Clip == BaseClip || !Clip)
	{
		return;
	}
	PreviousClip = BaseClip;
	Frame.PreviousTime = Frame.BaseTime;
	// A walk that becomes a run keeps its step.
	const bool bBothLoop = bLoop && bBaseLoops && PreviousClip;
	Frame.BaseTime = bBothLoop ? Frame.BaseTime / FMath::Max(PreviousClip->GetPlayLength(), 0.01f) * Clip->GetPlayLength() : 0.f;
	Frame.Blend = PreviousClip ? 0.f : 1.f;
	BaseClip = Clip;
	bBaseLoops = bLoop;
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

void UBCNPCAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	Frame.BaseTime = Advance(BaseClip, Frame.BaseTime, DeltaSeconds * BaseRate, bBaseLoops);
	Frame.PreviousTime = Advance(PreviousClip, Frame.PreviousTime, DeltaSeconds, true);
	Frame.UpperTime = Advance(UpperClip, Frame.UpperTime, DeltaSeconds, bUpperLoops);
	Frame.Blend = FMath::Min(1.f, Frame.Blend + DeltaSeconds / 0.24f);
	Frame.UpperWeight = FMath::FInterpConstantTo(Frame.UpperWeight, bWantsUpper ? 1.f : 0.f, DeltaSeconds, 5.f);
	Frame.Base = BaseClip;
	Frame.Previous = PreviousClip;
	Frame.Upper = UpperClip;
}
