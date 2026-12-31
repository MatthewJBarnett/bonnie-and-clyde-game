#pragma once

#include "BCWeaponTypes.h"
#include "Engine/HitResult.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCCombatSubsystem.generated.h"

class ACharacter;
class UBCCombatComponent;

/** Joints used to build the hit shapes of a person. */
namespace BCJoint
{
	enum Type : uint8
	{
		HeadTop, Neck, Chest, Pelvis,
		ShoulderL, ElbowL, HandL, ShoulderR, ElbowR, HandR,
		HipL, KneeL, FootL, HipR, KneeR, FootR,
		Count
	};
}

/** Where a body was at one moment. */
struct FBCPose
{
	double Time = 0.0;
	FVector Center = FVector::ZeroVector;
	FVector3f Joints[BCJoint::Count];
};

/** Where a car was at one moment. */
struct FBCRigidFrame
{
	double Time = 0.0;
	FTransform Transform;
};

struct FBCPersonHit
{
	UBCCombatComponent* Person = nullptr;
	FVector Location = FVector::ZeroVector;
	EBCBodyPart Part = EBCBodyPart::Torso;
	FName Bone;
	float Distance = 0.f;
};

/**
 * Knows every person who can fight, gives them their components, and remembers where people and cars were for the last third of a second,
 * so that the server can judge a shot by what the shooter saw. Runs on every machine; only the server keeps history.
 */
UCLASS()
class BCCOMBAT_API UBCCombatSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Oldest view of the world a shot may be judged by. */
	static constexpr double MaxRewind = 0.35;
	/** Seconds that a guest sees cars, and who sits in them, later than people on foot: InterpolationDelay of the cars less the 0.05 of ViewTime. */
	static constexpr double CarsSeenLater = 0.05;

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Register(UBCCombatComponent* Person);
	void Unregister(UBCCombatComponent* Person);
	const TArray<TWeakObjectPtr<UBCCombatComponent>>& GetPeople() const { return People; }
	void GatherPeople(const FVector& Location, float Radius, TArray<UBCCombatComponent*>& Out) const;

	/** Server: the ability system and combat component, now instead of on the next tick. */
	UBCCombatComponent* Equip(ACharacter* Character);

	/** Seconds on the clock all machines share. */
	double GetServerTime() const;

	/** Time below zero means the present. PathPoint is the hit in the shooter's view of the world; Hit is where that is now. */
	/** The second net, for a few metres: whoever has their capsule in the line is hit in the body, even if the line passes between arm and chest or the bones are not where they should be. */
	bool TraceNear(const FVector& Start, const FVector& End, float Extra, const TArray<AActor*>& Ignore, FBCPersonHit& Hit) const;
	bool TraceSolid(const FVector& Start, const FVector& End, double Time, const TArray<AActor*>& Ignore, FHitResult& Hit, FVector& PathPoint) const;
	/** bFallen: the dead as well. Bullets strike them, eyes and orders pass over them. */
	bool TracePeople(const FVector& Start, const FVector& End, double Time, const TArray<AActor*>& Ignore, FBCPersonHit& Hit, bool bFallen = false) const;
	/** Middle of the chest at that time. */
	FVector GetChest(const UBCCombatComponent* Person, double Time) const;

private:
	void OnActorSpawned(AActor* Actor);
	void Consider(AActor* Actor);
	bool FindPose(const UBCCombatComponent* Person, double Time, FBCPose& Out) const;
	bool FindRigid(const AActor* Actor, double Time, FTransform& Out) const;

	TArray<TWeakObjectPtr<UBCCombatComponent>> People;
	TArray<TWeakObjectPtr<AActor>> Waiting;
	TMap<TWeakObjectPtr<AActor>, TArray<FBCRigidFrame>> Rigid;
	TMap<TWeakObjectPtr<const UBCCombatComponent>, TArray<FBCPose>> Poses;
	/** Who is near enough to a guest to be shot at; looked at four times a second. */
	TSet<TWeakObjectPtr<UBCCombatComponent>> Watched;
	FDelegateHandle SpawnHandle;
	double NextRecord = 0.0;
	double NextTidy = 0.0;
};
