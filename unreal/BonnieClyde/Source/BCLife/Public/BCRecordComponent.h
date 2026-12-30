#pragma once

#include "Components/ActorComponent.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCRecordInterface.h"
#include "BCRecordComponent.generated.h"

/** What really happened, and nothing else. On the game state, server only and never replicated: guests have no business knowing. */
UCLASS()
class BCLIFE_API UBCRecordComponent : public UActorComponent, public IBCRecordInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCRecordComponent();

	/** BCLife writes here under the id of its own fact, so that one number means one deed everywhere. Adds to it when it is there. */
	void Put(const FBCDeedRecord& Deed);
	/** The next id nobody has used: BCLife's own counter must not fall behind it. */
	int32 GetNextId() const { return NextId; }

	// ---- IBCRecordInterface
	virtual const TArray<FBCDeedRecord>& GetDeeds() const override { return Deeds; }
	virtual const FBCDeedRecord* FindDeed(int32 Id) const override;
	virtual int32 FindRecent(FName Place, FName Doer, float WithinHours) const override;
	virtual int32 WriteDeed(const FBCDeedRecord& Deed) override;
	virtual void WriteThing(int32 DeedId, const FBCDeedThing& Thing) override;
	virtual void WriteHow(int32 DeedId, FName How) override;
	virtual FBCDeedChanged& OnDeed() override { return Changed; }

	// ---- IBCSaveable
	virtual FName GetSaveName() const override { return TEXT("record"); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

private:
	FBCDeedRecord* Edit(int32 Id);
	void Trim();

	UPROPERTY(Transient) TArray<FBCDeedRecord> Deeds;
	int32 NextId = 1;
	FBCDeedChanged Changed;
};
