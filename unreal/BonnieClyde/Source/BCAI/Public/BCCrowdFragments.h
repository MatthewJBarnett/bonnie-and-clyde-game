#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityElementTypes.h"
#include "BCCrowdFragments.generated.h"

/** Which resident of the crowd plan an entity is. */
USTRUCT()
struct FBCCrowdPersonFragment : public FMassFragment
{
	GENERATED_BODY()

	int32 Person = INDEX_NONE;
};

/** Where that resident is now. Worked out from the time, never sent over the network. */
USTRUCT()
struct FBCCrowdMotionFragment : public FMassFragment
{
	GENERATED_BODY()

	FVector Position = FVector::ZeroVector;
	float Yaw = 0.f;
	float Speed = 0.f;
	/** Height of the ground under the feet once it has been measured. */
	float GroundZ = 0.f;
	float NextGroundCheck = 0.f;
	/** EBCCrowdClip */
	uint8 Clip = 0;
	bool bVisible = false;
	bool bGroundKnown = false;
};
