#include "BCVoiceLines.h"

#include "BCLog.h"
#include "Containers/StringConv.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

float FBCVoiceLine::GetLevel(float At) const
{
	const float Place = At * LevelsPerSecond - 0.5f;
	const int32 Index = FMath::FloorToInt32(Place);
	const auto Read = [this](int32 Number) { return Levels.IsValidIndex(Number) ? FMath::Clamp(static_cast<float>(Levels[Number] - TEXT('0')) / 63.f, 0.f, 1.f) : 0.f; };
	return FMath::Lerp(Read(Index), Read(Index + 1), Place - static_cast<float>(Index));
}

uint32 BCVoiceLines::Hash(const FString& Text)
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

namespace
{
	/** Who tells over the pictures of the opening is the same person as in the scenes. personOf in assets-src/audio/line-id.mjs. */
	FName VoiceOf(FName Speaker)
	{
		static const TMap<FName, FName> Telling = {
			{ TEXT("Bonnie Parker"), TEXT("bonnie") },
			{ TEXT("Clyde Barrow"), TEXT("clyde") },
			{ TEXT("Henry"), TEXT("henry_methvin") },
			{ TEXT("Cumie"), TEXT("cumie") },
		};
		const FName* Same = Telling.Find(Speaker);
		return Same ? *Same : Speaker;
	}

	const TMap<FName, FBCVoiceLine>& ReadVoices()
	{
		static TMap<FName, FBCVoiceLine> Table;
		static bool bRead = false;
		if (!bRead)
		{
			bRead = true;
			const FString Path = FPaths::ProjectContentDir() / TEXT("Data/voices.json");
			FString Text;
			TArray<TSharedPtr<FJsonValue>> Entries;
			const bool bLoaded = FFileHelper::LoadFileToString(Text, *Path);
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
			if (!bLoaded || !FJsonSerializer::Deserialize(Reader, Entries))
			{
				UE_LOG(LogBC, Warning, TEXT("No recorded lines: %s is missing or broken. Nobody is heard."), *Path);
			}
			Table.Reserve(Entries.Num());
			for (const TSharedPtr<FJsonValue>& Value : Entries)
			{
				const TSharedPtr<FJsonObject>* Object = nullptr;
				FString Id;
				double Seconds = 0.0;
				if (Value.IsValid() && Value->TryGetObject(Object) && (*Object)->TryGetStringField(TEXT("id"), Id) && (*Object)->TryGetNumberField(TEXT("seconds"), Seconds) && Seconds > 0.0)
				{
					FBCVoiceLine& Entry = Table.Add(FName(*Id));
					Entry.Seconds = static_cast<float>(Seconds);
					Entry.Name = FName(*Id);
					FString By;
					if ((*Object)->TryGetStringField(TEXT("by"), By))
					{
						Entry.By = FName(*By);
					}
					(*Object)->TryGetStringField(TEXT("levels"), Entry.Levels);
				}
			}
		}
		return Table;
	}
}

void BCVoiceLines::GetNames(TArray<FName>& Out)
{
	ReadVoices().GetKeys(Out);
}

FName BCVoiceLines::GetName(const FString& Line, FName Speaker)
{
	FString Name = FString::Printf(TEXT("vo_%08x"), Hash(Line.TrimStartAndEnd()));
	if (!Speaker.IsNone())
	{
		// Every run of other signs becomes one _.
		Name += TEXT("_");
		for (const TCHAR Letter : VoiceOf(Speaker).ToString().ToLower())
		{
			if ((Letter >= TEXT('a') && Letter <= TEXT('z')) || (Letter >= TEXT('0') && Letter <= TEXT('9')))
			{
				Name.AppendChar(Letter);
			}
			else if (!Name.EndsWith(TEXT("_")))
			{
				Name.AppendChar(TEXT('_'));
			}
		}
	}
	return FName(*Name);
}

const FBCVoiceLine* BCVoiceLines::Find(const FString& Line, FName Speaker)
{
	const TMap<FName, FBCVoiceLine>& Voices = ReadVoices();
	if (Voices.IsEmpty() || Line.IsEmpty())
	{
		return nullptr;
	}
	const FBCVoiceLine* Own = Speaker.IsNone() ? nullptr : Voices.Find(GetName(Line, Speaker));
	if (Own)
	{
		return Own;
	}
	const FBCVoiceLine* Plain = Voices.Find(GetName(Line));
	return Plain && (Plain->By.IsNone() || Plain->By == VoiceOf(Speaker)) ? Plain : nullptr;
}

const FBCVoiceLine* BCVoiceLines::FindKind(const FString& Line, FName Kind)
{
	const TMap<FName, FBCVoiceLine>& Voices = ReadVoices();
	if (Voices.IsEmpty() || Line.IsEmpty() || Kind.IsNone())
	{
		return nullptr;
	}
	if (const FBCVoiceLine* Own = Voices.Find(GetName(Line, Kind)))
	{
		return Own;
	}
	// Who else may lend a voice, the most alike first.
	static const TMap<FName, TArray<FName>> Alike = {
		{ TEXT("man"), { TEXT("worker"), TEXT("young_man"), TEXT("farmer"), TEXT("old_man") } },
		{ TEXT("young_man"), { TEXT("man"), TEXT("worker") } },
		{ TEXT("old_man"), { TEXT("farmer"), TEXT("man") } },
		{ TEXT("farmer"), { TEXT("old_man"), TEXT("man"), TEXT("worker") } },
		{ TEXT("worker"), { TEXT("man"), TEXT("farmer"), TEXT("young_man") } },
		{ TEXT("preacher"), { TEXT("man"), TEXT("old_man") } },
		{ TEXT("hobo"), { TEXT("worker"), TEXT("man") } },
		{ TEXT("woman"), { TEXT("young_woman"), TEXT("country_woman"), TEXT("old_woman") } },
		{ TEXT("young_woman"), { TEXT("woman") } },
		{ TEXT("old_woman"), { TEXT("country_woman"), TEXT("woman") } },
		{ TEXT("country_woman"), { TEXT("old_woman"), TEXT("woman") } },
		{ TEXT("policeman"), { TEXT("deputy"), TEXT("man") } },
		{ TEXT("deputy"), { TEXT("policeman"), TEXT("old_man") } },
	};
	if (const TArray<FName>* Others = Alike.Find(Kind))
	{
		for (const FName Other : *Others)
		{
			if (const FBCVoiceLine* Near = Voices.Find(GetName(Line, Other)))
			{
				return Near;
			}
		}
	}
	return nullptr;
}

void BCVoiceLines::FindAll(const FString& Line, const TArray<FName>& Party, TArray<FName>& Out)
{
	const TMap<FName, FBCVoiceLine>& Voices = ReadVoices();
	if (Voices.IsEmpty() || Line.IsEmpty())
	{
		return;
	}
	const FBCVoiceLine* Plain = Voices.Find(GetName(Line));
	if (Plain)
	{
		Out.AddUnique(Plain->Name);
	}
	if (Plain && Plain->By.IsNone())
	{
		return;
	}
	for (const FName Player : Party)
	{
		if (const FBCVoiceLine* Own = Voices.Find(GetName(Line, Player)))
		{
			Out.AddUnique(Own->Name);
		}
	}
}
