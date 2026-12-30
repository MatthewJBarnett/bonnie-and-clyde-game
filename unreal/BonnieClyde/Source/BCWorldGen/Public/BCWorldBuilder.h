#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "BCWorldBuilder.generated.h"

class UMaterialInterface;
class UPhysicalMaterial;
class UBCFoliageSet;

/**
 * Turns Content/Data/World into the level that is open in the editor. Called by Content/Python/bc/world.py, one step at a time.
 * Every step removes what it made before, so it can be repeated. Outside the editor these functions do nothing.
 */
UCLASS()
class BCWORLDGEN_API UBCWorldBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Reads the data files again. False if any are missing. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool ReloadData();

	/** Removes every actor of the open level that a step made. Step is the last part of the tag BCGenerated:world.<Step>. Returns how many. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 ClearStep(FName Step);

	/** Landscape at 1 m with twelve painted layers and holes for tunnel mouths, split into always loaded tiles. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool BuildLandscape(UMaterialInterface* Material, UMaterialInterface* HoleMaterial, const TMap<FName, UPhysicalMaterial*>& LayerSurfaces);

	/** The land beyond the landscape, out to 40 km. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool BuildHorizon();

	/** Carriageways, junctions, kerbs and pavements. Returns the number of meshes. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildRoads();

	/** Ballast, sleepers, rails and level crossings. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildRail();

	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildBridges();

	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildTunnels();

	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildFences();

	/** Water plugin rivers and lakes in one water zone. Materials: red, brown, green, bayou. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildWater(const TMap<FName, UMaterialInterface*>& Materials);

	/** The actor that grows plants and ground cover, the wall round the map, and a player start. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool PlaceManagers(UBCFoliageSet* Foliage);

	/** World Partition: how far around each player the map is loaded, in cm. False if the level is not partitioned. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool ConfigurePartition(int32 LoadingRange);
};
