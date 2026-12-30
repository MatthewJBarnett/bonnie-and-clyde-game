#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCMaterialWeather.generated.h"

class UMaterialParameterCollection;

/**
 * Tells the master materials about the weather where this machine's camera is: wet streets, puddles, dust, wind in the trees, lit windows, season.
 * Reads IBCEnvironmentInterface, which is replicated state, and writes MPC_BC_World. Each machine for itself; nothing here is sent.
 */
UCLASS()
class BCCORE_API UBCMaterialWeatherSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UPROPERTY(Transient) TObjectPtr<UMaterialParameterCollection> Collection;
	/** Belongs to BCEnvironment, which writes the map of roofs around the camera into it. */
	UPROPERTY(Transient) TObjectPtr<UMaterialParameterCollection> EnvironmentCollection;
	FVector Wind = FVector(100.0, 0.0, 0.0);
	bool bStarted = false;
};
