#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BCNPCAnimInstance.generated.h"

class UAnimSequence;

/** What the worker thread needs for one frame. */
struct FBCNPCAnimFrame
{
	const UAnimSequence* Base = nullptr;
	const UAnimSequence* Previous = nullptr;
	const UAnimSequence* Upper = nullptr;
	float BaseTime = 0.f;
	float PreviousTime = 0.f;
	float UpperTime = 0.f;
	/** 1 when the previous clip has faded out. */
	float Blend = 1.f;
	float UpperWeight = 0.f;
};

USTRUCT()
struct FBCNPCAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FBCNPCAnimProxy() {}
	explicit FBCNPCAnimProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	FBCNPCAnimFrame Frame;
};

/**
 * Plays one clip for the whole body and one for the arms, both with a short blend. Townspeople use it when their look has no animation
 * Blueprint, so the game needs no hand-made animation asset to run.
 */
UCLASS(Transient)
class BCAI_API UBCNPCAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Rate 1 is the speed the clip was made at. */
	void SetBase(UAnimSequence* Clip, float Rate, bool bLoop);
	void SetUpper(UAnimSequence* Clip, bool bLoop);

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	FBCNPCAnimFrame Frame;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	static float Advance(const UAnimSequence* Clip, float Time, float Step, bool bLoop);

	UPROPERTY(Transient) TObjectPtr<UAnimSequence> BaseClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> PreviousClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> UpperClip;
	float BaseRate = 1.f;
	bool bBaseLoops = true;
	bool bUpperLoops = true;
	bool bWantsUpper = false;
};
