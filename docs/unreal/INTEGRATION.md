# Integration list
Things one module needs from another, gathered from the authors' reports. Fix them once the module's author has finished; tick with the commit.

## Still open, sorted on 30 December 2026, 23:45 UTC
All open boxes of this page were checked and stand only here now. What is not here is done or no longer wanted. Looked through again on 31 December 2026, 07:50 UTC, against `next`: **nothing of it has been compiled or seen in the editor yet.** The owner stands in brackets.

**1. A player of the Grapevine game meets it in the first hour**
- [x] No hideout: only the story gives the back room at the Star, and the town game has no story, so nobody could sleep, store or change there. It is theirs from the start now (`UBCEconomySubsystem::ServerPlayers`). Not compiled.
- [x] Whoever died as Clyde, Bonnie, Blanche, Buck or St. Clair woke up inside the walls of the Dallas hospital, which is larger than the circle around its middle. Now before its front door (`UBCPartyComponent::Respawn`). Not compiled.
- [ ] Build computer: `slice` again. The floor then rises to the road, so that moving cars stand on it, and the new start on Main Street has its ground.
- [ ] (Build computer) `characters` again: the models of the 14 named people who live or work here are on the art branches now. If a person or clip cannot be made, the step counts as failed, the log names them, and only they are tried again next time.
- [ ] (Whoever plays first) Look once: signs, people who pass goods on the walk, doors of safes and wardrobes. Read in the scripts so far: all walls use the same turn as the front of the bank, which is right, and safes and wardrobes are furniture with a collision of their own, not doors.
- [ ] (Slice engineer, later) Walks and streets are painted on the ground, without kerbs. Not only wiring: the ground is a grid of squares, so a kerb needs a mesh along the edge of each road. Only looks.
- [ ] (Contributor 2, then look director) The river was black; the colour of the water was corrected since. Please send the line "water" of `world_report.txt` and the view `twelve_11_river` (`BC.Look <round> twelve_11 quit`). It should be brown like coffee with milk, paler where it is shallow.

**2. The whole map or the story needs it**
- [x] BCWorldGen `StepNear`: `bc.Building.NearBudgetMs` is 0.7 instead of 1.5. An estimate, not measured; look at it when Dallas is measured.
- [x] (600 m it is) `bc/world.py`: `LOADING_RANGE` is 60000 (600 m); section 10 of `performance.md` calculates with 800 m and says "left at 800". One of the two is wrong: world integrator and performance engineer.
- [ ] (Performance engineer, only after `Scripts/perf_passes.sh` has run; no measurement is known yet) `DefaultBCEnvironment.ini`, Ultra: `GatherQuality`, `SceneLightingQuality`, `SceneDetail` 1.5 to 1.0, `ReflectionBounces` 2 to 1, `r.SkyLight.RealTimeReflectionCapture.TimeSlice.SkyCloudCubeFacePerFrame=2`. About 1 ms.
- [ ] Measure: 178 pages of signs up to 4096 (22 MB each at full size), 4900 components. If memory is short, `max_size=2048` in `brands.material` for `print` pages.
- [ ] (Contributor 2) Mules or horses: `st_04` has two to lead (today a run on foot, which works), `wagon` needs two at its tongue, with reins, and its driver a clip for them. **The wagon's half is written, not compiled** (`vehicles.md`, "The team"; driver: `character.md`); `st_04` is open.
- [ ] Seats of `bus` and `wagon`: from the sockets, never looked at.
- [x] Named townspeople of the other towns: all 114 residents have a body on the art branches.

**3. Later**
- [ ] (Nobody now) Voice between friends (`BC_ENGINE_VOICE`) stays switched off; calls and pings do. Before it is switched on: try it on two computers, then `SetSpeakerMix` muffles for the deafened.
- [x] Vehicle materials: torn paint (not compiled). Switch `TornPaint` in `CarPaint` and `Surface`; `bc/vehicles.py` turns it on for paint, trim and detail of `_damage` parts only. Look once at a badly bent wing: primer round the fold, steel in it, no whole panel of steel.
- [ ] (Contributor 2) Vehicle art: the bench of `plymouth` (`cars_specs.py`, .25) is 15 cm too near to the wheel: about .40, then `Front` in `BCVehicleFit.inl` from -45.5 to -50.5.
- [x] Names on vehicles (not compiled): `UBCSignServiceBase::AddLettering`. The whiskey truck gets a firm on its doors (the other trucks have one in the model), every engine its name under the number, two of three boxcars an advertisement. Needs `bc/brands.py` once more for `MI_Signs_<page>_Moving`. Look: straight, not mirrored on either side, no flicker at 50 m.
- [ ] BCCharacter: the hat id `none` is Unreal's empty name and gives the default hat. Nothing asks for a bare head yet; use the word `bare` when it does.
- [ ] BCAudio: a loop for the ringing ears, a graded filter for `concussed`.
- [ ] (Animation engineer, agent aa184a9a) Clips for `cuffed`, `cuffed_sit`, `count` and `sketch`: the code asks for them, the clips are being made. `lean_wall`, `cover_ears`, `ears_ring`, `read` and `write` are there.
- [ ] Models: `photo_print`, `film_exposed`, `darkroom_outfit`, a file, a black notebook; wreath, reward bill, lamp (`assets-src/life/build.py` has never run); what `python3 world_buildings_pieces.py` still lists as boxes, `roof_None` and two signs of the kit.
- [ ] Art review: vault, teller cage, coats, food, bottles; places of boat names, letter boxes and crate ends (`YARD`); seasonal and fallen trees; cut-down BAR, rifle telescope, horse harness, stone eagle, hip caps.

## Content that no code reads yet
- [x] BCMissions `BCMissionDef.cpp`: encounters use `where.near`, `hours`, `weather`, `months` (see `src/content/encounters/_kit.js`). `Fits` and `FindAnchor` must honour them. Scale enemies with the number of players.
- [x] BCMissions `ReadLines`, `QueueLines`: read the third item of a line, `crew.text`, `requires.cast` and `setup.limp` ("Any crew" in `docs/ARCHITECTURE.md`). Port `crewLine` from `_story_kit.js`; resolve on the server, once per line, so that all players hear the same. Until then Clyde and Bonnie speak in every party.
- [x] BCMissions, BCInteraction: quest items from `items.json` (`pickups` list) must not go into pockets. Give a reward for completing a collectible set.
- [x] BCEconomy: read `items.json` and `shops.json` as in `docs/unreal/content-items.md`.
- [x] BCAI `BCBarks.cpp`: read `base` and `when` so that `gossip.dallas` and other suffixed events speak; add the `clerk` role; speak the ten playable characters' lines. **Players speak through `BCCrewVoice`.**
- [x] (Read by BCLife and BCAudio.) (Radio done, see `audio.md`; several papers per town are in BCLife.) BCAudio, BCUI, BCLife: radio schedule and newspapers from `radio.json`, `news.json`; several papers per town. Rules at the top of each `_kit.js`.
- [x] BCLife: `docs/unreal/life-review.md`. Implement `SetItemAccess` (added to the interface with an empty default): favours use the economy's pockets. **Not needed: BCLife asks the economy itself.**

## Network
- [x] `docs/unreal/network-review.md`: every finding not marked fixed (BCCombat and BCCharacter are done).
- [x] BCOnline: `IsReturningPlayer` through `IBCPartyInterface::IsHeld`; close stale connections.

## Between modules
- [x] BCWorldGen: component tags `BCBreak.Window` on every pane, `BCBreak.Crate` on crates and barrels. `.Door` is not set: doors are `ABCBuildingDoor` with a state of their own, and a swapped copy would fight it. `.Wall`: no wall is made to be blown up yet. **Open: BCInteraction doors must break through combat.**
- [x] BCEnvironment calls `SetWeather(wetness, wind)` in BCCombat. BCAudio: sounds for `BC.Event.CombatFX.*`.
- [x] BCVehicles: seat attach and car relevancy (review 4, 8); the driver's character stays owned by its player controller.
- [x] BCLaw: lock movement through `SetMovementLocked` (review 3).
- [x] Art scripts read `BC_FONTS`. Characters are invisible until a model exists: use a stand-in body. **Stand-in body: `UBCStandInBody`.**

