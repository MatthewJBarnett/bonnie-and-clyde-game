# Performance: targets, budgets, what is done, measuring
30 December 2026. **Measured so far: only the table in section 8.** Everything else is one of three kinds of numbers:
- **Counted**: from the real building plan, plants, textures and code; the loaded map was counted by running the real `world_buildings.py` against a stand-in for the editor.
- **Documented**: from Epic's pages (they describe 5.9), listed at the end.
- **Estimate**: arithmetic and experience. Milliseconds and megabytes are estimates unless marked.

## 1. Targets
| Machine | Level | Aim |
|---|---|---|
| **M5 Max MacBook Pro (both leads)** | **Ultra** | **60 frames a second with TSR. This is the machine to tune for** |
| The same | Cinematic | 30 frames a second, everything on |
| RTX 4070, 1440p | High | 60 |
| Base M5 | Medium, tuned for it | 60, second in priority |

`UBCGameUserSettings::DetectPreset` reads the words of the chip's name from the graphics driver and from the processor: `Max` or `Ultra` gives Ultra, `Pro` High, a plain chip Medium, M1 and M2 Medium. `BC.Graphics` without a number chooses again. The log says `Graphics:` with chip, memory, level and features.

| | Base M5, Medium | M5 Max, Ultra | M5 Max, Cinematic |
|---|---|---|---|
| Global light | Lumen in software, reflections kept for wet streets | Lumen with hardware rays | the same, material evaluated where the ray lands |
| Lamps | 6 nearest cast shadows | MegaLights, all cast shadows | MegaLights, 8 samples |
| Hair | cards | strands | strands |
| Share of the window drawn | 52% | 62% | 75% |
| TSR history | 100% | 100%: these screens have over 220 dots an inch | 200% |
| Nanite, pixels an edge | 1.6 | 1 | 1 |
| Grass, moving trees | 70 m, 70 m | 140 m, 200 m | 150 m, 250 m |

**Pools by memory** (`ApplyMacPools`; no longer in the device profile, where they held back every Mac):
| Memory | Textures | Nanite | Shadow pages |
|---|---|---|---|
| up to 18 GB | 1.8 GB | 384 MB | 2,048 |
| up to 36 GB | 4 GB | 768 MB | 6,144 |
| more | 8 GB: all pictures of the game are 8.1 GB at full size | 1.5 GB | 8,192; Cinematic 12,288 |

Medium keeps textures to 2.5 GB and 2,048 pages.

**There is no dynamic resolution on a Mac** (documented: consoles and Windows). The share above has to hold in the worst street. If the flight shows room, raise `MacScale` first: it helps every surface at once.

## 2. Budgets
**Graphics card, ms, night street in the rain** (estimate)
| | M5 Max, Ultra | RTX 4070, High | Base M5, Medium |
|---|---|---|---|
| Nanite and base pass | 2.5 | 2.0 | 3.5 |
| Shadows of sun and moon | 3.0 | 2.5 | 3.0 |
| Lumen | 4.0 | 4.0 | 3.0 |
| Lamps | 2.5 | 2.5 | 1.5 |
| Sky, clouds, fog, front | 1.5 | 2.0 | 1.5 |
| Glass, hair, particles, rain | 1.0 | 1.0 | 1.0 |
| TSR and picture | 1.5 | 1.5 | 2.5 |
| **Sum** | **16** | **15.5** | **16** |

**Game thread, ms** (estimate)
| | Guest | Host, one place | Host, six places |
|---|---|---|---|
| Characters: movement and brains (110) | 1.0 | 1.5 | 4.0 |
| Animation, game thread share | 0.5 | 0.6 | 1.2 |
| Crowd | 0.5 | 0.7 | 0.7 |
| Traffic and vehicles | 0.6 | 1.0 | 1.8 |
| Perception, combat, law, life, staff | 0.2 | 0.8 | 1.5 |
| Plants, weather, lamps, near bodies | 0.6 | 0.7 | 1.0 |
| Streaming while driving | 2.0 | 2.0 | 2.5 |
| Network | 0.3 | 0.3 | 1.5 |
| Interface, sound, missions, rest | 1.2 | 1.4 | 1.6 |
| **Sum** | **7** | **9** | **16** |

**What is loaded round the Dallas bank** (counted)
| | Before | Now | Limit |
|---|---|---|---|
| Physics bodies of buildings, always there | 411,000 | 105,000 | 120,000 |
| more while players are near | | 15,000 on average, 26,000 at worst | 30,000 for each place |
| Building actors | 5,900 | 3,850 | 4,500 |
| Components | 43,300 | 30,500 | 35,000 |
| Instances | 690,000 | 563,000 | 700,000 |
| Lamps loaded | 8,300 | 4,200 | |
| Lamps within reach of the camera at the bank | 401 | 165 | 200 |
| Whole map at once (upper limit for six places): bodies always there | 626,000 | 177,000 | |

Ray tracing: 100,000 instances after culling is Epic's figure for consoles at 30 frames a second (documented). An M5 Max may stand more; `stat RayTracing` tells.

**Memory** (estimate): the game needs about 6.5 GB on a base M5 and 15 GB on an M5 Max with 48 GB or more, mostly the pools above. A base M5 with 16 GB should not host six players who are far apart.

## 3. Done
| What | Where |
|---|---|
| **Bodies.** A house nobody can enter has one unseen box, 35 cm behind its walls. Its real walls, and every window pane of every house, are solid only within 80 m of a player, or for 20 s when a player aims at them (350 m, the first three groups of houses along the barrel). Every pane still breaks. A shot at the box from far away wakes the walls and panes round it, so the next one breaks glass | `bodies()` in `world_buildings_pieces.py`, `UBCBuildingSubsystem::StepNear`, `WakeAt`; `bc.Building.NearBodies`, `bc.Building.NearBudgetMs` |
| Frames of kit windows are not solid: the pane is | `bodies()` |
| **Interiors** have a World Partition grid of their own, 200 m: furniture, partitions, floors, lamps, inner doors. Outer walls, roofs and street doors stay at 600 m | `ABCBuildingPart::MakeInteriorGrid`, `Builder.spawn` |
| Lamps: 25 m in cellars and rooms without a window, 40 m upstairs, 70 m on the ground floor | `ABCBuildingPart::AddLamp` |
| **Mistake removed**: without MegaLights every lamp cast shadows, because the wrong variable was asked | `BudgetShadows` |
| Lamps and lit windows are looked at a tenth at a time, so that dusk does not switch thousands in one frame | `Look` |
| **Sun**: a moving light has its own resolution variable, which nobody had set. Now 0, -0.5 and -1 for Medium, High and Ultra instead of -1.5 | `DefaultScalability.ini` |
| Panes are drawn up to 180 m, doors 300 m outdoors and 90 m indoors | `GLASS_CULL`, `AddLeaf` |
| Small things on shelves are neither in ray tracing nor in the distance fields | `AddPieces` |
| Grass and tree movement for each level | `DefaultScalability.ini` |
| **Crowd**: people beyond 350 m of every player are worked out every sixteenth frame | `UBCCrowdSubsystem::MoveEntities` |
| Colours as numbers of the instance: ready, waits for a switch in the master materials. **Smaller than the first review said**: 5,500 components of the whole map, not half. That count had mixed in colours a mesh does not use | `TINT_SLOT`, `Batch` |

**The rest is in `INTEGRATION.md` under "Performance"**, with the exact change for each module.

After pulling this, the buildings must be made again (`world_buildings.populate`, or the whole of `bc/world.py`). Old parts in the map keep all their bodies.

### Check when compiling
- `RecreatePhysicsState` on an instanced component whose collision was off when it was saved. If near walls are not solid, look here first: `show Collision`, and `BC.Perf.Count` before and after walking up to a street.
- `MakeInteriorGrid` finds `RuntimePartitions`, `MainLayer`, `Class` and `CellSize` by name. If not, the log of the building step says so and names the way by hand.
- A floor of a house is solid from 200 m. Residents get bodies up to 175 m away.

## 4. Signs: hundreds of them, cheap
For whoever adds names, logos and art to the map. Names that stay as they are: `SHOP_NAMES`, `ELLUM_NAMES`, `sign()`, `kit_sign()`, `trade_marks()`, `write()`, `Out.box`, `Out.kit`, the row keys `m mat x y z yaw s c layer g tint swap shadow`. New keys are optional: `b` (`near`, `hull`) and `data`.
- **Do not use `write()` for long texts.** Each stroke of a letter is a box: about 6 a letter, 100 for a name. Good for a few large carved or neon names, not for hundreds.
- **Do not make a texture and a material for each sign.** That is one component and one draw for each.
- **One page of 4096 x 4096 for 40 to 60 signs**, colour and roughness, as `/Game/Generated/World/Buildings/Materials/MI_Signs_<page>`. Four pages hold 200 signs in about 90 MB.
- Each sign is one box row: `o.box('atlas:<page>', ..., c=None)` and then `o.rows[-1]['data'] = (u0, v0, u1, v1)`, its place on the page from 0 to 1. The builder gathers them by page: 128 m of street become one component for each page. The material reads five numbers of the instance: 0 is a colour (0 = none), 1 to 4 are the place.
- Painted advertisements on brick: the same, 5 mm in front of the wall, with a mask for the worn edges.
- Neon: `g='neon'` so that it goes on at night. A group makes a component for each house, so keep it to real neon.
- No collision on signs, and `shadow=False` for flat ones.
- Signs that repeat (soft drinks, tobacco, petrol) belong on the same pages. The same sign a hundred times costs nothing.

## 5. Features
| Feature | Verdict |
|---|---|
| Strand hair | Ultra on a Mac, High on Windows; only the ten playable bodies carry it, at most six in play. 30,000 to 50,000 strands a head with automatic level of detail; 1.5 to 2.5 ms in a close conversation. No strands exist yet |
| Dust storm | the wall covers half the screen: 1 ms on a 4070, about 1.5 on an M5 Max |
| Rain | one mesh of 14,000 drops at Ultra: 0.3 ms |
| Volumetric fog | grid of 8 pixels at Ultra: about 1.5 ms. First thing to lower to 12 if dusk is too slow |
| Niagara | none of our own. Smoke, fire and shots are instanced meshes moved on the game thread, 0.2 to 0.4 ms in a fight |
| Substrate | `r.Substrate.ProjectGBufferFormat=1` is right for the M5 Max. For a base M5 try 0 |

If Ultra has room to spare, in this order: share drawn 62 to 67%, `r.Lumen.Reflections.DownsampleFactor` stays 1, shadow bias of the sun -1 to -1.5, grass to 180 m. If it is too slow: section 8. Never the light.

## 6. Network on the host
About 40 KB/s for each guest in a chase, 200 KB/s for five. The processor is the limit: 110 people, 20 to 35 cars, five views; budget 1.5 ms. Replicated doors loaded in Dallas fell from 4,570 to 2,640.

