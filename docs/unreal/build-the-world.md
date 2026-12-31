# Build the real map
For the build computer. **The whole map has run there on 31 December 2026: 111 minutes, 43 steps, nothing left out** (land 30.5 min, city 35.1, all 43.7). A step that fails is replaced or left out, and the rest goes on.

## Commands
In `unreal/BonnieClyde`, after the newest code has been compiled (`Scripts/build_mac.sh editor`). Close the editor first. **All of it, in the order that makes the game playable soonest:**

    Scripts/world.sh everything

| # | Stage alone | Makes | Expected time (guess) |
|---|---|---|---|
| 1 | `Scripts/world.sh land` | `BC_World`: the whole ground, 63 km of road, rail, bridges, tunnels, fences, water, plants, sky, six places to start | 30 to 60 min |
| 2 | `Scripts/world.sh city` | West Dallas, the four quarters of Dallas, Grapevine, with their signs. **From here on the game is played on this map** | 20 to 40 min |
| 3 | `Scripts/world.sh all` | country round Dallas, Joplin, Gibsland, Boise City, the rest | 30 to 60 min |
| | `Scripts/world.sh town joplin` | one town by itself | 5 to 10 min |
| | `Scripts/world.sh` | `BC_Grapevine`, 1 square km with everything, for tests | 4 min |

The map is saved after every step. After stage 2 the build writes `Content/Data/world_ready.txt` (not for Git). While that file and the map exist, new games open `BC_World` and `Scripts/package_mac.sh` cooks it; else both take `L_Grapevine`. To go back: `WORLD=0 Scripts/package_mac.sh`, or delete the file. A saved game goes on on the map it was played on.

The map can be packaged between two stages. Use `KEEP_DONE=1 Scripts/world.sh everything` to go on after code or models have changed without repeating what stands.

**Then test the app, 10 minutes, nobody needs to watch:** start the program inside the `.app` with `/Game/Generated/World/BC_World -bcplay -BCWorldTour -log`. It visits two places in every town, every road bridge and a spot in every river, waits for the ground to load, and closes. Look for `TOUR` in its log: `TOUR NO` names a place without ground, and the last line gives the count.

The editor opens a window, works and closes. Leave it visible: the landscape settles only while frames are drawn. Follow it with `tail -f Saved/BCImport/world_report.txt`.

**Stopped, crashed, computer closed?** The same line again. Finished steps are skipped. The script restarts a crashed editor by itself and then takes the next way of that step.

## A new version on a map that stands
Not every step has to run again. This says which, by comparing what each part of the map is made of with the commit the map was built from (two minutes, changes nothing):

    python3 tools/worldgen/changed.py <commit of the finished map> --new-art catalog_places.json

**From `main` at `d38ad1e5` (the map of 111 minutes) to `next`, 31 December: 33 steps again, 10 stay.** Rail, bridges, tunnels, fences, water, plants, horizon, navigation, partition and distant towns stay as they are. The landscape runs once more, because seven new cellars need holes in the ground, and the roads, because 33 roads that simply end stood as a step of up to 20 cm in the air: they now run out into the ground (`python3 tools/worldgen/seams.py --all` lists them). This needs the compiled code of `next`. All fifteen towns and their signs have changed. In this order, editor closed:

1. `Scripts/build_mac.sh editor`
2. `Scripts/world.sh art` (only new models are imported)
3. this line, about 80 minutes by the times of the first run, plus the landscape:

    KEEP_DONE=1 ONLY="landscape,roads,signs joplin,signs dallas_se,signs dallas_ne,signs gibsland,signs dallas_nw,signs dallas_sw,signs boise_city,signs kilgore,signs west_dallas,signs grapevine,signs stringtown,signs country_ne,town joplin,signs country_se,town dallas_se,town dallas_ne,signs country_sw,town dallas_sw,signs country_nw,town country_se,town dallas_nw,town country_sw,town boise_city,town country_ne,town gibsland,town kilgore,town country_nw,town west_dallas,town grapevine,town stringtown,populate environment" Scripts/world.sh all

A town by itself is about 5 minutes, and the map is saved after every step, so it may be stopped in between: the same line starts all listed steps again, so take out what is done. The finished steps stay valid for the other version of the code; do not play an old map with new `buildings.json`, doors and cellars would not fit. **Later changes of single houses are minutes:** the script then names only their towns.

