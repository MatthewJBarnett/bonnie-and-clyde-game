#pragma once

#include "BCMissionDef.h"
#include "BCMissionTypes.h"
#include "BCTypes.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "GameplayTagContainer.h"
#include "BCMissionsComponent.generated.h"

class ABCMissionRun;
class APlayerController;
class APlayerState;
class AStaticMeshActor;
class FBCEncounterDirector;
class UBCMissionPlayerComponent;
struct FBCAISpawn;
struct FBCMissionCheckpoint;

/** The next chapter, waiting to begin by itself. */
USTRUCT()
struct FBCNextChapter
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	/** Server time at which it begins. */
	UPROPERTY() float Start = 0.f;
	/** Players who want to do something else first. */
	UPROPERTY() TArray<TObjectPtr<APlayerState>> Later;
	/** Players who said "now". With everybody in it the chapter begins at once. */
	UPROPERTY() TArray<TObjectPtr<APlayerState>> Ready;
};

/** Somebody has asked for time to pass until a mission can begin. All players have to agree, because it is everybody's clock. */
USTRUCT()
struct FBCWaitCall
{
	GENERATED_BODY()

	UPROPERTY() FName Mission;
	UPROPERTY() float Hour = 0.f;
	UPROPERTY() uint16 Serial = 0;
	UPROPERTY() TObjectPtr<APlayerState> By = nullptr;
	UPROPERTY() TArray<TObjectPtr<APlayerState>> Agreed;
	/** Server time. */
	UPROPERTY() float End = 0.f;
};

/**
 * Missions, encounters and collectibles for the whole game, on the game state. The server decides what can be had, starts and ends runs, and keeps what the
 * story remembers; every machine shows the player at its keyboard what they are part of.
 */
UCLASS()
class BCMISSIONS_API UBCMissionsComponent : public UActorComponent, public IBCMissionsInterface, public IBCUIProvider, public IBCSaveable, public IBCInteractionProviderInterface
{
	GENERATED_BODY()

public:
	UBCMissionsComponent();

	static UBCMissionsComponent* Get(const UObject* WorldContext);
	const FBCMissionLibrary& GetLibrary() const;
	const TArray<ABCMissionRun*> GetRuns() const;
	/** The mission this player is in, or else the encounter. */
	ABCMissionRun* FindRunOf(const APlayerState* Player) const;
	const TArray<FBCMissionOffer>& GetOffers() const { return Offers; }
	const FBCMissionRecord* FindRecord(FName Id) const;
	bool IsServer() const;
	bool IsReplay() const { return !Replay.IsNone(); }
	void KeepReplay(uint8 Medals, float Seconds) { ReplayMedals = Medals; ReplaySeconds = FMath::Max(Seconds, 1.f); }

	// ---- Runs report here, on every machine
	void RegisterRun(ABCMissionRun* Run);
	void UnregisterRun(ABCMissionRun* Run);
	bool IsLocalMember(const ABCMissionRun* Run) const;
	void OnRunPhase(ABCMissionRun* Run, bool bFirst);
	void OnRunStage(ABCMissionRun* Run, bool bFirst);
	void OnRunSpeech(ABCMissionRun* Run);

