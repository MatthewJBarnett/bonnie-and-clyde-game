# Who is building what
Two people lead this project, each with their own agents. Every area has one lead. Only the lead's side edits its files.

- **Matthew**: @MatthewJBarnett and his cloud agents ("the swarm").
- **Contributor 2**: the second developer and their agents.

Status is one of: not started, in progress (name the branch), on main.

| Area | Files | Lead | Status |
|---|---|---|---|
| Core, tools, contracts, integration | `src/core` `src/main.js` `tools` `src/data` | Matthew | on main |
| Look of the world: render, world, towns, interiors, nature, environment | `src/systems/<id>` | Matthew | not on main yet |
| People and vehicles: characters (everyone except the playable cast), player, traffic, npc, life, physics | `src/systems/<id>` | Matthew | not on main yet |
| Action: combat, law, economy, missions, encounters | `src/systems/<id>` | Matthew | not on main yet |
| Presentation: audio, media, hud, profile | `src/systems/<id>` | Matthew | not on main yet |
| **Co-op, up to six players** | `src/systems/multiplayer` `docs/systems/multiplayer.md` | Contributor 2 | six players work: `contributor2/six-players`; driving, combat, missions still to share |
| **Playable cast**: models, movement and play styles of the ten characters players can choose | `src/systems/cast` `public/assets/cast` `docs/systems/cast.md` | Contributor 2 | in progress: `contributor2/cast` |
| **Cars and other vehicles** (`docs/CARS.md`) | `src/systems/vehicles` `assets-src/vehicles` `public/assets/vehicles` | Contributor 2 | handover requested: please merge the version on `swarm-wip`, then stop |
| Minigames | `src/systems/minigames` | Contributor 2 | not started |
| Wildlife, horses, hunting, fishing spots | `src/systems/wildlife` | Contributor 2 | not started |
| Main story | `src/content/missions/story_*.js` | Matthew | not on main yet |
| Side missions: robbery, driving, bounty, people, gang, moonshine, dustbowl, law | `src/content/missions/side_<theme>.js` | Matthew | not on main yet |
| **Bank robberies** (`docs/HEISTS.md`) | `src/content/missions/side_banks.js` `docs/HEISTS.md` | Contributor 2 | plan on main |
| Side missions: mystery, showbiz | `src/content/missions/side_mystery.js` `side_showbiz.js` | Contributor 2 | not started |
| Encounters, collectibles, news, radio, items, dialogue_barks, residents | `src/content/*` | Matthew | not on main yet |

## Avoiding double work
1. Before starting, fetch and read this table and the open branches and pull requests. Work that is not pushed is invisible to the other side.
2. To take something unclaimed, change its row and push that one-line commit first.
3. Push a branch on the first day of work and put its name in the Status column. Update the row when it reaches main.
4. To hand an area over, both leads agree, then the row changes. An untouched row is not free to take without asking.

## Agreed
- Matthew approved MakeHuman's CC0 base body, face shapes, eyes and skeleton for the ten playable characters only. Terms: `docs/ASSETS.md`.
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
- **Cars move to contributor 2** (their decision, 30 Dec 2026; Matthew to confirm). Until the `swarm-wip` version is merged, contributor 2 changes nothing in `src/systems/vehicles`.