**Do six players cost six times as much?** Checked in the code, not measured.

| Host work | With six places |
|---|---|
| People with a body | one total: 110 before optional ones are refused, 66 from the crowd, 38 staff, 26 officers. The crowd part is now shared equally; before, the fifth and sixth player got what was left |
| Traffic | one total of 130, shared equally between separate places; no search for lanes when it is full |
| Near bodies of houses, sight traces, planning, cover, routes | one budget per frame for all |
| Bones for hits | grows: 60 m round each player, 150 m only round one who aims. Poses are recorded only with guests |
| Paths | grows with the people, 35 m each instead of 65, none in cars; built on worker threads |
| Parking places | one list for all, twice a second |
| Law, life, robberies | loops over pawns at 1 to 5 times a second, so with the people, not the players |
| Plants to bump into | **grows, without a budget**: open for the terrain author |
| Loaded world, memory | **grows**: six surroundings on the host. The reason for 24 GB or more |
| Copy of the world for guests | read 1 ms at a time, written to disk on another thread, 5 KB/s for five guests: `network-review.md`, fourth round |
| Cars with players | sent to all guests at any distance: at most six, about 30 updates a second each |

**Counted again for branch `next`, 31 December 2026 (estimates, nothing measured).** Bytes: nothing new that is sent every second; 33,000 B/s for each guest and 165 KB/s up stay. Processor of the host with six players in Dallas: the new faces, steps and glances of townspeople are worked out only near the host's own camera (22 m, faces 12 m), the choice of steps for all 110 people costs about 0.1 ms, the calendar and the openings less than 0.05 ms once a second. A guest pays the same near their own camera. `Scripts/net_soak.py` prints bytes and the longest frame of each player.

## 7. Measuring, ten minutes
Needs `BC_World`, built with the new buildings. Use a `-game` window or a packaged build: the editor costs several ms and keeps its own graphics settings.
1. Start alone as host. Charger in, other programs closed, window as large as the screen.
2. `BC.Graphics` without a number. The log must say preset 3 on an M5 Max. Wait until the shaders have finished.
3. **`BC.Perf.Flight`**, about 5 minutes, hands off: Dallas at noon, at night, in a storm at sunset, a drive at 130 km/h, prairie in a dust storm, woods.
4. In Dallas at night, once: `stat unit`, `stat gpu`, a picture; then `stat RayTracing`.
5. Restart before playing: the flight lifts the frame limit.
6. When there is time: `BC.Graphics 4` and the flight again. Aim: under 33 ms.

`BC.Perf.Flight 10 8` is a short version, `BC.Perf.Stop` ends it early, `BC.Perf.Count` prints what is loaded.

**Send back** in `docs/CONTRIBUTOR2.md`: `Saved/Profiling/BCPerf/<time>.txt`, the two pictures, memory of the computer. Keep the files in `Saved/Profiling/CSV`.

**Host with guests**: `Scripts/play.sh 6`, players in different towns, on the host `BC.Perf.Count`, `stat unit`, `stat net`. Six games share one graphics chip, so only the host's `Game` time counts.

| Seen | Look at |
|---|---|
| `Game` highest | crowd, characters, navigation; `bc.Building.NearBudgetMs 0.5`; while driving, streaming limits in `INTEGRATION.md` |
| `Draw` highest | components: `BC.Perf.Count` |
| `GPU` highest at noon | the sun's shadows; at night MegaLights; everywhere `r.ScreenPercentage` |
| hitches in the drive | bodies: compare with `bc.Building.NearBodies 20` |

To test one suspicion in a minute: `r.Shadow.Virtual.Enable 0`, `r.Lumen.DiffuseIndirect.Allow 0`, `r.ScreenPercentage 40`, `bc.Building.ShadowedLamps 0`, `bc.GroundCover.Density 0`.

## 8. First real numbers, 30 December 2026, 20:00 UTC, and where the time goes
**Measured** on the M5 Max (`BC.Look`, the car and line-up tests; means, unpackaged `-game`):
| | Window | Frame | GPU |
|---|---|---|---|
| Grapevine, noon | 2560x1440 | 23.8 | 18.5 |
| Grapevine, sunset | 2560x1440 | 28.3 | 16.8 |
| Inside the bank | 2560x1440 | 16.0 | 15.0 |
| Empty test yard | 1600x900 | not reported | 15.5 |
| Ten characters, 560,000 to 710,000 triangles each | | +8 | +5.8 (+2.0 with lighter ones) |
| Ten cars | | | about +2 |

**Read them with care**
- `BC.Look` stops the clock (`BC.TimeScale 0`). The sun stands still and its shadows are kept from frame to frame. In the game they are drawn again all the time: **the real noon is dearer**. The new test "the clock runs" shows by how much.
- The yard has 40% of the pixels of the street and costs nearly as much. Either most of the cost does not depend on pixels, or a chip that waits for the processor lowers its clock and stretches the GPU time (experience, not verified for this machine). Where frame time is far above GPU time, do not trust the GPU number. The two pixel tests tell which.
- `BC.Look` gives means. A few slow frames (shaders, textures) lift them; the new script gives medians.
- At 62% the engine draws about 1587x893 and TSR makes 2560x1440 of it. The first line of the script shows the true share: if it says 0 or 100, that is the explanation.

**Where 18.5 ms probably go (estimate, noon)**
| Pass | ms | Depends on pixels |
|---|---|---|
| Lumen light | 3.5 | yes |
| Lumen reflections, glass layer | 2.0 | yes |
| Lumen's stored light, structures for the rays | 1.5 | **no** |
| Sun: drawing and looking up shadows (clock stopped) | 2.0 | half |
| Nanite, grass, trees, surfaces in Substrate with several layers | 3.5 | mostly |
| Volumetric fog, 8 pixels and 128 deep | 1.5 | yes |
| Sky, clouds, sky light captured anew | 1.5 | **mostly no** |
| TSR to 2560x1440 | 1.5 | window, not share |
| Bloom, blur, exposure, the rest | 1.5 | window |

**Changed now**: Ultra only, small loss, together perhaps 1.5 to 2.5 ms (estimate)
| Setting | Saves | Costs in looks |
|---|---|---|
| Volumetric fog 12 and 96 instead of 8 and 128 | 0.8 to 1.2 | light shafts and the glow round lamps a little softer |
| Lumen's stored light: 48 and 96 instead of 32 and 64 | 0.3 to 0.5 | bounced light follows an opened door a fraction later |
| Rays meet nothing beyond 200 m or under 2 degrees | 0.2 here; more in Dallas, 563,000 instances within 800 m, where Epic advises under 100,000 for the rays | small far things missing in shop windows when they are not on the screen themselves |

**Prepared, not switched on**: the script measures each. In the order in which I would take them:
| | Saves (estimate) | Costs in looks |
|---|---|---|
| 1 Sky light captured in thirds (`...SkyCloudCubeFacePerFrame=2`; owner BCEnvironment) | 0.3 to 0.8 | none I expect; the light of the sky lags three frames |
| 6 People one level simpler in the rays (`r.RayTracing.Geometry.SkeletalMeshes.LODBias=1`) | up to 2 with ten people | possible dark specks on faces under lamps at night, no expressions in mirrors: compare `face` and `street_night` |
| 2 Fewer Lumen rays (`TracingOctahedronResolution=6`), or `GatherQuality` 1.5 to 1.0 in `DefaultBCEnvironment.ini`; one, not both | 1.0 | slightly more unrest in dark rooms |
| 7 Simpler TSR history | 0.3 | slightly softer thin lines in motion |
| 5 Half the rays of soft sun shadows | 0.3 to 0.5 | grain in wide penumbras |
| 4 Sun shadows a step coarser | 0.5 to 1.5 with the clock running | edges of near shadows softer: seen on eaves and leaves |
| 3 Reflections at half width | 0.8 to 1.2 | **seen**: wet streets, car paint and windows lose sharpness |
| 8 55% drawn instead of 62% | 1.5 to 2.5 | **seen**: everything a little softer. Last |

Not switchable while it runs: Substrate as Blendable (`r.Substrate.ProjectGBufferFormat=0`), 1 to 2 ms perhaps, costs skin and coats of paint their layers. Only if all else fails.

**Processor, 5 to 11 ms behind at noon and sunset, 1 in the bank**: something outdoors, or something in the test. Suspects, most likely first (none measured):
1. An unpackaged build with checks and events: typically a good part of the frame. Compare once with a packaged Development build before optimising anything.
2. Slow frames inside of the mean: shaders of a first visit. See "slowest frame".
3. Render thread: trees, grass and people that are not Nanite are drawn one by one for the picture, the shadows and the rays; long shadows at sunset reach more of them. See `Exclusive/RenderThread` and the test "off: grass".
4. The structure for the rays, gathered each frame. See "Lumen without hardware rays".
5. Game thread: `dumpticks` in the output names everything that ticks. `ABCEnvironmentRig` sets sun, sky light and fog each frame.
6. The window: hidden or in the background, or waiting for the screen. Leave it in front. Frame times that sit at 16.7, 25.0 or 33.3 mean waiting for the screen, whatever `r.VSync` says.

**Measuring, one line, 12 minutes:** `Scripts/perf_passes.sh`. It takes noon, sunset and bank, medians of frame and GPU for 32 changes, every pass and thread from the CSV profiler, `ProfileGPU` and what ticks, and writes **`Saved/Profiling/BCPerf/send_back.txt`: send that file.** Then
`MAP=/Game/Generated/Sandbox/L_Sandbox WIDE=1600 HIGH=900 Scripts/perf_passes.sh here` for the empty yard (4 minutes), and only if the processor stays behind `TRACE=1 Scripts/perf_passes.sh noon quick` for Unreal Insights. Inside of a running game: `BC.Perf.Passes noon`.
Differences of single passes do not add up: passes overlap, and without shadows the light changes too. Under 0.3 ms is noise.

## 9. The processor, 30 December 2026, 20:30 UTC: people, traffic, stutter while driving
**Measured** (frame / GPU, 2560x1440): noon 26.6 / 18.0, sunset 39.1 / 17.8, night 24.9 / 17.0, bank 23.2 / 20.2, beside a car 33.8 / 21.0. Ten full characters alone: 8 ms of the frame. `DriveTogether`, two games on one computer: single frames of 400 ms, uneven steps 76 and 270 cm.

