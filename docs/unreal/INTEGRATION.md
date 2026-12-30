# Integration list
Things one module needs from another, gathered from the authors' reports. Fix them once the module's author has finished; tick with the commit.

## Content that no code reads yet
- [x] BCMissions `BCMissionDef.cpp`: encounters use `where.near`, `hours`, `weather`, `months` (see `src/content/encounters/_kit.js`). `Fits` and `FindAnchor` must honour them. Scale enemies with the number of players.
- [x] BCMissions `ReadLines`, `QueueLines`: read the third item of a line, `crew.text`, `requires.cast` and `setup.limp` ("Any crew" in `docs/ARCHITECTURE.md`). Port `crewLine` from `_story_kit.js`; resolve on the server, once per line, so that all players hear the same. Until then Clyde and Bonnie speak in every party.
- [x] BCMissions, BCInteraction: quest items from `items.json` (`pickups` list) must not go into pockets. Give a reward for completing a collectible set.
- [x] BCEconomy: read `items.json` and `shops.json` as in `docs/unreal/content-items.md`.
- [x] BCAI `BCBarks.cpp`: read `base` and `when` so that `gossip.dallas` and other suffixed events speak; add the `clerk` role; speak the ten playable characters' lines. **Players speak through `BCCrewVoice`.**
- [ ] (Radio done, see `audio.md`; several papers per town are in BCLife.) BCAudio, BCUI, BCLife: radio schedule and newspapers from `radio.json`, `news.json`; several papers per town. Rules at the top of each `_kit.js`.
- [x] BCLife: `docs/unreal/life-review.md`. Implement `SetItemAccess` (added to the interface with an empty default): favours use the economy's pockets. **Not needed: BCLife asks the economy itself.**

## Network
- [x] `docs/unreal/network-review.md`: every finding not marked fixed (BCCombat and BCCharacter are done).
- [x] BCOnline: `IsReturningPlayer` through `IBCPartyInterface::IsHeld`; close stale connections.

## Between modules
- [ ] BCWorldGen: component tags `BCBreak.Window`, `.Door`, `.Crate`, `.Wall`. BCInteraction doors must break through combat.
- [x] BCEnvironment calls `SetWeather(wetness, wind)` in BCCombat. BCAudio: sounds for `BC.Event.CombatFX.*`.
- [x] BCVehicles: seat attach and car relevancy (review 4, 8); the driver's character stays owned by its player controller.
- [x] BCLaw: lock movement through `SetMovementLocked` (review 3).
- [x] Art scripts read `BC_FONTS`. Characters are invisible until a model exists: use a stand-in body. **Stand-in body: `UBCStandInBody`.**

## Second batch, 30 December 2026, 08:25 UTC
**Core and config** (author finished)
- [x] `DefaultEngine.ini`: navigation only around invokers, dynamic navmesh. Always cook `/Game/Generated/Vehicles` and `/Game/Generated/Art`.
- [ ] Voice lines and game mode for BCOnline (`docs/unreal/online.md`), `OnlineSubsystemEOS` plugin (must not break a computer without EOS ids). `Config/UserEngine.ini` in `.gitignore`.
- [x] The default map stays the sandbox until BC_World is built.
**Character** (finished)
- [x] `ReconnectSeconds=60`. "Floor It" calls `Boost` on the vehicle. Use the core's masters `M_BC_Skin`, `Eye`, `Cloth`, `Hair*` instead of own ones in `characters.py`. Clips `enter_car_l/r`, `exit_car_l/r`, `hotwire`. **Except: `characters.py` still makes its own masters.**
**Vehicles** (finished)
- [x] BCAudio plays engines from `GetReadout`, `VehicleFX` events and the AI's `GetTraffic`. BCInteraction: train cab prompt (`RequestTrain`), fuel, water, repair. BCWorldGen: `network.json` with rail and stations. **Fuel and repair are services of the economy.**
**AI** (finished)
- [ ] World: `NavMeshBoundsVolume` over the map. Art: `DA_Body_<look>`, hats, clips. Economy: `BC.Event.Economy.Split`. UI: orders through `ABCPopulationBubble`. Audio: expose whether a person is female.
**Audio** (finished)
- [ ] (Transport done, behind `BC_ENGINE_VOICE`, off.) BCOnline implements `IBCVoiceTransport`. BCLaw: `GunSound` empty, drop `Law.Shot` where officers use `UBCCombatComponent`. BCMissions: `Speak` with the line's text.
**Online** (finished)
- [ ] `IBCSaveable` in Environment, Interaction and Minigames if they keep state.
**UI** (running): colour slot and waypoint survive a reconnect; ignore clearing an empty waypoint.
**Environment** (running): keep `RT_Shelter`, every master material reads it.
**Art**: textures as PNG or JPEG, not WebP.

