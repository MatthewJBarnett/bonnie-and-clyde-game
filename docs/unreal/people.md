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
- **Levels of detail**: the files hold the full model, 70,000 to 110,000 triangles with hair and teeth. Let Unreal reduce it on import, `SkeletalMeshEditorSubsystem.regenerate_lod(mesh, 4)`; people beyond 45 m need no `head` morphs and no teeth.
- `boy` and `girl` (three of each) are background residents only: never armed, never targets.

### Faces
`faces.stranger(seed, sex, age, origin)` invents a person: 57 measures of the face, two head shapes, lopsidedness, build, height, skin (melanin and blood), freckles, eyes, hair, age. `story.resident(id)` reads the line that starts with `@` in the resident's text ("broken nose twice each way", "silver-haired", "six foot three") and follows it. Change the words there and the person changes.

### Clips
`clips.py`: rules, not recordings. Feet are planted by calculation: on the ground they move at exactly the speed in `clips.json`, so walking at that speed does not slide. `clips.py sheet walk` shows a strip of frames. The names are those of `character.md` and `ai.md`; additions: `fire_pistol fire_rifle fire_auto reload_rifle reload_shotgun death_front death_back idle_2 idle_3 sit_talk carry_walk drink smoke sax piano write phone crank dance sleep beg_`.

### Look at people
- `lineup.py <name> <ids> 768 -f`, `facegrid.py <name> <ids>`: seconds to a minute, without Blender.
- `pose.py 1024 <ids>`, then `tools/blender.sh assets-src/characters/portrait.py sheet <out.jpg> <ids> three,full`: Cycles, in the shared studio.
- `tools/blender.sh assets-src/characters/check_glb.py <id> walk .3 smile`: opens the finished file with a clip on it.

## Who does what
Decided 30 December 2026. Write only in your own files; put wishes for the other side in the lists below and strike them out when done.
| | Files in `assets-src/characters` |
|---|---|
| **Bodies** (faces, skin, eyes, hair, clips) | `anat people skin eyes binder hair extras faces story rig axes.json glb clips pose portrait lineup build`, this page, `docs/unreal/shots/art/people_lineup_1.jpg` |
| **Clothes** (outfits, hats, shoes, uniforms) | `cloth geom garments shoes hats fabric wear look` |
| **Cars and personal idles** | contributor 2, `assets-src/cast`: `enter_* leave_* drive lean_out`, starting a stolen car, one idle for each playable character |

### Between body and clothes
- `story.py` describes a person as `D`: `D['wear'] = [(function, {arguments}, {kind: cloth}, {options})]` from the inside out, `D['hat'] = (function, {arguments}, {kind: cloth})`, `wearing grime dust` 0..1. Functions are those of `garments shoes hats`; cloths those of `fabric.weave`. New garments: add the function, then note it here and `story.py` will use it.
- `wear.outfit(D, size)` returns parts: `name P F uv N mat W morph`. Names stay `body head hair beard eye_l outfit_default_<garment> outfit_default_hat`; `W` is points x bones in the order of `rig.names()`. `build glb pose lineup` rely on this.
- `people.face(D, size)` gives the head, `hair.grow(D, R, style)` the hair, `extras.make(...)` spectacles and other small things; `wear` calls them.
- Try things without Blender: `python lineup.py <name> <id,id> 768 -f`, about 40 s a person.

### Wishes for clothes
1. Trouser hems and turn-ups clean on the shoe in the posed view too (`hank_dillard`, `police_2`).
2. Shirt collars closer to the neck, points flat; jacket collar meeting the lapel, no hood shape behind.
3. Coat, cardigan and apron over a dress without poke-through; dress waistband no wider than the waist.
4. No hanging folds under the bust; skirt hems even.
5. Suits: shoulder line, sleeve seam, clean lapel edge. Shoes closer to real oxfords, pumps and work boots.
6. A whole outfit under about 32,000 triangles.

### Wishes for bodies
(none yet)
