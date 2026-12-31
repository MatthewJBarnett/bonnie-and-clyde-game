#include "BCDataSubsystem.h"

#include "BCLog.h"
#include "BCTestMap.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

UBCDataSubsystem* UBCDataSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	return Instance ? Instance->GetSubsystem<UBCDataSubsystem>() : nullptr;
}

void UBCDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	for (const TSharedPtr<FJsonValue>& Value : GetBucket(TEXT("locations")))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Object))
		{
			continue;
		}

		FString Id, Type, Region;
		FBCLocation Location;
		(*Object)->TryGetStringField(TEXT("id"), Id);
		(*Object)->TryGetStringField(TEXT("name"), Location.Name);
		(*Object)->TryGetStringField(TEXT("type"), Type);
		(*Object)->TryGetStringField(TEXT("region"), Region);
		double X = 0.0, Y = 0.0, Radius = 0.0;
		(*Object)->TryGetNumberField(TEXT("ux"), X);
		(*Object)->TryGetNumberField(TEXT("uy"), Y);
		(*Object)->TryGetNumberField(TEXT("uradius"), Radius);
		if (Id.IsEmpty())
		{
			UE_LOG(LogBC, Error, TEXT("locations.json has an entry without an id."));
			continue;
		}

		Location.Id = FName(*Id);
		Location.Type = FName(*Type);
		Location.Region = FName(*Region);
		Location.Position = FVector(X, Y, 0.0);
		Location.Radius = static_cast<float>(Radius);
		Locations.Add(Location.Id, Location);
	}

	for (const TSharedPtr<FJsonValue>& Value : GetBucket(TEXT("cast")))
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		FString Id;
		if (Value.IsValid() && Value->TryGetObject(Object) && (*Object)->TryGetStringField(TEXT("id"), Id))
		{
			CastIds.Add(FName(*Id));
		}
	}
	if (CastIds.IsEmpty())
	{
		// Six players need six names even when the data is missing.
		UE_LOG(LogBC, Warning, TEXT("Content/Data/cast.json is missing or empty. Run node tools/export-data.mjs. Playing with the built-in names."));
		CastIds = { TEXT("clyde"), TEXT("bonnie"), TEXT("blanche"), TEXT("buck"), TEXT("dillinger"), TEXT("floyd"), TEXT("nelson"), TEXT("kelly"), TEXT("ma_barker"), TEXT("st_clair") };
	}
}

const FBCLocation* UBCDataSubsystem::FindNearestLocation(const FVector& Position, FName Type) const
{
	const FBCLocation* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	for (const TPair<FName, FBCLocation>& Pair : Locations)
	{
		const double Distance = FVector::DistSquared2D(Pair.Value.Position, Position);
		if (Distance < BestDistance && (Type.IsNone() || Pair.Value.Type == Type) && BCTestMap::IsPlaceHere(World, Pair.Key))
		{
			Best = &Pair.Value;
			BestDistance = Distance;
		}
	}
	return Best;
}

const TArray<TSharedPtr<FJsonValue>>& UBCDataSubsystem::GetBucket(FName Bucket)
{
	return LoadBucket(Bucket).Entries;
}

TSharedPtr<FJsonObject> UBCDataSubsystem::FindEntry(FName Bucket, FName Id)
{
	const TSharedPtr<FJsonObject>* Found = LoadBucket(Bucket).ById.Find(Id);
	return Found ? *Found : nullptr;
}

FString UBCDataSubsystem::GetPlaceText(FName Id)
{
	const FBCLocation* Location = FindLocation(Id);
	if (!Location)
	{
		return FString();
	}
	FString Said;
	const TSharedPtr<FJsonObject> Entry = FindEntry(TEXT("legend"), FName(*(TEXT("said_") + Id.ToString())));
	if (Entry.IsValid() && Entry->TryGetStringField(TEXT("text"), Said) && !Said.IsEmpty())
	{
		return Said;
	}
	return Location->Radius > 0.f ? Location->Name : TEXT("the ") + Location->Name;
}

UBCDataSubsystem::FBucket& UBCDataSubsystem::LoadBucket(FName Bucket)
{
	if (const TSharedPtr<FBucket>* Found = Buckets.Find(Bucket))
	{
		return **Found;
	}

	const TSharedPtr<FBucket> New = MakeShared<FBucket>();
	Buckets.Add(Bucket, New);

	// Lower case: a name remembers the spelling of whoever used it first, but packaged files are found by exact spelling on some systems.
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data") / (Bucket.ToString().ToLower() + TEXT(".json"));
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Path))
	{
		UE_LOG(LogBC, Warning, TEXT("No data file %s"), *Path);
		return *New;
	}

	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, New->Entries))
	{
		UE_LOG(LogBC, Error, TEXT("Bad JSON in %s: %s"), *Path, *Reader->GetErrorMessage());
		return *New;
	}

	for (const TSharedPtr<FJsonValue>& Value : New->Entries)
	{
		const TSharedPtr<FJsonObject>* Object = nullptr;
		FString Id;
		if (Value.IsValid() && Value->TryGetObject(Object) && (*Object)->TryGetStringField(TEXT("id"), Id))
		{
			New->ById.Add(FName(*Id), *Object);
		}
	}
	return *New;
}
