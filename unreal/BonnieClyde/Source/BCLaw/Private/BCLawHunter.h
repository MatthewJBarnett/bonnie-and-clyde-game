#pragma once

#include "BCLawTypes.h"
#include "Interfaces/BCWordInterface.h"

class FJsonObject;
class UBCDataSubsystem;
class UBCLawSubsystem;
struct FBCLawUnit;

/**
 * Frank Hamer. He knows what lies on the desks of the offices he visits, and nothing else: he reads it, counts where, when, in what and from which bed, and sits down where he thinks somebody goes next.
 * A false paper misleads him like anybody. Numbers: "hamer" in src/content/legend/rules.js, the same as in tools/legend-sim.mjs.
 */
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
		TMap<FName, float> Towns;
		TMap<FName, float> Cars;
		/** 0 mornings, 1 afternoons, 2 evenings, 3 nights. */
		TMap<FName, float> Parts;
	};
	/** He has made up his mind: this town, this part of the day, these days. True whether or not anybody comes. */
	struct FWait
	{
		FName Target;
		FName Town;
		int32 Part = 0;
		double From = 0.0;
		double To = 0.0;
		bool bHome = false;
		bool bElsewhere = false;
		bool bOn = false;
	};
	struct FHaunt
	{
		FName Id;
		FName Type;
		FVector Location = FVector::ZeroVector;
	};
	enum class EMove : uint8 { None, Stakeout, Ambush, Raid };

	bool ShouldStart() const;
	void Add(float Amount);
	void Restage();
	float Pattern(const FHabits& Habits) const;
	FBCOutlaw* Quarry() const;
	/** The next office, its file, and what is new in it. */
	void ReadFiles();
	void Weigh(const FBCWordNote& Note);
	static void Count(TMap<FName, float>& Tally, FName Key, float Weight, float Keep);
	static FName TopOf(const TMap<FName, float>& Tally);
	/** 0 to 1: how sure he is that the most frequent one is the next one. */
	float SureOf(const TMap<FName, float>& Tally, float Chance) const;
	void Scale(FName Id, float Share);
	void SitDown();
	void GetUp();
	void WriteNotebook();
	void Jot(const TCHAR* Topic, FName About, int32 Part = 0);
	/** The place the wait is about: a bed he has on paper, or the middle of the town. */
	const FHaunt* SpotOf(const FWait& Plan, const FHabits& Habits) const;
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
	TMap<FName, FVector> TownPlaces;
	TSet<int32> Read;
	double LastRead = -1.0;
	double LastHome = -100.0;
	FWait Wait;
	FName Lodging;
	TArray<FBCWordLine> Pages;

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
