#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BCEditorLibrary.generated.h"

class UMaterialExpression;
class UPhysicalMaterial;
class UTexture2D;

/** Small things the asset scripts need that the engine does not offer to Python. */
UCLASS()
class BCEDITOR_API UBCEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Surface is the number in PhysicalSurfaces of Config/DefaultEngine.ini, the same as in BCCollision.h. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static void SetSurfaceType(UPhysicalMaterial* Material, int32 Surface);

	/** Joins two material nodes by the position of their pins. False when a pin does not exist. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static bool ConnectPins(UMaterialExpression* From, int32 Output, UMaterialExpression* To, int32 Input);

	/** Names of the pins of a node, in order. Unnamed pins are empty. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static TArray<FString> GetInputPins(UMaterialExpression* Node);

	/** Mean colour of the imported picture, as light. Black pixels, which are the unused parts of an atlas, do not count. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static FLinearColor GetAverageColor(UTexture2D* Texture);

	/** Writes these assets, all of them compiled side by side first, and without rendering a picture of each for the content browser, which took a third of a second for every material.
	 * Returns the names of those that could not be written. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static TArray<FString> SaveQuietly(const TArray<UObject*>& Assets);

	/** The same for everything below this folder that has changed or is not on the disk yet, such as what an importer has made. Loads nothing. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static TArray<FString> SaveChanged(const FString& Folder);
};
