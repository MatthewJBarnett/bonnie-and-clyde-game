#pragma once

#include "BCLawTypes.h"

class ABCLawRoadblock;
class UBCLawSubsystem;
struct FBCLawMan;
struct FBCRoadHit;

enum class EBCUnitState : uint8
{
	/** On the way, not in the world yet. */
	EnRoute,
	Chase,
	/** At a roadblock or a post. */
	Hold,
	Stakeout,
	/** Looking into a report that named nobody. */
	Investigate,
	/** Hamer's plans steer it. */
	Script,
	Leave
};

enum class EBCDriveMode : uint8
{
	None,
	Road,
	Direct,
	Halt
};

/** The thoughts of one police driver. */
struct FBCDriveMind
{
	EBCDriveMode Mode = EBCDriveMode::None;
	TArray<FVector> Path;
	int32 PathIndex = 0;
	FVector PathGoal = FVector::ZeroVector;
	double PathTime = -100.0;
	float Push = 0.f;
	float Bias = 0.f;
	/** m/s that the feelers allow. */
	float Cap = 99.f;
	int32 FeelTurn = 0;
	float StuckFor = 0.f;
	float ReverseFor = 0.f;
	float ReverseSteer = 0.f;
	float Jams = 0.f;
	float Cooldown = 0.f;
	float RamFor = 0.f;
	float BlockFor = 0.f;
	float StillFor = 0.f;
};

/** A carload of lawmen. */
struct FBCLawUnit
{
	int32 Id = 0;
	EBCLawAgency Agency = EBCLawAgency::Marshal;
	EBCUnitState State = EBCUnitState::Chase;
	/** Outlaw this carload was sent after. It may switch to a nearer one. */
	FName TargetId;
	FName Region;
	TWeakObjectPtr<AActor> Car;
	TArray<TSharedPtr<FBCLawMan>> Men;
	/** Place in the chase: 0 presses, 1 pulls alongside, 2 gets in front, the rest hang back. */
	int32 Slot = 0;
	FBCDriveMind Mind;
	FVector Post = FVector::ZeroVector;
	float PostYaw = 0.f;
	double Born = 0.0;
	double ArriveAt = 0.0;
	double Until = 0.0;
	float InState = 0.f;
	float FarFor = 0.f;
	float MountFor = 0.f;
	bool bSawTarget = false;
	bool bHasBeat = false;
	FVector Beat = FVector::ZeroVector;
	float BeatFor = 0.f;
	TWeakObjectPtr<ABCLawRoadblock> Roadblock;
	/** Drives and stops without orders from the director. */
	bool bQuiet = false;

	bool IsLocal() const { return BCLawTables::GetAgency(Agency).bStopsAtLine; }
};

struct FBCUnitOrder
{
	EBCLawAgency Agency = EBCLawAgency::Marshal;
	EBCUnitState State = EBCUnitState::Chase;
	FName TargetId;
	FVector Location = FVector::ZeroVector;
	float Yaw = 0.f;
	int32 Men = 0;
	bool bCar = true;
	bool bOnFoot = false;
	/** Hamer leads this one himself. */
	bool bHamer = false;
	/** Lamps out. */
	bool bDark = false;
	/** None for the usual car of the agency. */
	FName CarModel;
	TArray<FString> Names;
};

/** Decides who comes, from where, and what each carload does. */
class FBCLawDirector
{
public:
	explicit FBCLawDirector(UBCLawSubsystem& InLaw) : Law(InLaw) {}

	void Tick(float DeltaTime);
	void Reset();
	TArray<TSharedPtr<FBCLawUnit>>& GetUnits() { return Units; }
	FBCLawUnit* FindUnit(int32 Id) const;
	/** Null when this is not one of the law system's own men. */
	FBCLawMan* FindMan(const AActor* Body) const;
	/** Puts a carload in the world at once. */
	FBCLawUnit* Spawn(const FBCUnitOrder& Order);
	/** Finds a hidden road point near somebody and spawns there. */
	FBCLawUnit* SpawnNear(EBCLawAgency Agency, const FVector& Around, float Metres, const FVector* Prefer, const FBCUnitOrder* Extra);
	/** One local car to look into a report without a name. */
	void Investigate(const FVector& Where, float DelaySeconds);
	bool PlaceRoadblock(const FBCRoadHit& Where, EBCLawAgency Agency, bool bNails, FName TargetId);
	void StandDown(FName TargetId);
	/** Local and state police pull up at the line. */
	void StateLine(const FBCOutlaw& Outlaw, FName From);
	void Remove(FBCLawUnit& Unit);
	FVector PlaceOf(const FBCLawUnit& Unit) const;
	static bool IsAlive(const FBCLawUnit& Unit);
	/** Somebody has been sent for this one and is still on the way or there. */
	bool IsComing(FName TargetId) const;
	int32 CountMen() const;
	int32 CountCars() const;
	bool OfficersNear(const FVector& Where, float Metres) const;
	void GetOutOfCar(FBCLawUnit& Unit, bool bDriverStays);
	bool DriveRoad(FBCLawUnit& Unit, const FVector& Goal, float Speed, float DeltaTime, float ArriveMetres);
	void DriveHalt(FBCLawUnit& Unit);

private:
	void Staff();
	/** Whoever stands there with the hands up, or in full view of a wanted poster, does not wait for ever: when no road brings anybody, two men come on foot. */
	void SeeToIt(float DeltaTime);
	void PlanRoadblocks();
	void DealSlots();
	void Tidy(float DeltaTime);
	void Run(FBCLawUnit& Unit, float DeltaTime);
	void Arrive(FBCLawUnit& Unit);
	void Pursue(FBCLawUnit& Unit, FBCOutlaw& Target, float DeltaTime);
	void Patrol(FBCLawUnit& Unit, FBCOutlaw& Target, float DeltaTime);
	void GoHome(FBCLawUnit& Unit, float DeltaTime);
	void Feel(FBCLawUnit& Unit, const AActor* TargetCar);
	void SteerTo(FBCLawUnit& Unit, const FVector& Goal, float Wanted, float DeltaTime);
	bool FindSpawnRoad(const FVector& Around, float Metres, const FVector* Prefer, FBCRoadHit& Out, float Unseen = 95.f) const;
	bool Populate(FBCLawUnit& Unit, const FBCUnitOrder& Order);
	void LiftRoadblock(ABCLawRoadblock* Block);
	FBCLawMan* DriverOf(const FBCLawUnit& Unit) const;

	UBCLawSubsystem& Law;
	TArray<TSharedPtr<FBCLawUnit>> Units;
	struct FBlock
	{
		TWeakObjectPtr<ABCLawRoadblock> Actor;
		double Born = 0.0;
		bool bPassed = false;
	};
	TArray<FBlock> Blocks;
	int32 NextId = 1;
	float ThinkIn = 0.f;
	float MenIn = 0.f;
};
