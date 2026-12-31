#pragma once

#include "BCMindTypes.h"
#include "Templates/Function.h"
#include "Templates/UniquePtr.h"

namespace BCMind
{
	/** Everything minds.json holds that rules use. Lines to speak stay in BCMindTalk. */
	struct FContent
	{
		TArray<FMethod> Methods;
		TArray<FAmbition> Ambitions;
		TMap<FName, FTale> Tales;
		/** Ambitions that may follow from something that happened, by EMood. */
		TArray<FName> Chapters[8];
	};

	/**
	 * People who want something: they choose, plan, act, fail and hear of each other, in game hours, whether or not anybody is near.
	 * The same rules as src/content/minds/_engine.mjs, function by function and roll by roll; change both together. Knows nothing of the engine: UBCMindSubsystem is the go-between.
	 * Deterministic: the same seed and the same calls give the same lives.
	 */
	class BCAI_API FCore
	{
	public:
		FCore() = default;
		FCore(const FCore&) = delete;
		FCore& operator=(const FCore&) = delete;

		/** Places first, then people in a fixed order, then FinishSetup. */
		void Init(uint32 InSeed, const FContent* InContent, double Hours);
		void AddPlace(FName Id, const FString& Name, FName Type, double X, double Z, const FString& Said = FString());
		void PlacesDone();
		FMind& Add(const FSeed& Seed);
		void FinishSetup();

		/** Lives until this hour. MaxTurns bounds the work of one call; false when there is more to do. */
		bool Run(double ToHours, int32 MaxTurns = MAX_int32);

		// ---- What the game knows better. All may stay empty.
		/** A mission, or the plan on a player's table, needs this place. */
		TFunction<bool(FName Place)> IsHeld;
		/** Something is to be done with a player: propose, inform, ambush, warn, beat. 1 it worked, 0 it did not, -1 it cannot happen now. */
		TFunction<int32(const FMind& Mind, FName What, FName CastId)> MeetPlayer;
		/** There are players at all, so that proposals make sense. */
		bool bPlayers = false;
		TFunction<void(const FMind& Mind, const FEntry& Entry)> OnTale;
		/** Something the public can hear of. */
		TFunction<void(const FNews& News)> OnNews;
		/** A till or a safe was emptied, by this mind and those with them. bSeen: somebody could describe them. */
		TFunction<void(const FMind& Mind, const TArray<FName>& With, const FPlace& Place, const FMethod& How, int32 Cents, bool bSeen, FName Blamed)> OnRobbery;
		/** Two people have been talking. */
		TFunction<void(const FMind& A, const FMind& B, const FPlace& Place)> OnTalk;

		// ---- What players do. CastId is who they play.
		void PlayerDeed(FName Kind, FName CastId, FName Place, int32 Cents, bool bSeen, const FString& Dead = FString());
		void PlayerSeen(FName CastId, FName Place, int32 CarriesCents);
		void PlayerGives(FName CastId, FName Mind, int32 Cents);
		void PlayerTips(FName CastId, FName Mind, FName Place);
		void PlayerJoins(FName CastId, FName Mind);
		void PlayerJob(FName CastId, FName Mind, FName Place, int32 Cents);
		/** Word of them has reached a town. */
		void PlayerKnown(FName CastId, FName Town);
		/** Robbed, hurt or threatened by a player. Weight 0 to 1. */
		void PlayerHarms(FName CastId, FName Mind, int32 Cents, double Weight, bool bKnown);
		void PlayerKills(FName CastId, FName Mind, bool bKnown);
		/** Their share of a job, paid as promised. */
		void PlayerPays(FName CastId, FName Mind);
		/** Told to the police by a player. */
		void PlayerSells(FName CastId, FName Mind);
		/** Somebody out of the crowd is a person from now on. */
		FMind* MeetStranger(FName Id, const FString& Name, bool bFemale, int32 Age, FName Look, FName Place);

		/** Somebody else stands where a dead resident stood: IBCRippleInterface has named them. From now on they want something too. */
		void StandIn(FName Dead, FName NewId, const FString& Name, bool bFemale, int32 Age);

		/** Missions need them as they are. When the last of those is over, their life is their own. */
		void SetNeeded(FName Mind, bool bNeeded);

		/** This place is theirs from now on, for this much. */
		void Take(FName Mind, FName Place, int32 Cents);

		// ---- For whoever moves the bodies
		void SetLive(FName Mind, bool bLive);
		/** What they are doing goes on until this hour, however long the plan gave it. */
		void Hold(FName Mind, double Until);
		/** The next turn is theirs, now. */
		void Hurry(FName Mind);
		/** Whoever they are held to have robbed or shot, the street has arrested them. */
		void Jail(FName Mind, FName Place, int32 Days);