## Third batch, 08:45 UTC: Interaction, Economy, UI, Missions finished
- [ ] BCWorldGen: doors through `IBCDoorInterface`, opening safes. BCCombat: planted dynamite raises `BC.Event.Combat.Explosion`. `build_all.py`: drop steps without a script (`economy`).
- [ ] BCMinigames and BCInteraction both read Interact: poker, pool and piano need one prompt.
- [ ] BCEconomy still lacks: mob visits, food spoiling. Raids, recipes, saved plan, bribe and running robbery are done.
- [ ] BCUI: BCCharacter reads `camera.*` and `input.*` settings and must not fight CommonUI over the input mode; `input.aim_assist` and `access.flash` in BCCombat and BCEnvironment; `input.interact_tap` in BCInteraction. BCLaw sends officer lines as text, not `FName`.
- [x] BCMissions: read "Any crew" lines (`crewLine`); set `priceFactor`; looks for the gang and Hamer in BCAI. **Looks for the gang and Hamer are art.**

## Fourth batch, 08:55 UTC: Minigames finished (12 games)
- [ ] BCCombat raises `BC.Event.Combat.Shot` and `OnCombatAction(Fire)`, or shooting gallery targets never fall. BCOnline saves weapons after the gallery returns them.
- [ ] BCCharacter: seats on a session actor. BCWorldGen: an empty table under live poker.
- [x] BCUI or BCInteraction: a way to start fishing, photography, saxophone, poems and dice. **Pause page.**
- [x] BCVehicles: `HotWireSeconds` about 14; at 6.5 the car starts by itself before the player has done it.

## Fifth batch, 09:06 UTC: Buildings and interiors finished (1,708 buildings, 1,153 enterable)
- [ ] Terrain: after any change to `lots.json` run `world_buildings_check.py --write`.
- [ ] Economy, Interaction: safes and registers are static models with markers; opening them needs actors.
- [ ] Art: lamps, side tables, stoves, fences and poles are still boxes, `python3 world_buildings_pieces.py` lists them.
- [ ] Performance: about 0.9 million instances, unmeasured on the build computer.

## Sixth batch, 09:10 UTC: Life finished
- [x] BCLaw and BCCharacter treat `IsHidden()` as out of sight, or hiding fails. BCLaw raises `BC.Event.Law.Arrested` or `Jailed`.
- [x] BCAI: a soft command, so that people under orders still react to gunfire. Events for unused stories: `train_robbery`, `sighting`, `reward`, `gang_member_lost`. **`train_robbery` stays unused: no train can be robbed outside missions.**
- [ ] Art: `tools/blender.sh assets-src/life/build.py` (wreath, reward bill, lamp) has never run.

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
- BCEnvironment: save the weather (`IBCSaveable`, second network round 21).
- BCWorldGen: component tags `BCBreak.*` on windows and crates; `NavMeshBoundsVolume` over the map; rails and stations in `network.json`.
- Missions data: chapters need `requires.afterDay`, or "until there is news" has nothing to wait for and the journal shows no days.
- Epic Online Services and voice stay off until two players have run.
- BCEconomy: mob visits, spoiling.
- BCInteraction: doors break through BCCombat; safes and registers of the interiors need actors; one prompt where a poker table and a shop overlap.
- BCCharacter: input mode is set by BCCharacter and by CommonUI; watch for a stuck mouse after closing a page. `characters.py`: use the core masters.
- BCVehicles: "Take the wheel" prompt while the driver is away.

