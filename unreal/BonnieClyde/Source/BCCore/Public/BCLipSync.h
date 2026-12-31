#pragma once

#include "CoreMinimal.h"

/**
 * What a mouth does while somebody speaks, from the letters of the line, or from its length alone when nobody knows the words, and from the
 * loudness of the voice where there is a recording. For players, partners and townspeople alike; costs nothing while nobody speaks.
 */
struct BCCORE_API FBCLipSync
{
	/** Jaw and lips now, 0 to 1. */
	float Open = 0.f;
	float Round = 0.f;
	float Wide = 0.f;

	void Say(const FString& Line, float Seconds);
	/** Speech without words. Called again and again it simply goes on. */
	void Murmur(float Seconds);
	/** Loudness of the real voice, 0 to 1, as often as it is known. */
	void SetLevel(float NewLevel);
	void Stop() { Left = 0.f; }
	bool IsSpeaking() const { return Left > 0.f; }
	/** Habit, 0 to 1: nobody pauses like somebody else. False when nobody speaks: the mouth is then shut. */
	bool Tick(float DeltaTime, float Habit);
	/** Nothing said for a moment in the middle of a line: a good time to blink or to look away. */
	bool IsPausing() const { return Left > 0.f && Open < 0.03f; }

private:
	struct FMouth
	{
		float Time = 0.f;
		float Open = 0.f;
		float Round = 0.f;
		float Wide = 0.f;
	};

	TArray<FMouth> Mouths;
	int32 At = 0;
	float LineTime = 0.f;
	float Left = 0.f;
	float Clock = 0.f;
	float Level = 0.f;
	float LevelAge = 10.f;
};
