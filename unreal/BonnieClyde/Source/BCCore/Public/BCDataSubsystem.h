#pragma once

#include "BCTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BCDataSubsystem.generated.h"

class FJsonObject;
class FJsonValue;

/** Reads the plain data written by tools/export-data.mjs into Content/Data. */
UCLASS()
class BCCORE_API UBCDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FBCLocation* FindLocation(FName Id) const { return Locations.Find(Id); }
	const TMap<FName, FBCLocation>& GetLocations() const { return Locations; }

	/** Entries of Content/Data/<Bucket>.json: missions, encounters, residents, items, cast... Cached; empty if the file is missing. */
	const TArray<TSharedPtr<FJsonValue>>& GetBucket(FName Bucket);

private:
	TMap<FName, FBCLocation> Locations;
	TMap<FName, TArray<TSharedPtr<FJsonValue>>> Buckets;
};
