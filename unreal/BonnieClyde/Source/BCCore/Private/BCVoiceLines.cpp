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

FName BCVoiceLines::GetName(const FString& Line)
{
	return FName(*FString::Printf(TEXT("vo_%08x"), Hash(Line.TrimStartAndEnd())));
}

const FBCVoiceLine* BCVoiceLines::Find(const FString& Line)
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
			UE_LOG(LogBC, Warning, TEXT("No recorded lines: %s is missing or broken. People murmur."), *Path);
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
				(*Object)->TryGetStringField(TEXT("levels"), Entry.Levels);
			}
		}
	}
	return Table.IsEmpty() || Line.IsEmpty() ? nullptr : Table.Find(GetName(Line));
}
