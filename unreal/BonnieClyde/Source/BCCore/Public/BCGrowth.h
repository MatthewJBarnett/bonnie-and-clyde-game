#pragma once

#include "CoreMinimal.h"

/** What piles up while the game runs, by name: whoever keeps a list that could grow for hours lets it be counted here. BC.Perf.Soak writes the numbers down once a minute. */
struct FBCGrowth
{
	FString Name;
	double Value = 0.0;
	/** What the list is cut back to. 0: it has no limit of its own. */
	int32 Limit = 0;
};

namespace BCGrowth
{
	/** The same name again replaces the counter, so that a new world takes over from the old one. Never asked once the owner has gone. Game thread. */
	BCCORE_API void Watch(const TCHAR* Name, const UObject* Owner, int32 Limit, TFunction<double()> Count);
	/** In the order of their names. */
	BCCORE_API void Read(TArray<FBCGrowth>& Out);
}
