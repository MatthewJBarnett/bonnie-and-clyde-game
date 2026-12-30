# Build the real map
For the build computer. Written and tried against a stand-in for the editor; **no part of it has run in Unreal yet**, so the first run finds things. That is expected: a step that fails is replaced or left out, and the rest goes on.

## Commands
In `unreal/BonnieClyde`, after the newest code has been compiled (`Scripts/build_mac.sh editor`). Close the editor first.

| # | Command | Makes | Expected time (guess) |
|---|---|---|---|
| 1 | `Scripts/world.sh` | `BC_Grapevine`: 1 square km round Grapevine with ground, roads, a bridge, rail, river, plants, houses with rooms, sky | 5 to 15 min, more when shaders compile |
| 2 | `Scripts/world.sh land` | `BC_World`: the whole ground, 63 km of road, rail, bridges, tunnels, fences, water, plants | 30 to 60 min |
| 3 | `Scripts/world.sh town joplin` | one steep town on it | 5 to 10 min |
| 4 | `Scripts/world.sh all` | all towns and the countryside, then distant models of the towns | 1 to 2 hours |

Or all of it overnight: `Scripts/world.sh everything`. Each finished stage may be played: `MAP=/Game/Generated/World/BC_Grapevine Scripts/play.sh 1`; once `BC_World` exists `Scripts/play.sh 1` takes it by itself.

The editor opens a window, works and closes. Leave it visible: the landscape settles only while frames are drawn. Follow it with `tail -f Saved/BCImport/world_report.txt`.

**Stopped, crashed, computer closed?** The same line again. Finished steps are skipped. The script restarts a crashed editor by itself and then takes the next way of that step.

## What it needs first
1. The data, see below. 2. Compiled code. 3. Nothing else: missing models are plain boxes, missing surfaces plain colours, missing trees are left out.

With art it looks like the game. Render jobs (`docs/RENDER_JOBS.md`): 5 surfaces, 6 building kit, 7 furniture, 4 trees for stages 1, 3 and 4; 5 and 4 for stage 2; 3 (rail, derricks) for stage 4. Then **`Scripts/world.sh art`** (the same as `build_all.run(['materials', 'import_art', 'stage'])` in `GRAPHICS.md`) and the stage again: only what the new models change is made again.

`BC.Slice` is a different, smaller map made to play the bank job, with ground of its own. `BC_Grapevine` tests the real builders. For the picture loop of `GRAPHICS.md` keep using the slice until `BC_Grapevine` looks better.

## Ways out
| Step | First way | If it fails, is wrong or stops the editor |
|---|---|---|
| landscape | landscape, split into tiles. 576 lines are dropped to check height and holes | the same ground as meshes of 252 m, 1 m fine, with all holes. By hand: `GROUND=meshes` |
| water | Water plugin | plain sheets. `WATER=sheets` |
| plants | with models | manager without plants |
| distant towns | HLOD layer of instances, 5 km | walls and roofs in a grid of their own that loads up to 5 km (more memory); else towns appear at 800 m |
| any other | | left out after two crashes |

`ONLY=roads,water Scripts/world.sh land` repeats steps. `KEEP=1` leaves the editor open. `Scripts/world.sh fresh` throws the two maps away. A way that stopped the editor is remembered in `Saved/BCImport/world.json` under `crashed`: delete the line after a fix.

## Send back
After each stage, in `docs/CONTRIBUTOR2.md` under "For the swarm":
1. The part of `Saved/BCImport/world_report.txt` from the last `====` on. It holds time, counts, warnings and the first error of every step.
2. One picture: `Saved/BCImport/world_<stage>.png`, under 500 KB as a JPEG in `docs/unreal/shots/`. If it is black, take one while playing.
3. If the editor stopped: the last 60 lines of `Saved/Logs/bc_world_stopped_1.log`.

Then look at: a tunnel mouth (stage 2: storm drain at the river in Dallas), stairs into a cellar (`grapevine` has none; `joplin_bank`), the edge between road and grass, water at its banks, a house on a slope in Joplin.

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
    .venv/bin/python tools/worldgen/agree.py                                          # ground and houses fit: 0 problems
