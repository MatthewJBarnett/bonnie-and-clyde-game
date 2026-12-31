#include "BCLegendBook.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "Misc/DateTime.h"

namespace
{
	FString ReadString(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Text;
		Json.TryGetStringField(Field, Text);
		return Text;
	}

	FName ReadId(const FJsonObject& Json, const TCHAR* Field)
	{
		const FString Text = ReadString(Json, Field);
		return Text.IsEmpty() ? NAME_None : FName(*Text);
	}

	double ReadDouble(const FJsonObject& Json, const TCHAR* Field)
	{
		double Number = 0.0;
		return Json.TryGetNumberField(Field, Number) ? Number : 0.0;
	}

	bool ReadFlag(const FJsonObject& Json, const TCHAR* Field)
	{
		bool bValue = false;
		return Json.TryGetBoolField(Field, bValue) && bValue;
	}

	FString JoinLines(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Out;
		const TArray<TSharedPtr<FJsonValue>>* Lines = nullptr;
		if (Json.TryGetArrayField(Field, Lines))
		{
			for (const TSharedPtr<FJsonValue>& Line : *Lines)
			{
				Out += (Out.IsEmpty() ? TEXT("") : TEXT("\n")) + (Line.IsValid() ? Line->AsString() : FString());
			}
		}
		return Out;
	}
}

void FBCLegendBook::Flatten(const FString& Path, const FJsonObject& Json)
{
	for (const auto& Pair : Json.Values)
	{
		const FString Key = Path + FString(*Pair.Key);
		const TSharedPtr<FJsonObject>* Inner = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		double Number = 0.0;
		if (!Pair.Value.IsValid())
		{
			continue;
		}
		if (Pair.Value->TryGetObject(Inner))
		{
			Flatten(Key + TEXT("."), **Inner);
		}
		else if (Pair.Value->TryGetArray(List))
		{
			for (int32 Index = 0; Index < List->Num(); ++Index)
			{
				if ((*List)[Index].IsValid() && (*List)[Index]->TryGetNumber(Number))
				{
					Numbers.Add(FString::Printf(TEXT("%s.%d"), *Key, Index), static_cast<float>(Number));
				}
			}
		}
		else if (Pair.Value->TryGetNumber(Number))
		{
			Numbers.Add(Key, static_cast<float>(Number));
		}
	}
}

