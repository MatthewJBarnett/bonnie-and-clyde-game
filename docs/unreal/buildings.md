# BCWorldGen: buildings, interiors, doors, streets
Written, not compiled. The C++ passes a syntax check against a hand-made stand-in for the engine types; the plan is generated and checked offline with 0 errors. Nothing has run in Unreal.
Files: `BCBuilding*` in `Source/BCWorldGen`, `BCCore/Public/Interfaces/BCBuildingInterface.h`, `Config/Tags/buildings.ini`, `Content/Python/bc/world_buildings*.py`, `Content/Data/buildings.json` (generated).

## How it works
| Step | File | Result |
|---|---|---|
| Lots | `world_buildings_lots.py` | `Content/Data/World/lots.json` and `network.json`; a built-in street grid if those are missing |
| What stands there | `world_buildings_design.py` | hand-written designs for every named place (`NAMED`), a grammar per district for the rest (`DISTRICTS`, `ordinary`, `roadside`) |
| Rooms | `world_buildings_plan.py` | nested splits of the footprint on the kit's 1.25 m grid, doors, windows, stairs; every room gets a way in |
| Furniture | `world_buildings_furnish.py` | furniture, lamps and use markers for 60 kinds of room, with a walk test |
| World | `world_buildings_compile.py` | places everything, blank walls against neighbours, opens alleys where a back yard has no way out |
| Pieces | `world_buildings_pieces.py` | kit pieces, plaster, floors, stairs, roofs, signs. What the artists have not made yet becomes plain boxes, listed by `python3 world_buildings_pieces.py` |
| Streets | `world_buildings_town.py` | lamps, poles and wires, hydrants, letter boxes; goods, signs on the walk, junk and weeds along every house by its use (`FRONT`, `BACK`, `DRESSED`); rails and troughs at the kerb (`HORSES`), one pump a garage, leaves in the gutters. Nothing with a body stands on a carriageway |
| Check | `world_buildings_check.py [--write] [--map x.png]` | see below; `--write` makes `buildings.json` |
| Editor | `world_buildings.py` | `bc/world.py` calls its `populate`, a town at a time; one place alone: `from bc import world_buildings; world_buildings.build(only='dallas_bank')` |

Everything is decided by seeds from the lot ids, so every machine and every run gives the same town. **Run the check with `--write` again whenever `lots.json` changes.**

Now: 1766 buildings, 1205 enterable (Dallas 296 of 650; every building of the small towns and the country, except privies), 9392 rooms on up to five walkable storeys plus cellars, 9901 doors, 38,400 markers, 13,600 lamps. No loading: interiors stand in place.
Walkable upper floors have a stair in the same shaft on each storey. Higher storeys of city blocks are shells with shallow furnished rooms behind the glass.

### The offline check
Fails on: buildings that overlap each other, a street or the edge of their levelled lot; hand-placed yard things inside buildings, each other or a street; an outside door that cannot reach the street over open ground; a room without a way in; a door or marker blocked by furniture; a named place without a building or without what its trade needs (`NEEDS`: a bank must have counter, register, safe, guard, phone, hostage spots...); fewer than 60 enterable buildings in Dallas. The editor step refuses to build a plan with errors.

## Interface
`UBCBuildingService::Get(WorldContext)` on every machine, loaded or not: `FindBuilding(id or place)`, `GetBuildingAt(position, &room)`, `GetMarkers(id, type)`, `FindNearestMarker`, `IsOpen`, `GetDoor(building, index)`; server: `ReserveMarker`, `ReleaseMarker`, `SetLocked`, `ExportSave`, `ImportSave`.
The first question waits for the file if it is still being read (a worker thread starts at world creation).
Marker types: `counter register safe loot stash alarm phone` (economy), `guard hostage cover hide stand work seat bed animal` (people), `stove wash wardrobe radio piano pool poker dance box` (activities), `car fuel` (vehicles). `role` says who belongs there, `item` what is in it.
`IBCDoorInterface` is implemented by `ABCBuildingDoor`: ask `IsDoorLocked`, `GetLockLevel` (3 = vault), `GetRoomBehind`; client `PredictUse`; server `UseDoor UnlockDoor KickDoor SetDoorLocked`.
Events: `BC.Event.Building.DoorUsed` (server), `BC.Event.BuildingFX.Door` (every machine, for sound).
Cells in named police stations and prisons get actors tagged `JailCell_<place>` for BCLaw.

## Network
| Thing | How it reaches everyone |
|---|---|
| Walls, furniture, lamps | in the map; not replicated |
| Doors | placed actors, `DORM_Initial`, push model. A change flushes dormancy once: pose and lock, 2 bytes. The angle is worked out locally. A late joiner sees the pose at once, without the swing |
| The opener | `PredictUse` moves the door at once; it goes back after 1 s if the server disagrees. Moving leaves do not block people, so prediction of walking is not disturbed |
| Streaming | the host unloads empty cells, so `UBCBuildingSubsystem` keeps every changed door and gives it back when the cell returns; the same list is the save |
| Panes | instanced meshes tagged `BCBreak.Window`: BCCombat swaps the hit one for a breakable, which replicates. Their bodies exist only near players or along an aimed gun, on each machine by itself; `FindPiece` finds a pane without a body |
| Boards, soot, dark windows | each machine reads `IBCLifeInterface::GetPlaceState` twice a second |
| Lamps, lit windows, neon | from the replicated clock and a fixed number per lamp, so all see the same windows lit |

