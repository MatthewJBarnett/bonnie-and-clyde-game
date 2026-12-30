#include "BCAudioSettings.h"

UBCAudioSettings::UBCAudioSettings()
{
	Dial = { FName(TEXT("dallas")), FName(TEXT("border")), FName(TEXT("farm")) };
}

const FBCSoundEntry* UBCAudioBank::Find(FName Id) const
{
	if (Index.Num() != Sounds.Num())
	{
		Index.Reset();
		for (int32 At = 0; At < Sounds.Num(); ++At)
		{
			Index.Add(Sounds[At].Id, At);
		}
	}
	const int32* At = Index.Find(Id);
	return At && Sounds.IsValidIndex(*At) ? &Sounds[*At] : nullptr;
}

const FBCEngineEntry* UBCAudioBank::FindEngine(FName Id) const
{
	return Engines.FindByPredicate([Id](const FBCEngineEntry& Entry) { return Entry.Id == Id; });
}

const FBCStationEntry* UBCAudioBank::FindStation(FName Id) const
{
	return Stations.FindByPredicate([Id](const FBCStationEntry& Entry) { return Entry.Id == Id; });
}
