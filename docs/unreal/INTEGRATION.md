# Integration list
Things one module needs from another, gathered from the authors' reports. Fix them once the module's author has finished; tick with the commit.

## Content that no code reads yet
- [ ] BCMissions `BCMissionDef.cpp`: encounters use `where.near`, `hours`, `weather`, `months` (see `src/content/encounters/_kit.js`). `Fits` and `FindAnchor` must honour them. Scale enemies with the number of players.
- [ ] BCMissions `ReadLines`, `QueueLines`: read the third item of a line, `crew.text`, `requires.cast` and `setup.limp` ("Any crew" in `docs/ARCHITECTURE.md`). Port `crewLine` from `_story_kit.js`; resolve on the server, once per line, so that all players hear the same. Until then Clyde and Bonnie speak in every party.
- [ ] BCMissions, BCInteraction: quest items from `items.json` (`pickups` list) must not go into pockets. Give a reward for completing a collectible set.
- [ ] BCEconomy: read `items.json` and `shops.json` as in `docs/unreal/content-items.md`.
- [ ] BCAI `BCBarks.cpp`: read `base` and `when` so that `gossip.dallas` and other suffixed events speak; add the `clerk` role; speak the ten playable characters' lines.
- [ ] BCAudio, BCUI, BCLife: radio schedule and newspapers from `radio.json`, `news.json`; several papers per town. Rules at the top of each `_kit.js`.
- [ ] BCLife: `docs/unreal/life-review.md`. Implement `SetItemAccess` (added to the interface with an empty default): favours use the economy's pockets.

## Network
- [ ] `docs/unreal/network-review.md`: every finding not marked fixed (BCCombat and BCCharacter are done).
- [ ] BCOnline: `IsReturningPlayer` through `IBCPartyInterface::IsHeld`; close stale connections.

## Between modules
- [ ] BCWorldGen: component tags `BCBreak.Window`, `.Door`, `.Crate`, `.Wall`. BCInteraction doors must break through combat.
- [ ] BCEnvironment calls `SetWeather(wetness, wind)` in BCCombat. BCAudio: sounds for `BC.Event.CombatFX.*`.
- [ ] BCVehicles: seat attach and car relevancy (review 4, 8); the driver's character stays owned by its player controller.
- [ ] BCLaw: lock movement through `SetMovementLocked` (review 3).
- [ ] Art scripts read `BC_FONTS`. Characters are invisible until a model exists: use a stand-in body.

## Second batch, 30 December 2026, 08:25 UTC
**Core and config** (author finished)
- [ ] `DefaultEngine.ini`: navigation only around invokers, dynamic navmesh. Always cook `/Game/Generated/Vehicles` and `/Game/Generated/Art`.
- [ ] Voice lines and game mode for BCOnline (`docs/unreal/online.md`), `OnlineSubsystemEOS` plugin (must not break a computer without EOS ids). `Config/UserEngine.ini` in `.gitignore`.
- [ ] The default map stays the sandbox until BC_World is built.
**Character** (finished)
- [ ] `ReconnectSeconds=60`. "Floor It" calls `Boost` on the vehicle. Use the core's masters `M_BC_Skin`, `Eye`, `Cloth`, `Hair*` instead of own ones in `characters.py`. Clips `enter_car_l/r`, `exit_car_l/r`, `hotwire`.
**Vehicles** (finished)
- [ ] BCAudio plays engines from `GetReadout`, `VehicleFX` events and the AI's `GetTraffic`. BCInteraction: train cab prompt (`RequestTrain`), fuel, water, repair. BCWorldGen: `network.json` with rail and stations.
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
- [ ] BCMissions: read "Any crew" lines (`crewLine`); set `priceFactor`; looks for the gang and Hamer in BCAI.

## Fourth batch, 08:55 UTC: Minigames finished (12 games)
- [ ] BCCombat raises `BC.Event.Combat.Shot` and `OnCombatAction(Fire)`, or shooting gallery targets never fall. BCOnline saves weapons after the gallery returns them.
- [ ] BCCharacter: seats on a session actor. BCWorldGen: an empty table under live poker.
- [ ] BCUI or BCInteraction: a way to start fishing, photography, saxophone, poems and dice.
- [ ] BCVehicles: `HotWireSeconds` about 14; at 6.5 the car starts by itself before the player has done it.

## Fifth batch, 09:06 UTC: Buildings and interiors finished (1,708 buildings, 1,153 enterable)
- [ ] Terrain: after any change to `lots.json` run `world_buildings_check.py --write`.
- [ ] Economy, Interaction: safes and registers are static models with markers; opening them needs actors.
- [ ] Art: lamps, side tables, stoves, fences and poles are still boxes, `python3 world_buildings_pieces.py` lists them.
- [ ] Performance: about 0.9 million instances, unmeasured on the build computer.

## Sixth batch, 09:10 UTC: Life finished
- [ ] BCLaw and BCCharacter treat `IsHidden()` as out of sight, or hiding fails. BCLaw raises `BC.Event.Law.Arrested` or `Jailed`.
- [ ] BCAI: a soft command, so that people under orders still react to gunfire. Events for unused stories: `train_robbery`, `sighting`, `reward`, `gang_member_lost`.
- [ ] Art: `tools/blender.sh assets-src/life/build.py` (wreath, reward bill, lamp) has never run.