**Certain from the code, changed** (not compiled)
| What | Why | Change |
|---|---|---|
| Cars jump when frames are long | The engine limits physics to 0.033 s a frame: with 39 ms cars drive in slow motion, and in a frame of 400 ms a car at 18 km/h falls 1.8 m behind what the test expects of its speed | `MaxPhysicsDeltaTime=0.1`, 12 substeps. Cures the jump, not the long frame |
| A driver of a dozen skinned meshes in every traffic car, up to 320 m away | made even where nobody can see through the glass | only within 80 m |
| Pooled cars threw all their parts and clothes away for each new car | | a car of the same model is only painted anew |
| Up to 5 cars, any number of new kinds of clothes, 3 people per player in one frame | each is 10 to 50 components | cars stop after 2 ms, one new kind of clothes, one person per player at a time, 12 times a second; real parked cars one instead of two |
| Bodies and clips loaded on the spot while they were still loading in the background | the frame waits for the disk | nobody is made before the clothes are in memory, at most 12 s; the thinking trees are loaded with them, missing ones are looked for once |

**Suspected, by expected gain**
| | Where | Expected | How to know |
|---|---|---|---|
| 1 | **Full characters: 0.8 ms each (8 ms for ten).** The townspeople wear the bodies of the ten players, a dozen meshes each. 14 passers-by, staff, residents up to 140 m, drivers: 20 to 30 people are 16 to 24 ms, about what is missing at sunset | up to 15 ms | test "off: people"; again after the import of the 87 townspeople |
| 2 | **One mesh per townsperson** instead of 8 to 15: merge the pieces of a dress when importing (`bc/characters.py`, not the ten), levels at 50, 20 and 7 percent. **Written, not run in Unreal**, see `people.md`, "One mesh in the game" | half of 1 | `Exclusive/GameThread/Animation`, draw calls |
| 3 | Shaders and pipelines compiled when something is first seen: new art, unpackaged, two games compiling at once | the 400 ms | second run of the same test in the same build must be better |
| 4 | Collecting garbage, once a minute in one go; 100,000 objects and more in an unpackaged game are 100 ms and up | one long frame a minute | `gc.TimeBetweenPurgingPendingKillObjects 600`: gone? Do not switch on `gc.AllowIncrementalReachability` unmeasured: the engine calls it experimental |
| 5 | Trees, grass and people that are not Nanite, drawn again for shadows at low sun | 3 to 6 at sunset | "off: shadows", "off: grass", `Exclusive/RenderThread` |
| 6 | The structure for the rays, gathered each frame | 2 to 4 | "Lumen without hardware rays" |
| 7 | First play of a sound without prepared data (unpackaged), engine sound as MetaSound | single frames of 50 to 200 ms | the same drive with `-nosound` |
| 8 | Life: residents have full bodies up to 140 m | 2 to 5 | `EmbodyRadius=9000` in the settings; they would then be missing further off, so only if 1 and 2 are not enough |

**Probably not to blame** (read, estimated, not measured): minds, law, legend, ripples, weather, signs and interface run on timers and should stay under two tenths of a millisecond each. No JSON is parsed while driving. A few small things are still loaded when first seen: a poster, a sack, the pieces of a road block. Network: six cars and 25 people are 33 KB/s; the ping of 203 ms is 100 ms of line plus two games at 20 to 25 frames a second.

**For the owners of BCWorldGen** (nothing changed there): `ABCFoliageManager::UpdatePlants` may use four budgets a frame after loading, and one `BuildOne` cannot be stopped in the middle: limit the plants of one step. `UBCBuildingSubsystem::StepNear` may take 1.5 ms twenty times a second: 0.7 is enough on foot (`bc.Building.NearBudgetMs`).

**To find the 400 ms**: put `stat dumphitches` first in the commands of the test: `-ExecCmds="stat dumphitches, Automation RunTests BC.Sandbox.DriveTogether"`. Every frame over 60 ms is written to the log with what it was doing. Run it twice; send the second.

## 10. Dallas at 30 pictures a second, 30 December 2026, 22:00 UTC
**Counted** with the real builder, at the bank, everything within 800 m: 655,000 instances (567,000 near enough to be drawn), 10,100 components, 3,900 actors, 143,000 bodies always there. By distance:

| Within | Instances | |
|---|---|---|
| 100 m | 61,000 | |
| 120 m | 74,000 | rays of Ultra and High now end here |
| 150 m | 182,000 | |
| 200 m | 256,000 | rays of Ultra ended here; Epic warns above 100,000 |
| 400 m | 555,000 | |
| 600 m | 641,000 | **this is what the map loads** (`LOADING_RANGE` in `bc/world.py`); the numbers here were counted at 800 m, 2 percent more |

**Estimated, not measured**, M5 Max, 2560x1440, Ultra:
| | Grapevine, measured | Dallas before | Dallas with the limits |
|---|---|---|---|
| Graphics chip | 17 to 20 ms | 26 to 32 | 22 to 27 |
| Whole frame | 23 to 39 | 33 to 45 | 27 to 34 |
| Memory of the game | | 15 to 16 GB with 48 GB and more, about 11 with 36 | the same |

**Limits set**
| | Before | Now |
|---|---|---|
| What the rays meet: Ultra | 200 m | 120 m, 2 degrees |
| High: nothing had been set, so the engine's own | 300 m, 1 degree | 120 m, 3 degrees |
| People drawn / living on a kilometre of pavement in Dallas | 280 m / 150 | 220 m / 120 |
| Full characters for one player alone | up to 110 | 64, and 14 more for each friend, 110 at most |
| Moving cars round a player / parked cars drawn | 30 / 160 m | 24 / 130 m |

**The level chooses itself**: Ultra on an M5 Max at the first start, High on a Pro, Medium on a base chip. **`BCFrameKeeper` then watches it**, because the engine has no dynamic resolution on a Mac. When half the frames of six seconds take longer than 31 ms it goes down one step; with room for 40 s it comes back one. There are two ladders, one when the chip is slow (4 steps: rays, bounced light and fog a little coarser; reflections at half width; 50 percent drawn; 45 percent, the last two only with "Adjust sharpness automatically" on) and one when the processor is (3 steps: fewer cars and passers-by, shorter rays). The level in the menu does not change. The log says `Graphics: frame 34.1 ms, GPU 31.0: picture step 1 of 4, processor step 0 of 3`. `bc.FrameKeeper 0` turns it off; `BC.Perf.Passes` and `BC.Perf.Flight` do that themselves, to measure the real cost. It cannot promise 30: when both ladders are at the end and it is still slow, `soak.txt` shows it.

## 11. Endurance: `Scripts/soak.sh`
`Scripts/soak.sh 30` plays Grapevine by itself for half an hour. `MAP=/Game/Generated/World/BC_World Scripts/soak.sh 60` does the whole map, `APP=/path/BonnieClyde.app Scripts/soak.sh 30` the packaged app. In a running game: `BC.Perf.Soak 30`, `BC.Perf.Soak stop`. Window in front, hands off. **Send `Saved/Profiling/BCPerf/soak_send_back.txt`.**

Each place takes two to three minutes: arrive, walk, run, go into the house, shoot, take a car (another model each time), drive 75 s along the roads, get out; every third place sleep until morning. Hour and weather change. Heat is cleared after each place; wounds are healed; being shot down and jailed are counted.

In the text: frame times, share slower than 30 a second, memory, long frames, what worked and what did not, each kind of error once with its number, a line for each place. **Leaks**: every third stop is the first place again at the same hour, after collecting garbage; only these lines are compared (`growth an hour`). Below 0.3 GB and 2,000 objects an hour is noise.

Causes of frames over 100 ms: *garbage collection* is measured; *waiting for a file* names the first file; *graphics chip* is measured; *map piece added* and *many new actors* happened in that frame, which is a strong hint and no proof; *unknown* is usually a shader seen for the first time: compare with a second run. The file is written after each place, so a crash leaves all but the last one, and the script adds the end of the log.

## 12. The processor in a quiet town, 30 December 2026, 23:00 UTC
Measured on round eleven code with 87 townspeople, 2560x1440: noon 37.0 ms (chip 17.5), sunset 35.0 (18.7), bank 25.0 (21.8), crowd 29.7 (19.3). What the processor does in that time has still not been measured part by part, so what follows is read from the code, and the milliseconds are estimates for 40 people and 15 cars. Round thirteen brings the changes of section 9; these come on top.

| Every frame before | Now | Saves, estimate |
|---|---|---|
| Character movement of everybody, with a look for the floor even for those who stand | who stands: 10 times a second, floor only with a step. On the move: as before | 1.5 to 3 ms |
| Bones of everybody within 60 m, seen or not, although only guests need that | playing alone: only who is on the screen, and the crew | 1 to 2 |
| Weapons and wounds of people with empty hands | 10 times a second until something happens | 0.5 to 1 |
| Thinking component, thinking tree, controller, clips | calm people who do not walk with the crowd 10 times a second; beyond 45 m 30, beyond 90 m 10 | 0.5 to 1 |
| Finding the combat component again for each question about somebody's condition | found once | 0.2 to 0.5 |
| Real parked cars, forty parts each | 10 times a second after 4 s of rest; a door or a hit brings the full rate back at once | 1 to 2 |
| Drawn traffic: seven parts placed anew | not while the car stands; beyond 120 m every second frame | 0.3 to 0.6 |
| Bodies and bones looking for things they touch | only the capsule does | 0.2 to 0.5 |
| Up to 4,000 people of the other towns, in the small game of Grapevine too | only Grapevine and the countryside | 0.3 to 0.6 |

**Together 5 to 11 ms (estimate).** 16 ms is possible but not proved. Not touched: the animation budget allocator (it wants a component class of its own for every body; update rates by size are on already), the interface, weather, minds and law (on timers or small).

**What could still be large**, to be seen in `perf_passes.sh`: the thread that prepares the picture (bodies that are not Nanite, their shadows), and the sun. It turns in every frame, 0.25 degrees a second, so all its shadows are drawn anew in every frame. The line "the clock runs, the sun moves" tells what that costs.

**Rays, memory.** The pool was the engine's 400 MB. Now 600 MB up to 18 GB of memory, 1,200 up to 36, 2,048 above; it is a limit, not a reservation. `import bc.ray_memory as r; r.run(dry=True)` lists the 40 largest shapes, `r.run()` takes things under 45 cm out for good (not weapons, hats, people, vehicles). After that "always resident" should fall below 228 MB; by how much is not known.

**Warnings on the screen** are off in the game (`DisableAllScreenMessages`); `-BCWarnings` shows them. What the engine offers as a list goes into the log 20 s after a map has opened (`Engine: ...`). Whether the two about ray tracing are in that list has to be seen.

## 13. Prepared for 60 pictures a second, 31 December 2026 (branch `next`; not compiled, not measured)
60 a second are 16.7 ms for every thread and for the chip. Last measured in Grapevine: frame 37 ms at noon, chip 17.5. So first find out which thread takes the time: `BC.Perf.Passes` now writes game, render and RHI thread beside frame and chip, for the place and for every test, and lists what is drawn without Nanite (sections, instances, triangles, shadows).

**`Scripts/perf_passes.sh noon sunset next`** measures only the new switches, about three minutes a place. With 5.8 the two marked (5.9) say "no r.Shadow...".

