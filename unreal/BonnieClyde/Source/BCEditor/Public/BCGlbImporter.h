#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BCGlbImporter.generated.h"

class UBCModelAsset;
class UMaterialInterface;

/** What a mesh without UCX_ pieces collides with. */
UENUM(BlueprintType)
enum class EBCMissingCollision : uint8
{
	/** Nothing at all: grass, decals, smoke. */
	None,
	/** Its bounding box. */
	Box,
	/** The triangles themselves: buildings and terrain pieces, which never move. */
	Mesh
};

USTRUCT(BlueprintType)
struct BCEDITOR_API FBCGlbOptions
{
	GENERATED_BODY()

	/** Folder for the assets, such as /Game/Generated/Art/props. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") FString Folder;
	/** Name of the model: SM_<Model>, DA_<Model>. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") FString Model;
	/** Import only this node and what hangs on it, moved to the origin. Empty for the whole file. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") FString RootNode;
	/** Materials that let light through. Nanite cannot draw them, so they become meshes of their own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TArray<FName> TransparentMaterials;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") EBCMissingCollision MissingCollision = EBCMissingCollision::Box;
	/**
	 * With EBCMissingCollision::Mesh: how far, in centimetres, the triangles that people stand on may lie from those that are seen. They are Nanite's simple version of the mesh, and
	 * without a limit it cuts the edges of a pavement: feet sink in. 0 leaves it to the engine.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") float CollisionError = 0.f;
	/** With moving parts: also makes SM_<Model> out of all of them, and calls the body SM_<Model>_body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") bool bWhole = false;
	/** A box of single pieces (bullet holes, broken parts): each mesh becomes a part under its own name, and none of them is called the body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") bool bSeparate = false;
	/** Leaves and grass: Nanite keeps their area when it simplifies them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") bool bFoliage = false;
	/** Copied into the model asset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") TArray<FName> Tags;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "BC") FString Notes;
};

/**
 * Turns a GLB written by assets-src into static meshes and a UBCModelAsset. The engine's own glTF importer is not used for these because the
 * game relies on names: moving parts keep their pivots, empties become sockets, UCX_ pieces become collision, and the front is turned to +X.
 * People are imported by the engine (see Content/Python/bc/import_art.py). Called from Python as unreal.BCGlbImporter.
 */
UCLASS()
class BCEDITOR_API UBCGlbImporter : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Returns null when nothing could be imported. Messages explain everything unusual. Existing assets are updated in place. */
	UFUNCTION(BlueprintCallable, Category = "BC")
	static UBCModelAsset* ImportModel(const FString& File, const FBCGlbOptions& Options, const TMap<FName, UMaterialInterface*>& Materials, TArray<FString>& Messages);
};
