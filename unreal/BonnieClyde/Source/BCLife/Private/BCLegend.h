#pragma once

#include "BCLegendBook.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCWordInterface.h"

class APawn;
class FJsonObject;
class UBCLifeSubsystem;
struct FBCDeedRecord;
struct FBCLifePlayer;

/**
 * Who people believe the crew to be. Stories are born when a town hears of something (FBCWord), change as they are told, and add up to three numbers for every member and for the gang.
 * Server only. The formulas are those of tools/legend-sim.mjs.
 */
class FBCLegend
{
public:
	FBCLegend(UBCLifeSubsystem& InLife, const FBCLegendBook& InBook) : Life(InLife), Book(InBook) {}

	/** Once a second. */
	void Tick();
	void OnTownHears(const FBCWordNote& Note, FName Town, EBCWordChannel Channel);
	/** The fame and the sympathy a mission pays. */
	void OnMission(FName Mission, const TArray<FName>& Doers);
	void OnJailed(FName CastId) { ShowFace(CastId, Book.Rule(TEXT("face.jailed"))); }
	void OnSpotted(FName CastId) { ShowFace(CastId, Book.Rule(TEXT("face.spotted"))); }
	void SetPhotograph(FName CastId, bool bOut);
	/** A poem is finished and in the pocket. */
	void OnPoem(FName CastId, float Score);

	float FaceOf(FName CastId) const;
	/** What a stranger holds for or against somebody they have only heard of, in points of opinion. */
	float Prejudice(FName Town, FName CastId) const;
	/** Points of opinion less that a door needs to open. */
	float HideBonus(FName CastId) const;
	/** 0 to 0.25: the reward is worth a telephone call. */
	float Greed(FName CastId) const;

	// ---- What players do about it
	void LetterChoices(FName CastId, TArray<FBCLifeOption>& Out) const;
	void SendLetter(const FBCLifePlayer& Player, FName What);
	/** rivals: something that belongs to somebody else is left behind. sign: a name. told: whoever was let go has been asked to say that they were civil. */
	void Mark(FName Place, FName CastId, FName What);
	bool HasMark(FName Place) const;

	// ---- One Last Look
	void BeginScene(FName Place, APawn* By);
	void Snap(const FVector& Where, bool bDeath);
	void EndScene(FName Place);

	void Save(FJsonObject& Root) const;
	void Load(const FJsonObject& Root);
	FString Describe() const;
	/** For the console: lets this many days pass for the stories only, not for the calendar. */
	void Rehearse(float Days);

private:
	struct FPerson
	{
		float Name = 0.f;
		float Heart = 0.f;
		float Face = 0.f;
		/** Talk about deeds of theirs that nobody can put a name to. */
		float Quiet = 0.f;
		bool bPhoto = false;
		int32 Dead = 0;
		int32 Songs = 0;
		float VerseUntil = 0.f;
		float FarewellUntil = 0.f;
		float LastLetter = -1000.f;
		float PoemScore = -1.f;
		float PoemHours = 0.f;
		float MostName = 0.f;
		FBCLegendTruth Truth;
	};
	struct FTale
	{
		FBCLegendTale Public;
		int32 Key = 0;
		TArray<FName> Doers;
		float Size = 0.f;
		float Warm = 0.f;
		int32 Cents = 0;
		int32 Count = 1;
		int32 Dead = 0;
		/** One member did it alone while others were in the game. */
		bool bAlone = false;
		/** They had nothing to do with it. */
		bool bFalse = false;
		bool bLie = false;
		int32 FixedTwist = -1;
	};
	struct FMark
	{
		FName Place;
		FName CastId;
		FName What;
		float Hours = 0.f;
	};
	struct FCounted
	{
		int32 Cents = 0;
		int32 Dead = 0;
		bool bSeen = false;
	};

	float Now() const;
	FPerson& Person(FName Id) { return People.FindOrAdd(Id); }
	float Ceiling(const FPerson& Who) const;
	void Feel(FPerson& Who, float Weight) const;
	EBCLegendKind KindOf(const FPerson& Who) const;
	void ShowFace(FName CastId, float Points);
	FTale* FindTale(int32 Key) { return Tales.FindByPredicate([Key](const FTale& Tale) { return Tale.Key == Key; }); }
	void Name(FTale& Tale, const TArray<FName>& Names);
	void Grow(FTale& Tale);
	void Fade(float Days);
	void Hourly();
	void ReadTurns();
	void Rivals();
	void Count();
	/** One of the six, or of the cast. Everybody else in the record is somebody else. */
	bool IsCrew(FName Id) const;
	void Publish();
	void SetFlag(const TCHAR* Flag, bool bOn);
	static FName KeyOf(EBCDeed Deed);
	static FName KeyOf(FName Crime);

	UBCLifeSubsystem& Life;
	const FBCLegendBook& Book;
	TMap<FName, FPerson> People;
	TArray<FTale> Tales;
	TArray<FMark> Marks;
	TArray<FBCLegendDead> Dead;
	TSet<FName> TurnsDone;
	/** Place to what a mission says about how the job was done there. */
	TMap<FName, FName> Hows;
	TMap<FName, int32> Claims;
	TMap<int32, FCounted> Counted;
	bool bRecount = true;
	float LastHours = -1.f;
	float NextRival = -1.f;
	int32 PublishIn = 0;
	TMap<FName, bool> Flags;

	struct FScene
	{
		FName Place;
		float Hours = 0.f;
		TArray<FName> Seen;
		TArray<FBCLegendView> Views;
		TWeakObjectPtr<APawn> By;
	};
	TArray<FScene> Scenes;
	int32 NextLook = 1;
};
