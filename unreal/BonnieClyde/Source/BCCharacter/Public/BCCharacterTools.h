#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BCCharacterTools.generated.h"

class USkeletalMesh;

/** For Content/Python/bc/characters.py: settings of the engine that Python cannot reach. Does nothing outside the editor. */
UCLASS()
class BCCHARACTER_API UBCCharacterTools : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * How many triangles the lighter versions 1, 2, 3... keep (0 to 1) and from which screen size down they are shown.
	 * The versions must exist; regenerate them afterwards. False when nothing was changed.
	 */
	UFUNCTION(BlueprintCallable, Category = "BC|Editor") static bool SetLodSteps(USkeletalMesh* Mesh, const TArray<float>& Shares, const TArray<float>& ScreenSizes);
};
