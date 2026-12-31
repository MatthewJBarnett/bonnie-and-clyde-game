#pragma once

#include "CoreMinimal.h"

/**
 * Against faults that nobody hears of. The first person who played had no instruments on the screen: something had not been there yet when it was asked for once, no log said so,
 * and every test was content.
 *
 * Whoever needs something that may be missing or late asks again until it is there, or calls Silent. And whoever can measure that a part of the game really works answers a line of the
 * page READY, which UBCReadySubsystem writes into the log twenty seconds after somebody stands in the town, F9 puts into its report, and Scripts/check_next.sh fails on.
 * Game thread only.
 */
namespace BCReady
{
	/** NotNow: cannot be measured at this moment, such as a voice on a computer without sound. It is not a fault, and the words say why. */
	enum class EAnswer : uint8 { Yes, No, NotNow };

	struct FLine
	{
		FString Name;
		EAnswer Answer = EAnswer::No;
		FString Words;
	};

	/** Something is missing and the game goes on without it. Once for each name in a run of the program: "SILENT: <name>. <what a player misses>". */
	BCCORE_API void Silent(FName Name, const TCHAR* Missed);

	/** Answers one of the lines listed in BCReady.cpp. The same name again replaces the answer, so that a new world takes over from the old one. Measure the thing itself, never that it was meant to be there. */
	BCCORE_API void Watch(const TCHAR* Name, const UObject* Owner, TFunction<EAnswer(FString& OutWords)> Measure);
	/** Now, in the order of the list. A line that nobody answers is a No: whoever should answer has never started. */
	BCCORE_API void Measure(TArray<FLine>& Out);
	/** "HUD painted yes, keys bound yes, voices NO (none of 2,551), ..." */
	BCCORE_API FString InOneLine(const TArray<FLine>& Lines, bool bOnlyNo = false);
	BCCORE_API bool HasNo(const TArray<FLine>& Lines);
	/** One line for each, for a report. */
	BCCORE_API FString Page();
	/** The page, into the log. */
	BCCORE_API void Write(const FString& When);

	/** The console variables that the project's own files set and this engine does not have. */
	BCCORE_API EAnswer CheckSettings(FString& OutWords);
	BCCORE_API EAnswer CheckSilent(FString& OutWords);
}