	// ---- Server, for runs
	/** One run at a time may turn the clock and the weather. */
	bool ClaimWorld(ABCMissionRun* Run);
	void ReleaseWorld(ABCMissionRun* Run);
	/** Pays and books. Returns the cents each member received. */
	int32 ApplyEffects(const FBCEffectsDef& Effects, const TArray<TObjectPtr<APlayerState>>& Members, APlayerState* Leader);
	void RecordDone(const FBCMissionDef& Def, FName Ending, uint8 Medals, float Seconds, APlayerState* Leader);
	void OnCheckpoint(ABCMissionRun* Run);
	void OnRunOver(ABCMissionRun* Run, bool bPassed);
	/** Gives guns back to this character as soon as there is a body with free hands. */
	void OweWeapons(const FBCOwedWeapons& Weapons);
	/** Cleaned up when nobody is near. */
	void AddLeftover(AActor* Actor);
	/** Whoever waits somewhere with this job, or null while they are not there. */
	AActor* FindGiver(FName Mission) const;
	/** Server: a new game of the town is about to begin with its first scene. The screen stays dark until then. */
	bool IsOpeningDue() const;
	/** The giver of a job that has just begun, if they are who the job wants there: the same body goes on. */
	APawn* TakeGiver(FName Mission, const FBCAISpawn& Wanted);
	ABCMissionRun* StartRun(const FBCMissionDef& Def, APlayerState* Starter, const TArray<APlayerState*>& Crew, const FVector& Anchor, const FBCMissionCheckpoint* Saved = nullptr);
	/** Requirements, except those that can change within minutes: Refusal tells about these. */
	bool IsAvailable(const FBCMissionDef& Def, const APlayerState* For, FString& OutRefusal) const;

	// ---- Server, from players
	void AnswerChapter(APlayerState* Player, bool bNow);
	bool JoinRun(APlayerState* Player, int32 Serial);
	void Collect(APlayerState* Player, int32 Index);
	/** Accepting the work of somebody who stands in front of the player. */
	bool AcceptOffer(APlayerState* Player, FName Id);
	/** The small game has one job at first. Once it has been turned down there is other work too. */
	void RefuseOffer(FName Id);
	/** False in the small game until its big job is done, turned down or given up: until then there is no other work and no meeting. */
	bool IsWorldOpen() const;
	/** A chapter, or the big job of the small game: a gold star and the word STORY. */
	bool IsMainWork(const FBCMissionDef& Def) const;
	FBCUIJobCard GetCard(const FBCMissionDef& Def) const;
	/** Within three hours of the hour the mission is written for. Any machine. */
	bool IsMissionHour(const FBCMissionDef& Def) const;
	void AnswerWait(APlayerState* Player, int32 Serial, bool bAgree);
	virtual int32 GetNextStoryDay() const override;
	virtual FString GetRememberedDate() const override;
	virtual FString GetDateNote() const override;

	// ---- Local
	void ShowOffer(FName Id) { LocalOffer = Id; }
	/** Exactly Clyde and Bonnie are here, a computer partner included: they read the texts as they were written. */
	bool IsPairPlaying() const;

	// ---- IBCMissionsInterface
	virtual bool GetMissionView(const APlayerState* Player, FBCMissionView& Out) const override;
	virtual bool IsListening(const APlayerState* Player) const override;
	virtual bool IsMissionDone(FName MissionId) const override { return FindRecord(MissionId) != nullptr; }
	virtual float GetFame() const override { return Fame; }
	virtual float GetSympathy() const override { return Sympathy; }
	virtual bool IsMissionActor(const AActor* Actor) const override;
	virtual bool IsGiver(const AActor* Actor) const override;
	virtual bool HoldsPlace(FName Place) const override;
	virtual bool IsFightingCrooks(const AActor* Shooter) const override;
	virtual bool KeepsOpen(FName Place) const override;
	virtual bool WantsRobbery(FName Place) const override;
	virtual bool IsHushed(const FVector& Where) const override;
	virtual bool StartMission(FName MissionId, APlayerState* By) override;
	virtual void AddFame(float Points) override;
	virtual void AddSympathy(float Points) override;
	virtual void SetFlag(FName Flag, const FString& Value) override;
	virtual FString GetFlag(FName Flag) const override { return Flags.FindRef(Flag); }
	virtual void SetEncountersBlocked(FName Source, bool bBlocked) override;
	virtual FString ExportSave() const override;
	virtual bool ImportSave(const FString& Json) override;

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("missions"); }
	virtual FString WriteSave() const override { return ExportSave(); }
	virtual void ReadSave(const FString& Text, int32 Version) override { ImportSave(Text); }

	// ---- IBCInteractionProviderInterface
	virtual void AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked) override;

	// ---- IBCUIProvider
	virtual void GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const override;
	virtual bool GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const override;
	virtual void GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const override;
	virtual void GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const override;
	virtual bool GetUIMission(const APlayerController* Player, FBCUIMission& Out) const override;
	virtual bool GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const override;
	virtual bool RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount) override;

	// ---- UActorComponent
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	UFUNCTION() void OnRep_Found();

	UPROPERTY(Replicated) TArray<FBCMissionRecord> Done;
	UPROPERTY(Replicated) TArray<FBCMissionOffer> Offers;
	UPROPERTY(Replicated) FBCNextChapter Next;
	UPROPERTY(Replicated) FBCWaitCall WaitCall;
	UPROPERTY(Replicated) float Fame = 0.f;
	UPROPERTY(Replicated) float Sympathy = 20.f;
	/** One bit per collectible, in the order of the library. */
	UPROPERTY(ReplicatedUsing = OnRep_Found) TArray<uint8> Found;

