#pragma once

#include "BCLawTypes.h"

class FJsonObject;
class UBCDataSubsystem;
class UBCLawSubsystem;
struct FBCLawUnit;

/** Frank Hamer. He is patient: he reads your habits, waits where you always go, and closes the distance across the whole game. */
class FBCLawHunter
{
public:
	explicit FBCLawHunter(UBCLawSubsystem& InLaw) : Law(InLaw) {}

	void StartUp(UBCDataSubsystem& Data);
	/** Once a second. */
	void Tick(float DeltaTime);
	/** Every tick, for plans in motion. */
	void Run(float DeltaTime);
	/** The raid on Eastham, or anything else that makes the Governor send for him. */
	void Begin();
	void NoteCrime(const FBCOutlaw& Outlaw, const FBCCrimeSpec& Crime);
	void NoteCrossing(const FBCOutlaw& Outlaw);
	void NoteEscape(const FBCOutlaw& Outlaw);
	void NoteSighting();
	void NoteSleep(FBCOutlaw& Outlaw, FName LocationId);
	void NoteHurt();
	/** His men have recognised somebody. */
	void Tripped(FBCOutlaw& Outlaw, AActor& By, int32 UnitId);
	int32 GetStage() const { return Stage; }
	float GetCloseness() const { return Closeness; }
	FName GetExpectedPlace() const;
	void Save(FJsonObject& Root) const;
	void Load(const FJsonObject& Root);

private:
	struct FHabit
	{
		float Count = 0.f;
		double LastDay = -10.0;
	};
	struct FHabits
	{
		TMap<FName, FHabit> Places;
		/** 200 m squares of map driven through, by number: the same roads over and over stand out. */
		TMap<int32, float> Roads;
	};
	struct FHaunt
	{
		FName Id;
		FVector Location = FVector::ZeroVector;
	};
	enum class EMove : uint8 { None, Stakeout, Ambush, Raid };

	bool ShouldStart() const;
	void Add(float Amount);
	void Restage();
	float Pattern(const FHabits& Habits) const;
	FBCOutlaw* Quarry() const;
	void Study(FBCOutlaw& Outlaw, float DeltaTime);
	void Daily();
	void PlanMove();
	bool StartStakeout(FName Place, FBCOutlaw& Target);
	bool StartAmbush(FBCOutlaw& Target);
	bool StartRaid(FName Place, FBCOutlaw& Target);
	void MoveMade(EMove Move, double RestDays);
	void SpringAmbush();
	static bool TopPlace(const FHabits& Habits, FName& OutPlace, float& OutCount);
	static int32 SquareOf(const FVector& Where);
	void Hint(FName About, const TCHAR* First, const TCHAR* Second);

	UBCLawSubsystem& Law;
	bool bOn = false;
	int32 Stage = 0;
	float Closeness = 0.f;
	double WoundedUntilDay = 0.0;
	double NextMoveDay = 0.0;
	double CoolUntil = 0.0;
	double NextSighting = 0.0;
	bool bMetThem = false;
	double LastDay = -1.0;
	EMove LastMove = EMove::None;
	TMap<FName, FHabits> Files;
	TArray<FHaunt> Haunts;

	int32 WatchUnit = 0;
	bool bWatchHinted = false;
	int32 AmbushUnit = 0;
	FVector AmbushPoint = FVector::ZeroVector;
	FName AmbushTarget;
	float AmbushFor = 0.f;
	bool bAmbushHinted = false;
	TArray<int32> RaidUnits;
	FName RaidPlace;
	FName RaidTarget;
	float RaidFor = 0.f;
	bool bRaidHinted = false;
	bool bRaidSprung = false;
	float PlanIn = 5.f;
};
