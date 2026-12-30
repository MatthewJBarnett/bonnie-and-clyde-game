#include "BCWorldFile.h"

#include "BCLog.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TMap<FString, TSharedPtr<FJsonObject>> GReadWorldFiles;
}

TSharedPtr<FJsonObject> BCReadWorldFile(const FString& Name)
{
	check(IsInGameThread());
	if (const TSharedPtr<FJsonObject>* Found = GReadWorldFiles.Find(Name))
	{
		return *Found;
	}
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/World") / Name;
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path, FFileHelper::EHashOptions::None, FILEREAD_Silent))
	{
		return nullptr;
	}
	TSharedPtr<FJsonObject> Object;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, Object) || !Object.IsValid())
	{
		UE_LOG(LogBC, Error, TEXT("Bad JSON in %s: %s"), *Path, *Reader->GetErrorMessage());
		return nullptr;
	}
	GReadWorldFiles.Add(Name, Object);
	// Tens of megabytes: gone as soon as the world has started.
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Name](float) { GReadWorldFiles.Remove(Name); return false; }), 10.f);
	return Object;
}
