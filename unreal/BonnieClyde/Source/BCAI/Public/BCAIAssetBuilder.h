#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "BCAIAssetBuilder.generated.h"

/** Makes the State Trees from the decision tables. Called by Content/Python/bc/ai.py; does nothing outside the editor. */
UCLASS()
class BCAI_API UBCAIAssetBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Creates or rebuilds ST_Civilian and the others in Folder, for example /Game/Generated/AI. Returns the paths that were built. */
	UFUNCTION(BlueprintCallable, Category = "BC|AI")
	static TArray<FString> BuildStateTrees(const FString& Folder);
};
