#pragma once

#include "CoreMinimal.h"

/** Is everything here that the import makes? A copy that lacks half of it starts all the same and only seems broken: no blood, no sound, people without bodies. */
namespace BCComplete
{
	/** What is missing in words for the player, "People, Sounds", or nothing. From Content/Data/complete.txt, looked up once. */
	BCCORE_API const FString& Missing();
}
