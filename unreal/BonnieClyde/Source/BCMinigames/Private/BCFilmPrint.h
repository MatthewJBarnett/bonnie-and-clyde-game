#pragma once

#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCFilmPrint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** An enlargement on a wall, with a pin through it. The photographer sees the real picture on it, friends the small one, and a pale card where there is none. */
UCLASS(NotPlaceable)
class ABCFilmPrint : public AActor, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCFilmPrint();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override;
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;

	UPROPERTY(Replicated) FName Item;

private:
	/** Asks the hands of the player at this machine for the picture, until they have an answer. */
	void Fill();

	FTimerHandle Again;
	int32 Tries = 0;
	UPROPERTY(VisibleAnywhere, Category = "Film") TObjectPtr<UBoxComponent> Touch;
	UPROPERTY(VisibleAnywhere, Category = "Film") TObjectPtr<UStaticMeshComponent> Card;
};
