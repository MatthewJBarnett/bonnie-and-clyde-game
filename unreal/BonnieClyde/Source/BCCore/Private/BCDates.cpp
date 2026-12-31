#include "BCDates.h"

#include "Misc/DateTime.h"
#include "Misc/Timespan.h"

namespace
{
	const TCHAR* const MonthNames[] = { TEXT("January"), TEXT("February"), TEXT("March"), TEXT("April"), TEXT("May"), TEXT("June"), TEXT("July"), TEXT("August"), TEXT("September"), TEXT("October"), TEXT("November"), TEXT("December") };
	const TCHAR* const WeekdayNames[] = { TEXT("Monday"), TEXT("Tuesday"), TEXT("Wednesday"), TEXT("Thursday"), TEXT("Friday"), TEXT("Saturday"), TEXT("Sunday") };

	/** How many digits stand at this place. */
	int32 CountDigits(const FString& Words, int32 At)
	{
		int32 Count = 0;
		while (At + Count < Words.Len() && FChar::IsDigit(Words[At + Count]))
		{
			++Count;
		}
		return Count;
	}
}

FDateTime BCDates::OfDay(int32 Day)
{
	return FDateTime(1932, 3, 1) + FTimespan::FromDays(Day);
}

FString BCDates::Text(const FDateTime& Date)
{
	return FString::Printf(TEXT("%s %d, %d"), MonthNames[FMath::Clamp(Date.GetMonth() - 1, 0, 11)], Date.GetDay(), Date.GetYear());
}

FString BCDates::ShortText(const FDateTime& Date)
{
	return FString::Printf(TEXT("%s %d"), MonthNames[FMath::Clamp(Date.GetMonth() - 1, 0, 11)], Date.GetDay());
}

FString BCDates::LongText(const FDateTime& Date)
{
	return FString::Printf(TEXT("%s, %s"), WeekdayNames[static_cast<int32>(Date.GetDayOfWeek())], *BCDates::Text(Date));
}

FString BCDates::TimeText(int32 Hour, int32 Minute)
{
	const int32 Twelve = Hour % 12 == 0 ? 12 : Hour % 12;
	return FString::Printf(TEXT("%d:%02d %s"), Twelve, Minute, Hour < 12 ? TEXT("a.m.") : TEXT("p.m."));
}

FString BCDates::American(const FString& Words)
{
	FString Out;
	int32 At = 0;
	while (At < Words.Len())
	{
		const int32 DayDigits = CountDigits(Words, At);
		if (DayDigits == 0)
		{
			Out.AppendChar(Words[At]);
			++At;
			continue;
		}
		int32 End = At + DayDigits;
		if (DayDigits <= 2 && End < Words.Len() && Words[End] == TEXT(' '))
		{
			for (const TCHAR* const MonthName : MonthNames)
			{
				const int32 Length = FCString::Strlen(MonthName);
				const int32 Behind = End + 1 + Length;
				if (Words.Mid(End + 1, Length) != MonthName || (Behind < Words.Len() && FChar::IsAlpha(Words[Behind])))
				{
					continue;
				}
				Out += FString::Printf(TEXT("%s %s"), MonthName, *Words.Mid(At, DayDigits));
				End = Behind;
				if (Behind < Words.Len() && Words[Behind] == TEXT(' ') && CountDigits(Words, Behind + 1) == 4)
				{
					End = Behind + 5;
					Out += TEXT(", ") + Words.Mid(Behind + 1, 4);
					// In the middle of a sentence the year stands between two commas.
					if (End + 1 < Words.Len() && Words[End] == TEXT(' ') && FChar::IsAlpha(Words[End + 1]))
					{
						Out.AppendChar(TEXT(','));
					}
				}
				At = End;
				break;
			}
			if (At == End)
			{
				continue;
			}
		}
		// Only a number
		Out += Words.Mid(At, DayDigits);
		At += DayDigits;
	}
	return Out;
}
