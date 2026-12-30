#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BCModelAsset.generated.h"

class AActor;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** One moving or separate piece of a model: a door, a wheel, the glass of the windscreen. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCModelPart
{
	GENERATED_BODY()

	/** The node name from Blender: body, door_fl, wheel_rr... Transparent pieces of a part are a part of their own called <part>_glass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FName Name;
	/** Part this one hangs on; none for the model itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FName Parent;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TObjectPtr<UStaticMesh> Mesh = nullptr;
	/** Pivot (hinge, hub) relative to the parent part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FTransform Transform;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") bool bTransparent = false;
};

/** A marked point: muzzle, seat_0, exhaust. */
USTRUCT(BlueprintType)
struct BCCORE_API FBCModelSocket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FName Name;
	/** The part it moves with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FName Part;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FTransform Transform;
};

/**
 * What one Blender model became in Unreal, written by the importer. Asset path: /Game/Generated/Art/<area>/DA_<model>.
 * Unreal axes: the front faces +X, the origin is on the ground.
 */
UCLASS(BlueprintType)
class BCCORE_API UBCModelAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Parents come before their children. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<FBCModelPart> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<FBCModelSocket> Sockets;
	/** Everything solid in one mesh at rest, with all sockets: for a gun in a hand or a safe in a row. Null for vehicles, trains and buildings that have moving parts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TObjectPtr<UStaticMesh> Whole = nullptr;
	/** Tags from the artist's catalog. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") TArray<FName> Tags;
	/** All parts at rest, relative to the origin. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FBox Bounds = FBox(ForceInit);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "BC") FString Notes;

	/** Path of the asset for a model, for TSoftObjectPtr<UBCModelAsset>. */
	static FSoftObjectPath MakePath(const FString& Area, const FString& Model);

	const FBCModelPart* FindPart(FName Name) const;
	/** Where a part's pivot is at rest, relative to the model. */
	FTransform GetPartTransform(FName Name) const;
	/** Where a socket is at rest, relative to the model. False if there is none. */
	UFUNCTION(BlueprintPure, Category = "BC")
	bool GetSocketTransform(FName Name, FTransform& OutTransform) const;

	/**
	 * Adds a component per part to Owner, below Root, and returns them by part name. Call it on every machine with the same asset:
	 * the components are named after their parts, so moving parts can be referred to over the network, but they do not replicate.
	 */
	TMap<FName, UStaticMeshComponent*> CreateComponents(AActor* Owner, USceneComponent* Root, FName CollisionProfile) const;
};
