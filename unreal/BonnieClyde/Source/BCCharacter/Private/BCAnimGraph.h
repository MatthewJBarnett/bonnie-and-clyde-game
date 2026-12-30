#pragma once

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/PoseSnapshot.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "BCCharacterMovement.h"
#include "BCMotionMatching.h"
#include "BCPlayStyle.h"
#include "BoneContainer.h"
#include "Interfaces/BCCharacterInterface.h"

class UAnimSequenceBase;

/** What the body is doing, for choosing clips and poses. */
enum class EBCPoseMode : uint8
{
	Ground,
	Air,
	Swim,
	Ladder,
	Cover,
	Traverse,
	Seat,
	Down
};

/** Copied from the game thread to the animation thread once a frame. All vectors are in component space, centimetres. */
struct FBCAnimFrame
{
	float DeltaTime = 0.f;
	const UBCAnimSet* AnimSet = nullptr;
	EBCPoseMode Mode = EBCPoseMode::Ground;
	EBCHoldStance Stance = EBCHoldStance::None;
	EBCSeatPose SeatPose = EBCSeatPose::Passenger;
	EBCTraverse Traverse = EBCTraverse::None;
	float TraverseAlpha = 0.f;

	FVector Forward = FVector::ForwardVector;
	FVector Right = FVector::RightVector;
	/** cm/s along Forward, Right and up. */
	FVector LocalVelocity = FVector::ZeroVector;
	float Speed = 0.f;
	/** Speed change along Forward and Right, smoothed, cm/s2. */
	FVector2D Acceleration = FVector2D::ZeroVector;
	bool bCrouched = false;
	bool bAiming = false;
	bool bSprinting = false;
	bool bLowCover = false;
	bool bMoving = false;
	bool bUseMatching = false;
	bool bNear = false;
	bool bSwimDeep = false;
	bool bDead = false;
	int32 CoverSide = 1;

	/** Where the person looks and points, and how much of it the body follows, 0 to 1. */
	FVector AimDirection = FVector::ForwardVector;
	FVector GazeDirection = FVector::ForwardVector;
	float GazeWeight = 0.f;
	FVector2D EyeOffset = FVector2D::ZeroVector;

	/** Style, wounds included. */
	float Limp = 0.f;
	float Sway = 0.f;
	float Swagger = 0.f;
	float Stoop = 0.f;

	/** Ground under each foot against the ground under the capsule, and its normal. Left, right. */
	float FootOffset[2] = { 0.f, 0.f };
	FVector FootNormal[2] = { FVector::UpVector, FVector::UpVector };
	bool bFootTraced = false;

	/** Something to hold: fore grip or steering wheel. */
	bool bHandTarget[2] = { false, false };
	FVector HandTarget[2] = { FVector::ZeroVector, FVector::ZeroVector };
	/** The gun relative to the right hand bone; its X is the barrel. */
	bool bWeapon = false;
	FQuat WeaponInHand = FQuat::Identity;

	float Recoil = 0.f;
	/** Degrees the upper body is thrown: forward and to the right. */
	FVector2D HitLean = FVector2D::ZeroVector;
	float LandDip = 0.f;
	/** 1 just after getting up from a ragdoll, 0 half a second later. */
	float GetUpWeight = 0.f;
	float Time = 0.f;
};

namespace BCBone
{
	enum Type
	{
		Hips, Spine, Chest, Neck, Head,
		ShoulderL, UpperArmL, LowerArmL, HandL,
		ShoulderR, UpperArmR, LowerArmR, HandR,
		UpperLegL, LowerLegL, FootL, ToeL,
		UpperLegR, LowerLegR, FootR, ToeR,
		EyeL, EyeR,
		Count
	};
}

/** Indices of the bones this graph moves, for the current level of detail. */
struct FBCBones
{
	FCompactPoseBoneIndex Index[BCBone::Count];
	/** Finger bones of each hand, parents first. The first and last finger give the axis they bend about. */
	TArray<FCompactPoseBoneIndex> Fingers[2];
	FCompactPoseBoneIndex FirstFinger[2];
	FCompactPoseBoneIndex LastFinger[2];

	FBCBones();
	void Cache(const FBoneContainer& Container);
	bool Has(int32 Bone) const { return Index[Bone].GetInt() != INDEX_NONE; }
};

/** Reads and turns bones in component space while the pose itself stays in local space, so children always follow. */
struct FBCPoseEdit
{
	FCompactPose& Pose;
	const FBCBones& Bones;

	FBCPoseEdit(FCompactPose& InPose, const FBCBones& InBones) : Pose(InPose), Bones(InBones) {}

	FTransform Get(FCompactPoseBoneIndex Bone) const;
	FTransform Get(int32 Bone) const { return Get(Bones.Index[Bone]); }
	FVector At(int32 Bone) const { return Get(Bone).GetLocation(); }
	void Set(FCompactPoseBoneIndex Bone, const FTransform& Transform);
	/** Turns a bone about its own joint by a component space rotation. */
	void Turn(FCompactPoseBoneIndex Bone, const FQuat& Rotation);
	void Turn(int32 Bone, const FQuat& Rotation) { if (Bones.Has(Bone)) { Turn(Bones.Index[Bone], Rotation); } }
	void Move(int32 Bone, const FVector& Offset);
	void SetRotation(int32 Bone, const FQuat& Rotation);
	/** Brings End to Target by turning Upper and Lower. The end bone keeps its component space rotation. */
	void Reach(int32 Upper, int32 Lower, int32 End, const FVector& Target, const FVector& Pole, float Alpha);
};

