#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BCTeamAnimInstance.generated.h"

class UAnimSequence;

/** Bones of the animals that the game moves, and two it has to know. Order of the names in BCTeamAnimInstance.cpp. */
namespace BCTeamBone
{
	enum Type : int32
	{
		Neck, Yoke, TraceL, TraceR, ReinMidL, ReinMidR, ReinHandL, ReinHandR, Count
	};
}

/** What the worker thread needs for one animal and one frame. UBCTeamComponent fills it; clips stay loaded because it holds the asset. */
struct FBCTeamFrame
{
	const UAnimSequence* Idle = nullptr;
	const UAnimSequence* Gait = nullptr;
	const UAnimSequence* PreviousGait = nullptr;
	/** Tossing the head or shying, over the others. */
	const UAnimSequence* Act = nullptr;
	float IdleTime = 0.f;
	float GaitTime = 0.f;
	float PreviousGaitTime = 0.f;
	float ActTime = 0.f;
	/** 1 when the gait before has faded out. */
	float GaitBlend = 1.f;
	/** 0 stands, 1 goes. In between the steps are shorter, so that the hooves cover as much ground as the wagon. */
	float GaitShare = 0.f;
	float ActWeight = 0.f;

	/** Where the harness ends, in the space of the mesh. */
	bool bHitched = false;
	FVector Yoke = FVector::ZeroVector;
	/** Left and right. */
	FVector Traces[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector Hands[2] = { FVector::ZeroVector, FVector::ZeroVector };
};

USTRUCT()
struct FBCTeamAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FBCTeamAnimProxy() {}
	explicit FBCTeamAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	FBCTeamFrame Frame;

private:
	void FindBones(const FBoneContainer& Bones);
	/** The ends of traces, yoke strap and reins, which hang on the wagon and on the driver. */
	void Hitch(FCompactPose& Pose) const;

	/** Compact pose indices, -1 when this level of the mesh has none. Found again when the bones in use change. */
	int32 Bone[BCTeamBone::Count];
	/** Neck, head and everything on them. */
	TArray<bool> bOnNeck;
	uint16 Serial = 0;
	bool bBonesKnown = false;
};

/** Plays the clips of a draught animal and puts the ends of its harness where the wagon and the driver are. It decides nothing: see UBCTeamComponent. No animation Blueprint is needed. */
UCLASS(Transient)
class BCVEHICLES_API UBCTeamAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Written on the game thread, copied before the pose is worked out. */
	FBCTeamFrame Frame;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