void FBCLegendBook::Load(UBCDataSubsystem& Files)
{
	for (const TSharedPtr<FJsonValue>& Value : Files.GetBucket(TEXT("legend")))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Object))
		{
			continue;
		}
		const FJsonObject& Json = **Object;
		const FString Kind = ReadString(Json, TEXT("kind"));
		const FString Group = ReadString(Json, TEXT("group"));
		const FString Text = ReadString(Json, TEXT("text"));
		if (Kind == TEXT("rules"))
		{
			Flatten(FString(), Json);
			const TSharedPtr<FJsonObject>* List = nullptr;
			if (Json.TryGetObjectField(TEXT("deeds"), List))
			{
				for (const auto& Pair : (*List)->Values)
				{
					const TSharedPtr<FJsonObject>* Entry = nullptr;
					if (Pair.Value.IsValid() && Pair.Value->TryGetObject(Entry))
					{
						FDeedRule& Rule = Deeds.Add(FName(*FString(*Pair.Key)));
						Rule.Group = ReadId(**Entry, TEXT("group"));
						Rule.Size = static_cast<float>(ReadDouble(**Entry, TEXT("size")));
						Rule.Warm = static_cast<float>(ReadDouble(**Entry, TEXT("warm")));
					}
				}
			}
		}
		else if (Kind == TEXT("node"))
		{
			FNode& Node = Nodes.AddDefaulted_GetRef();
			FString Id = ReadString(Json, TEXT("id"));
			Id.RemoveFromStart(TEXT("node_"));
			Node.Id = FName(*Id);
			Node.Use = ReadId(Json, TEXT("use"));
			Node.Town = ReadId(Json, TEXT("town"));
			Node.At = ReadId(Json, TEXT("at"));
			Node.Name = ReadString(Json, TEXT("name"));
			Node.Keeper = ReadString(Json, TEXT("keeper"));
			Node.bNight = ReadFlag(Json, TEXT("night"));
			Node.bTeletype = ReadFlag(Json, TEXT("tele"));
			if (const FBCLocation* Location = Files.FindLocation(Node.At))
			{
				Node.Position = Location->Position;
			}
		}
		else if (Kind == TEXT("turn"))
		{
			FTurn& Turn = Turns.AddDefaulted_GetRef();
			Turn.Flag = ReadId(Json, TEXT("flag"));
			Turn.Place = ReadId(Json, TEXT("place"));
			Turn.How = ReadId(Json, TEXT("how"));
			Turn.Claim = static_cast<int32>(ReadDouble(Json, TEXT("claim")));
			bool bOut = false;
			Turn.Photo = Json.TryGetBoolField(TEXT("photo"), bOut) ? (bOut ? 1 : 0) : -1;
			TArray<FString> Names;
			JoinLines(Json, TEXT("cast")).ParseIntoArray(Names, TEXT("\n"));
			for (const FString& Name : Names)
			{
				Turn.Cast.Add(FName(*Name));
			}
		}
		else if (Kind == TEXT("rival"))
		{
			FRival& Rival = Rivals.AddDefaulted_GetRef();
			Rival.Group = FName(*Group);
			Rival.Place = ReadId(Json, TEXT("place"));
			Rival.Cents = static_cast<int32>(ReadDouble(Json, TEXT("cents")));
		}
		else if (Kind == TEXT("dead"))
		{
			FDead& Somebody = Dead.AddDefaulted_GetRef();
			Somebody.Name = ReadString(Json, TEXT("name"));
			Somebody.Trade = ReadString(Json, TEXT("trade"));
		}
		else if (Kind == TEXT("rumour"))
		{
			Texts.FindOrAdd(FString::Printf(TEXT("rumour/%s/%d/%s"), *Group, static_cast<int32>(ReadDouble(Json, TEXT("stage"))), *ReadString(Json, TEXT("twist")))).Add(Text);
		}
		else if (Kind == TEXT("how"))
		{
			Texts.FindOrAdd(FString::Printf(TEXT("how/%s/%s"), *ReadString(Json, TEXT("how")), ReadFlag(Json, TEXT("told")) ? TEXT("true") : TEXT("false"))).Add(Text);
		}
		else if (Kind == TEXT("who"))
		{
			Texts.FindOrAdd(TEXT("who/") + Group).Add(Text);
		}
		else if (Kind == TEXT("verse"))
		{
			const FString Part = ReadString(Json, TEXT("part"));
			Texts.FindOrAdd(Part == TEXT("deed") ? FString::Printf(TEXT("verse/%s/%s"), *Group, *ReadString(Json, TEXT("twist"))) : FString::Printf(TEXT("verse/%s/%s"), *Part, *ReadString(Json, TEXT("mood")))).Add(JoinLines(Json, TEXT("lines")));
		}
		else if (Kind == TEXT("rhyme"))
		{
			Texts.FindOrAdd(TEXT("rhyme/") + ReadString(Json, TEXT("mood"))).Add(JoinLines(Json, TEXT("lines")));
		}
		else if (Kind == TEXT("headline"))
		{
			Texts.FindOrAdd(FString::Printf(TEXT("headline/%s/%s"), *Group, *ReadString(Json, TEXT("twist")))).Add(ReadString(Json, TEXT("headline")) + TEXT("\n") + ReadString(Json, TEXT("body")));
		}
		else if (Kind == TEXT("away"))
		{
			Texts.FindOrAdd(TEXT("away/") + ReadString(Json, TEXT("what"))).Add(ReadString(Json, TEXT("headline")) + TEXT("\n") + ReadString(Json, TEXT("body")));
		}
		else if (Kind == TEXT("letter"))
		{
			Texts.FindOrAdd(TEXT("letter/") + ReadString(Json, TEXT("what"))).Add(ReadString(Json, TEXT("label")) + TEXT("\n") + ReadString(Json, TEXT("headline")) + TEXT("\n") + ReadString(Json, TEXT("body")));
		}
		else
		{
			// greet poster sign (mood), note (topic), look (clue), why (channel), desk (what), bill (part)
			for (const TCHAR* Field : { TEXT("mood"), TEXT("topic"), TEXT("clue"), TEXT("channel"), TEXT("what"), TEXT("part") })
			{
				const FString Key = ReadString(Json, Field);
				if (!Key.IsEmpty())
				{
					Texts.FindOrAdd(Kind + TEXT("/") + Key).Add(Text);
					break;
				}
			}
		}
	}
	if (!IsReady())
	{
		UE_LOG(LogBCLife, Warning, TEXT("No Content/Data/legend.json: word does not travel. Run node tools/export-data.mjs"));
	}
}

