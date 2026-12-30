# Who is building what

> **Contributor 2, please read first:** on 30 December 2026 Matthew moved the game to **Unreal Engine** and asked **you to take over the Unreal build**, because your computer is ready and his is not.
> Your decisions win. Start with "Who leads the build" in `docs/UNREAL.md`. Browser code is frozen; your six-player version is merged and is the design to rebuild in `BCOnline`.

Two people lead this project, each with their own agents. Every area has one lead. Only the lead's side edits its files, except that contributor 2 may fix any file to make the Unreal project build.

- **Matthew**: @MatthewJBarnett and his cloud agents ("the swarm").
- **Contributor 2**: the second developer and their agents, one on the Unreal computer and one in the cloud (`docs/CONTRIBUTOR2.md`).

Status is one of: not started, in progress (name the branch), on main.

| Area | Files | Lead | Status |
|---|---|---|---|
| **Unreal build and integration** | `unreal/**/BCCore` `BCEditor` `Config` `*.uproject` | Contributor 2 | first version on main, not compiled. The swarm finishes its draft of the import scripts, then hands over |
| Data export, map data | `tools` `src/data` | Matthew | on main |
| World, buildings, interiors, foliage | `BCWorldGen` | Matthew | in progress |
| Combat, AI and traffic, law, economy, missions, life, interaction, UI, audio, environment | matching modules | Matthew | in progress |
| Character system (movement, camera, abilities) | `BCCharacter` except `Cast*` files | Matthew | in progress |
| **Playable cast**: ten characters, models and play styles | `BCCharacter/**/Cast*` `SourceArt/cast` `assets-src/cast` `docs/systems/cast.md` | Contributor 2 | play styles and all ten models on main, first one running in Unreal; car clips and idles made |
| **Multiplayer**: hosting, joining, reconnecting, network testing of every module | `BCOnline` `docs/systems/multiplayer.md` | Contributor 2 | six players work in the browser version; the swarm is writing a first Unreal draft to hand over. Aim to keep its host takeover: another player continues the game if the host leaves |
| **Cars and other vehicles** (`docs/CARS.md`) | `BCVehicles` `assets-src/vehicles` `SourceArt/vehicles` | Contributor 2 | handover: the swarm is finishing a first Unreal version and the 1930s models, then stops. The ten new 1920s models are made (`assets-src/vehicles/c2_1920s.py`), not yet baked or tried in Unreal; contributor 2 takes the rest when it lands |
| Bank robberies | `src/content/missions/side_banks.js` `docs/HEISTS.md` | Contributor 2 | all six written, not played yet |
| Minigames | `BCMinigames` | Contributor 2 | the swarm is writing a first draft to hand over |
| Animals, hunting, fishing | `BCAI/**/Animal*` `SourceArt/animals` | Contributor 2 | not started |
| Art: weapons, buildings, furniture, nature, props, rail, townspeople | `assets-src/<area>` `SourceArt/<area>` | Matthew | in progress |
| Main story, side missions, residents, encounters, other content | `src/content` | Matthew | in progress |
| Side missions: mystery, showbiz | `src/content/missions/side_mystery.js` `side_showbiz.js` | Contributor 2 | first drafts on main, 11 missions each, written by the swarm; contributor 2 takes them from here |

## Avoiding double work
1. Before starting, fetch and read this table and the open branches and pull requests. Work that is not pushed is invisible to the other side.
2. To take something unclaimed, change its row and push that one-line commit first.
3. Push a branch on the first day of work and put its name in the Status column. Update the row when it reaches main.
4. Contributor 2 may take any area by changing its row. The swarm then stops work there.

## Agreed
- **Contributor 2 does not need Matthew's approval for anything in this project** (Matthew, 30 December 2026): design, engine, assets, ownership, merging to `main`. Older notes that say "both leads agree" or "unless Matthew approves" no longer hold them back.
- **The game moved to Unreal Engine 5.8** (Matthew, 30 December 2026). Priorities: graphics realism, then seamless multiplayer. See `docs/UNREAL.md`. Notes below that mention `src/systems` describe the frozen browser version.
- MakeHuman's CC0 base body, face shapes, eyes and skeleton may be used for all people in the game: the ten playable characters (Matthew) and townspeople, police and everyone else (contributor 2, 30 December 2026). Terms: `docs/ASSETS.md`.
- The world is one dense 4.4 km map: `docs/WORLD.md`. Fifteen towns became one city and a few small towns.
- Where the contributor 2 rows and the Matthew rows conflict, the contributor 2 claim wins.
- The `cast` split below is accepted. The shared contract is "Playable cast" in `docs/ARCHITECTURE.md`; contributor 2 may correct it.

## Notes and open points
- **Realistic graphics** is a shared goal: the best a browser can manage (`docs/ENGINE_STRATEGY.md`). Matthew has
  lighting, materials, the renderer, the world and all other people; contributor 2 has the playable cast, vehicles and animals. Each model has one owner.
- **Co-op needs small hooks in Matthew's systems**, which are cheapest to add while those systems are being written. They are listed in
  `docs/systems/multiplayer.md`.
- **Co-op is now planned for six players choosing from ten characters**: Clyde, Bonnie, Blanche, Buck, John Dillinger, Pretty Boy Floyd,
  Baby Face Nelson, Machine Gun Kelly, Ma Barker, Stephanie St. Clair. So `player` should not assume exactly one partner.
- **The playable cast touches Matthew's `characters` and `player`.** To avoid building people twice: `cast` provides rigs with the same contract as
  `characters.create`, for these ten only. Matthew keeps townsfolk, lawmen and the player system, and can take the four presets both lists
  share (clyde, bonnie, buck, blanche) from `cast`.
- **Known gap**: the first `player` system was begun before the ten-character plan and handles only Clyde and Bonnie. The swarm will widen it to any
  cast member and any number of partners as soon as that first version is finished.