## Second batch, 30 December 2026, 08:25 UTC
**Core and config** (author finished)
- [x] `DefaultEngine.ini`: navigation only around invokers, dynamic navmesh. Always cook `/Game/Generated/Vehicles` and `/Game/Generated/Art`.
- [x] (The plugin is `OnlineServicesEOS`.) Voice lines and game mode for BCOnline (`docs/unreal/online.md`), `OnlineSubsystemEOS` plugin (must not break a computer without EOS ids). `Config/UserEngine.ini` in `.gitignore`.
- [x] The default map stays the sandbox until BC_World is built.
**Character** (finished)
- [x] `ReconnectSeconds=60`. "Floor It" calls `Boost` on the vehicle. Use the core's masters `M_BC_Skin`, `Eye`, `Cloth`, `Hair*` instead of own ones in `characters.py`. Clips `enter_car_l/r`, `exit_car_l/r`, `hotwire`. **Except: `characters.py` still makes its own masters.**
**Vehicles** (finished)
- [x] BCAudio plays engines from `GetReadout`, `VehicleFX` events and the AI's `GetTraffic`. BCInteraction: train cab prompt (`RequestTrain`), fuel, water, repair. BCWorldGen: `network.json` with rail and stations. **Fuel and repair are services of the economy.**
**AI** (finished)
- [x] (87 general townspeople and the ten are in the game; the named ones are on the list at the top.) (World done: `build_navigation` in `bc/world.py`.) Art: `DA_Body_<look>`, hats, clips. Economy, orders and voices are done; the art is open.
**Audio** (finished)
**Online** (finished)
- [x] (All that keep state.) `IBCSaveable` in Environment, Interaction and Minigames if they keep state.
**UI** (running): colour slot and waypoint survive a reconnect; ignore clearing an empty waypoint.
**Environment** (running): keep `RT_Shelter`, every master material reads it.
**Art**: textures as PNG or JPEG, not WebP.

## Third batch, 08:45 UTC: Interaction, Economy, UI, Missions finished
- [x] BCWorldGen: doors through `IBCDoorInterface`, opening safes. BCCombat: planted dynamite raises `BC.Event.Combat.Explosion`. `build_all.py`: drop steps without a script (`economy`).
- [x] (What the interaction points at comes first.) BCMinigames and BCInteraction both read Interact: poker, pool and piano need one prompt.
- [x] BCEconomy: food goes off, credit at Nell's, a green Packard for whoever robs a house of the Blue Lantern. `docs/unreal/economy.md`.
- [x] BCUI: BCCharacter reads `camera.*` and `input.*` settings and must not fight CommonUI over the input mode; `input.aim_assist` and `access.flash` in BCCombat and BCEnvironment; `input.interact_tap` in BCInteraction. BCLaw sends officer lines as text, not `FName`.
- [x] BCMissions: read "Any crew" lines (`crewLine`); set `priceFactor`; looks for the gang and Hamer in BCAI. **Looks for the gang and Hamer are art.**

## Fourth batch, 08:55 UTC: Minigames finished (12 games)
- [x] (The save keeps what somebody owned before the range lent them a gun.) BCCombat raises `BC.Event.Combat.Shot` and `OnCombatAction(Fire)`, or shooting gallery targets never fall. BCOnline saves weapons after the gallery returns them.
- [x] Live poker sits down at the table of the house (`bNeedsFurniture` false).
- [x] BCUI or BCInteraction: a way to start fishing, photography, saxophone, poems and dice. **Pause page.**
- [x] BCVehicles: `HotWireSeconds` about 14; at 6.5 the car starts by itself before the player has done it.

## Fifth batch, 09:06 UTC: Buildings and interiors finished (1,708 buildings, 1,153 enterable)
- [x] Terrain: after any change to `lots.json` run `world_buildings_check.py --write`, then `node src/content/brands/_assign.mjs --write`, then `tools/worldgen/agree.py`. Done for the final 1,483 lots: 1,736 buildings, 0 problems.
- [x] (Opened through the marks; the doors of safes are part of the art.) Economy, Interaction: safes and registers are static models with markers; opening them needs actors.
- [x] (Measured in Grapevine, 27 to 40 pictures a second; Dallas is in `performance.md`, section 10.) Performance: about 0.9 million instances, unmeasured on the build computer.

## Sixth batch, 09:10 UTC: Life finished
- [x] BCLaw and BCCharacter treat `IsHidden()` as out of sight, or hiding fails. BCLaw raises `BC.Event.Law.Arrested` or `Jailed`.
- [x] BCAI: a soft command, so that people under orders still react to gunfire. Events for unused stories: `train_robbery`, `sighting`, `reward`, `gang_member_lost`. **`train_robbery` stays unused: no train can be robbed outside missions.**

## Mission review, 09:15 UTC: one new stage field
- [x] BCMissions, any stage: `onFail:{flags,sympathy,money,heat,opinions}` (the same effects as `onDone`). When the task is lost (time is up, a `failIf` comes true, the quarry gets away, the person to protect dies) or an `optional` task is skipped or runs out, book these effects **instead of `onDone`** and go on with the next stage, no failure screen. The next stages read the flag with `jump if`. Not when the whole party is down: that fails as before. One place: at the top of `Fail()`, and where optional stages close in `ServerTick`. **Ignored, it does no harm**: the task is tried again as today, the flag stays unset, and only the branch for losing is never seen. `BCMissionDef.cpp` and `missions.py` (`STAGE` list) must know the name. `tools/lint-missions.mjs` already walks both ways.

## Mission review, 09:20 UTC: one new stage field
- [x] BCMissions: **`failGoto:'<label>'`** on any stage. When the stage would fail (time up, `failIf`, the quarry got away, the tail was noticed, the person is lost), the run goes on at that label instead of failing. `onDone` is not booked. An `optional` stage whose time runs out or that is voted off goes there too. Everybody down still fails. In code: ask for it at the top of `Fail` and in the two optional exits of `ServerTick`, and leave through `GoTo(FindLabel(...))`.
  **Ignoring it does no harm**: the stage then fails and is tried again from the checkpoint, as today; the other road is just never seen. Add the word to `STAGE` in `missions.py` and to the parser, and follow it in `Check`. `tools/lint-missions.mjs` already walks it.
  Used so that being seen, being late or losing somebody becomes the next scene. A good stage for it still has a checkpoint.

**Both fields belong together** (lead, 09:18 UTC): a lost stage first books `onFail` if there is one, then goes to `failGoto` if there is one, else to the next stage. Either field alone switches the retry off. Exact rule: extensions in `docs/ARCHITECTURE.md`.

## Open after the integrator's round, 30 December 2026, 09:30 UTC
`python3 tools/unreal-lint.py [module]` checks includes, Build.cs, tags, doubled names, interface calls, shadowed members and the lessons of UNREAL.md. It finds nothing now; run it before every report.
- (done) BCLaw: `IsHidden()` is out of sight in BCAI's `CanSee`; the law must ask it, or `IsHidden`, everywhere it looks by itself. Raise `Law.Arrested`, `Law.Jailed`.
- (done, `WriteSave`, `ReadSave`) BCEnvironment: save the weather (`IBCSaveable`, second network round 21).
- (done) BCWorldGen: component tags, navigation volume, rails and stations in `network.json` (3 lines, 7 stops).
- Missions data: chapters need `requires.afterDay`, or "until there is news" has nothing to wait for and the journal shows no days.
- Epic Online Services and voice stay off until two players have run.
- BCEconomy: mob visits, spoiling.
- BCInteraction: doors break through BCCombat; safes and registers of the interiors need actors; one prompt where a poker table and a shop overlap.
- BCCharacter: input mode is set by BCCharacter and by CommonUI; watch for a stuck mouse after closing a page. `characters.py`: use the core masters.
- BCVehicles: "Take the wheel" prompt while the driver is away.

