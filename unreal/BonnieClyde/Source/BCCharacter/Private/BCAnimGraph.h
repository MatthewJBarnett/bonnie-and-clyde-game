#pragma once

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/PoseSnapshot.h"
#include "AnimNodes/AnimNode_Slot.h"
#include "BCCharacterMovement.h"
#include "BCMotionMatching.h"
#include "BCPlayStyle.h"
#include "BCWeaponGrip.h"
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
	Down,
	/** On the way into a seat or out of it, by a clip. */
	Board
};

/** Getting into a car or out of it. The clip runs in the space of the door point and is bent so that the hips meet the real seat. */
struct FBCBoardFrame
{
	FName Clip;
	bool bLeaving = false;
	bool bLeftSide = true;
	float Time = 0.f;
	/** Door point, turned like the mesh, to component space. */
	FTransform ToComponent = FTransform::Identity;
	/** Down from a wagon: made for a higher seat, farther from the ground beside it. */
	bool bFromBench = false;
	/** Stays at the door and pulls somebody out: nothing to bend. */
	bool bStays = false;
	/** For a door with the hinge at the back: the seat is farther to the side. */
	bool bRear = false;
	/** Hip point of the seat in the space of the door point. */
	FVector Seat = FVector::ZeroVector;
	/** The hand that is on the door, where on it in component space, and how much. */
	int32 Hand = 0;
	FVector HandAt = FVector::ZeroVector;
	float HandWeight = 0.f;
};

/** Copied from the game thread to the animation thread once a frame. All vectors are in component space, centimetres. */
struct FBCAnimFrame
{
	float DeltaTime = 0.f;
	const UBCAnimSet* AnimSet = nullptr;
	EBCPoseMode Mode = EBCPoseMode::Ground;
	EBCHoldStance Stance = EBCHoldStance::None;
	EBCSeatPose SeatPose = EBCSeatPose::Passenger;
	bool bHighSeat = false;
	/** On the bench of a wagon: reins instead of a wheel. Pull: to the belly, 0 to 1. */
	bool bTeam = false;
	bool bReinFlick = false;
	/** Under a low roof they sink into the seat and lean back, 0 to 1. */
	float Duck = 0.f;
	float ReinPull = 0.f;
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
	/** Nobody pushes any more and the brakes are on: the ground that is still covered before the person stands, cm. */
	bool bStops = false;
	float StopDistance = 0.f;
	bool bUseMatching = false;
	/** Within 40 m of the camera: everything. Within 120 m: gait, leaning and turning on the spot. Beyond: only the movement. */
	bool bNear = false;
	bool bMid = false;
	bool bSwimDeep = false;
	bool bDead = false;
	int32 CoverSide = 1;

	/** Where the person looks and points, and how much of it the body follows, 0 to 1. */
	FVector AimDirection = FVector::ForwardVector;
	FVector GazeDirection = FVector::ForwardVector;
	float GazeWeight = 0.f;
	FVector2D EyeOffset = FVector2D::ZeroVector;
	/** Chin up and head aside, degrees: what the mood does to the head. */
	FVector2D HeadMood = FVector2D::ZeroVector;

	/** Style, wounds included. */
	float Limp = 0.f;
	float Sway = 0.f;
	float Swagger = 0.f;
	float Stoop = 0.f;

	/** Ground under each foot against the ground under the capsule, and its normal. Left, right. */
	float FootOffset[2] = { 0.f, 0.f };
	FVector FootNormal[2] = { FVector::UpVector, FVector::UpVector };
	bool bFootTraced = false;

