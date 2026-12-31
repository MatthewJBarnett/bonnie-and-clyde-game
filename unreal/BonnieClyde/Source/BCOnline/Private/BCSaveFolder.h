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
	/** Copies what an older app has left in its box into Online of that folder. Nothing is overwritten or removed, and nothing is brought twice. */
	void TakeOver();
}
