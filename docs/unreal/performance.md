# Performance: budgets, findings, measuring
30 December 2026. **Nothing here has been measured in Unreal.** Three kinds of numbers:
- **Counted**: from the real building plan, plants, textures and code, with the generator's own Python run offline. Trust these to a few per cent.
- **Documented**: from Epic's pages (they describe 5.9). Links at the end.
- **Estimate**: experience and arithmetic. Milliseconds and megabytes below are estimates unless marked. The flight at the end replaces them.

## 1. What is loaded (counted)
| | Whole map | Dallas, 800 m round the bank | Joplin | Gibsland |
|---|---|---|---|---|
| Building actors (parts and doors) | 13,300 | 5,900 | 3,080 | 830 |
| Components | 88,300 | 43,300 | 16,700 | 6,400 |
| Instances | 1.08 million | 690,000 | 189,000 | 43,000 |
| of them solid, one physics body each | 626,000 | 411,000 | | |
| of them see-through, so without Nanite | 207,000 | 162,000 | | |
| Lamps (light components) | 14,900 | 8,300 | 3,400 | 600 |
| Door actors | 9,400 | 4,570 | 2,380 | 480 |

- `docs/unreal/buildings.md` says 47 components a building; it is 52. In Dallas the shared shells hold 22,500 components in 54 squares: 416 for each square, half of them with 6 instances or fewer. Colour is the reason: every tint is a material of its own.
- Everything has one loading range, 800 m. The comment in `BCBuildingPart.h:18` promises interiors "a grid with a short range"; no script makes that grid. 3,570 of the 4,570 loaded Dallas doors are inside houses.
- Lamps within 70 m of a street camera: 401 at the bank, 419 at the Joplin saloon. At one point of the street two to four overlap on average, 21 at most.
- Trees and plants: 241,000, of them about 180,000 always there. Grass ring at 90 m: 27,000 instances on prairie, 39,000 in corn.
- Textures at full size: 8.1 GB, of which `SourceArt/materials` 5.5 GB (223 pictures of 4096). The pool on a Mac is 1.8 GB, so streaming decides what is sharp.

## 2. Budgets
Frame: 16.6 ms. Game thread, render thread and graphics card each have to stay below it.

**Game thread, ms**
| System | Client | Host, one place | Host, six places | Now, estimated, six places |
|---|---|---|---|---|
| Characters: movement and brains (110) | 1.0 | 1.5 | 4.0 | 5 to 8 |
| Animation, game thread share | 0.5 | 0.6 | 1.2 | 2 |
| Crowd (up to 4,200) | 0.5 | 0.7 | 0.7 | 1.5 to 2.5, **on every machine** |
| Traffic and vehicles (130 cars, about 20 real) | 0.6 | 1.0 | 1.8 | 2 |
| Perception, combat, law, life, staff | 0.2 | 0.8 | 1.5 | 1.5 |
| Plants, weather, lamps | 0.6 | 0.7 | 1.0 | 1 |
| Streaming while driving | 2.0 | 2.0 | 2.5 | up to 10 |
| Network | 0.3 | 0.3 | 1.5 | 1.5 to 3 |
| Interface, sound, missions, rest | 1.2 | 1.4 | 1.6 | 1.6 |
| **Sum** | **7** | **9** | **16** | **over budget** |

**Graphics card, ms**, night street, for the settings recommended in finding 2
| | Base M5, Medium | M5 Max, Ultra | RTX 4070, High, 1440p |
|---|---|---|---|
| Nanite and base pass | 3.5 | 2.5 | 2.0 |
| Shadow depths and projection | 3.0 | 3.0 | 2.5 |
| Lumen | 3.0 (software) | 4.0 | 4.0 |
| Lamps | 1.5 (6 shadowed) | 2.5 (MegaLights) | 2.5 (MegaLights) |
| Sky, clouds, fog, front | 1.5 | 1.5 | 2.0 |
| Glass, hair, particles, rain | 1.0 | 1.0 | 1.0 |
| TSR and picture | 2.5 | 1.5 | 1.5 |
| **Sum** | **16** | **16** | **15.5** |

