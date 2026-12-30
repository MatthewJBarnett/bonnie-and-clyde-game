#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interfaces/BCCharacterInterface.h"
#include "BCFaceComponent.generated.h"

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
	/** Small movements of the eyes, degrees: x is yaw, y is pitch. */
	FVector2D GetEyeOffset() const { return EyeOffset; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	enum EMorph { Blink, Smile, Frown, BrowUp, BrowDown, EyesWide, JawOpen, LipsRound, LipsWide, Count };

	void GetExpression(EBCEmotion Emotion, float (&Out)[Count]) const;

	TWeakObjectPtr<USkeletalMeshComponent> LastMesh;
	float Values[Count];
	float Sent[Count];
	FVector2D EyeOffset = FVector2D::ZeroVector;
	FVector2D EyeGoal = FVector2D::ZeroVector;
	float NextBlink = 2.f;
	float BlinkTime = -1.f;
	float NextGlance = 1.f;
	float SpeakLeft = 0.f;
	float SpeakClock = 0.f;
};
