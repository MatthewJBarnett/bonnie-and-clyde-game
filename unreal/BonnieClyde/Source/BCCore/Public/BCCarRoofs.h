#pragma once

#include "CoreMinimal.h"

/** Closed cars whose metal is so low that a hat, or a head, would go through it. */
namespace BCCarRoofs
{
	/** From the hips to the crown of the head, the height of a hat above it. */
	inline constexpr float Crown = 78.f;
	inline constexpr float HatRoom = 5.f;

	/** From the hips of the driver to the metal above, cm; 0: room enough for everybody. Measured in the models by assets-src/people/check_clips.py --cast. */
	inline float GetHeight(FName Model)
	{
		static const TMap<FName, float> Low = {
			{ FName(TEXT("ford_v8_b400")), 70.f }, { FName(TEXT("plymouth")), 72.f }, { FName(TEXT("chevrolet_confederate")), 73.f }, { FName(TEXT("hudson_police")), 74.f },
			{ FName(TEXT("packard")), 77.f }, { FName(TEXT("ford_police")), 78.f }, { FName(TEXT("ford_v8_sedan")), 78.f }, { FName(TEXT("ford_model_a")), 79.f }
		};
		return Low.FindRef(Model);
	}

	/**
	 * The eyes of a driver over the hips, cm, in closed cars with a sun visor inside; 0 in all others. Measured in the models from the real seat (contributor 2, 31 December): at 54 every one of them
	 * shows between 5 and 12 degrees of road under the horizon and 9 to 15 of sky above it. At 69, where the head is, the visor hides the street, and below 50 the wheel does.
	 */
	inline float GetEyes(FName Model)
	{
		static const TSet<FName> Visor = {
			FName(TEXT("ford_v8_b400")), FName(TEXT("ford_v8_sedan")), FName(TEXT("ford_police")), FName(TEXT("ford_model_a")), FName(TEXT("plymouth")), FName(TEXT("chevrolet_confederate")),
			FName(TEXT("hudson_police")), FName(TEXT("packard")), FName(TEXT("essex_coach")), FName(TEXT("studebaker_commander")), FName(TEXT("cadillac_341")), FName(TEXT("chevrolet_superior"))
		};
		return Visor.Contains(Model) ? 54.f : 0.f;
	}
}