**Counts to stay under**, near one player: 12,000 components, 350,000 instances, 60,000 physics bodies, 3,000 building actors, 150 burning lamps, 100,000 instances in the ray tracing scene (documented figure for consoles at 30 frames a second), 6 shadowed lamps without MegaLights.

**Memory, MB** (one memory for processor and graphics on a Mac)
| | Now, Dallas | Now, host, six places | After findings 1 to 4 and 11, six places |
|---|---|---|---|
| Physics bodies, about 1 to 1.5 KB each | 400 to 600 | 600 to 900 | 200 to 350 |
| Components and actors, about 6 KB | 280 | 550 | 200 |
| Instance data, about 250 bytes | 170 | 270 | 200 |
| JSON kept as objects | 100 | 100 | 20 |
| Height and cover grids (counted) | 76 | 76 | 76 |
| Texture pool | 1,800 | 1,800 | 1,800 |
| Nanite pool and shadow pages | 900 | 900 | 650 |
| Lumen, ray tracing, frame buffers | 1,500 | 1,500 | 1,000 |
| Engine, animation, sound, code | 2,000 | 2,500 | 2,500 |
| **Sum** | **about 7.4 GB** | **about 8.5 GB** | **about 6.7 GB** |

macOS and a browser take 5 to 7 GB, so a 16 GB Mac is at its limit as host today; 24 GB is comfortable. Give the game 9 GB on 16 GB and 13 GB on 24 GB.

## 3. Findings, by expected gain
"Fix" is what the integrator types. Marked **[author]** where the file still has one.

### 1. One physics body for every solid piece: 411,000 in Dallas
`BCBuildingPart.cpp:77`, `world_buildings.py` `Batch.add`. Cost: 0.4 to 0.6 GB, slow loading, and most of the driving hitch: a new row of cells at 130 km/h, every 3.5 s, brings up to 175,000 instances and roughly 99,000 bodies. It is most likely the largest cost in the project.
Three quarters are pieces nobody can touch: 258,000 of the Dallas bodies are shell pieces above 4 m, and 176,000 belong to houses that cannot be entered (125,000 are both).
- Houses that cannot be entered: no collision on any piece. Add one invisible box for each wall and one for the roof, profile `BCBuilding`. In `Builder.building`, before the rows are put into batches: `if not b.enter: rows = [dict(r, c=None) for r in rows]`, then five `box` rows with `c=SOLID` in a group `hull`. `AddPieces` must then call `Component->SetHiddenInGame(true); Component->SetCastShadow(false);` for group `hull`.
- Their panes lose `BCBreak.Window` above the ground floor. Bullets then hit the hull box: decide whether the mark on the glass is enough.
- Enterable houses: no collision on cornices, brackets, letters, gutters and window trim above 4 m.
Expected: the first step takes Dallas from 411,000 to 235,000, the last one to roughly 150,000 (estimate). Under the budget of 60,000 only when enterable walls too become one box for each wall. Measure after the first step, then decide.

### 2. The base M5 starts at a level made for a far larger graphics chip
`BCGameUserSettings.cpp:54` gives every M3 or later with 16 GB **High**: hardware ray tracing, MegaLights and 55% of the native size.
- Epic lists hardware ray tracing and MegaLights as experimental on Apple, Nanite and virtual shadow maps as beta. Epic's budget for Lumen alone at 60 frames a second is 4 ms at 1080p on a console, which has roughly twice the graphics power of a base M5 (estimate).
- **Dynamic resolution does not exist on a Mac.** Epic's list is consoles and Windows. `DefaultDeviceProfiles.ini:11-14` relies on it, so on a Mac nothing catches a heavy frame: the fixed share in `MacScale` is all there is.
- Fix: return `Medium` unless the name contains `Pro`, `Max` or `Ultra`; `Pro` gets `High`.
- `MacScale` is a share of the window. A 14 inch screen is 3024 x 1964: 50% is 1.5 million pixels, and TSR still writes 5.9 million. Offer a window size of 2268 x 1473 as the default on base chips.
- Later, if the flight shows room: a small controller in `UBCGameUserSettings` that moves `r.ScreenPercentage` between 45 and 60 in steps of 5, at most once in two seconds.

