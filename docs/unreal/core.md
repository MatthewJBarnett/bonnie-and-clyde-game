# BCCore, BCEditor, configuration, art import, materials
Written, not compiled. Checked without Unreal: every engine call against the 5.8 documentation where it is listed; all shader code compiled as HLSL (`bc/check_hlsl.py`);
the GLB importer compiled against a stand-in for the engine types and run on the real buildings, wagons, furniture, trees and guns; the Python scripts run against a stand-in for `unreal` on all of SourceArt.

## Set up and run
| Command (in `unreal/BonnieClyde`) | What it does |
|---|---|
| `Scripts/build.sh` or `Scripts\build.ps1` | compiles the editor and makes every generated asset. `code`, `assets`, `editor`, `package` do one part |
| `Scripts/play.sh 2` or `6 150 3` | that many copies on this computer, joined to the first, over a line with 100 ms and 2% loss (or 150 ms and 3%). `LATE=60` delays the last one |
| `BC.Play 6 100 2` in the editor's console | the same inside one editor |
| `BC.Net 50 2` | spoils what this machine sends. Half the wanted round trip on both ends |
| `BC.Time 22`, `BC.TimeScale 0`, `BC.Money 500`, `BC.Goto dallas_bank`, `BC.Graphics 0..4` | host only, except graphics |

`build_all.py` skips what has not changed (`Saved/BCImport/stamps.json`) and writes `Saved/BCImport/result.txt`. One step: `import build_all; build_all.run(['import_art'])`.
Any `bc/<name>.py` with a `build()` runs; those not named in `ORDER` run last.

**Iris** needs its plugin in `BonnieClyde.uproject` (there) and `SetupIrisSupport(Target);` in the `Build.cs` of each module with replicated structs or arrays. To rule Iris out as the cause of a fault: `net.Iris.UseIrisReplication=0`.

## Test maps
Any map outside `/Game/Generated/World/` is a test map (`BCTestMap::Is`): modules that need the map data stay away (`ServicesOffOnTestMap` in `DefaultGame.ini`), three cars are parked at the start, nothing is saved. `BC.TestMap.Everything 1` turns that off. `BC.First [players] [ms] [loss]` plays our own characters in the sandbox; see `first-playable.md`. `-BCSkipTitle` skips title and character page.

## Interface
- **Input**: `UBCInputSubsystem::Get(this)->GetAction(BCInput::Sprint)`, `SetContextActive(LocalPlayer, BCInput::ContextVehicle, true)`. All actions, contexts and default keys are the table in `BCInputSubsystem.cpp`; no assets. `GetBindings`, `SetKey` (swaps with the action that had the key), `ResetKeys` are for the controls screen; `GetKey` for prompts.
- **Collision**: channels and profiles in `BCCollision.h`, surfaces in `BCSurface`; both mirror `DefaultEngine.ini`. Physical materials: `/Game/Generated/Materials/Physical/PM_<surface>`.
- **Clock**: `ABCGameState::Hour Day TimeScale GetDate()` are smooth and read only everywhere. The server uses `SetClock`, `SetTimeScale`. Events `BC.Event.Time.Hour`, `.Day` on every machine.
- **Player**: `ABCPlayerState::AddMoney(cents)` on the server, false when there is not enough. `ABCGameMode::RequestCast ReserveCast ReleaseCast IsCastFree`. Events `BC.Event.Player.*`.
- **Services**: `ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLaw.BCLawStateComponent"))))` in `StartupModule`. The server adds the component; it must replicate itself.
- **Data**: `UBCDataSubsystem::Get(this)->GetBucket("residents")`, `FindEntry(bucket, id)`, `FindLocation`, `FindNearestLocation`, `GetCastIds`.
- **Coordinates**: `BCCoordinates::FromData`, `YawFromData`.
- **Graphics**: `UBCGameUserSettings::Get()->SetPreset(...)`, `OnGraphicsChanged`, `UsesHardwareRayTracing/UsesMegaLights/UsesStrandHair`.
- **Models**: `UBCModelAsset`, below.

## Network model
| What | How | Cost per player |
|---|---|---|
| Clock | one struct with an anchor in server time, sent only when somebody changes it; every machine calculates the present. A wobble in the estimate of server time never moves the sun backwards (up to 3 s) | nothing while time runs |
| Character, money | on the player state, polled, sent at once on change | under 0.1 KB/s |
| Service components | created by the server, arrive with the game state for late joiners | their own |

- A guest starts beside a friend, on streamed ground; without friends the height comes from `UBCWorldMapBase`, so it works where nothing is loaded.
- `PreLogin` counts reserved places. `ABCOnlineGameMode` (BCOnline) is the project's game mode and decides who returns.
- Config: 200 KB/s ceiling per player, 60 Hz server, World Partition streaming on the server around every player. **State that must last never lives on an actor in a cell.**
- Budget: 40 KB/s down per guest in a chase with six people. Characters 10, cars 12, crowd and law 12, everything else 6.
- Cheating: clients can only ask. The clock, money and characters have no client RPC in this module.

