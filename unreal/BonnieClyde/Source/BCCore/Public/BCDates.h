#pragma once

#include "CoreMinimal.h"

/** Every date that the player reads is written here, the American way. The data keep their own form ("29 May 1933"). */
namespace BCDates
{
	/** The first day of the calendar, day 0: March 1, 1932. */
	BCCORE_API FDateTime OfDay(int32 Day);

	/** "May 29, 1933" */
	BCCORE_API FString Text(const FDateTime& Date);

	/** "May 29", where the year is clear */
	BCCORE_API FString ShortText(const FDateTime& Date);

	/** "Monday, May 29, 1933" */
	BCCORE_API FString LongText(const FDateTime& Date);

	/** "9:05 a.m." */
	BCCORE_API FString TimeText(int32 Hour, int32 Minute);

	/** Rewrites the dates inside a text of the data: "On 11 March 1930 Clyde" becomes "On March 11, 1930, Clyde". Everything else stays as it is. */
	BCCORE_API FString American(const FString& Words);
}