## Story missions, 09:50 UTC: nothing new in the format
- [x] The story uses `onFail` in about twenty places and `failGoto` once (`st_27`, being seen in the vault turns the con into a robbery).
- [x] (They make room at a walk.) `st_30`: the miners in the lane should stay where they are when a car creeps up, and step aside slowly.

## Seventh batch, 09:38 UTC: Law and furniture finished
- [x] (Models are render jobs.) BCLaw: open items with the slice engineer. `assets-src/law/build.py` (telephone box, barrier, nail board) and `assets-src/life/build.py` have never run.
- [x] (Imported, 184 pieces, by the tables in `materials.json`. Whether doors of cabinets need collision: list at the top.) `import_art.py`: furniture GLBs share external textures (`_about` in `SourceArt/furniture/materials.json`): one material per name, multiplied by vertex colour. Doors of safes, cabinets and wardrobes need collision.

## Eighth batch, 09:52 UTC: brands
- [x] `world_buildings_design.py` still uses its old names; `Content/Data/building_names.json` has 1,379 business names without repeats. The brands team wires it in its last step, together with signs and placements.

## Performance
From `docs/unreal/performance.md`, by expected gain. The buildings, the crowd, the presets and the scalability file are done; this is for the owners of the other files.
- [x] **BCCombat `BCDestructible.cpp`, `FindSource`. Needed, not only faster**: panes have bodies only near players, so a guest 80 to 400 m away finds no pane to hide and sees whole glass over a broken window. Before the overlap query: `if (Kind == EBCBreakKind::Window) { if (const UBCBuildingService* Buildings = UBCBuildingService::Get(this)) { int32 Item = INDEX_NONE; if (UInstancedStaticMeshComponent* Pane = Buildings->FindPiece(GetActorLocation(), FName(TEXT("BCBreak.Window")), Item)) { if (Pane->GetInstanceTransform(Item, SourceTransform, true)) { SourceItem = Item; Source = Pane; SetSourceHidden(true); return; } } } }`, with `Interfaces/BCBuildingInterface.h`.
- [x] **Config `DefaultEngine.ini` `[SystemSettings]`**: `s.AsyncLoadingTimeLimit=3`, `s.LevelStreamingActorsUpdateTimeLimit=2`, `s.UnregisterComponentsTimeLimit=0.5`. The defaults may take 10 ms of a frame while driving.
- [x] **BCInteraction `BCInteractionSubsystem.cpp`, `LoadPlaces`**: reads `buildings.json` (596,000 values) a second time, on the game thread, and `GetBucket` keeps about 100 MB. Fill `Places` from `UBCBuildingService`, or parse on a worker and let `UBCDataSubsystem` release the bucket. Done: read on a worker while the world loads, then forgotten.
- [x] **BCCombat `BCCombatSubsystem.cpp`, `Tick`**: bones are refreshed on the host for everybody within 150 m of any player. Use 60 m, and 150 m only for players whose `IsAimingWeapon()` is true. The test `NM_Standalone` never holds, because a solo game is a listen server: record poses only when there is a player controller that is not local. Done; checked four times a second instead of once, so that aiming brings the bones back quickly.
- [x] **BCAI `BCNPCCharacter.cpp`**: `SetGenerationRadii(2500.f, 3500.f)`; in `SetVehicle`, `NavInvoker->Deactivate()` with a car and `Activate()` without. People at 50 km/h build paths for 45 m around them today.
- [x] **BCAI `BCNPCCharacter.cpp` `ApplyLook`, `BCTrafficVisual.cpp` `Dress`, `BCCrowdSubsystem.cpp` `FindBatch`**: bodies, clips and cars load synchronously when first seen. At world start ask `UAssetManager::GetStreamableManager().RequestAsyncLoad` for every path in `DA_Population` and keep the handle in `UBCPeopleSubsystem`; the calls stay and find everything loaded. Done: `UBCPeopleSubsystem::Wardrobe`.
- [x] **BCAI `BCTrafficSubsystem.cpp` `MakeReal`**: walks all parking places for each player ten times a second. Keep a list of those within 120 m of each player, renewed every 0.5 s.
- [x] **BCCombat `BCCombatFXSubsystem.cpp` `UpdatePool`**: drop `Mesh->MarkRenderStateDirty()` at the end and pass `true` in the last `SetCustomDataValue` of the loop.
- [x] **BCVehicles `BCVehicleRoads.cpp`, BCAI `BCLaneGraph.cpp`**: `network.json` is parsed three times at the start (with `BCWorldData.cpp`). One shared reader. Done: `BCReadWorldFile` in `BCWorldFile.h`. `BCWorldData.cpp` uses it too.
- [x] (140 and 175 m.) **BCLife, BCCharacter**: nothing urgent. Life bodies appear up to 175 m away; floors of houses are loaded to 200 m, so keep `EmbodyRadius` and `ReleaseRadius` below that.
- [x] (look director) **`bc/materials.py`, masters `Kit` and `Layered`: colours from the instance** (5,500 components fewer on the whole map; the builder uses it as soon as the switch exists). New function: `def instance_tint(g): slot = g.scalar('TintSlot', 0., 'Instance'); v = None; for i in range(6): share = g.one('OneMinus', g.one('Saturate', g.one('Abs', g.math('Subtract', slot, float(i))))); part = g.math('Multiply', g.node('PerInstanceCustomData', data_index=i, const_default_value=0.), share); v = part if v is None else g.math('Add', v, part)`, then a Custom node `if (V < 0.5) return float3(1,1,1); float c = V - 1.0; float r = floor(c / 65536.0); float g = floor((c - r * 65536.0) / 256.0); float b = c - r * 65536.0 - g * 256.0; return pow(float3(r, g, b) / 255.0, 2.2);`.
  In `kit()`: `Tint=g.switch('InstanceTint', g.switch('InstanceTintAll', white, tint), g.vector('Tint'))` and `TintAll=g.switch('InstanceTint', g.switch('InstanceTintAll', tint, white), g.vector('TintAll'))`. In `layered()`, only for `Layered`: `Tint{i}` = `g.switch('InstanceTint', tint, g.vector(prefix + 'Tint', ...))`. Both masters need the static switch `InstanceTint`, `Kit` also `InstanceTintAll`, both off by default. The builder writes `rrggbb` + 1 as one number.
- [x] (`sign_page`.) (look director) **`bc/materials.py`: a master for pages of signs**, see "Signs" in `performance.md`: instance numbers 1 to 4 are the place on the page.

- [x] **Cars with players in them** go wherever their riders go: `ABCVehicle::FollowRiders` makes the car an Iris dependent of each player pawn, so 1.5 km is no limit. To test with a guest: a friend drives 3 km away, the guest's map and `BC.Perf.Count` still have the car. If the log says the pawn or car has no net handle when the seat is taken, the car is seen to 1.5 km only.
- [x] **BCInteraction `BCCarryActors.cpp`, `ABCSeatAnchor`**: the same for a player on a chair, further away than 80 m: they stand there instead of sitting. `AddDependentActor` in the same way, low priority.
- [x] **BCLaw `BCLawSubsystem.cpp`, `ExportSave`**: `federal`, `sentence` and the numbers of `memory` fade all the time and are written with 17 digits, so the section is new for every guest every 10 s. `FMath::RoundToDouble(X * 100.0) / 100.0` for each.
- [x] (Read through: what fades is rounded; trains move and are new each time.) **Every module with `WriteSave`**: no number that changes by itself with every second, and round what fades. Things that change hands with money or items belong in `HoldsThings` (`BCWorldSave.cpp`), so that they are read in the same moment as the pockets.
- [x] (In `characters.py`; works on the build computer.) **`bc/characters.py` or `bc/ai.py`, townspeople: one skinned mesh per dress** instead of 8 to 15 pieces, with levels at 50, 20 and 7 percent (`performance.md`, section 9). A full character costs 0.8 ms of the frame today; this is the largest single saving outdoors. The ten players keep their pieces.
- [x] (400 plants a piece, 1.5 budgets after ten seconds.) **BCWorldGen `BCFoliageManager.cpp`, `UpdatePlants`**: a limit for the plants of one `BuildOne` (about 400 instances), so that the time limit can work, and 1.5 budgets instead of 4 once the first ten seconds are over.