## Models: from Blender to Unreal
`SourceArt/<area>/<model>.glb` becomes, in `/Game/Generated/Art/<area>/`:
- `DA_<model>`: `UBCModelAsset` with `Parts` (name, parent, mesh, pivot), `Sockets`, `Tags`, `Bounds`, `Whole`. `CreateComponents(Owner, Root, Profile)` builds it; `MakePath(area, model)` finds it.
- `SM_<model>`: a model without moving parts, or, in every area except vehicles, rail and buildings, all parts joined at rest. The body is then `SM_<model>_body`.
- `SM_<model>_<part>`: each moving part; `..._glass`: the transparent pieces, without Nanite.

Axes: Blender -Y (front) becomes +X, Blender +X becomes -Y, Z stays; metres become centimetres. Building kit pieces run along Y, outside faces +X, and a rotation of r degrees in Blender is a yaw of -r.

| In the file | Becomes |
|---|---|
| mesh nodes `door_fl`, `slide`... | parts with their own pivot. More than 48 meshes: only the ones with known moving names |
| an empty with meshes below it (`wheel_fl` over `wheel_fl_mesh`) | one part that turns about the empty |
| other empties, with or without `SOCKET_` | sockets, on the part they hang on |
| `UCX_<node>_01`, `UCX_<model>_<part>_01` | collision; boxes are recognised and stay boxes. Without any: buildings and wagons use their triangles, plants nothing, the rest a box |
| `_LOD1`, `_IMP` | ignored: Nanite |
| vertex colours | kept as numbers, exactly as in the file |

**Materials of a model.** The name of the material is looked up in the area's `materials.json` (or the one named by `"surfaces"` in the catalog row; `carsteel__cccccc` is slot `carsteel` with a tint), then among the surfaces in `SourceArt/materials`, and otherwise made from the pictures in the GLB. Instances: `/Game/Generated/Art/<area>/Materials/MI_<slot>`, with a hash behind the name when they come from a GLB.
Slot keys: `base_color normal orm emissive` (paths), `rough metal` (multipliers), `tint tint_all palette chip var grime wear`, `kind` (`glass decal cloth emissive`...), `night emit`, `alpha`, `phys`, `normal_format` (`directx` is assumed; normals inside a GLB are always OpenGL).
Master by name: `glass*` Glass, `paint*` on vehicles CarPaint, `leaf*` and other two-sided plants Foliage, wood of plants Bark, tables with age in the vertices Kit, cloth Cloth, alpha `MASK` the masked versions, the rest Surface.
Pictures must be PNG or JPEG. WebP is converted when `sips` (every Mac), `dwebp`, `ffmpeg` or `magick` exists.
People are imported by `bc/characters.py`. Other skinned models (animals) come through `import_art`; variants of a species share `SKEL_<species>`.

**Tileable surfaces** (`SourceArt/materials/<name>/<name>.json`): `/Game/Generated/Surfaces/MI_<name>` for models with UVs, `MI_<name>_World` projected on the world, `MI_Landscape` for the ground (layers of `tools/worldgen/cover.py`; the table `GROUND` in `import_art.py` picks a surface for each, and a layer without one is a plain colour).

## Materials: `/Game/Generated/Materials/M_BC_*`
All are Substrate, share one weather, and are built by `bc/materials.py` from `bc/material_hlsl.py`.

| Master | For |
|---|---|
| Surface, SurfaceMasked, SurfaceSkinned | anything with its own textures. Switches `VertexTint`, `Glows`, `ObjectSpace` |
| Kit | buildings and rail: random number, cavity, grime and wear in the vertices; palette, tint, chips |
| Layered, Landscape | world-projected surfaces (triplanar), random shifts that hide the repeat, edges broken by noise. Mesh layers B and C follow vertex red and green |
| CarPaint | enamel with orange peel, sun fade, swirl scratches, gouges to primer and rust, mud, dust |
| Glass, RoomWindow | clear pane with dirt, smears and drops; opaque pane with a painted, lit room behind it |
| Cloth, ClothMasked | weave that appears up close, fuzz, fading, stains |
| Skin, Eye, HairCards, HairStrands | subsurface profile, pores, sweat, dirt, blood; refracted iris; hair |
| Foliage, FoliageMasked, Bark | light through leaves, seasons, wind. Vertex R bend, G phase, B open sky, A flutter |
| Decal | projected marks, with wear |

