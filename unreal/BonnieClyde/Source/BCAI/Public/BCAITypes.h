#pragma once

#include "CoreMinimal.h"
#include "Interfaces/BCAIInterface.h"
#include "NativeGameplayTags.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBCAI, Log, All);

namespace BCAITags
{
	/** Sent to a person's State Tree when the facts it decides on have changed. */
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Rethink);

	// Events for other systems. Instigator is the outlaw, Target the person, Name a detail.
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Report);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Surrender);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Hostage);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(HostageReleased);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Robbed);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Looted);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gift);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Recognised);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Alert);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lost);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Killed);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Arrest);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GangDown);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GangLeft);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GangBetrayed);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Breakdown);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CarTaken);
	BCAI_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Speech);
}

/** A gun as the computer uses it. Player weapons live in BCCombat. */
struct FBCAIGun
{
	float Interval;		// seconds between shots
	int32 Burst;		// shots in a burst
	int32 Magazine;
	float Damage;
	int32 Pellets;
	float Range;		// cm
	float Preferred;	// cm, the distance it likes to fight at
	float Spread;		// radians added to the shooter's own error
	float Reload;		// seconds
	bool bLong;			// held with two hands
};

namespace BCAI
{
	/** Null for unarmed people, fists and knives. */
	BCAI_API const FBCAIGun* FindGun(FName Weapon);

	/** The same number on every machine for the same input. */
	inline uint32 Hash(uint32 A, uint32 B = 0x9E3779B9u)
	{
		uint32 H = A * 0x85EBCA6Bu ^ (B + 0x9E3779B9u + (A << 6) + (A >> 2));
		H ^= H >> 15;
		H *= 0x2C1B3C6Du;
		H ^= H >> 12;
		H *= 0x297A2D39u;
		H ^= H >> 15;
		return H;
	}
	inline float Hash01(uint32 A, uint32 B = 0x9E3779B9u) { return static_cast<float>(Hash(A, B) & 0xFFFFFF) / 16777216.f; }
	inline float HashRange(uint32 A, uint32 B, float Min, float Max) { return FMath::Lerp(Min, Max, Hash01(A, B)); }

	/** First names and surnames, never those of real people in the story. */
	BCAI_API FString MakeName(uint32 Seed, bool bFemale);
}