### 3. Interiors load as far as house fronts
`world.py:24`, `BCWorldBuilder.cpp:246-270`, `world_buildings.py` `Builder.spawn`.
Furniture is hidden beyond 90 m and lamps beyond 70 m, yet both are loaded to 800 m. With 200 m, Dallas keeps 1,160 of 3,570 inner doors, about a third of 140,000 furniture pieces, and about a third of 8,300 lamps. Actors fall from 5,900 to about 3,200.
- `ConfigurePartition`: when the hash is a `UWorldPartitionRuntimeHashSet`, add a second `FRuntimePartitionDesc` to `RuntimePartitions`: `Name = "Interior"`, `MainLayer` a new `URuntimePartitionLHGrid` with the hash as outer, `CellSize = 6400`, `LoadingRange = 20000`. The loop that writes `LoadingRange` to **every** object must skip it. The property list says `RuntimePartitions` is editable, so reflection reaches it if it is private.
- `Builder.spawn`: `actor.set_editor_property('runtime_grid', 'Interior')` for the layer `INTERIOR` and for doors with `outside` false. Never set the name before the partition exists.
- By hand, if the code fails: World Settings, World Partition Setup, Runtime Settings.
- Doors keep their state already (`KeepDoor`, `RecallDoor`). Callers of `GetDoor` must accept null beyond 200 m.

### 4. A material for every colour: 22,500 shell components in Dallas
`world_buildings.py` `Assets.tiled`, `painted`, `Batch._put`; master `Kit` and `Layered` in `materials.py`.
Without the tint in the key the shared Dallas components fall from 25,700 to 12,800 (counted), and with `POOL = 256` to 6,700. Saves render thread time, about 100 MB and loading time.
- Put the tint into three floats of per-instance data (`PerInstanceCustomData3Vector` in the masters, with white as default), set `NumCustomDataFloats = 3` in `AddPieces`, and take the tint out of the key.
- Raising `POOL` alone brings only 13% and makes larger loading steps. Do the tint first.

### 5. The sun redraws all its shadows every frame, at the wrong resolution
`BCEnvironmentRig.cpp:583` turns the sun every frame: 0.25 degrees a second. Epic: any movement of a light throws away all its cached pages. So the cache never helps by day.
- Moving lights use **another** variable, `r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving`. It is not in our `DefaultScalability.ini`; the reference lists -1.5 as default. The numbers we tuned (0, -0.5) never act. Each full step is a factor of two in resolution.
- Fix in `DefaultScalability.ini`: `[ShadowQuality@1] ...DirectionalMoving=0.0`, `@2 =-0.5`, `@3 =-1.0`. Expected: 1 to 3 ms at noon on the M5.
- Also at level 1: `r.Shadow.Virtual.NonNanite.IncludeInCoarsePages=0` (check fog in front of glass and people).
- Do not step the sun in jumps: every jump costs the same and is seen.
- Not a mistake but a choice for Matthew: a day of 48 instead of 24 minutes does not change this cost.

### 6. 162,000 panes of real glass in Dallas, drawn at any distance
Panes are see-through, so without Nanite, and `CULL['shell'] = 0` never hides them. At Medium they are plain overdraw; at High each also asks for front-layer reflections.
- Houses that cannot be entered have painted rooms: use the opaque master `RoomWindow` with Nanite for their 87,000 Dallas panes above and on the ground floor.
- Other panes: cull at 150 m. In `Batch.add`: `if clear and layer == 'shell': cull = 15000.0`.