	/** Something to hold: the rim of the steering wheel or a handle. The point the fist closes round. */
	bool bHandTarget[2] = { false, false };
	FVector HandTarget[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bOnWheel = false;
	/** How far round the rim each hand is from where it rests, degrees against the clock. */
	float RimTurn[2] = { 0.f, 0.f };
	/** The right hand on the button of the horn, the left on the sill of the open window, 0 to 1. */
	float HornWeight = 0.f;
	FVector HornAt = FVector::ZeroVector;
	float SillWeight = 0.f;
	FVector SillAt = FVector::ZeroVector;
	/** Degrees the wheel is turned to the right: the shoulders go along. */
	float WheelDegrees = 0.f;
	/** The targets are something that is used, with this palm: 0 a handle, 1 down on it, 2 up, an open hand. A clip does not take these hands away. */
	bool bReaching = false;
	int32 ReachPalm = 0;
	/** Degrees the back bends to get there, and how far the knees take the hips down, cm. */
	float ReachBend = 0.f;
	float ReachDrop = 0.f;
	/** Down on one knee for what lies low; bKneelEnds a little longer, while they come up. */
	bool bKneel = false;
	bool bKneelEnds = false;
	/** Knob of the gear lever and how much the right hand is there, 0 to 1. */
	FVector GearKnob = FVector::ZeroVector;
	float GearWeight = 0.f;

	/** How the hands of this body are built, and how what they hold lies in them. */
	FBCHandShape Hands;
	const FBCGrip* Grip = nullptr;
	/** The gun in the space of hand_r; its X is the barrel. */
	FTransform GunInHand = FTransform::Identity;
	/** Where the left hand holds a long gun, in the space of the gun. It moves with the pump. */
	FVector ForeGrip = FVector::ZeroVector;
	/** An action clip plays: arms and hands belong to it. */
	bool bClipHands = false;

	/** Lying and bleeding: hands on the wound, an arm that points at a place in component space. */
	bool bPressing = false;
	bool bPointing = false;
	FVector PointAt = FVector::ZeroVector;
	/** Bent over a friend, collar in the left hand. */
	bool bDragging = false;

	FBCBoardFrame Board;
	/** Hip point of the seat in component space, for people in seats. */
	FVector SeatPoint = FVector::ZeroVector;

	/** Seconds on the same spot with empty hands, and the clip that this person then plays. */
	float StillTime = 0.f;
	FName PersonalIdle;
	/** Their own way of waiting is shown now: once in a while, not over and over. */
	bool bOwnWay = false;
	/** Degrees the body turned since the last frame, and per second, smoothed. */
	float YawDelta = 0.f;
	float TurnRate = 0.f;
	/** 0 rested, 1 out of breath. */
	float Exertion = 0.f;
	/** 0 to 10, different for everybody: nobody stands, breathes and swings like his neighbour. */
	float Seed = 0.f;

	float Recoil = 0.f;
	/** Degrees the upper body is thrown: forward and to the right. */
	FVector2D HitLean = FVector2D::ZeroVector;
	/** What hurts: strength 0 to 1, EBCBodyPart, and the side, 1 for right. */
	float Pain = 0.f;
	int32 PainPart = 0;
	float PainSide = 1.f;
	float LandDip = 0.f;
	/** Seen through these eyes: the sights belong before them. From behind the gun must not hide behind the hat. */
	bool bFirstPerson = false;
	/** All steps that the capsule has jumped up (and down) so far, cm: the body follows them, it does not jump along. */
	float StepSum = 0.f;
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
	struct FFinger
	{
		FCompactPoseBoneIndex Bone = FCompactPoseBoneIndex(INDEX_NONE);
		/** 0 thumb, 1 index to 4 little. */
		int32 Finger = 0;
		/** 0 at the palm. */
		int32 Joint = 0;
		FQuat Rest = FQuat::Identity;
		/** In the space of the bone; a positive turn closes the hand. */
		FVector Hinge = FVector::ForwardVector;
	};
	/** Parents first. */
	TArray<FFinger> Fingers[2];
	/** Resting turn of the hands against the forearms, to share a twist between them. */
	FQuat HandRest[2] = { FQuat::Identity, FQuat::Identity };
	/** Of the resting body, component space. */
	FVector HipsRest = FVector(0.0, 0.0, 94.1);
	FQuat HipsRestTurn = FQuat::Identity;
	FQuat FootRest[2] = { FQuat::Identity, FQuat::Identity };
	/** The ball of the foot, seen from the ankle, in the space of the foot. */
	FVector ToeRest[2] = { FVector::ZeroVector, FVector::ZeroVector };
	/** What the hips of a clip have to be multiplied by for this person. 1 when the skeleton asset already does it (Animation Scaled). */
	double HipScale = 1.0;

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
	/** The same for an arm: the shoulder goes along when the hand reaches far or high. */
	void ReachArm(int32 Side, const FVector& Target, const FVector& Pole, float Alpha);
	/** Turns the hand and lets the forearm take half of the twist, as the two bones in it do. */
	void TurnHand(int32 Side, const FQuat& Rotation, float Alpha);
	void Curl(int32 Side, const FBCFingers& Fingers, float Alpha);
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
	/** Degrees the toes point outwards. */
	float ToesOut = 0.f;
	/** Degrees, forward. */
	float SpinePitch = 0.f;
	/** Degrees, chest against hips. */
	float SpineTwist = 0.f;
	/** Degrees, to the right. */
	float SpineSide = 0.f;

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
		/** Remembered while it fades out in another mode. */
		EBCPoseMode Mode = EBCPoseMode::Ground;
		/** Below zero until it has been given its first moment. */
		float Time = -1.f;
		float Weight = 0.f;
		float Goal = 0.f;
		/** Which way the clip walks: ahead, right. Zero for clips that stay. */
		FVector2D Way = FVector2D::ZeroVector;
	};

	void Choose();
	void Want(FName Clip, float Weight, const FVector2D& Way = FVector2D::ZeroVector);
	/** Height of these hips against those of the clips: a tall person covers more ground with a step. */
	float BodySize() const;
	/** Ground covered in two steps, cm. */
	float CycleLength() const;
	FBCBodyShape Shape(const FBCPoseEdit& Reference) const;
	void EvaluateClips(FPoseContext& Output);
	/** Clips are made for the average man: brings the hips to the height, the seat or the door of this person. */
	void PlaceHips(FCompactPose& Pose, const FPlaying& Entry) const;
	void EvaluateShape(FPoseContext& Output);

