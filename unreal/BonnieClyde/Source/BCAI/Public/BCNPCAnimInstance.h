#pragma once

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BCNPCAnimInstance.generated.h"

class UAnimSequence;

/** Bones by their place in the body. Order of the names in BCNPCAnimInstance.cpp. */
namespace BCNPCBone
{
	enum Type : int32
	{
		Hips, Spine, Chest, Neck, Head, EyeL, EyeR, ShoulderL, ShoulderR, ThighL, ThighR, ShinL, ShinR, FootL, FootR,
		UpperArmL, UpperArmR, LowerArmL, LowerArmR, HandL, HandR, KnuckleL, KnuckleR, Count
	};
}

/** What the game thread knows about somebody, once per frame. Angles in degrees; to the right, forward and up count as positive. */
struct FBCNPCMotion
{
	/** cm/s over the ground. */
	float Speed = 0.f;
	/** Which way they go, seen from where they face. */
	float Direction = 0.f;
	/** Turning, degrees a second. */
	float YawRate = 0.f;
	/** Speeding up, cm/s2. */
	float Acceleration = 0.f;
	/** How far up or down the gun points. */
	float AimPitch = 0.f;
	/** Close enough for bent backs, looks and feet on uneven ground. */
	bool bNear = false;
	/** Stands or walks on their own feet. */
	bool bOnFeet = false;
	/** Feet hold their place and follow uneven ground. */
	bool bFeet = true;
	bool bLook = false;
	/** To what they look at, from where they face. */
	float LookYaw = 0.f;
	float LookPitch = 0.f;
	/** Small quick movements of the eyes. */
	float DartYaw = 0.f;
	float DartPitch = 0.f;
	/** Chin up and head aside, degrees: the mood. */
	float MoodNod = 0.f;
	float MoodTilt = 0.f;
	/** Deeper in the seat, under a low roof, cm. */
	float Sinks = 0.f;
	/** Height of the ground under each foot against the ground under the middle. */
	float Ground[2] = { 0.f, 0.f };
};

/** What stays the same with one person. */
struct FBCNPCHabit
{
	/** Length of a step against that of the man of the clips; the rest is done by stepping more often. */
	float Stride = 1.f;
	/** How fast they breathe and shift while they stand. */
	float Pace = 1.f;
	/** Bent back, degrees. */
	float Stoop = 0.f;
	/** Head to one side, one shoulder lower, degrees. */
	float Tilt = 0.f;
	/** 0 to 1: where in their clips they begin. */
	float Phase = 0.f;
};

/** What the worker thread needs for one frame. */
struct FBCNPCAnimFrame
{
	const UAnimSequence* Base = nullptr;
	const UAnimSequence* Previous = nullptr;
	const UAnimSequence* Gait = nullptr;
	const UAnimSequence* PreviousGait = nullptr;
	const UAnimSequence* Upper = nullptr;
	float BaseTime = 0.f;
	float PreviousTime = 0.f;
	float GaitTime = 0.f;
	float PreviousGaitTime = 0.f;
	float UpperTime = 0.f;
	/** 1 when the previous clip has faded out. */
	float Blend = 1.f;
	float GaitBlend = 1.f;
	/** 0 stands, 1 goes. In between the steps are shorter, so that feet cover as much ground as the person. */
	float GaitShare = 0.f;
	float UpperWeight = 0.f;

	bool bShape = false;
	/** Stands: each foot stays where it is on the ground until it takes a step of its own. */
	bool bPlant = false;
	/** Hips turned towards where they go while the chest stays. */
	float Warp = 0.f;
	float LeanForward = 0.f;
	float LeanSide = 0.f;
	float Stoop = 0.f;
	float Tilt = 0.f;
	float AimPitch = 0.f;
	float HeadYaw = 0.f;
	float HeadPitch = 0.f;
	float EyeYaw = 0.f;
	float EyePitch = 0.f;
	/** 0 to 1: drawn-in head and shoulders. */
	float Flinch = 0.f;
	/** Thrown by a blow, degrees: forward and to the right. */
	FVector2D Hit = FVector2D::ZeroVector;
	/** 0 to 1, EBCBodyPart, 1 for the right side. */
	float Pain = 0.f;
	int32 PainPart = 0;
	float PainSide = 1.f;
	/** 0 to 1: a hand is on the wound. */
	float Clutch = 0.f;
	float Ground[2] = { 0.f, 0.f };
	float Drop = 0.f;
	float Sinks = 0.f;
	/** The pose in which the body lay, by the bones of the mesh, and how much of it is still seen. */
	TSharedPtr<const TArray<FTransform>, ESPMode::ThreadSafe> From;
	float FromWeight = 0.f;