### 7. Lamps: 400 in reach, and without MegaLights all of them cast shadows
- **Mistake**: `BCBuildingSubsystem.cpp:358` asks for `r.MegaLights.Allow`. The name is `r.MegaLights.Allowed` (documented), as in `BCGameUserSettings.cpp:137`. The question finds nothing, counts as yes, and at **Low and Medium every burning lamp gets a virtual shadow map**. Fix: look for `r.MegaLights.Allowed` first, then `Allow`; when neither exists, budget 6.
- `BCBuildingPart.cpp:114`: 7,000 cm for every indoor lamp. Use 2,500 for lamps with `bDark` (no window: nobody outside can see them) and in cellars, 4,000 above 3.6 m, 7,000 otherwise. Lamps in reach: bank 401 to 165, theatre 164 to 64, Joplin saloon 419 to 251 (counted). MegaLights gets less grain too.
- `BCBuildingSubsystem.cpp:299-330` visits every loaded part twice a second and sorts all lamps. After finding 3 it is small. Then split it: a tenth of the parts every 0.05 s, so that 18:00 does not switch 2,000 lamps in one frame.

### 8. Streaming may take 10 ms of a frame while driving
Defaults: 5 ms for asynchronous loading and 5 ms for registering actors, each frame (documented).
- `DefaultEngine.ini` `[SystemSettings]`: `s.AsyncLoadingTimeLimit=3`, `s.LevelStreamingActorsUpdateTimeLimit=2`, `s.UnregisterComponentsTimeLimit=0.5`. Only after findings 1 and 3, or the world arrives late: at 130 km/h house fronts have 20 s and interiors 5 s to get ready.
- No HLOD layer is assigned anywhere, so towns appear at 800 m. On flat land that is visible. Assign an HLOD layer of the instancing kind to shells, then the range for shells may shrink to 500 m.
- Garbage collection walks every object once a minute: with 43,000 components a hitch of 10 to 25 ms. Findings 3 and 4 halve it.

### 9. The crowd is worked out in full, for the whole map, on every machine
`BCCrowdSubsystem.cpp:614-705`. Each frame, one thread, up to 4,200 people, three path samples each: 1.5 to 2.5 ms. People further than 300 m from this machine's camera are never drawn.
- Client: when the last known position is beyond 350 m from the camera, evaluate only if `((Frame + Person) & 15) == 0`.
- Host: the same with the distance to the nearest of all players.
- When skipping, multiply `DeltaTime` by 16 in the step limit, or people are held back by the "catch up" rule.
Expected: 0.4 ms.

### 10. Host: 110 people always animate, and each builds its own navigation
- `BCCombatSubsystem.cpp:286`: within 150 m of **any** player the bones are refreshed on the host even when nobody there sees them. Reduce to 60 m, and to 150 m only for a player whose `IsAimingWeapon()` is true. `BCCombatSubsystem.cpp:218` tests `NM_Standalone`, but a solo game is a listen server: test the number of connected guests instead, and record nothing without guests.
- `BCNPCCharacter.cpp:72`: every person builds paths for 45 m around them, also when sitting in a car at 50 km/h. Use 2,500 and 3,500, and unregister the invoker in `SetVehicle` when a car is given.
- Solid furniture and all walls feed the navigation. Finding 1 cuts this as well.

### 11. Starting: three seconds of reading on the game thread
- `buildings.json` (5.6 MB, 596,000 values) is read twice: well on a worker by `BCBuildingSubsystem.cpp:261`, and again on the game thread by `BCInteractionSubsystem.cpp:93`, through `GetBucket`, which keeps the whole tree, about 100 MB, until the game ends. Fix: fill `Places` from `UBCBuildingService`, or read on a worker and release the bucket.
- `network.json` (220,000 values) is read three times: `BCWorldData.cpp`, `BCLaneGraph.cpp`, `BCVehicleRoads.cpp:112`. One reader, shared. **[author]** for `BCWorldData.cpp`.
- `FBCWorldData::Load` unpacks 76 MB on the game thread. Behind the loading screen it is acceptable. **[author]**

