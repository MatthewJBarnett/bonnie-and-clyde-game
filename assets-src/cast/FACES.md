# Faces: how to work on them
Goal, in Matthew's words: "too cartoonish, I want to approach photorealism". Our own sculpting on the MakeHuman base body (CC0): never trace, copy or load a photograph of a real person, no other outside assets.

**Machine.** `uv venv --python 3.13 ~/blender-env && uv pip install --python ~/blender-env/bin/python bpy==5.2.6 pillow numpy scipy`, then
`export BLENDER_PY=~/blender-env/bin/python BC_THREADS=4`. The base body fetches itself on first use (git from GitHub into `.tmp/basebody`). One render at a time: two dressed people do not fit into 15 GB.

**Look.** `BARE=1 SIZE=560x660 SAMPLES=24 OUT=buck1 tools/blender.sh assets-src/cast/cast.py buck draft front,eye` takes about a minute and a half and writes `shots/blender/buck1.jpg`. Open the picture after every change and say to yourself what still gives it away. Views: `studio.py` (front, three, side, eye, bust). Without `BARE=1` the clothes come too, four minutes.

**Whose lines.** Each person has one entry in `looks.py`: `shape` (base shapes, multiplied by `strong`), `sculpt` (folds and pads, `sculpt.py`), `tone`, `sun`, `brow` (thickness, height), `lash`, `hair` (root and tip colour), `cut`, `line` (hairline). Change only the people you were given. `figure.py`, `sculpt.py`, `cast.py`, `studio.py` are shared: tell the cloud agent what you need there instead of changing it.

**What made Clyde and Bonnie better:**
- Proportions first. Hairline to brow, brow to nose, nose to chin are about equal thirds; an eye is a fifth of the width of the face, with one eye's width between the two. Ours had long, wide lower faces, small eyes and big ears. `chin-height`, `chin-width`, `head-square`, `cheek-volume` down, `eye-scale` up by about .3, `ear-wing` and `ear-scale` down.
- Not everything at once: strong shapes times `strong` 1.45 turn into caricature. A person is known by two or three features, the rest is ordinary.
- Asymmetry small (.1 to .25), or a mouth looks like a smirk. Lips of men: hardly fuller than nothing, little red.
- Hair a little darker and less saturated than you think; brows as dark as the roots.
- Everyone must differ in the shape of head, jaw, nose and mouth, not only in hair and hat.

## Clay first
`CLAY=1 BC_THREADS=4 tools/blender.sh assets-src/cast/cast.py clyde,buck,kelly draft front,side` renders the heads in grey clay, without hair, brows and colour, all in one picture (`shots/blender/clay.jpg`). Judge the bones there before any work on skin: can the people be told apart, do the features fill the head, are cheekbone, hollow and jaw three planes? What does not work in clay is not saved by skin.

## Daylight
`LIGHT=day` puts the head under a hard afternoon sun with blue sky, as in the game. Judge skin and eyes there: the soft studio light hides painted shade and flat colour.
