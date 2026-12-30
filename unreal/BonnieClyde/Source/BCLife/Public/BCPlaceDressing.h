#pragma once

#include "GameFramework/Actor.h"
#include "Interfaces/BCLifeInterface.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCPlaceDressing.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** What hangs on the front of a place that something happened to: a wreath, a reward bill, a lamp for friends. Made on each machine, never replicated. */
UCLASS(NotPlaceable, Transient)
class BCLIFE_API ABCPlaceDressing : public AActor
{
	GENERATED_BODY()

public:
	ABCPlaceDressing();

	void Show(const FBCPlaceState& Place);
	/** The lamp burns from dusk to dawn. */
	void SetLampLit(bool bLit);

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wreath;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Notice;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lamp;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flame;
	bool bLampOut = false;
};

/** Keeps the dressings near the local camera in step with the replicated places. Does nothing on a dedicated server. */
UCLASS()
class BCLIFE_API UBCPlaceDressingSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	bool FindFront(FName Place, FTransform& Out) const;

	UPROPERTY(Transient) TMap<FName, TObjectPtr<ABCPlaceDressing>> Shown;
	float LookIn = 0.f;
};
