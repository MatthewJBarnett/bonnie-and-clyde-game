#include "BCMinigameSynth.h"

#include "Sound/SoundAttenuation.h"

namespace
{
	constexpr float Tau = 6.28318531f;

	/** Two pole resonance, a formant of the horn. Coefficients are fixed per block. */
	float Resonate(float In, float* Memory, float Frequency, float Rate, float Damping)
	{
		const float F = 2.f * FMath::Sin(UE_PI * FMath::Min(Frequency / Rate, 0.16f));
		Memory[0] += F * Memory[1];
		const float High = In - Memory[0] - Damping * Memory[1];
		Memory[1] += F * High;
		return Memory[1];
	}
}

UBCMinigameSynth::UBCMinigameSynth(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NumChannels = 1;
	bAutoActivate = false;
	bAllowSpatialization = true;
	bOverrideAttenuation = true;
	AttenuationOverrides.bAttenuate = true;
	AttenuationOverrides.bSpatialize = true;
	AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
	AttenuationOverrides.AttenuationShapeExtents = FVector(250.f);
	AttenuationOverrides.FalloffDistance = 2600.f;
}

bool UBCMinigameSynth::Init(int32& SampleRate)
{
	NumChannels = 1;
	Rate = static_cast<float>(FMath::Max(8000, SampleRate));
	return true;
}

float UBCMinigameSynth::Noise()
{
	Seed = Seed * 1664525u + 1013904223u;
	return static_cast<float>(static_cast<int32>(Seed)) / 2147483648.f;
}

void UBCMinigameSynth::Strike(float Frequency, float Seconds, float Dryness, float Volume)
{
	SynthCommand([this, Frequency, Seconds, Dryness, Volume]()
	{
		FVoice& Voice = Voices[NextVoice];
		NextVoice = (NextVoice + 1) % NumVoices;
		// Overtones of a small free bar, which is why it sounds like metal and not like a whistle.
		static const float Partials[3] = { 1.f, 2.76f, 5.4f };
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Voice.Phase[Index] = 0.f;
			Voice.Step[Index] = FMath::Min(Frequency * Partials[Index] / Rate, 0.45f);
		}
		Voice.Amp = FMath::Clamp(Volume, 0.f, 1.f);
		Voice.Decay = FMath::Exp(-6.f / (FMath::Max(0.005f, Seconds) * Rate));
		Voice.Dry = FMath::Clamp(Dryness, 0.f, 1.f);
		Voice.Low = 0.f;
		Voice.Cut = FMath::Clamp(Tau * Frequency * 1.5f / Rate, 0.02f, 0.9f);
	});
}

void UBCMinigameSynth::SetReed(float Frequency, float Volume, float Growl)
{
	SynthCommand([this, Frequency, Volume, Growl]()
	{
		ReedTarget = FMath::Clamp(Frequency, 40.f, 2000.f);
		ReedVolumeTarget = FMath::Clamp(Volume, 0.f, 1.f);
		ReedGrowl = FMath::Clamp(Growl, 0.f, 1.f);
	});
}

void UBCMinigameSynth::SetRush(float Frequency, float Volume)
{
	SynthCommand([this, Frequency, Volume]()
	{
		RushCut = 2.f * FMath::Sin(UE_PI * FMath::Clamp(Frequency / Rate, 0.0005f, 0.16f));
		RushTarget = FMath::Clamp(Volume, 0.f, 1.f);
	});
}

int32 UBCMinigameSynth::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	const float Glide = 1.f - FMath::Exp(-1.f / (0.018f * Rate));
	const float Breathe = 1.f - FMath::Exp(-1.f / (0.03f * Rate));
	for (int32 Sample = 0; Sample < NumSamples; ++Sample)
	{
		float Out = 0.f;
		for (FVoice& Voice : Voices)
		{
			if (Voice.Amp < 0.0001f)
			{
				continue;
			}
			float Ring = 0.f;
			for (int32 Index = 0; Index < 3; ++Index)
			{
				Voice.Phase[Index] += Voice.Step[Index];
				Voice.Phase[Index] -= FMath::FloorToFloat(Voice.Phase[Index]);
				Ring += FMath::Sin(Voice.Phase[Index] * Tau) / static_cast<float>(1 + Index * 2);
			}
			Voice.Low += Voice.Cut * (Noise() - Voice.Low);
			Out += Voice.Amp * FMath::Lerp(Ring * 0.6f, Voice.Low * 1.4f, Voice.Dry);
			Voice.Amp *= Voice.Decay;
		}

		ReedFrequency += Glide * (ReedTarget - ReedFrequency);
		ReedVolume += Breathe * (ReedVolumeTarget - ReedVolume);
		if (ReedVolume > 0.0005f)
		{
			Vibrato += 5.2f / Rate;
			Vibrato -= FMath::FloorToFloat(Vibrato);
			const float Bend = 1.f + 0.006f * FMath::Sin(Vibrato * Tau);
			ReedPhase += ReedFrequency * Bend / Rate;
			ReedPhase -= FMath::FloorToFloat(ReedPhase);
			// The reed closes for part of each cycle: a soft-edged pulse, brighter when blown harder.
			const float Open = FMath::Sin(ReedPhase * Tau);
			const float Pulse = FMath::Tanh((Open + 0.35f) * (2.f + 5.f * ReedVolume));
			const float Rough = Pulse * (1.f + ReedGrowl * 0.5f * Noise()) + Noise() * 0.05f;
			const float Horn = Pulse * 0.25f
				+ Resonate(Rough, FormantA, 560.f, Rate, 0.55f) * 0.55f
				+ Resonate(Rough, FormantB, 1350.f, Rate, 0.4f) * 0.4f;
			Out += Horn * ReedVolume * 0.5f;
		}

		RushVolume += Breathe * (RushTarget - RushVolume);
		if (RushVolume > 0.0005f)
		{
			RushLow += RushCut * RushBand;
			RushBand += RushCut * (Noise() - RushLow - 0.7f * RushBand);
			Out += RushBand * RushVolume * 0.6f;
		}
		OutAudio[Sample] = FMath::Tanh(Out);
	}
	return NumSamples;
}
