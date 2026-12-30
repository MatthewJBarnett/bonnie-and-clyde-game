#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/**
 * The arithmetic of Ripples: districts, places, families and things that travel (docs/RIPPLES.md). No engine objects, no chance but the seed, whole game hours.
 * src/content/ripples/_web.js does the same sums in the same order and is what the simulation proves. Change both, then run `node src/content/ripples/_sim.mjs --parity`.
 */

enum class EBCRippleKind : uint8 { None, Rob, Bank, Fire, Kill, Mug, Car, Sold, Gift, Books, Free, Guard };
enum class EBCRippleStage : uint8 { Fine, Short, Owing, Gone, Settled, Bereaved, Kin, Lifted };
/** What a district is known for, and in this order what tipped it. */
enum class EBCRippleMood : uint8 { Fear, Need, Blood, Care, Glad, None };
enum class EBCRippleNeed : uint8 { Food, Fuel, Doctor, Guns, Count };

/** Numbers from the record "tuning" of ripples.json; explained there. */
struct FBCRippleTuning
{
	double Heal = 0.1, HealInsured = 0.17, Hit = 0.85, HitInsured = 0.55, Low = 0.25, LowDays = 5, Fresh = 0.62, OwnerMin = 60, OwnerMax = 120;
	double Bread = 0.1, Wage = 1.5, Friday = 0.62, Thin = 1.5, Savings = 0.42, CreditGives = 0.035, CreditCosts = 0.015, CreditFrom = 0.35, Relief = 0.03, ReliefBelow = 0.3, Mend = 0.035, Joy = 0.012;
	double Short = 0.62, Owing = 0.4, Gone = 0.24, Well = 0.85, Lifted = 1.15, LiftedEnds = 1.05, GoneAfter = 96, GoneMax = 2, DeadMax = 2, SettleMin = 300, SettleMax = 460, KinMin = 190, KinMax = 310, Quiet = 480;
	double InsuredFrom = 16104;
	double FearRob = 0.1, FearKill = 0.16, FearKeep = 0.86, FearHigh = 0.5, FearLow = 0.12, NeedHigh = 2;
	double BloodKill = 0.14, BloodKeep = 0.9, CareRob = 0.45, CareKeep = 0.965, CareTown = 0.08, CareTownKeep = 0.94, MoodHigh = 0.4, CareHigh = 0.22, MoodLow = 0.12, MoodPull = 1.6, HousePull = 2.2, TakePlace = 0.5, TakeTown = 0.35, TakeLeast = 0.3;
	double FirstMinutes = 30, PauseMin = 50, PauseMax = 100, WaitHours = 12, LinkHours = 1080;
	double FloorHours = 3, People = 3, StandMin = 72, StandMax = 144, StandFast = 4, RobEvery = 60, RobAfter = 36, DarkMost = 0.5, DarkHours = 12, PriceCap = 125;

	/** Name as in the data, lower or upper first letter. Null for a word nobody knows. */
	double* Find(const FString& Name);
};

struct FBCRippleWhen
{
	enum class EType : uint8 { Never, House, Trace, Owner, Fear, Need, Blood, Care };
	EType Type = EType::Never;
	/** House, trace or district; INDEX_NONE is any district. */
	int32 Index = INDEX_NONE;
	/** Bits of EBCRippleStage. */
	uint32 Stages = 0;
	/** From 0. */
	int32 Step = 0;
};

struct FBCRippleArea
{
	FName Id;
	FString Name;
	double MinRob = 0;
	TArray<int32> Places;
	/** By EBCRippleNeed. Own places first, then what is a few minutes away. */
	TArray<int32> Needs[static_cast<int32>(EBCRippleNeed::Count)];
};

struct FBCRipplePlace
{
	FName Id;
	int32 Area = INDEX_NONE;
	/** Dollars. */
	double Value = 0;
	bool bBank = false;
	bool bInsured = false;
	bool bPayroll = false;
	/** The resident who stands there, or none. */
	FName Keeper;
};

struct FBCRippleHouse
{
	FName Id;
	int32 Area = INDEX_NONE;
	FName Home;
	/** The one who works. */
	FString Earner;
	FString Job;
	int32 Work = INDEX_NONE;
	int32 Credit = INDEX_NONE;
	int32 Bank = INDEX_NONE;
	bool bThin = false;
};

/** "rob:dallas_pawn": what was done, and where or with what sort of thing. */
struct FBCRippleTrigger
{
	EBCRippleKind Kind = EBCRippleKind::None;
	FName Of;
};

struct FBCRippleTrace
{
	FName Id;
	TArray<FBCRippleTrigger> On;
	/** Hours after the deed. */
	TArray<int32> Steps;
};

struct FBCRippleReturn
{
	FName Id;
	FName Scene;
	FName Flag;
	FName Kind;
	FName Tone;
	double Link = 1;
	FBCRippleWhen When;
	int32 After = 0;
	TArray<FName> Near;
	FString Line;
};

struct FBCRippleSituation
{
	FName Id;
	FBCRippleWhen When;
	int32 Hours = 200;
	FString Headline;
	FString Body;
};

/** ripples.json as plain data. */
struct FBCRippleBook
{
	FBCRippleTuning Tuning;
	TArray<FBCRippleArea> Areas;
	TArray<FBCRipplePlace> Places;
	TArray<FBCRippleHouse> Houses;
	TArray<FBCRippleTrace> Traces;
	TArray<FBCRippleReturn> Returns;
	TArray<FBCRippleSituation> Situations;

	int32 FindPlace(FName Id) const { return Places.IndexOfByPredicate([Id](const FBCRipplePlace& Item) { return Item.Id == Id; }); }
};

