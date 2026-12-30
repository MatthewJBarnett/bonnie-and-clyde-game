# Art to build on contributor 2's computer
Contributor 2 agreed on 30 December 2026. **Unreal builds and tests always come first**; run these when the computer is otherwise free.
Outputs land in `unreal/BonnieClyde/SourceArt/` and stay on that computer, where Unreal needs them. Git ignores them. Do not push them; push only previews under 500 KB to `docs/unreal/shots/art/`.

Set up once, in the worktree of `swarm-wip` (the scripts are there):

    python3.13 -m venv ~/bc-blender && ~/bc-blender/bin/pip install bpy==5.3.1 pillow numpy
    export BLENDER_PY=~/bc-blender/bin/python BC_GPU=METAL BC_THREADS=0

If that package does not install, leave `BLENDER_PY` out and the Blender app in Applications is used (it may lack Pillow, which some scripts need).
As always: read a script before its first run, and run only scripts from this repository.

| # | State | Command | Look for |
|---|---|---|---|
| 1 | test, please run first | `tools/blender.sh assets-src/materials/build.py 2048 list`, then one name from the list at `4096` | Does it run, how long, how many MB. Report here |
| 2 | ready | `tools/blender.sh assets-src/vehicles/c2_1920s.py all final` | Your own ten cars |
| 3 | ready | `tools/blender.sh assets-src/rail/build.py --noshot` | Trains, track, bridges, derrick, elevator, windmill, prison, biplane: about 40 |
| 4 | ready | `tools/blender.sh assets-src/nature/trees.py all` | Trees, several ages of each |
| 5 | after 1 works | `tools/blender.sh assets-src/materials/build.py 4096 all` | Lines starting FAILED |
| 6 | ready, needed before the town can be built | `tools/blender.sh assets-src/buildings/btex.py`, then `tools/blender.sh assets-src/buildings/build.py` | The building kit, about 1,360 pieces that `buildings.json` is assembled from. Its author may still refine pieces; run it again later |
| 7 | ready | `tools/blender.sh assets-src/furniture/build.py --nopreview` (first `surf.py` and `art.py` in the same folder) | Furniture, about 180 pieces |
| 8 | ready | `tools/blender.sh assets-src/law/build.py` and `tools/blender.sh assets-src/life/build.py` | Telephone box, police barrier, nail board, wreath, reward bill, lamp. Never run before: look at the previews |
| 9 | done 30 Dec, see CONTRIBUTOR2.md | `tools/blender.sh assets-src/cast/cast.py all final`, then the editor script `bc/characters.py` | The ten playable characters, about an hour or less in all. Try `TEX=.25 ... clyde final` first |
| 10 | ready, plain Python, about 30 minutes | `python3 assets-src/brands/logos.py && python3 assets-src/brands/signs.py && python3 assets-src/brands/signs_sheets.py` | 269 brand marks and all signs, about 820 MB. Compare with `docs/unreal/shots/art/brand_signs.jpg` |
| 11 | ready after 10, plain Python, about 30 minutes | the command at the top of `assets-src/brands/print_all.py`, then `python3 tools/worldgen/brands_art.py && python3 tools/worldgen/brands.py` | Billboards, posters, labels; running jokes and small names; then the plan of where they hang. 0 errors at the end |
| 13 | ready after the cars, plain numpy and Pillow, about 5 minutes a car | `tools/blender.sh assets-src/vehicles/damage.py all` | Lighter cars, distant levels, dirt of four places, damaged parts, wrecks, bullet holes; works for your ten cars too. Integration list, "Vehicle damage" |
| 12 | soon | weapons, props, townspeople | Listed when their authors finish |

Start with 1. If it works, 3 and 4 help most: the cloud machine is overloaded and has built few of them. Several can run side by side on your computer; `flock` does not exist on a Mac, so nothing queues them.
A few scripts compile a small C or C++ helper with `g++`, `gcc` or `cc`; the Xcode command line tools provide these. If one fails, paste the message here.

Lettering on some models is painted with the free Liberation and GNU FreeFont families. Install them and set `BC_FONTS` to the folder that holds `liberation/` and `freefont/`; `tools/blender.sh` then redirects all scripts there by itself.

More jobs are added as each art area is finished: weapons, building kit, furniture, trees, props, rail, people, cars.
