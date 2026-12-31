#pragma once

#include "BCMindCore.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCMindSubsystem.generated.h"

class ABCNPCCharacter;
class ABCPlayerState;
class UBCMindPlayerComponent;
struct FBCDeedRecord;
struct FBCEvent;

/** One player as the minds meet them. */
struct FBCMindPlayer
{
	ABCPlayerState* State = nullptr;
	APawn* Pawn = nullptr;
	FName CastId;
	FVector Position = FVector::ZeroVector;
	bool bMasked = false;
	bool bInCar = false;
	/** In a scene or a mission: leave them alone. */
	bool bBusy = false;
};

/** The body of a mind near players. The schedule stays with BCMind::FCore; this only shows it, and tells it when something has happened to the body. */
struct FBCMindBody
{
	enum class EPhase : uint8 { Walking, Driving, There, Approach, Robbing, Fleeing, Talking, Partner, Shaken };

	FName Mind;
	TWeakObjectPtr<ABCNPCCharacter> Body;
	TWeakObjectPtr<APawn> Car;
	/** Lent by BCLife. */
	bool bLent = false;
	EPhase Phase = EPhase::There;
	double Since = 0.0;
	/** Index of the step this body carries out, so that a new one is noticed. */
	int32 Method = INDEX_NONE;
	int32 Place = INDEX_NONE;
	TArray<FVector> Route;
	int32 Waypoint = 0;
	bool bMoving = false;
	int32 Fails = 0;
	uint32 Serial = 0;
	double NextMurmur = 0.0;
	/** Whoever they are going up to, and why. */
	FName Player;
	FName Purpose;
};

/** Something on its way from a street to an office, and from there perhaps to a paper. */
struct FBCMindReport
{
	FBCWordNote Note;
	/** Which of the lines paper:<kind>. */
	FName Kind;
	/** Whom they think it was: a mind, a cast id, or none. */
	FName Named;
	FString Dead;
	int32 Cents = 0;
	/** When somebody finds it or gets to a telephone; and since when it is on its way. */
	double Due = 0.0;
	double Since = 0.0;
	/** The note, once the office has it. */
	int32 Id = 0;
	uint8 Printed = 0;
};

struct FBCMindTalk
{
	FName Mind;
	TWeakObjectPtr<APawn> Person;
	FString Name;
	FString Line;
	TArray<FBCLifeOption> Options;
	uint8 Serial = 0;
	double Since = 0.0;
	/** The place the options speak of. */
	FName Place;
	int32 Cents = 0;
};

