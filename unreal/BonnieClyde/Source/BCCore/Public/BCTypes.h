#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BCTypes.generated.h"

/** A named place, loaded from Content/Data/locations.json. World positions are in centimetres (X north, Y east). */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLocation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FName Id;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) FName Type;
	UPROPERTY(BlueprintReadOnly) FVector Position = FVector::ZeroVector;
	/** Only towns have a radius. */
	UPROPERTY(BlueprintReadOnly) float Radius = 0.f;
};

/** Anything a system tells the others. Id is one of the BC.Event tags in Config/Tags. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite) FGameplayTag Id;
	UPROPERTY(BlueprintReadWrite) TObjectPtr<AActor> Instigator = nullptr;
	UPROPERTY(BlueprintReadWrite) TObjectPtr<AActor> Target = nullptr;
	UPROPERTY(BlueprintReadWrite) FVector Position = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite) FName Name;
	UPROPERTY(BlueprintReadWrite) float Amount = 0.f;
};
