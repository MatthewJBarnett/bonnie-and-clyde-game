#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"

class ABCMissionRun;
class APawn;
class APlayerController;
class FAutomationTestBase;
class UWorld;
struct FBCMark;
struct FBCPlace;
struct FBCStageDef;

/** Which part of the game a test plays. */
enum class EBCSliceWay : uint8
{
	/** The bank job by the front door, as a con, or after dark. */
	Door,
	Con,
	Night,
	/** Half a mile of road at the wheel. */
	Drive,
	/** One is arrested, the other opens the cell. Two players. */
	Cell,
	/** The first chapter of the story, as somebody sees it who has just begun. */
	Opening
};

/** Plays the first complete job by itself. What the keys do not achieve is reported, then done directly, so that one run tells about every step. */
class FBCSliceBot
{
public:
	/** TestName: the second game runs the same test. */
	FBCSliceBot(FAutomationTestBase& InTest, const FString& InTestName, EBCSliceWay InCourse, bool bInTwo, bool bInGuest);
	~FBCSliceBot();
	/** Every frame. True when it is over. */
	bool Tick();

private:
	enum class EPhase : uint8 { Open, Ready, Friend, Offer, Mission, Drive, Cell, Prison, End };

	void Say(bool bYes, const FString& What);
	UWorld* World() const;
	APlayerController* Player() const;
	/** The person, also in a car. */
	APawn* Mine() const;
	ABCMissionRun* Run() const;
	const FBCPlace* Bank() const;
	const FBCMark* NearestMark(FName Kind, const FVector& To, double Limit) const;
	FString PromptText() const;
	/** Seconds of the world. */
	double Clock() const;

	void Press(const FKey& Key);
	void Release(const FKey& Key);
	void ReleaseAll();
	/** Keys for a page. Without a window nothing has the focus, so the page is found and given it. */
	void TapPage(const FKey& Key) const;
	void CloseWrongPage() const;
	/** Held long enough to count as a hold, or only tapped, whichever the thing in front asks for. True when the key is up again. */
	bool UseKey(double T, double From, bool bHold, double Seconds);
	/** The first seconds in a driven car: waits for the engine, then W. True when that is done. */
	bool TryWheel();
	/** The player was arrested: says so, sees that the job waits, and buys them out. True while that takes. */
	bool PlayArrest(const ABCMissionRun& Now);
	void LookAt(const FVector& Target) const;
	/** Host: everybody, a little apart. Feet at Spot. */
	void MoveAll(const FVector& Spot, const FVector& Look);
	void MoveOne(APawn* Person, FVector Feet, const FVector& Look) const;
	APawn* BringCar(const FVector& Near) const;
	/** Everybody else into the car the player sits in. */
	void SeatFriends() const;

	void Go(EPhase Next);
	void TickOpen(double Real);
	void TickReady();
	void TickFriend(double Real);
	void TickOffer();
	void TickMission();
	void TickWatching();
	void TickDrive();
	/** Host: has the friend arrested and gets them out. */
	void TickCell();
	/** Guest: is arrested. */
	void TickPrison();
	/** Within a phase. */
	void NextPart();
	bool TickEnd(double Real);

	void CloseStep();
	/** At each step: do the strip, both maps and the mark in the world show the same place, and one of this step? True while the big map is open for that. */
	bool WatchWay(const ABCMissionRun& Now);
	int32 WayPart = 0;
	int32 WayDone = INDEX_NONE;
	int32 WayStage = INDEX_NONE;
	double WaySince = 0.0;
	FVector WayAt = FVector::ZeroVector;
	FVector WayFirst = FVector::ZeroVector;
	FString WayFaults;
	static FString StageWord(const FBCStageDef& Def);
	static double LimitOf(const FBCStageDef& Def);
	int32 PickOption(const FBCStageDef& Def) const;
	void Answer(const ABCMissionRun& Now, int32 Option);
	void Play(ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayGoto(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayUse(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayTalk(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayLook(const ABCMissionRun& Now);
	void PlayHoldUp(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayRob(const ABCMissionRun& Now, const FBCStageDef& Def);
	/** Now and Def are null for any car. */
	void PlayEnter(const ABCMissionRun* Now, const FBCStageDef* Def);
	void PlayCollect(ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayRace(const ABCMissionRun& Now);
	void PlayLose(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayEscape();
	/** A lock or a safe: walks up to it, sees the game open, and leaves the playing to another test. */
	void PlayGame(ABCMissionRun& Now, const FBCStageDef& Def);

	FAutomationTestBase& Test;
	FString TestName;
	EBCSliceWay Course = EBCSliceWay::Door;
	bool bTwo = false;
	bool bGuest = false;
	bool bOpened = false;
	EPhase Phase = EPhase::Open;
	double Began = -1.0;
	double PhaseReal = 0.0;
	double Since = 0.0;
	int32 Number = 0;
	int32 No = 0;
	int32 Part = 0;
	FProcHandle GuestGame;
	TArray<FKey> Held;

	// The step of the moment
	int32 Stage = INDEX_NONE;
	double StageSince = 0.0;
	/** When the stars came, when an officer was first within 90 metres, for docs/unreal/tuning.md. Seconds of the world, 0 for not yet. */
	double StarsAt = 0.0;
	double OfficerAt = 0.0;
	void MeasurePolice();
	double Moved = 0.0;
	int32 Tries = 0;
	/** What this player had when the job began, and since when it is done. */
	int64 MoneyBefore = -1;
	double DoneAt = -1.0;
	/** Says whether this player was paid, a moment after the end. True when it has been said. */
	bool SayPaid();
	int32 Drawer = INDEX_NONE;
	/** ABCMissionRun::LostParts when this step began. */
	int32 LostSeen = 0;
	bool bHelped = false;
	/** The picture of the money going into the bag has been taken. */
	bool bPictured = false;
	bool bChecked = false;
	FString Name;
	FString Doubt;
	/** The prompt when the key was pressed. */
	FString Seen;
	FVector Start = FVector::ZeroVector;
	TWeakObjectPtr<APawn> Vehicle;
	TWeakObjectPtr<AActor> Piece;
	int32 AnsweredBallot = INDEX_NONE;
	double AnswerSince = 0.0;
	int32 AnswerPart = 0;
	bool bWheelTried = false;
	int32 WheelPart = 0;
	double WheelSince = 0.0;
	int32 ArrestPart = 0;
	double ArrestSince = 0.0;

	// At the wheel
	TArray<FVector> Route;
	int32 RouteAt = 0;
	double Stopped = 0.0;
	double BackUntil = 0.0;
	int32 Stops = 0;
	bool bCompanySeen = false;
};

#endif
