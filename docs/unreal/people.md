# People: bodies, faces, clothes and clips
Townspeople, police and gangs are made in `assets-src/characters`. The ten playable characters are contributor 2's (`assets-src/cast`). Both start from the same body.

## Skeleton: one for everybody
- **`assets-src/cast/base.py`** (contributor 2) decides names, order, parents, joint places and weights.
- **`assets-src/characters/axes.json`** decides how each bone is turned in the rest pose. `base.py` gives only joint places, and Blender would then guess a different turn for each person, so the same clip would bend everyone differently. Please use it for the cast too: `from rig import armature; rig = armature(person)` (`assets-src/characters/rig.py`), or read the file: `{bone: [x, y, z]}`, unit vectors in Blender axes, the same for every person.
  Y runs along the bone. A positive turn about X bends elbows and knees, curls fingers, and bows spine, neck and head forward; it swings the thigh back.
- Two leaves come after the bones of `base.py`: `weapon` (child of `hand_r`: Z along the barrel, Y up) and `hat` (child of `head`, on the crown: Y up, Z to the front). The game finds them by these names, as sockets.

## Who does what (lead, 30 December 2026, 09:46 UTC)
Two artists share `assets-src/characters`. Neither edits the other's files; ask here.
- **Clothes** (started 09:33): `cloth.py garments.py wear.py look.py`, outfits, hats, shoes and uniforms for every preset, fit on all builds.
- **People** (started 08:36): `people.py`, faces, skin, eyes, hair, `portrait.py pose.py clips.py story.py`, the line-up picture, this page.
