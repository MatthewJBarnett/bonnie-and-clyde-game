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
| 2 | after 1 works | `tools/blender.sh assets-src/materials/build.py 4096 all` | Any line starting FAILED |

Lettering on some models is painted with the free Liberation and GNU FreeFont families. Install them and set `BC_FONTS` to the folder that holds `liberation/` and `freefont/`; scripts are being changed to read it.

More jobs are added as each art area is finished: weapons, building kit, furniture, trees, props, rail, people, cars.