		// ---- Reading
		const TArray<TUniquePtr<FMind>>& GetMinds() const { return Minds; }
		FMind* Find(FName Id) const;
		const TArray<FPlace>& GetPlaces() const { return Places; }
		const FPlace* FindPlace(FName Id) const;
		const FContent& GetContent() const { return *Content; }
		const FAmbition& AmbitionOf(const FMind& Mind) const { return Content->Ambitions[Mind.Ambition]; }
		const FMethod* DoingNow(const FMind& Mind) const { return Mind.Go == 1 && Mind.Plan.Num() ? &Content->Methods[Mind.Plan[0].Method] : nullptr; }
		int32 Get(const FMind& Mind, FName Tally) const;
		/** Why somebody went to jail or away, out of what has happened to them: poor, crew, greed, mistake, grief, love, fright, dream. */
		FName Reason(const FMind& Mind, FString& OutWho) const;
		bool Owns(const FMind& Mind, FName Thing) const;
		double Feels(const FMind& Mind, FName Id) const;
		double GetNow() const { return Now; }
		/** Days by which the calendar is behind the days lived, because it waits for the story. Only for what has a date. */
		void SetDateLag(int32 Days) { DateLag = Days; }
		uint32 GetSeed() const { return Seed; }
		double GetWatch(FName Town) const { const double* Found = Watch.Find(Town); return Found ? *Found : 0.0; }
		/** 0 to 1 of what is usually in the till or the safe. */
		double GetTill(FName Place) const;
		/** Where they are now, between two places while on the way. */
		void Where(const FMind& Mind, double Hours, double& OutX, double& OutZ) const;
		FString Text(const FMind& Mind, const FEntry& Entry) const;
		FString NameOf(const FString& Id) const;
		/** Hours until the next thing happens; for tests. */
		const TArray<FNews>& GetNews() const { return News; }

		/** Lines of text, only what the seed and the content do not give. The same text for the same lives. */
		FString Save() const;
		/** After Init, the places, the people of the content and FinishSetup. False when the text is not ours; nothing is changed then. */
		bool Load(const FString& Saved);

	private:
		struct FWay { double Cost = 0.0; TArray<FStep> Steps; };

		double Roll(FMind& M) { return Hash01(M.Seed, 1000u + M.Rolls++); }
		void Count(FMind& M, FName K, int32 N);
		void ClearTally(FMind& M, FName K);
		void Like(FMind& M, FName Id, double D);
		void Drift(FMind& M, ETrait K, double D);
		void Tell(FMind& M, FName Id, const FString& Other = FString(), FName Place = NAME_None, int32 Money = 0, FName Ambition = NAME_None, int32 Extra = 0);
		FBelief* Know(FMind& M, EKnow K, FName About, FName Who, int32 Val, double Sure, FName From, double At = -1.0);
		const FBelief* Belief(const FMind& M, EKnow K, FName About) const;
		void Urge(FMind& M, EWant K, FName Who, double Worth, double Days);
		double Desperate(const FMind& M) const;
		bool Live(const FMind& M, FName Other) const { const FMind* O = Find(Other); return M.bLive || (O && O->bLive); }
		bool IsFree(const FMind* M) const { return M && M->State == EState::Free; }
		double Far(const FMind& M, double X, double Z) const;
		const FPlace* PlaceOf(const FMind& M) const { return M.At >= 0 ? &Places[M.At] : nullptr; }

		bool Fits(const FMind& M, const FMethod& D) const;
		double RiskOf(const FMind& M, int32 Method, const FPlace* P) const;
		double Limit(const FMind& M) const;
		int32 Pick(FMind& M, int32 Method, bool bSure);
		int32 Search(const FMind& M, const FMethod& D, bool bSure) const;
		bool Met(const FMind& M, const FWant& W) const;
		bool Solve(FMind& M, FWant W, int32 Deep, bool bCash, FWay& Out);
		FMind* Lender(const FMind& M) const;
		double Choose(FMind& M);
		void Think(FMind& M);
		int32 Idle(const FMind& M) const { return M.Job >= 0 ? WorkMethod : OddMethod; }
		void Plain(FMind& M, int32 N);
		bool Suits(const FMind& M, FName Ambition) const;
		FName Sweet(const FMind& M) const;
		/** At once when it was bad enough, else when the present goal is over. */
		void Chapter(FMind& M, EMood Kind);
		/** Out of what has happened first, then what follows from the last goal. Not the same again for 18 months. */
		void Next(FMind& M, int32 From, bool bNow = false);
		double Leaning(const FMind& M, ESort Sort) const;
		void Turn(FMind& M, FName Ambition);
		void GiveUp(FMind& M);
		void Advance(FMind& M);

