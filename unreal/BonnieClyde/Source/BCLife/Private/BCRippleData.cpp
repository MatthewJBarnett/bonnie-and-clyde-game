#include "BCRippleData.h"

#include "BCDataSubsystem.h"
#include "BCLifeTypes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace
{
	double NumberIn(const FJsonObject& Json, const TCHAR* Field, double Otherwise)
	{
		double Value = 0.0;
		return Json.TryGetNumberField(Field, Value) ? Value : Otherwise;
	}

	bool FlagIn(const FJsonObject& Json, const TCHAR* Field)
	{
		bool bValue = false;
		return Json.TryGetBoolField(Field, bValue) && bValue;
	}

	FString TextIn(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Value;
		Json.TryGetStringField(Field, Value);
		return Value;
	}

	FName WordIn(const FJsonObject& Json, const TCHAR* Field)
	{
		const FString Value = TextIn(Json, Field);
		return Value.IsEmpty() ? NAME_None : FName(*Value);
	}

	void ListIn(const FJsonObject& Json, const TCHAR* Field, TArray<FString>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Json.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				Out.Add(Value->AsString());
			}
		}
	}

	EBCRippleKind KindFrom(const FString& Word)
	{
		static const TCHAR* const Words[] = { TEXT("none"), TEXT("rob"), TEXT("bank"), TEXT("fire"), TEXT("kill"), TEXT("mug"), TEXT("car"), TEXT("sold"), TEXT("gift"), TEXT("books"), TEXT("free"), TEXT("guard") };
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Words); ++Index)
		{
			if (Word == Words[Index])
			{
				return static_cast<EBCRippleKind>(Index);
			}
		}
		return EBCRippleKind::None;
	}
}

FBCRippleWhen FBCRippleData::ReadWhen(const FString& Text) const
{
	FBCRippleWhen Out;
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT(":"));
	if (Parts.Num() < 2)
	{
		return Out;
	}
	const FName Of(*Parts[1]);
	const int32 Area = Book.Areas.IndexOfByPredicate([Of](const FBCRippleArea& Item) { return Item.Id == Of; });
	if (Parts[0] == TEXT("house") && Parts.Num() > 2)
	{
		static const TCHAR* const Stages[] = { TEXT("fine"), TEXT("short"), TEXT("owing"), TEXT("gone"), TEXT("settled"), TEXT("bereaved"), TEXT("kin"), TEXT("lifted") };
		Out.Type = FBCRippleWhen::EType::House;
		Out.Index = Book.Houses.IndexOfByPredicate([Of](const FBCRippleHouse& Item) { return Item.Id == Of; });
		TArray<FString> Words;
		Parts[2].ParseIntoArray(Words, TEXT("|"));
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Stages); ++Index)
		{
			Out.Stages |= Words.Contains(FString(Stages[Index])) ? 1u << static_cast<uint32>(Index) : 0u;
		}
	}
	else if (Parts[0] == TEXT("trace") && Parts.Num() > 2)
	{
		Out.Type = FBCRippleWhen::EType::Trace;
		Out.Index = Book.Traces.IndexOfByPredicate([Of](const FBCRippleTrace& Item) { return Item.Id == Of; });
		Out.Step = FCString::Atoi(*Parts[2]) - 1;
	}
	else if (Parts[0] == TEXT("owner") || Parts[0] == TEXT("fear") || Parts[0] == TEXT("need") || Parts[0] == TEXT("blood") || Parts[0] == TEXT("care"))
	{
		Out.Type = Parts[0] == TEXT("owner") ? FBCRippleWhen::EType::Owner : Parts[0] == TEXT("fear") ? FBCRippleWhen::EType::Fear : Parts[0] == TEXT("need") ? FBCRippleWhen::EType::Need : Parts[0] == TEXT("blood") ? FBCRippleWhen::EType::Blood : FBCRippleWhen::EType::Care;
		Out.Index = Area;
		if (Area == INDEX_NONE && Parts[1] != TEXT("any"))
		{
			Out.Type = FBCRippleWhen::EType::Never;
		}
		return Out;
	}
	if (Out.Index == INDEX_NONE)
	{
		Out.Type = FBCRippleWhen::EType::Never;
	}
	if (Out.Type == FBCRippleWhen::EType::Never)
	{
		UE_LOG(LogBCLife, Warning, TEXT("ripples.json: nobody understands \"%s\"."), *Text);
	}
	return Out;
}

