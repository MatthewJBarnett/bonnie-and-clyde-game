#pragma once

#include "BCMissionDef.h"
#include "BCMissionTypes.h"
#include "BCTypes.h"
#include "GameFramework/Info.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "BCMissionRun.generated.h"

class ABCMissionProp;
class APawn;
class UBCMissionsComponent;

/** One person, car or thing a mission made or borrowed. Server only. */
struct FBCMissionSlot
{
	enum class EState : uint8
	{
		/** Known, but nobody is near enough for it to exist. */
		Waiting,
		Live,
		/** Taken along, sent away, or finished with. */
		Gone,
		Lost
	};

	FName Key;
	/** Points into the mission's data, which outlives the run. Null for companions. */
	const FBCSpawnDef* Def = nullptr;
	EState State = EState::Waiting;
	TWeakObjectPtr<AActor> Actor;
	FVector Place = FVector::ZeroVector;
	float Yaw = 0.f;
	/** The key is a person one of the members plays: no copy is made. */
	bool bPlayed = false;
	FName Resident;
	bool bHostile = false;
	/** For cars that come back from a checkpoint. */
	FBCVehicleRecord Record;
	bool bHasRecord = false;
	/** Place is where it really stood, height included. */
	bool bExact = false;
	EBCPlaceSlot Surface = EBCPlaceSlot::Open;
	/** The driver from the data has taken the wheel once. */
	bool bDriverIn = false;
	/** Seat to take in another slot's car as soon as both exist. */
	FName RideKey;
	int32 RideSeat = INDEX_NONE;

	/** What the run has told it to do. */
	enum class EOrder : uint8 { None, Tail, Path, Hold };
	EOrder Order = EOrder::None;
	TWeakObjectPtr<AActor> Leader;
	TArray<FVector> Route;
	int32 RouteStep = 0;
	/** Metres per second; 0 for a natural pace. */
	float Pace = 0.f;
	bool bArrived = false;
	bool bWaitForUs = false;
	double NextThink = 0.0;
	double NearSince = -1.0;
	/** Since when they wait to appear because somebody looks there. */
	double SeenSince = -1.0;
	/** People on a path: the shortest distance to the next point so far, and since when it has not become shorter. */
	double BestGap = -1.0;
	double BestSince = 0.0;

	/** 0 to 1. */
	float Suspicion = 0.f;
};

/** Everything needed to begin again from a stage. Server only. */
struct FBCMissionCheckpoint
{
	struct FPerson
	{
		FName CastId;
		FTransform Transform;
		FName VehicleKey;
		int32 Seat = INDEX_NONE;
		/** The car they sat in when it was not one of the mission. */
		TWeakObjectPtr<AActor> OwnCar;
		FBCVehicleRecord OwnRecord;
		TArray<FBCLoadoutEntry> Loadout;
		FName Equipped;
	};

	bool bValid = false;
	int32 Stage = 0;
	TArray<FBCMissionSlot> Slots;
	TArray<FPerson> People;
	FBCEffectsDef Pending;
	TMap<FName, int32> Carried;
	FName Ending;
	FString EndingText;
	FName Music;
	FName Grade;
	FName Weather;
	float Seconds = 0.f;
	int32 Kills = 0;
	int32 Shots = 0;
	int32 Hits = 0;
	float CarHealth = 1.f;
	bool bHurt = false;
	bool bDetected = false;
	float Heat = 0.f;
	bool bLimp = false;
	bool bDisarmed = false;
	/** What was put aside for as long as they are disarmed. */
	TMap<FName, TArray<FBCLoadoutEntry>> TakenWeapons;
	TMap<FName, FName> TakenEquipped;
	/** Who the story followed. */
	FName Star;
	/** The stage whose second tasks are open, or -1. */
	int32 FriendStage = INDEX_NONE;
	/** "<place>/<kind of door>" to what the mission wants of it. */
	TMap<FName, FName> Doors;
	/** The robbery of this mission is behind them: trying again must not fill the drawers. */
	bool bRobbed = false;
	/** What was in the sacks then: cents, whose job, and how heavy. */
	int64 SackCents = 0;
	int32 SackJob = 0;
	float SackWeight = 0.f;
};