/** A pose described by where hips, feet and hands are. Used wherever there is no clip. */
struct FBCBodyShape
{
	FVector Hips = FVector::ZeroVector;
	FQuat HipsTurn = FQuat::Identity;
	FVector Foot[2] = { FVector::ZeroVector, FVector::ZeroVector };
	/** Degrees, toes up. */
	float FootPitch[2] = { 0.f, 0.f };
	FVector Hand[2] = { FVector::ZeroVector, FVector::ZeroVector };
	/** Degrees, forward. */
	float SpinePitch = 0.f;
	/** Degrees, chest against hips. */
	float SpineTwist = 0.f;

	static FBCBodyShape Mix(const FBCBodyShape& A, const FBCBodyShape& B, float Alpha);
};

/** Movement: motion matching, else blended clips, else a computed walk. */
struct FBCLocomotionNode : public FAnimNode_Base
{
	const FBCAnimFrame* Frame = nullptr;
	const FBCBones* Bones = nullptr;
	IBCMotionMatcher* Matcher = nullptr;
	FPoseLink Matching;

	virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override;
	virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override;
	virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override;
	virtual void Evaluate_AnyThread(FPoseContext& Output) override;

private:
	struct FPlaying
	{
		const FBCClip* Clip = nullptr;
		const UAnimSequenceBase* Animation = nullptr;
		float Time = 0.f;
		float Weight = 0.f;
		float Goal = 0.f;
	};

	void Choose();
	void Want(FName Clip, float Weight);
	FBCBodyShape Shape(const FBCPoseEdit& Reference) const;
	void EvaluateClips(FPoseContext& Output);
	void EvaluateShape(FPoseContext& Output);

	TArray<FPlaying> Playing;
	float Phase = 0.f;
	float Clock = 0.f;
	/** 1 when the computed pose is shown. */
	float ShapeWeight = 1.f;
	float MatchWeight = 0.f;
	/** Changing from one computed pose to another. */
	EBCPoseMode ShapeMode = EBCPoseMode::Ground;
	bool bShapeCrouched = false;
	float ShapeBlend = 1.f;
	FBCBodyShape ShapeFrom;
	FBCBodyShape ShapeLast;
};

/** Gives the pose that is being worked on to a second slot without evaluating it twice. */
struct FBCHeldPoseNode : public FAnimNode_Base
{
	const FPoseContext* Held = nullptr;

	virtual void Evaluate_AnyThread(FPoseContext& Output) override;
};

/** Action clips on the spine and above, over whatever the legs do. */
struct FBCUpperBodyNode : public FAnimNode_Base
{
	FPoseLink Base;
	FPoseLink Upper;
	FBCHeldPoseNode* Holder = nullptr;
	const FBCBones* Bones = nullptr;

	virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override;
	virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override;
	virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override;
	virtual void Evaluate_AnyThread(FPoseContext& Output) override;

private:
	/** Per bone, 0 legs to 1 chest. */
	TArray<float> Weights;
};

/** Everything that depends on the world: feet on the ground, aiming, gaze, holding, hits, getting up, and each person's own way of walking. */
struct FBCBodyNode : public FAnimNode_Base
{
	FPoseLink Source;
	const FBCAnimFrame* Frame = nullptr;
	const FBCBones* Bones = nullptr;
	FPoseSnapshot GetUpPose;
	/** Steps since the start, left and right. Read by the game thread between frames. */
	int32 Steps[2] = { 0, 0 };

	virtual void Initialize_AnyThread(const FAnimationInitializeContext& Context) override;
	virtual void CacheBones_AnyThread(const FAnimationCacheBonesContext& Context) override;
	virtual void Update_AnyThread(const FAnimationUpdateContext& Context) override;
	virtual void Evaluate_AnyThread(FPoseContext& Output) override;

private:
	void Character(FBCPoseEdit& Edit, const FVector (&Feet)[2]);
	void Upper(FBCPoseEdit& Edit);
	void Hands(FBCPoseEdit& Edit);
	void Feet(FBCPoseEdit& Edit, FVector (&Feet)[2], const FTransform& ComponentToWorld);
	void Fingers(FBCPoseEdit& Edit);
	void GetUp(FCompactPose& Pose);

	float AimWeight = 0.f;
	float HoldWeight = 0.f;
	float FootWeight = 0.f;
	float HipDrop = 0.f;
	float Gaze = 0.f;
	FVector GazeNow = FVector::ForwardVector;
	float AnkleHeight = 8.f;
	bool bLifted[2] = { false, false };
	bool bPlanted[2] = { false, false };
	FVector PlantedAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float PlantWeight[2] = { 0.f, 0.f };
};

/** The whole graph, built in code so that it does not depend on an editor asset. */
struct FBCAnimProxy : public FAnimInstanceProxy
{
	explicit FBCAnimProxy(UAnimInstance* Instance);
	virtual ~FBCAnimProxy() override;

	FBCAnimFrame Frame;
	FBCBodyNode Body;

	int32 GetSteps(int32 Foot) const { return Body.Steps[Foot]; }

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual FAnimNode_Base* GetCustomRootNode() override { return &Body; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override;

private:
	void Link(const UBCAnimSet* Set);

	FBCBones Bones;
	FBCLocomotionNode Locomotion;
	FAnimNode_Slot FullBodySlot;
	FAnimNode_Slot UpperBodySlot;
	FBCHeldPoseNode Holder;
	FBCUpperBodyNode UpperBody;
	TUniquePtr<IBCMotionMatcher> Matcher;
};
