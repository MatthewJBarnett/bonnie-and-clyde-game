#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

/**
 * The one rule for everything that begins or ends to be there: nobody and nothing appears or disappears before the eyes of a player nearer than 120 m. They come out of a house, round a corner,
 * by car, or stand far away. Whoever places or removes a person, an animal, a car or a thing asks IsSeen first; when there is no hidden place, nobody comes.
 *
 * On the host the eyes are those of all players, on a guest's computer its own. In a car the mirrors count: there one sees all round up to 60 m.
 * Each time it happens all the same, Note writes a line "SIGHT" into the log and counts. BC.Sight.Watch 180 counts for three minutes and writes "SIGHT result".
 * bc.Sight.Rule 0 turns the rule off, to compare.
 */
namespace BCSight
{
	struct FAsk
	{
		/** Half the width, in cm: 45 for a person, 220 for a car. */
		double Radius = 45.0;
		double Height = 170.0;
		/** Beyond this nobody notices. */
		double Range = 12000.0;
		/** So near a player turns round in time: seen in every direction, unless a wall is between. */
		double Around = 1500.0;
		/** So near it is refused even behind a wall. */
		double Never = 0.0;
		/** Do not count as something in the way. */
		const AActor* Ignore = nullptr;
		const AActor* IgnoreToo = nullptr;
	};

	/** Can a player see somebody who stands here? Feet: on the ground. */
	BCCORE_API bool IsSeen(const UWorld* World, const FVector& Feet, const FAsk& Ask = FAsk());

	/** Call when something has just appeared or is about to go. What: "passer-by", "person", "car". A breach is written down once; at the start of a game nothing counts. */
	BCCORE_API void Note(const UWorld* World, const TCHAR* What, const FVector& Feet, bool bAppears, const FAsk& Ask = FAsk());

	/** Takes a person or a car away after so many seconds, as soon as no player sees it. Not a car that somebody has got into. */
	BCCORE_API void TakeAway(AActor* Actor, float Seconds);

	/** Breaches in this world so far. */
	BCCORE_API int32 GetBreaches(const UWorld* World);

	/** The first seconds of a world, while the streets fill behind the loading picture. */
	BCCORE_API bool IsStarting(const UWorld* World);
}
