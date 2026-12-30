# BCWorldGen: terrain, roads, water, foliage, map
Written, not compiled. This page covers `Terrain* Road* Water* Foliage* World*`, `Content/Python/bc/world.py` and `tools/worldgen`. Buildings and interiors in the same module have their own pages.

## Data formats (depend on these)
`tools/worldgen/gen.py` writes everything to `Content/Data/World/`. The same input and library versions give the same bytes on one computer; between computers the files are copied, not made (`build-the-world.md`). **All positions are Unreal centimetres** `[X north, Y east, Z up]`, all angles are Unreal yaw in degrees (0 = north, 90 = east), sizes in centimetres. Nothing here needs replicating: every machine loads the same files.

| File | Contents |
|---|---|
| `network.json` | roads, rail, rivers, footpaths as splines; junction nodes |
| `lots.json` | every building lot and site in towns and countryside |
| `structures.json` | bridges, culverts, levees, tunnels (storm drain, mine), crossings, lakes |
| `height.bcz` | ground height at 1 m, 5041 x 5041, 16 bit. Metres above datum = value / 256 |
| `weight_<layer>.bcz` | landscape paint layers, 1 m, 8 bit |
| `cover.bcz` | what grows or lies there, 1 m, one class per cell; the class names are listed in `scatter.json` |
| `trees.bin` | every tree, bush and large rock: species, position, yaw, scale |
| `scatter.json` | species table and ground-cover mixes per cover class |
| `horizon.bcz` | coarse height out to 40 km for the distant land |

### `lots.json`
`{ "lots": [ ... ] }`, each:
| Key | Meaning |
|---|---|
| `id` | stable, for example `dallas_elm_street_014`. Lots for a named place use the location id: `dallas_bank` |
| `location` | location id, or absent |
| `town` | `dallas west_dallas joplin gibsland boise_city grapevine kilgore stringtown`, or `country` |
| `district` | `downtown deep_ellum railyards market swiss_avenue residential`, or the town id |
| `zone` | `commercial civic industrial warehouse residential mansion shack farm site` |
| `kind` | what stands here: the location type, or a suggestion such as `shop house shack warehouse office farmhouse barn windmill billboard derrick` |
| `pos` | centre of the lot on the finished ground |
| `yaw` | the direction the **front** faces, towards its street. A model whose front is +X gets exactly this yaw |
| `w`, `d` | width along the street, depth away from it |
| `front` | middle of the front edge: where the pavement meets the door |
| `street`, `edge` | street name and road edge id it fronts |
| `walk` | pavement width in front, 0 if none |
| `corner` | true if a second street runs along one side |
| `partyL`, `partyR` | true if the neighbour on that side touches: use a blank party wall. Left and right as seen from the street |
| `floors` | suggested storeys |
| `drop` | fall of the natural ground from the back of the lot to the front, cm. Large values want a stepped cellar or stoop |

The ground inside a lot is graded flat at `pos.Z`, with a 3 to 6 m blend outside it.

### `network.json`
- `nodes`: `{id, pos, town?, place?}`. `place` is a location id.
- `edges`: `{id, name, kind, surface, a, b, half, walk, speed, town?, main?, pts}`. `kind`: `highway road dirt street alley`. `surface`: `asphalt brick concrete gravel dirt`. `half` is half the carriageway. `pts` is `[[X,Y,Z],...]` from node `a` to node `b`, 4 m apart, along the crown of the finished road. Join them with straight lines or a Catmull-Rom spline.
- `rail`: `{id, name, pts, stations:[{place, s}], gauge}` where `s` is the distance along the line and Z is the top of the rail.
- `rivers`: `{id, name, color, pts, half:[...], depth:[...], speed:[...]}`, running downstream; Z is the water surface.
- `paths`: `{id, kind, pts, half}`; `kind`: `foot farm_track river_trail`.

### `structures.json`
- `bridges`: `{id, type, over, edge|rail, edges, a, b, half, deck, pts}` (`edges`: every road that runs over it; `deck`: water level below); `type`: `viaduct truss_through truss_pony timber concrete low_water timber_trestle rail_truss`.
- `culverts`, `levees` `{id, pts, top}`, `crossings` (road over rail) `{pos, yaw, edge, rail}`.
- `tunnels`: `{id, kind, pts, half, height, portals:[{pos,yaw,type}], chambers:[{pos,r,name}]}`; Z is the floor. `kind`: `storm_drain mine cave`.
- `lakes`: `{id, name, color, level, depth, pts}` (closed outline).

