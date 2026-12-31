#pragma once

#include "CoreMinimal.h"

class UWorld;

/** Looks for what a player must never see: boxes in place of models, and surfaces without a material of ours. Console: BC.StandIns <metres>. Test: BC.Look.StandIns. */
namespace BCStandIns
{
	/** One line for each kind of fault within this distance of the camera, the nearest first. Empty: all is well. */
	BCCORE_API TArray<FString> Find(const UWorld* World, double Metres = 100.0);
}
