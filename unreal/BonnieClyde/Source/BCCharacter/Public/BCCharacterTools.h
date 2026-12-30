#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BCCharacterTools.generated.h"

class UPhysicsAsset;
class USkeletalMesh;
class USkeleton;

/** For Content/Python/bc/characters.py: settings of the engine that Python cannot reach. Does nothing outside the editor. */
UCLASS()
class BCCHARACTER_API UBCCharacterTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * How many triangles the lighter versions 1, 2, 3... keep (0 to 1) and from which screen size down they are shown.
	 * The versions must exist; regenerate them afterwards when a share was changed. Each version is made from the one before it, so Shares count
	 * from there. Without Shares only the screen sizes are set. bShapes carries the shapes of the face over. False when nothing was changed.
	 */
	UFUNCTION(BlueprintCallable, Category = "BC|Editor") static bool SetLodSteps(USkeletalMesh* Mesh, const TArray<float>& Shares, const TArray<float>& ScreenSizes, bool bShapes);

	/** The hips and at least seven more bones have a body: somebody who can fall over. */
	UFUNCTION(BlueprintCallable, Category = "BC|Editor") static bool IsWholePerson(const UPhysicsAsset* Physics);

	/** Clips move the hips in proportion to the height of the person, and every other bone keeps the length that the person has. */
	UFUNCTION(BlueprintCallable, Category = "BC|Editor") static bool SetRetargeting(USkeleton* Skeleton);
};
