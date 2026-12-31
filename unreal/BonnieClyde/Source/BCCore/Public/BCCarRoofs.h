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
}
