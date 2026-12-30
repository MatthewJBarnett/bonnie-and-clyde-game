#include "BCSpokenLine.h"

#include "Containers/StringConv.h"

namespace
{
	int32 VowelOf(TCHAR Letter)
	{
		switch (FChar::ToLower(Letter))
		{
		case TEXT('a'): return 0;
		case TEXT('e'): return 1;
		case TEXT('i'): return 2;
		case TEXT('o'): return 3;
		case TEXT('u'): return 4;
		case TEXT('y'): return 2;
		default: return INDEX_NONE;
		}
	}
}

uint32 BCSpokenLine::Hash(const FString& Text)
{
	const FTCHARToUTF8 Bytes(*Text);
	uint32 Value = 2166136261u;
	for (int32 At = 0; At < Bytes.Length(); ++At)
	{
		Value ^= static_cast<uint8>(Bytes.Get()[At]);
		Value *= 16777619u;
	}
	return Value;
}

FName BCSpokenLine::GetRecordingName(const FString& Line)
{
	return FName(*FString::Printf(TEXT("vo_%08x"), Hash(Line.TrimStartAndEnd())));
}

float BCSpokenLine::Split(const FString& Line, TArray<FSyllable>& Out)
{
	Out.Reset();
	if (Line.Contains(TEXT(" / ")))
	{
		// A verse, one line of it between two strokes: sung. Four phrases of an old ballad tune, five notes and no more, slower than speech.
		static const int32 Tune[4][8] = { { 0, 0, 4, 7, 7, 9, 7, 4 }, { 4, 7, 9, 12, 9, 7, 4, 2 }, { 12, 12, 9, 7, 9, 7, 4, 2 }, { 0, 4, 4, 2, 0, -3, 0, 0 } };
		TArray<FString> Phrases;
		Line.ParseIntoArray(Phrases, TEXT(" / "));
		float Sung = 0.f;
		for (int32 Phrase = 0; Phrase < Phrases.Num() && Out.Num() < 130; ++Phrase)
		{
			TArray<FSyllable> Part;
			const float Spoken = Split(Phrases[Phrase], Part);
			for (int32 Index = 0; Index < Part.Num(); ++Index)
			{
				// The line stretches over the phrase, however many syllables it has, and comes home on the last.
				const int32 Note = Index == Part.Num() - 1 ? 7 : Index * 7 / FMath::Max(1, Part.Num() - 1);
				Part[Index].Time = Sung + Part[Index].Time * 1.45f;
				Part[Index].Pitch = FMath::Pow(2.f, static_cast<float>(Tune[Phrase % 4][Note] - 2) / 12.f);
				Out.Add(Part[Index]);
			}
			Sung += Spoken * 1.45f + 0.1f;
		}
		return Sung;
	}
	TArray<FString> Words;
	Line.ParseIntoArrayWS(Words);
	float Time = 0.04f;
	int32 PhraseStart = 0;
	for (int32 At = 0; At < Words.Num() && Out.Num() < 130; ++At)
	{
		const FString& Word = Words[At];
		const int32 First = Out.Num();
		bool bInVowel = false;
		for (int32 Letter = 0; Letter < Word.Len(); ++Letter)
		{
			const int32 Vowel = VowelOf(Word[Letter]);
			if (Vowel == INDEX_NONE)
			{
				bInVowel = false;
				continue;
			}
			// A single e at the end of a word is silent
			const bool bLast = Letter >= Word.Len() - 1 || (Letter == Word.Len() - 2 && !FChar::IsAlpha(Word[Letter + 1]));
			if (!bInVowel && !(Vowel == 1 && bLast && Out.Num() > First))
			{
				FSyllable& Syllable = Out.AddDefaulted_GetRef();
				Syllable.Time = Time;
				Syllable.Vowel = Vowel * 2 + (Word.Len() + Letter) % 2;
				Syllable.Volume = Out.Num() - 1 == First ? 1.f : 0.8f;
				Time += 0.158f;
			}
			else if (bInVowel)
			{
				Time += 0.03f;
			}
			bInVowel = true;
		}
		Time += 0.032f;
		const TCHAR End = Word.Len() > 0 ? Word[Word.Len() - 1] : TEXT(' ');
		const bool bStop = End == TEXT('.') || End == TEXT('!') || End == TEXT('?');
		if (bStop || End == TEXT(',') || End == TEXT(';') || End == TEXT(':') || At == Words.Num() - 1)
		{
			// The voice sinks through a phrase, and rises at the end of a question
			const int32 Count = Out.Num() - PhraseStart;
			for (int32 Index = PhraseStart; Index < Out.Num(); ++Index)
			{
				const float Along = static_cast<float>(Index - PhraseStart) / static_cast<float>(FMath::Max(1, Count - 1));
				Out[Index].Pitch = (End == TEXT('!') ? 1.12f : 1.07f) - 0.15f * Along + (End == TEXT('?') && Along > 0.72f ? (Along - 0.72f) * 1.1f : 0.f) + static_cast<float>((Index * 7919) % 7 - 3) * 0.012f;
				Out[Index].Volume *= End == TEXT('!') ? 1.25f : 1.f;
			}
			PhraseStart = Out.Num();
			Time += bStop ? 0.3f : 0.14f;
		}
	}
	return FMath::Max(1.1f, Time + 0.15f);
}

float BCSpokenLine::GetSeconds(const FString& Line)
{
	TArray<FSyllable> Ignored;
	return Split(Line, Ignored);
}
