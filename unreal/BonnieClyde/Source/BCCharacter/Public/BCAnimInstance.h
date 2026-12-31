#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/PoseSnapshot.h"
#include "Templates/SharedPointer.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCAnimInstance.generated.h"

class IBCVehicleInterface;
class ABCCharacter;
class UBCAnimSet;
struct FBCAnimFrame;

/**
 * Drives the body of every ABCCharacter. The graph is C++ (BCAnimGraph.cpp): motion matching or blended clips for movement, slots
 * "DefaultSlot" and "UpperBody" for actions, then feet, aim, gaze, hands, hits and gait. Without any clips it computes a complete walk and
 * the seat, swim, climb and cover poses, so people always move.
 */
UCLASS(Transient, NotBlueprintable)
class BCCHARACTER_API UBCAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UBCAnimInstance();

	const UBCAnimSet* FindAnimSet() const;
	const FBCAnimFrame& GetFrame() const { return *Frame; }

	/** From is the way the blow travels, in actor space. */
	void NotifyHit(const FVector& From, float Amount, EBCBodyPart Part = EBCBodyPart::Torso);
	void NotifyLanded(float FallSpeed);
	void NotifyVoice(AActor* Speaker, float Seconds);
	/** A start: only for people with empty hands. Whoever holds a gun expects a shot. */
	void NotifyBang(const FVector& Where, float Strength);
	void NotifyGotUp();
	FPoseSnapshot& EditRagdollPose() { return RagdollPose; }
	/** Copies the pose once after NotifyGotUp. */
	bool TakeRagdollPose(FPoseSnapshot& Out);

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	/** Does this person come to a stop, and how far away. */
	void FindStop(const ABCCharacter& Person, const FVector& Change, float DeltaSeconds);
	void TraceFeet(const ABCCharacter& Person, float DeltaSeconds);
	void FindHandTargets(const ABCCharacter& Person);
	void FindReach(const ABCCharacter& Person);
	void FindGaze(const ABCCharacter& Person, float DeltaSeconds);
	/** Finds the model in the right hand, lays it into the fist and tells the graph how it lies. */
	void FindWeapon(const ABCCharacter& Person);
	void FindBoard(const ABCCharacter& Person);
	void FindIdle(const ABCCharacter& Person, float DeltaSeconds);
	void WatchGears(const ABCCharacter& Person, float DeltaSeconds);
	/** Hands that hold the rim, go with it, let go and take hold again further round. False without a wheel. */
	bool TurnWheel(const ABCCharacter& Person, float DeltaSeconds);
	void ReportSteps(ABCCharacter& Person);

	TSharedPtr<FBCAnimFrame> Frame;
	FPoseSnapshot RagdollPose;
	bool bNewRagdollPose = false;
	float GetUpTime = 0.f;
	float LandDip = 0.f;
	float Recoil = 0.f;
	FVector2D HitLean = FVector2D::ZeroVector;
	FVector2D HitSpeed = FVector2D::ZeroVector;
	FVector LastVelocity = FVector::ZeroVector;
	double LastFloorZ = 0.0;
	bool bFloorKnown = false;
	/** Still for so long: then their own way of waiting begins, and ends. */
	float OwnFrom = 4.f;
	float OwnTo = 4.f;
	bool bSackOnBack = false;
	float NextSackLook = 0.f;
	/** Seconds without ground: down from a porch is a step, not a fall. */
	float FallFor = 0.f;
	FName FootSurface[2];
	int32 SeenSteps[2] = { 0, 0 };
	TWeakObjectPtr<AActor> CuriousAbout;
	float NextLookAround = 0.f;
	/** Who speaks beside them, and until when it is worth a look. */
	TWeakObjectPtr<AActor> Voice;
	double VoiceUntil = 0.0;
	/** 1 at the blow, fading: what hurts, and on which side. */
	/** Reins: speed of the wagon a moment ago, how long the flick still lasts. */
	float TeamSpeed = 0.f;
	float ReinPull = 0.f;
	float FlickLeft = 0.f;
	/** Under the roof of a car: which one, how high it is above the hips, how far they duck. */
	TWeakObjectPtr<const AActor> RoofOf;
	float Roof = 0.f;
	float Duck = 0.f;
	void FindRoof(ABCCharacter& Person, float DeltaSeconds);
	void HoldReins(const IBCVehicleInterface* Wagon, float DeltaSeconds);
	float Pain = 0.f;
	int32 PainPart = 0;
	float PainSide = 1.f;
	/** A wall they are thrown against: a hand goes there. */
	FVector BraceAt = FVector::ZeroVector;
	double KneeledAt = -10.0;
	double BraceUntil = 0.0;
	float BangWaits = -1.f;
	float BangStrength = 0.f;
	FVector BangAt = FVector::ZeroVector;
	double LastBang = -100.0;
	/** The mesh whose hands were measured last. */
	TWeakObjectPtr<const UObject> MeasuredMesh;
	float LastYaw = 0.f;
	float SlowFor = 0.f;
	bool bYawKnown = false;
	/** Whose idle clip was looked up. */
	FName IdleOwner;
	int32 LastGear = 0;
	float NextGearLook = 0.f;
	float GearTime = -1.f;
	/** A hand on the rim: where, seen from the driver, degrees against the clock from the right; and on its way to a new hold, 0 to 1. */
	struct FRimHand
	{
		float At = 0.f;
		float From = 0.f;
		float To = 0.f;
		float Moves = -1.f;
	};
	FRimHand Rim[2];
	float LastWheel = 0.f;
	float WheelRate = 0.f;
	/** Seconds the wheel has been quiet, and nearly straight at speed. */
	float WheelQuiet = 0.f;
	float Cruising = 0.f;
	bool bRimKnown = false;
	bool bHornNow = false;
};