float FBCLegendBook::Rule(const TCHAR* Path, float Default) const
{
	const float* Found = Numbers.Find(FString(Path));
	return Found ? *Found : Default;
}

int32 FBCLegendBook::Count(const FString& Key) const
{
	const TArray<FString>* Found = Texts.Find(Key);
	return Found ? Found->Num() : 0;
}

FString FBCLegendBook::At(const FString& Key, int32 Index) const
{
	const TArray<FString>* Found = Texts.Find(Key);
	return Found && Found->IsValidIndex(Index) ? (*Found)[Index] : FString();
}

FString FBCLegendBook::Pick(const FString& Key, uint32 Seed) const
{
	const int32 Number = Count(Key);
	return Number > 0 ? At(Key, static_cast<int32>(BCLife::Hash(Seed, 41) % static_cast<uint32>(Number))) : FString();
}

FString BCLegend::TimeText(const UObject* Context, float Hours)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	const ABCGameState* Calendar = World ? World->GetGameState<ABCGameState>() : nullptr;
	const FDateTime Date = FDateTime(1932, 3, 1) + FTimespan::FromHours(Calendar ? Calendar->GetDateHours(Hours) : Hours);
	const int32 Hour = Date.GetHour();
	return FString::Printf(TEXT("%d:%02d %s, %d/%d"), Hour % 12 == 0 ? 12 : Hour % 12, Date.GetMinute(), Hour < 12 ? TEXT("a.m.") : TEXT("p.m."), Date.GetMonth(), Date.GetDay());
}

FString BCLegend::CarText(FName Model)
{
	if (Model.IsNone())
	{
		return TEXT("car");
	}
	FString Text = Model.ToString().Replace(TEXT("_b400"), TEXT("")).Replace(TEXT("_"), TEXT(" "));
	Text = FName::NameToDisplayString(Text, false);
	return Text.Replace(TEXT("V8"), TEXT("V-8"), ESearchCase::IgnoreCase);
}

FString BCLegend::CoatText(const UObject* Context, FName Outfit)
{
	if (Outfit.IsNone())
	{
		return TEXT("a plain coat");
	}
	if (UBCDataSubsystem* Files = UBCDataSubsystem::Get(Context))
	{
		for (const TSharedPtr<FJsonValue>& Value : Files->GetBucket(TEXT("items")))
		{
			const TSharedPtr<FJsonObject>* Item = nullptr;
			const TSharedPtr<FJsonObject>* Effect = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Item) && (*Item)->TryGetObjectField(TEXT("effect"), Effect) && ReadId(**Effect, TEXT("outfit")) == Outfit)
			{
				FString Name = ReadString(**Item, TEXT("name"));
				if (Name.Len() > 1 && !Name.StartsWith(TEXT("National")))
				{
					Name[0] = FChar::ToLower(Name[0]);
				}
				return Name;
			}
		}
	}
	return Outfit.ToString().Replace(TEXT("_"), TEXT(" "));
}

const TCHAR* BCLegend::PartText(int32 Part)
{
	static const TCHAR* const Parts[] = { TEXT("in the morning"), TEXT("in the afternoon"), TEXT("in the evening"), TEXT("at night") };
	return Parts[FMath::Clamp(Part, 0, 3)];
}