| | Switch | What it does | Seen by the player | Expected |
|---|---|---|---|---|
| 1 | `bc.Sun.Step 0.1`, with `r.Shadow.Virtual.ResolutionLodBiasDirectional` equal to `...DirectionalMoving` | the sun turns two or three times a second, in smaller steps when it is low; in between its shadows are kept | edges of long shadows move in steps of a few centimetres. One frame in 25 costs the old price: look for uneven frames | 2 to 5 ms chip, 1 to 4 render thread |
| 2, 3 | `bc.GroundCover.ShadowDistance 30`, `bc.GroundCover.ShadowHeight 60` | grass casts shadows only near or only when tall | fields a little flatter further off | 0.5 to 2 render thread |
| 4 | `bc.GroundCover.Distance 80` | less grass far away | bare ground beyond 80 m | 0.5 to 1.5 |
| 5, 6 | `r.Shadow.Virtual.NonNanite.IncludeInCoarsePages 0`, `r.Shadow.RadiusThreshold 0.03` | small and far shadows left out | hardly | 0.5 to 2 render thread |
| 7, 8 | `r.SkeletalMeshLODBias 1`, `bc.AI.FullRadius 0.5` | simpler people; passers-by stay instances of the crowd until 8.5 m | faces at 5 m; turning into a full person closer by | 1 to 4 |
| 9 to 12 | `r.RayTracing...` | which part of the ray scene costs what | 9 and 10 are only for knowing | |
| 13 | `r.Nanite.MaxPixelsPerEdge 1.4` | | hardly at 62 percent drawn | 0.5 chip |
| 14, 15 | `r.Shadow.Virtual.ProjectionResolutionScale 0.7`, `r.Shadow.Virtual.AsyncProjection 1` | new in 5.9 | 14: softer edges | 0.5 to 1 chip |

The numbers in the last column are estimates. What saves more than half a millisecond without being seen goes into `DefaultScalability.ini`; 1 needs both variables there.

**Switched on already**, because nobody can see them:
- **Garbage** (`BCQuietGarbage`): not every 61 s wherever you are, but when the player stands for 2.5 s or the game is paused, at least 75 s apart; after 5 busy minutes at any moment. `bc.Gc.Quiet 0` turns it off. Incremental search (`gc.AllowIncrementalReachability`) stays off: the engine still calls it experimental.
- **Loading** in smaller portions: 4 components or actors instead of 10 between two looks at the clock; no forced garbage round each time a piece of the map is left behind. Only the whole map streams, Grapevine by itself does not: there the 400 ms come from something else, `soak.txt` names it.
- **Map of the roofs**: in dry weather made anew after 55 m of driving instead of 35. `bc.Shelter.Dry 0` as before.

**Shaders, for the first drive.** The engine prepares the shaders of each thing before it draws it (`r.PSOPrecaching`, on); its page does not say whether that works on a Mac. `Scripts/pso_cache.sh record 30`, then `bundle`, then `AGAIN=1 Scripts/package_mac.sh` packs a list of all shaders met by the automatic player into the app. Only the app profits: a game started from the editor's program also compiles shaders from their text, and its first drive always stutters. **Measure stutter only in the app or in the second run.** If the list is not picked up, the log of the cook does not name the `.spc` file: then check its name against the shader format (`FORMAT=`).

**Looked at and left**
- Crowd by instances: exists since the first version (`UInstancedSkinnedMeshComponent`). 5.9 moves its levels of detail to the render thread and lets the clips of such people blend; both without work from us.
- Merging small props: things of one mesh and one material are one component for each 64 or 128 m already. Only meshes that the new list shows with many sections are worth merging.
- 5.9 also makes the page work of virtual shadows cheaper and Lumen's rays need less of the processor. Medium and Low get faster, softer sun shadows by themselves.

## 14. What everything new on `next` costs in Grapevine, 31 December 2026 (estimates, nothing compiled or measured)
M5 Max, Ultra, 2560x1440. Milliseconds a frame at the place where it is felt most. Counted from the files: houses, doors, meetings, size of the recordings. The rest is read from the code. The three times run beside each other, so the largest one counts and not the sum of a row.

| New | Game thread | Render thread | Chip | Memory | Levels |
|---|---|---|---|---|---|
| 36 more lots (237 instead of 201): 59 of 306 buildings, 212 of 1,456 doors, 16 more pieces of ground | 0 to 0.1 | 0.1 to 0.4 | 0.2 to 0.8 in Dallas and West Dallas, about 0 on Main Street | 20 to 60 MB | all, they are part of the map |
| Contact shade | 0 | 0 | 0.1 to 0.25 | 0 | High and up |
| Age of walls | 0 | 0 | 0.05 | 0 | High and up |
| Pores | 0 | 0 | 0.05 in a portrait | 0 | High and up |
| Wear of rooms | 0 | 0 | 0.05 indoors | 0 | High and up |
| Places: soot, moss, drifts, air | below 0.05 | 0 | 0.05 | 0 | all |
| Dust over the ground, dust in beams | 0 | 0 | about 0, the fog is there anyway | 0 | all |
| Lamp over the dials | below 0.02 | below 0.05 | 0.05 to 0.1 beside a car at night | 0 | High and up |
| People who look, lean, blink, start | 0.2 to 0.6 at full distance, about half at 0.7 | 0 to 0.2 | 0 to 0.2 for faces | below 5 MB | nearer on low levels |
| 16 meetings, one at a time: two to six people, a car | 0.3 to 1.0 while one goes on | 0.2 to 0.6 | 0.2 to 0.5 | what the people wear is loaded already | all, they are the game |
| Voices | below 0.05 | 0 | 0 | 5 to 10 MB for the running mission, streamed; 340 MB of recordings before they are packed | all |
| Title shot | nothing while playing; behind the title less than a street in play | | | 0 | all |
| **Together, a bad moment in Dallas** | **0.7 to 1.8** | **0.5 to 1.7** | **1.0 to 2.3** | **50 to 100 MB** | |
| **Together, Main Street at noon** | **0.2 to 0.6** | **0 to 0.3** | **0.3 to 0.6** | the same | |

**Proposal, and set so in `DefaultScalability.ini`, `EffectsQuality`**, until it has been measured:

| | Low | Medium (MacBook with a base M5) | High, Ultra (Ultra: MacBook with an M5 Max) | Cinematic |
|---|---|---|---|---|
| `bc.Look.Contact`, `.WallAge`, `.RoomWear`, `.Pores`, `bc.DashLight` | off | off | on | on |
| `bc.AI.Life`, part of 22 m and of 12 m for faces | 0.4 | 0.5 | **0.7: 15 m and 8 m** | 1 |
| `bc.AI.FullRadius`, full bodies for passers-by | 0.6 | 0.7 | 1 | 1 |

Why so: on the M5 Max the processor was behind (37 ms a frame, 17.5 of the chip), so there only what costs the processor is shortened; the surfaces are what makes the picture look real and cost the chip half a millisecond together. The base M5 has a quarter of the graphics cores or so, there they would be two.
**One thing the switch does not save:** the materials ask how near the next surface is before they look at `Contact`. What that question costs cannot be seen by switching. If `new 1` saves next to nothing and the ground pass is still dear, the material has to be built without it for the low levels.

**Measuring all of it: `Scripts/measure_new.sh`**, one command, about 15 minutes, ends by itself after 19 at the latest. Six places (noon, sunset, bank, West Dallas, Dallas, a lit car at night), each new thing switched off once, houses hidden once; then the title. Send **`Saved/Profiling/BCPerf/new_send_back.txt`**. In a running game: `BC.Perf.Passes west dallas new`. The 36 lots cannot be hidden alone, because pieces of neighbours share a component: "all houses hidden" in Dallas and West Dallas is the upper limit, and about a fifth of the buildings are new. Voices and meetings are not switched: meetings show in `Scripts/soak.sh`.

## 15. Long evenings: four hours, six players (31 December 2026; read and reckoned, minds measured, nothing run in Unreal)
A minute of play is an hour of the game, so four hours are ten days. Everything that can pile up, and what ends it. **New** means that it had no end before.

| What | Limit by number | by age | by distance | Where |
|---|---|---|---|---|
| **Burnt cars. New** | 10 | 8 min | 150 m, and nobody looks that way within 400 m | `UBCVehicleSubsystem::TidyUp`, Project Settings BC Vehicles, Tidying |
| **Cars somebody has left behind. New**: until now every stolen car and every car of a dead driver stood there for ever, 40 parts each | 24, and the last 2 of each player. The crew's own always stay | 15 min | 250 m, as above. Never one with a sack in it or one of a mission | the same |
| **Sacks on the ground. New** | 40, the poorest goes first (a saved game takes 60) | none | 200 m | `UBCInteractionSubsystem::TidyBags` |
| **Small things that did not fit into a pocket. New** | | 30 min | | `SpawnPickup` |
| Guns on the ground | **60, new** | 5 min, 10 for one left on purpose | | `BCWeaponPickup.cpp` |
| The dead | all people together 110 | 4 min, or 1 when all have gone | 25 m, 60 m | `UBCPeopleSubsystem` |
| What a mission leaves | | `CleanSeconds` | `CleanDistance` | `UpdateLeftovers` |
| Police: men, cars | 26, 14 | 2 min, 4 min after they are done | | `BCLawDirector` |
| Parts of cars, bullet holes, dents | 128 holes, 6 dents a car | 60 s for parts | | `BCVehicles` |
| Marks and blood, fires, gas, blasts, broken things | 260, 48, 12, 24, 400 | seconds to minutes | | `BCCombat` |
| Felled plants | 800 | | | `BCFoliageManager` |
| Facts people talk about | **400, new** (could reach 1,000 and more, 400 hours each) | 192 to 400 hours | | `UBCLifeSubsystem::Forget` |
| Stories in the papers, sent to all | 24 | 192 hours | | `Press` |
| The dead of the legend, sent to all | **60, new** | | | `FBCLegend` |
| Tales, notes of the police, deeds in the record | 24, 110, 80 | days | | `BCLegend`, `BCWord`, `BCRecordComponent` |
| Ripples kept | only deeds somebody still feels: at most one for each place, owner and town | | | `FBCRippleWeb` |
| Shares of old robberies | **24, new in memory**, was so in the save | | | `NewJob` |
| Film: rolls, negatives on disk | 24, 400 | | | `BCMinigames` |
| Sounds that go on, notes on the screen, hints waiting | 96, 8, 4 | | | `BCAudio`, `BCUI` |
| Pieces of the map that were left | | next round of garbage | | below |

**Memory of the host.** Pieces of the map that nobody is near any more leave memory only with the next round of garbage. That waited until the host's player stood still, 5 minutes at the longest. In 5 minutes at 100 km/h a car goes 8 km: more than once across the map, and a host does it for every guest. **New:** a round also comes when 2 GB have been added since the last one (0.8 GB with 18 GB of memory or less), 75 s apart at least. It costs one longer frame while driving; `soak.txt` names it. After that there is nothing left in the list above that grows without end, so over a long day the memory should stay within 1 GB of what it was after the first hour (estimate).

