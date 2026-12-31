#pragma once

#include "CoreMinimal.h"

class APawn;

/** Scenes for two bodies, players and people of the computer in any mixture. The clips are in assets-src/people/acts.py. */
namespace BCPair
{
	/** Server, right after a wound has been seen to: the helper pulls the other one up by the hand. False when there is no room, no level ground or no clip; then they get up as before. */
	BCCORE_API bool StandUp(APawn* Hurt, APawn* Helper);
	/** Seconds of the clips of an arrest. */
	inline constexpr float ArrestSeconds = 3.f;
	/** Server: the officer takes hold of somebody who stands before them, turns them round and puts on the handcuffs. False when they are too far apart, one stands higher or a clip is missing. */
	BCCORE_API bool Arrest(APawn* Suspect, APawn* Officer);
}
