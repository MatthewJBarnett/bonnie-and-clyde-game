# Integration list
Things one module needs from another, gathered from the authors' reports. Fix them once the module's author has finished; tick with the commit.

## Content that no code reads yet
- [x] BCMissions `BCMissionDef.cpp`: encounters use `where.near`, `hours`, `weather`, `months` (see `src/content/encounters/_kit.js`). `Fits` and `FindAnchor` must honour them. Scale enemies with the number of players.
- [x] BCMissions `ReadLines`, `QueueLines`: read the third item of a line, `crew.text`, `requires.cast` and `setup.limp` ("Any crew" in `docs/ARCHITECTURE.md`). Port `crewLine` from `_story_kit.js`; resolve on the server, once per line, so that all players hear the same. Until then Clyde and Bonnie speak in every party.
- [x] BCMissions, BCInteraction: quest items from `items.json` (`pickups` list) must not go into pockets. Give a reward for completing a collectible set.
- [x] BCEconomy: read `items.json` and `shops.json` as in `docs/unreal/content-items.md`.
- [x] BCAI `BCBarks.cpp`: read `base` and `when` so that `gossip.dallas` and other suffixed events speak; add the `clerk` role; speak the ten playable characters' lines. **Players speak through `BCCrewVoice`.**
- [ ] BCAudio, BCUI, BCLife: radio schedule and newspapers from `radio.json`, `news.json`; several papers per town. Rules at the top of each `_kit.js`.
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
- [ ] BCOnline implements `IBCVoiceTransport`. BCLaw: `GunSound` empty, drop `Law.Shot` where officers use `UBCCombatComponent`. BCMissions: `Speak` with the line's text.
**Online** (finished)
- [ ] `IBCSaveable` in Environment, Interaction and Minigames if they keep state.
**UI** (running): colour slot and waypoint survive a reconnect; ignore clearing an empty waypoint.
**Environment** (running): keep `RT_Shelter`, every master material reads it.
**Art**: textures as PNG or JPEG, not WebP.

## Third batch, 08:45 UTC: Interaction, Economy, UI, Missions finished
- [ ] BCWorldGen: doors through `IBCDoorInterface`, opening safes. BCCombat: planted dynamite raises `BC.Event.Combat.Explosion`. `build_all.py`: drop steps without a script (`economy`).
- [ ] BCMinigames and BCInteraction both read Interact: poker, pool and piano need one prompt.
- [ ] BCEconomy still lacks: mob visits, hideout raids, dated events, recipes, causes, food spoiling, four upgrades; a running robbery, the shared plan and a paid bribe are not saved.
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
- [ ] BCLaw and BCCharacter treat `IsHidden()` as out of sight, or hiding fails. BCLaw raises `BC.Event.Law.Arrested` or `Jailed`.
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
- BCLaw: `IsHidden()` is out of sight in BCAI's `CanSee`; the law must ask it, or `IsHidden`, everywhere it looks by itself. Raise `Law.Arrested`, `Law.Jailed`.
- BCEnvironment: save the weather (`IBCSaveable`, second network round 21).
- BCWorldGen: component tags `BCBreak.*` on windows and crates; `NavMeshBoundsVolume` over the map; rails and stations in `network.json`.
- Missions data: chapters need `requires.afterDay`, or "until there is news" has nothing to wait for and the journal shows no days.
- BCAudio: radio programmes from `radio.json`. BCOnline: `IBCVoiceTransport`. Epic Online Services and voice stay off until two players have run.
- BCEconomy: mob visits, hideout raids, dated events, recipes, causes, spoiling, four upgrades; saving a running robbery.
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
