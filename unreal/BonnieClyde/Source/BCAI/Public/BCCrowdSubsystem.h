#pragma once

#include "BCAITypes.h"
#include "BCLaneGraph.h"
#include "InstanceDataTypes.h"
#include "Mass/EntityHandle.h"
#include "MassEntityQuery.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCCrowdSubsystem.generated.h"

class ABCNPCCharacter;
class UBCAIWorldComponent;
class UBCPopulationAsset;
class UInstancedSkinnedMeshComponent;
class UInstancedStaticMeshComponent;

enum class EBCRoutine : uint8 { Worker, Shopper, Homebody, NightOwl, Loafer };

/** Somebody who lives in the crowd. The same on every machine. */
struct FBCResident
{
	uint32 Seed = 0;
	int32 Town = 0;
	int32 Look = 0;
	EBCRoutine Routine = EBCRoutine::Worker;
	/** Seconds between setting out, and where in that rhythm this person started. */
	float Period = 300.f;
	float Phase = 0.f;
	float WalkSpeed = 135.f;
	/** Walks beside this person, or none. */
	int32 Friend = INDEX_NONE;
	/** Where this person likes to stay, and nobody else does; index into GetSpots(), or none. */
	int32 Spot = INDEX_NONE;
	/** Doors within reach of home. */
	TArray<int32, TInlineAllocator<10>> Doors;
};

/** One walk from a door to another. Cheap to look up at any time in it. */
struct FBCTrip
{
	int32 Cycle = MIN_int32;
	bool bOut = false;
	FBCPath Path;
	float Start = 0.f;	// server time of leaving the first door
	float Speed = 135.f;
	float PauseAt = 0.f;
	float PauseFor = 0.f;
	/** The place where they stay in the pause, or none: somewhere on the way. */
	int32 Spot = INDEX_NONE;
	int32 ScareRevision = -1;
	/** Server time the person noticed the shooting; negative when calm. */
	float ScareTime = -1.f;
	float ScareDistance = 0.f;
	float ScareSpeed = 0.f;	// negative runs back
	float ScareLook = 0.f;	// seconds of staring instead of running
};

struct FBCCrowdSample
{
	FVector Position = FVector::ZeroVector;
	float Yaw = 0.f;
	float Speed = 0.f;
	uint8 Clip = 0;
	/** Of SitDown: 0 stands, 1 sits. */
	float Share = 0.f;
	bool bVisible = false;
	bool bPanicked = false;
	/** Staying there now, or none. */
	int32 Spot = INDEX_NONE;
	/** cm to the door at which this walk ends. */
	float ToEnd = 0.f;
};

/**
 * Hundreds of passers-by at no network cost: each one's place is a function of server time, a seed, the town's shared activity and the shared
 * list of scares, so every machine sees the same street, late joiners included. The server makes the ones near players real.
 */
UCLASS()
class BCAI_API UBCCrowdSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Server time, without the small jumps of the raw value. */
	float GetTime() const { return static_cast<float>(Time); }

	const FBCResident* GetResident(int32 Person) const { return Residents.IsValidIndex(Person) ? &Residents[Person] : nullptr; }
	/** Where the plan has this person now. */
	bool Evaluate(int32 Person, float AtTime, FBCCrowdSample& Out);
	/** Seconds until somebody who stays somewhere walks on. */
	float GetStayLeft(int32 Person) const;
	/** Server time at which the current walk of this person is over. */
	float GetTripEnd(int32 Person) const;
	/** Everybody who should be seen on this computer has a figure. */
	bool IsDrawn() const { return bDrawn; }
	/** The doors of the walk this person is on. False while they are indoors. */
	bool GetTripEnds(int32 Person, FVector& OutFrom, FVector& OutTo) const;

	int32 Count(const FVector& Position, float Radius) const;
	/** Passers-by within reach, nearest first. Server. */
	void FindNear(const FVector& Position, float Radius, TArray<int32>& OutPeople) const;
	bool GetMotion(int32 Person, FVector& OutPosition, FVector& OutVelocity) const;

	// Server.
	ABCNPCCharacter* Promote(int32 Person);
	APawn* PromoteOnRay(const FVector& Start, const FVector& End, float Radius);
	/** Any machine. The first figure on a line, or INDEX_NONE. */
	int32 FindOnRay(const FVector& Start, const FVector& End, float Radius, FVector& OutPoint, const TArray<int32>& Without = TArray<int32>()) const;
	void PromoteInRadius(const FVector& Position, float Radius, int32 Max, TArray<APawn*>& OutPeople);
	void Demote(ABCNPCCharacter* Character);
	/** Would walk on as a passer-by from the same place, so nobody can notice the change. */
	bool CanHandOver(const ABCNPCCharacter* Character);
	/** The person will not be on the street for this long. */
	void SendAway(int32 Person, float Seconds);
	/** See IBCAIService. */
	void KeepPictureFree(const FVector& From, const FVector& To, float Width, float Seconds);
	void Frighten(const FVector& Position, float Radius, float Severity);
	void SetWeather(float InRain, float InDust, float InCold) { Rain = InRain; Dust = InDust; Cold = InCold; }
	float GetActivityWanted(int32 Town, float Hour) const;

