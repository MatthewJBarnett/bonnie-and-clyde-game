#pragma once

#include "CoreMinimal.h"

class UWorld;

/**
 * Has a place come to rest after a jump? Plants are made, files read and shaders prepared for many seconds, and a time that is measured meanwhile says nothing about the place.
 * Ask in every frame from the jump on.
 */
struct FBCQuiet
{
	/** What is still going on, for people to read; empty when it is quiet. */
	FString Ask(const UWorld* World);
	void Reset() { *this = FBCQuiet(); }

private:
	/** When each of the last frames ended. */
	TArray<double> Ends;
};
