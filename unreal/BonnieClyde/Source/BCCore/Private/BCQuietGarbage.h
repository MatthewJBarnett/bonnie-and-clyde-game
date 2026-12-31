#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Throws away unused objects when nobody notices. The engine does it once a minute, in the middle of a bend if need be, and with many objects that is one
 * frame of 50 to 150 ms. Here it happens while the game is paused or the player stands about, and only after five busy minutes at any moment
 * (gc.TimeBetweenPurgingPendingKillObjects in DefaultEngine.ini). bc.Gc.Quiet 0 turns it off.
 */
namespace BCQuietGarbage
{
	void Tick(UWorld* World, double Now);
}
