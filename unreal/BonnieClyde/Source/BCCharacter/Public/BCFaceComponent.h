#pragma once

#include "CoreMinimal.h"
#include "BCLipSync.h"
#include "BCMood.h"
#include "BCTalk.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCCharacterInterface.h"
#include "BCFaceComponent.generated.h"

class ABCCharacter;
class USkeletalMesh;
class USkeletalMeshComponent;

/**
 * Expression, blinking, small eye movements and speech, from morph targets. Runs on each machine from the replicated emotion.
 * Morph targets: blink smile frown brow_up brow_down eyes_wide jaw_open lips_round lips_wide. Missing ones are skipped by the engine.
 */
UCLASS()
class BCCHARACTER_API UBCFaceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCFaceComponent();

	/** Mouth movement for a line of this length. */
	void Speak(float Seconds);
	void SpeakLine(const FString& Line, float Seconds);
	/** Somebody near says a line. Called after SpeakLine of the one who says it. */
	void HearLine(float Seconds);
	/** A blow: the face shows it for a moment. */
	void Wince(float Seconds);
	/** How the mood holds the head, degrees: x is chin up, y is to one side. */
	FVector2D GetHeadMood() const { return HeadMood; }
	/** Loudness of the real voice, for as long as somebody keeps saying it. */
	void SetVoiceLevel(float Level);
	/** Small movements of the eyes, degrees: x is yaw, y is pitch. */
	FVector2D GetEyeOffset() const { return EyeOffset; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	enum EMorph { Blink, Smile, Frown, BrowUp, BrowDown, EyesWide, JawOpen, LipsRound, LipsWide, BrowSad, LidsNarrow, CornerL, CornerR, Count };

	/** Of all that moves this person now, what shows. */
	EBCMood ChooseMood(const ABCCharacter& Person, float DeltaTime);
	/** Adds the speaking mouth to the goals. */
	void Talk(float DeltaTime, float (&Goal)[Count]);

	TWeakObjectPtr<USkeletalMeshComponent> LastMesh;
	TWeakObjectPtr<USkeletalMesh> LastAsset;
	/** This head has the shapes from BrowSad on; without them the common ones stand in. */
	bool bAllShapes = false;
	/** The same mouth as that of the townspeople. */
	FBCLipSync Lips;
	/** Different for everybody, so that a group does not blink in step. */
	float Habit = -1.f;
	float Values[Count];
	float Sent[Count];
	FVector2D EyeOffset = FVector2D::ZeroVector;
	FVector2D EyeGoal = FVector2D::ZeroVector;
	float NextBlink = 2.f;
	float BlinkTime = -1.f;
	float NextGlance = 1.f;
	float SpeakClock = 0.f;
	/** Of the line that is being said. */
	FBCSaid Saying;
	/** Hands and body beside the words. */
	FBCTalk Hands;
	double AmusedUntil = -1.0;
	double HurtUntil = -1.0;
	float NextAimCheck = 0.f;
	bool bAimedAt = false;
	FVector2D HeadMood = FVector2D::ZeroVector;
};
