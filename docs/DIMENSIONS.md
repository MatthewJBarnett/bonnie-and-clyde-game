# Dimensions of the game

Everything a GTA-style open world needs, applied to 1932-1934 America. *Italic* items were not in the
original brief; they were added because players would expect them. Each heading has an owning agent.

## A. World
One dense, connected map. See `docs/WORLD.md`.
1. **Terrain and geography**: heightfield, farmland, river valleys, dust-bowl plains, pine woods, *quarries, oil fields*
2. **Roads and water**: highways, dirt roads, bridges, rail lines, Red River, *fords, dead ends, shortcuts*
3. **Towns and buildings**: period storefronts, shacks, mansions, *signage, alleys, rooftops, lit windows at night*
4. **Interiors and landmarks**: banks, stores, hideouts, prison farm, *jail cells, speakeasies, churches, tourist courts*
5. **Vegetation, props, destruction**: crops, trees, fences, *breakable windows, crates, fuel pumps, hydrants, haystacks that burn*
6. **Weather, time, seasons**: day/night, rain, fog, *black-blizzard dust storms, mud that slows cars, lightning, tornado sightings*
7. **Wildlife**: *horses, cattle, dogs, deer, hunting, fishing*

## B. Rendering, engine, audio
8. **Rendering**: PBR, sky and atmosphere, shadows, AO, bloom, *film grade, wet surfaces, period newsreel mode*
9. **Physics and collision**: character collision, vehicle dynamics, *debris, ragdoll-style falls*
10. **Performance**: streaming, instancing, LOD, *quality presets, dynamic resolution*
11. **Audio**: engines, guns, ambience, *procedural period music, positional sound, mix ducking*

## C. Characters
12. **Character models and animation**: the ten playable outlaws (Clyde, Bonnie, Buck, Blanche, John Dillinger, Pretty Boy Floyd, Baby Face Nelson, Machine Gun Kelly, Ma Barker, Stephanie St. Clair), plus townsfolk and lawmen, *outfits, blood, limps*
13. **Player control and switching**: on foot, cover, melee, climbing, swimming, *distinct skills per character, partner AI for whoever you are not playing*
14. **Residents**: *60 or more named people with homes, jobs, routines and memories; places that change after what you do*, and **pedestrian AI**: routines, panic, witnesses, *recognising you from newspapers, sympathy for outlaws, bystanders who help*
15. **Gang and companions**: W.D. Jones, Buck, Blanche, Raymond Hamilton, Henry Methvin, *loyalty, wounds, orders*

## D. Action
16. **Vehicles**: Ford V8 and period cars, trucks, motorcycles, *damage, fuel, tyres, licence-plate swaps, hot-wiring, bullet holes*
17. **Traffic and trains**: *right of way, breakdowns, trains to rob or race to the crossing*
18. **Weapons and combat**: BAR, Thompson, shotguns, revolvers, dynamite, *recoil, cover, drive-by, non-lethal options, limb hits*
19. **Law and heat**: wanted levels, local police, Rangers, *state-line jurisdiction, roadblocks, posses, telephone wires you can cut, Hamer's long hunt*
20. **Robbery and theft**: banks, stores, filling stations, trains, armouries, *casing, disguises, safes, hostages, fences for stolen goods*

## E. Structure
21. **Main story**: 1930 meeting to 23 May 1934, *choices, epilogue, historical notes*
22. **Side missions**: eighty-plus across ten themes
23. **Random encounters and collectibles**: *hitchhikers, ambushes, Bonnie's poems, photographs, newspapers*
24. **Mission engine, cutscenes, dialogue**: *checkpoints, retry, skip, medals, branching*
25. **Economy, shops, safehouses**: *repairs, clothes, doctors, bribes, family gifts, hideout upgrades*
26. **Minigames**: poker, races, *saxophone, photography, target shooting, safe-cracking, moonshine runs*
27. **Media**: radio shows, newspapers that report what you did, *movie house newsreels, wanted posters*

## F. Product
28. **HUD, map, menus**: minimap, world map, weapon wheel, *phone-booth directory, tutorial hints, photo mode*
29. **Saves, settings, stats**: autosave, slots, *key rebinding, gamepad, subtitles, colour-blind options, achievements, difficulty, cheats*
30. **Quality**: automated smoke tests, mission validation, *playtest agents, performance budgets, asset licence log*

## G. Multiplayer
31. **Playing together**: up to six people on separate computers join one game by code or link, each choosing one of the ten outlaws; solo play keeps an AI partner. *Drop in and out, revive, shared loot, roles in robberies and chases, host saves, reconnecting*

## Content rules
- Real figures appear (Bonnie, Clyde, the gang, Frank Hamer). Officers and civilians who were killed get fictional
  names, and the story shows the cost of the violence.
- No children as targets, no sexual content. Segregation-era Texas is acknowledged with respect; no slurs.
- Every asset is made by us, in Blender or in code. Nothing is downloaded from asset sites or other projects, except the approved base body in `docs/ASSETS.md`.

## Honest target
A studio with thousands of people and a native engine makes GTA 6. This is a browser game made by agents. The aim is the
best-looking, deepest browser open world we can build, using physically based light, period art direction and density.
The content (missions, map data, dialogue) is plain data, so it could later move to Unreal.