/**
 * One mission or encounter being played by up to six people. The server runs it; everybody receives the state below in full, so that somebody who joins
 * late sees the same task, line, question and scene. Always relevant: it is a few hundred bytes and changes every few seconds.
 */
UCLASS()
class BCMISSIONS_API ABCMissionRun : public AInfo
{
	GENERATED_BODY()

public:
	ABCMissionRun();

	// ---- Any machine
	const FBCMissionDef* GetDef() const;
	/** Null before it starts and after the last stage. */
	const FBCStageDef* GetStage() const;
	bool IsMember(const APlayerState* Player) const;
	bool IsViewer(const APlayerState* Player) const { return Scene.Serial != 0 && Scene.Viewers.Contains(Player) && !Scene.Away.Contains(Player); }
	/** They have stepped out of the camera of the scene that is on. */
	bool IsAway(const APlayerState* Player) const { return Scene.Serial != 0 && Scene.Away.Contains(Player); }
	/** Any machine: they speak or are looked at in this scene or talk. */
	bool IsInScene(const APlayerState* Player) const;
	/** What to do now, with a default for stages without a text. */
	FString GetObjectiveText() const;
	/** Takes out the two stars round the word that the instruments paint yellow, for a button or a list. Checked by tools/goal-stars.py. */
	static FString NoStars(const FString& Goal) { return Goal.Replace(TEXT("*"), TEXT("")); }
	/** Any machine: cast ids of everybody who plays along, in the order they joined, the computer's partner last. */
	void GetParty(TArray<FName>& Out) const;
	/** A text of this mission as this party reads it. */
	FString Words(const FString& Text) const;
	float GetServerTime() const;
	/** Any machine: lines are spoken and the job waits for them, so that Space or a click go on to the next one. Not in a scene, which has rules of its own. */
	bool IsListening() const;
	bool IsHushed() const { return HushUntil > 0.f && GetServerTime() < HushUntil; }
	float GetTimeLeft() const { return TimerEnd > 0.f && !bHeld ? FMath::Max(0.f, TimerEnd - GetServerTime()) : -1.f; }
	const FBCMissionUse* FindUse(const AActor* Actor) const;
	/** Any machine: this second task is open for this player. The one whose part it is has enough to do. */
	bool IsFriendJobFor(const FBCMissionFriendJob& Job, const APlayerState* Player) const;
	int32 GetMissionIndex() const { return Serial; }
	/** This mission has the place for itself. */
	bool HoldsPlace(FName Place) const;
	/** Any machine: the task of the moment is inside this house, so its door is open whatever the hour. */
	bool LeadsInside(FName Place) const;
	/** The task of the moment is the robbery of this place, or leads straight up to it. */
	bool WantsRobbery(FName Place) const;