Cost: 0 when nobody touches doors; six players opening one door a second each is about 0.3 kB/s per client. The server checks distance (4.5 m), lock and hours; clients cannot open anything themselves.
A shop outside its hours lets people out but not in. A locked lock (robbery, mission) holds both ways.

## Light
Lumens and kelvin of the time, about 11 lm per watt: bare 40 W bulb 430 lm at 2550 K, schoolhouse globe 1250 lm, bank globe 2000 lm, chandelier 3600 lm, workshop 3000 lm, oil lamp 170 lm at 1950 K, street lamp 4200 lm at 2750 K. Buildings without power have oil lamps.
Hours by habit in `ABCBuildingPart::IsLampOn`: homes from supper to bedtime and before dawn, shops by their hours, banks leave one lamp on, neon after 17:00.
`bc.Building.ShadowedLamps`: -1 = all with MegaLights, the 6 nearest without. Fake rooms are lit in four groups at different hours.
Materials: custom primitive data 0 (sheltered) on interiors, 1 (dirt) for soot, 3 (light) for lit windows, bulbs and neon. The kit's shining slots get instances with `FollowNight` 0, so that the building and not the night switches them.

## Tuning
Uses, walls, storeys and share of enterable buildings per district: `DISTRICTS`. Hours: `HOURS`. Shop names: `SHOP_NAMES`, `ELLUM_NAMES`. Furniture sizes: `ITEMS`; other names for models: `ALIAS`. Yard things: `YARD`. Lamps: `LAMPS`. Draw distances: `CULL` in `world_buildings.py`. Door speed, health and reach: top of `BCBuildingDoor.cpp`.

## What artists should know
- Signs come from the kit's `signs.json` by their text; a name that is not there is written in block letters made of strokes. The kit was checked piece by piece in a software renderer: walls, corners, shopfronts, roofs, porches, columns and signs meet as `KIT.md` says.
- Names are found by themselves when a model appears in a `catalog.json`. `python3 Content/Python/bc/world_buildings_pieces.py` prints what is missing, most wanted first.
- Hanging lamps: origin at the ceiling. Wall things: origin at the back. Table lamps and clutter: origin at the bottom. A street lamp should have a socket `lamp`.
- Parts called `door_*` move, `window_*` break.

## Check when compiling
1. `UWorld::GetSubsystem<UBCBuildingService>()` with an abstract base class returns the real subsystem.
2. `AActor::FlushNetDormancy` on `DORM_Initial` actors placed in the map, with Iris; that a door unloaded and loaded again on the server still reaches clients that never unloaded it.
3. `TFuture::Get() const` returning a copyable value; `Async(EAsyncExecution::ThreadPool, ...)`.
4. `SetDefaultCustomPrimitiveDataFloat`, `ULocalLightComponent::SetIntensityUnits`, `SetUseTemperature`, `MaxDrawDistance`.
5. Python: `StaticMeshEditorSubsystem.set_nanite_settings`, `MathLibrary.compose_transforms`, `is_spatially_loaded`, `static_materials[].material_slot_name` equal to the slot names of the GLB.
6. Sashes: the glass blocks people until it breaks, the wood does not collide.
7. Time and memory of the editor step: about 0.87 million instances, 4300 building actors, 9400 door actors, 63,000 components. Ordinary buildings share their components per 128 m square (`POOL`), pieces that are solid only close by per 64 m (`NEAR_POOL`); named places keep their own because they can burn. Numbers and reasons: `performance.md`.

## Test plan
1. `python3 Content/Python/bc/world_buildings_check.py`: 0 errors. Break something on purpose (move a lot, widen a counter) and see it fail.
2. Build `dallas_bank` alone in the sandbox: walk in, upstairs, to the cellar vault; no gaps, no blocked door; compare with a photograph of a bank hall of 1930.
3. Day to night at `BC.TimeScale 600`: shops, homes, neon and street lamps go on and off at their hours; two players see the same windows lit.
4. Two and six clients, `Net PktLag=100 PktLoss=2`: open, close, lock and kick doors at the same time; the opener sees no delay, nobody is thrown back in a doorway.
5. Join in progress after ten doors were opened, one broken and two windows shot out: all are as the others see them, without swinging or shattering again.
6. Leave a place by 1 km and come back: the broken door is still broken. Save, quit, load: the same.
7. Board, burn and restore a place with `BC.Life.Place`: boards, soot and dark windows on every machine.
8. `stat unit` and `stat gpu` in Elm Street at night on the M5, with and without MegaLights.

## Places of history
What docs/HISTORY.md asked for stands without a change of the terrain, so `Content/Data/World` and a landscape that is built already stay valid:
- `world_buildings_lots.py`: `KIND_OF` gives a lot another trade, `CHANGED` another size, `SITES` adds things on ground without a lot (wells, camps, depots). After an edit: `world_buildings_check.py --write`, `_assign.mjs --write`, `brands.py`, `agree.py`.
- Models: `assets-src/places/models.py`, built without Blender by `make.py` into `SourceArt/props` with a list of their own, `catalog_places.json`. A missing model is a box, as everywhere.
- A spec may have `stone` (another colour of stone), `turrets`, `gable`, and `landmark`: models that stand on the roof and are always loaded, such as the Magnolia Building's upper 26 floors.
- Rails, pipes and wheel tracks in `ALONG` (`world_buildings_compile.py`) follow the slope of the ground.
- Work in a second checkout: `BC_SOURCEART=<other checkout>/unreal/BonnieClyde/SourceArt`.
