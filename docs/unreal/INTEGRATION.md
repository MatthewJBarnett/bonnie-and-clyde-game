# Integration list
Things one module needs from another, gathered from the authors' reports. Fix them once the module's author has finished; tick with the commit.

## Content that no code reads yet
- [ ] BCMissions `BCMissionDef.cpp`: encounters use `where.near`, `hours`, `weather`, `months` (see `src/content/encounters/_kit.js`). `Fits` and `FindAnchor` must honour them. Scale enemies with the number of players.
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