## Story missions, 09:50 UTC: nothing new in the format
- [ ] The story uses `onFail` in about twenty places and `failGoto` once (`st_27`, being seen in the vault turns the con into a robbery).
- [ ] AI, Art: `st_04` needs two mules to walk beside or ride. Today it is a run on foot with a prompt at a place, which works without them. The vehicle `wagon` is a station wagon, so the mission no longer uses it.
- [ ] `st_30`: the miners in the lane should stay where they are when a car creeps up, and step aside slowly.

## Seventh batch, 09:38 UTC: Law and furniture finished
- [ ] BCLaw: open items with the slice engineer. `assets-src/law/build.py` (telephone box, barrier, nail board) and `assets-src/life/build.py` have never run.
- [ ] `import_art.py`: furniture GLBs share external textures (`_about` in `SourceArt/furniture/materials.json`): one material per name, multiplied by vertex colour. Doors of safes, cabinets and wardrobes need collision.
- [ ] Art review: vault, teller cage and the final furniture set in Cycles; coats, food and bottles are simple.

## Eighth batch, 09:52 UTC: brands
- [ ] `world_buildings_design.py` still uses its old names; `Content/Data/building_names.json` has 1,379 business names without repeats. The brands team wires it in its last step, together with signs and placements.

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
- [x] **BCVehicles `BCVehicleRoads.cpp`, BCAI `BCLaneGraph.cpp`**: `network.json` is parsed three times at the start (with `BCWorldData.cpp`). One shared reader. Done: `BCReadWorldFile` in `BCWorldFile.h`. `BCWorldData.cpp` should use it too (terrain author).
- [ ] **BCLife, BCCharacter**: nothing urgent. Life bodies appear up to 175 m away; floors of houses are loaded to 200 m, so keep `EmbodyRadius` and `ReleaseRadius` below that.
- [ ] (look director) **`bc/materials.py`, masters `Kit` and `Layered`: colours from the instance** (5,500 components fewer on the whole map; the builder uses it as soon as the switch exists). New function: `def instance_tint(g): slot = g.scalar('TintSlot', 0., 'Instance'); v = None; for i in range(6): share = g.one('OneMinus', g.one('Saturate', g.one('Abs', g.math('Subtract', slot, float(i))))); part = g.math('Multiply', g.node('PerInstanceCustomData', data_index=i, const_default_value=0.), share); v = part if v is None else g.math('Add', v, part)`, then a Custom node `if (V < 0.5) return float3(1,1,1); float c = V - 1.0; float r = floor(c / 65536.0); float g = floor((c - r * 65536.0) / 256.0); float b = c - r * 65536.0 - g * 256.0; return pow(float3(r, g, b) / 255.0, 2.2);`.
  In `kit()`: `Tint=g.switch('InstanceTint', g.switch('InstanceTintAll', white, tint), g.vector('Tint'))` and `TintAll=g.switch('InstanceTint', g.switch('InstanceTintAll', tint, white), g.vector('TintAll'))`. In `layered()`, only for `Layered`: `Tint{i}` = `g.switch('InstanceTint', tint, g.vector(prefix + 'Tint', ...))`. Both masters need the static switch `InstanceTint`, `Kit` also `InstanceTintAll`, both off by default. The builder writes `rrggbb` + 1 as one number.
- [ ] (look director) **`bc/materials.py`: a master for pages of signs**, see "Signs" in `performance.md`: instance numbers 1 to 4 are the place on the page.

