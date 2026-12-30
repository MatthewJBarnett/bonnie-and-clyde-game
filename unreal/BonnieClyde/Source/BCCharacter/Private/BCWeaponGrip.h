#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCCharacterInterface.h"

struct FReferenceSkeleton;

/** Degrees that the joints of a finger bend beyond the resting hand: thumb, index, middle, ring, little. */
struct FBCFingers
{
	float Bend[5] = { 16.f, 14.f, 18.f, 22.f, 26.f };
};

/** How one weapon lies in the right hand. Gun space: grip at the origin, X along the barrel, Y right, Z up, centimetres. */
struct FBCGrip
{
	/** From the middle of the fist to the origin of the model. */
	FVector Shift = FVector::ZeroVector;
	/** Degrees the barrel points higher than the hand: little for a pistol grip, more for the wrist of a stock, a right angle for a bat. */
	float Pitch = 6.f;
	/** From the origin back to the butt. 0: no stock. */
	float Stock = 0.f;
	/** Where the left hand goes when the model has no mark for it: the underside of the fore-end, or the middle of a front grip. */
	FVector Fore = FVector(23.f, 0.f, 0.f);
	/** How far behind that mark the hand holds on, so that an aiming arm of ordinary length reaches it. */
	float ForeBack = 0.f;
	/** The left hand closes round an upright front grip instead of lying under the fore-end. */
	bool bFrontGrip = false;
	FBCFingers Fingers;

	/** Never null; lives for ever. */
	static const FBCGrip* Find(FName Weapon, EBCHoldStance Stance);
};

/**
 * Which way the hands of a skeleton point, found from its fingers and not from names of axes.
 * The common frame of every hand: Z to the fingertips, Y out of the palm. X then points to the thumb on the right hand and to the little finger on the left.
 */
struct FBCHandShape
{
	/** From the common frame to the hand bone. */
	FQuat Frame[2] = { FQuat::Identity, FQuat::Identity };
	/** Against a hand of 10.9 cm from wrist to knuckle. */
	float Scale[2] = { 1.f, 1.f };
	/** The bone "weapon" in the space of hand_r. */
	FTransform WeaponBone = FTransform::Identity;

	void Read(const FReferenceSkeleton& Skeleton);
	static FQuat FrameOf(bool bRight, const FTransform& Hand, const FVector& Middle, const FVector& First, const FVector& Last);

	/** Middle of what a fist holds, in the space of the hand bone. */
	FVector Palm(int32 Side) const { return Frame[Side].RotateVector(FVector(0.0, 3.0, 7.5) * Scale[Side]); }
	/** The weapon in the space of hand_r. */
	FTransform Hold(const FBCGrip& Grip) const;
	/** Rotation of the hand bone for fingers and palm that point these ways. */
	FQuat Turn(int32 Side, const FVector& Fingers, const FVector& PalmWay) const;
	/** Where the wrist is when the fist closes round At. */
	FVector Wrist(int32 Side, const FVector& At, const FQuat& HandTurn) const { return At - HandTurn.RotateVector(Palm(Side)); }
};