### `.bcz` grids
Little endian: `"BCZ1"`, then int32 width, height, bytes per sample, filter, raw size, packed size, then a zlib block. Filter 1 means each row stores differences from the sample before it. Order is Unreal landscape order: index = `ix + iy * width`, `ix` runs north from X = -252000, `iy` runs east from Y = -252000.

### Hook for other map builders
`bc/world.py` makes `/Game/Generated/World/BC_World`, then calls `populate(ctx)` in every module of `bc/` that has one at top level. `ctx.lots`, `ctx.network`, `ctx.structures` are the parsed files, `ctx.actors` the editor actor subsystem, `ctx.world` the open level. Tag what you place `BCGenerated:<module>` and remove your own old actors first. Every actor of the map is loaded at that moment.

### `trees.bin` and `scatter.json`
`"BCT1"`, int32 count, tile size in cm, tiles per side; then int32 first index for each tile (plus one); then 16 bytes a plant: float X, float Y, uint16 height, uint8 species, variant, yaw, scale (hundredths), tilt, seed. The index of a plant is its identity in saves and on the network, so **a new `trees.bin` makes old saves forget which bushes were flattened**. `scatter.json` says which models of the art catalogs stand for each species and what covers the ground in each cover class. To change how a place looks up close, change `tools/worldgen/scatter.py`; no rebuild of the map is needed, only `gen.py --fast` and the `DA_Foliage` step.

# The generator, `tools/worldgen`
    python3.13 -m venv .venv && .venv/bin/pip install -r tools/worldgen/requirements.txt
    .venv/bin/python tools/worldgen/gen.py --shots shots/world      # about 8 minutes, 3.5 GB of memory; --fast skips the erosion
    .venv/bin/python tools/worldgen/check.py                        # reads the files back as the game does

1. `geo.py`: everything drawn by hand: heights, rivers, lakes, mesas, streets, rail, tunnels, sizes of lots, extra links. Change the map here.
2. `terrain.py`: stream-power erosion makes real drainage; 1.5 million rain drops cut rills and leave fans; loose slopes slide; wind builds dunes and scours round Boise City; limestone ledges, river beds with bars and cut banks, a benched quarry.
3. `network.py`: roads find the cheapest way over the eroded land, join where they meet, never on a bridge; then one least-squares problem gives all roads a common, limited grade. Highways at most 7.5%, dirt 14%, rail 2.2%.
   Afterwards `towns.level` levels the lots once more, because cutting the streets bends them.
4. `towns.py`: named places first, at the coordinates of `locations.js` (a lot may move a few metres; missions should use the lot), then streets fill with lots, then a site every 100 to 170 m along country roads.
   `CORE` lists the business block of each small town: shops wall to wall at the walk, trades dealt like cards; houses with gardens stand further out. `towns.surface` stretches one ground over a whole town, so that yards, walks and walls meet.
   `houses.py` asks the building plan where walls and doors will be: no grass under floors, bare earth along walls, a trodden path to every door.
5. `under.py` tunnels and portals, `cover.py` fields, fences, paint, plants, `export.py`.

# In Unreal
| Files | What they do |
|---|---|
| `BCWorldData` | reads the files once per process; heights, water, nearest road |
| `BCWorldMapSubsystem` | the public face, through `UBCWorldMapBase::Get(this)` in `BCCore/Public/Interfaces/BCWorldGenInterface.h` |
| `BCFoliageManager`, `BCFoliageSet` | trees, bushes, rocks, crops, grass, litter; what was knocked down |
| `BCWorldBuilder` and `BCTerrain/Road/Water*.cpp` | editor only: landscape, meshes, water |
| `bc/world.py` | stages, steps with a second way each, materials, calls the others; run by `Scripts/world.sh`, see `build-the-world.md` |

**Ground.** One landscape, 5041 samples at 1 m, Z scale 50, Nanite, 100 tiles, never streamed out: it is small, and six players can be anywhere. Beyond it a Nanite mesh runs 39 km to the horizon.
**Roads** are real geometry: crown, wheel ruts, washboard, potholes, a ragged edge that sinks into the shoulder, kerbs and slabs with joints. The wheels drive on the same triangles, to within 1 cm. Vertex colour: red wheel tracks, green where water stands, blue towards the edge, alpha grass between the ruts.
**Bridges**: riveted through and pony trusses, an arched city viaduct with balusters and lamps, timber trestles, low-water slabs. **Tunnels**: brick storm drain with a bent grille at the river, a timbered mine with ore rails, a cave. Manholes and cellars are places in `structures.json`; the hatch itself belongs to interaction, which moves the player between `bottom` and `top`.
**Plants.** Trees and boulders always exist (512 m groups). Bushes within 450 m, grass, crops and litter within 90 m, made on worker threads at 1.5 ms a frame. Plant models come from `assets-src/nature`. They are not visible in the editor until you press Play.
Mesh material slots are `MI_World_<slot>`, table in `bc/world.py`.

