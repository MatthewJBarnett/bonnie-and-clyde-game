# People: bodies, faces, clothes and clips
Townspeople, police and gangs are made in `assets-src/characters`. The ten playable characters are contributor 2's (`assets-src/cast`). Both start from the same body.

## Skeleton: one for everybody
- **`assets-src/cast/base.py`** (contributor 2) decides names, order, parents, joint places and weights.
- **`assets-src/characters/axes.json`** decides how each bone is turned in the rest pose. `base.py` gives only joint places, and Blender would then guess a different turn for each person, so the same clip would bend everyone differently. Please use it for the cast too: `from rig import armature; rig = armature(person)` (`assets-src/characters/rig.py`), or read the file: `{bone: [x, y, z]}`, unit vectors in Blender axes, the same for every person.
  Y runs along the bone. A positive turn about X bends elbows and knees, curls fingers, and bows spine, neck and head forward; it swings the thigh back.
- Two leaves come after the bones of `base.py`: `weapon` (child of `hand_r`: Z along the barrel, Y up) and `hat` (child of `head`, on the crown: Y up, Z to the front). The game finds them by these names, as sockets.

## Build
No Blender is needed: Python 3 with `numpy scipy pillow` and a C compiler called `cc` (Xcode's tools on a Mac). About 40 s a person on a busy shared core at 1024, less on the build computer. A person needs up to 1.5 GB of memory while it is made.

    BC_THREADS=8 $BLENDER_PY assets-src/characters/build.py all 2048

- Writes `SourceArt/characters/<id>/body.glb`, `SourceArt/characters/anim/<clip>.glb`, `anim/clips.json` and `catalog.json` (triangles, sizes, clothes). `build.py list` shows the ids; `build.py police_3 moses_tate 1024` makes only those; `clips.py` only the clips (numpy is enough for these).
- `BC_THREADS` = people at a time (0 = one for each core); allow 2 GB each. Pictures: clothes at the given size, 1024 to judge, 2048 for the game.
- **Ids**: every preset of `bc/ai.py` under its own name, with variations `police_2`, `police_3` .. so that people who stand together differ; each named resident under the id in `src/content/residents`.
- **For contributor 2**: to use the variations in the crowd, add them to `LOOKS` in `bc/ai.py` with a share of the preset's number.

### What is in a file
| Node | Contents |
|---|---|
| `body` | visible skin only: hands, neck, arms, legs |
| `head` | face, eyes (they turn with `eye_l eye_r`), lashes, brows, teeth, tongue, spectacles; all expressions |
| `hair` | strips with cut-out strands, beard included |
| `outfit_default_<garment>`, `outfit_default_hat` | clothes, skinned, one picture set each; what is hidden under another layer is left out |

- Expressions: the nine of `docs/unreal/character.md`, and for speech `vis_aa vis_ee vis_oh vis_oo vis_fv vis_mbp vis_l vis_ch`.
- **Triangles**: `build.py` holds every person to `BUDGET`: about 60,000, 22,000 and 6,500 (a few hundred over is possible). Hair may use a quarter. The two lighter levels have the same nodes and material names but no pictures of their own: `SourceArt/characters_lod/<id>/lod1.glb` (all expressions) and `lod2.glb` (for far away only: collars and aprons open up when seen close).
- **Heads can be exchanged**: `head` and `hair` hold everything above the collar, `body` and the clothes everything below, and they meet on the ring of points `anat.head().rim`. A head from another source needs the same bones (`neck head jaw eye_l eye_r`), its rim at that ring, and the skin tone of `body`.
- `boy` and `girl` (three of each) are background residents only: never armed, never targets.

### One mesh in the game
`bc/characters.py` imports everybody who has levels in `characters_lod` (all 204, not the ten players) as **one skinned mesh**: Interchange joins the meshes of the file (`BY_SKELETON`). `people_glb.joined` first puts everything of one plain colour (brows, lashes, teeth, gums, tongue) on one slot, `teeth_plain`, with a small picture, and drops the clear film over the eyes. 7 to 13 slots a person instead of 12 to 19; fewer would need the clothes on shared pictures. Hats are part of the mesh: townspeople cannot lose theirs, and could not before.
- **Re-run:** `characters`, then `bc/ai.py` (crowd animation, looks). Whoever was imported in pieces from the same file keeps materials and pictures; only the mesh is made anew, in `<id>/One`. If the materials do not fit, the log says so and that person is imported completely. Who is done stays done when the run is stopped.
- **Time: not measured.** The log gives the seconds for each person; multiply the first five.
- **Look for in the log:** `1 skinned mesh`; `INSTEAD OF ONE` means that the importer did not join them (the pieces still work); `ready-made levels cannot be imported` means that the engine reduced the mesh itself, and hair may look thin from 4 m on.
- Back to pieces: `ONE_MESH = False` in `characters.py`.

### Faces
`faces.stranger(seed, sex, age, origin)` invents a person: 57 measures of the face, two head shapes, lopsidedness, build, height, skin (melanin and blood), freckles, eyes, hair, age. `story.resident(id)` reads the line that starts with `@` in the resident's text ("broken nose twice each way", "silver-haired", "six foot three") and follows it. Change the words there and the person changes.
`forms.py` puts the living shape over the base: brow ridge, cheekbone, hollow cheeks, bags, jowls, folds from nose to mouth, broken forehead lines, lopsidedness. The mesh carries what it can and the normal picture the rest, from the same function. `skin.py` paints pores by region, blood, sun, freckles, veins, stubble and dry lips. Judge in daylight at 85 mm: `quickshot.py <name> <kept id> three,close`.

### Different people, and how to judge them
- **Shape before skin**: `clay.py <name> <ids>` shows heads in grey clay without hair, front and side, and lists who looks like whom. `clay.py apart 3.1` compares all grown people and gives whoever is nearer than 3.1 mm (mean over the face) to somebody else other bones; the result is `bones.json`, which must be committed. Run it again after any change in `faces.py`.
- `faces.character()` has the last word: a kind of nose by origin (`NOSES`, `WHOSE`), a kind of mouth, a resting face (friendly, bored, curious ..) and a head of real size (22 to 24.5 cm; the base varies from 20 to 26).
- `faces.skull()` holds the crown in check. `forehead-nubian` and `forehead-scale-vert` move it by centimetres and make eggs.
- `byhand.py` has the last hand on people too important for chance (Knuckles Doyle).
- Shoulders: the base is 53 cm wide over the deltoids, real men about 48; `faces.character()` narrows them.
- `BC_PEOPLE_OUT=characters_next build.py ..` writes to another folder and leaves the clips alone. Limits per part (`BUDGET`, `PARTS`) and picture sizes follow section 16 of `performance.md`: face 2048, body, hair and large clothes 1024, eyes, shoes, belts and hats 512.
- Named residents are made from `assets-src/characters/looks.json`, a frozen copy of their descriptions. New wording in `src/content/residents` changes nobody; to change a person, change that file. `python assets-src/characters/same.py` tells whether anybody, kinds included, would come out different; run it before a build.
- `tails.py` measures trousers coming through coat tails, `stretch.py` torn cloth, both over many clips. Known faults of finished people: `assets-src/characters/KNOWN.md`.

### Clips
`clips.py`: rules, not recordings. Feet are planted by calculation: on the ground they move at exactly the speed in `clips.json`, so walking at that speed does not slide. `clips.py sheet walk` shows a strip of frames. The names are those of `character.md` and `ai.md`; additions, with `loop` given for each in `clips.json`: `fire_pistol fire_rifle fire_auto reload_rifle reload_shotgun death_front death_back idle_2 idle_3 sit_talk carry_walk drink smoke sax piano write phone crank dance sleep beg_`.

### Look at people
- `lineup.py <name> <ids> 768 -f`, `facegrid.py <name> <ids>`: seconds to a minute, without Blender.
- `pose.py 1024 <ids>`, then `tools/blender.sh assets-src/characters/portrait.py sheet <out.jpg> <ids> three,full`: Cycles, in the shared studio.
- `tools/blender.sh assets-src/characters/check_glb.py <id> walk .3 smile`: opens the finished file with a clip on it.

### Not done or not checked
- Never opened in Unreal or Blender. `glbview.py <name> <id> walk .25 smile` reads the finished files back with bones, a clip and an expression on them; that works.
- Cycles pictures: `docs/unreal/shots/art/people_portraits_3.jpg` and `people_figures_2.jpg` (Emma Parker, a waitress, a townswoman, Granny Fitch, W.D. Jones, Raymond Hamilton, Moses Tate, Dell Harker), `people_falls_1.jpg` (the two death clips, own renderer). Older pictures show older states.
- **For the importer:** every row of `anim/clips.json` has `hips`, the hip height in cm of the man the clip was made for (94.1); every person in `catalog.json` has `hips`, their own. The way of the bone `hips` in a clip must be multiplied by person / clip. Without it short people float, by up to 13 cm.
- `death_front`, `death_back`, `down` and `sleep` go through `clips.grounded`: the trunk rests on the ground, feet, knees and hands are lifted one by one.
- All 204 people were built at 1024 on 30 December without a failure, 53,000 to 60,000 triangles. Only a part of them was looked at. The full set at 2048 has not been run.
- Skirts and coats hold in walk, run, sit, aim, hands up and the death clips. What lies under them is cut away.
- Weak spots: single locks at the front hairline look cut out from close by; tight curls; women in their forties still look a little young; a thin dark line inside open jacket fronts; stripes bend and break up at the shoulder; vests and hems in extreme poses.
- `LOOPS` in `bc/characters.py` goes by name. It should use `loop` from `clips.json`: `sweep dig hammer wipe cover_ears` and others are not in its list.

## Between body and clothes
- `story.py` describes a person as `D`: `D['wear'] = [(function, {arguments}, {kind: cloth}, {options})]` from the inside out, `D['hat'] = (function, {arguments}, {kind: cloth})`, `wearing grime dust` 0..1. Functions are those of `garments shoes hats`; cloths those of `fabric.weave`. New garments: add the function, then note it here and `story.py` will use it.
- `wear.outfit(D, size)` returns parts: `name P F uv N mat W morph`. Names stay `body head hair beard eye_l outfit_default_<garment> outfit_default_hat`; `W` is points x bones in the order of `rig.names()`. `build glb pose lineup` rely on this.
- `people.face(D, size)` gives the head, `hair.grow(D, R, style)` the hair, `extras.make(...)` spectacles and other small things; `wear` calls them.
- Try things without Blender: `python lineup.py <name> <id,id> 768 -f`, about 40 s a person.
