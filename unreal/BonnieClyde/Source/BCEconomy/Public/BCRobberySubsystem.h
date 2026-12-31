#pragma once

#include "BCTypes.h"
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "GameplayTagContainer.h"
#include "BCRobberySubsystem.generated.h"

class ABCPlayerState;
class FJsonObject;
class UBCEconomyStateComponent;
class UBCEconomySubsystem;
class UBCWalletComponent;
struct FBCBankTraits;
struct FBCShopTwist;
struct FBCRobTask;
struct FBCMinigameResult;
struct FBCTakeProfile;

/** Bits of a mark in a robbed place. */
namespace BCRobBits
{
	/** The drawer, box or shelf is empty. */
	constexpr uint8 Emptied = 1;
	/** The safe stands open. */
	constexpr uint8 Opened = 2;
}

enum class EBCRobbedMood : uint8
{
	/** Has not understood yet, or got their nerve back. */
	Up,
	/** On the floor or hands up. */
	Quiet,
	/** Hand under the counter. */
	Reaching,
	/** Doing what they were told. */
	Working,
	Running,
	Fighting,
	Gone
};

/** Somebody who is being robbed. Server. */
struct FBCRobbedPerson
{
	TWeakObjectPtr<APawn> Pawn;
	EBCAIRole Role = EBCAIRole::Civilian;
	EBCRobbedMood Mood = EBCRobbedMood::Up;
	/** 0 to 1. */
	float Courage = 0.3f;
	/** 0 to 100. */
	float Fear = 0.f;
	/** Seconds nobody has pointed a gun this way. */
	float Unwatched = 0.f;
	/** Seconds of the present mood or work. */
	float Time = 0.f;
	/** till or safe */
	FName Work;
	TWeakObjectPtr<APawn> Boss;
	bool bArmed = false;
	/** Seconds until they have understood what is going on: the wave goes out from the gun. Negative: not looked at yet. */
	float React = -1.f;
	bool bLooks = false;
	/** Seconds on the way to the till. */
	float Walk = 0.f;
	/** Their last words. Whoever has just spoken, for whatever reason: the next one waits. */
	FString Heard;
	/** Ran because of the first fright, and is no messenger: nobody is called sooner because of it. */
	bool bJustRuns = false;
	/** Knows the combination. */
	bool bManager = false;
	int32 Refused = 0;
};

/** Something that is happening at a robbery and waits for one of the friends. Server. */
struct FBCRunningTask
{
	/** Content, never freed. */
	const FBCRobTask* Row = nullptr;
	TWeakObjectPtr<APawn> Who;
	uint32 Mark = 0;
	float Time = 0.f;
	float Left = 20.f;
	/** A guest who has come in. */
	bool bInside = false;
};

/** Where one player stands during a robbery. Server. */
struct FBCPostWatch
{
	FName Post;
	float Time = 0.f;
	/** Has been seen inside with a gun or a mask. Whoever has not is one of the customers. */
	bool bShown = false;
	TArray<FName> Told;
};

/** One robbery. Server. The crew sees FBCRobberyView. */
struct FBCRobbery
{
	int32 Id = 0;
	int32 Job = 0;
	int32 PlaceIndex = INDEX_NONE;
	FName Place;
	const FBCTakeProfile* Profile = nullptr;
	EBCRobberyMode Mode = EBCRobberyMode::HoldUp;
	EBCAlarm Alarm = EBCAlarm::None;
	bool bAlarmKnown = false;
	bool bReported = false;
	/** World times; 0 for never. */
	double ReportAt = 0.0;
	double LawAt = 0.0;
	EBCSafeState Safe = EBCSafeState::None;
	double SafeAt = 0.0;
	/** The fixture that has to be opened: a vault door or the safe itself. */
	uint32 SafePoint = 0;
	FVector SafeLocation = FVector::ZeroVector;
	int32 Hardness = 1;
	int32 Drawers = 0;
	int32 DrawersLeft = 0;
	int32 DrawerCents = 0;
	FString Till;
	int32 Loads = 0;
	int32 LoadsLeft = 0;
	int32 LoadCents = 0;
	int64 Taken = 0;
	bool bBooks = false;
	bool bBooksBurnt = false;
	bool bPosseCame = false;
	TWeakObjectPtr<AActor> Dynamite;
	TWeakObjectPtr<APawn> DynamiteBy;
	TArray<FBCRobbedPerson> People;
	/** Characters who took part, and their percentage. */
	TArray<FBCHeistMember> Crew;
	TWeakObjectPtr<APawn> Leader;
	double Started = 0.0;
	/** After loading: until then nobody has left the place, however empty it is. */
	double HeldUntil = 0.0;
	/** Seconds since anybody of the crew was inside. */
	float Outside = 0.f;
	/** One voice after the other: when the next may speak. */
	double VoiceAt = 0.0;
	bool bScreamed = false;
	/** One tried for the door. */
	bool bOneRan = false;
	/** The street has seen them come out. */
	bool bStreetSaw = false;
	float Noise = 0.f;
	float FearNow = 0.f;
	/** Con: seconds left before the manager doubts. */
	float Trust = 0.f;
	int32 Dead = 0;
	/** What is different this time. Content, never freed. Null: nothing. */
	const FBCShopTwist* Twist = nullptr;
	/** 0 still to come, 1 waits for an answer, 2 over. */
	uint8 TwistStep = 0;
	/** Seconds in this step. */
	float TwistTime = 0.f;
	/** The clerk with the shotgun, or the customer who came in. */
	TWeakObjectPtr<APawn> TwistWho;
	/** Money that is not in the till. */
	int32 HiddenCents = 0;
	bool bDoorShut = false;
	/** The clerk will not call anybody. */
	bool bFriendly = false;
	/** Two or more players: see BCRobberyTasks.cpp. */
	int32 Players = 0;
	TArray<FBCRunningTask> Tasks;
	TSet<FName> TasksSeen;
	TMap<FName, FBCPostWatch> Posts;
	/** Seconds to the next one. */
	float TaskIn = 12.f;
	TWeakObjectPtr<AActor> ReadyCar;
	float WarmFor = 0.f;
	bool bCarUsed = false;
	double HornAt = -100.0;
};

