#pragma once

#include "CoreMinimal.h"

class AActor;
class ACameraActor;
class APlayerController;
class UWorld;

/** What the program still has to make or fetch before it runs evenly. */
struct BCCORE_API FBCPending
{
	int32 Shaders = 0;
	int32 Assets = 0;
	int32 Files = 0;
	int32 Plants = 0;

	static FBCPending Now(const UWorld* World);
	int32 Sum() const { return Shaders + Assets + Files + Plants; }
	/** "312 shaders, 4 models"; empty when there is nothing. */
	FString Describe() const;
	/** Chip, memory, level of the picture, what the frame keeper has taken away, and heavy programs beside the game. For a report. */
	static FString DescribeMachine();
};

/** Behind the curtain, once: put everything that only appears in play, such as flashes and holes, before this eye. What is added to the list is taken away again when the curtain opens. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FBCShowOnce, UWorld&, const FTransform&, TArray<TWeakObjectPtr<AActor>>&);

/**
 * Before the first page of a start: a camera goes from house to house behind the black screen, and at each place waits until everything that is seen there has been made.
 * What Unreal prepares at first sight, shaders and models above all, then does not stop the game later. When nothing has to be made it is over in three seconds.
 */
class BCCORE_API FBCPreparing
{
public:
	static FBCShowOnce& OnShow();
	/**
	 * Every frame, while somebody plays. True from the moment in which the sky or the ground has lost its shaders, which it had, until they are made again: the engine draws grey squares
	 * meanwhile. Nothing in the game should do that; it is the net below. Never for longer than two minutes, and never in the app, where all shaders are in the package.
	 */
	static bool IsPictureLost();
	/** Every frame. True when it is done. */
	bool Step(APlayerController& Player);
	/** Gives the camera back. */
	void Finish(APlayerController* Player);
	/** "Preparing the town: 312 of 1,400", and as soon as that can be said "Preparing the town, about 4 minutes". */
	const FString& GetText() const { return Text; }
	/** 0 to 1, for the bar. Never goes back. */
	float GetShare() const { return Share; }
	/** Nothing is being made at the moment, or something hangs. Whoever skips before that plays in a town without a sky and with a jerk at every corner. */
	bool MaySkip() const { return Waiting == 0 || Hung > 1; }

private:
	void Choose(const APlayerController& Player);
	void Show();
	/** Townspeople, police and the cars that come first, before the first view. They are taken away again with everything else that was shown. */
	void ShowTown(UWorld& World);
	/** The bank, and the houses near by that one can enter: from the street wall and from the back. */
	void ChooseRooms(const UWorld* World, const FVector& Middle);

	TArray<FTransform> Views;
	TArray<TWeakObjectPtr<AActor>> Shown;
	TWeakObjectPtr<ACameraActor> Camera;
	FString Text;
	int32 At = INDEX_NONE;
	double Began = 0.0;
	double Since = 0.0;
	double Last = 0.0;
	/** The last time that something was still being made here, or a frame was long. */
	double Restless = 0.0;
	bool bHadWork = false;
	/** Shaders, models and pictures: made so far, and still to be made when last looked at. */
	int32 Made = 0;
	int32 Waiting = 0;
	/** Everything that was still to do, and the last time that this number changed. */
	int32 Rest = 0;
	double Moved = 0.0;
	float Share = 0.f;
	/** Places that were left although something was still to be made there. */
	int32 Hung = 0;
	/** Seconds for the rest as said last, and when. */
	double Left = 0.0;
	double Said = 0.0;
};
