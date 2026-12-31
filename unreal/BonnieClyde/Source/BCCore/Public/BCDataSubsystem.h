#pragma once

#include "BCTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/UniquePtr.h"
#include "BCDataSubsystem.generated.h"

class FJsonObject;
class FJsonValue;

/** Reads the plain data written by tools/export-data.mjs into Content/Data. The same on every machine, so it is never replicated. */
UCLASS()
class BCCORE_API UBCDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Null before the game instance exists and in editor worlds that are not playing. */
	static UBCDataSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FBCLocation* FindLocation(FName Id) const { return Locations.Find(Id); }
	const TMap<FName, FBCLocation>& GetLocations() const { return Locations; }
	/** Closest place on the map, optionally of one type. Null when there is none. */
	const FBCLocation* FindNearestLocation(const FVector& Position, FName Type = NAME_None) const;

	/** Entries of Content/Data/<Bucket>.json: missions, encounters, residents, items, cast... Cached; empty if the file is missing. The reference stays valid. */
	const TArray<TSharedPtr<FJsonValue>>& GetBucket(FName Bucket);
	/** The entry of a bucket whose "id" is Id, or null. */
	TSharedPtr<FJsonObject> FindEntry(FName Bucket, FName Id);
	/** A place in the middle of a sentence: "the Miners State Bank", but "Marco's Cafe". Exceptions are the records said_<id> of legend.json; towns have no article. */
	FString GetPlaceText(FName Id);

	/** The ids in cast.json, in order. */
	const TArray<FName>& GetCastIds() const { return CastIds; }

private:
	struct FBucket
	{
		TArray<TSharedPtr<FJsonValue>> Entries;
		TMap<FName, TSharedPtr<FJsonObject>> ById;
	};

	FBucket& LoadBucket(FName Bucket);

	TMap<FName, FBCLocation> Locations;
	TArray<FName> CastIds;
	/** Behind pointers so that references handed out survive the map growing. */
	TMap<FName, TSharedPtr<FBucket>> Buckets;
};
