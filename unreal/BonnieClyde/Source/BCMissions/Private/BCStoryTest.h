#pragma once

#include "CoreMinimal.h"

class ABCMissionRun;
class APawn;
class APlayerState;
class UBCMissionsComponent;
class UWorld;
struct FBCMissionDef;
struct FBCStageDef;

/**
 * Plays every story mission in its order, or every side mission, as one player and by the real conditions of each task: goes there, gets in, uses, talks, votes.
 * Long ways are skipped. What does not work is written down as NO with the reason and then done directly, so that one run tells about every stage.
 * What it cannot do by nature (a game, drawers, a shop, shaking off the police) is written down as HELP and done directly: no fault, but nothing proven either.
 * One line for each mission begins with CHAPTER: alone, with help, or stopped, at which step and why.
 * Places which this map does not have are written down as PLACE and are no fault. Lines begin with STORY; all of them are in Saved/StoryTest.txt too.
 * Scripts/test_story.sh, or in a running game BC.Story.Test [story|side|part of an id]. Docs: docs/unreal/missions.md.
 */
class FBCStoryPlayer
{
public:
	/** What: story, side, or part of an id. */
	FBCStoryPlayer(UWorld* InWorld, const FString& InWhat, bool bInResume);
	~FBCStoryPlayer();

	/** Every frame. False when it is over. */
	bool Tick(float DeltaSeconds);
	int32 GetFaults() const { return Faults; }

private:
	enum class EPart : uint8 { Ready, Pick, Start, Play, End };
	/** Two things that go wrong in no player's plan, tried once in every mission: a failure with a second try, and a saved game that is loaded again. */
	enum class ETrial : uint8 { None, Retry, Load };

	// ---- the course
	void Begin();
	void Pick();
	void StartMission();
	void Play(float DeltaSeconds);
	void EndMission(bool bPassed, const FString& Why);
	void Finish(const FString& Why);
	const FBCMissionDef* FindNext();
	/** Side missions are played out of order: whatever they need counts as done. */
	void Prepare(const FBCMissionDef& Wanted);
	void SetDay(const FBCMissionDef& Wanted) const;

	// ---- lines
	void Say(const FString& Line);
	void CloseLine();
	FString NameOf(const FBCStageDef& Of) const;
	void Save(FName Now) const;

	// ---- one task
	bool TryTrial(ABCMissionRun& Run);
	void TickTrial(ABCMissionRun* Run);
	double LimitOf(const FBCStageDef& Of) const;
	/** Where the task is, or false when it is wherever the player is. */
	bool WhereIs(ABCMissionRun& Run, const FBCStageDef& Of, FVector& Out) const;
	bool HasGround(const FVector& Where) const;
	void Act(ABCMissionRun& Run, const FBCStageDef& Of, float DeltaSeconds);
	void ActGoto(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActTalk(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActScene(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActUse(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActCollect(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActEnter(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActDeliver(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActFight(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActPursuit(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActEscort(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActRace(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActLook(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActRob(ABCMissionRun& Run, const FBCStageDef& Of);
	void ActGame(ABCMissionRun& Run, const FBCStageDef& Of);

	// ---- hands and feet
	APlayerState* Player() const;
	APawn* Me() const;
	UBCMissionsComponent* Missions() const;
	/** On foot to a point on the ground. False when the ground is not there. */
	bool Put(const FVector& Ground, const FVector& Look);
	bool PutActor(AActor* Actor, const FVector& Ground) const;
	/** True once the player sits in this car, or in any. */
	bool Sit(APawn* Wanted, const FVector& Near);
	/** With the car to a far place, which may still have to load: the car hangs over it until there is a road. */
	void DriveTo(const FVector& Where);
	/** E at this thing, as a player: prompt, press, let go. True as long as it takes. Afterwards the caller looks whether anything has come of it. */
	bool TickKey(const AActor& Thing);
	void KeyUp();
	/** The step is done directly. Fault: it should have worked. */
	void Help(const FString& Why, bool bFault);
	void MoveCar(const FVector& Where) const;
	void LookAt(const FVector& Target) const;
	bool Every(double Seconds);

	TWeakObjectPtr<UWorld> World;
	FString What;
	bool bStory = true;
	bool bResume = false;
	/** The whole country, which loads around the player: missing ground may still come. */
	bool bStreams = false;
	EPart Part = EPart::Ready;
	double RealBegan = 0.0;
	double RealSeen = 0.0;
	double RealLimit = 5400.0;
	double Next = 0.0;
	int32 Answer = 0;
	FString Path;
	mutable FString Text;

	// The whole run
	int32 Good = 0;
	int32 Faults = 0;
	int32 Elsewhere = 0;
	int32 Aided = 0;
	int32 Passed = 0;
	int32 Begun = 0;
	TSet<FName> Tried;
	TSet<FName> Forced;
	TArray<FName> Crashed;
	TArray<FString> Troubled;
	TArray<FString> Endings;

	// The mission of the moment
	const FBCMissionDef* Def = nullptr;
	TWeakObjectPtr<ABCMissionRun> RunNow;
	double Since = 0.0;
	double RealMission = 0.0;
	int32 Failures = 0;
	int32 MissionFaults = 0;
	int32 Stages = 0;
	ETrial Trial = ETrial::None;
	double TrialSince = 0.0;
	int32 TrialStage = INDEX_NONE;
	bool bRetryTried = false;
	bool bLoadTried = false;
	/** Lost by a trial, and begun once more without trials. */
	bool bAgain = false;
	/** "05 no prompt appears": where this mission needed a hand. */
	TArray<FString> HelpedAt;

	// The stage of the moment
	int32 Stage = INDEX_NONE;
	double StageSince = 0.0;
	double RealStage = 0.0;
	FString Name;
	FString Doubt;
	FString Remark;
	bool bHelped = false;
	bool bAided = false;
	int32 LostSeen = 0;
	bool bElsewhere = false;
	bool bGroundSeen = false;
	int32 Tries = 0;
	int32 Hand = 0;
	int32 KeyPart = 0;
	int32 KeyTries = 0;
	float KeyHold = 0.f;
	double KeySince = 0.0;
	bool bKeyDown = false;
	TWeakObjectPtr<AActor> KeyThing;
	double Acted = 0.0;
	int32 SeatPart = 0;
	double SeatNext = 0.0;
	/** Damage to these does not count while they are being tested. */
	TArray<TWeakObjectPtr<AActor>> Safe;
};