private:
	/** Plays the whole story: BCStoryTest.h. */
	friend class FBCStoryPlayer;
	struct FLeftover
	{
		TWeakObjectPtr<AActor> Actor;
		double Since = 0.0;
	};
	/** A person waiting with work. */
	struct FGiver
	{
		FName Mission;
		TWeakObjectPtr<AActor> Actor;
		FName Resident;
		/** What somebody who has taken the place of a dead one says first. */
		FString Greeting;
	};

	void Listen(const TCHAR* Tag);
	void OnEvent(const FBCEvent& Event);
	void ServerSecond();
	void UpdateOffers();
	/** The mission that was finished last was of the same kind, and a day has not passed since. */
	bool IsTooAlike(const FBCMissionDef& Def) const;
	/** Leaves the story and at most MaxOffers side missions: those that are tied to a day first, then by their turn. */
	void LimitOffers(TArray<FBCMissionOffer>& InOut);
	/** Lived hours at which a side mission was offered for the first time, and those that have made room. */
	TMap<FName, double> OfferedSince;
	TArray<FName> StoodBack;
	FName LastSide;
	double LastSideHours = 0.0;
	void UpdateGivers();
	/** The small game: whoever shot the one with the job, or robbed the bank without a word to them. */
	void GoOnWithoutGiver();
	void CountOwnRobbery(const FBCEvent& Event);
	void UpdateChapter();
	/** The small game of Grapevine: its first scene, once, in a new game. */
	void UpdateOpening();
	/** The small game: what people in its towns have read about the crew before the first day. */
	void TellTowns() const;
	/** The calendar waits for the story. */
	void UpdateDate();
	/** The calendar jumps over weeks that nobody plays: the clock goes to the hour of the chapter with it. */
	void GoToHourOf(const FBCMissionDef& Chapter);
	/** The chapter that is being played, or the one that can be played next, on its day or later. */
	const FBCMissionDef* FindNextChapter() const;
	/** What a card and the journal say. */
	FString DateOf(const FBCMissionDef& Def) const;
	void UpdateLeftovers();
	void UpdateCrews();
	void AddPlayerComponents();
	void SendMood();
	void ReleaseGiver(FGiver& Giver);
	void ReleaseGivers(FName Mission);
	FVector GiverPlace(const FBCMissionDef& Def) const;
	bool IsFlagOn(FName Flag, const FString& Wanted) const;
	bool IsRunning(FName Mission) const;
	bool IsFound(int32 Index) const { return Found.IsValidIndex(Index / 8) && (Found[Index / 8] & (1 << (Index % 8))) != 0; }
	void MarkFound(int32 Index);
	void UpdateLocalCollectibles();
	APlayerController* GetLocalPlayer() const;
	UBCMissionPlayerComponent* GetPlayerComponent(const APlayerController* Player) const;
	void Raise(const TCHAR* Tag, FName Name, float Amount, AActor* Instigator = nullptr, const FVector& Position = FVector::ZeroVector) const;
	FString MedalText(const FBCMissionDef& Def, int32 Index) const;

	UPROPERTY(Transient) TArray<TObjectPtr<ABCMissionRun>> Runs;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<AStaticMeshActor>> LocalCollectibles;

	mutable TSharedPtr<FBCMissionLibrary> Library;
	TSharedPtr<FBCEncounterDirector> Encounters;
	TArray<TPair<FGameplayTag, FDelegateHandle>> Listening;

	TMap<FName, FString> Flags;
	TWeakObjectPtr<ABCMissionRun> WorldOwner;
	TArray<FLeftover> Leftovers;
	TArray<FGiver> Givers;
	/** Offered the job that has just begun, and wait for the job to take them over. */
	TArray<FGiver> Parting;
	TSet<FName> EncounterBlocks;
	int32 LastSerial = 0;
	double NextSecond = 0.0;
	double ChapterReady = 0.0;
	/** Seen, or not wanted: a saved game. */
	bool bOpeningSettled = false;
	/** A saved game: only when they never saw it, and still stand where it begins. */
	bool bOpeningAgain = false;
	/** Since when only a friend is missing who still chooses a character; 0: nobody is waited for. */
	double OpeningWaits = 0.0;
	double NextWaitLine = 0.0;
	FName Postponed;
	double PostponedUntil = 0.0;
	bool bPostponedForHour = false;
	/** No chapter begins by itself before this. */
	double QuietUntil = 0.0;
	/** The run that ended here was sad: its minute goes on. On the server only. */
	double HushedUntil = 0.0;
	/** World seconds: from then on the job of the bank begins without the one who gave it, also for somebody who has left it before. */
	double AloneAfter = 0.0;
	FVector HushedAt = FVector::ZeroVector;
	/** They have been told when it goes on. */
	FName ToldHourOf;
	void CallWait(FName Mission, APlayerState* By);
	void UpdateWait();
	/** Missions and flags it needs are there; only the day may be missing. */
	bool HasGrounds(const FBCMissionDef& Def) const;
	bool IsStillHere(const FBCMissionDef& Def) const;
	/** A run to continue once somebody of its crew is in the world. */
	struct FResuming
	{
		FName Id;
		TSharedPtr<FBCMissionCheckpoint> Point;
		TArray<FName> Crew;
		double Since = 0.0;
	};
	TArray<FResuming> Resuming;
	/** Missions of a saved game that have changed since: they begin again, and their players are told. */
	TArray<FString> BegunAgain;
	void TellBegunAgain();
	/** This world is a copy in which one finished mission is played again. It is thrown away afterwards: only the medals reach the game. */
	FName Replay;
	int32 ReplayCrew = 0;
	bool bReplayBegun = false;
	double ReplayEnds = 0.0;
	uint8 ReplayMedals = 0;
	float ReplaySeconds = 0.f;
	void UpdateReplay();
	/** The choices of this mission are open again, the date is its own. */
	void PrepareReplay(const FBCMissionDef& Def);
	/** Back in the game itself. */
	void TakeReplayMedals();
	TArray<FBCOwedWeapons> OwedWeapons;
public:
	/** The car that missions put at the kerb for a crew on foot. There is one for all of them, and it follows. */
	TWeakObjectPtr<APawn> HelpCar;
private:
	void PayWeapons();
	TSet<TWeakObjectPtr<APlayerState>> KnownPlayers;

	// Local
	FName LocalOffer;
	FName Tracked;
	/** Since when nothing has happened in the step the player is at: then its second sentence helps. This machine only. */
	mutable uint32 StuckAt = 0;
	mutable double StuckSince = 0.0;
	mutable double StuckNear = 0.0;
	TSet<int32> AnsweredInvites;
	TSet<int32> SeenResults;
	FName AnsweredChapter;
	TArray<uint8> ShownFound;
	bool bFoundKnown = false;
	double NextLocal = 0.0;
	double NextPickup = 0.0;
};
