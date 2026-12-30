#include "BCVoiceTalker.h"

#include "Components/AudioComponent.h"

void UBCVoiceTalker::SetMix(float NewGain, float NewMuffle)
{
	Gain = FMath::Clamp(NewGain, 0.f, 1.f);
	Muffle = FMath::Clamp(NewMuffle, 0.f, 1.f);
	Apply();
}

void UBCVoiceTalker::OnTalkingBegin(UAudioComponent* AudioComponent)
{
	Super::OnTalkingBegin(AudioComponent);
	Voice = AudioComponent;
	Apply();
}

void UBCVoiceTalker::OnTalkingEnd()
{
	Super::OnTalkingEnd();
	Voice.Reset();
}

void UBCVoiceTalker::Apply() const
{
	if (UAudioComponent* Sound = Voice.Get())
	{
		// Zero would let the engine stop the voice for good.
		Sound->SetVolumeMultiplier(FMath::Max(Gain, 0.001f));
		Sound->SetLowPassFilterEnabled(Muffle > 0.05f);
		Sound->SetLowPassFilterFrequency(FMath::Lerp(12000.f, 900.f, Muffle));
	}
}
