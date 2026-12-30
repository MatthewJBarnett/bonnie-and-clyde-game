#pragma once

#include "CoreMinimal.h"
#include "Components/SynthComponent.h"
#include "BCMinigameSynth.generated.h"

/**
 * The small sounds of the games, computed instead of recorded, because safes and saxophones must answer the hand at once: struck metal, wood and
 * cards (damped resonators), scraping and water (filtered noise), and one reed voice. Lives on the session, so it is heard from there.
 */
UCLASS(ClassGroup = Audio)
class BCMINIGAMES_API UBCMinigameSynth : public USynthComponent
{
	GENERATED_BODY()

public:
	UBCMinigameSynth(const FObjectInitializer& ObjectInitializer);

	/** Something small is struck. Hz of its lowest ring, seconds until it is quiet, how dry (1) or ringing (0) it is, loudness 0 to 1. */
	void Strike(float Frequency, float Seconds, float Dryness, float Volume);
	/** The reed. Volume 0 stops it. Growl adds roughness, 0 to 1. */
	void SetReed(float Frequency, float Volume, float Growl);
	/** Steady filtered noise: a starter grinding, a line running out, a needle in a groove. */
	void SetRush(float Frequency, float Volume);

	// Ready made
	void Tock(float Weight) { Strike(2100.f - 900.f * Weight, 0.02f + 0.05f * Weight, 0.75f - 0.3f * Weight, 0.12f + 0.3f * Weight); }
	void Thunk() { Strike(170.f, 0.28f, 0.35f, 0.7f); }
	void Card() { Strike(900.f, 0.05f, 1.f, 0.3f); }
	void Chip() { Strike(3300.f, 0.07f, 0.25f, 0.3f); }

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	struct FVoice
	{
		float Phase[3] = { 0.f, 0.f, 0.f };
		float Step[3] = { 0.f, 0.f, 0.f };
		float Amp = 0.f;
		float Decay = 0.f;
		float Dry = 0.f;
		float Low = 0.f;
		float Cut = 0.f;
	};

	float Noise();

	// Audio thread only
	static constexpr int32 NumVoices = 10;
	FVoice Voices[NumVoices];
	int32 NextVoice = 0;
	float Rate = 48000.f;
	uint32 Seed = 22222u;
	float ReedPhase = 0.f;
	float ReedFrequency = 220.f;
	float ReedTarget = 220.f;
	float ReedVolume = 0.f;
	float ReedVolumeTarget = 0.f;
	float ReedGrowl = 0.f;
	float Vibrato = 0.f;
	float FormantA[2] = { 0.f, 0.f };
	float FormantB[2] = { 0.f, 0.f };
	float RushVolume = 0.f;
	float RushTarget = 0.f;
	float RushCut = 0.2f;
	float RushLow = 0.f;
	float RushBand = 0.f;
};