For authors who are still working:
- [x] **BCWorldGen `BCFoliageManager.cpp`, `UpdateCollision`**: builds every missing tile of every player in one frame, several tiles at once when a car crosses a line. With six cars on the road that is six hitches in one. At most two new tiles a call and player, nearest first; call it every 0.1 s. Keep the first call after a teleport complete.
- [x] **BCWorldGen terrain, `BCWorldBuilder.cpp` `ConfigurePartition`**: skip the object whose `Name` is `Interior`; `world_buildings.py` sets it to 200 m again right after, so this is only tidiness.
- [x] (`ConfigureDistantModels`; without it a grid of 5 km. Unproven until built.) **BCWorldGen terrain**: no HLOD layer is assigned anywhere, so towns appear at 800 m on flat land. An instancing HLOD layer for the parts called `Town_shell_*` and `Town_near_*`, with a range of 5 km: Dallas should stand on the horizon.
- [x] (Accepted.) **BCWorldGen `BCWorldData.cpp`**: unpacks 76 MB on the game thread at the start; acceptable behind the loading screen.
- [x] **BCEnvironment `BCEnvironmentRig.cpp`**: `DrawShelter`: 3500.0 instead of 1800.0, the map reaches 64 m and is drawn twice a second in a car. `DrawFrontVolume`: hide the mesh when `1 - Smooth(0.35, 0.98, Inside)` is below 0.01, it is still marched inside a storm. `DrawFlashes`: shadows of the lightning only from High upwards.
- [x] (A rule, not a task.) **BCEnvironment `DefaultBCEnvironment.ini`**: Ultra is now what an M5 Max must hold at 60. Do not raise it before the flight has been measured.

## The first complete job (`docs/unreal/slice.md`), requests to other owners
- [x] (`IsAcrossCounter` stays.) **Buildings** (performance engineer): the teller cage must not block a line from the customer side at 1.3 m above the floor to the clerk, or `IsAcrossCounter` in BCInteraction has to stay. Keep the marks `work:teller`, `counter`, `safe`, `seat:customer`, `stand:customer`, `guard` and the door kinds `back`, `vault` in every bank: missions look them up by these names.
- [x] (More than 20 lots now share components like a town; models that are listed but not imported become boxes instead of nothing.) **Buildings**: `world_buildings.populate(None, ids)` with a list of lots is used by `slice.py`. Please keep it working for a map without World Partition.
- [x] (A rule, not a task.) **Terrain**: `slice.py` lays decks where a road of `network.json` is more than half a metre above `height.bcz`. If the real map gets bridge meshes, tell `slice.py` their names.
- [x] (The rig appears in every game world without one.) **Environment**: rig, sun and sky must appear on `/Game/Generated/Slice/` too; it is not a test map (`BCTestMap::Is` is false there, `IsSlice` true).

## Friendly fire, 10:15 UTC
- [x] (Done: switch on the crew page for the host, saved as `combat`. Shot by a friend: down, revivable by anybody, cannot be hit again. Missions count neither the hit nor the death; the law already ignored outlaws hurting each other; a mission fails only when nobody of it can stand.) Slice engineer, BCUI and BCOnline: friends can shoot each other now, on by default. Please give the host a switch in the game settings (`IBCCombatWorldInterface::SetFriendlyFire`), saved with the game, and make sure that being shot by a friend ends in being down and revivable, that no mission counts it as murder of a civilian, and that a friend's death never locks a mission.

## Booking, for the engineer of the Legend
- [x] `BCLawBooking.cpp` calls `IBCWordInterface::Book` once per arrest and reads `OfficeAt`, `OfficeNames` and `GetFile` for the question and the cell. All of it does nothing while the component is missing. Please give `FBCWordNote::Who` and `Place` for reports; the question is made of them.
- [x] (Not needed: the record keeps the booking.) What was taken lies as a sack in the station (`FBCBagContents::Source` = the station). If the record should follow it, listen to `BC.Event.Interaction.BagTaken` with that name.

## Animation finished, 10:36 UTC
- [x] (Clips are on `art-clips`; the test list is part of the car and bank tests.) Build computer: `tools/blender.sh assets-src/cast/anim.py build`, then the test list in `docs/unreal/character.md` (import, gun in the hand, cars with two players, a downed player dragged while somebody joins).
- [x] Slice engineer: `UBCAudioSubsystem::Speak` calls `SpeakLine(Line, Seconds)`; marks on the screen for a downed friend who calls or points.

## Ripples (`docs/RIPPLES.md`), 30 December 2026
Works with what exists. Each request makes it better; the first two are needed for "no mission is lost by a death". All through `Interfaces/BCRippleInterface.h`; a null `Get` means: as today.
**Slice engineer**
- [x] **BCMissions `BCMissionsComponent.cpp`, offers and givers.** A dead giver ends their missions today. Where offers are gathered: `IBCRippleInterface* Ripples = IBCRippleInterface::Get(this); FBCStandIn Next;` and instead of `Life->IsResidentDead(Def->GiverResident)`: `Life->IsResidentDead(Def->GiverResident) && !(Ripples && Ripples->GetStandIn(Def->GiverResident, Next) && Next.bHere)`. Where givers are made: if `Life->IsResidentDead(Def->GiverResident)`, take the branch that calls `AI->SpawnNPC` with `Spawn.Name = Next.Name; Spawn.Seed = Next.Seed;`, and let `Next.Line` be the first thing they say.
- [x] **BCMissions `BCMissionRunActors.cpp`, `WakePerson`**: the look-alike of a dead resident takes `Name` and `Seed` of `GetStandIn`, also as the speaker's name.
- [x] **BCMissions `BCEncounterDirector.cpp`, `Update`**: if one of `Choices` has a flag that begins with `rip_` in `NeedFlags`, choose it without drawing lots. Today its weight of 60 makes it likely, not certain. Its wait may be `RandomWait() * 0.3`.
- [x] **BCEconomy `RunGiftRow`, "cause"**: call `ReportRipple` with `Kind=gift`, `Place` of the cause and the cents paid. Paying the miners should reach the miners.
- [x] **BCInteraction or BCCombat**: a gun that a player leaves lying for ten minutes: `ReportRipple` with `Kind=sold`, `Item=gun`, its position. Today only a sold gun or a killing sends the revolver on its way.
- [x] **BCUI**: after the ending, a page with the lines of `GetEpilogue`, one after another, no title but the date. In the head of a shop: `GetNewOwner(Place, Name)` above 0 shows that name as the keeper.
- [x] **BCEconomy**: `ResetRobbery` is called for a modest place when a district has nothing left. It must stay silent: no news, no event.
**Engineer of the Legend (BCLife)**
- [x] `Borrow`, `Embody`, `KeeperOf`, `Talk`: a dead resident whose `GetStandIn` has `bHere` lives on as that person: same work and routine, no memories, opinion 0, `Name`, `bFemale` and `Seed` from there, `Line` as the first greeting. When they die, raise `BC.Event.Life.Died` with the resident's id again; the next one comes by itself. Until then an ordinary clerk stands at the counter and nobody walks their routine.
- [x] (They go down at a third of their health and lie in bed two days. Only six: Hamer, Emma, Cumie and Henry, Ivy and Ava Methvin.) Residents with `essential` cannot be killed. If nothing enforces it yet, `Die` should make them `Hurt` for two days.
- [x] `SetPriceFactor` has one value per place, and missions use it. `SetPriceFactor(Place, Source, Factor)`, multiplied, would let me drop the list `priceHeld` in `web.js`.
- [x] `BC.Event.Ripple.Told` (instigator, position): somebody has confessed to a stranger's face. Let the word begin there.
- [x] (A second person killed in the same place within an hour and a half is another name in the same deed: `OnDeed(Id, false)`.) Record: write a killed stranger with an empty `Victim` and one name in `Dead` each, a robbed place with its `Cents` in the first call of `OnDeed`, and officers as `OfficerKilled`. That is what `BCRippleSubsystem::OnRecord` reads.
**Whoever compiles**
- [x] (In the build.) New in BCLife: `BCRippleWeb`, `BCRippleData`, `BCRippleSubsystem`, `BCRippleStateComponent`, `BCRippleDev`; tags in `Config/Tags/ripple.ini`; no change to Build.cs, module start or ini files. Then `BC.Ripples test 60`.

