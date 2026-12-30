# Engine strategy: how close to 2026 GTA 6 can we get?

GTA 6 rests on a native engine, console-specific code, scanned assets, motion capture and thousands of people.
A browser game cannot equal that. The strategy is to spend effort where players notice it most, and keep a route to a native engine open.

> **Decision, 30 December 2026: we go with Track 2 now.** The game is built in Unreal Engine 5.8, see `docs/UNREAL.md`. Track 1 is kept for the record.

## Track 1: the browser game (now)
1. **Light first.** Physically based sky, sun, shadows, ambient occlusion, haze, exposure and film grade. Lighting does more for realism than polygon count.
2. **Materials second.** Albedo, normal and roughness on everything, variation that hides tiling, wetness and dust that respond to weather.
3. **Density third.** Instancing, streaming, LOD and impostors, so towns, fields and crowds feel full.
4. **Simulation depth.** Witnesses, phone lines, jurisdictions, newspapers and a manhunt that learns. These depend on design, not GPU power, so this is where we can compete.
5. **Our own models, made in Blender.** Everything is modelled, textured, rigged and animated by us (`docs/BLENDER.md`). Faces, hands and animation are the hardest, so they get the most passes.
6. **WebGPU.** Move the renderer when the feature set is stable: compute culling, clustered lights, better global illumination.

## Track 2: a native version (later)
Missions, locations, dialogue, items and encounters are plain data with no engine code. An Unreal Engine 5 project could import them and replace
the visuals with Nanite geometry, Lumen lighting and MetaHuman characters. It needs a computer with a strong GPU and an Unreal install; it cannot be built in the cloud container.

## Quality loop
Build, integrate, playtest by dimension, fix, polish, then repeat. Each round compares screenshots with period photographs, not with the previous round.
Budgets: 60 fps on a laptop GPU at high, under 900 draw calls, 2.5M triangles. Frame rate must be measured on real hardware.