# Network model
- Files are the same everywhere, so ground, roads, water and plants need no traffic. Clients and server must run the same build.
- The only state is which bushes and thin trees are down: a fast array on `ABCFoliageManager`, always relevant, dormant until something falls. About 14 bytes a plant; driving fast through sagebrush costs the others about 0.2 kB/s. A late joiner gets the whole list (at most 800, 11 kB once) and sees the plants lying, not falling.
- Clients cannot ask for anything. The server finds plants under moving cars itself, ten times a second, and offers `FellPlants` to explosions. Thin trees never block cars, so the driver is never corrected by a tree the server already felled.
- The server makes tree collision within 130 m of **every** player. On clients the same components exist round the local player.
- `GetFelledPlants` and `SetFelledPlants` are for the save.

# Tuning
| Setting | Meaning | High | Mac 60 fps |
|---|---|---|---|
| `bc.GroundCover.Distance` | metres of grass round the camera | 90 | 60 |
| `bc.GroundCover.Density` | share of it, times `foliage.DensityScale` | 1 | .6 |
| `bc.Trees.WindDistance` | trees move up to here; still trees keep their cached shadows | 140 | 70 |
| `bc.Foliage.BudgetMs` | game thread time a frame | 1.5 | 1 |

They have the scalability flag; `Config/DefaultScalability.ini` should set them per `FoliageQuality` level. `LOADING_RANGE` in `bc/world.py`: 800 m of roads, fences and buildings round each player.

# Check when compiling
The code was type-checked and its geometry run against a small stand-in for the engine headers, not against Unreal.
- `ALandscapeProxy::Import` with an empty layer view, then `ULandscapeSubsystem::ChangeGridSize`; `ALandscapeProxy::VisibilityLayer` is not null at that moment; whether Nanite tiles are cut by the visibility layer without the hole material.
- `bEnableNanite` on the landscape, `bAffectsLandscape`, `bEnableLocalOnlyTessellation`, `LocalTessellationExtent` are set by reflection: a warning in the log means a name changed.
- Exported from the Water module: `UWaterSplineComponent::K2_SynchronizeAndBroadcastDataChange`, `UWaterBodyRiverComponent::SetRiverWidthAtSplineInputKey`. If the river is twice as wide as its bed, the width is measured from the middle: drop the factor 2 in `BCWaterBuilder.cpp`.
- `FMeshNaniteSettings::FallbackRelativeError` is in per cent of the mesh size. If cars float or sink by more than 1 cm, look here.
- `UInstancedStaticMeshComponent::AddInstances` in world space before `RegisterComponent`; updating instances of a component with static mobility.
- `ConfigurePartition` and `ConfigureDistantModels` find `RuntimePartitions`, `MainLayer`, `LoadingRange`, `HLODSetups` with `Name`, `HLODLayers`, `PartitionLayer` by name inside the runtime hash.
- `ForceLayersFullUpdate` of the landscape is called by name. `CheckGround` needs collision in the editor world.
- Squares over cellar stairs: collision and Nanite go by the lower corner of a square, as in the hole layer of the tunnels.
- `unreal.WorldPartitionBlueprintLibrary.get_actor_descs` returning a list.
- Names of the parameters in `/Water/Materials/WaterSurface/Water_Material_River`.

# Test plan
1. `Scripts/world.sh everything`, open `BC_World`: nothing left out in `world_report.txt`. Play from the Barrow filling station; drive to Dallas, Joplin and Boise City without a gap, step or floating kerb; `stat unit` on the way.
2. Walk the storm drain from the river grille to the bank cellar, the mine from the adit to the quarry.
3. Two clients, `Net PktLag=100`, `Net PktLoss=2`: one drives through brush at 60 km/h, the other sees the same plants fall the same way within half a second; no correction jolts for the driver.
4. Six clients in six towns: the host's frame time; each stands on trees' roots, rocks and bridges without falling through.
5. Fell 50 plants, join with a new client: they lie. Save, load: they still lie. Disconnect and return within 30 s: the same.
6. Edge of the map: `BC.Event.World.EdgeOfMap` once going out and once coming back, a wall 270 m further.
