#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "BCTypes.generated.h"

class AActor;

/** A named place, loaded from Content/Data/locations.json. World positions are in centimetres (X north, Y east). */
USTRUCT(BlueprintType)
struct BCCORE_API FBCLocation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "BC") FName Id;
	UPROPERTY(BlueprintReadOnly, Category = "BC") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "BC") FName Type;
	/** Z is 0: the data does not know the height of the ground. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") FVector Position = FVector::ZeroVector;
	/** Only towns have a radius. */
	UPROPERTY(BlueprintReadOnly, Category = "BC") float Radius = 0.f;
	/** The state it lies in: texas, louisiana, missouri... */
	UPROPERTY(BlueprintReadOnly, Category = "BC") FName Region;
};

/** Anything a system tells the others. Id is one of the BC.Event tags in Config/Tags. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "BC") FGameplayTag Id;
	UPROPERTY(BlueprintReadWrite, Category = "BC") TObjectPtr<AActor> Instigator = nullptr;
	UPROPERTY(BlueprintReadWrite, Category = "BC") TObjectPtr<AActor> Target = nullptr;
	UPROPERTY(BlueprintReadWrite, Category = "BC") FVector Position = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category = "BC") FName Name;
	UPROPERTY(BlueprintReadWrite, Category = "BC") float Amount = 0.f;
};
