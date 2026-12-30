# Who is building what
Two people lead this project, each with their own agents. Every area has one lead. Only the lead's side edits its files.

- **Matthew**: @MatthewJBarnett and his cloud agents ("the swarm").
- **Contributor 2**: the second developer and their agents.

Status is one of: not started, in progress (name the branch), on main.

| Area | Files | Lead | Status |
|---|---|---|---|
| Core, tools, contracts, integration | `src/core` `src/main.js` `tools` `src/data` | Matthew | on main |
| Look of the world: render, world, towns, interiors, nature, environment | `src/systems/<id>` | Matthew | not on main yet |
| People and vehicles: characters (everyone except the playable cast), player, vehicles, traffic, npc, life, physics | `src/systems/<id>` | Matthew | not on main yet |
| Action: combat, law, economy, missions, encounters | `src/systems/<id>` | Matthew | not on main yet |
| Presentation: audio, media, hud, profile | `src/systems/<id>` | Matthew | not on main yet |
| **Co-op, up to six players** | `src/systems/multiplayer` `docs/systems/multiplayer.md` | Contributor 2 | two-player version on main; growing to six |
| **Playable cast**: models, movement and play styles of the ten characters players can choose | `src/systems/cast` `public/assets/cast` `docs/systems/cast.md` | Contributor 2 | in progress: `contributor2/cast` |
| Minigames | `src/systems/minigames` | Contributor 2 | not started |
| Wildlife, horses, hunting, fishing spots | `src/systems/wildlife` | Contributor 2 | not started |
| Main story | `src/content/missions/story_*.js` | Matthew | not on main yet |
| Side missions: robbery, driving, bounty, people, gang, moonshine, dustbowl, law | `src/content/missions/side_<theme>.js` | Matthew | not on main yet |
| Side missions: mystery, showbiz | `src/content/missions/side_mystery.js` `side_showbiz.js` | Contributor 2 | not started |
| Encounters, collectibles, news, radio, items, dialogue_barks, residents | `src/content/*` | Matthew | not on main yet |

## Avoiding double work
1. Before starting, fetch and read this table and the open branches and pull requests. Work that is not pushed is invisible to the other side.
2. To take something unclaimed, change its row and push that one-line commit first.
3. Push a branch on the first day of work and put its name in the Status column. Update the row when it reaches main.
4. To hand an area over, both leads agree, then the row changes. An untouched row is not free to take without asking.

## Agreed
- The world is one dense 4.4 km map: `docs/WORLD.md`. Fifteen towns became one city and a few small towns.
- Where the contributor 2 rows and the Matthew rows conflict, the contributor 2 claim wins.
- The `cast` split below is accepted. The shared contract is "Playable cast" in `docs/ARCHITECTURE.md`; contributor 2 may correct it.

## Notes and open points
- **Realistic graphics** is a shared goal: the best a browser can manage (`docs/ENGINE_STRATEGY.md`). Matthew has
  lighting, materials, the renderer, the world, vehicles and all other people; contributor 2 has the playable cast and animals. Each model has one owner.
- **Co-op needs small hooks in Matthew's systems**, which are cheapest to add while those systems are being written. They are listed in
  `docs/systems/multiplayer.md`.
- **Co-op is now planned for six players choosing from ten characters**: Clyde, Bonnie, Blanche, Buck, John Dillinger, Pretty Boy Floyd,
  Baby Face Nelson, Machine Gun Kelly, Ma Barker, Stephanie St. Clair. So `player` should not assume exactly one partner.
- **The playable cast touches Matthew's `characters` and `player`.** To avoid building people twice: `cast` provides rigs with the same contract as
  `characters.create`, for these ten only. Matthew keeps townsfolk, lawmen and the player system, and can take the four presets both lists
  share (clyde, bonnie, buck, blanche) from `cast`.
- **Known gap**: the first `player` system was begun before the ten-character plan and handles only Clyde and Bonnie. The swarm will widen it to any
  cast member and any number of partners as soon as that first version is finished.
- **Waiting for Matthew's own decision: one exception to "no outside assets".** Contributor 2 asks to start the ten playable characters from the MakeHuman base
  body, face shapes, eyes and skeleton, which its makers released into the public domain (CC0: `LICENSE.md` section C in github.com/makehumancommunity/makehuman).
  Likenesses, clothes, hair, hats, skin and animation would still be our own work in Blender. Reason: realistic faces and hands are the hardest thing to
  build from nothing. Nothing from MakeHuman is in this repository, and none will be added unless Matthew agrees. If he does, `docs/ASSETS.md`,
  `docs/BLENDER.md` and rule 11 of `docs/ARCHITECTURE.md` need the exception written in.
- **For the tools lead**: `npm run check` crashes on a fresh clone because `tools/check-content.mjs` reads `src/content`, which git drops while empty.
