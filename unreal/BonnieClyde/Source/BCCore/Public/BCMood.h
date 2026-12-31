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
	/** The mood in which this line is said; calm for all that are not in the list. */
	BCCORE_API EBCMood OfLine(const FString& Line);
	/** Somebody begins a line. Whoever hears it a moment later in NoticeVoice asks for its mood here: a laugh is catching. */
	BCCORE_API void Say(EBCMood Mood);
	BCCORE_API EBCMood Heard();
	/** Does somebody point a gun at this person now? Goes through all pawns: ask a few times a second, and only for a face that is seen. */
	BCCORE_API bool IsAimedAt(const APawn& Who);
}