**Saving.** Modules are read about 1 ms at a time, but one module in one piece: life, the minds and the law are the largest. The slowest is now written to the log and into the report. Packing a guest's copy took some milliseconds in the middle of a frame, for two guests every ten seconds: **now on another thread.** The minute's file was there already.

**What happens when there are very many**
| | 100 | 300 | 1,000 | |
|---|---|---|---|---|
| Minds of strangers players have talked to (besides the 157 of the content) | 1.7 us a turn, save 11 KB | 2.8 us, 12 KB | 4.1 us, 12 KB; a whole day costs 2.6 ms | **measured** with the real C++ (`tools/minds-check`, on our Linux computer). Only 40 stay awake. With 3,000 one turn in a thousand takes 0.4 ms |
| Writing their text, once an hour | 0.9 ms | 1.2 | 1.7 | measured |
| Notes of the police, with 400 facts | 0.1 ms each time the papers look | 0.4 | 1.2 | measured with a stand-in of the same size. The game stops at 110 |
| Facts, with 110 notes | 0.03 ms | 0.1 | 0.4 | the same. Stops at 400 |
| Ripples | | | | cannot happen: at most one for each of 69 places, their owners and the towns |

**Proof:** `python3 Scripts/net_soak.py --players 6 --only join,long --long 240` (with 2 players and `--long 60` first). Robots walk about, the host steals and leaves a car every four minutes and is wanted in between. Twelve lines tell memory, objects, actors, cars, size of the save, its slowest part. It fails above 0.5 GB, 5,000 objects or 150 KB of save an hour, or with more than 60 cars.

### Across the whole map at 100 km/h
28 m a second. The map is 5 km wide and has 63 km of roads. Reckoned from `network.json` and `buildings.json` for every second of every road:

| What | Loaded within | Seconds before the car is there | New in one second: usual, 95 of 100, worst |
|---|---|---|---|
| Ground, roads in pieces of 160 m, bridges, houses outside | 600 m | 21 | houses: 0, 20, 42 (camp and cement works in West Dallas) |
| Rooms | 200 m | 7 | houses: 0, 15, 34 |
| Trees near by; plants that stop a car | 450 m; 130 m | 16; 4.7 | |
| Real parked cars | 90 m | 3.2 | one in a tenth of a second |

**Is the road there before the car?** Yes, by reckoning: in Dallas about 170 parts of houses a second must be registered, 8 to 17 ms of work; 2 ms of each frame are allowed, 60 to 120 a second, so there are at least three to seven times as much. If the disk stands still, the engine waits with the whole picture as soon as something is missing within 150 m (`wp.Runtime.BlockOnSlowStreaming`), and a car without ground under it is held, or put back on the road (`WatchGround`). On a host that waiting stops all six, also when it is for a guest.
**A guest far from the host** costs the host (estimate): 1.4 ms of the game thread, 0.3 GB in the country to 1 GB in Dallas, nothing of the graphics chip, 33 KB/s. The engine loads the surroundings of every player on the host (`wp.Runtime.EnableServerStreaming`) and lets them go again (`...StreamingOut`). Both are on; without them the host would hold the whole map.

## 16. What a face may cost: for whoever makes people (31 December 2026)
For 60 pictures a second on an M5 Max with thirty people in view, two of them in close talk: about 3.5 ms of the graphics chip and 3 ms of the game thread. Limits, reckoned from one measurement (ten players at 560,000 to 710,000 triangles: +5.8 ms of the chip, +2.0 with lighter ones) and from the files of today; nothing measured with the new faces. "Now": Clyde 390,000, Bonnie 437,000, Abner Hobbs 59,600 / 22,000 / 6,800. Distances at 90 degrees, a person of 1.80 m.

| | The ten, close: to 2.4 m | to 5 m | to 13 m | beyond | Townspeople, close: to 4 m | to 17 m | beyond |
|---|---|---|---|---|---|---|---|
| **Triangles, whole person** | 240,000 with a hat | 60,000 | 25,000 | 10,000 | 65,000 | 20,000 | 6,000 |
| head with ears, eyes, lid rims, mouth | 70,000 | 20,000 | 8,000 | 3,500 | 20,000 | 7,000 | 2,000 |
| brows, lashes: single hairs | 20,000 | 4,000 | painted | painted | 5,000 | 1,200 | painted |
| hair of the head, beard, moustache | 60,000, cards | 15,000, cards on a closed shell | 3,500, closed shell | 1,500, closed shell | 10,000, cards | 3,000 | 1,000 |
| clothes, shoes, hands, hat; a jacket at most a third of it | 100,000 | 21,000 | 11,000 | 5,000 | 30,000 | 9,000 | 3,000 |
| **Materials** (each is drawn once more for the picture and for each shadow) | 16 | 14 | 11 | 11 | 10 | 8 | 5 |
| **Shapes**, on head and teeth only | 13, at most 20 | the same | the same | none | 17, at most 20 | the same | none |
| **Bones** | 56 for everybody, never another one |  |  |  | 56 | | |
| **Pictures:** face, colour and normal | 4096 | one size less with each step, the engine does it |  |  | 2048 | by itself | |
| face, roughness; body and hands | 2048 |  |  |  | 1024 | | |
| large clothes / shoes, belt, tie, hat | 2048 / 1024 |  |  |  | 1024 / 512 | | |
| hair / iris | 1024 / 1024 |  |  |  | 1024 / 512 | | |
| **Memory for pictures, one person** | 140 MB | 35 | 20 | 9 | 40 MB | 10 | 2 |

**Why the ten may have 14, 11 and 11 materials in the lighter levels** and not 12, 8 and 6: their clothes are pieces of their own, because they change, and each piece has its own picture. Two pieces are drawn separately even with the same material, so joining materials across pieces saves nothing; within a piece there is nothing left to join. At most ten of them are ever in view, three more draws each. It would only pay with one mesh for the whole person from 5 m on, one for each outfit: later, if `cpu 3` of section 18 points at it.

- **Hair is cards** for everybody. Strands only for the ten, one or two heads in a close talk, 1.5 to 2.5 ms: later, and the cards stay for all other distances. At most three cards over each other: what is cut out costs again for each layer.
- **Painted, always:** pores, wrinkles, freckles, stubble, veins, the folds and seams of clothes. **Geometry** only where the outline shows it: nose, lids and their rims, lips, ears, collar, lapels, the shoulders of a padded jacket.
- **Paint brows, the line of the lashes and the scalp under the hair into the skin as well.** Then nobody turns bald or browless when the hairs go.
- **Transparent:** nothing on townspeople; on the ten one film over the eye, close only.
- **Shadows:** everybody casts them at all distances, with the triangles of the level that is drawn, so a lighter level saves twice. Brows, lashes, eyes and teeth need none. That is not switched off yet; I can do it at import.
- **Levels:** both workshops can bring their own, names and files at the top of `docs/ASSETS.md`. For the ten without them the engine halves the triangles each time, so 250,000 become about 125,000 at 2.4 m and not 60,000.
- **Dearest first**, when something has to go: hair cards of Bonnie (159,000), brows and lashes, jackets, hands.

## 17. From 25 to 16.7 ms, 31 December 2026
**Measured** in the first app (`main` at d38ad1e5, M5 Max, Ultra, 2560x1440, `BC.Look`, frame / chip): noon 25.0 / 19.5, sunset 29.0 / 20.2, bank 20.7 / 19.1, face 27.9 / 21.6, figure 22.9 / 19.5, car close 21.5 / 17.4. **Everything below is an estimate**; nothing of it has run.

Two things in these numbers: outdoors 4 to 9 ms lie between chip and frame, so there the processor (or shaders of a first visit: these are means) has to get faster as well; and `BC.Look` stops the clock. In play the sun moves and all its shadows were drawn anew in each frame: 2 to 5 ms more on the chip than here.

| Order | Switch | Saves | Seen | On `next` |
|---|---|---|---|---|
| 1 | `bc.Sun.Step 0.1` | 2 to 5 chip, 1 to 4 render thread, **only in play**, not in the numbers above | no; look for one longer frame in 25 | **on**, Low to Ultra |
| 2 | sky light in thirds | 0.3 to 0.8 chip | no | **on**, Low to Ultra |
| 3 | no people, glass, grass in coarse shadow pages; shadows of grass to 60 m (High 40) | 0.5 to 2 render thread, 0.2 to 0.5 chip | hardly | **on** |
| 4 | first step for 60: rays to 80 m, stored light slower, half the sun rays, fog 16 | 1.0 to 2.0 chip | hardly | **by itself**, only where a place stays over 18 ms |
| 5 | second step: reflections at half width, shadows half a step coarser, 56 percent drawn | 2.5 to 4 chip | wet streets and paint less sharp | **by itself**, the same |
| 6 | processor: three quarters of cars and passers-by, wind in trees to 100 m | 1 to 3 frame | emptier streets | **by itself**, only when the processor is behind |
| 7 | people one level simpler in rays and shadows | 0.5 to 2 | specks on faces at night? look first | off |
| 8 | `r.Shadow.Virtual.AsyncProjection`, `ProjectionResolutionScale` (5.9) | 0.5 to 1 | softer edges | off, measure |