void FBCRippleData::Load(UBCDataSubsystem& Files)
{
	TMap<FName, TArray<TSharedPtr<FJsonObject>>> ByRecord;
	for (const TSharedPtr<FJsonValue>& Value : Files.GetBucket(TEXT("ripples")))
	{
		const TSharedPtr<FJsonObject>* Json = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Json))
		{
			ByRecord.FindOrAdd(WordIn(**Json, TEXT("record"))).Add(*Json);
		}
	}
	const auto Records = [&ByRecord](const TCHAR* Kind) -> const TArray<TSharedPtr<FJsonObject>>&
	{
		return ByRecord.FindOrAdd(FName(Kind));
	};

	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("tuning")))
	{
		for (const auto& Pair : Json->Values)
		{
			const FString Field(Pair.Key);
			double* Slot = Book.Tuning.Find(Field);
			double Number = 0.0;
			if (Slot && Pair.Value.IsValid() && Pair.Value->TryGetNumber(Number))
			{
				*Slot = Number;
			}
		}
		TArray<FString> Held;
		ListIn(*Json, TEXT("priceHeld"), Held);
		for (const FString& Word : Held)
		{
			PriceHeld.Add(FName(*Word));
		}
	}

	// Districts and places first: everything else points at them.
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("area")))
	{
		FBCRippleArea& Area = Book.Areas.AddDefaulted_GetRef();
		Area.Id = WordIn(*Json, TEXT("key"));
		Area.Name = TextIn(*Json, TEXT("name"));
		Area.MinRob = FMath::Max(1.0, NumberIn(*Json, TEXT("minRob"), 10.0));
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("place")))
	{
		const FName Home = WordIn(*Json, TEXT("area"));
		FBCRipplePlace& Place = Book.Places.AddDefaulted_GetRef();
		Place.Id = WordIn(*Json, TEXT("key"));
		Place.Area = Book.Areas.IndexOfByPredicate([Home](const FBCRippleArea& Item) { return Item.Id == Home; });
		Place.Value = NumberIn(*Json, TEXT("value"), 0.0);
		Place.bBank = FlagIn(*Json, TEXT("bank"));
		Place.bInsured = FlagIn(*Json, TEXT("insured"));
		Place.bPayroll = FlagIn(*Json, TEXT("payroll"));
		Place.Keeper = WordIn(*Json, TEXT("keeper"));
	}
	const TArray<TSharedPtr<FJsonObject>>& AreaRecords = Records(TEXT("area"));
	for (int32 Index = 0; Index < AreaRecords.Num(); ++Index)
	{
		FBCRippleArea& Area = Book.Areas[Index];
		const auto Places = [this](const FJsonObject& Json, const TCHAR* Field, TArray<int32>& Out)
		{
			TArray<FString> Words;
			ListIn(Json, Field, Words);
			for (const FString& Word : Words)
			{
				const int32 Found = Book.FindPlace(FName(*Word));
				if (Found != INDEX_NONE)
				{
					Out.Add(Found);
				}
			}
		};
		Places(*AreaRecords[Index], TEXT("places"), Area.Places);
		const TSharedPtr<FJsonObject>* Needs = nullptr;
		if (AreaRecords[Index]->TryGetObjectField(TEXT("needs"), Needs))
		{
			static const TCHAR* const Fields[] = { TEXT("food"), TEXT("fuel"), TEXT("doctor"), TEXT("guns") };
			for (int32 Need = 0; Need < UE_ARRAY_COUNT(Fields); ++Need)
			{
				Places(**Needs, Fields[Need], Area.Needs[Need]);
			}
		}
	}

	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("house")))
	{
		const FName In = WordIn(*Json, TEXT("area"));
		FBCRippleHouse& House = Book.Houses.AddDefaulted_GetRef();
		House.Id = WordIn(*Json, TEXT("key"));
		House.Area = Book.Areas.IndexOfByPredicate([In](const FBCRippleArea& Item) { return Item.Id == In; });
		House.Home = WordIn(*Json, TEXT("home"));
		House.Earner = TextIn(*Json, TEXT("earner"));
		House.Job = TextIn(*Json, TEXT("job"));
		House.Work = Book.FindPlace(WordIn(*Json, TEXT("work")));
		House.Credit = Book.FindPlace(WordIn(*Json, TEXT("credit")));
		House.Bank = Book.FindPlace(WordIn(*Json, TEXT("bank")));
		House.bThin = FlagIn(*Json, TEXT("thin"));
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("trace")))
	{
		FBCRippleTrace& Trace = Book.Traces.AddDefaulted_GetRef();
		Trace.Id = WordIn(*Json, TEXT("key"));
		TArray<FString> Words;
		ListIn(*Json, TEXT("on"), Words);
		for (const FString& Word : Words)
		{
			FBCRippleTrigger& On = Trace.On.AddDefaulted_GetRef();
			FString Kind = Word;
			FString Of;
			if (Word.Split(TEXT(":"), &Kind, &Of))
			{
				On.Of = FName(*Of);
			}
			On.Kind = KindFrom(Kind);
		}
		const TArray<TSharedPtr<FJsonValue>>* Steps = nullptr;
		if (Json->TryGetArrayField(TEXT("steps"), Steps))
		{
			for (const TSharedPtr<FJsonValue>& Step : *Steps)
			{
				Trace.Steps.Add(FMath::RoundToInt32(Step->AsNumber()));
			}
		}
		if (Trace.Steps.IsEmpty())
		{
			Trace.Steps.Add(48);
		}
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("return")))
	{
		FBCRippleReturn& Return = Book.Returns.AddDefaulted_GetRef();
		Return.Id = WordIn(*Json, TEXT("key"));
		Return.Scene = WordIn(*Json, TEXT("scene"));
		Return.Flag = WordIn(*Json, TEXT("flag"));
		Return.Kind = WordIn(*Json, TEXT("kind"));
		Return.Tone = WordIn(*Json, TEXT("tone"));
		Return.Link = NumberIn(*Json, TEXT("link"), 1.0);
		Return.After = FMath::RoundToInt32(NumberIn(*Json, TEXT("after"), 48.0));
		Return.When = ReadWhen(TextIn(*Json, TEXT("when")));
		Return.Line = TextIn(*Json, TEXT("line"));
		TArray<FString> Near;
		ListIn(*Json, TEXT("near"), Near);
		for (const FString& Word : Near)
		{
			Return.Near.Add(FName(*Word));
		}
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("situation")))
	{
		FBCRippleSituation& Situation = Book.Situations.AddDefaulted_GetRef();
		Situation.Id = WordIn(*Json, TEXT("key"));
		Situation.When = ReadWhen(TextIn(*Json, TEXT("when")));
		Situation.Hours = FMath::RoundToInt32(NumberIn(*Json, TEXT("hours"), 200.0));
		Situation.Headline = TextIn(*Json, TEXT("headline"));
		Situation.Body = TextIn(*Json, TEXT("body"));
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("standin")))
	{
		FBCRippleSuccessor Person;
		Person.Resident = WordIn(*Json, TEXT("resident"));
		Person.Name = TextIn(*Json, TEXT("name"));
		Person.bFemale = TextIn(*Json, TEXT("gender")) == TEXT("f");
		Person.Kin = TextIn(*Json, TEXT("kin"));
		Person.Line = TextIn(*Json, TEXT("line"));
		Successors.Add(Person.Resident, Person);
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("voice")))
	{
		ListIn(*Json, TEXT("lines"), Voices.FindOrAdd(WordIn(*Json, TEXT("key"))));
	}
	for (const TSharedPtr<FJsonObject>& Json : Records(TEXT("newcomer")))
	{
		ListIn(*Json, TEXT("men"), Men);
		ListIn(*Json, TEXT("women"), Women);
		ListIn(*Json, TEXT("family"), Families);
		ListIn(*Json, TEXT("lines"), Lines);
		StrangerKin = TextIn(*Json, TEXT("kin"));
	}
	UE_LOG(LogBCLife, Log, TEXT("Ripples: %d places, %d families, %d returns, %d people who can take over."), Book.Places.Num(), Book.Houses.Num(), Book.Returns.Num(), Successors.Num());
}

FString FBCRippleData::StrangerName(uint32 Seed, bool bFemale) const
{
	const TArray<FString>& First = bFemale ? Women : Men;
	if (First.IsEmpty() || Families.IsEmpty())
	{
		return TEXT("The new hand");
	}
	return First[static_cast<int32>(FBCRippleWeb::Hash(Seed, 1u) % static_cast<uint32>(First.Num()))] + TEXT(" ") + Families[static_cast<int32>(FBCRippleWeb::Hash(Seed, 2u) % static_cast<uint32>(Families.Num()))];
}

FString FBCRippleData::StrangerLine(uint32 Seed) const
{
	return Lines.IsEmpty() ? FString() : Lines[static_cast<int32>(FBCRippleWeb::Hash(Seed, 3u) % static_cast<uint32>(Lines.Num()))];
}