/** Something that was done. */
struct FBCRippleAct
{
	EBCRippleKind Kind = EBCRippleKind::None;
	int32 Area = INDEX_NONE;
	int32 Place = INDEX_NONE;
	int32 House = INDEX_NONE;
	int32 Cents = 0;
	int32 Hour = 0;
	/** gun, wear, food. */
	FName Item;
	/** Somebody of residents.json: they have a successor of their own, no family of the web. */
	bool bNamed = false;
	/** They kept Place. */
	bool bKeeper = false;
	/** Done by somebody who is not of the crew: it empties the till, and never comes back to them. */
	bool bOthers = false;
	/** The id in the record of deeds; 0 for the next free number. */
	int32 Id = 0;
};

/** What the world has to do about it. */
struct FBCRippleOrder
{
	enum class EWhat : uint8 { House, Owner, Guards, Relief, News, Raise, Drop, Restore, Refill };
	EWhat What = EWhat::House;
	/** House, place, district, situation or return. */
	int32 Index = 0;
	/** Stage, number of the owner, or 1 and 0 for on and off. */
	int32 Value = 0;
};

/** A place as it is outside, for the floors. */
struct FBCRippleView
{
	bool bShut = false;
	/** Per cent of the ordinary price. */
	int32 Price = 100;
	/** Hour at which there is something in the safe again. */
	double Full = 0;
};

struct FBCRippleCause
{
	int32 Hour = 0;
	EBCRippleKind Kind = EBCRippleKind::None;
	int32 Place = INDEX_NONE;
	int32 Area = INDEX_NONE;
};

struct FBCRippleStand
{
	FName Who;
	int32 Area = INDEX_NONE;
	/** 1 for the one in standins.js, more for strangers after them. */
	int32 Generation = 1;
	int32 Due = 0;
};

class FBCRippleWeb
{
public:
	struct FPlaceState { double Cash = 1; int32 Owner = 0; int32 Low = 0; int32 Due = 0; int32 Cause = 0; int32 Hit = -1000; int32 Refill = -1000; double Care = 0; };
	struct FHouseState { double Purse = 1; EBCRippleStage Stage = EBCRippleStage::Fine; int32 Since = -1000; int32 Cause = 0; int32 Due = 0; bool bDied = false; };
	struct FTraceState { int32 Cause = 0; int32 Since = -1000; };
	struct FAreaState { double Fear = 0; bool bPeak = false; bool bNeed = false; int32 Robberies = 0; double Blood = 0; double Care = 0; bool bBloody = false; bool bCareful = false; int32 By[4] = { 0, 0, 0, 0 }; };
	struct FTest { bool bOk = false; int32 Cause = 0; int32 Since = 0; };

	void Start(const FBCRippleBook* InBook, uint32 InSeed);

	int32 Act(const FBCRippleAct& Deed);
	/** Four in the morning. */
	void Day(int32 Now);
	/** Near: metres from the players to the closest place of a return. */
	void Choose(int32 Now, TFunctionRef<double(int32)> Near);
	/** A scene is over. bMet: they stayed long enough to see what it was about. */
	void Returned(int32 Return, int32 Now, bool bMet, bool bMended, bool bWorse);
	/** Left: how many people with a name there still are in the district. */
	void Died(FName Who, int32 Now, int32 Area, int32 Left);
	/** View has one entry for each place and is changed as if the orders had been carried out. */
	void Floors(int32 Now, TArray<FBCRippleView>& View);
	FTest Test(const FBCRippleWhen& When) const;
	/** The family that the next stranger who is killed here belongs to; INDEX_NONE when it is somebody without a family in the web. */
	int32 FindVictim(int32 Area, int32 Id) const;
	/** 0 to 1: how much of the usual money still lies in the drawers and the safe. */
	double TakeOf(int32 Place) const;
	EBCRippleMood MoodOf(int32 Area, int32 Now) const;
	const FBCRippleStand* FindStand(FName Who) const { return Stands.FindByPredicate([Who](const FBCRippleStand& Item) { return Item.Who == Who; }); }

	static uint32 Hash(uint32 A, uint32 B);
	static double Unit(uint32 A, uint32 B) { return (Hash(A, B) % 10000u) / 10000.0; }

	const FBCRippleBook* Book = nullptr;
	uint32 Seed = 0;
	TArray<FPlaceState> Places;
	TArray<FHouseState> Houses;
	TArray<FTraceState> Traces;
	TArray<FAreaState> Areas;
	/** Hour at which each situation was last in the papers. */
	TArray<int32> Printed;
	/** Hour at which each return was met; INDEX_NONE for not yet. */
	TArray<int32> Used;
	TArray<FBCRippleStand> Stands;
	TMap<int32, FBCRippleCause> Causes;
	int32 NextId = 1;
	/** Minutes played, and when the next return may be chosen. */
	double Play = 0;
	double NextAt = 0;
	int32 Pending = INDEX_NONE;
	int32 PendingSince = 0;
	int32 PendingCause = 0;
	FName LastKind;
	FName LastTone;
	int32 LastCause = 0;
	TArray<FBCRippleOrder> Orders;
	/** Kept here for the subsystem: orders that could not be carried out in front of somebody. */
	TArray<FBCRippleOrder> Waiting;

private:
	void Say(FBCRippleOrder::EWhat What, int32 Index, int32 Value = 0);
	void Pinch(int32 House, double Amount, int32 Cause);
	void Help(int32 House, double Amount, int32 Cause, int32 Now);
	void Turn(int32 House, EBCRippleStage Stage, int32 Now, int32 Cause);
	int32 CountIn(int32 Area, uint32 Stages) const;
	int32 LatestIn(int32 Area) const;
	void PlanOwner(FPlaceState& Place, int32 Id, int32 Now) const;
};
