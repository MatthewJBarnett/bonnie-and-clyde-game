#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCCombatInterface.h"

class UPhysicsAsset;
class USkeletalMeshComponent;

/** What sent somebody over. */
enum class EBCFallHow : uint8
{
	/** A stumble, a jump out of a car, a fall from a roof: the whole body at one speed. */
	Plain,
	/** The bumper takes the legs, the shoulders come after: over the hood. */
	Car,
	/** One part is hit and drags the rest along. */
	Bullet,
	Blast
};

/** One person's fall, on this machine. */
struct FBCFallState
{
	double Since = -1000.0;
	FVector From = FVector::ZeroVector;
	/** 1: they try to catch themselves, 0: limp. */
	float Muscle = -1.f;
	float StillFor = 0.f;
	bool bHeavy = false;
	/** Many fall at the same time: less precise, and quicker at rest. */
	bool bCrowded = false;
	/** Height of the water over the hips, cm; looked up four times a second. */
	float Water = 0.f;
	float WaterIn = 0.f;
	bool bResting = false;
	/** What sent them over gave them this speed, cm/s, and at this time. Nothing about a body is ever much faster. */
	double Most = 0.0;
	double Struck = -1000.0;
	/** Thrown by a car: while it still pushes them, they go off to the side of it. World seconds of the next look. */
	bool bByCar = false;
	double AsideAt = 0.0;
	/** How fast a body that was thrown may still slide over the ground, cm/s, less in every frame. -1: it flies, or was not thrown. */
	double Slide = -1.0;
	/** World seconds: a bumper last pushed them to the side. */
	double PushedAt = -1000.0;
	/** This fall has been counted for the tests. */
	bool bCounted = false;
};

/** The last fall on this machine that has come to rest. For the tests runover and shoot. */
struct FBCFallReport
{
	FString Who;
	double Metres = 0.0;
	double RestAfter = 0.0;
	int32 Falls = 0;
};

/**
 * Everybody falls in the same way: ABCCharacter and ABCNPCCharacter use this.
 * The physics of a body is made here from the bones of the person, not by the importer. An imported one may have two bodies, or joints without limits, and then somebody
 * stayed on their feet when a car hit them, or there is none at all. This one always has 16 bodies with the weight of a person and joints that bend as far as those of people.
 * The rule: this one wins, always. The imported one is used only if the bones are not those of a person, or with bc.Fall.OwnBody 0, and only if it is whole.
 */
namespace BCFall
{
	/** Sixteen parts and the hips, or the file of the importer if it is whole. */
	BCCORE_API bool IsWhole(const UPhysicsAsset* Asset);
	/** Gives this body what it needs to fall. False if its bones are not those of a person. Cheap the second time. */
	BCCORE_API bool Prepare(USkeletalMeshComponent& Body);
	/** From now on physics moves the body. Going in cm/s: whoever runs falls on running. */
	BCCORE_API void Begin(USkeletalMeshComponent& Body, FBCFallState& State, const FVector& Going);
	/** Speed in cm/s, as if the whole person had it. At: where they were hit, in the world; zero if nobody knows. Also for somebody who falls already. */
	BCCORE_API void Strike(USkeletalMeshComponent& Body, FBCFallState& State, const FVector& Speed, const FVector& At, EBCFallHow How);
	/** The speed, m/s, that somebody gets from a car. Ahead and Aside: flat, one long, Aside away from the middle of the car. Metres: how fast they met. */
	BCCORE_API FVector ThrownByCar(const FVector& Ahead, const FVector& Aside, float Metres);
	/** Every frame. Who lives keeps the arms before the face until they lie; whoever lies still goes to sleep and costs nothing. */
	BCCORE_API void Tick(USkeletalMeshComponent& Body, FBCFallState& State, float DeltaSeconds, bool bAlive);
	BCCORE_API void End(USkeletalMeshComponent& Body, FBCFallState& State);
	/** Where a bullet went in that flew along Way: of two arms or legs the one it came to first. */
	BCCORE_API FVector PlaceOf(const USkeletalMeshComponent& Body, EBCBodyPart Part, const FVector& Way);
	BCCORE_API const FBCFallReport& GetLast();
}
