# Draught horse and mule
Our own work from the first line: no outside models, pictures or motion data. Everything is made by the scripts here; the finished files are not in git.

    tools/blender.sh assets-src/animals/build.py                      # all three animals, all levels, about 8 minutes -> SourceArt/animals
    tools/blender.sh assets-src/animals/build.py mule_brown           # one of them
    tools/blender.sh assets-src/animals/clay.py 4 side,front name     # the shape in clay (MULE=1 for the mule)
    tools/blender.sh assets-src/animals/look.py bay,grey,mule side,head name     # painted, in daylight (HARNESS=0 bare, LEVEL=1 or 2 lighter)
    tools/blender.sh assets-src/animals/film.py bay walk 8 side name  # frames of a clip, with hoof prints
    tools/blender.sh assets-src/animals/team.py walk 9 horse_bay,horse_grey left,driver name     # the finished files in front of the wagon
    python assets-src/animals/clips.py                                # numbers: sliding hooves, legs too short, jumps

Needs numpy, scipy and Pillow beside bpy. Results in between are kept in `.tmp/animals` and made again when a source changes.

| File | What |
|---|---|
| `field.py` | solid shapes from ribs, tubes and balls, joined to one skin |
| `shape.py` | the horse: ribs of trunk, neck, head, legs; muscles as outlines seen from the side. Change the horse here |
| `rig.py` | bones, weights, and `MULE`: how much longer, deeper and wider each part of the mule is |
| `coat.py` | thinned mesh, unwrapping, coats (`COATS`) |
| `hair.py`, `harness.py` | eyes, mane, tail; collar, hames, bridle, straps, traces, reins |
| `clips.py` | the clips, by rule |
| `build.py` | puts it together and writes the files and `catalog.json` |

## Files
`horse_bay`, `horse_grey`, `mule_brown` (about 44,000 triangles with harness), and `_far1` (about 15,000), `_far2` (about 4,000) of each; `neck_yoke`. All have the same 51 bones and `"skeleton": "horse"` in the catalog. Clips are only in the near file. One mesh, four materials: `hide_*`, `hair_*` (masked, two-sided), `eye_animal`, `harness_leather`.
The origin is on the ground under the middle of the body.

## Bones
`root`, `pelvis`, `spine1`, `spine2`, `belly` (breath), `chest`, `neck1`, `neck2`, `neck3`, `head`, `jaw`, `lip`, `ear_l/r`, `tail1` to `tail4`;
fore leg `shoulder`, `upper_arm`, `forearm`, `fore_cannon`, `fore_pastern`, `fore_hoof`; hind leg `thigh`, `gaskin`, `hind_cannon`, `hind_pastern`, `hind_hoof` (each `_l`, `_r`).
Bones have no turn of their own in the rest pose. Seven bones hang on `root` and are for the game to move: `trace_l/r`, `yoke`, `rein_mid_l/r`, `rein_hand_l/r`.
Four carry no skin and are places for people and things, usable like sockets:

| Bone | On | What |
|---|---|---|
| `bridle` | `head` | where a hand takes the bridle, left side; about 1.25 m up while the animal stands in `idle` |
| `stand_hold` | `root` | on the ground, where somebody stands for `horse_hold`: left of the head, facing the same way as the animal (bridle 27 cm ahead, 37 cm to the right) |
| `stand_pet` | `root` | on the ground, where somebody stands for `horse_pet`: on the left, facing the neck, 47 cm from it |
| `rail` | `root` | where a hitching rail 1.0 m high runs across in front of the animal. Put the animal so that this point lies on the rail |

## Clips
30 frames a second, on the spot. The speed is in the catalog row (`clips.<name>.speed`, metres a second): play at `wagon speed / speed`, and the hooves stand still on the ground.

| Clip | Length | Speed | |
|---|---|---|---|
| `idle` | 8 s, loop | 0 | rests a hind leg, ears, tail, breath |
| `walk` | 1.07 s, loop | 1.6 | four beats |
| `trot` | 0.67 s, loop | 3.6 | two beats, diagonal pairs |
| `pull` | 1.33 s, loop | 1.1 | loaded wagon: head low, weight forward |
| `stop` | 1.6 s | 1.6 to 0 | begins on frame 0 of `walk`, ends on frame 0 of `idle` |
| `head_toss` | 1.8 s | 0 | begins and ends near `idle` |
| `graze` | 6 s, loop | 0 | muzzle at the grass; blend 0.8 s in and out |
| `shy` | 1.6 s | 0 | a start at a shot, explosion or horn: head up, weight thrown back. Begins and ends on frame 0 of `idle`; from a walk blend in over 0.1 s |

## What the game must attach
1. **Team.** Two animals, one in front of `hitch_l`, one in front of `hitch_r` of the wagon: origin 1.22 m ahead of the hitch along the tongue, on the ground, facing forward. They turn with the node `tongue`. The second one runs its clip 0.4 of a cycle behind the first, or they march in step: 0.43 s in `walk`, 0.53 s in `pull`, 0.27 s in `trot`; `idle` 3.1 s, and `shy` 0.1 s.
2. **Traces.** `trace_l` and `trace_r` belong at the ends of the singletree: 0.39 m left and right of the hitch, 0.70 m up. In the rest pose they are there already (the hooks of the singletree). The wagon has short chains of its own hanging there, the part `chains`: hide it when the team is hitched, or both show (in the far versions of the wagon they are part of the body); when the animal moves against the wagon, set them to that place in the world.
3. **Yoke.** `neck_yoke.glb` is a static model, a bar 1.26 m long with its origin in the middle: fasten it to the node `tongue` of the wagon, 4.12 m ahead of the middle of the wagon and 0.725 m up. The bone `yoke` is the ring under the breast of each animal: set it to 0.56 m left and right of the middle of the bar, 0.10 m above it.
4. **Reins.** Set `rein_hand_l` and `rein_hand_r` of both animals to `hand_l` and `hand_r` of the driver on `seat_0`. `rein_mid_l/r` lie halfway between the hames and the hands; put them there, about 6 cm lower for the slack.
5. The mule has other bone lengths than the horse. Each file brings its clips for its own size; do not play the horse's clips on the mule without retargeting.
6. **Rope to the rail.** There is no rope model; the end at the animal would be `bridle`, the other `rail`.
