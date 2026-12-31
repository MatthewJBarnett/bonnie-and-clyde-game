#pragma once

#include "CoreMinimal.h"

class AActor;
class APawn;

/** What a face says. Hurt is not chosen by anybody's words but by a blow. */
enum class EBCMood : uint8
{
	Calm,
	Tense,
	Angry,
	Afraid,
	Sad,
	Amused,
	Hurt,
	Count
};

/** One line as it is said: words and recording together, judged beforehand by moods.py. */
struct FBCSaid
{
	EBCMood Mood = EBCMood::Calm;
	/** 0 tired and soft, 4 as this person always speaks, 9 shouted. */
	int32 Stress = 4;
	/** What the words ask of the hands: p point, n shake of the head, y nod, s shrug, l lean in, a turn away. A dot: nothing. */
	TCHAR Cue = TEXT('.');

	/** How much of the face shows: a soft line does not twist it. */
	float GetStrength() const { return 0.72f + 0.055f * static_cast<float>(Stress); }
};

/** Something hands or body do beside the words. */
struct FBCGesture
{
	FName Clip;
	/** How often in each mood. */
	float Often[static_cast<int32>(EBCMood::Count)] = {};
	int32 StressFrom = 0;
	int32 StressTo = 9;
	float Seconds = 2.f;
	/** A way to stand, as long as the line lasts: hand on the hip, arms crossed. */
	bool bHold = false;
	/** Of the head alone: also close to a door or a counter. */
	bool bHead = false;
	TCHAR Cue = TEXT('.');
};

/** Weights of the shapes that players, partners and townspeople all have in their heads, and how the head is held. */
struct FBCMoodFace
{
	enum EShape : int32 { Blink, Smile, Frown, BrowUp, BrowDown, EyesWide, JawOpen, LipsRound, LipsWide, Shapes };
	float Shape[Shapes] = {};
	/** Degrees: chin up, and head to one side. */
	float Nod = 0.f;
	float Tilt = 0.f;
};

/**
 * Faces by data: Content/Data/faces.json, written by assets-src/people/moods.py. Without it every face stays calm. Only looks, nothing of the game
 * depends on it and nothing is sent. Game thread only.
 */
namespace BCMood
{
	/** Beyond this a face is a few pixels, and calm. */
	inline constexpr double Reach = 1200.0;

	BCCORE_API const FBCMoodFace& GetFace(EBCMood Mood);
	/** How this line is said; calm and as always for all that are not in the list. */
	BCCORE_API FBCSaid Read(const FString& Line);
	BCCORE_API const TArray<FBCGesture>& GetGestures();
	/** Somebody begins a line. Whoever hears it a moment later in NoticeVoice asks for its mood here: a laugh is catching. */
	BCCORE_API void Say(EBCMood Mood);
	BCCORE_API EBCMood Heard();
	/** Does somebody point a gun at this person now? Goes through all pawns: ask a few times a second, and only for a face that is seen. */
	BCCORE_API bool IsAimedAt(const APawn& Who);
}