	/** On the way into a car or out of it the body is seen somewhere else than the person is: that place, in the space of the body. */
	bool bPlaced = false;
	FTransform Placed = FTransform::Identity;
	/** The clip between door and seat is bent to the seat of this car: where it is, and where the clip has it, both from the door point. */
	bool bBend = false;
	FVector BendSeat = FVector::ZeroVector;
	FVector BendMade = FVector(0.0, 1.0, 0.0);
	/** In such a clip: the hand that is on the door (0 left, 1 right), where on it, from the door point like the seat, and how much. */
	int32 DoorHand = 0;
	FVector DoorAt = FVector::ZeroVector;
	float DoorWeight = 0.f;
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

private:
	void FindBones(const FBoneContainer& Bones);
	void Shape(FCompactPose& Pose);
	/** Changes where the feet belong into where they stand. Both in the space of the body. */
	void Plant(FTransform (&Feet)[2]);

	/** Compact pose indices, -1 when the body has none. Found again when the bones in use change. */
	int32 Bone[BCNPCBone::Count];
	TArray<bool> Above;
	uint16 Serial = 0;
	bool bBonesKnown = false;
	/** The skeleton scales the way of the hips by itself. */
	bool bHipsScaled = false;

	/** A foot on the ground, in the world. */
	struct FBCNPCSole
	{
		FVector At = FVector::ZeroVector;
		FQuat Turn = FQuat::Identity;
		FVector From = FVector::ZeroVector;
		FQuat FromTurn = FQuat::Identity;
		/** 0 to 1 during a step, below zero on the ground. */
		float Step = -1.f;
		/** What is left of the hold when they walk off. */
		FVector Rest = FVector::ZeroVector;
	};
	FBCNPCSole Soles[2];
	bool bPlanted = false;
	/** Time since the pose was last worked out: not in every frame for people far away. */
	float Passed = 0.f;
};

/**
 * Plays one clip for the whole body, one for the legs on the move and one for the arms, and bends the result: lean, bent backs, looks, feet on
 * uneven ground. Townspeople use it when their look has no animation Blueprint, so the game needs no hand-made animation asset to run.
 */
UCLASS(Transient)
class BCAI_API UBCNPCAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** The clip under everything: standing, sitting, lying. Loops begin at another moment for everybody. */
	void SetBase(UAnimSequence* Clip, float Rate, bool bLoop, float Seconds = 0.24f);
	/** ClipSpeed: ground speed the clip was made for, for a man of its size. Null when nobody walks. Turned: how far the clip's way lies from the front. */
	void SetGait(UAnimSequence* Clip, float ClipSpeed, float Turned);
	void SetUpper(UAnimSequence* Clip, bool bLoop);
	void SetMotion(const FBCNPCMotion& InMotion) { Motion = InMotion; }
	/** After SetMotion: they are seen walking though the person stands. */
	void SetWalk(float Speed) { Motion.Speed = Speed; Motion.Direction = 0.f; Motion.bFeet = false; }
	/** Nothing of the clip before is mixed in: the body stands in another place there. */
	void CutBase() { Frame.Blend = 1.f; }
	void SetHabit(const FBCNPCHabit& InHabit) { Habit = InHabit; }
	/** A bang, a horn, a knock. 1 is a shot beside the ear. */
	void Startle(float Strength);
	/** Way: how the blow travels, forward and to the right of this person. */
	void Knock(const FVector2D& Way, float Strength, int32 Part);
	/** From where the body lies now into the clip, instead of a jump. */
	void StartFrom(const TArray<FTransform>& Pose, float Seconds);
	/** A hand goes to where they were hit last, and stays there for a while. */
	void HoldWound(float Seconds) { ClutchLeft = FMath::Max(ClutchLeft, Seconds); }
	bool IsStepping() const { return Frame.GaitShare > 0.05f; }

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	FBCNPCAnimFrame Frame;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	static float Advance(const UAnimSequence* Clip, float Time, float Step, bool bLoop);
	void UpdateGait(float DeltaSeconds);
	void UpdateShape(float DeltaSeconds);
	/** This person's hips against those of the man of the clips, with the size of the component. */
	float GetBodySize() const;

	UPROPERTY(Transient) TObjectPtr<UAnimSequence> BaseClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> PreviousClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> GaitClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> PreviousGaitClip;
	UPROPERTY(Transient) TObjectPtr<UAnimSequence> UpperClip;
	FBCNPCMotion Motion;
	FBCNPCHabit Habit;
	float BaseRate = 1.f;
	float PreviousRate = 1.f;
	float BlendSeconds = 0.24f;
	float FromSeconds = 0.45f;
	double LastFloorZ = 0.0;
	float GaitSpeed = 150.f;
	float GaitTurned = 0.f;
	float FlinchLeft = 0.f;
	float ClutchLeft = 0.f;
	float FlinchGoal = 0.f;
	FVector2D HitSpeed = FVector2D::ZeroVector;
	bool bGaitWanted = false;
	/** False until the first picture: who comes out of the crowd on the move has no standing pose to blend from. */
	bool bGaitBegun = false;
	bool bBaseLoops = true;
	bool bPreviousLoops = true;
	bool bUpperLoops = true;
	bool bWantsUpper = false;
};