### 12. The build computer is held to laptop limits
`DefaultDeviceProfiles.ini:7-10` applies to every Mac and wins over the quality level: 1.8 GB of textures, 384 MB of Nanite, 4,096 shadow pages, also on 64 GB. Fix: take the three pools out of the profile and set them in `ApplyFeatures` from `FPlatformMemory::GetConstants().TotalPhysicalGB`: up to 18 GB 1,800 / 384 / 2,048; up to 36 GB 3,000 / 512 / 4,096; above 6,000 / 1,024 / 8,192.

### 13. Smaller things
| Where | What | Fix |
|---|---|---|
| `DefaultScalability.ini` | no `FoliageQuality` section, so grass is 90 m at every level | `@0` 40 m, .4; `@1` 60 m, .6, trees 70 m; `@2` 90 m, 1; `@3` 120 m, 1 with `bc.GroundCover.Distance`, `.Density`, `bc.Trees.WindDistance` |
| `BCBuildingPart.cpp:83` | 24,000 small pieces on shelves and desks are in the ray tracing scene and the distance fields | when `CullDistance` is 0 < x <= 4500: `SetVisibleInRayTracing(false)`, `bAffectDistanceFieldLighting = false` |
| `BCBuildingDoor.cpp:95` | leaves are never hidden by distance | `SetCullDistance(Setup.bOutside ? 30000.f : 9000.f)` |
| `BCEnvironmentRig.cpp:942` **[author]** | the map of roofs is drawn again every 18 m: twice a second in a car, each time the whole scene from above | 3,500 instead of 1,800; the map reaches 64 m |
| `BCEnvironmentRig.cpp:1068` **[author]** | lightning is a second sun with shadows and an empty cache | shadows only from High upwards |
| `BCCombatFXSubsystem.cpp:432` | rebuilds every particle pool every frame | remove `MarkRenderStateDirty`; pass `true` as the last argument of the last `SetCustomDataValue` |
| `BCNPCCharacter.cpp:385-400`, `BCTrafficVisual.cpp:83-128`, `BCCrowdSubsystem.cpp:1060` | clothes, clips and cars load synchronously when first seen | ask `UAssetManager` for everything in `DA_Population` at world start and keep the handle |
| `BCTrafficSubsystem.cpp` `MakeReal` | all parking places for each player, 10 times a second | keep the list `NearParking` per player, refreshed every 0.5 s |
| `BCRoadBuilder.cpp:592, 617` **[author]** | roads keep every triangle for physics and ray tracing | keep; look at `stat RayTracing` first |
| `BCLawSubsystem.cpp:279`, `BCRobberySubsystem.cpp:182` | walk over all pawns | once a second and 5 times a second for 200 pawns: leave |

**Looked at and good**: doors do not tick and sleep on the network; parked cars sleep; traffic sends only corrections; grass is made on workers with a time limit; sight traces and path planning have limits; clocks and weather cost no bandwidth.

## 4. Features and quality levels
| Feature | Verdict |
|---|---|
| Strand hair | Ultra on a Mac, High on Windows, and only the ten cast bodies carry grooms: at most six in play. Budget 30,000 strands a head and automatic level of detail. Close conversation: 1.5 to 2.5 ms. No groom exists yet |
| Dust storm | the wall at 32 steps covers half the screen: 1 ms on a 4070, 2 to 3 on an M5 at 20 steps. Inside the storm the wall fades out, but it is still drawn: hide `DustWall` when its fade is 0 |
| Rain, dust in the air | one mesh of 9,000 drops: 0.3 ms |
| Volumetric fog | 0.9 ms on a 4070. At Medium the grid is 16 x 64, right for the M5 |
| Clouds | mode 0 traces a quarter: right |
| Niagara | none of our own. Smoke, fire and shots are instanced meshes moved on the game thread: at most 520 puffs for all cars, 0.2 to 0.4 ms in a fight |
| Substrate | `r.Substrate.ProjectGBufferFormat=1`: try 0 on the M5, as `core.md` says |

