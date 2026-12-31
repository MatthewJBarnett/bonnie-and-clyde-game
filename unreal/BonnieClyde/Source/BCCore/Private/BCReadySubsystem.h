#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCReadySubsystem.generated.h"

/** Writes the page READY of BCReady.h: twenty seconds after the person at this computer stands in the town, and again after every new body (death, another character, a loaded game). */
UCLASS()
class UBCReadySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	TWeakObjectPtr<const APawn> Person;
	/** Seconds with this body, and those in which nothing held the keys. */
	float Since = 0.f;
	float Free = 0.f;
	bool bHere = false;
	bool bWritten = false;
};
