#include "BCDataSubsystem.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

void UBCDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	for (const TSharedPtr<FJsonValue>& Value : GetBucket(TEXT("locations")))
	{
		const TSharedPtr<FJsonObject> Object = Value->AsObject();
		if (!Object.IsValid())
		{
			continue;
		}
		FBCLocation Location;
		Location.Id = FName(*Object->GetStringField(TEXT("id")));
		Location.Name = Object->GetStringField(TEXT("name"));
		Location.Type = FName(*Object->GetStringField(TEXT("type")));
		Location.Position = FVector(Object->GetNumberField(TEXT("ux")), Object->GetNumberField(TEXT("uy")), 0.0);
		double Radius = 0.0;
		Object->TryGetNumberField(TEXT("uradius"), Radius);
		Location.Radius = static_cast<float>(Radius);
		Locations.Add(Location.Id, Location);
	}
}

const TArray<TSharedPtr<FJsonValue>>& UBCDataSubsystem::GetBucket(FName Bucket)
{
	if (const TArray<TSharedPtr<FJsonValue>>* Found = Buckets.Find(Bucket))
	{
		return *Found;
	}

	TArray<TSharedPtr<FJsonValue>> Entries;
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data") / Bucket.ToString() + TEXT(".json");
	FString Text;
	if (FFileHelper::LoadFileToString(Text, *Path))
	{
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Entries))
		{
			UE_LOG(LogTemp, Error, TEXT("Bad JSON in %s: %s"), *Path, *Reader->GetErrorMessage());
		}
	}
	return Buckets.Add(Bucket, MoveTemp(Entries));
}
