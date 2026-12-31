#pragma once

#include "CoreMinimal.h"

/**
 * Keeps every place near 60 with the first steps, and above 30 pictures a second with all of them, without giving up quality where there is room: Dallas costs far more than a country road, and the
 * engine has no dynamic resolution on a Mac. While frames stay too slow, a few settings go down a step at a time, first the ones nobody sees;
 * they come back when there is time again. The player's level is not changed. bc.FrameKeeper 0 turns it off.
 */
namespace BCFrameKeeper
{
	/** Puts every setting back to what the level says. Call it before a level is applied. */
	void Release();
	/**
	 * Call it after a level was applied. Frames above LimitMs are too slow and may cost every step. Frames above WishMs, when it is given, may cost only the first ones,
	 * which are hardly seen: that is the way to 60 pictures a second.
	 */
	void Start(float LimitMs, float WishMs = 0.f);
	/** "picture step 1, processor step 0", for reports. */
	FString Describe();
}