- [x] **Cars with players in them** go wherever their riders go: `ABCVehicle::FollowRiders` makes the car an Iris dependent of each player pawn, so 1.5 km is no limit. To test with a guest: a friend drives 3 km away, the guest's map and `BC.Perf.Count` still have the car. If the log says the pawn or car has no net handle when the seat is taken, the car is seen to 1.5 km only.
- [ ] **BCInteraction `BCCarryActors.cpp`, `ABCSeatAnchor`**: the same for a player on a chair, further away than 80 m: they stand there instead of sitting. `AddDependentActor` in the same way, low priority.

For authors who are still working:
- [ ] **BCWorldGen `BCFoliageManager.cpp`, `UpdateCollision`**: builds every missing tile of every player in one frame, several tiles at once when a car crosses a line. With six cars on the road that is six hitches in one. At most two new tiles a call and player, nearest first; call it every 0.1 s. Keep the first call after a teleport complete.
- [ ] **BCWorldGen terrain, `BCWorldBuilder.cpp` `ConfigurePartition`**: skip the object whose `Name` is `Interior`; `world_buildings.py` sets it to 200 m again right after, so this is only tidiness.
- [ ] **BCWorldGen terrain**: no HLOD layer is assigned anywhere, so towns appear at 800 m on flat land. An instancing HLOD layer for the parts called `Town_shell_*` and `Town_near_*`, with a range of 5 km: Dallas should stand on the horizon.
- [ ] **BCWorldGen `BCWorldData.cpp`**: unpacks 76 MB on the game thread at the start; acceptable behind the loading screen.
- [ ] **BCEnvironment `BCEnvironmentRig.cpp`**: `DrawShelter`: 3500.0 instead of 1800.0, the map reaches 64 m and is drawn twice a second in a car. `DrawFrontVolume`: hide the mesh when `1 - Smooth(0.35, 0.98, Inside)` is below 0.01, it is still marched inside a storm. `DrawFlashes`: shadows of the lightning only from High upwards.
- [ ] **BCEnvironment `DefaultBCEnvironment.ini`**: Ultra is now what an M5 Max must hold at 60. Do not raise it before the flight has been measured.

## The first complete job (`docs/unreal/slice.md`), requests to other owners
- [ ] **Buildings** (performance engineer): the teller cage must not block a line from the customer side at 1.3 m above the floor to the clerk, or `IsAcrossCounter` in BCInteraction has to stay. Keep the marks `work:teller`, `counter`, `safe`, `seat:customer`, `stand:customer`, `guard` and the door kinds `back`, `vault` in every bank: missions look them up by these names.
- [ ] **Buildings**: `world_buildings.populate(None, ids)` with a list of lots is used by `slice.py`. Please keep it working for a map without World Partition.
- [ ] **Terrain**: `slice.py` lays decks where a road of `network.json` is more than half a metre above `height.bcz`. If the real map gets bridge meshes, tell `slice.py` their names.
- [ ] **Environment**: rig, sun and sky must appear on `/Game/Generated/Slice/` too; it is not a test map (`BCTestMap::Is` is false there, `IsSlice` true).
- [ ] **Art**: a hay wagon that can be towed or driven; `wagon` is a station wagon.

## Friendly fire, 10:15 UTC
- [x] (Done: switch on the crew page for the host, saved as `combat`. Shot by a friend: down, revivable by anybody, cannot be hit again. Missions count neither the hit nor the death; the law already ignored outlaws hurting each other; a mission fails only when nobody of it can stand.) Slice engineer, BCUI and BCOnline: friends can shoot each other now, on by default. Please give the host a switch in the game settings (`IBCCombatWorldInterface::SetFriendlyFire`), saved with the game, and make sure that being shot by a friend ends in being down and revivable, that no mission counts it as murder of a civilian, and that a friend's death never locks a mission.

## Booking, for the engineer of the Legend
- [ ] `BCLawBooking.cpp` calls `IBCWordInterface::Book` once per arrest and reads `OfficeAt`, `OfficeNames` and `GetFile` for the question and the cell. All of it does nothing while the component is missing. Please give `FBCWordNote::Who` and `Place` for reports; the question is made of them.
- [ ] What was taken lies as a sack in the station (`FBCBagContents::Source` = the station). If the record should follow it, listen to `BC.Event.Interaction.BagTaken` with that name.

