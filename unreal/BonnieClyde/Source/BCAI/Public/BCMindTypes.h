#pragma once

#include "CoreMinimal.h"

/**
 * What a mind is made of. Plain data, no engine objects: BCMindCore works on this alone, so it can be compiled and proved outside Unreal (tools/minds-check.sh).
 * Words, numbers and records come from Content/Data/minds.json (src/content/minds, format in _kit.js there). Money is in cents, time in total game hours, places in metres as in the data (x east, z south).
 */
namespace BCMind
{
	enum class EWant : uint8 { Cash, Have, Tally, Case, Crew, Cool, Even, Took, Sold, Warned, Paid, Gone, None };
	enum class EKnow : uint8 { Till, Job, Shut, Crook, Sought, Rich, Seen, Killer };
	enum class EState : uint8 { Free, Jail, Dead, Gone, Waiting };
	enum class ESide : uint8 { Citizen, Crook, Fence, Law };
	enum class EWho : uint8 { All, Job, Crook, Law, Fence, Gambler, Killer, Corn, Numbers, Forger };
	enum class EAt : uint8 { Work, Haunt, Home, Town, Who, Love, Away, Types };
	enum class EWhen : uint8 { Any, Day, Evening, Night };
	enum class EDo : uint8
	{
		Gain, Straight, Contest, Lift, Con, Strip, Dice, Borrow, Route, Book, Envelope, Trade, Buy, Steal, Scout, Recruit, Hide, Court, Person, Votes, Ink, Clue, Patrol, Column, Feed,
		Peace, Beat, Shoot, Inform, Warn, Repay, Ambush, Leave, Rob, Hijack, Shift
	};
	/** Why the present plan is the present plan. */
	enum class EWhy : uint8 { Ambition, Need, Heat, Even, Took, Sold, Warned, Paid, Cool };
	enum ETrait : int32 { Nerve, Greed, Conscience, Warmth, Pride, Patience, Talk, TraitCount };
	enum ESkill : int32 { Hands, Guns, Wheels, Charm, SkillCount };
	/** Bits of FMind::Has, in the order of HAVE in _engine.mjs. */
	enum EThing : int32 { Gun = 1, Car = 2, Motor = 4, Truck = 8, Still = 16, Tools = 32, Ring = 64, Stall = 128, Store = 256, Land = 512 };

	struct FWant
	{
		EWant T = EWant::None;
		FName K;
		int32 N = 1;
		FName Who;
	};

	/** What happens to people and changes what they want, the weaker first. */
	enum class EMood : uint8 { None, Poor, Rich, Age, Jail, Wed, Fright, Grief };
	/** Whom an ambition suits. */
	enum class ESort : uint8 { Own, Money, Give, Stage, Crook };

	/** One thing somebody can do. */
	struct FMethod
	{
		FName Id;
		FWant Gives;
		EWho Who = EWho::All;
		EAt At = EAt::Types;
		TArray<FName> Types;
		/** 1: only a place they have looked over. 2: goes to look one over. */
		int32 Aim = 0;
		double Hours = 1.0;
		EWhen When = EWhen::Any;
		int32 Lo = 1;
		int32 Hi = 1;
		int32 Cost = 0;
		double Risk = 0.0;
		double Bad = 0.0;
		double Wrong = 0.0;
		double Low = 0.0;
		int32 Skill = -1;
		double Min = 0.0;
		TArray<FWant> Needs;
		EDo Do = EDo::Gain;
		FName Look;
		bool bCrew = false;
		bool bOnce = false;
		double Gap = 0.0;
		FName Tale;
		// Worked out
		uint32 Hash = 0;
		TArray<int32> Places;
	};

	struct FAmbition
	{
		FName Id;
		double Drive = 0.5;
		ESort Sort = ESort::Own;
		/** Comes only from its own chapter or as a sequel, never out of the blue. */
		bool bLate = false;
		TArray<FName> Then;
		TArray<FWant> Steps;
		FString Say;
		FString Tell;
		FString Win;
		FString Lose;
	};

