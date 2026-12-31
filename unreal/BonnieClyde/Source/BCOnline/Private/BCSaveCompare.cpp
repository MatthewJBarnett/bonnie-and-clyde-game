// Two saved games side by side: what was in the file, and what the world says after loading it. For Scripts/check_next.sh save load.
#include "BCWorldSave.h"

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	using FFlat = TMap<FString, FString>;

	void FlattenText(const FString& Path, const FString& Json, FFlat& Out);

	/** Lists by what their entries are called, so that another order is no difference. */
	FString EntryName(const TSharedPtr<FJsonValue>& Value, int32 Index)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Object))
		{
			for (const TCHAR* Key : { TEXT("id"), TEXT("plate"), TEXT("weapon"), TEXT("item"), TEXT("i"), TEXT("key"), TEXT("who"), TEXT("cast") })
			{
				FString Found;
				if ((*Object)->TryGetStringField(Key, Found) && !Found.IsEmpty())
				{
					return Found;
				}
			}
		}
		return FString::FromInt(Index);
	}

	void FlattenValue(const FString& Path, const TSharedPtr<FJsonValue>& Value, FFlat& Out)
	{
		if (!Value.IsValid() || Value->IsNull())
		{
			return;
		}
		const TSharedPtr<FJsonObject>* Object = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		double Number = 0.0;
		bool bFlag = false;
		if (Value->Type == EJson::Object && Value->TryGetObject(Object))
		{
			for (const auto& Pair : (*Object)->Values)
			{
				FlattenValue(Path + TEXT(".") + FString(*Pair.Key), Pair.Value, Out);
			}
		}
		else if (Value->Type == EJson::Array && Value->TryGetArray(List))
		{
			for (int32 Index = 0; Index < List->Num(); ++Index)
			{
				FString Entry = Path + TEXT("[") + EntryName((*List)[Index], Index) + TEXT("]");
				while (Out.Contains(Entry))
				{
					Entry += TEXT("'");
				}
				Out.Add(Entry, TEXT("there"));
				FlattenValue(Entry, (*List)[Index], Out);
			}
		}
		else if (Value->Type == EJson::Number && Value->TryGetNumber(Number))
		{
			Out.Add(Path, FString::SanitizeFloat(Number));
		}
		else if (Value->Type == EJson::Boolean && Value->TryGetBool(bFlag))
		{
			Out.Add(Path, bFlag ? TEXT("true") : TEXT("false"));
		}
		else
		{
			FString Words;
			Value->TryGetString(Words);
			FlattenText(Path, Words, Out);
		}
	}

	void FlattenText(const FString& Path, const FString& Json, FFlat& Out)
	{
		// What a module wrote about a player is text within text.
		if (Json.StartsWith(TEXT("{")))
		{
			TSharedPtr<FJsonObject> Object;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
			if (FJsonSerializer::Deserialize(Reader, Object) && Object.IsValid())
			{
				FlattenValue(Path, MakeShared<FJsonValueObject>(Object), Out);
				return;
			}
		}
		Out.Add(Path, Json);
	}

	double AllowedDifference(const FString& Path, double Was)
	{
		const FString Low = Path.ToLower();
		FString Last = Low;
		int32 Dot = INDEX_NONE;
		if (Low.FindLastChar(TEXT('.'), Dot))
		{
			Last = Low.Mid(Dot + 1);
		}
		if (Last == TEXT("money") || Last == TEXT("cents"))
		{
			return 0.5;
		}
		if (Low.Contains(TEXT("translation")) || Low.Contains(TEXT("location")) || Last == TEXT("sackx") || Last == TEXT("sacky"))
		{
			// Three metres: the wheels settle, and somebody beside a wall is moved half a step.
			return 300.0;
		}
		if (Last == TEXT("health") && !Low.Contains(TEXT("vehicles")))
		{
			return 5.0;
		}
		if (Low.Contains(TEXT("rotation")))
		{
			return 0.3;
		}
		for (const TCHAR* Clock : { TEXT("hour"), TEXT("seconds"), TEXT("until"), TEXT("since"), TEXT("sentence"), TEXT("rested") })
		{
			if (Last.Contains(Clock))
			{
				return 1.5;
			}
		}
		return 0.03 + FMath::Abs(Was) * 0.005;
	}

	bool IsSame(const FString& Path, const FString& A, const FString& B)
	{
		if (A == B)
		{
			return true;
		}
		if (!A.IsNumeric() || !B.IsNumeric())
		{
			return false;
		}
		const double Was = FCString::Atod(*A);
		return FMath::Abs(Was - FCString::Atod(*B)) <= AllowedDifference(Path, Was);
	}
}

FString BCSave::Compare(const FBCWorldSave& Was, const FBCWorldSave& Is, int32& OutDifferent)
{
	OutDifferent = 0;
	// People go on talking, trains go on rolling, clouds move. For these it only counts that they are there.
	static const TSet<FString> Living = { TEXT("life"), TEXT("m:minds"), TEXT("m:legend"), TEXT("m:ripples"), TEXT("m:environment"), TEXT("m:trains") };
	int32 Same = 0;
	FString Wrong;
	for (const TPair<FName, FBCSaveSection>& Pair : Was.Sections)
	{
		const FString Section = Pair.Key.ToString();
		if (Section == TEXT("access") || Pair.Value.Text.IsEmpty())
		{
			continue;
		}
		const FBCSaveSection* Now = Is.Sections.Find(Pair.Key);
		FFlat Before;
		FFlat After;
		FlattenText(FString(), Pair.Value.Text, Before);
		if (Now)
		{
			FlattenText(FString(), Now->Text, After);
		}
		TArray<FString> Differences;
		int32 Missing = 0;
		for (const TPair<FString, FString>& One : Before)
		{
			if (One.Key.Contains(TEXT("partnerBody.transform")))
			{
				// They walk about.
				continue;
			}
			const FString* Found = After.Find(One.Key);
			Missing += Found ? 0 : 1;
			if (!Found || !IsSame(One.Key, One.Value, *Found))
			{
				Differences.Add(FString::Printf(TEXT("%s was %s, is %s"), *One.Key, *One.Value.Left(40), Found ? *Found->Left(40) : TEXT("missing")));
			}
		}
		// A car or a sack twice is as wrong as none.
		if (Section == TEXT("vehicles") || Section == TEXT("bags") || IsPlayerSection(Pair.Key))
		{
			for (const TPair<FString, FString>& One : After)
			{
				if (One.Value == TEXT("there") && !Before.Contains(One.Key))
				{
					Differences.Add(One.Key + TEXT(" is new"));
				}
			}
		}
		const bool bGood = Living.Contains(Section) ? Now && Missing * 2 <= Before.Num() : Differences.IsEmpty();
		if (bGood)
		{
			++Same;
			continue;
		}
		++OutDifferent;
		// Ids of players are nobody's business.
		Wrong += FString::Printf(TEXT("; %s (%d): "), IsPlayerSection(Pair.Key) ? TEXT("player") : *Section, Differences.Num());
		for (int32 Index = 0; Index < FMath::Min(Differences.Num(), 4); ++Index)
		{
			Wrong += (Index > 0 ? TEXT(", ") : TEXT("")) + Differences[Index];
		}
	}
	return FString::Printf(TEXT("%d parts as they were, %d different"), Same, OutDifferent) + Wrong;
}