## Legend: word gets round (`docs/LEGEND.md`), 30 December 2026
Works in part without all of this. Each item removes a place where somebody still knows something without having learned it, or lets the legend be seen. Headers: `Interfaces/BCWordInterface.h`, `Interfaces/BCLegendInterface.h`; a null `Get` means: as today.
**Slice engineer**
- [x] BCEconomy, `BCRobberySubsystem.cpp`: people behind a counter know a name (`GetNerves`, only at a hold-up without a mask).
- [x] BCEconomy, `PlanRaid`: only a house that is on paper at the local office is raided, then three times as likely.
- [x] BCEconomy: refusals and prices by stars ask `IsKnownHere` first; the wardrobe does not ask at all.
- [x] **BCMissions, `BCMissionsComponent.cpp`, `SendMood`**: it overwrites the mood BCLaw has set from the legend. Add `#include "Interfaces/BCLegendInterface.h"` and replace the last line, `AI->SetPublicMood(Fame / 100.f, Sympathy / 100.f, FMath::CeilToInt32(Heat));`, by:
  ```cpp
  float Known = Fame / 100.f;
  float Warm = Sympathy / 100.f;
  if (const IBCLegendInterface* Legend = IBCLegendInterface::Get(this))
  {
  	Legend->GetPublicMood(Known, Warm);
  }
  AI->SetPublicMood(Known, Warm, FMath::CeilToInt32(Heat));
  ```
  `Fame` and `Sympathy` stay as they are for conditions, rewards and `GetFame`/`GetSympathy`: missions already pay them into the legend. No other change.
- [x] The search circle shows only in a car or with an officer within 200 m (`BCLawView.cpp`). The journal's button on `legend_look` says "Look again".
- [x] Wanted posters on walls: BCLife (`BCLegendPoster`), nothing needed from BCUI.
- [x] (On the page of the shop.) **BCUI**: cards in shop windows from `GetSignText`. The pins of a file come as markers `word_pin_*`.
- [x] Singers, saxophone and piano players among the residents give a verse of `GetBallad` (`StepSingers`); the radio reads one when it has little news (`BCAudioRadio.cpp`).
- [x] Rhymes behind a fence: `UBCLegendStateComponent::StepYard`, with `Speak(Actor, Line, "child")`.
- [x] **BCAudio**: verses are sung (lines with ` / `), by whoever sings in a bar and on the radio. An instrument under them would need recordings.
- [x] **BCLaw, booking**: `Book` puts photograph and prints on that desk; they leave with the mail at 8:00. Freeing somebody before that and taking them (`take` on the desk) keeps the face out of the papers. If the building burns (`ChangePlace(Burn)`), the file burns too: done in BCLife.
**Performance engineer, BCAI**
- [x] (Also `GetOutlawName`: "that stranger" where the town has not heard.) **`BCPerceptionSubsystem.cpp`, `UpdateRecognition`**: replace `Known` by `const IBCWordInterface* Word = IBCWordInterface::Get(this); const IBCLegendInterface* Legend = IBCLegendInterface::Get(this); const FName CastId = Cast<IBCCharacterInterface>(Player.Character) ? Cast<IBCCharacterInterface>(Player.Character)->GetCastId() : NAME_None; const float Known = !Word || !Legend ? OldKnown : Word->TownKnows(Word->TownAt(Player.Position), CastId) ? FMath::Clamp(0.05f + 0.8f * Legend->GetFaceKnown(CastId), 0.f, 1.f) : 0.f;`. Passers-by recognise people today in towns that have never heard of them.
- [x] (`OfficeKnows`, or `SawCrimeOf`: he watched it.) **`BCBrainCombat.cpp`, two uses of `GetHeat(...) >= 1`**: a policeman of the street attacks whoever has stars anywhere. Ask also `Word->OfficeStars(Word->OfficeAt(Person->GetActorLocation()), CastId) > 0.f`, or that he saw it himself.
- [x] Couriers stop at gunpoint and give up the pouch: done in BCLife (`StepCouriers`).
- [x] **BCAI, `UpdateDrivers`**: a driver swings out round a car across the road after 2.5 s. For a county car (`ford_police`) without `Chase`, wait 8 s instead, so that a roadblock by players works.
**BCCombat**
- [x] Essential residents have 1000 health while they have a body and are knocked out once they have lost 70; nothing hurts them while they lie there. Done in BCLife, BCCombat unchanged.
**Animation engineer, art**
**Whoever compiles**
- [x] (In the build.) New in BCLife: `BCRecordComponent`, `BCLegendBook`, `BCWord`, `BCLegend`, `BCLegendStateComponent`, `BCLegendPlayerComponent`, `BCLegendLook`, `BCLegendPoster` (needs `Slate`, `SlateCore`), `BCLegendDev`, four tags in `life.ini`, two services in `BCLifeModule.cpp`. New virtuals in `BCLawInterface.h`: `HearRumour`, `Misdirect`. BCCore, BCLife and BCLaw belong together: take all three or none, and `Content/Data/legend.json`. Run the step `life` for `M_BC_Poster`.
**Open in BCLife**
- [x] `SetPriceFactor(Place, Source, Factor)` for Ripples.

