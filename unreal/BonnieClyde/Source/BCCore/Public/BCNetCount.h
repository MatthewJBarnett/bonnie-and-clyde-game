#pragma once

#include "CoreMinimal.h"

/** What a check of two players counts, see Scripts/check_two.sh. */
namespace BCNetCount
{
	/** How often the host has moved the player of this machine back to where it thinks they are. */
	BCCORE_API int32& Corrections();
}
