#pragma once

#include "CoreMinimal.h"
#include "Net/VoiceConfig.h"
#include "BCVoiceTalker.generated.h"

class UAudioComponent;

/** The voice of one friend on this machine. The engine makes the sound; this turns it up and down and takes the edges off behind a wall. */
UCLASS()
class UBCVoiceTalker : public UVOIPTalker
{
	GENERATED_BODY()

public:
	/** Both 0 to 1. */
	void SetMix(float NewGain, float NewMuffle);

	virtual void OnTalkingBegin(UAudioComponent* AudioComponent) override;
	virtual void OnTalkingEnd() override;

private:
	void Apply() const;

	TWeakObjectPtr<UAudioComponent> Voice;
	float Gain = 1.f;
	float Muffle = 0.f;
};