	TArray<FPlaying> Playing;
	float Phase = 0.f;
	float Clock = 0.f;
	/** 1 when the computed pose is shown. */
	float ShapeWeight = 1.f;
	float MatchWeight = 0.f;
	/** Was on the move a frame ago. */
	bool bStepped = false;
	/** Changing from one computed pose to another. */
	EBCPoseMode ShapeMode = EBCPoseMode::Ground;
	bool bShapeCrouched = false;
	float ShapeBlend = 1.f;
	FBCBodyShape ShapeFrom;
	FBCBodyShape ShapeLast;
	/** ShapeLast is what was seen a moment ago. */
	bool bShapeShown = false;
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
	/** Lengths of the bones and height of the hips of this person instead of those of the clips. */
	void OwnLengths(FCompactPose& Pose) const;
	void UpdateTurn(float DeltaTime);
	/** Round while going: the body comes after the capsule. */
	void Pivot(FBCPoseEdit& Edit, FVector (&FootAt)[2], FQuat (&FootTurn)[2]);
	/** The feet stay where they stand while the body turns above them, then step after it. */
	void Turning(FBCPoseEdit& Edit, FVector (&FootAt)[2], FQuat (&FootTurn)[2]);
	void Character(FBCPoseEdit& Edit, const FVector (&FootAt)[2]);
	void Riding(FBCPoseEdit& Edit);
	/** What people do with their hands while they lie bleeding. */
	void Lying(FBCPoseEdit& Edit);
	void Upper(FBCPoseEdit& Edit);
	void Hands(FBCPoseEdit& Edit);
	void HoldGun(FBCPoseEdit& Edit);
	void HoldTargets(FBCPoseEdit& Edit);
	/** Standing and in the last part of a stop: the foot stays, or takes one step to where it belongs. */
	void Rest(int32 Side, FVector (&FootAt)[2], FQuat (&FootTurn)[2], const FTransform& ComponentToWorld);
	void Feet(FBCPoseEdit& Edit, FVector (&FootAt)[2], FQuat (&FootTurn)[2], const FTransform& ComponentToWorld);
	void GetUp(FCompactPose& Pose);

	float AimWeight = 0.f;
	float HoldWeight = 0.f;
	/** 1 while an action clip has the arms. */
	float ClipWeight = 0.f;
	float FistWeight = 0.f;
	float PressWeight = 0.f;
	float PointWeight = 0.f;
	float BendWeight = 0.f;
	float FootWeight = 0.f;
	float HipDrop = 0.f;
	float StepSeen = 0.f;
	float Gaze = 0.f;
	float Breath = 0.f;
	float BreathClock = 0.f;
	FVector GazeNow = FVector::ForwardVector;
	float AnkleHeight = 8.f;
	bool bLifted[2] = { false, false };
	bool bPlanted[2] = { false, false };
	FVector PlantedAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	/** How far each foot is held back or ahead of the clip now. */
	FVector PlantShift[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float TargetWeight[2] = { 0.f, 0.f };
	FVector TargetAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	bool bWheelTarget = false;
	int32 PalmNow = 0;
	float HornNow = 0.f;
	float SillNow = 0.f;
	float RimNow[2] = { 0.f, 0.f };
	float ReachBend = 0.f;
	float ReachDrop = 0.f;
	/** Turning on the spot: degrees each foot is behind the body, and the step that is under way. */
	float FootYaw[2] = { 0.f, 0.f };
	float FootLift[2] = { 0.f, 0.f };
	int32 StepSide = -1;
	float StepTime = 0.f;
	float StepFrom = 0.f;
	float SinceTurn = 0.f;
	/** Degrees that the body is still turned to where it came from. */
	float PivotYaw = 0.f;
	/** A foot on its way to where it belongs after a stop: 0 to 1, below zero on the ground. */
	float RestStep[2] = { -1.f, -1.f };
	FVector RestFrom[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float RestSeconds[2] = { 0.28f, 0.28f };
	/** Where a standing foot really is with its heel up, in component space. */
	FTransform Rolled[2];
	bool bRolled[2] = { false, false };
	/** Turn of the foot when it left the ground, in the world. */
	FQuat RestTurn[2] = { FQuat::Identity, FQuat::Identity };
	/** Where the feet are in component space when this person stands, seen the last time they did. */
	FVector StandAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FQuat StandTurn[2] = { FQuat::Identity, FQuat::Identity };
	bool bStandKnown = false;
	float Stood = 0.f;
	/** 1 while a stop decides about height and turn of the feet instead of the clip. */
	float StopWeight = 0.f;
	/** Seconds since the last stop, and how far the knees have given in it. */
	float SinceStop = 10.f;
	float StopSink = 0.f;
	bool bStopping = false;
	/** Where the clip had the feet a frame ago, in the world. */
	FVector ClipFootAt[2] = { FVector::ZeroVector, FVector::ZeroVector };
	float LastSpeed = 0.f;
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