	UPROPERTY(ReplicatedUsing = OnRep_Phase) FName MissionId;
	/** Tells runs of the same mission apart. */
	UPROPERTY(Replicated) int32 Serial = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Phase) EBCRunPhase Phase = EBCRunPhase::Preparing;
	UPROPERTY(ReplicatedUsing = OnRep_Stage) int16 StageIndex = INDEX_NONE;
	UPROPERTY(ReplicatedUsing = OnRep_Members) TArray<TObjectPtr<APlayerState>> Members;
	/** Whoever began it: ties are decided their way. */
	UPROPERTY(Replicated) TObjectPtr<APlayerState> Leader;
	/** The one the story follows now, a cast id or none. */
	UPROPERTY(Replicated) FName Star;
	UPROPERTY(Replicated) TArray<FBCMissionMarker> Markers;
	UPROPERTY(Replicated) TArray<FBCMissionUse> Uses;
	/** Second tasks: see FBCFriendDef. Empty for one player. */
	UPROPERTY(Replicated) TArray<FBCMissionFriendJob> FriendJobs;
	UPROPERTY(Replicated) int16 Count = 0;
	UPROPERTY(Replicated) int16 Needed = 0;
	/** Server time, 0 for none. */
	UPROPERTY(Replicated) float TimerEnd = 0.f;
	/** The time of this way is up; they go on all the same. */
	UPROPERTY(Replicated) bool bLate = false;
	/** Everybody is in the hands of the law: the job waits. */
	UPROPERTY(Replicated) bool bHeld = false;
	/** 0 to 200 for 0 to 1; 255 hides it. */
	UPROPERTY(Replicated) uint8 Meter = 255;
	UPROPERTY(Replicated) FString MeterLabel;
	/** Somebody has been left behind: the goal is to get back to them, and until when (server time). None: nobody. */
	UPROPERTY(Replicated) FName LeftBehind;
	UPROPERTY(Replicated) float BehindUntil = 0.f;
	/** Says so, with a mark, before it fails. Seconds: what is left. */
	void WarnBehind(FName Key, bool bFar, float Seconds);
	/** The nearest car that is theirs: owned, driven last, or put there for them. */
	APawn* FindOwnCar() const;
	/** Somebody has drawn a gun before the job asked for it. True when it went on from there. */
	bool TickGun();
	/** The small game. Whoever gives the job has been shot: at the beginning it goes on without them, at the end there is nobody to go back to. */
	bool GoOnWithoutGiver();
	/** The one who gave this job is the one who pays for it. With a bank the money is in the bank. */
	bool IsPaidByGiver() const;
	/** The money of this job lies where somebody fell, or the police have it: whoever tries again has it on the back. */
	void BringSack(bool bArrested);
	/** Sacks of the places that this job is about. */
	void FindSacks(TArray<AActor*>& Out) const;
	UPROPERTY(ReplicatedUsing = OnRep_Speech) FBCMissionSpeech Speech;
	UPROPERTY(Replicated) FBCMissionBallot Ballot;
	UPROPERTY(Replicated) FBCMissionScene Scene;
	/** Members who want to go on, for the scene or line whose number is SkipSerial. */
	UPROPERTY(Replicated) TArray<TObjectPtr<APlayerState>> SkipVotes;
	UPROPERTY(Replicated) uint16 SkipSerial = 0;
	UPROPERTY(ReplicatedUsing = OnRep_Music) FName Music;
	/** Server time. Somebody has died, or it is sad: until then nobody near them chats, and no advice appears. */
	UPROPERTY(Replicated) float HushUntil = 0.f;
	/** color, sepia, newsreel, noir or none. */
	UPROPERTY(Replicated) FName Grade;
	UPROPERTY(Replicated) FBCMissionResult Result;

	/** Tells this machine everything again: used when the game state arrives after the run. */
	void Refresh();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	// ---- Server
	/** Anchor: where an encounter happens. Saved: goes on from there instead of the first stage. */
	void Begin(UBCMissionsComponent* InOwner, const FBCMissionDef& InDef, int32 InSerial, APlayerState* Starter, const TArray<APlayerState*>& Crew, const FVector& InAnchor,
		const FBCMissionCheckpoint* Saved = nullptr);
	bool AddMember(APlayerState* Player);
	/** bWished: they do not want to come back. Without it the run takes them in again as soon as they are there. */
	void RemoveMember(APlayerState* Player, bool bWished = false);
	void CastVote(APlayerState* Player, int32 BallotSerial, int32 Option);
	void VoteSkip(APlayerState* Player, int32 ForSerial);
	/** Out of the camera of a scene, or back into it. Whoever is part of the scene stays. */
	void StepOut(APlayerState* Player, bool bOut);
	/** A member used a person, a car or a thing of this run. */
	void HandleUse(AActor* Thing, APawn* By);
	/** The small game: whoever gave this job waits for its end, and no shot of ours hits them by chance. */
	bool IsWaitingGiver(const AActor* Actor) const;
	/** Criminals whom this job is about stand or fight within 60 m of Shooter, or did three seconds ago. */
	bool IsFightingCrooks(const AActor* Shooter);
	/** One click and a white flash for whoever took the picture. The others hear it. */
	UFUNCTION(NetMulticast, Unreliable) void MulticastPicture(APawn* By);
	void HandleEvent(const FBCEvent& Event);
	void GiveUp();
	bool Owns(const AActor* Actor) const;
	/** Somebody with this character dropped out and may take their place again. */
	bool WantsBack(FName CastId) const { return LostMembers.Contains(CastId); }
	/** By their own will, with "Leave this job": nobody is put back into it. */
	bool HasLeft(FName CastId) const { return LeftByWish.Contains(CastId); }
	/** The guns are put aside for this stage. */
	bool IsDisarmed() const { return bDisarmed; }
	/** For a saved game. */
	void GetTakenWeapons(TArray<FBCOwedWeapons>& Out) const;
	bool IsOver() const { return Phase == EBCRunPhase::Over; }
	const FBCMissionCheckpoint& GetCheckpoint() const { return Checkpoint; }
	const FVector& GetAnchor() const { return Anchor; }

	/** Tests: finishes the stage as if somebody had done it. Option picks the answer of a choice. */
	void DebugCompleteStage(int32 Option);
	bool DebugIsStageOpen() const { return Phase == EBCRunPhase::Playing && StageIndex >= 0; }
	void SetTesting(bool bInTesting) { bTesting = bInTesting; }
	int32 CountMissing() const;
	/** Tests on a part of the map: nobody is teleported to where the ground is missing. */
	void SetPaper(bool bInPaper) { bPaper = bInPaper; }

