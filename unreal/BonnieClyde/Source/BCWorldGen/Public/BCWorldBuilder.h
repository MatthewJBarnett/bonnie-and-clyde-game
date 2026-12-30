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

	/** Everything after this is built only inside this rectangle, widened to whole landscape components of 126 m. Four zeros: the whole map again. Stays until changed. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static void SetRegion(double MinX, double MinY, double MaxX, double MaxY);

	/**
	 * Landscape at 1 m with twelve painted layers and holes for tunnel mouths and cellar stairs, split into always loaded tiles.
	 * Cut: further one-metre squares to open, as pairs of grid numbers (ix, iy), from the "cut" lists of buildings.json.
	 */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool BuildLandscape(UMaterialInterface* Material, UMaterialInterface* HoleMaterial, const TMap<FName, UPhysicalMaterial*>& LayerSurfaces, const TArray<int32>& Cut);

	/** The same ground as ordinary meshes of 252 m, for when the landscape cannot be made. Removes the landscape. Returns the number of meshes. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildGroundMeshes(const TArray<int32>& Cut);

	/** Drops a line at many places and compares with height.bcz. Returns the share of places, 0 to 1, where the ground is there and right to 40 cm. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static float CheckGround();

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

	/** Rivers and lakes as plain sheets without the Water plugin. Swimming and wading do not need the plugin either: they ask the map data. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static int32 BuildWaterSheets();

	/** The actor that grows plants and ground cover, the wall round the map, and a player start. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool PlaceManagers(UBCFoliageSet* Foliage);

	/** World Partition: how far around each player the map is loaded, in cm. Grids of their own (interiors, the skyline) keep their range. False if the level is not partitioned. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool ConfigurePartition(int32 LoadingRange);

	/** World Partition: gives the main grid one level of distant models, made with this HLODLayer and seen up to LoadingRange cm. False when this engine keeps it elsewhere. */
	UFUNCTION(BlueprintCallable, Category = "BC|World Build", meta = (DevelopmentOnly))
	static bool ConfigureDistantModels(UObject* Layer, int32 CellSize, int32 LoadingRange);
};
