#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCNetTuningSubsystem.generated.h"

/** Gives every person the smoothing of Config/DefaultBCOnline.ini. Only machines that watch somebody else's movement use it. */
UCLASS()
class UBCNetTuningSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void Tune(AActor* Actor);

	FDelegateHandle SpawnHandle;
};