## Animation finished, 10:36 UTC
- [ ] Build computer: `tools/blender.sh assets-src/cast/anim.py build`, then the test list in `docs/unreal/character.md` (import, gun in the hand, cars with two players, a downed player dragged while somebody joins).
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
- [ ] `SetPriceFactor` has one value per place, and missions use it. `SetPriceFactor(Place, Source, Factor)`, multiplied, would let me drop the list `priceHeld` in `web.js`.
- [x] `BC.Event.Ripple.Told` (instigator, position): somebody has confessed to a stranger's face. Let the word begin there.
- [x] (A second person killed in the same place within an hour and a half is another name in the same deed: `OnDeed(Id, false)`.) Record: write a killed stranger with an empty `Victim` and one name in `Dead` each, a robbed place with its `Cents` in the first call of `OnDeed`, and officers as `OfficerKilled`. That is what `BCRippleSubsystem::OnRecord` reads.
**Whoever compiles**
- [ ] New in BCLife: `BCRippleWeb`, `BCRippleData`, `BCRippleSubsystem`, `BCRippleStateComponent`, `BCRippleDev`; tags in `Config/Tags/ripple.ini`; no change to Build.cs, module start or ini files. Then `BC.Ripples test 60`.

## Legend: word gets round (`docs/LEGEND.md`), 30 December 2026
Works in part without all of this. Each item removes a place where somebody still knows something without having learned it, or lets the legend be seen. Headers: `Interfaces/BCWordInterface.h`, `Interfaces/BCLegendInterface.h`; a null `Get` means: as today.
**Slice engineer**
- [x] BCEconomy, `BCRobberySubsystem.cpp`: people behind a counter know a name (`GetNerves`, only at a hold-up without a mask).
- [x] BCEconomy, `PlanRaid`: only a house that is on paper at the local office is raided, then three times as likely.
- [x] BCEconomy: refusals and prices by stars ask `IsKnownHere` first; the wardrobe does not ask at all.
- [ ] **BCMissions `SendMood`, `GetFame`, `GetSympathy`**: there are three numbers for the same thing. `SendMood` overwrites the mood that BCLaw sets from the legend. When `IBCLegendInterface::Get(this)` is there, send `GetPublicMood` instead; keep `Fame` and `Sympathy` only as conditions of missions.
- [x] The search circle shows only in a car or with an officer within 200 m (`BCLawView.cpp`). The journal's button on `legend_look` says "Look again".
- [ ] **BCUI**: posters from `GetPosterText`; cards in windows from `GetSignText`. The pins of a file come as markers `word_pin_*`.
- [x] Singers, saxophone and piano players among the residents give a verse of `GetBallad` (`StepSingers`); the radio reads one when it has little news (`BCAudioRadio.cpp`).
- [ ] **BCAudio**: a melody under the ballad; `GetRhyme` as voices behind a fence near houses by day. The dispatcher's lines reach only people in a car or near a policeman.
- [ ] **BCLaw, booking**: `Book` puts photograph and prints on that desk; they leave with the mail at 8:00. Freeing somebody before that and taking them (`take` on the desk) keeps the face out of the papers. If the building burns (`ChangePlace(Burn)`), the file burns too: done in BCLife.
**Performance engineer, BCAI**
- [x] (Also `GetOutlawName`: "that stranger" where the town has not heard.) **`BCPerceptionSubsystem.cpp`, `UpdateRecognition`**: replace `Known` by `const IBCWordInterface* Word = IBCWordInterface::Get(this); const IBCLegendInterface* Legend = IBCLegendInterface::Get(this); const FName CastId = Cast<IBCCharacterInterface>(Player.Character) ? Cast<IBCCharacterInterface>(Player.Character)->GetCastId() : NAME_None; const float Known = !Word || !Legend ? OldKnown : Word->TownKnows(Word->TownAt(Player.Position), CastId) ? FMath::Clamp(0.05f + 0.8f * Legend->GetFaceKnown(CastId), 0.f, 1.f) : 0.f;`. Passers-by recognise people today in towns that have never heard of them.
- [x] (`OfficeKnows`, or `SawCrimeOf`: he watched it.) **`BCBrainCombat.cpp`, two uses of `GetHeat(...) >= 1`**: a policeman of the street attacks whoever has stars anywhere. Ask also `Word->OfficeStars(Word->OfficeAt(Person->GetActorLocation()), CastId) > 0.f`, or that he saw it himself.
- [ ] A courier is an ordinary police driver (`SpawnDrivenVehicle("ford_police")`, `DriveTo`). He should stop for a car across the road and give up at gunpoint; then the paper does not arrive.
**BCCombat**
- [x] Essential residents have 1000 health while they have a body and are knocked out once they have lost 70; nothing hurts them while they lie there. Done in BCLife, BCCombat unchanged.
**Animation engineer, art**
- [ ] A file and a small black notebook as props; reading at a desk; writing at a counter. The figures of One Last Look are stand-in bodies.
**Whoever compiles**
- [ ] New in BCLife: `BCRecordComponent`, `BCLegendBook`, `BCWord`, `BCLegend`, `BCLegendStateComponent`, `BCLegendPlayerComponent`, `BCLegendLook`, `BCLegendDev`, three tags in `life.ini`, two services in `BCLifeModule.cpp`. New virtuals in `BCLawInterface.h`: `HearRumour`, `Misdirect`. BCCore, BCLife and BCLaw belong together: take all three or none, and `Content/Data/legend.json`.
**Open in BCLife**
- [ ] `SetPriceFactor(Place, Source, Factor)` for Ripples.


