#pragma once

#include "BCWeaponTypes.h"
#include "Engine/HitResult.h"

class UBCCombatComponent;
class UBCCombatSubsystem;
class UWorld;

/** One thing a bullet met. */
struct FBCBulletHit
{
	FVector Location = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;
	EBCSurface Surface = EBCSurface::Dirt;
	/** Set when a person was hit. */
	TWeakObjectPtr<UBCCombatComponent> Person;
	EBCBodyPart Part = EBCBodyPart::Torso;
	FName Bone;
	/** Set otherwise. */
	TWeakObjectPtr<AActor> Actor;
	TWeakObjectPtr<UPrimitiveComponent> Component;
	int32 Item = INDEX_NONE;
	/** Strength left when it arrived, after distance and everything it already went through. */
	float Scale = 1.f;
	float Distance = 0.f;
	/** The far side, where it came out. */
	bool bExit = false;
	bool bRicochet = false;
};

struct FBCBulletPath
{
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	TArray<FBCBulletHit, TInlineAllocator<8>> Hits;
};

/** Flight, penetration and materials. Gives the same answer on every machine for the same world. */
struct BCCOMBAT_API FBCBallistics
{
	static EBCSurface Classify(const FHitResult& Hit);
	static FName SurfaceName(EBCSurface Surface);
	static bool IsFlammable(EBCSurface Surface);

	static float Falloff(const FBCWeaponDef& Weapon, float Distance);
	static FVector Scatter(const FVector& Direction, float HalfAngle, FRandomStream& Random);
	/** For the shooter's own picture of the shot. The server draws a secret number instead, see UBCCombatComponent::Shoot. */
	static int32 ShotSeed(uint16 ShotId, uint8 Weapon) { return static_cast<int32>((static_cast<uint32>(ShotId) * 2654435761u) ^ (static_cast<uint32>(Weapon) * 40503u)); }

	/** Time below zero means the present. */
	static void Trace(const UBCCombatSubsystem& World, const FVector& Start, const FVector& Direction, const FBCWeaponDef& Weapon, double Time, const TArray<AActor*>& Ignore, FBCBulletPath& Out, bool bForgiving = false);
};
