#pragma once

#include "CoreMinimal.h"

/**
 * One folder for the saved games of every copy of the game on this computer: ~/Library/Application Support/BonnieClyde on a Mac. An app that macOS keeps in a box
 * of its own would otherwise write into the box, and a game begun there would be missing in every other copy. docs/unreal/packaging.md
 */
namespace BCSaveFolder
{
	/** Without a slash at the end. Holds Online (saved games, profile) and Internet.ini. Falls back to the box when macOS refuses. */
	FString Root();
	/**
	 * Brings what an older app has left in its box into the folder New, which only this copy of the game may use at the moment. Nothing is ever overwritten or removed.
	 * The same game in both places: the later one counts. When the older app has gone on with it, its state comes as a game of its own beside the other.
	 */
	void TakeOver(const FString& New);
}