	struct FTale
	{
		int32 Weight = 10;
		/** One of these. */
		TArray<FString> Texts;
	};

	/** A place as minds see it. */
	struct FPlace
	{
		FName Id;
		FString Name;
		/** In the middle of a sentence, with its article. */
		FString Said;
		FName Type;
		FName Town;
		double X = 0.0;
		double Z = 0.0;
		int32 Cash = 0;
		int32 Cap = 0;
		int32 Fill = 0;
		double Guard = 0.0;
		double GuardUntil = -1.0;
		double ShutUntil = -1.0;
		double Last = -1.0e9;
		/** Who is known to have robbed it last; none when nobody knows. */
		FName LastBy;
		/** The player who really did it, until word of it is out. Nobody asks for this but PlayerKnown. */
		FName By;
		int32 Times = 0;
		struct FHere { int32 Mind; double Hours; };
		TArray<FHere> Here;
	};

	/** Something somebody believes. It may be old, second hand or wrong. */
	struct FBelief
	{
		EKnow K = EKnow::Till;
		/** A place, or a person. */
		FName About;
		FName Who;
		int32 Val = 0;
		double Sure = 0.0;
		/** From whom: a mind, "paper", or none for their own eyes. */
		FName From;
		double At = 0.0;
	};

	constexpr int32 AllCount = static_cast<int32>(TraitCount) + static_cast<int32>(SkillCount);

	struct FFeeling { FName Id; double V = 0.0; };
	struct FTally { FName K; int32 N = 0; };
	struct FChapter { int32 Ambition = 0; double Hours = 0.0; };
	struct FTry { int32 Method = 0; double N = 0.0; double Bad = 0.0; double Last = 0.0; };
	struct FDebt { FName Who; int32 Cents = 0; double Due = 0.0; };
	struct FUrge { EWant K = EWant::Even; FName Who; double Worth = 0.0; double Until = 0.0; };
	struct FStep { int32 Method = 0; int32 Place = -1; int32 N = 1; FName Who; FWant W; };
	/** One line of a life story. */
	struct FEntry { double Hours = 0.0; FName Id; FString Other; FName Place; int32 M = 0; int32 Weight = 0; FName Ambition; int32 Extra = 0; };
	struct FNews { int32 Id = 0; double At = 0.0; FName Kind; FName Who; FName Place; int32 M = 0; FString Dead; bool bOut = false; };

	/** How somebody new is described, before the seed has made them a little different every time. */
	struct FSeed
	{
		FName Id;
		FString Name;
		FName Look;
		int32 Age = 30;
		bool bFemale = false;
		FName HomePlace;
		double HomeX = 0.0;
		double HomeZ = 0.0;
		FName Haunt;
		FName Job;
		ESide Side = ESide::Citizen;
		double Traits[TraitCount] = {};
		double Skills[SkillCount] = {};
		int32 Cash = 0;
		FName Ambition;
		TArray<FName> Crew;
		TArray<FFeeling> Feel;
		TArray<FTally> Tally;
		int32 Has = 0;
		FName Love;
		FString Lost;
		int32 Mouths = 0;
		int32 Day = 0;
		bool bWing = false;
		bool bBound = false;
		/** A mission that is not over yet needs them free, honest and in town. */
		bool bNeeded = false;
		bool bResident = false;
		/** 0 written, 1 arrived later with an invented name, 2 a stranger a player has dealt with, 3 has taken the place of a dead resident. */
		int32 Made = 0;
		FString Bio;
	};

