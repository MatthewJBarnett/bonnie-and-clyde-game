#pragma once

#include "Engine/EngineTypes.h"

/** Names for the channels and profiles declared in Config/DefaultEngine.ini. Change both together. */
namespace BCCollision
{
	/** Trace. "What can I use?" Ignored by everything except things with a prompt. */
	constexpr ECollisionChannel Interaction = ECC_GameTraceChannel1;
	/** Trace and bullets. Hits character meshes, never character capsules. */
	constexpr ECollisionChannel Weapon = ECC_GameTraceChannel2;
	/** Trace. Things a person can climb, vault or take cover behind. */
	constexpr ECollisionChannel Climb = ECC_GameTraceChannel3;
	/** Trace. Eyes of people and the law: passes through glass, stopped by walls and foliage. */
	constexpr ECollisionChannel Sight = ECC_GameTraceChannel4;
	/** Object. Thrown and flying things. */
	constexpr ECollisionChannel Projectile = ECC_GameTraceChannel5;
	/** Object. Money bags, guns on the ground, loose things that can be carried. */
	constexpr ECollisionChannel Pickup = ECC_GameTraceChannel6;
	/** Object. Small broken pieces: collide with the world, not with people or cars. */
	constexpr ECollisionChannel Debris = ECC_GameTraceChannel7;

	inline const TCHAR* const CharacterCapsule = TEXT("BCCharacterCapsule");
	inline const TCHAR* const CharacterMesh = TEXT("BCCharacterMesh");
	inline const TCHAR* const VehicleBody = TEXT("BCVehicle");
	inline const TCHAR* const Building = TEXT("BCBuilding");
	inline const TCHAR* const Glass = TEXT("BCGlass");
	inline const TCHAR* const Prop = TEXT("BCProp");
	inline const TCHAR* const PickupProfile = TEXT("BCPickup");
	inline const TCHAR* const ProjectileProfile = TEXT("BCProjectile");
	inline const TCHAR* const DebrisProfile = TEXT("BCDebris");
	inline const TCHAR* const SoftFoliage = TEXT("BCSoftFoliage");
	inline const TCHAR* const UseVolume = TEXT("BCUseVolume");
}

/** Physical surfaces, same order as PhysicalSurfaces in Config/DefaultEngine.ini. Physical materials are /Game/Generated/Materials/Physical/PM_<Name>. */
namespace BCSurface
{
	constexpr EPhysicalSurface Dirt = SurfaceType1;
	constexpr EPhysicalSurface Sand = SurfaceType2;
	constexpr EPhysicalSurface Grass = SurfaceType3;
	constexpr EPhysicalSurface Asphalt = SurfaceType4;
	constexpr EPhysicalSurface Stone = SurfaceType5;
	constexpr EPhysicalSurface Brick = SurfaceType6;
	constexpr EPhysicalSurface Plaster = SurfaceType7;
	constexpr EPhysicalSurface Wood = SurfaceType8;
	constexpr EPhysicalSurface Metal = SurfaceType9;
	constexpr EPhysicalSurface Glass = SurfaceType10;
	constexpr EPhysicalSurface Rubber = SurfaceType11;
	constexpr EPhysicalSurface Cloth = SurfaceType12;
	constexpr EPhysicalSurface Hay = SurfaceType13;
	constexpr EPhysicalSurface Foliage = SurfaceType14;
	constexpr EPhysicalSurface Paper = SurfaceType15;
	constexpr EPhysicalSurface Water = SurfaceType16;
	constexpr EPhysicalSurface Flesh = SurfaceType17;
	constexpr EPhysicalSurface Mud = SurfaceType18;
	constexpr EPhysicalSurface Gravel = SurfaceType19;
	constexpr EPhysicalSurface Leather = SurfaceType20;
}
