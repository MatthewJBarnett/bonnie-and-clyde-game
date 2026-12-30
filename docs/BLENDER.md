# Making assets in Blender
Blender 5.3 runs as a Python module, without a window. Scripts are the source of truth; anyone can open the resulting `.glb` in the Blender app.

    python3.13 -m venv /opt/blender && /opt/blender/bin/pip install bpy==5.3.1 pillow    # once per machine
    tools/blender.sh assets-src/vehicles/build.py ford_v8_b400

- Source: `assets-src/<area>/*.py`. Output: `unreal/BonnieClyde/SourceArt/<area>/<name>.glb` through `kit.export`; `Content/Python/bc/import_art.py` imports them. Helpers: `assets-src/lib/kit.py` (reset, material, mesh, lod, bake, preview, export). Need more helpers? Keep them in your own area's folder.
- **Axes**: metres, Z up, origin on the ground at the centre, front of the model faces **-Y**. The importer turns that into Unreal's +X forward. Apply scale and rotation.
- **Outside assets**: none. One exception, approved by Matthew: the ten playable characters (`cast`) may start from MakeHuman's CC0 base body, face shapes, eyes and skeleton. Likenesses, clothes, hair, hats, skin and animation are still ours.
- **Quality bar**: `docs/unreal/shots/art/cars_1920s.jpg` (set by contributor 2, 30 December 2026). Before calling a piece finished, put its render beside that picture and check it from behind and close up. Convincing means: the proportions of a real, named original; real construction (thickness, seams, hinges, fasteners, moving parts); each material reads as itself; dirt follows gravity and use, never an even layer. Below the bar is not finished.
- **Look at your work**: `kit.preview(name, views=...)` renders to `shots/blender/`; open it with Read, compare it with what the real 1930s object looked like, and improve it. Several passes per asset, including close-ups.
- **Modelling**: real construction and proportions, bevelled edges, real thickness, panel gaps, trim, fasteners. No primitive-looking shapes. Clean normals. Wear, dirt and rust in the textures.
- **Materials**: Principled BSDF only. The export carries base color, metallic-roughness, normal, occlusion and emission image textures plus constant values; procedural nodes must be baked (`kit.bake`). Few materials per asset (1 to 4), one shared atlas per family where possible. Tag materials the game must change: `paint`, `glass`, `light_head`, `light_tail`, `plate`, `window_lit`, `sign`.
- **Engine**: Unreal 5.8 (`docs/UNREAL.md`). Static meshes use Nanite, so real geometry replaces normal-map tricks: model the bolts, seams, bricks, bark and folds. No LODs for static meshes.
- **Budgets**: hero car or locomotive 0.5 to 2M triangles, other cars 200k to 600k, gun 60k to 150k, building 150k to 800k made from instanced modular pieces, furniture 10k to 80k, tree 100k to 600k (Nanite foliage, real leaf shapes), prop 5k to 60k. Skinned people about 60k for the body and clothes with a 2 step LOD chain, morph targets for the face.
- **Textures**: hero 4096, normal 2048, prop 1024. Sets: base color, normal (DirectX, green down), packed occlusion-roughness-metal; masks for paint, dirt, wear. Prefer shared tileable surfaces with masks to unique textures.
- **Collision**: simple boxes or convex pieces named `UCX_<mesh>_01`.
- **Repository size**: scripts are the source and the only thing stored in Git, with the catalogs. Every model and texture must be rebuildable by one command, listed in `docs/RENDER_JOBS.md` by the lead; the Unreal build computer (M5 Max, Metal) builds the full-quality set. Here, build at reduced size to judge the look. Scripts must run on macOS too: no fixed Linux paths, `BC_GPU` and `BC_THREADS` respected through `kit.reset`.
- **Machine**: 4 shared CPU cores, no GPU. `tools/blender.sh` queues you. Cycles only (EEVEE does not work here). Keep previews at 900x600, 24 samples.

## Node names the game relies on
- Vehicle: `body`, `door_fl door_fr door_rl door_rr` (origin at the hinge), `hood`, `trunk`, `wheel_fl wheel_fr wheel_rl wheel_rr` (origin at the hub, spin axis X), `steering_wheel`, `glass_front glass_rear glass_l glass_r`, `lamp_l lamp_r tail_l tail_r`, `plate`, empties `seat_0..n` and `exhaust`.
- Weapon: root at the grip, barrel along -Y in Blender; empties `muzzle`, `eject`, `hand_l`; moving parts `slide`/`bolt`, `cylinder`, `magazine`.
- Person: one armature, bones `hips spine chest neck head jaw shoulder_l upper_arm_l lower_arm_l hand_l thumb1_l finger1_l.. upper_leg_l lower_leg_l foot_l toe_l` and `_r`; each animation is an action named after its clip in the `characters` contract; clothing as separate nodes `outfit_<id>_*`, hair `hair_<id>`, hats `hat_<id>`.
- Building or furniture: `body`, `door_*` (origin at the hinge), `window_*` for breakable panes, `window_lit` material for panes that glow at night, empties `anchor_*`.