	struct FMind
	{
		int32 Index = 0;
		FName Id;
		FString Name;
		FName Look;
		bool bFemale = false;
		int32 Age = 30;
		uint32 Seed = 0;
		uint32 Rolls = 0;
		ESide Side = ESide::Citizen;
		/** Home, and where they are or are going, in metres. */
		double X = 0.0, Z = 0.0, PX = 0.0, PZ = 0.0, FromX = 0.0, FromZ = 0.0;
		int32 Home = 0;
		FName Town;
		int32 Haunt = -1;
		int32 Job = -1;
		double T[TraitCount] = {};
		double S[SkillCount] = {};
		int32 Cash = 0;
		int32 Has = 0;
		TArray<FTally> Tally;
		TArray<FFeeling> Feel;
		/** As the content has it, so that only what changed is saved. */
		TArray<FFeeling> FeltFirst;
		/** Traits, then skills, as this game began for them; for the same reason. */
		double First[int32(TraitCount) + int32(SkillCount)] = {};
		TArray<FBelief> Known;
		TArray<FTry> Tries;
		TArray<FName> Crew;
		TArray<FUrge> Urges;
		TArray<FDebt> Owes;
		TArray<FStep> Plan;
		TArray<FEntry> Log;
		int32 Ambition = 0;
		int32 Step = 0;
		int32 Stall = 0;
		/** Since when they have got nowhere, or the last milestone. */
		double Since = 0.0;
		/** Goals they have had, and when each was over. */
		TArray<FChapter> Did;
		/** What has happened to them and has not found its goal yet. */
		EMood Mood = EMood::None;
		/** A quiet season lasts until then. */
		double RestUntil = 0.0;
		/** Days in a row, more or less, without a dollar. */
		int32 Poor = 0;
		/** Birthday, day of the game's year. */
		int32 Born = 0;
		FName Love;
		FName Spouse;
		FString Lost;
		FName Killer;
		FName Foe;
		FName Ally;
		double AllyUntil = 0.0;
		bool bBlood = false;
		int32 Mouths = 0;
		bool bWing = false;
		bool bBound = false;
		bool bNeeded = false;
		/** Gone, and on the road home at this hour. 0: for good. */
		double BackAt = 0.0;
		/** Whose place they took, for stand-ins. */
		FName Of;
		bool bResident = false;
		int32 Made = 0;
		bool bBornCrook = false;
		double Heat = 0.0;
		bool bNamed = false;
		EState State = EState::Free;
		int32 FromDay = 0;
		double JailUntil = 0.0;
		/** Index of the place they are at or on the way to; -1 is home. */
		int32 At = -1;
		double Start = 0.0, Arrive = 0.0, Until = 0.0;
		/** 0 at rest, 1 busy with Plan[0], 2 among people for the evening. */
		int32 Go = 0;
		FName Lead;
		int32 Day = 0;
		bool bFlush = false;
		int32 Gain = 0;
		int32 Plans = 0;
		FWant Want;
		EWhy Why = EWhy::Ambition;
		/** What the plan costs them in their own eyes, -1 when they saw no way; and the way they did not take. */
		double Cost = -1.0;
		int32 Second = -1;
		double QuietUntil = 0.0;
		/** Has a body near players at the moment: nothing violent is settled by a roll then. Not saved. */
		bool bLive = false;
		FString Bio;
	};

	BCAI_API uint32 HashOf(uint32 A, uint32 B = 0x9E3779B9u);
	BCAI_API double Hash01(uint32 A, uint32 B);
	/** The same for a word on every machine and in _engine.mjs. */
	BCAI_API uint32 HashWord(const FString& Word);
	/** "tally:votes:25" and so on. None when it is not one. */
	BCAI_API FWant ParseWant(const FString& Text);
	BCAI_API int32 ThingBit(FName Thing);
	BCAI_API bool ParseDo(const FString& Text, EDo& Out);
	BCAI_API EWho ParseWho(const FString& Text);
	BCAI_API int32 SkillIndex(const FString& Text);
	BCAI_API const TCHAR* WhyName(EWhy Why);
	BCAI_API const TCHAR* MoodName(EMood Mood);
	BCAI_API EMood ParseMood(const FString& Text);
	BCAI_API ESort ParseSort(const FString& Text);
	BCAI_API FString Money(int32 Cents);
}