## Portrait stage, 11:35 UTC
- [ ] `look.portraits`: `ABCGameMode::RequestCast` silently takes a cast member for unknown ids; the hat id `none` is Unreal's empty name, so `UBCAppearanceComponent` puts on the default hat. Use another word, for example `bare`, for no hat.

## Surfaces and signs, 10:50 UTC
- 101 surfaces at 4096 and 30 decals are made (`assets-src/materials/build.py 4096 all`, render job 5). Weak: bark, pine most; large stains repeat over big areas.
- [ ] Signs: `world_buildings_design.py` and `world_buildings_pieces.py` read `building_names.json` and `signs.json` (last step of the brands team).
- [ ] Posters and labels are lettered with downloaded open fonts (`assets-src/brands/print_fonts`), against the rule that everything is made by us. Matthew has been asked. They are not on `main`.

## Ripples, second round: less money about, and nobody twice
- [ ] **BCEconomy `BCRobberySubsystem.cpp`, `Start`** (needed: without it six players earn half as much again): multiply `Rich` by what people still keep there. `const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this); const float Kept = Ripples ? Ripples->GetTakeFactor(PlaceId) : 1.f;`, before the minimum that missions ask for, which stays as it is.
- [ ] **BCLife `WriteDown`**: before a stranger gets a name from the list, ask once for each dead person: `FString Work; if (Ripples && !Somebody && Ripples->NameVictim(Fact.Position, Name, Work))`. Not when the person already has a name that others know (a mind, a mission). From the first call on, only a family whose name is in `Dead` grieves; until then a family is chosen by itself, and the record calls the same man something else.
- [ ] **Minds**: `FCore::StandIn(Dead, NewId, ...)` with `NewId = FBCStandIn::Id`, called on `OnRipplesChanged` for everybody with `bHere`. Strangers of your own (`new_<n>`) are other people and never take a resident's counter. Crimes of minds: `ReportRipple` with `bOthers = true`, `Kind` rob, bank or kill.
- [ ] **BCAI crowd**: `GetMood(where)` every few seconds: at `Blood` 1 a third of the usual people after dark, in pairs, none alone; at `Care` 1 nobody counts money in the street.
- [ ] **BCEconomy, counters** (nice to have): with `GetTakeFactor` below 0.55 the keeper pays at most $10 in cash for goods.