private:
	void Populate();
	void AddResidents(int32 Town, int32 Count);
	void WriteStreets();
	void PlanTrips(float Budget);
	void PlanTrip(int32 Person, int32 Cycle);
	/** By way of the place where this person likes to stay. False when that does not fit into the time, or the hour. */
	bool PlanStay(int32 Person, const FBCResident& Leader, int32 Cycle, int32 From, int32 To, float Hour, float WaitBefore);
	int32 PickDoor(const FBCResident& Resident, int32 Cycle, float Hour) const;
	void ApplyScares(FBCTrip& Trip, const FBCResident& Resident, int32 Person);
	bool EvaluateTrip(const FBCTrip& Trip, const FBCResident& Resident, float AtTime, FBCCrowdSample& Out) const;
	void MoveEntities(float DeltaTime);
	void UpdateGrid();
	void UpdatePromotions();
	void RefreshHidden();
	/** BCSight's rule for one person: who would step out of nothing waits until nobody looks, who would vanish stands at the door until then. */
	void MindEyes(int32 Person, bool bWasVisible, const FVector& Before, float YawBefore, FBCCrowdSample& Sample);
	/** A friend's computer shows somebody whom the host may not show to its own player. */
	bool HasFriends() const;
	void UpdateVisuals(float DeltaTime);
	void EnsureVisuals();
	void RemoveInstance(int32 Person);
	/** Instanced meshes for the clothes of this resident. */
	/** INDEX_NONE when it does not exist yet and may not be made now. */
	int32 FindBatch(const FBCResident& Resident, bool bMake);
	/** FindBatch is looking for somebody's clothes for somebody else. */
	bool bBorrowing = false;
	int32 PickLook(uint32 Seed, int32 Town, bool bFemale) const;
	bool IsServer() const;

	struct FInstance
	{
		int32 Batch = INDEX_NONE;
		/** One per piece of clothing. */
		TArray<FPrimitiveInstanceId, TInlineAllocator<6>> Pieces;
		/** Slot in the stand-in mesh. */
		int32 Slot = INDEX_NONE;
		uint8 Clip = 255;
		/** Where it was put last: who stays is not moved again. */
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
	};
	struct FBatch
	{
		int32 Look = INDEX_NONE;
		int32 Mesh = 0;
		TArray<TWeakObjectPtr<UInstancedSkinnedMeshComponent>> Skinned;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Static;
		float Yaw = 0.f;
		/** Clips in the banks. */
		int32 Clips = 5;
		/** Unused slots of the stand-in mesh. */
		TArray<int32> Free;
	};

	UPROPERTY() TObjectPtr<UBCPopulationAsset> Population;
	/** Local, never replicated. Holds the instanced people. */
	UPROPERTY() TObjectPtr<AActor> VisualActor;

	TArray<FBCResident> Residents;
	TArray<FBCTrip> Trips;
	TArray<FMassEntityHandle> Entities;
	/** Copies of the entity state for lookups by person. */
	TArray<FBCCrowdSample> Current;
	/** Crowd time at which each person was last worked out: those far from every player only now and then. */
	TArray<float> WorkedOutAt;
	TArray<FInstance> Instances;
	TArray<FBatch> Batches;
	TMap<FIntPoint, int32> BatchOf;
	TBitArray<> Hidden;
	TArray<float> HideAt;
	/** Not shown yet, because they would appear before somebody's eyes. */
	TBitArray<> Veiled;
	/** Was a full character until now, and walks on from there: nothing appears. */
	TBitArray<> Welcome;
	/** Where the full characters of these people were last. */
	TMap<int32, FVector> RealAt;
	/** At the end of their walk, but somebody is looking: the way they face while they stand there. */
	TMap<int32, float> Lingering;
	/** When to look again who sees them. */
	TArray<float> NextLook;
	/** Everybody has been given a first walk. */
	bool bFirstRound = false;
	TMap<FIntPoint, TArray<int32>> Grid;
	TSharedPtr<FMassEntityQuery> Query;

	double Time = 0.0;
	bool bTimeKnown = false;
	bool bPopulated = false;
	bool bChecksumChecked = false;
	int32 PlanCursor = 0;
	int32 LastEpoch = MIN_int32;
	/** Hour and time of the last look at the clock, to notice when it was put forward. */
	float LastHour = -1.f;
	double LastHourTime = 0.0;
	uint8 StreetsTurn = 0;
	/** Until then everybody may appear in sight: the clock has just jumped. */
	float TurnedUntil = -1.f;
	bool bDrawn = false;
	/** The clock has jumped: the street changes at this time, when the picture is black. */
	double TurnAt = -1.0;
	uint32 Frame = 0;
	float GridTimer = 0.f;
	float PromoteTimer = 0.f;
	float Rain = 0.f;
	float Dust = 0.f;
	float Cold = 0.f;
	/** Fear left by violence, by town; fades over some minutes. */
	TArray<float> Fear;
};