## 5. Network on the host
About 40 KB/s down for each guest in a chase: 200 KB/s up for five, 1.6 Mbit/s. Processor cost is what limits: 110 people, 20 to 35 cars, five views. Budget 1.5 ms.
- Doors: 4,570 in Dallas, asleep. With six places up to 9,400 are registered; after finding 3 about 3,000 stay.
- People at 20 updates a second to 160 m. If `stat net` shows more than 2 ms: 10 updates beyond 60 m.

## 6. Measuring, ten minutes
Needs `BC_World`. Use a `-game` window or a packaged build: the editor costs several ms and keeps its own graphics settings.
1. Start alone as host on the real map. Plug in the charger, close other programs.
2. `BC.Graphics 1` on a base M5, `BC.Graphics 3` on the M5 Max, `BC.Graphics 2` on the 4070. Wait until shaders have finished.
3. **`BC.Perf.Flight`**. About 5 minutes, hands off. Six stops: Dallas at noon, Dallas at night, storm at sunset, a drive at 130 km/h, prairie in a dust storm, woods.
4. At Dallas by night, once: `stat unit`, `stat gpu`, a screenshot. Then `stat RayTracing`.
5. Restart before playing: the flight lifts the frame limit.

`BC.Perf.Flight 10 8` is a short version. `BC.Perf.Stop` ends early. `BC.Perf.Count` prints what is loaded, to compare with section 1.

**Send back** in `docs/CONTRIBUTOR2.md`: `Saved/Profiling/BCPerf/<time>.txt` as text (a dozen lines), chip, memory, level, the two pictures. Keep the files of `Saved/Profiling/CSV` (one for each stop, in order); we ask for one if a number is odd.

**Host with guests**: `Scripts/play.sh 6`, on the host `BC.Perf.Count`, then `stat unit` and `stat net` with the players in different towns (`BC.Goto` moves only the host; guests have to drive). Six games on one computer share one graphics card, so only the host's `Game` time counts.

**Reading it**
| Seen | Do |
|---|---|
| `Game` highest | findings 9, 10; while driving 1, 3, 8 |
| `Draw` highest | findings 4, 6 |
| `GPU` highest at noon | finding 5; at night 7; everywhere 2 |
| more than 5 frames over 34 ms in the drive | findings 1, 3, 8 |
| more than 9 GB used | findings 1, 12 |

To test one suspicion in a minute: `r.Shadow.Virtual.Enable 0`, `r.Lumen.DiffuseIndirect.Allow 0`, `r.ScreenPercentage 40`, `bc.Building.ShadowedLamps 0`, `bc.GroundCover.Density 0`. The one that moves the number is the one to work on.

`BCPerfFlight.cpp` is written, not compiled. Check when compiling: that `CsvProfile Start` and `Stop` work through `GEngine->Exec`, and that the camera is the streaming source during the drive.

## Sources
dev.epicgames.com/documentation/en-us/unreal-engine/: `virtual-shadow-maps-in-unreal-engine` (moving lights, invalidation), `megalights-in-unreal-engine`, `lumen-performance-guide-for-unreal-engine`, `ray-tracing-performance-guide-in-unreal-engine` (100,000 instances), `dynamic-resolution-in-unreal-engine` (platforms), `world-partition-in-unreal-engine`, `macos-development-requirements-for-unreal-engine`, `unreal-engine-console-variables-reference`.
