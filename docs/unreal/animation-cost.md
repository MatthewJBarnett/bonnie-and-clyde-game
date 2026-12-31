# What moving people cost: measuring in ten minutes
Written 31 December 2026. **Nothing here has been measured**: the order below is judged from the code. Processor only; the graphics chip and shadows are in `performance.md`.

## Measure
A Development build, not the editor. Grapevine, Main Street, noon, clear weather, player standing still for the whole time. `t.MaxFPS 0`, `r.VSync 0`.
1. **How many are near?** Wait until about 30 people are within 22 m (`bc.AI.FullRadius 1`). Fewer: go to the bank at a quarter to nine. Write the number down; without it the milliseconds say nothing.
2. `stat unit`: note Game. Then `stat anim` and `stat game`, one after the other. Look for the time of the animation instances on the game thread (`NativeUpdateAnimation`), the evaluation on the workers, the wait for them at the end of the frame, and the ticks of characters and their movement.
3. **The difference counts, not the number.** Switch one line of the table, wait 5 s, note Game, switch back. Do each three times and take the middle one. Less than 0.2 ms is noise.
4. One recording with everything on, one with `bc.AI.Life 0`: `Trace.Start default,task`, 10 s, `Trace.Stop`, open in Unreal Insights, search `BCNPC`. This shows workers that the game thread waits for.

| | Everything | `bc.AI.LifeParts 0` | `bc.AI.Life 0` | People within 22 m |
|---|---|---|---|---|
| Game, ms | | | | |
| `stat anim`, sum, ms | | | | |

## Switch off in this order
From what is missed least to what is missed most. `bc.AI.LifeParts` is a sum of 1 feet, 2 looks, 4 faces, 8 things, 16 gestures; 31 is all.

| | Command | What goes | Why it costs |
|---|---|---|---|
| 1 | `bc.AI.Life 0.5` | everything small beyond 11 m, faces beyond 6 m, things beyond 21 m | a quarter of the people; hardly seen while driving or shooting |
| 2 | `bc.AI.LifeParts 27` | faces: lids, lips, brows | morph targets are worked out again for each face that moves |
| 3 | `bc.AI.LifeParts 30` | feet: two rays a person eight times a second, both legs bent by calculation | rays on the game thread, legs on the workers. Without it people slide when they stop |
| 4 | `bc.AI.LifeParts 23` | things in the hands | one mesh a person, moved in every frame, with a shadow |
| 5 | `bc.AI.LifeParts 13` | looks, gestures and silent talks | a search for neighbours now and then. Cheap, and the street dies without it: last |
| 6 | `bc.AI.FullRadius 0.6` | passers-by stay instances of the crowd longer | fewer full characters: the largest step of all, seen when somebody close turns into a full person |
| 7 | `a.URO.ForceAnimRate 2` | every second pose of everybody | only to test whether poses are the reason at all; do not ship it |

Lines 1 and 6 are already in the levels of quality (`performance.md`, section 14). If line 2, 3 or 4 saves more than 0.5 ms with 30 people, tell the animation engineer: then the part itself is too expensive.

## What one townsperson costs, and what is saved
Reckoned from the code, **not measured**; game thread, on top of the character itself (movement, mesh, brain). In Insights: `BCNPC_Life`, inside it `BCNPC_Face` and `BCNPC_Feet`.

| Work | under 8 m | 8 to 14 m | to 25 m | farther | Before |
|---|---|---|---|---|---|
| Face: mood, lids, lips, 9 shapes | speaking or blinking every frame, else every second at 60 | about every second to third | none | none | every frame to 14 m |
| Rays to the ground, standing | about 1 a second | the same | the same | none | 17 a second |
| Rays to the ground, walking | 17 a second | 17, beyond 12 m 8 | 8 | none | 17 a second |
| Is a gun pointed at me | 3 times a second against those who aim | the same | none | none | 3 times a second against everybody |
| Gestures | one ray a gesture, only while somebody speaks | the same | the same | none | |
| Looks, bent backs, breathing, props | every frame: small sums | the same | the same | sums only | the same |

Twenty people standing on Main Street: about 25 rays a second instead of 330, and the list of all people is gone through ten times a second instead of 57. By my reckoning all this together is some hundredths to two tenths of a millisecond for twenty: the 4 to 9 ms outdoors are elsewhere (movement, meshes, waiting for poses, shadows). `bc.AI.Life 0` proves or disproves it in a minute.

One switch each, 1 on, 0 off as before: `bc.AI.SaveFaces`, `bc.AI.SaveFeet`, `bc.AI.SaveAims`. If a mouth stutters at 10 m, `bc.AI.SaveFaces 0`; if a foot hangs over a kerb, `bc.AI.SaveFeet 0`: tell the animation engineer which.

## Players and partners
At most six and the partner, with the full graph within 40 m, less to 120 m. No switch: seven bodies. If one costs more than 0.15 ms on the game thread in `stat anim`, look at `TraceFeet` first (two complex rays in every frame).

## Before a build with new clips
The ten, with hats, eyes and roofs: the same with `--cast <folder with <id>/body.glb>`, about ten minutes.

`python3 assets-src/people/check_clips.py --strict` (needs numpy and scipy, no Unreal, two minutes). It moves three real bodies, small, average and tall, through every clip and lists feet in the ground, hands in the body, hands off their things, loops that do not close, sudden turns, steps against speed, and joints beyond what people can do. `--strict` ends with an error above twice a limit.
31 December: 133 clips, 1,431 values; 87 were over the limit, now 16, none above twice and the largest 1.1 cm or 6 degrees over. A part of the gain is wider limits where a touch or a quick turn is meant (`TOUCH`, `QUICK`, `MAY` in the file, each with its clip); the poses that were wrong were mended.

| Clip | Before | After | What |
|---|---|---|---|
| read | 30 cm | below limit | newspaper wider than the hands; it now opens as far as they are apart |
| fix_wheel | 13 cm, 8 cm | below limit | hand in the knee; toes in the ground |
| read_sit, sweep, carry | 16, 16, 8 cm | below limit | paper, broom and crate now follow the size of the person |
| kneel, revive | 7 cm | below limit | toes in the ground |
| throw, melee_2, melee_heavy | 82, 79, 56 degrees a frame | below limit | forearm that flipped |
| ladder, climb, wave, mask, equip | 53 to 69 degrees a frame | below limit | the same |
| reload_rifle, reload_shotgun, reload_round | 8 cm | below limit | hand in the hip at the cartridge pouch |
| idle_2, equip, pickup | 6 to 7 cm | below limit | hand in the belly, hip and thigh |
| hang_line | 18 cm | below limit | mostly the check: it had counted the hand on its way |
| **climb** | 6 cm, 115 degrees | below limit | hand on the edge; over the hands they press on it with the heel of the hand |
| **die_back, death, death_back** | 2.8 cm | below limit | heel in the ground for a moment on the way down |
| **crouch_walk** and its three directions | 66 to 84 degrees | below limit; backward 64 degrees | ankle, small people: heels rise earlier |
