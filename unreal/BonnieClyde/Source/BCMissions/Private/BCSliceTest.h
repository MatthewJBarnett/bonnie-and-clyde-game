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

/** Plays the first complete job by itself. What the keys do not achieve is reported, then done directly, so that one run tells about every step. */
class FBCSliceBot
{
public:
	FBCSliceBot(FAutomationTestBase& InTest, bool bInTwo, bool bInGuest);
	~FBCSliceBot();
	/** Every frame. True when it is over. */
	bool Tick();

private:
	enum class EPhase : uint8 { Open, Ready, Friend, Offer, Mission, End };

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
	void TapPage(const FKey& Key) const;
	void LookAt(const FVector& Target) const;
	/** Host: everybody, a little apart. Feet at Spot. */
	void MoveAll(const FVector& Spot, const FVector& Look);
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
	bool TickEnd(double Real);

	void CloseStep();
	static FString StageWord(const FBCStageDef& Def);
	static double LimitOf(const FBCStageDef& Def);
	static int32 PickOption(const FBCStageDef& Def);
	void Answer(const ABCMissionRun& Now, int32 Option);
	void Play(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayGoto(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayUse(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayLook(const ABCMissionRun& Now);
	void PlayHoldUp(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayRob(const ABCMissionRun& Now, const FBCStageDef& Def);
	void PlayEnter();
	void PlayEscape();

	FAutomationTestBase& Test;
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
	double Moved = 0.0;
	int32 Tries = 0;
	int32 Drawer = INDEX_NONE;
	bool bHelped = false;
	bool bChecked = false;
	FString Name;
	FString Doubt;
	/** The prompt when the key was pressed. */
	FString Seen;
	FVector Start = FVector::ZeroVector;
	TWeakObjectPtr<APawn> Vehicle;
	int32 AnsweredBallot = INDEX_NONE;
	double AnswerSince = 0.0;
	int32 AnswerPart = 0;
};

#endif