protected:
	UFUNCTION() void OnRep_Phase();
	UFUNCTION() void OnRep_Stage();
	UFUNCTION() void OnRep_Members();
	UFUNCTION() void OnRep_Speech();
	UFUNCTION() void OnRep_Music();

private:
	/** The automatic test looks at where the task is. */
	friend class FBCSliceBot;
	/** The check after a build: BCNextCheckLast.cpp. */
	friend class FBCNextCheck;
	/** Plays the whole story: BCStoryTest.h. */
	friend class FBCStoryPlayer;

	// ---- BCMissionRunServer.cpp: course of the run
	void ServerTick(float DeltaSeconds);
	void SetPhase(EBCRunPhase NewPhase);
	void ApplySetup(bool bResuming);
	void ApplyWeather(bool bInstant);
	void GoTo(int32 Index);
	void OpenStage(int32 Index);
	/** The stage is done; Label none goes on with the next one. */
	void CloseStage(FName Label);
	void TakeCheckpoint(int32 Index);
	void Restore();
	/** Final: the whole party is out of it, so also a stage that goes on when it is lost ends here. */
	void Fail(const FString& Reason, bool bFinal = false);
	/** The stage was lost, and the story goes on from there: see FBCStageDef::OnFail. */
	void LoseStage();
	/** Stage.Hour is far from now, and nobody outside this mission would be dragged along. */
	bool ShouldWaitFor(const FBCStageDef& Stage) const;
	/** The stage that begins when the crew has decided about waiting. */
	int32 WaitingStage = INDEX_NONE;
	int32 AskedHour = INDEX_NONE;
	bool bStageLost = false;
	bool bCheckpointNext = false;
	void Pass();
	void Finish(bool bPassed);
	void ReleaseEverybody();
	void ReleaseEverything(bool bNow);
	bool CheckFailures(float DeltaSeconds);
	void AddEffects(const FBCEffectsDef& Effects);
	/** What a finished task leaves behind in the world: a dead telephone line, a car across the road, an open door. */
	void LeaveMarks(const FBCStageDef& Stage);
	/** Remembers what the mission wants of a door and does it. */
	void OrderDoor(FName Key, FName What);
	/** As they were before the mission. Doors with somebody near stay as they are, so that nobody is locked in. */
	void PutDoorsBack(bool bEvenIfNear);
	/** The place is as if nobody had robbed it today. */
	void ResetPlaces();
	/** Whoever explains the thing in front of the players goes and stands beside it. */
	void BringSpeaker(const FBCStageDef& Stage);
	bool IsFlagSet(FName Flag) const;
	void OpenBallot(EBCBallotKind Kind, const FString& Question, const TArray<FString>& Options, float Limit);
	/** The option chosen, or -1 while the vote goes on. */
	int32 CountBallot();
	void CloseBallot();
	void Raise(const TCHAR* Tag, FName Name, float Amount, AActor* EventInstigator = nullptr) const;

	// ---- people who play
	void GetPeople(TArray<APawn*>& Out, bool bAbleOnly) const;
	APawn* NearestPerson(const FVector& To, double* OutDistance = nullptr, bool bAbleOnly = true) const;
	bool IsAnyoneAble() const;
	void TeleportMembers(const FBCPlaceDef& Place);
	/** Alone: become this person. Together: whoever plays them is in the light. */
	void SwitchTo(FName Character);
	/** The change of bodies is refused at the wheel, while the ground loads and while somebody is down. Tries until it works, for a few seconds. */
	void TrySwitch();
	/** The person a task is about does not exist, or is the only player: nobody could ever do it. */
	bool IsNobodyThere(FName Key, float DeltaSeconds);
	void GiveWeapons(const TMap<FName, int32>& Weapons);
	void SetDisarmed(bool bOn);
	/** Everything that was taken, or only what belongs to this character. */
	void ReturnWeapons(FName Only = NAME_None);
	void SetLimping(bool bOn);
	/** The time was up, or a rival was faster, on a stage that has to be gone to its end. */
	void BeLate(const FBCStageDef& Stage);
	void SetHidePartner(bool bOn);
	void LockViewers(bool bOn);
	/** Whoever has gone too far from the scene to hear it sees it again. */
	void KeepNear();
	/** Whose choice it is: the one whose part this is, else whoever began the mission. */
	APlayerState* PickDecider() const;

	// ---- speech
	void QueueLines(const TArray<FBCLineDef>& Lines);
	void PrepareSceneLines(const FBCStageDef& Stage);
	/** Who says what in this party. Decided once, so that everybody hears the same. */
	void ResolveLines(const TArray<FBCLineDef>& Written, TArray<FBCLineDef>& Out);
	/** Seconds of quiet between two lines. */
	static constexpr float SpeechGap = 0.15f;
	/** Seconds between the announcement of a line and its first word: friends need a moment to hear of it. */
	float GetSpeechLead() const { return Members.Num() > 1 ? 0.15f : 0.f; }
	void TickSpeech(float Now);
	void Speak(const FBCLineDef& Line);
	void StopSpeech();
	FString SpeakerName(FName Speaker) const;
	float LineSeconds(const FBCLineDef& Line) const;
	bool IsSkipped(int32 ForSerial) const;
	/** One press, one line. True when the last one is over. */
	bool TickTalk();
	void AskChoice(const FBCStageDef& Stage);
	/** Whoever is dead, down or gone says nothing more. */
	bool IsSilenced(FName Speaker);
	void Gesture(AActor* Actor, FName Clip, AActor* Facing);

	// ---- BCMissionRunActors.cpp: people, cars and things
	void AddSpawns(const TArray<FBCSpawnDef>& Spawns, bool bHostileCrowd);
	void AddSlot(const FBCSpawnDef& Spawn, FName Key, int32 Index, int32 Total);
	void AddCompanion(FName Id);
	void TickSlots(float DeltaSeconds);
	/** False while the ground there has not loaded. */
	bool Wake(FBCMissionSlot& Slot);
	/** They come even while somebody looks. */
	bool IsNeededNow(const FBCMissionSlot& Slot) const;
	void FillPerson(const FBCMissionSlot& Slot, struct FBCAISpawn& Out) const;
	AActor* WakePerson(FBCMissionSlot& Slot, const FTransform& Where);
	AActor* WakeVehicle(FBCMissionSlot& Slot, const FTransform& Where);
	AActor* WakeThing(FBCMissionSlot& Slot, const FTransform& Where);
	void ApplyBehavior(FBCMissionSlot& Slot);
	void SeatRiders();
	void TickOrder(FBCMissionSlot& Slot, double Now);
	void Dismiss(FBCMissionSlot& Slot, bool bNow);
	FBCMissionSlot* FindSlot(FName Key);
	const FBCMissionSlot* FindSlot(FName Key) const;
	/** All members of a group for its key, or the one slot. */
	void FindSlots(FName Key, TArray<FBCMissionSlot*>& Out);
	/** The actor behind a key: a slot, a player by character, the partner. Null when it does not exist (yet). */