**Weather**: `UBCMaterialWeatherSubsystem` samples `IBCEnvironmentInterface` at the camera and writes `MPC_BC_World`. Scalars `Wetness Puddles Rain Dust Wind WindGust Night` (0 to 1) and `Season` (0 spring, 1 summer, 2 autumn, 3 winter); vectors `WindDirection DustColor Shelter`.
What lies under a roof, a porch or an awning stays dry by itself within 64 m of the camera: the masters read BCEnvironment's map of roofs (`/Game/Generated/Environment/RT_Shelter`, `Shelter`). `materials.py` makes that asset when it is missing; `bc/environment.py` must keep it and not delete it.

**Per object, without an instance**: custom primitive data on the component. Zero is the normal state.
0 Sheltered (1 = never wet or dusty), 1 Dirt, 2 Damage, 3 Light on, 4 to 6 paint colour, 7 use that colour, 8 Soaked, 9 Blood. Set 0 to 1 for rooms and tunnels deep under other things, and for anything that must stay dry beyond 64 m.

`materials.instance(path, master, scalars, vectors, textures, switches, phys)` for scripts; `materials.describe('CarPaint')` lists parameters; ready-made ones are in `bc/material_table.json` (`MI_Chrome`, `MI_Neon_Red`, `MI_Decal_Oil`...).
Detail textures: `assets-src/core/detail_textures.py` to `SourceArt/core`.

## Quality levels
Low, Medium, High, Ultra, Cinematic (30 frames a second). First start picks one from the graphics card: an M5 Max gets Ultra, a plain M5 gets Medium, which is lifted for it. `DefaultScalability.ini` holds the levels, `UBCGameUserSettings` what depends on chip and memory. Targets: `performance.md`.
| | Low | Medium | High | Ultra |
|---|---|---|---|---|
| Lumen | off | software | hardware if the card can | hardware, hit lighting on Windows |
| Lamps | shadowed lights | shadowed lights | MegaLights with ray tracing | MegaLights |
| Hair | cards | cards | strands on Windows, cards on Mac | strands |
| Drawn size before TSR, Mac / PC | 45 / 50% | 52 / 58% | 55 / 67% | 62 / 75% |

All numbers are guesses until measured. A console variable that is set in `DefaultEngine.ini` cannot be changed by a quality level: never list one in both.
`r.Substrate.ProjectGBufferFormat=1` (Adaptive) looks best and costs most. If the M5 misses 60 frames a second, try 0 first: only skin and paint lose a little.

## Check when compiling
1. `SetupIrisSupport(Target)` in `Build.cs`; whether Iris starts with the plugin.
2. `GRHISupportsRayTracing`, `GRHIAdapterName` in `RHIGlobals.h`.
3. `UStaticMesh::GetNaniteSettings()` without const, `ENaniteShapePreservation::PreserveArea`, `FStaticMeshCompilingManager::FinishAllCompilation`.
4. `FLevelEditorPlayNetworkEmulationSettings`: `bIsNetworkEmulationEnabled`, `EmulationTarget`, `NetworkEmulationTarget::Client`.
5. Console names: `r.MegaLights.Allowed` (some pages say `Allow`; the code tries both), `r.Substrate.ProjectGBufferFormat`, `r.Substrate.ProjectClosuresPerPixel`, `r.Lumen.TranslucencyReflections.FrontLayer.EnableForProject`, `SF_METAL_SM6`.
6. Python: pin names of the Substrate nodes (a wrong one stops with the list of right ones); that `additional_outputs` of a Custom node appear at once; that Custom inputs fed by `TruncateLWC` are plain floats; `LocalPosition` in Nanite materials.
7. HLSL structs with functions inside Custom nodes on Metal.
8. `[SystemSettings] wp.Runtime.EnableServerStreaming` on a listen server.
9. `TextureRenderTargetFactoryNew` and the sampler type of `RT_Shelter` (linear colour): if every master fails to compile, look there first.
10. Interchange (animals only): property names of the pipeline; warnings in the log name the wrong ones.

## Test plan
1. `Scripts/build.sh`: no errors, `failed: none`. Run `assets` again: under two minutes, nothing imported.
2. Open `SM_revolver`: barrel along +X, writing on signs not mirrored, sockets `muzzle eject hand_l`. `DA_ford_*`: doors turn on their hinges, wheels about Y.
3. Put `Wetness 1`, `Puddles 0.4`, `Rain 1` in the collection: streets shine, puddles ripple, a component with primitive data 0 = 1 stays dry. In the game with `BC.Goto` in the rain: the porch floor is dry, the step in front of it wet.
4. `BC.Graphics 0` to `4`: the picture changes, `stat gpu` is written down for each on the M5.
5. `Scripts/play.sh 2`, then `6`: the clocks agree to a second; `BC.Time 22` on the host moves all of them; `LATE=60`: the last one sees the right time, money and names at once.
6. Two players ask for the same character: the second gets another. A seventh is told the game is full.
7. Change a key, restart: it is kept, and the action that had it got the old key.
8. Pull the plug on one player for 10 s: the others play on; see `docs/unreal/online.md`.