## Minds (`docs/MINDS.md`), 30 December 2026
Works without all of this; each item removes a seam. Header: `Interfaces/BCMindInterface.h`, server only; a null `Get` means: as today.
**Slice engineer**
- [x] (The guard was already posted.) **BCEconomy `BCRobberySubsystem.cpp`, `Start`** (nice to have): the money is right already, through the record and `GetTakeFactor`. But a place robbed by others stays as calm as ever: when `IBCMindInterface::GetHoursSinceRobbed(Place)` lies between 0 and 72, one more guard and 15 more fear.
- [x] (By the author of the minds, `UBCLawSubsystem::OnArrestEvent`.) **BCLaw**: officers put handcuffs on a person of `BCAI` with faction `Criminal` who has surrendered or is down, and is in no mission. `BCMindLeave.cpp` has the officer lead them to a county car or a near station; else they sit down. Removed only when no player has seen them for a second.
- [x] **BCLaw `SpawnPolice(Agency, Near, Cars)`** is called after a hold-up by a mind near players. The men look for wanted players. Please let them walk to `Near` and look round when nobody there is wanted.
- [x] Trunks: `BCEconomyTrunks.cpp`. Things of a mind come from `GetCarThings`.
- [x] (With every third copy.) **BCOnline**: section `minds` is 12 to 20 KB and changes once a game hour. Send it compressed, and to guests at most every five minutes.
**BCLife (information)**
- [x] **`Offer` and `Choose` in `BCLifeTalk.cpp`**: before `bye`: `if (const IBCMindInterface* Minds = IBCMindInterface::Get(this)) { Minds->AddTalkOptions(Person.Id, Player.State, Opinion, NewTalk.Options); }`; in `Choose`, before the other options: `if (IBCMindInterface* Minds = IBCMindInterface::Get(this); Minds && Minds->ChooseTalkOption(Person.Id, Player.State, Option, Opinion, Answer)) { Offer(*Resident, Player, Answer); return; }`. Without it residents have goals, but nobody can ask about them.
- [x] (In `Plan`.) **`RowFor` or `Plan` in `BCLifeResidents.cpp`**: `GetErrand(Person.Id, Place, Do, Until)` true: the resident is there, doing that, until then, instead of the row. Today `BCAI` borrows them (reason `mind`) only near players, so their record says one place and their body stands in another.
- [x] **Needed: `FBCLegend::Count` in `BCLegend.cpp`** adds every deed with a doer to the truth of `gang`, and its dead to the crew's list. The record now holds deeds of minds too (`Doers` = mind ids). After `const bool bNew = ...`: treat a deed whose first doer is not in `UBCDataSubsystem::GetCastIds()` like the case after loading (remember `Cents`, `Dead`, `bSeen`, then `continue`). Until then "What they say, and what happened" blames the crew for the dead of others. In `OnTownHears`, leave ids that are no cast ids out of `Tale.Doers`, but keep `Tale.Count`.
- [x] **`FBCWord::Reason`** may put an invented wrong man over a `Suspect` that is already there: skip it when `Suspect` is not empty.
- [x] (Desk, posters, rumours; a wrong name is cleared on all copies after two days.) **`FBCWordNote::Suspect`** carries the names of criminals who are not of the crew. Please print it in statements, on the desk and in talk as it is, and let `Expose` clear a wrong one.
- [x] (Done; whoever a mission still names stays, at most five away at once.) **BCAI, minds:** residents can go now. In `BCMindCore`/`BCMindDeeds` take away the conditions on `bResident` that keep them from breaking the law, jail and leaving (keep `bBound`), in the node engine too. BCLife reads the state by itself (`GetMind`: `jail`, `gone`, `free`) and does the rest: empty chair, a stranger at the till, a few lines in the local paper, the journal, the way home. For a journey: `IBCLifeInterface::SetAway(Id, Hours, "visit")`.
- [x] A way to send a resident away for days (`SetAway(Id, Hours, Why)`): then residents too could go to jail or to California. Until then they break no law and never leave.
**Ripples**
- [x] (Done, for places without a resident at the counter.) **Before a new owner is invented for a place**: `const FName Heir = Minds->FindHeir(Place);` and if there is one, his name from `GetMind` instead, and `TakePlace(Place, Heir)`. Routes and gangs of dead criminals are inherited inside the minds already.
**Art, animation**
**Whoever compiles**
- [x] (In the build.) New in BCAI: `BCMind*`; no change to Build.cs, module start, tags or ini files. The core compiles outside Unreal (`tools/minds-check.sh`); see "Check when compiling" in `docs/MINDS.md`.

## Surfaces and signs, 10:50 UTC
- 101 surfaces at 4096 and 30 decals are made (`assets-src/materials/build.py 4096 all`, render job 5). Weak: bark, pine most; large stains repeat over big areas.
- [x] Signs: `world_buildings_design.py` and `world_buildings_pieces.py` read `building_names.json` and `signs.json`. See Brands below.
- [x] (approved by Matthew) Posters and labels are lettered with downloaded open fonts (`assets-src/brands/print_fonts`), against the rule that everything is made by us. Matthew has been asked. They are not on `main`.

## Ripples, second round: less money about, and nobody twice
- [x] (Done by the Ripples engineer.) **BCEconomy `BCRobberySubsystem.cpp`, `Start`** (needed: without it six players earn half as much again): multiply `Rich` by what people still keep there. `const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this); const float Kept = Ripples ? Ripples->GetTakeFactor(PlaceId) : 1.f;`, before the minimum that missions ask for, which stays as it is.
- [x] (Done; not for officers, and somebody of the minds keeps their own name.) (Names agree without it: the eight who have a family here are all in `names.js`, and a family grieves only when the record says its name. Asking makes it happen more often, and in the right town.) **BCLife `WriteDown`**: before a stranger gets a name from the list, ask once for each dead person: `FString Work; if (Ripples && !Somebody && Ripples->NameVictim(Fact.Position, Name, Work))`. Not when the person already has a name that others know (a mind, a mission).
- [x] (Read in `UBCMindSubsystem::OnRipples`, 11:05 UTC: names come from `GetStandIn` only, ids `after_<resident>_<n>` on both sides.) **Minds**: `FCore::StandIn(Dead, NewId, ...)` with `NewId = FBCStandIn::Id`, called on `OnRipplesChanged` for everybody with `bHere`. Strangers of your own (`new_<n>`) are other people and never take a resident's counter.
- [x] (Through `IBCRecordInterface::WriteDeed` with mind ids as `Doers`, so `OnRecord` sets `bOthers`; no second report through `ReportRipple`.) **Minds**, robberies and killings by minds.
- [x] **BCAI crowd**: where few go out in the evening, those who do go in pairs.
- [x] **BCEconomy, counters** (nice to have): with `GetTakeFactor` below 0.55 the keeper pays at most $10 in cash for goods.

## World integrator, 30 December 2026, 11:05 UTC
How to build the map: `docs/unreal/build-the-world.md`.
- [x] Ground came up to 1.5 m through the floors of 51 houses, and 40 doorsteps hung in the air: roads were cut into the land after the lots had been levelled. `towns.level` in `tools/worldgen` has the last word now; `agree.py` checks it.
- [x] The ground was closed over the stairs of all 47 cellars, the vault of the Dallas bank among them. Buildings list the squares to open (`cut` in `buildings.json`), with a paved strip outside where a square crosses the wall.
- [x] 33 shallow lots, five in a row in Deep Ellum, held nothing but a bin. They have houses.
- [x] Felled plants: BCOnline saves and restores them already (`BCWorldSave.cpp`).

## Nature, 11:36 UTC
- 122 models (26 trees, plants, rocks, logs) are made: render job 4 plus the other scripts of `assets-src/nature`. Weak: leaves angular within 2 m, thin pine and cypress crowns, yellow flowers render apricot, three old trees over 600,000 triangles.

## Brands on the map, 11:50 UTC (`docs/unreal/brands.md`)
The map works without any of this: every changing sign then shows its first text for ever, or nothing when it begins empty.
**Integrator**
- [x] (In BCWorldGen, `BCSignSubsystem`; `ABCBuildingPart::BeginPlay` tells it. Signs change only while nobody looks. Console: `BC.Signs 50`.) **Changing signs, new `UBCSignSubsystem`** (world subsystem, every machine with a screen, no replication: calendar and public facts are the same everywhere). Read `changing` and `months` from `Content/Data/brand_placements.json`. In the map each sign is one `UInstancedStaticMeshComponent` with one instance, tagged `BCSign.<id>`, on an `ABCBuildingPart` tagged `BCGenerated:brands`; the calendar leaves of a cell are one component tagged `BCSign.month`. When a cell loads (or in `ABCBuildingPart::BeginPlay`), at the turn of each game day and on `BC.Event.Life.News`, find the state that holds and call: `SetMaterial(0, MI_Signs_<page>)`, `SetCustomData(0, {0, u0, v0, u1, v1}, true)`, `UpdateInstanceTransform` when `w h` differ (scale = d, w, h in metres), `SetVisibility(false)` for a state without `a`. Load materials with `TSoftObjectPtr`, path `/Game/Generated/World/Buildings/Materials/MI_Signs_<page>`.
- [x] (`BCSignStateComponent` in BCLife, save section `signs`: counted for each town when word has reached it. Where somebody was killed, no sign answers deeds at all. A new condition `legend: hero|butcher|famous|ghost` is understood too. Console: `BC.SignDeed bank_robbery dallas_bank`.) Conditions: `deed` with `at` and `count` needs a public counter by deed and place in `UBCLifeStateComponent` (robbery, bank_robbery, vault_blown, arson, escape), kept in the save and for late joiners. Count a deed when the town knows of it, as the papers do. If somebody died in the fire of a shop, leave `react_fire_<place>` empty: no joke there.
- [x] (`/Game/Generated` is cooked whole already.) Cooking: add `/Game/Generated/World/Buildings/Materials` to `DirectoriesToAlwaysCook`; states that do not show at the start are named only by text.
- [x] `build_all.py`: `brands` before `world` in `ORDER` (it works without: pages are made when first asked, and it runs last). `bc/world.py` finds `brands.populate` by itself in the stages `all` and `grapevine`.
- [x] Neon: components tagged `BCNeon.Fails` (letters that go out: PAIN PURDY) and `BCNeon.Blinks` (borders) in the group `neon`. `ABCBuildingPart` lights them with the bars; a flicker of 0.1 s now and then for the first and 1 Hz for the second is missing.
- [x] (`GetPress`: three advertisements, the notice, the strip.) BCUI newspaper page: two to four pictures of `press[paper].ads` by the number of the day, the strip on daily papers, `notice` when it has a state that holds.
**Look at once it runs**

