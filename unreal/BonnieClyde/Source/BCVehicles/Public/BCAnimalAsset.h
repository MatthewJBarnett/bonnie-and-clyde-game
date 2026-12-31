#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BCAnimalAsset.generated.h"

class UAnimSequence;
class USkeletalMesh;

/** One clip of an animal, made on the spot. */
USTRUCT(BlueprintType)
struct BCVEHICLES_API FBCAnimalClip
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TObjectPtr<UAnimSequence> Animation = nullptr;
	/** Ground speed at which the hooves stand still on the ground, cm/s. 0: it stands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") float Speed = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") bool bLoops = true;
};

/** A horse or a mule, written by import_art.py from SourceArt/animals: /Game/Generated/Art/animals/DA_<name>. The front of the mesh lies along +Y, the origin on the ground under the middle of the body. */
UCLASS(BlueprintType)
class BCVEHICLES_API UBCAnimalAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TObjectPtr<USkeletalMesh> Mesh = nullptr;
	/** idle walk trot pull stop head_toss graze, and shy when there is one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TMap<FName, FBCAnimalClip> Clips;
	/** The origin of the animal is so far ahead of the singletree that it pulls, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") float AheadOfHitch = 122.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<FName> Tags;

	/** Null when there is no such clip. */
	const FBCAnimalClip* FindClip(FName Name) const;
};
