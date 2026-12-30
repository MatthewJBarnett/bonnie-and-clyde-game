# People: bodies, faces, clothes and clips
Townspeople, police and gangs are made in `assets-src/characters`. The ten playable characters are contributor 2's (`assets-src/cast`). Both start from the same body.

## Skeleton: one for everybody
- **`assets-src/cast/base.py`** (contributor 2) decides names, order, parents, joint places and weights.
- **`assets-src/characters/axes.json`** decides how each bone is turned in the rest pose. `base.py` gives only joint places, and Blender would then guess a different turn for each person, so the same clip would bend everyone differently. Please use it for the cast too: `from rig import armature; rig = armature(person)` (`assets-src/characters/rig.py`), or read the file: `{bone: [x, y, z]}`, unit vectors in Blender axes, the same for every person.
  Y runs along the bone. A positive turn about X bends elbows and knees, curls fingers, and bows spine, neck and head forward; it swings the thigh back.
- Two leaves come after the bones of `base.py`: `weapon` (child of `hand_r`: Z along the barrel, Y up) and `hat` (child of `head`, on the crown: Y up, Z to the front). The game finds them by these names, as sockets.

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
