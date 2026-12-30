# People: bodies, faces, clothes and clips
Townspeople, police and gangs are made in `assets-src/characters`. The ten playable characters are contributor 2's (`assets-src/cast`). Both start from the same body.

## Skeleton: one for everybody
- **`assets-src/cast/base.py`** (contributor 2) decides names, order, parents, joint places and weights.
- **`assets-src/characters/axes.json`** decides how each bone is turned in the rest pose. `base.py` gives only joint places, and Blender would then guess a different turn for each person, so the same clip would bend everyone differently. Please use it for the cast too: `from rig import armature; rig = armature(person)` (`assets-src/characters/rig.py`), or read the file: `{bone: [x, y, z]}`, unit vectors in Blender axes, the same for every person.
  Y runs along the bone. A positive turn about X bends elbows and knees, curls fingers, and bows spine, neck and head forward; it swings the thigh back.
- Two leaves come after the bones of `base.py`: `weapon` (child of `hand_r`: Z along the barrel, Y up) and `hat` (child of `head`, on the crown: Y up, Z to the front). The game finds them by these names, as sockets.