/**
 * Robberies of every kind of place, and the plan before them. One robbery per place, several at once in the world.
 * Holding somebody up starts one; so does opening a till or a safe after hours, or talking to the manager in the right clothes.
 */
UCLASS()
class BCECONOMY_API UBCRobberySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- Prompts, called by the economy's provider
	void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const;
	bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, FText& OutMessage, bool& bOutWorked);

	// ---- Server
	int32 Start(FName Place, APawn* By, EBCRobberyMode Mode, int64 MinimumCents, bool bForced, FText& OutMessage);
	void Abort(int32 Id);
	void Prepare(FName Place, int64 MinimumCents, bool bInDrawers, const FString& Till);
	/** As if nobody had ever robbed this place. */
	void Reset(FName Place);
	void Shout(APawn* By);
	bool IsRobbing(FName Place) const;

	// ---- The plan
	void PlanRows(const UBCWalletComponent& Wallet, FBCCounterView& Out) const;
	bool RunPlanRow(UBCWalletComponent& Wallet, const FString& Verb, FName What, FString& OutText);
	/** The plan as it counts for a robbery that starts now: chosen and ready. */
	uint8 GetReadySetups(FName Place) const;
	/** The fixer paid the captain. */
	void SetBribed();
	bool IsBribed() const { return bBribed; }

	// ---- Save
	/** Robberies that are going on now. */
	void WriteTo(FJsonObject& Root) const;
	/** Goes on with them: the people in the building are found again, and the crew has a minute to be there. */
	void ReadFrom(const FJsonObject& Root);