## Film and hearing, 12:00 UTC (`docs/unreal/film-and-hearing.md`)
Small edits were made in BCAudio, BCUI, BCEconomy, BCLaw (`BCLawBooking`, `BCLawWitnesses`), BCAI (`BCBrainComponent`) and `BCInputSubsystem` (key K, `CoverEars`). BCLife was left alone.
- [x] **BCLife**: deaf witnesses remember no voice, deaf people shout "WHAT?".
- [x] **BCAI**: guards and officers who cannot hear watch more closely.
- [x] (45 s later, once nobody of them is within 90 m; whoever holds the house for four minutes keeps it.) **BCEconomy**: after a raid with somebody at home nobody searches the house. If the crew flees, call `SearchHideout`, so that pictures left behind in a hurry are found.
- [x] (Decided: bells and steam do not deafen.) **BCInteraction**: other loud things (bank bell beside the ear, steam) can call `IBCHearingInterface::Bang`.
- [x] **BCUI**: number and first words of a caption beside "Photograph" in the pocket: `IBCFilmInterface::Describe`. The page for keys needs a name for `CoverEars`.

## Props, trains and the final building kit, 13:40 UTC
- 130 props and rail models, 1,403 building pieces, 20 assembled houses. Branches `art-buildings` (new version), `art-props`, `art-rail`. Pictures: `docs/unreal/shots/art/street_*.jpg`.
- [x] (1,401 pieces of buildings and 109 props are imported.) `import_art.py`: these GLBs hold no pictures: materials from each `materials.json` (`_formula`, vertex colour masks).
- [x] (`Rand` in `kit()`.) Look director: `M_BC_Kit` needs a random number per instance added to vertex red, or bricks repeat.
- [x] The carved letters of the new bank name are built (`carved_merchants_optimists_bank`).
- [x] The big bank is now lettered "Merchants & Optimists Bank" (`src/content/brands/money.js`).
- [x] (Only the frozen browser file `src/systems/life/defaults.js` still has them; nothing exports it.) The words "First Republic" remain in `src/data/locations.js`, `src/content` (missions, residents, radio, ripples, items, brands), `src/systems/life/defaults.js` and `assets-src/weapons/loot.py`: the owners of the texts replace them in one go, then `node tools/export-data.mjs`.
- Weak: hip caps, stone eagle, shops dark at night, ballast, straight timber.

## Weather and the rest, 30 December 2026
- [x] Checked in BCEnvironment: save, roofs every 35 m, front hidden from inside, shadows of a flash from High, soft swell when `access.flash` is below 100, the rig spawns itself where a map has none (slice maps too, not tried).
- [x] AI: `Visibility`, darkness and now `Hearing` and the hard limit `SightDistance`. Law: officers and witnesses. Combat: wetness and wind. Audio: thunder at once. World: `bc/world.py` calls every `populate(ctx)` by itself.
- [x] **Snow and storm dust in `bc/materials.py`**: every master with the shared weather answers `SnowCover` and `Dust` of `MPC_BC_World`, which the rig writes: joints and ruts first, then sheets; driven off where wheels run; grass bends; nothing under roofs; off at zero. Soil shows above `Dust` 0.33. A broom: `Dirt` -1 on an object. Not on people yet.

## All art jobs finished, 18:20 UTC
- [x] (Round eleven.) First import of vehicles, guns, furniture, plants, props, rail and buildings; each artist's weak spots are in the reports above and in the catalogues.
- [x] (Damage and levels are made and in the code; all guns are final.) In work: vehicle damage and lighter levels; grip of the BAR and parts of the lever rifle.

## Vehicle damage
Art is made by `assets-src/vehicles/{glbio,simplify,lods,bullets,damage}.py` out of the finished GLB of **any** car whose nodes are named as in `docs/BLENDER.md`; contributor 2's cars need no change, only the same command. Order: build the car, then `tools/blender.sh assets-src/vehicles/damage.py <car,car|all>` (it makes the lighter versions first). Plain numpy and Pillow, about 5 minutes and 100 to 250 MB a car. Look at it with `damage_view.py <car> front2,death,burnt,red_mud`. Nothing here has been imported into Unreal yet. Weak: `_far3` shows cracks and facets when seen close; the grille of some cars is a dark opening in the distance; a fully ruined car has more triangles than a whole one; the cloth top of the burnt Model T is still there.

**Static meshes have no morph targets, so damage is exchange parts**: the code already has one component per part, and swaps its mesh.

| Asset (`/Game/Generated/Art/vehicles/DA_...`) | What |
|---|---|
| `<car>_lite` | The car of the game: same parts, pivots and sockets as `<car>`, plus `interior` and `engine` apart. Under 600,000 triangles for the two V8 Fords, under 400,000 for others. Second UV set for dirt. `<car>` itself stays for photographs |
| `<car>_damage` | `<part>_d1` hurt, `<part>_d2` ruined, with the pivot of `<part>` |
| `<car>_far1` `_far2` `_far3` | `body` and wheels only: about 60,000, 18,000 and 5,000 to 9,000 triangles (hearse `_far2`: 38,000), own small pictures, dark solid panes |
| `<car>_burnt` | The whole wreck on its rims, own parts |
| `bullet_holes` | 18 small meshes, one material |
| `<car>_dirt.png` | R red Texas mud, G white dust, B bayou mud, A winter road; left and right differ |

### What the code must do
Ticked = written, **not compiled, imported or seen yet**. Different from the wishes: `_far3` from 300 m and never nearer than 270 m; a saved game keeps the newest 64 holes of a car, all dents and the lamps; the mud of a place is added only to the bent copies in `bc/vehicles.py`, so `bc/materials.py` is untouched, the mud does not bend the normal, and the far models show the general dirt only. **Open:** torn paint.
- [x] **Load** (`UBCVehicleVisualsComponent::Build`): try `<model>_lite` first, then `<model>`. Load `<model>_damage` only when the first part needs it, `<model>_burnt` when `Burning` is set, so that the change does not hitch.
- [x] **Part steps**, on `OnRep_Dents` and `ConditionChanged`. No new replicated state: every machine gets the same answer from `Dents`, `Glass`, `Flat`, `LampsOut`, so late joiners are right.
```cpp
int32 Step(const FPiece& Piece) const   // 0 whole, 1 hurt, 2 ruined
{
	float Hurt = 0.f;
	const FBox Box = GetPartBox(Piece.Part);       // for hood_l, board_l and other `Other` parts: the box of that piece
	for (const FBCDent& D : GetVehicle()->GetDents())
	{
		const double Gap = FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(FVector(D.X, D.Y, D.Z)));
		Hurt += D.Depth * FMath::Clamp(1.0 - Gap / FMath::Max<double>(D.Radius, 25.0), 0.0, 1.0);
	}
	return Hurt >= 22.f ? 2 : Hurt >= 9.f ? 1 : 0;
}
```
  Then `SetStaticMesh(Damage->FindPart(<part>_d<step>)->Mesh)`; no such part means keep the old mesh. A step never goes back until `Repair`. Take the box of the *whole* part, not of the swapped mesh. Where a part has a ruined mesh, halve the shader dents (`Slot::Dents`) of that piece, or the same blow counts twice. `hood`, `hood_l`, `hood_r` always share one step, the highest.
