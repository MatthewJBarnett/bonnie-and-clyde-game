#pragma once

#include "CoreMinimal.h"

/** Texts that are put together from pieces. tools/pressroom.mjs does the same and reads the results. */
namespace BCWords
{
	/** Puts a word in place of its token. Capital letter at the beginning of a sentence, "an" before a vowel; in a headline all capitals and no article. */
	BCCORE_API void Put(FString& Text, const TCHAR* Token, const FString& Word, bool bHeadline = false);
}