		void Begin(FMind& M);
		void Walk(FMind& M, int32 Place);
		void WalkTo(FMind& M, double X, double Z);
		void Rest(FMind& M, double Until);
		void Finish(FMind& M);
		/** 0 done, 1 not this time, 2 went badly. */
		int32 Act(FMind& M, FStep& S, const FMethod& D, FPlace* P);
		void Done(FMind& M, EWant K, FName Who);
		void Cross(FMind& M, const FPlace* P);
		FMind* Someone(FMind& M);
		FMind* Poorest(const FMind& M) const;
		void Mates(const FMind& M, TArray<FMind*>& Out) const;
		void Quit(FMind& M);
		int32 Recruit(FMind& M, FPlace* P);
		bool MayTurn() const { return Now - LastTurn > 240.0; }
		/** 1 yes, 0 not now, 2 there is nothing in it. */
		int32 MayRob(const FPlace& P) const;
		int32 Rob(FMind& M, const FMethod& D, FPlace& P);
		FName Scape(FMind& M, const FPlace& P);
		void After(FMind& M, const FPlace& P, bool bSecond);
		void Part(FMind& A, FMind& B);
		int32 Hijack(FMind& M, const FMethod& D, const FPlace& P);
		FString Invent(uint32 A, uint32 B) const;
		/** bHand: a player did it. Otherwise residents are hit and taken, never killed. */
		void Kill(FMind& M, const FPlace* P, FName By, bool bHand = false);
		/** Residents in jail or on a journey. */
		int32 Away() const;
		void CountStrays();
		void ComeBack(FMind& M);
		void Caught(FMind& M, const FPlace* P, const FMethod& D);
		void Arrest(FMind& M, const FPlace* P, int32 Days);
		/** What somebody leaves behind is not left lying: the route, the runners, the gang, the shop. */
		void Inherit(FMind& M);
		void Release(FMind& M);
		void GoStraight(FMind& M);
		int32 Court(FMind& M);
		int32 Clue(FMind& M);
		int32 Shoot(FMind& M, const FStep& S);
		int32 Inform(FMind& M, const FStep& S);
		int32 AskPlayer(const FMind& M, FName What, FName Who) { return MeetPlayer ? MeetPlayer(M, What, Who) : -1; }

		void Print(FName Kind, FName Who, FName Place, int32 Money, const FString& Dead = FString());
		void Hear(FMind& M, const FBelief& B, FName From);
		void React(FMind& M, const FBelief& B);
		void Crowd(FMind& M, FPlace& P);
		void Gossip(FMind& A, FMind& B, const FPlace& P);
		void Evening(FMind& M, FPlace& P);
		void Morning(FMind& M);
		void World(int32 ToDay);
		void ArriveNew(FMind& W);
		FMind& Stranger(int32 ToDay, bool bCrook);
		FMind* Due() const;
		void Turn(FMind& M);
		bool Is(const FMind& M, const TCHAR* Ambition) const { return Content->Ambitions[M.Ambition].Id == Ambition; }
		int32 AmbitionIndex(FName Id) const;
		int32 PlaceIndex(FName Id) const;

		FContent const* Content = nullptr;
		/** The methods with their places worked out. */
		TArray<FMethod> Methods;
		TArray<FPlace> Places;
		TMap<FName, int32> PlaceBy;
		TArray<TUniquePtr<FMind>> Minds;
		TMap<FName, int32> MindBy;
		TArray<FNews> News;
		/** Town, and the hours of its last robberies. */
		TMap<FName, TArray<double>> TownRob;
		TMap<FName, double> Watch;
		/** How well known the players are, 0 to 1, in the order they became so. */
		TArray<FFeeling> Fame;
		uint32 Seed = 1;
		double Now = 0.0;
		int32 DateLag = 0;
		int32 NextNews = 1;
		double LastBank = -1.0e9, LastBlood = -1.0e9, LastTurn = -1.0e9, LastNew = -1.0e9, LastLeft = -1.0e9, LastTruck = -1.0e9;
		int32 DayDone = -1;
		int32 MadeUp = 0;
		int32 Tills = 0;
		int32 Election = 75;
		/** Residents who break the law, counted once a day. */
		int32 Strays = 0;
		int32 WorkMethod = 0;
		int32 OddMethod = 0;
		// Only while somebody thinks
		TArray<int32> Memo;
		bool bMemo = false;
		int32 Lure = -1;
		int32 SecondBest = -1;
		/** Only while a save is read: nobody has to make room then. */
		bool bReading = false;
	};
}