**What that promises.** 2560x1440 at noon: chip 19.5, less 0.5 to 1.3 for 2 and 3, less 3.5 to 6 for 4 and 5: **12 to 15.5**. So the chip can be there, with step 5; the processor has not been shown to be. **1512x982** (the MacBook's own window) has 40 percent of the pixels. If about half of the work depends on them, the chip needs **about 14 at Ultra** without steps 4 and 5. Then the processor decides: `BC.Perf.Passes noon sunset` in the app names the thread.

**Default on a MacBook with an M5 Max: Ultra, 62 percent, in a window of 1512x982, limit 60.** Not High: the steps give up less, only where it is needed, and come back. If it still stays over 17 ms there, High in the menu is the quick way. A base M5: Medium, as before.
`BC.Look`, `BC.Perf.Passes` and the flight turn the steps off, so their numbers can be compared with the older ones. Soak and tour leave them on, as in play.

**Cars**: a car nearer than 70 m to the camera gets its model in the same frame, if need be with a hitch, which the log names ("waited ... ms"); further off its boxes are hidden. With more than 18 GB all kinds of cars are loaded once at the start (perhaps 200 to 400 MB), so that this wait should not happen.

## 18. The processor outdoors, 31 December 2026: 25 ms a frame, 19.5 of the chip
**What we know** is one row of numbers: outdoors the frame takes 4 to 9 ms longer than the chip, in the bank 1.6. Which thread is behind has not been measured. The threads work beside each other, so only the longest counts: taking 3 ms from the game thread helps nothing while the render thread needs 25.

**Three explanations, most likely first** (my judgement, not measured):
1. **The render thread is behind.** Outdoors has what the bank has not: people without Nanite, drawn for the picture, for several rings of sun shadow and rebuilt for the rays, and thousands of separate pieces of grass and trees.
2. **The game thread is behind.** People, crowd, traffic, in a Development build with all its checks.
3. **Nobody is: the frames wait for the screen.** A screen of 120 Hz has a step every 8.33 ms, and 25.0 is exactly three of them. `BC.Look` turns VSync off, so this should not happen, but in a window it is not certain. Then only the chip decides.

**The ten largest, noon on Main Street**, 25 full people, 15 cars, a player alone. Milliseconds are estimates from the code; they do not add up, because they lie on different threads.
| | What | Thread | Costs | Rarer, beside or gone | Switch | State |
|---|---|---|---|---|---|---|
| 1 | People drawn without Nanite, once for the picture and once for each ring of shadow | render | 3 to 6 | fewer full people; artists' lighter levels | `ShowFlag.SkeletalMeshes 0`, `r.SkeletalMeshLODBias 1` | budget below |
| 2 | Ticks of people: movement, clips, thinking, combat, face | game | 3 to 5 | unseen calm people 20 times a second (alone only) | `bc.AI.Unseen` | **mended**, 0.3 to 0.8 |
| 3 | What the rays meet: gathered each frame; skinned people rebuilt when they move | render | 2 to 4 | people only within 30 m, the crowd never | `bc.AI.RayDistance`, `r.RayTracing.Geometry.SkeletalMeshes 0` | **mended**, 0.5 to 1.5 |
| 4 | Sun shadows: all pages anew while the sun moves | render | 1 to 4 | sun in steps | `bc.Sun.Step` | on since section 17 |
| 5 | Grass and crops: with Nanite, but 2,600 pieces to look through (section 20) | render | 1 to 3 | shadows to 60 m; distance 140 m | `bc.GroundCover.Density 0`, `.Distance` | shadows on since section 17 |
| 6 | Bones of people | workers, the game thread waits for the last one | 1 to 2 | by size and only when seen: is so already | `a.URO.Enable` | nothing to do |
| 7 | Real cars: up to forty parts each, 10 times a second when parked | game, render | 1 to 2 | fewer parts beyond 40 m: is so already | `bc.AI.Share` | measure |
| 8 | Trees moving in the wind, their shadows with them | render, chip | 0.5 to 2 | to 140 m instead of 200. The switch only reached new trees, so a step of `BCFrameKeeper` did nothing | `bc.Trees.WindDistance` | **mended** |
| 9 | Surface pictures of Lumen, light of the sky, fog | render | 1 to 2 | sky in thirds | section 17 | on |
| 10 | Checks and counters of a Development app | all | 10 to 20 percent | gone in a Shipping app, which has no console and cannot be measured with this | `-clientconfig=Shipping` | last |

**Smaller, read and left**: physics (parked cars are fixed, two or three simulate: 0.3 to 0.8, three part steps in a frame of 25 ms), Iris (nobody to send to when alone), interface (gathered each frame, 0.3 to 0.8), perception, minds, law and weather (timers), crowd by instances (0.2 to 0.5), Nanite streaming (own threads), doors and lamps.

### What a person may cost on Main Street
Twenty people more lie on the two threads that may be behind. **Budget: 2.5 ms on the game thread and 2.5 on the render thread, for all of them.**
| | Near, to 12 m | Middle, to 30 m | Far, beyond |
|---|---|---|---|
| At most at once | 6 | 8 | the rest |
| What they are | full character | full character, calm | instance of the crowd (`UInstancedSkinnedMeshComponent`), beyond 17 to 26 m by itself |
| Game thread each | 0.20 ms | 0.10 | 0.01 |
| Render thread each | 0.25 ms | 0.10 | 0.01 |
| Meshes / materials | 1 / 10 (a hat or a broom is one more) | 1 / 8 | 1 / 5 |
| Triangles | 65,000 to 4 m, then 20,000 | 20,000 | 6,000 |
| Face, looks, gestures | yes | none beyond 15 m (8 m for faces) | none |
| Lights of their own | none by day | none | none |
| Ticks | own actor, movement, thinking; no timer below 0.1 s, no trace in every frame | stands: 10 times a second | none |

So: whoever only stands, sits or strolls is a person **of the crowd** with a place and a clip, and becomes a full character by itself when a player comes near. Not persistent, no light, no second mesh for clothes, no path search while standing. More than 14 full characters at once at noon is over the budget; `busy:` counts them.

### What decides it tomorrow
`Scripts/perf_passes.sh noon sunset cpu`, about six minutes, or `night.sh`, whose part `measure` begins with it. `check_next.sh` measures no times and needs no change. Lines to read, in this order:
1. **`SLOWEST: render thread, ... ms of a frame of ... (game .., render .., RHI .., chip ..)`**. Game and render are the engine's critical paths. Over 50 percent "in step with a screen of 120 Hz": explanation 3.
2. **`cpu 1: the world stands still`** saves what our own ticks cost, **`cpu 2: nothing is drawn`** leaves mostly the game thread. If 1 changes nothing, work on people's ticks does not help.
3. **`busy:`** and **`ticks:`**: how many full people, how far, how many in the picture; the classes that work in every frame.
4. `cpu 3` to `cpu 12`: people, cars, shadows, grass, trees, rays, sun. `cpu 13` and `14` switch today's changes off again: what they "save" is negative when the changes help.

| When | Then next |
|---|---|
| render thread, and `cpu 3` saves over 3 ms | fewer full people: `bc.AI.FullRadius 0.7`; lighter levels sooner |
| render thread, and `cpu 6` or `7` saves over 3 | grass to 80 m, no shadow under 60 cm |
| game thread, and `cpu 1` saves over 5 | the first five classes of `ticks:` to 20 a second beyond 12 m |
| game thread, and `cpu 1` saves little | interface, preparing of drawing: the csv names it, `Exclusive/GameThread` |
| the chip, or the screen | steps of section 17 |

## 19. The whole map against Grapevine by itself, 31 December 2026
**Measured** in the app of the whole map (`main`, M5 Max, 2560x1440, Ultra, `BC.Look`, frame / chip): noon 28.5 / 24.8, sunset 31.4 / 24.8, night 25.7 / 20.9, bank 19.9 / 18.2, country road 31.6 / 23.4. Grapevine by itself: noon 25.0 / 19.5, sunset 29.0 / 20.2, bank 20.7 / 19.1. So on the street the whole map costs the chip 5 ms more, in the bank nothing. The country road costs the longest frame, not the most of the chip: there the processor is 8 ms behind. It has not been measured on the small map, so how much of it is the map and how much the place is open.

**What is the same on both maps** (counted from the data and `bc/stage.py`): all 179,187 trees of the country at every distance, the horizon, grass, houses of the street, sky, fog and lamps. So trees, distant hills, weather and fog explain nothing of the 5 ms.

**What only the whole map has, by expected cost** (estimates):
| | What | Chip | Why | Switch |
|---|---|---|---|---|
| 1 | The land itself: twelve kinds of ground instead of the three of the small map | 2 to 4 ms, most where one looks along the ground | each kind that lies on a spot costs up to 27 reads of a picture (colour, relief, roughness; three shifts; up to three sides), each at a slant with up to 16 more | `ShowFlag.Landscape 0`, `r.MaxAnisotropy 4` |
| 2 | The land in what the rays meet: its own shapes, made anew when the camera moves | 0.3 to 1, and render thread | the small map has plain sheets | `r.RayTracing.Geometry.Landscape 0` |
| 3 | Road meshes over the land, fences, water, everything within 600 m | 0.3 to 1 | drawn over each other, more shadow pages | "no shadows" |

**The country road**: about 45,000 plants of the ground within 140 m, 31,500 at noon on Main Street (counted by density, both maps). What they cost the processor: section 20.

**What our switches do there**: steps 1 and 2 for 60 (rays, fog, shadows, 56 percent) work as in town, 3.5 to 6 ms of the chip: 24.8 becomes about 19 to 21, **not 16.7**. Grass shadows to 60 m help the road. The sun in steps saves in play only.
**Mended on `next`:** kinds of ground under six percent on a spot are left out and the rest filled up: perhaps a third of the reads, 0.5 to 1.5 ms, edges between kinds a little crisper. Every material is made anew for it.
**Next, if "map 1" is large:** one shift instead of three for relief and roughness; sharpness 8 instead of 16 for the ground. Not without the numbers, the ground is most of the picture.

**Measuring:** `Scripts/tour.sh` now begins with `BC.Perf.Passes noon field map`: six switches at noon and on the country road, five minutes at most. In a running game the same line.

**Frames of 206 ms** in the tour of the app: it jumps from town to town, so all pieces of the map within 600 m come at once, and most of a jump is never played. The tour did not write what loaded. `tour.sh` now does, for each place and each road: garbage, files waited for with the first name, pieces of the map, new actors, chip. **Only long frames on the roads count**; at 80 km/h they are what a player feels.

## 20. The country road and the processor, 31 December 2026: 31.6 ms a frame, 23.4 of the chip
Hardly a person is in sight, so people are not it. **Counted** from the map data with the rules of the code (kinds of plant by their models, so about right); the milliseconds are estimates.

First a doubt about the number itself: `BC.Look` gives **means** over three seconds, ten seconds after a jump. The grass of a new place needs 6 to 8 seconds to be made, at 1.5 ms a frame and more, and one long frame lifts a mean. `BC.Perf.Passes field` waits 25 seconds and gives medians: only what is left there is the price of standing. **Since then** both wait until no plants, pieces of the map, files or shaders are on their way and frames are even for two seconds, at most 45 seconds longer, and give medians. When that was not enough, the line says `WAITED IN VAIN` and what was still going on. New numbers of `BC.Look` are therefore lower than old ones without anything having got faster.

| | What | Standing | At 80 km/h | Now | Switch |
|---|---|---|---|---|---|
| 1 | **Grass in squares of 20 m, a component for each kind of plant**: about 2,630 on the country road, 45,000 plants. Each is looked at for the picture, for each ring of shadow and for the rays | 1 to 2 render | 15 new squares a second, some 700 changes of components: 2 to 3 game, as much on the render thread | **squares of 40 m: about 1,000 components**; density in steps of a fifth, so that no square fills up at once, and about 10 percent more plants than before; making them stops at the budget after each kind of plant and not after each square; at most two old squares go in a frame | `bc.GroundCover.Cell 20` is as before |
| 2 | Trees: all 179,187 of the country in 2,390 components, and 230 of bushes near by | 0.5 to 1 render | the same, and 0.2 for bushes | looked at and left: larger squares would put more trees into the shadows and rays | "cpu 8" |
| 3 | The land: 1,600 pieces; for the rays the shape of a piece is made anew whenever its fineness changes by anything at all | 0.3 to 0.6 | 1 to 2 render | **only after a change of a fifth** | `r.RayTracing.Geometry.Landscape.FractionalLODUpdateThreshold 0`, "map 2" |
| 4 | Pieces of the map that come and go within 600 m | 0.1 to 0.3 | up to 2 to 3, limited in `DefaultEngine.ini` | left: it is spread over frames already | |
| 5 | The people of all towns, up to 4,000, asked in each frame whether they are out | 0.2 to 0.4 game | the same | left: small | `BC/Crowd` |

**Not it:** wind is worked out on the chip; bodies of trees are made ten times a second, two squares at a time; traffic lives only round the player; the horizon is four meshes. Nothing here explains 8 ms standing still by itself. If `BC.Perf.Passes field` still shows them, the lines below name the reason.

**How it is proved.** Our own work now has columns of its own in every csv: `BC/Grass`, `BC/Trees`, `BC/TreeBodies`, `BC/Crowd`, `BC/Traffic`, `BC/Weather`, `BC/Signs`, `BC/Houses`, `BC/Law`, `BC/Interface` and so on (`BCCsv.h`; a line `CSV_SCOPED_TIMING_STAT(BC, Name);` adds one). `Scripts/tour.sh`:
1. **Standing**: the switches at noon and on the country road, with "map 7, old: grass in squares of 20 m" and "map 8: the world stands still". A negative saving for map 7 is what the change brought.
2. **Driving**: twenty seconds of each road at speed, median and worst hundredth of each thread and of its ten dearest parts. `BC/Grass` below 1.5, worst below 2.5, is as meant.

## 21. Dallas, and a friend in the game, 31 December 2026 (prepared; nothing measured)
`V1.md` asks for 30 pictures a second everywhere: 33.3 ms for the slowest thread.

**One night answers it**: `Scripts/measure_friends.sh`, 24 minutes at most, part `friends` of `night.sh`. On the whole map when it is built, else in Grapevine. Result: `Saved/Profiling/BCPerf/friends_send_back.txt`.
| | Who | Where |
|---|---|---|
| A | one player alone | Elm Street in Dallas at noon and at dusk, the bank of Grapevine, Main Street |
| B | the same with a friend beside them | the same four |
| C | the friend in Dallas, the host in Grapevine | the bank, and there each of the three limits below taken away once |
| D | the friend's own numbers | where they stand, near the bank |

Driving through Dallas: `tour.sh`, which now begins its roads there, with twenty seconds of every thread.

**Both games run on one computer. What may be concluded:** in A to C the friend's game has no picture (`-nullrhi`), in D the host's has none. So only one of them ever uses the graphics chip, and the times of the chip, the render thread and the counts are those of a computer of its own. B minus A is what a friend costs the host. **What not:** the two share processor, memory and disk. The game thread is somewhat slower (my guess: up to a tenth) than in a house with two computers, and long frames say nothing. The line between them is perfect: how it feels at 80 ms is another test (`net_soak.py`). And a friend who stands still sends less than one who drives and shoots.

**What grows with each player on the host**, by code. The totals of section 6 hold for six: 110 people, 130 cars, 14 cars and 26 men of the police.
| | What | A friend costs, estimate | Limit now | With five guests in five places | Switch |
|---|---|---|---|---|---|
| 1 | The map round a guest was loaded on the host as for the host: 600 m, pieces that come and go while the guest drives | 1 to 1.5 ms game and render, 0.3 to 1 GB | **360 m**: the host needs ground, walls and doors there, nobody looks at it | 1.8 surroundings instead of 5 | `bc.Net.GuestRange 1` |
| 2 | Poses of the last moments, 45 times a second, for looking back when a guest shoots: of all people, wherever they are | 0.5 to 1 game | **only of people within 60 m of a guest**, 150 m when they aim; bones that nobody sees move only there too | those near the guests, at most 110 | `bc.Net.WatchedOnly 0` |
| 3 | People round the guest, in every frame, though the host does not see them | 1 to 2 game | **calm ones 30 times a second**; the guest hears of them 20 times | shared total of 66 from the crowd | `bc.AI.Unseen 0` |

Smaller: voices are streamed on each computer for itself; what is sent, about 33 KB/s for each guest, budget 1.5 ms for all.

**What Dallas may still get** (limits for whoever fills its streets, reckoned from section 10; at the bank 74,000 pieces stand within 120 m, and Epic warns above 100,000 in the rays):
| | At most |
|---|---|
| New pieces within 120 m of any spot, of models that are there already | 8,000 |
| New pieces within 400 m | 40,000 |
| New kinds of models in one street / new materials | 30 / 10. Each kind is a component for each 64 or 128 m |
| Things under 45 cm | not in the rays, gone beyond 80 m |
| Lamps by night | 6 more within 50 m, one of them with shadow. None by day |
| People of the crowd in sight / as full characters | 60 / 14 as before |
| Cars parked / moving | 90 nearest are drawn / 24, as before |
| Anything that ticks, or is sent to guests | none |

## 22. The ground: nobody falls out of the world, 31 December 2026 (by code; not compiled, not played)
**The rule**, in one place, `BCGroundRescue` in BCCore: nobody is let go before the ground answers, a car slows down before a road that is not there, and whoever falls all the same is put back. Switch: `bc.Ground.Wait 0` takes the waiting away, never the rescue.

**Since 1 January 2027 another place decides whether somebody may move at all: `BCWholeWorld` in BCCore** (M23 in PLAYTEST.md; not compiled). `BCGroundRescue` only measures the ground for it and puts back whoever falls. Whoever was put somewhere is held behind the picture until ground, houses with their collision, shaders, people and cars are there; whoever plays is covered when something of that goes. What a town is made of (ground, street, houses with their walls, sky) is waited for without exception: after 8 s it is asked for again, after 20 s (shaders 130 s) a game played alone is saved and loaded anew, once; if that does not help, or with friends in the game, it goes to the first page with one sentence. People, cars, plants and other shaders have their longest times at the top of `BCWholeWorld.cpp` and keep nobody out. Houses that were never built are counted when the map begins (`Data/town_houses.json`, from `tools/town-houses.py`) and named in the log. The log: lines with `World:`. The check: `Scripts/check_next.sh whole`, and a watch in every other step.

**The likely cause at step 19, not proven:** a waiting car asked whether anything solid lay between 1.2 m over and 4 m under it. A road *above* its wheels counted as well. A car that was set down a little below the road was let go there and dropped through. The question also found things that stop nobody, because it asked by kind of object. Now the car is lifted onto the road first, up to 60 cm, and only what stops a body counts.

| Who | Before | Now |
|---|---|---|
| A player who is placed: start, save, jail, mission, friend | waited for any ground: the land under a room, or a roof, was enough | waits until the pieces of the map at that place are there. After 8 s any ground will do, after 12 s without any the road |
| Getting out of a car | nothing | waits in the same way when the piece is missing, if the car is slow |
| A parked or loaded car, a car somebody gets into | any ground, see above | the pieces too, at most 6 s; then any ground |
| The car of a guest whose line went quiet, taken over by the host | let go at once | stands until the host has the piece |
| A person of the story in a room or on a bridge that is not there | fell onto the land and stayed under the floor | stays in place until it is there |
| A car faster than the map | drove on: a hand lower on the bare land, or into the river where a bridge was missing | the computer of the driver looks 200 m ahead four times a second, and brakes gently (4 m/s2) so that it would stop 8 m before the gap. After 12 s it goes on at a walk |
| Cars driven by the computer | drive on the bare land, which is always there; fell where a bridge was missing | the land still, or they would never arrive. Before a missing bridge they stop and wait. Is the bridge taken away under one, it stands still in its place, looked at four times a second. After 20 s before the gap, with nobody within 250 m and nobody looking that way, car and driver are taken off the map; never those of a mission |

**Whoever still falls**, 2 m below the land: a person is looked at every 0.15 s, a car every 0.25 s, other people every 0.5 s. By reckoning that is about 1 s for player and car, 1.5 s for the others. Player and car go back to where they last stood well, at least a second earlier (at most 30 m away on foot, 100 m by car). If that place failed within the last 20 s, to the road. Everybody stays in the car; no damage is dealt and neither money nor job is touched. The engine's own end of the world, which removes the body, now does the same.

**The log**: `Fell through the ground: who, where, put back where. Why: ...` The reasons are: the piece is not there yet; the piece is there but has a hole; the ground is solid, so it went through or started below it; no map data. Then the last good ground and the longest frame since.

**To try in the app:** `BC.Perf.Tour` drives the whole map and must name no fall; the chapter `Opening` past step 25; then the same with a guest. If cars brake on open road for no reason, `bc.Ground.Wait 0` tells whether it is this.

## 23. Two hours without a crash, 31 December 2026 (by code; nothing measured)
**What grows in two hours.** Section 15 holds the limits; gone through again for all lists that are only added to. Nothing large was left without an end. The five that were found, with what they could have reached (estimates):

| | After two hours, before | Now |
|---|---|---|
| Police cars whose driver died on an errand: nobody called them back | a few cars of 40 parts each, 5 to 20 MB | gone after 30 minutes, when nobody is within 250 m or looks |
| Cars waiting at a bridge that never comes | they fell | section 22 |
| Photographs a guest has received | 12 KB each, some MB at most | the newest 64; the host sends an older one again |
| What the shots know of materials that have left with their town | some 100 KB | cleared of the dead at 2,000 |
| The same for bodies and their bones | some 100 KB | cleared at 1,000 |

Nothing of a mission, a save or a player's own is in these. Already limited, and not changed: facts 400, notes 110, deeds 160 at the very most, marks 260, burnt cars 10, left cars 24, sacks 40, broken things 400, felled plants 800, the dead 4 minutes, strangers who are awake 40.

**What can still grow, and only a run can tell:** memory between two rounds of garbage (at most 2 GB, then it is thrown away), what the engine and the graphics driver keep for themselves, and the log. The copy of the game every ten seconds has the size of the lists above, and these have an end; the soak writes its size down.

**`Scripts/soak.sh 120`**, and **`Scripts/soak.sh friend 120`**: one line a minute with memory, frame time, objects, actors, size of the log and every list that is counted (`BCGrowth.h`: one line of code for each new one). At the end:
- `VERDICT: FLAT`, or `VERDICT: GROWING:` with names and how much an hour. The first quarter is not counted, because caches fill. Something grows when the middle of each further quarter lies above the one before and the last step is not much smaller than the first. A list may fill up to its limit.
- which kinds of objects became more: that names the culprit when only the memory grows.
- At least 20 minutes are needed for a verdict. It ends by itself, 20 minutes after its time at the latest, or when the game is silent for 10.

The friend is a second game without a picture on the same computer: it shows crashes and growth, not the frame time of two computers.

## 24. The first start, 31 December 2026 (by code; not compiled, nothing measured)
The owner played with `-game` from the editor's program. What makes such a start jerk, the worst first (estimates):

| | When | Costs | Now |
|---|---|---|---|
| Shaders that are made when something is first seen | each new house, person, weapon | 50 ms to seconds each, 5 to 20 minutes of work in a new copy | made before the first page |
| Models, distance fields and pictures that the editor makes on demand | the same, when their results are not kept yet | 0.1 to several seconds each | the same |
| Import, cooking or compiling beside the game | all the time | half the processor and up to 40 GB | `Play Grapevine.command` waits or asks first |
| A second game | all the time | half of everything, and the same folder for saves | the second one says so in a sentence and ends. Tests, guests and `-BCSecond` may |
| What the graphics driver prepares, also in the app | first sight | 10 to 100 ms | mostly before the first page; the list of `pso_cache.sh` for the app |

**"Preparing the town, 3 minutes left"** (`BCPreparing.cpp`): behind the black photograph a camera visits up to ten places within 450 m, three views each, and waits at each until nothing is being made any more. 45 s for a place and 8 minutes in all at most. Space begins at once. When nothing had to be made at the first four views it is over in about four seconds. Not covered: what only appears in play, such as muzzle flashes, blood, rooms and faces close by. `-BCNoPrepare` and all tests go without it.

**Below 40 pictures a second for ten seconds** the frame keeper now goes on beyond its first, hardly visible steps (the limit was 32), and says so once: "The game was running slowly, so the picture is a little simpler now." On an M5 Max at 2560x1440 that will happen where 34 to 40 were measured.

**F9** (fn and F9 on most Macs) writes `report_<date>.txt` into "Grapevine notes" on the desktop: speed of the last minute, the 15 worst pictures with what was being made at that moment, whether the HUD was there and if not why, what happened, other Unreals and compilers on the computer, and the last 200 lines of the log. Names, folders and addresses are taken out as in the notes of F8.

## Sources
dev.epicgames.com/documentation/en-us/unreal-engine/: `virtual-shadow-maps-in-unreal-engine`, `megalights-in-unreal-engine`, `lumen-performance-guide-for-unreal-engine`, `ray-tracing-performance-guide-in-unreal-engine`, `dynamic-resolution-in-unreal-engine`, `world-partition-in-unreal-engine`, `macos-development-requirements-for-unreal-engine`, `unreal-engine-console-variables-reference`.

## 25. How many real cars, 31 December 2026 (by reckoning; the price of one car has never been measured)
A picture of a car becomes a real one when a player comes within 60 m. The limit was a guess of 30, now it is **15** (`RealCarsMost`, `RealCarRadius` in `BCAISettings.h`).
Measured is only the whole frame: 25.0 ms at noon on Main Street on an M5 Max, which is just 40 pictures a second. Section 18 reckoned with 15 cars there and 1 to 2 ms for them. Thirty would cost about as much again, and there is no room for it.
When the processor is behind, `BCFrameKeeper` lowers `bc.AI.Share` to 0.75, 0.5 and 0.35: then 11, 8 and 5 cars, within 45, 30 and 25 m. Within 25 m every car becomes real, whatever the number, because nobody may drive through a picture. Real cars at the kerb go back when they are 15 m further off and nobody looks; moving ones at 90 m, as before.
**To measure:** `BC.Perf.Passes noon`, `cpu 4`: fewer cars and passers-by.

## 26. "It felt laggy", 31 December 2026 (by code; nothing of this section has been measured)
**Wanted:** 16.7 ms on the owner's M5 Max in Grapevine, no single picture over 40 ms.

**The last numbers are older than the last large change.** 28.5 / 24.8 at noon was written down at 09:13 UTC. Since 10:30 UTC the world is put out in at most 2.3 million pixels (`bc.World.MostPixels`) and then enlarged; 2560x1440 has 3.7, the whole screen of a MacBook Pro 5.9 to 7.7. With the graphics level's 62 percent, 0.9 million are really drawn instead of 1.4. If about half of the chip's time depends on them, that saves 4 to 5 ms: about 20 at noon, **still not 16.7**. So first measure again; every plan with 24.8 is out of date.

### Main Street at noon: what costs most and what may go
Which part costs how much: sections 8 and 18. In the order in which I would take it; milliseconds are estimates.
| | What goes | Saves | Seen |
|---|---|---|---|
| 1 | rays only to 80 m, stored light a little slower, half the sun rays, coarser fog | 1 to 2 chip | hardly. `BCFrameKeeper` does it by itself after some seconds over 18 ms |
| 2 | by day, outdoors: no hardware rays, no MegaLights | 1 to 3 chip, 1 to 3 render thread | look at shop windows, car paint and under the porches. Not at night and not indoors |
| 3 | 1.9 instead of 2.3 million pixels | 1 to 2 chip | a little softer. Only if 1 and 2 are not enough |
| | trees, grass, number of people, hair, reflections at half width | | **stay**: they are what the picture lives on, and the processor steps already shorten people and wind where it is behind |

### Three settings, one command each
In `unreal/BonnieClyde`, window in front, nothing else running. One takes about a minute and a half after the first start, all four about seven.
```
Scripts/choose.sh now
Scripts/choose.sh rays
Scripts/choose.sh daylight
Scripts/choose.sh pixels
```
`Scripts/choose.sh` alone does all four and prints one table; `PLACE=sunset Scripts/choose.sh` the same at another place. Send `Saved/Profiling/BCPerf/choose_*.txt`. Read `== noon: frame, GPU, slowest frame` and `SLOWEST`: when that names the game or render thread, a setting that only helps the chip changes nothing.
To see the difference while playing, one line in the console: `r.Lumen.HardwareRayTracing 0 | r.MegaLights.Allowed 0`, and with 1 back again.
| Result | Then |
|---|---|
| `daylight` saves 2 ms or more and nobody finds the difference in the picture | on by day outdoors, faded in behind a door or at dusk: a patch from me |
| `rays` saves 1 ms or more | into `DefaultScalability.ini` for Ultra instead of waiting for the frame keeper |
| still over 18 ms, and the chip is the slowest | `pixels` |
| still over 18 ms, and a thread is the slowest | `Scripts/perf_passes.sh noon cpu`, section 18 |

### Single long pictures
| What | State |
|---|---|
| Shaders | "Preparing the town" waits for all of them, in the app too: `FShaderPipelineCache::NumPrecompilesRemaining` also counts the precaching (Epic's page on PSO precaching). Smoke, flashes and blood are made at the start and are among them. Not covered: rooms and faces close by |
| Garbage | came every 75 s **as soon as somebody stood still for 2.5 s**, where a long picture is seen best. In the patch: behind a page that stops the game after 45 s, standing only after 240 s, and once behind the curtain of the start. When 2 GB have piled up, as before |
| Saving | read module by module, 1 ms a frame, and written beside the game. The save after each step of a job (`SaveSoon`) only brings the next copy forward. Left on the game thread: one copy of the text, by its size well under 5 ms |
| First sight of a car, person, voice | loaded beside the game; a car nearer than 70 m may wait for its model, and the log then says "waited ... ms" |
F9 writes the 15 longest pictures of the last minute with what was being made at that moment: the first thing to look at after somebody has played.

### From the click to the flash
Read through, and nothing holds the click back: the frame limit waits before the keys are read (so I know the engine; not looked up), the shot falls in the same picture as the click, the flash is drawn in that picture. No smoothing of mouse or trackpad (`DefaultInput.ini`), none of the camera on foot, VSync off, `r.GTSyncType 1`. What remains is the engine's own row of about three pictures: **about 75 ms at 25 ms a picture, about 50 at 16.7** (reckoned). So the frame time is the cure.
- Two waits are meant: 0.35 s to draw the gun, and one second when the sights are on somebody who has given up.
- `r.OneFrameThreadLag 0` takes one picture out of the row, but game and render thread then work one after the other. Only worth a try when both together are below 16 ms; it is not switched on.
- To measure: film screen and hand with a telephone at 240 pictures a second and count from the click to the flash, five times, middle value. 12 to 16 of its pictures are 50 to 67 ms.

## 27. What makes the picture stand still in the first ten minutes, 31 December 2026 (by code; nothing measured)
The milliseconds are estimates, worst first. "Behind the curtain" is the wait of section 24, "Preparing the town". The patch is `first-ten-minutes.patch`, not compiled.
| | What | Once or each time | ms | Prepared before the curtain opens? |
|---|---|---|---|---|
| 1 | **Entering the bank or a store**: materials of rooms never seen before | once for each kind of thing | 50 to 300, in several pictures | no, the camera only visited streets. **Patch:** the bank first, then the four nearest houses, two views each |
| 2 | **The first shot**: 14 kinds of scraps and clouds, all holes and blood on walls, and by day the first lamp of all | once | 30 to 200 | half. Everything is loaded with the map; the scraps are too small to be seen until then, holes and lamp do not exist. **Patch:** all of them, every gun and one lamp stand once before the camera |
| 3 | **Garbage** | every few minutes | 40 to 100 | **`speed.patch`**, section 26 |
| 4 | **The first smoke and fire of a car** | once | 20 to 100 | loaded, never drawn. **Patch:** one cloud, one flame, a few bits |
| 5 | **The first police car**: a car of some forty parts and its man in the same picture | each time | 15 to 35 | the model is (with more than 18 GB), the putting together is not. Left: it happens out of sight. If it shows in the list below: the car first, the men in the next pictures |
| 6 | **The first car that starts**: getting in, engine | first time | 5 to 20 | model and sounds are loaded with the map. A driver who is only a figure becomes a person: row 7 |
| 7 | **A figure becomes a person** | each time, one a picture, 12 a second at most | 4 to 10 | bodies, clips and thinking trees are loaded; the person has to be put together each time |
| 8 | **Autosave after a step** | each time | 1 to 5 in several pictures | on the game thread, module by module, about 1 ms a picture; a module that alone takes longer is not cut up. Then one copy of the text; it is written beside the game |
| 9 | **The first body that falls** | shapes once for **each model**, not for each person | 1 to 3 | made when somebody is dressed, not when they fall; so it is part of row 7. The fall itself only switches physics on: below 1 |
| 10 | **The bell** | first time | below 2 | loaded with the sound list |

Shaders of the ways of light and shade that nothing on the first pages uses can still come. The list tells.

**One command**, with the patch in: `Scripts/hitches.sh`, then play the first ten minutes and close the game. Or `BC.Perf.Hitches` in the console of a running game, once more at the end. `Saved/Profiling/BCPerf/hitches.txt` has a line for each picture over 40 ms: threads and chip, garbage, files waited for by name, what is still being made, new actors, events of the game, and both for the picture before. The part before the curtain opens is long pictures by nature. Lines with nothing behind the times are shaders of the chip or drawing: `render` or `chip` is then the largest.