## What it needs first
1. The data, see below. 2. Compiled code. 3. Nothing else: missing models are plain boxes, missing surfaces plain colours, missing trees are left out.

With art it looks like the game. Render jobs (`docs/RENDER_JOBS.md`): 5 surfaces, 6 building kit, 7 furniture, 4 trees for the towns; 5 and 4 for the land; 3 (rail, derricks) for the country. Then **`Scripts/world.sh art`** (the same as `build_all.run(['materials', 'import_art', 'stage'])` in `GRAPHICS.md`) and the stage again: only what the new models change is made again.

`BC.Slice` is a different, smaller map made to play the bank job, with ground of its own. `BC_Grapevine` tests the real builders. For the picture loop of `GRAPHICS.md` keep using the slice until `BC_Grapevine` looks better.

## Ways out
| Step | First way | If it fails, is wrong or stops the editor |
|---|---|---|
| landscape | landscape, split into tiles. 576 lines are dropped to check height and holes | the same ground as meshes of 252 m, 1 m fine, with all holes. By hand: `GROUND=meshes` |
| water | Water plugin | plain sheets. `WATER=sheets` |
| plants | with models | manager without plants |
| distant towns | left out: towns appear at 600 m | `FAR_TOWNS=1` before the first run of `land`, and `Scripts/world.sh far` at the end, makes distant models up to 5 km. Not needed today |
| any other | | left out after two crashes |

`ONLY=roads,water Scripts/world.sh land` repeats steps. `KEEP=1` leaves the editor open. `Scripts/world.sh fresh` throws the two maps away. A way that stopped the editor is remembered in `Saved/BCImport/world.json` under `crashed`: delete the line after a fix.

## Send back
After each stage, in `docs/CONTRIBUTOR2.md` under "For the swarm":
1. The part of `Saved/BCImport/world_report.txt` from the last `====` on. It holds time, counts, warnings and the first error of every step.
2. One picture: `Saved/BCImport/world_<stage>.png`, under 500 KB as a JPEG in `docs/unreal/shots/`. If it is black, take one while playing.
3. If the editor stopped: the last 60 lines of `Saved/Logs/bc_world_stopped_1.log`.

Then look at: a tunnel mouth (storm drain at the river in Dallas), stairs into a cellar (`grapevine` has none; `joplin_bank`), the edge between road and grass, water at its banks, a house on a slope in Joplin.

## The data
`Content/Data/World` (72 MB) and `Content/Data/buildings.json` belong together and to every player: a bush is known by its number in `trees.bin`.
- **Now:** both come with the branch `swarm-wip`.
- **Can it be made instead?** On one computer yes: the same seed and the same library versions gave the same ground twice, also with the newer processor instructions turned off. An older run with other versions differed by up to 4 mm and in 48 plants, and an Apple chip has not been tried. **So do not make it on the Mac for a game with others; take the files.**
- **Recommended to commit to `main`:** everything in `Content/Data/World`. The nine files the game reads while playing (`network lots structures scatter .json`, `trees.bin`, `height cover hole horizon .bcz`, 30 MB) must be identical everywhere; the twelve `weight_*` (43 MB) are only for building the landscape. The largest is 24 MB, below the 50 MB limit, and most of this is in the history already through `swarm-wip`. Commit again only when the map really changes, because each time adds 72 MB.

After a change to the map (`tools/worldgen`), in this order; 3.5 GB of memory, about 10 minutes:

    python3.13 -m venv .venv && .venv/bin/pip install -r tools/worldgen/requirements.txt
    .venv/bin/python tools/worldgen/gen.py                                            # without --fast for the final map
    python3 unreal/BonnieClyde/Content/Python/bc/world_buildings_check.py --write     # houses on the new lots
    node src/content/brands/_assign.mjs --write                                       # names for them
    python3 tools/worldgen/brands.py                                                  # pictures and signs on them
    .venv/bin/python tools/worldgen/roadmap.py                                        # the ground of the map screen
    .venv/bin/python tools/worldgen/agree.py                                          # ground and houses fit: 0 problems
