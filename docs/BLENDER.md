# Making assets in Blender
Blender 5.3 runs as a Python module, without a window. Scripts are the source of truth; anyone can open the resulting `.glb` in the Blender app.

    python3.13 -m venv /opt/blender && /opt/blender/bin/pip install bpy==5.3.1 pillow    # once per machine
    tools/blender.sh assets-src/vehicles/build.py ford_v8_b400

- Source: `assets-src/<area>/*.py`. Output: `public/assets/<area>/<name>.glb` through `kit.export`. Helpers: `assets-src/lib/kit.py` (reset, material, mesh, lod, bake, preview, export). Need more helpers? Keep them in your own area's folder.
- **Axes**: metres, Z up, origin on the ground at the centre, front of the model faces **-Y**. In the game that becomes +Z, as the contracts expect. Apply scale and rotation.
- **Outside assets**: none. One exception, approved by Matthew: the ten playable characters (`cast`) may start from MakeHuman's CC0 base body, face shapes, eyes and skeleton. Likenesses, clothes, hair, hats, skin and animation are still ours.
- **Look at your work**: `kit.preview(name, views=...)` renders to `shots/blender/`; open it with Read, compare it with what the real 1930s object looked like, and improve it. Several passes per asset, including close-ups.
- **Modelling**: real construction and proportions, bevelled edges, real thickness, panel gaps, trim, fasteners. No primitive-looking shapes. Clean normals. Wear, dirt and rust in the textures.
- **Materials**: Principled BSDF only. The export carries base color, metallic-roughness, normal, occlusion and emission image textures plus constant values; procedural nodes must be baked (`kit.bake`). Few materials per asset (1 to 4), one shared atlas per family where possible. Tag materials the game must change: `paint`, `glass`, `light_head`, `light_tail`, `plate`, `window_lit`, `sign`.
- **LOD**: nodes `<name>`, `<name>_LOD1` (about 30%), `<name>_LOD2` (about 7%). Only the first is meant to be shown close up.
- **Collision**: optional simple boxes named `col_*`; never rendered.
- **Budgets** (LOD0): car 25k triangles, person 18k, gun 6k, furniture 0.3k to 2.5k, tree 6k, building 3k to 15k. Textures 1024, hero 2048. Whole game under 120 MB: car 1.5 MB, person 2 MB, prop 0.2 MB.
- **Machine**: 4 shared CPU cores, no GPU. `tools/blender.sh` queues you. Cycles only (EEVEE does not work here). Keep previews at 900x600, 24 samples.
- **Game side**: `await ctx.assets.instance('vehicles/ford_v8_b400')`; a missing file gives null, so keep a fallback.

## Node names the game relies on
- Vehicle: `body`, `door_fl door_fr door_rl door_rr` (origin at the hinge), `hood`, `trunk`, `wheel_fl wheel_fr wheel_rl wheel_rr` (origin at the hub, spin axis X), `steering_wheel`, `glass_front glass_rear glass_l glass_r`, `lamp_l lamp_r tail_l tail_r`, `plate`, empties `seat_0..n` and `exhaust`.
- Weapon: root at the grip, barrel along -Y in Blender; empties `muzzle`, `eject`, `hand_l`; moving parts `slide`/`bolt`, `cylinder`, `magazine`.
- Person: one armature, bones `hips spine chest neck head jaw shoulder_l upper_arm_l lower_arm_l hand_l thumb1_l finger1_l.. upper_leg_l lower_leg_l foot_l toe_l` and `_r`; each animation is an action named after its clip in the `characters` contract; clothing as separate nodes `outfit_<id>_*`, hair `hair_<id>`, hats `hat_<id>`.
- Building or furniture: `body`, `door_*` (origin at the hinge), `window_*` for breakable panes, `window_lit` material for panes that glow at night, empties `anchor_*`.
