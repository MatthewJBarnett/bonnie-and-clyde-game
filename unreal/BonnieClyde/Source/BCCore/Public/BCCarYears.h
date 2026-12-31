#pragma once

#include "CoreMinimal.h"

/** No car before its year of sale. Days since 1 March 1932, as ABCGameState::GetDateDay. Sources: docs/HISTORY.md, "Things". What a mission asks for by name is not touched. */
namespace BCCarYears
{
	/** The first day on which the car could be bought. Far in the past for every car that is older than the story. */
	inline int32 FirstDay(FName Model)
	{
		static const TPair<FName, int32> Since[] = {
			TPair<FName, int32>(FName(TEXT("buick_roadster")), -500), TPair<FName, int32>(FName(TEXT("chevrolet_confederate")), -80),
			TPair<FName, int32>(FName(TEXT("ford_v8_b400")), 30), TPair<FName, int32>(FName(TEXT("ford_v8_roadster")), 30),
			// Modelled as a Packard of January 1933, a Plymouth PD of April 1933 and a Ford of December 1933.
			TPair<FName, int32>(FName(TEXT("packard")), 306), TPair<FName, int32>(FName(TEXT("plymouth")), 396), TPair<FName, int32>(FName(TEXT("ford_v8_sedan")), 646) };
		for (const TPair<FName, int32>& Entry : Since)
		{
			if (Entry.Key == Model)
			{
				return Entry.Value;
			}
		}
		return MIN_int32;
	}

	inline bool IsBuilt(FName Model, int32 DateDay) { return DateDay >= FirstDay(Model); }

	/** The car itself, or what the same people drove before it was built. */
	inline FName Fit(FName Model, int32 DateDay)
	{
		if (IsBuilt(Model, DateDay))
		{
			return Model;
		}
		if (Model == FName(TEXT("packard")))
		{
			return FName(TEXT("packard_roadster"));
		}
		if (Model == FName(TEXT("ford_v8_sedan")) && DateDay >= 30)
		{
			return FName(TEXT("ford_v8_b400"));
		}
		return FName(TEXT("ford_model_a"));
	}
}