public:
	AActor* FindActor(FName Key) const;

private:
	AActor* FindCast(FName CastId) const;
	/** Somebody has to stand there in a scene, although nobody plays them. */
	AActor* StandIn(FName CastId, const FVector& Near);
	void RemoveStandIns();
	FVector PlaceOf(const FBCPlaceDef& Place, EBCPlaceSlot* OutSlot = nullptr) const;
	/** For somebody at the wheel: where the road passes a house that lies back from it. Radius in metres. */
	FVector CarGoal(const FBCPlaceDef& Place, float Radius) const;
	/** Whoever speaks during a task on the move, and is one of the known faces, comes along. */
	void BringCompany(const FBCStageDef& Stage);
	/** More people than seats: another car stands behind the first. */
	void ParkSpareCars(const AActor* Car);
	/** The next task is a drive and nothing to drive is near: the car they had last stands there, or a Ford. */
	void EnsureCar(const FBCStageDef& Stage);
	/** A time limit is never shorter than the way there. */
	void AllowTime(const FBCStageDef& Stage);
	/** Who is not taken along by a teleport, because the next task is to fetch them. */
	FName GetLeftBehind() const;
	/** After three failures: done as if it had worked, and everybody stands where it leads. True while it is at it. */
	bool PassLostStage(double Now);
	/** The car this hot-wiring is about, by its key, or none. */
	FName GetWiredCar(const FBCStageDef& Stage) const;
	/** A picked lock lets everybody in, wherever the house has its doors. */
	void OpenPicked(const FBCStageDef& Stage);
	/** The longest distance for a look at something, in metres. */
	float LookReach = 0.f;
	/** In world seconds: until then shots at them are not reported. */
	double CrooksUntil = -1.0;
	/** failIf distance counts only from the moment they have been together. */
	bool bWasNear = false;
	double FirstGap = -1.0;
	TWeakObjectPtr<AActor> LastCar;
	int32 LostStage = INDEX_NONE;
	int32 LostTimes = 0;
	/** Tasks that were lost and went on all the same (onFail, failGoto). For the tests: such a task is not one that was done. */
	int32 LostParts = 0;
	int32 PassUntil = INDEX_NONE;
	bool bSpareCars = false;
	/** With the right height. */
	FVector GroundOf(const FBCPlaceDef& Place) const;
	/** True while an arrest holds up the job. */
	bool WaitOutArrest(float DeltaSeconds);
	/** With friends in Grapevine: who has been arrested or shot since the checkpoint. */
	TArray<TWeakObjectPtr<const APlayerState>> FallenSince;
	/** Whom the police were after in this escape. The others have nothing to get away from. */
	TArray<TWeakObjectPtr<const APlayerState>> Hunted;
	void OrderTail(FBCMissionSlot& Slot, AActor* Whom);
	void OrderPath(FBCMissionSlot& Slot, const TArray<FBCPlaceDef>& Path, float Pace, bool bWaitForUs);
	void OrderHold(FBCMissionSlot& Slot);
	/** Alive, or not made yet. */
	bool IsSlotFine(const FBCMissionSlot& Slot) const;
	bool IsSlotBeaten(const FBCMissionSlot& Slot) const;

	// ---- BCMissionRunStages.cpp: the tasks
	void StartTask(const FBCStageDef& Stage);
	/** True when it is done. */
	bool TickTask(const FBCStageDef& Stage, float DeltaSeconds);
	void StopTask();
	void StartScene(const FBCStageDef& Stage);
	bool TickScene(const FBCStageDef& Stage);
	void EndScene();
	bool TickDialogue(const FBCStageDef& Stage);
	bool TickSneak(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickChase(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickFollow(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickEscort(FName Key, const FBCPlaceDef& To, float DeltaSeconds);
	bool TickRace(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickDefend(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickPhotograph(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickHoldUp(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickMinigame(const FBCStageDef& Stage, float DeltaSeconds);
	void OnMinigameDone(const FBCMinigameResult& GameResult);
	bool IsArrived(const FVector& Where, float RadiusMetres, bool bInVehicle, bool bOnFoot) const;
	void TrainOrders(const FBCStageDef& Stage);
	void TickTrain();
	bool TickRob(const FBCStageDef& Stage, float DeltaSeconds);
	bool TickEnter(const FBCStageDef& Stage, float DeltaSeconds);
	/** After something was done by hand: the lines that belong to it, then on. */
	bool TickAfterUse(const FBCStageDef& Stage);
	bool HasItem(FName Item, int32 Wanted) const;
	void SpendItem(FName Item, int32 Wanted);
	void StartGame(const FBCStageDef& Stage);
	void StartRivals(const FBCStageDef& Stage);

	void ClearMarkers();
	void MarkPlace(const FVector& Where, float RadiusMetres, EBCMarkerKind Kind, const FString& Label);
	void MarkKey(FName Key, EBCMarkerKind Kind, const FString& Label);
	void RefreshMarkers();
	void SetTimer(float FromNow);
	void SetMeter(float Value, const TCHAR* Label);
	void SetCount(int32 NewCount, int32 NewNeeded);
	/** A prompt on the person or car of a key, or null for the place. */
	void OfferUse(FName Key, const FVector& Where, const FString& Label, float Hold, float Range);
	void ClearUses();
	void Dirty();

	UPROPERTY(Transient) TObjectPtr<UBCMissionsComponent> Owning;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> StandIns;
	/** The invisible prompt of the current task. */
	UPROPERTY(Transient) TObjectPtr<ABCMissionProp> UsePoint;
	// ---- second tasks, one entry for each of FriendJobs
	int32 FriendStage = INDEX_NONE;
	UPROPERTY(Transient) TArray<TObjectPtr<ABCMissionProp>> FriendPoints;
	TArray<int32> FriendSteps;
	double NextFriendLook = 0.0;
	/** World time until which the people of a sneak look the other way, and from which on it can be tried again. */
	double DistractedUntil = 0.0;
	double NextDistraction = 0.0;
	/** Stage: the one that brings them, or -1 for none. */
	void OpenFriends(int32 Stage);
	void TickFriends();
	/** True when this was the prompt of a second task. */
	bool UseFriendPoint(const AActor* Thing);
	bool IsOnWatch(const APawn* Person) const;
	/** In a chapter everybody sees the scene: whoever is far away is brought there. */
	void FetchViewers(const FVector& First);
	UPROPERTY(Transient) TObjectPtr<AActor> GameSession;

	const FBCMissionDef* Def = nullptr;
	FVector Anchor = FVector::ZeroVector;
	TArray<FBCMissionSlot> Slots;
	FBCMissionCheckpoint Checkpoint;
	/** Booked when the mission is passed, so that starting again cannot pay twice. */
	FBCEffectsDef Pending;
	/** Mission things in the crew's hands. */
	TMap<FName, int32> Carried;
	FName Ending;
	FString EndingText;

	// Course
	double PhaseSince = 0.0;
	double StageSince = 0.0;
	bool bClosing = false;
	bool bOwnsWorld = false;
	bool bTesting = false;
	bool bPaper = false;
	FName WantedStar;
	double WantedUntil = 0.0;
	double NextSwitch = 0.0;
	TWeakObjectPtr<AActor> SwitchCar;
	float NobodyFor = 0.f;
	bool bBegun = false;
	float Seconds = 0.f;
	float AllDownFor = 0.f;
	float HeldFor = 0.f;
	int32 Kills = 0;
	int32 Shots = 0;
	int32 Hits = 0;
	float CarHealth = 1.f;
	bool bHurt = false;
	/** Cast ids of the members who were hurt. */
	TArray<FName> HurtOnes;
	bool bDetected = false;
	/** A guard was sure during the current stage. */
	bool bSeenNow = false;
	int32 Failures = 0;
	int32 StageKills = 0;
	float FarFor = 0.f;
	bool bBehindMarked = false;
	/** A load that breaks: what it has suffered, 0 to 1, and how fast the car went a moment ago. */
	float LoadStrain = 0.f;
	FVector LoadVelocity = FVector::ZeroVector;
	bool bLoadKnown = false;
	float EmptyFor = 0.f;
	double NextMarkerRefresh = 0.0;
	int32 LastSerial = 0;
	FName Weather;

	// Speech
	TArray<FBCLineDef> Queue;
	/** What is said in each shot of the scene. */
	TArray<TArray<FBCLineDef>> SceneLines;
	/** Kept apart, so that this header does not need BCMissionCrew.h. */
	TSharedPtr<struct FBCCrewMemory> CrewMemory;
	TArray<TWeakObjectPtr<APawn>> Limping;
	/** Whoever a stage slows down: the bodies, because their players may have gone or changed by the end. */
	TArray<TWeakObjectPtr<APawn>> Slowed;
	bool bTalking = false;
	/** The speaker was told to talk with their hands, and has to be told to go on with what they did. */
	bool bGesturing = false;
	double SpeechEnd = 0.0;
	TWeakObjectPtr<AActor> Talking;

	// What the current task remembers
	int32 Step = 0;
	float Clock = 0.f;
	float Clock2 = 0.f;
	int32 UseDone = 0;
	TWeakObjectPtr<APawn> UsedBy;
	FVector Goal = FVector::ZeroVector;
	TArray<FVector> Gates;
	TMap<TWeakObjectPtr<APlayerState>, int32> GateOf;
	TArray<FName> TaskKeys;
	int32 Waves = 0;
	int32 GameState = 0;
	int32 GameLosses = 0;
	FName Picked;
	TArray<TWeakObjectPtr<APawn>> Rivals;
	TArray<int32> RivalGates;
	bool bTrainWish = false;
	FVector TrainGoal = FVector::ZeroVector;
	int32 SceneShot = INDEX_NONE;

	// What has to be undone
	bool bLimping = false;
	bool bDisarmed = false;
	bool bPartnerHidden = false;
	TMap<FName, TArray<FBCLoadoutEntry>> TakenWeapons;
	TMap<FName, FName> TakenEquipped;
	TArray<TWeakObjectPtr<APawn>> Locked;
	/** Players in a scene, whom the law does not see. */
	TArray<TWeakObjectPtr<APlayerState>> Unseen;
	/** Came into the game while a scene was running: they see the rest of it as soon as they have chosen a character. */
	TArray<TWeakObjectPtr<APlayerState>> LateViewers;
	void SeatLateViewers(float SecondsLeft);
	/** Members who sat in a car at the checkpoint and take their seats again. */
	struct FSeatWish
	{
		TWeakObjectPtr<APawn> Person;
		FName CarKey;
		/** Or this car. */
		TWeakObjectPtr<AActor> Car;
		int32 Seat = 0;
	};
	TArray<FSeatWish> SeatWishes;
	TArray<TWeakObjectPtr<AActor>> HiddenPartners;
	TMap<TWeakObjectPtr<APlayerState>, FName> CastOf;
	/** Players who dropped out and may come back, by character. */
	TSet<FName> LostMembers;
	TSet<FName> LeftByWish;
	TArray<FName> Dressed;
	TMap<FName, FName> DoorOrders;
	bool bRobbed = false;
	/** Door number to whether it was locked before we came. */
	TMap<uint32, bool> DoorsBefore;
	/** Kept while a deferred call is on its way. */
	int32 GameToken = 0;

	// Seen on this machine
	uint16 HeardSpeech = 0;
	FName HeardMusic;
	EBCRunPhase SeenPhase = EBCRunPhase::Over;
	int32 SeenStage = INDEX_NONE;
	bool bWasMember = false;
};
