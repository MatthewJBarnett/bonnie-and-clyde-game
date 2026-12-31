#pragma once

#include "CoreMinimal.h"

class APawn;

/** Scenes for two bodies, players and people of the computer in any mixture. The clips are in assets-src/people/acts.py. */
namespace BCPair
{
	/** Server, right after a wound has been seen to: the helper pulls the other one up by the hand. False when there is no room, no level ground or no clip; then they get up as before. */
	BCCORE_API bool StandUp(APawn* Hurt, APawn* Helper);
}