- [x] **Bumpers** have two ways to be hurt: `_d1` bent at the left end, `_d1r` at the right. Take the side of the deepest dent.
- [x] **Glass.** The importer splits glass from solid: `glass_front_d1_glass` is the pane, `glass_front_d1` its cracks; `_d2_glass` and `_d2` are the splinters left in the frame. State 1: swap the pane and add a component for the cracks. State 2: today the pane is hidden; swap to the splinters instead, without collision, and keep `GlassGone` for bullets and sight. The same rule for every `<part>_glass`: where `<part>_d<n>_glass` does not exist, hide it.
- [x] **Lamps**: `LampsOut` bit set means `lamp_l_d1` / `tail_l_d1` (broken lens, bulb dark); step 2 from dents means `lamp_l_d2` (crushed, hanging). On our trucks the bucket belongs to `body`: there the lamp parts are only glass, and `body_d2` always goes with `lamp_*_d2`.
- [x] **Wheels**: flat and below 0.5 m/s: `wheel_*_d1`, with `WheelSpin` set to 0, because its flat place points down. Flat and rolling: `wheel_*_d1r`. Both stand 3 cm above the rim, so replace the factor 0.82 by `(rim + 3 cm) / radius` (0.75 on the Fords). `_d2` (bent, spokes gone, tyre off the bead) for a wheel whose fender has step 2 and which is flat.
- [x] **Boiled over**: when `Heat` has been above 0.94, show `stain_boil` (on the body), `hood_l_boil` and `hood_r_boil` (children of the hood halves) as extra components, until water is filled in and the car is washed (`Dirt` 0). They are cut from the undamaged shell: hide them when the body or the hood has step 2.
- [x] **Bullet holes** (`RefreshHoles`): replace the engine plane by a mesh of `DA_bullet_holes`, chosen by `(X*7 + Y*13 + Z*29)`: `hole_entry_a..d` metal, `hole_pellet_a/b` below 1 cm, `hole_graze_a/b` when the shot met the sheet at less than 20 degrees (its Y axis in Unreal along the shot), `hole_wood_*`, `hole_tyre_*`, `hole_glass_a..c`. The key of `HoleMeshes` becomes part and mesh. They are true size: scale only by `Size / 1.9 cm`, 0.8 to 1.4, and do not multiply by 3.2 or 13. +Z is outwards. Raise `MaxHoles` from 48 to 128: the death car had more than a hundred.
- [x] **Exit holes**: where a rifle or automatic round leaves the far side of the car (`TakeBullet` already follows it to the seats), add a hole there with a bit for "exit": `hole_exit_a..c`. The torn petals stand up to 2 cm out. `FBCBulletHole.Part` has three bits free for the kind.
- [x] **Distance**: under 40 m everything; 40 to 80 m hide `interior`, `engine`, `steering_wheel` and holes; 80 m `_far1`, 160 m `_far2`, 300 m `_far3`, with one tenth of slack. A car with doors open, parts missing, step 2 or fire keeps its real parts to 160 m. Nanite already saves triangles: the gain is about 30 components and 90 material sections less for each distant car, and memory.
- [x] **Burnt out**: `Wrecked` and `Burn` at 255: swap the whole model to `<car>_burnt` through `ClearParts` and `BuildFromArt` while the fireball hides it. Its pivots are already lowered onto the rims: put the body on the ground without `WheelLift`. It has no lamps, panes or plate. Parts in `Missing` stay missing.
- [x] Thrown parts (`ThrowPart`) take the mesh they had, so a crumpled fender falls off crumpled. This works by itself once the meshes are swapped.

### What the materials must do (`bc/import_art.py`, `bc/materials.py`)
- [x] **Dirt of a place**: the catalog row has `dirt`; import it as `masks` and give it to `CarPaint` and `Surface` of vehicles, read with **UV1**. `amount = smoothstep(0, mud ? 0.42 : 0.85, dot(tex, place) * (0.3 + 0.95 * Dirt) - 0.1 + fine noise)`. `Dirt` stays the existing channel; `place` is one more number of custom data (slots 34 and 35 are free): 0 red mud, 1 white dust, 2 bayou, 3 winter, taken from the region and season in which the dirt was collected. Colours, linear, dark to light: red (.235 .072 .030) (.33 .125 .062); dust (.40 .335 .25) (.55 .475 .37); bayou (.040 .034 .024) (.115 .098 .070); winter (.12 .108 .092) (.31 .29 .26). Mud is thick: also bend the normal.
- [x] `bend_art` skips `_wheel_`; let it also skip `_burnt`, `_far` and `bullet_holes`.
- [x] `catalog_cars.json` writes `SourceArt/vehicles/x.glb` and `paint_mask`, but the importer looks for `vehicles/x.glb` and `mask`: rows of the ten cars are not found, so they lose their mean paint colour. The rows of `_lite` and `_far` are right.

## Vehicles after round eleven
- [x] (The step has run since; it runs again with every list.) Build computer: run `bc/ai.py` again. `wagon` left the motor traffic, and the old population asset still has it.
- [x] `drive_high` is played for drivers whose hips are 112 cm or more above the ground (`BCHighSeat`: `mack_ac`, tractor, `wagon`); not compiled. Import the clip from `art-clips`, then run `characters` and `bc/ai.py`.
- [x] BCAI: the bus in traffic had its box 170 cm too far forward. `FBCTrafficModel::Base` now holds the middle of each car; `bc/ai.py` fills it from the model.
- [x] BCAI: traffic sees real vehicles in their true length, width and heading (`IBCAIVehicle::GetFootprint`) and goes round a standing one when the other lane is free: an empty car at once, a player at the wheel after 5 s, a computer after 12 s, one across the road after 25 s, never where a road is closed. To test: a car left at the kerb and in the lane, a bus, a truck across, a roadblock.
- [x] (One mesh a person works, with the corrections of 23:08 UTC.) Build computer, once the present import of townspeople is through: take the new scripts, run `characters` (each townsperson becomes one mesh), then `bc/ai.py`. Try it first with two or three people in `SourceArt/characters`. What to look for: `people.md`, "One mesh in the game". Then the test "off: people" of `performance.md` again.

## After the first pictures of Grapevine, 30 December 2026, 20:40 UTC
New ground, lots, houses, names and brand placements: `Content/Data/World`, `buildings.json`, `building_names.json` and `brand_placements.json` belong together. The maps have to be built again (`Scripts/world.sh`, step `slice`). Nothing of it has been seen in the engine.
- **The grey boxes in the street are parked cars, the grey pillars people**: `StandInCar` and `StandInMesh` of `BCAISettings`, a cube and a cylinder, used when `DA_Population` has no model. The step `ai` (after `vehicles` and `characters`) puts the real ones there. They do not come from the map.
- **The pictures show `L_Grapevine`, which had no street furniture at all**: `populate` left it out for a list of lots. Done now.
- [x] **Brands art**: the missing mailboxes and shop names are drawn (`SourceArt/brands/signs`), placements made again, nothing undrawn. The `@ all` names were reworded so that each says its trade.

## Performance engineer, 30 December, 22:00 UTC: for the whole map
- BCMissions: nothing.

## Falling through the ground (for the owner of BCCharacter)
- [x] Done, not compiled: `ABCCharacter::WatchFooting` uses `BCGroundRescue`, `ABCOnlineGameMode::WatchGround` is gone, cars keep theirs (it also moves everybody who sits in them). A car that somebody enters stays put until there is ground under it. Same log line. What was wrong: `ABCCharacter::IsUnderGround` looks 30 m down for something solid. The slices have a safety floor (`Floor_below` in `bc/slice.py`) 6 m under the lowest ground of the map, 19 m under the café in `L_WestDallas`: so there it always says "all is well", and whoever falls through the ground dies on that floor. `BCGroundRescue::IsLost` in BCCore compares with the height of the land instead; please use it in `WatchFooting`. Until then `ABCOnlineGameMode::WatchGround` (people) and `ABCVehicle::WatchGround` (cars) put them back on the nearest road. Log: `Fell through the ground:`.

