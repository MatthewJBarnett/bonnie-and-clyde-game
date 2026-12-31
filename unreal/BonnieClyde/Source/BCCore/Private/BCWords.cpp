#include "BCWords.h"

void BCWords::Put(FString& Text, const TCHAR* Token, const FString& Word, bool bHeadline)
{
	FString Plain = Word;
	if (bHeadline)
	{
		Plain.RemoveFromStart(TEXT("the "), ESearchCase::CaseSensitive);
		Plain = Plain.ToUpper();
	}
	const int32 Length = FCString::Strlen(Token);
	int32 At = 0;
	while ((At = Text.Find(Token, ESearchCase::CaseSensitive, ESearchDir::FromStart, At)) != INDEX_NONE)
	{
		FString One = Plain;
		FString Before = Text.Left(At);
		const FString Last = Before.TrimEnd().Right(1);
		if (One.Len() > 0 && (Last.IsEmpty() || Before.EndsWith(TEXT("\n")) || Before.EndsWith(TEXT(" \"")) || (Before.EndsWith(TEXT(" ")) && (Last == TEXT(".") || Last == TEXT("!") || Last == TEXT("?")))))
		{
			One[0] = FChar::ToUpper(One[0]);
		}
		if (One.Len() > 0 && Before.EndsWith(TEXT(" a "), ESearchCase::CaseSensitive) && FString(TEXT("aeiouAEIOU")).Contains(One.Left(1), ESearchCase::CaseSensitive))
		{
			Before = Before.LeftChop(1) + TEXT("n ");
		}
		Text = Before + One + Text.Mid(At + Length);
		At = Before.Len() + One.Len();
	}
}