private:
	UBCEconomySubsystem* GetEconomy() const;
	UBCEconomyStateComponent* GetState() const;
	UBCInteractionServiceBase* GetThings() const;
	double Now() const;
	float ServerNow() const;
	const FBCPlace* PlaceOf(const FBCRobbery& Robbery) const;
	FBCRobbery* Find(FName Place);

	// Events
	void OnThreat(const FBCEvent& Event);
	void OnBagTaken(const FBCEvent& Event);
	/** Whoever has been arrested or shot in a robbery has not got away with it, however soon they are free again. */
	void OnRespawned(const FBCEvent& Event);
	void OnShot(const FBCEvent& Event);
	void OnExplosion(const FBCEvent& Event);
	void OnDeath(const FBCEvent& Event);
	void OnHorn(const FBCEvent& Event);
	void Listen(const TCHAR* Tag, void (UBCRobberySubsystem::*Function)(const FBCEvent&));

	// Running
	void Gather(FBCRobbery& Robbery);
	void TickRobbery(FBCRobbery& Robbery, float DeltaTime);
	void TickPeople(FBCRobbery& Robbery, float DeltaTime);
	void TickQuiet(FBCRobbery& Robbery, float DeltaTime);
	/** Chooses what is different about this one. After Gather. */
	void DealTwist(FBCRobbery& Robbery, const APawn* By);
	void TickTwist(FBCRobbery& Robbery, float DeltaTime);
	/** A player has told the clerk what to do about it. */
	bool AnswerTwist(FBCRobbery& Robbery, FBCRobbedPerson& Clerk, APawn* By);
	// Work for friends, BCRobberyTasks.cpp
	void AddTaskOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const;
	bool DoTask(const FBCInteractTarget& Target, APawn* By, FName Action, FText& OutMessage);
	/** To those who are in the right place for it, or to everybody. */
	void TellTask(const FBCRobbery& Robbery, const FBCRobTask& Row, const FString& Text, bool bBad) const;
	void TickPosts(FBCRobbery& Robbery, float DeltaTime);
	void TickTasks(FBCRobbery& Robbery, float DeltaTime);
	bool BeginTask(FBCRobbery& Robbery, const FBCRobTask& Row);
	/** False when it is over. */
	bool TickTask(FBCRobbery& Robbery, FBCRunningTask& Task, float DeltaTime);
	static bool IsAbleToAct(const AActor* Actor);
	/** Whoever stands behind the counter and can still talk. */
	static FBCRobbedPerson* ClerkOf(FBCRobbery& Robbery);
	void TellCrew(const FBCRobbery& Robbery, const FString& Text, bool bBad, FName Sound = NAME_None) const;
	/** People get to the street without running into a gun. */
	bool IsWayOut(const FBCRobbery& Robbery, const APawn* Who) const;
	/** Those outside look, or run: the robbery has been heard, or the robbers come out. */
	void TellStreet(const FBCRobbery& Robbery, bool bGuns) const;
	void Obey(FBCRobbery& Robbery, FBCRobbedPerson& Person, EBCRobbedMood Mood, AActor* Focus);
	void Fight(FBCRobbery& Robbery, FBCRobbedPerson& Person);
	void Raise(FBCRobbery& Robbery, EBCAlarm Kind);
	void Report(FBCRobbery& Robbery);
	void OpenSafe(FBCRobbery& Robbery, APawn* By, int32 How);
	/** Money for one person: into a sack on their back, or into the pockets of the crew when the place is small. */
	void Pay(FBCRobbery& Robbery, APawn* By, int64 Cents, const TArray<FBCItemStack>& Items, float Weight);
	bool TakeDrawer(FBCRobbery& Robbery, APawn* By, uint32 Fixture);
	bool TakeLoad(FBCRobbery& Robbery, APawn* By, FText& OutMessage);
	/** Room for another load on this person's back or in their arms. */
	bool HasRoom(const APawn* By, int32 Job, float Weight) const;
	bool PlantDynamite(FBCRobbery& Robbery, APawn* By, FText& OutMessage);
	bool Crack(FBCRobbery& Robbery, APawn* By, FText& OutMessage);
	void OnCracked(const FBCMinigameResult& Result, FName Place, TWeakObjectPtr<APawn> By);
	void Join(FBCRobbery& Robbery, APawn* By);
	void SetShares(FBCRobbery& Robbery);
	void Finish(FBCRobbery& Robbery, bool bAway);
	void Publish();
	void Say(APawn* Person, const TCHAR* Line) const;
	/** The vault door, or the safe where there is none. 0 when there is nothing to crack. */
	static uint32 FindSafePoint(const FBCPlace& Place, const FBCTakeProfile& Profile, FVector& OutLocation);
	/** A cash register, or the counter of a shop without one. */
	static bool IsTillMark(const FBCMark& Mark, const FBCPlace& Place);
	/** Is this where the money of an open safe is taken from? */
	static bool IsLoadMark(const FBCMark& Mark, const FBCPlace& Place, const FBCTakeProfile& Profile);
	static bool IsArmed(const APawn* By);
	bool LooksImportant(const APawn* By) const;
	bool IsInside(const FBCPlace& Place, const AActor* Actor) const;
	/** Players and their partner who can still act. */
	void GetCrewPawns(TArray<APawn*>& Out) const;
	EBCHeistRole RoleOf(const FBCRobbery& Robbery, const APawn* By) const;

	// Before
	void TickCasing(float DeltaTime);
	void TickPlan();
	/** Suspicion fades after three days, or as soon as the one they looked at wears something else. */
	void TickWary();
	/** Everybody has to agree again. */
	void ChangePlan(const TCHAR* Cue);
	void EvenShares(int32 Mine, int32 MyShare);
	void LearnFact(FName Place, uint8 Fact, APawn* By);

	struct FListener
	{
		FGameplayTag Tag;
		FDelegateHandle Handle;
	};
	struct FLook
	{
		FName Place;
		uint8 Fact = 0;
		float Time = 0.f;
		/** Facts learnt during this visit. */
		int32 Learnt = 0;
	};

	TArray<FListener> Listeners;
	TArray<TSharedPtr<FBCRobbery>> Active;
	/** What a mission wants to be found here. */
	struct FPrepared
	{
		int64 Cents = 0;
		bool bInDrawers = false;
		FString Till;
	};
	TMap<FName, FPrepared> Prepared;
	/** The job of the last robbery a mission ordered here, so that starting again can take its sacks out of the world. */
	TMap<FName, int32> OrderedJobs;
	/** A mission has the place for itself and it is not time for the robbery. Any machine. */
	bool IsBarred(FName Place) const;
	TMap<TWeakObjectPtr<APawn>, FLook> Looks;
	/** Whom they looked at, in what clothes, and until which hour of the game they remember it. */
	struct FWary
	{
		FName Place;
		FName CastId;
		FName Outfit;
		double Until = 0.0;
	};
	TArray<FWary> Wary;
	bool bBribed = false;
	/** The hidden car of the last job: changing into it shakes some of the law off, once. */
	TWeakObjectPtr<AActor> SwitchCar;
	double SwitchUntil = 0.0;
	int32 LastId = 0;
	float PeopleIn = 0.f;
	float SlowIn = 0.f;
	bool bDirty = false;
	FRandomStream Random;
};
