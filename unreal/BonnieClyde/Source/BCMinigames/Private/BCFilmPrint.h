#pragma once

#include "GameFramework/Actor.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCFilmPrint.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** A photograph on a wall, with a pin through it. Everybody sees a small pale card; what is on it one reads by stepping up to it. */
UCLASS(NotPlaceable)
class ABCFilmPrint : public AActor, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCFilmPrint();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override;
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;

	UPROPERTY(Replicated) FName Item;

private:
	UPROPERTY(VisibleAnywhere, Category = "Film") TObjectPtr<UBoxComponent> Touch;
	UPROPERTY(VisibleAnywhere, Category = "Film") TObjectPtr<UStaticMeshComponent> Card;
};