/** Server only. Starts the minds, feeds them what they could learn, shows them near players, and carries their deeds into the world. docs/MINDS.md. */
UCLASS()
class BCAI_API UBCMindSubsystem : public UTickableWorldSubsystem, public IBCSaveable
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	bool IsReady() const { return bReady; }
	const BCMind::FCore& GetCore() const { return Core; }
	/** The mind behind an id or a body: residents, strangers out of the crowd, and whoever has taken the place of somebody dead. */
	FName MindOf(FName Id) const;
	FName MindOf(const AActor* Person) const;

	// ---- from BCAI
	/** A player speaks to somebody who is no named resident. False: let the ordinary small talk answer. Talks: how often this person has been spoken to. */
	bool TalkTo(ABCNPCCharacter* Person, APawn* By, int32 Talks);
	void Choose(ABCPlayerState* Player, FName Option, uint8 Serial);
	void EndTalk(FName CastId, bool bSayGoodbye = false);
	/** Whoever this player is talking to, or null. */
	const APawn* GetTalkPartner(FName CastId) const { const FBCMindTalk* Talk = Talks.Find(CastId); return Talk ? Talk->Person.Get() : nullptr; }

	// ---- IBCMindInterface, through UBCMindStateComponent
	bool GetMind(FName Id, FBCMindView& Out) const;
	bool GetErrand(FName ResidentId, FName& OutPlace, FName& OutDo, float& OutUntil) const;
	void AddTalkOptions(FName ResidentId, const ABCPlayerState* Player, float Opinion, TArray<FBCLifeOption>& Out) const;
	bool ChooseTalkOption(FName ResidentId, ABCPlayerState* Player, FName Option, float Opinion, FString& OutAnswer);
	float GetHoursSinceRobbed(FName PlaceId) const;
	FString GetBelongings(const AActor* Person) const;
	bool GetCarThings(const AActor* Car, FString& OutNote, TArray<FName>& OutThings) const;
	/** Cents in the pockets of this person; Usual for somebody who is nobody in particular. */
	int32 PurseOf(const AActor* Person, int32 Usual) const;
	FName FindHeir(FName PlaceId) const;
	void TakePlace(FName PlaceId, FName MindId);
	void Arrested(const AActor* Person);
	double GetTill(FName PlaceId) const { return bReady ? Core.GetTill(PlaceId) : 1.0; }

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("minds"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	/** For BC.Mind. */
	FString Describe(FName Id) const;
	const TArray<FBCMindBody>& GetBodies() const { return Bodies; }

private:
	// BCMindData.cpp
	bool LoadContent();
	void AddPeople();

	// BCMindSubsystem.cpp
	void StartUp();
	void Begin(uint32 Seed, double Hours);
	double Hours() const;
	double Seconds() const;
	void RefreshPlayers();
	/** Before unused objects are thrown away: Players holds bare pointers between two rounds, and whoever has left must not stay in it. */
	void ForgetGone();
	FDelegateHandle GarbageHandle;
	const FBCMindPlayer* FindPlayer(FName CastId) const;
	const FBCMindPlayer* FindPlayer(const AActor* Pawn) const;
	double NearestPlayer(const FVector& Where) const;
	/** With somebody given, they and their car do not hide themselves, and it counts from further away. */
	bool IsWatched(const FVector& Where, float MinimumDistance, const AActor* Somebody = nullptr, const AActor* Car = nullptr) const;
	FVector PlacePosition(int32 Place) const;
	bool IsHeld(FName Place) const;
	void Listen(const TCHAR* Tag, void (UBCMindSubsystem::*Function)(const FBCEvent&));
	void OnDeed(int32 Id, bool bNew);
	void OnPeople(const FBCEvent& Event);
	void OnDeath(const FBCEvent& Event);
	void OnRobbed(const FBCEvent& Event);
	void OnLife(const FBCEvent& Event);
	void OnRipples();
	void HourPassed();
	void OnRobbery(const BCMind::FMind& Mind, const TArray<FName>& With, const BCMind::FPlace& Place, const BCMind::FMethod& How, int32 Cents, bool bSeen, FName Blamed);
	void OnNews(const BCMind::FNews& News);
	void OnTale(const BCMind::FMind& Mind, const BCMind::FEntry& Entry);
	/** Writes a true deed into IBCRecordInterface. Returns its id, or 0. */
	int32 Record(EBCDeed Kind, const TArray<FName>& Doers, FName Place, const FVector& Where, int32 Cents, FName How, FName Detail = NAME_None, const FString& Dead = FString(), FName Victim = NAME_None);
	void Tell(FBCMindReport& Report, FName Place, bool bFoundLater);
	void StepReports();
	void Print(const FBCMindReport& Report, FName PaperTown, const FString& Name);
	int32 MeetPlayer(const BCMind::FMind& Mind, FName What, FName CastId);
	bool IsCast(FName Id) const { return CastIds.Contains(Id); }

	// BCMindBody.cpp
	void StepBodies();
	/** Ends what cannot go on: somebody was shot, ran away or walked off. */
	void StepTalks();
	void Embody(const BCMind::FMind& Mind, const FVector& Where);
	void StepBody(FBCMindBody& Body, const BCMind::FMind& Mind);
	void Settle(FBCMindBody& Body, const BCMind::FMind& Mind);
	void Go(FBCMindBody& Body, const FVector& To, bool bRun);
	void WalkOn(FBCMindBody& Body, bool bRun);
	/** Takes the body off the stage: at once when nobody sees it, or when bNow. Otherwise they walk away and are gone once out of sight. */
	void LetGo(FBCMindBody& Body, bool bNow = false);

	// BCMindLeave.cpp
	/** Somebody who has no more part to play here, and is still in the world until no player sees them. */
	struct FLeaver
	{
		enum class EStage : uint8 { Stroll, ToCar, ToStation, Aboard, Wait };
		TWeakObjectPtr<ABCNPCCharacter> Person;
		TWeakObjectPtr<ABCNPCCharacter> Officer;
		TWeakObjectPtr<APawn> Car;
		int32 Seat = INDEX_NONE;
		EStage Stage = EStage::Stroll;
		FVector Goal = FVector::ZeroVector;
		double Since = 0.0;
		FVector Leg = FVector::ZeroVector;
		double LegSince = 0.0;
		int32 Unseen = 0;
		/** The officer drives, because of us. */
		bool bDriven = false;
	};
	TArray<FLeaver> Leavers;
	void StartLeaving(ABCNPCCharacter* Person, APawn* Car);
	void LeadAway(ABCNPCCharacter* Person);
	void StepLeavers();
	void StepPrisoner(FLeaver& Leaver);
	/** The next stretch of the way: paths exist only around people. */
	void WalkLeg(FLeaver& Leaver);
	void SitDown(FLeaver& Leaver);
	void Remove(FLeaver& Leaver);
	void Murmur(FBCMindBody& Body, const BCMind::FMind& Mind);
	void Police();
	FBCMindBody* FindBody(FName Mind) { return Bodies.FindByPredicate([Mind](const FBCMindBody& Body) { return Body.Mind == Mind; }); }
	/** Where they are now, on the road as far as it is known. */
	FVector Position(const BCMind::FMind& Mind);
	FVector SpotAt(const BCMind::FMind& Mind, const BCMind::FMethod* Doing, int32 Place, float& OutYaw) const;

	// BCMindTalk.cpp
	FString Line(FName Id, uint32 Seed) const;
	FString Fill(FString Text, const BCMind::FMind* Mind, FName Place, FName Other, int32 Cents) const;
	/** True to friends, a cover story to strangers. */
	FString WhatDoing(const BCMind::FMind& Mind, bool bTrusts) const;
	FString WhatNews(const BCMind::FMind& Mind, FName CastId) const;
	bool Trusts(const BCMind::FMind& Mind, FName CastId, double More) const;
	void Offer(FBCMindTalk& Talk, const BCMind::FMind& Mind, const FBCMindPlayer& Player) const;
	void Show(FName CastId);
	FString Answer(const BCMind::FMind& Mind, const FBCMindPlayer& Player, FName Option, FBCMindTalk& Talk, bool& bEnd);
	FString SmallLife(const ABCNPCCharacter& Person, bool bThing) const;
	/** Somewhere the crew has looked over and nobody has robbed; for "I know a place". */
	FName KnownPlace(const BCMind::FMind& Mind) const;

	BCMind::FContent Content;
	/** Lines of src/content/minds/lines.js by id. */
	TMap<FName, TArray<FString>> Lines;
	BCMind::FCore Core;
	TArray<FBCMindPlayer> Players;
	TArray<FBCMindBody> Bodies;
	TMap<FName, FBCMindTalk> Talks;
	/** What a player still owes for a job done together: cast id and mind to cents, and since when. */
	struct FShare { FName CastId; FName Mind; int32 Cents = 0; double Since = 0.0; };
	TArray<FShare> Shares;
	/** Resident to the mind that goes by that id now. */
	TMap<FName, FName> StandIns;
	/** Residents some mission still needs, and those missions. */
	TMap<FName, TArray<FName>> Needs;
	void FindNeeds();
	/** Whoever is needed no longer lives as they like. */
	void StepNeeds();
	/** Somebody of this town who is in jail or away, the closest to the one who is asked first. */
	const BCMind::FMind* WhoIsAway(const BCMind::FMind& Asked) const;
	/** Friends know why. Others know who would. */
	FString WhyAway(const BCMind::FMind& Asked, const BCMind::FMind& Lost) const;
	bool IsClose(const BCMind::FMind& A, const BCMind::FMind& B) const;
	TMap<FName, int32> Generations;
	/** Robberies by minds: they are not the crew's, but the tills are the same. */
	TMap<FName, double> RobbedAt;
	TSet<FName> CastIds;
	/** Not saved: what has not reached an office when the game ends is forgotten; what has, BCLife keeps. */
	TArray<FBCMindReport> Reports;
	bool bPlayerDeed = false;
	double LastHijack = -1.0e6;
	/** Deeds of players that have been told to the core. */
	int32 LastDeed = 0;

	struct FListener { FGameplayTag Tag; FDelegateHandle Handle; };
	TArray<FListener> Handles;
	FDelegateHandle DeedHandle;
	FDelegateHandle RippleHandle;
	TWeakObjectPtr<UObject> DeedSource;
	TWeakObjectPtr<UObject> RippleSource;

	bool bReady = false;
	/** The clock has been turned forward and not all has been lived yet. */
	bool bCatchingUp = false;
	float BodyTimer = 0.f;
	float PlayerTimer = 0.f;
	int32 LastHour = -1;
	int32 LastHalf = -1;
	int32 RoutesLeft = 0;
	struct FRoad { double Start = -1.0; TArray<FVector> Points; double Length = 0.0; };
	TMap<FName, FRoad> Roads;
	/** The save is written anew at most once a game hour: it is long, and guests keep a copy. */
	mutable FString SavedText;
	mutable int32 SavedHour = -1;
};
