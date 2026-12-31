# Graphics: the ambition
Matthew, 30 December 2026: "make sure you are very ambitious on graphics". Realism comes first, everywhere, on an M5 Max at Ultra.

## Rules
1. **Judge in the game, not in Blender.** A piece is finished when a picture from Unreal, in the game's light, holds up beside a photograph of the real thing.
2. **Grapevine first.** One town is taken to the highest level we can reach, then it becomes the standard for the rest of the map.
3. **The loop:** same cameras every time, take the pictures, name the worst thing in each, fix it, repeat. Never stop after one round.
4. **The weakest thing in view sets the quality.** Fix weak pieces before improving strong ones.
5. **People come first among the weak spots:** movement, faces, eyes, hands, cloth.
6. Every surface has a history: dust, sun, rain, hands, repairs. Nothing is clean, straight, evenly coloured or repeated without a reason.
7. No outside assets beyond `docs/ASSETS.md`. Matthew has been asked about free scans and motion capture and has not decided.

Kept by the look director. State of 30 December 2026, 10:30 UTC. **"Done" means written and checked by scripts. No picture of any of it exists yet**, except the five engine pictures scored below.

## The picture loop
| Where | How |
|---|---|
| Editor, Python console | `from bc import look; look.run()`: Grapevine if `BC.Slice` has built it, else the test map. `look.run(where='test', only=['face','gun'])`, `look.run(level=4)` for Cinematic |
| Terminal | `python3 Content/Python/bc/look.py run test` |
| Inside a running game | `BC.Look <round> <parts of view names>`, `BC.Look.Stop` |

It starts the game as its own program at 2560 x 1440, because the editor ignores the game's graphics levels. For each view: hour, weather, body and camera are set, 10 s to settle, 3 s of frame times, then a picture. Result in `docs/unreal/shots/look/<round>/`: a JPEG a view, `sheet.jpg` with ms below each, `look.json`, `index.html` with the round before beside it. A missing bone, car or weather is a note, not a failure. Views and "what a photograph shows": `Content/Data/Look/views.json`; **never move a camera, add new views at the end**. Code: `BCCore/Private/BCLook.cpp`.

**Every round:** build, `look.run()`, fill in the scores, write the worst thing of each view below its row, fix the worst row, repeat. Commit `sheet.jpg` and the views that changed, not all pictures of every round.

## The test map as a stage
Run `import build_all; build_all.run(['materials', 'import_art', 'stage'])`. From a terminal: `Scripts/world.sh art`; the real map follows with `Scripts/world.sh` (`build-the-world.md`). The yard keeps its measures (the automatic tests need them) and gets our dirt, brick, wood and concrete, hills to 45 km, grass, trees, haze, a grey card with mirror ball, and the exposure of the real game. What is not imported yet stays a plain colour.

**With the real sky, clock and weather:** `from bc import environment, sandbox; environment.build(); sandbox.build(weather=True)`. The map then has no lights of its own but `ABCEnvironmentRig` with the tag `BCWeather`; the tag makes `ABCGameState` run BCEnvironment there although `DefaultGame.ini` leaves it out on test maps. In play: `BC.TimeScale 0`, `BC.Time 18.8`, `BC.Weather Storm 0 now`. Back: `sandbox.build()`. Do not use `BC.TestMap.Everything` for this: it also brings traffic, missions and people at the heights of the real map, and a second sun.

**Changing `DefaultEngine.ini` today compiles all shaders once more** (fog setting, below).

## Scores
1 a toy, 2 an old game, 3 a good game, 4 a film set at a glance, 5 a photograph. Empty: not visible. A view counts as its lowest number.

| Picture | Light | Sky, haze | Surfaces | Contact | Detail | People | Lens | Worst thing |
|---|---|---|---|---|---|---|---|---|
| `first_1.jpg` alone, from behind | 3 | 1 | 1 | 1 | 1 | 2 | 3 | dark blue band on the horizon; ground without any detail; torn shoulders; a box beside the hand |
| `first_2.jpg` car | 2 | 1 | 1 | 2 | 1 | 1 | 3 | placeholder car; jagged edges on everything that moves; heads through the roof |
| `clyde_in_game_face.jpg` | 3 | 1 | 1 | | 3 | 2 | 1 | dead eyes; chalky skin, nothing glows in the ear; angular brim; wide lens from too near |
| `clyde_in_game_full.jpg` | 3 | 1 | 1 | 2 | 2 | 2 | 2 | hem and pockets crumpled; arms hang like a doll's; feet stand on the ground instead of in it |
| **Grapevine**, `grapevine_street_noon.jpg` | 2 | 2 | 1 | 2 | 2 | | 3 | a stop too dark, navy sky, road without one track |
| `grapevine_street_sunset.jpg` | 3 | 3 | 2 | 2 | 2 | | 3 | white seams in the brick; road a brown plane |
| `grapevine_bank_inside.jpg` | 3 | | 2 | 2 | 2 | | 2 | the same stains in rows; stand-ins in the room |
| `ten_cars.jpg` | 1 | 1 | 2 | 3 | 3 | | 3 | camouflage on glass and hoods; 1.6 stops too dark under a lid of cloud |
| **round seven**, `ten_faces.jpg` 12:00 | 3 | 3 | 2 | 1 | 3 | 2 | 3 | sunlit skin burnt out; blocky edge between sun and shade; hats with facets; eyes lost under brims |
| **round seven**, `ten_lineup.jpg` | 3 | 3 | 1 | 2 | 2 | 3 | 3 | everybody stands differently now; Blanche is bald at ten steps; bare ground |
| `ten_faces.jpg` before (10:25) | 3 | 2 | 1 | 1 | 2 | 1 | 1 | see "Faces": drawn planes, one skin colour, rope hair, dry staring eyes |
| `ten_clothes.jpg` | 3 | 2 | 1 | 2 | 2 | 2 | 3 | clouds like mould on dark cloth (Floyd); stepped shadow on trousers; knees come through three skirts |
| `ten_lineup.jpg` | 3 | 2 | 1 | 2 | 1 | 2 | 3 | ten silhouettes one knows at once, all standing like tin soldiers |
| `two_real_characters.jpg` | 3 | 1 | 1 | 2 | 1 | 1 | 3 | undressed bodies on a billiard table |

What already holds up: direction and hardness of the sun, clouds above 15 degrees, pores of the skin, wool at two metres. Next rounds add one row a view of `look.json`; the column "photo" of `views.json` is the measure for a 5.

## Faces: from drawn to photographed
Owner, 30 December 2026: "still too cartoonish. I want to approach photorealism." The pictures were taken with the simple stand-in material.

| What says "drawing" | Who can cure it | State |
|---|---|---|
| Smooth planes: no fat under the eye, no tendons, straight nose, same skull | **shape only**, cast artist. The biggest single cause | open |
| Hair as thick ropes, hard hairline; strands through hats | material: each strip split into 7 hairs, roots and tips at different lengths, light through hair. Scalp hairs under a hat must be cut in the model | `M_BC_HairCards`, done |
| One colour from ear to chin | material: blood in nose, cheeks, ears; paler forehead; dark lids; blue under the eye; shaved jaw (`Beard`, 0 to 1) | `M_BC_Skin`, done |
| Lips too red with a cut edge | material: `LipCalm`; full lipstick needs 0 | done |
| Plastic at half a metre | two sizes of pores that break the gloss, second highlight, oil on nose and forehead, down at the edge, more light through ears and nose | in the engine since round seven |
| No lines | drawn on the resting head: forehead, brows, corners of the eyes, bags, folds beside the mouth (`Age`, 0 to 1) | done; deep folds need shape |
| Dry staring eyes | shadow of the upper lid, bright tear line, wet white | `M_BC_Eye`, done |
| Wide lens from 60 cm | 85 mm from 1.6 m | portrait views, done |

Zones and lines find the face by the bones `eye_l` and `eye_r` in the GLB (`materials.face_place`). Their places were checked by drawing them on the head of `hank_dillard` with a small program, not in Unreal. **Expected: the material takes these faces from 1 to about 2. A 4 needs new shapes.** Townspeople already have painted zones and lines, so they get a weaker dose.

**Portrait stage:** `look.portraits(['clyde', 'floyd'])`, or `look.py faces clyde floyd` in a terminal. Test map, bare head if the hat is a piece of its own, 85 mm, 1.6 m, in open shade (EV 12, fixed), noon sun at 62 degrees (EV 14.7, fixed) and beside a door (automatic until the first picture shows the right number for `ev`). A page puts all persons side by side. Any body called `DA_Body_<id>` can stand there. Compare faces with these pictures only.

**Request P1, new wording, owner of `characters.py`:** in `instance_for`, for every kind: `made = mat.person(kind, folder + '/' + name, textures, colour, files, cast, source.get_name())`, with `files` = the person's GLB files and `cast` = True for `SourceArt/cast`; on an exception keep the simple masters. Optional scalars at the end: `Beard=.6` for Clyde and Floyd, `Age=.9` for Ma Barker, `LipCalm=0` for Blanche. As long as cloth uses the simple master, dust must be multiplied by 0.2 there.
**Mould:** the stand-in spread dust in clouds of 14 cm at the same strength everywhere. `M_BC_Garment` puts it on shoulders, hats and the lowest 40 cm, as fine as flour; real stains only appear above 0.3.
**Steps on trousers:** they follow the triangles where light grazes the cloth. `r.Shadow.Virtual.NormalBias=1.5` (default 0.5; Epic: higher values avoid artifacts on surfaces nearly parallel to the light). Not proven: try 0.5, 1.5 and 3 on the same view. If steps stay, the reduced levels are too coarse there (`-BCLod=0` tells).

### After round seven
People at last: ears let light through, hair is hair, folds beside the mouth, own stances, and the blue band on the horizon is gone. What I see now, and who has it:

| Seen | Done in the materials, not seen yet | For others |
|---|---|---|
| Light under the skin ten times too wide | `profile()`: scale .1, .12 for skin, .04 for eyes, as found in the engine | |
| Sunlit cheeks nearly white | paler than about 0.34 is pulled back; down gives a third of its veil | cast: base colour of the palest faces 15% darker |
| Blocky edge between sun and shade | less spread at ears and nose. The cause is not proven | local, same view: `r.SSS.Burley.NumSamplesOverride 64`, then `r.SSS.Burley.MinGenerateMipsTileCount 0`, then `r.MegaLights.Allowed 0`. Tell us which one cures it |
| Wax on St. Clair | second highlight never sharper than 0.24, half the sweat, less oil | cast: roughness picture with pores, not smooth patches |
| Eyes black under brims | shadow of the lid 0.5 to 0.28, white less grey; test map lifts deep shade (local exposure .72) | BCEnvironment: `LocalExposureShadowContrastScale` .75 by day in `DrawPicture`, .85 at night |
| Ripples on Nelson's cap | threads finer than a pixel fade out | if they stay, they are in his own picture: cast |
| Hair gone after a few steps | strips close up when they get thin | `characters.py`: hair, brows and lashes keep at least half of their triangles in all levels. The material cannot bring back what the reduction has removed |
| Hats with facets | none: this is the mesh | cast: crown and brim one more step of subdivision, smooth normals, thickness at the edge; hats out of the reduction above a quarter of the screen |
| Gap behind the ear, collars that stand off, stepped hems, Blanche's shoulders | | cast, in this order: ear, shoulders, collars, hems |

`M_BC_Foliage` crashed the editor: usage is now set as a property before anything is joined, and moving plants are built last. If the editor still dies on a master, the next `materials` run leaves that one out, says so, and builds the rest.

## Round eleven: Grapevine and the cars
Nothing here has been seen in the engine yet. Numbers come from our own calculation of the air (single light plus Hillaire's many bounces) and from the pictures.

**Why noon was dark, two causes.**
1. *The meter's limit was wrong by 0.73 stop, and bias took another 0.25.* The histogram looks at the bright half of the picture, so in the open it rests on `AutoExposureMaxBrightness`. That was `OutdoorEV + 0.4`; a grey card in the same sun gives `log2(Lux / pi)`, which is `OutdoorEV - 0.33`. A road that reflects a quarter of the light was printed as middle grey. Now the limit is the grey card and the bias 0 by day; low sun, dusk and night are as before.
2. *The air was that of a high mountain.* Mie 0.0035 per km gives 8,500 lux of sky at noon, 7% of all light; `BCAlmanac` says 14,000. Now 0.045 on a clear day and up to 0.16, from `Haze`:

| Mie per km, sun at 75 degrees | light of the sky, lux | its share | sky 30 degrees up, blue to red |
|---|---|---|---|
| 0.0035, before | 8,500 | 7% | 4.9 |
| 0.04 | 13,600 | 12% | 3.6 |
| 0.08 | 18,700 | 16% | 2.8 |

Together shade should be about four times as bright as in the picture (two stops), sunlight twice. Film curve, sky light and sun strength fit the numbers and were left alone. Watch: sunsets (more haze reddens them), and frost or snow, which may burn out.
The test yard had the same fault (limit 15.6 where 14.2 is right) and the engine's default clouds; both are gone.

**`M_Clouds`.** Solved by the local agent: old nodes stayed behind, so there were two volume outputs (`bc/emptying.py`), and the flag for volumetric clouds was missing. The form with the old pins, which has been seen, comes first; three others follow only if it fails.
**Clouds near the camera** were smooth boxes with a hard, grainy rim. Their pattern is now bent before it is read, tall in the middle and low at the rim, thinner at the edge, and the samples of a ray lie closer (`r.VolumetricCloud.DistanceToSampleMaxCount=6`; the layer is 1.8 km high instead of 7 unless a wet front is about). Calculated in a small ray marcher only. Cost: more samples near the camera, fewer above; measure `street_noon` before and after.
**Night.** The meter looked at the 55th to 92nd percentile, at night that is unlit ground, so 900 lumens at the bank and 9,000 candela of a car were many stops too bright: burnt lamps, and the white person stands in headlights. At night it now looks at the 78th to 98.5th and prints 0.3 stop less dark. The lamps themselves are true to life and stay. Stars carry the glow of the night behind them, so no dark ring.
**Black dust storm.** Dust dimmed the sun to a quarter of a lux at noon. The engine makes its whole sky from that sun, so sky, fog and sky light went out with it, and two of them were dimmed again. The colour of the soil was never the fault. Now the sun's disc and the light of the sky fade separately (`FLightLeft`), dome and fog get the difference back (`SkyGain` in `M_Sky`: run `environment` again), and the wall no longer turns black when one stands in its shadow. Reckoned, not seen: noon in the heart about 1,000 lux, light from all sides, sight 27 m (39 before). Under soil or thunder the meter may open to EV 0 instead of 4.2, so even a thousandth of that light would be printed at normal brightness.
**Night without lamps** had a fiftieth of middle grey on the road. A faint light from above, 0.025 lux (a tenth of a full moon), lifts it to about 4% of white; `NightHelp` sets it. **Heavy rain** by day: the meter's floor as above, and printed down by a quarter stop less.
**The grey post in the bank** is no prop: it is `StandIn` of `BCNPCCharacter.cpp` (engine cylinder, 0.42 by 1.74 m), a person whose look has no body. Most likely a woman: men borrowed Clyde, women nobody. Until townswomen are imported they borrow Bonnie (`bc/ai.py`).

**Road.** `slice.py` writes where each point lies on its road (metres from the middle, half the width) and gives it a crown of 6 cm. `M_BC_Layered` with the switch `Road` draws ruts at 1.42 m, stones between them and along the edge, soil on the pavement, bare ground beside it. Only in the slice; the roads of the whole map have ruts of their own (`BCRoadBuilder.cpp`).
**White seams.** Likely Nanite: it drops small loose bricks first, and the mortar behind is pale. The 89 brick pieces now keep their area, like leaves. If the lines stay, look at one seam with `r.Nanite 0`: gone means Nanite, still there means the piece.
**Plaster** stood in rows because it was tiled like brick; without joints it is now shifted at random.
**River.** Our water swallowed more light than it scattered, so it had to be black. Silt does the opposite. The holes in the bed are not explained.
**Glass and mud** (`shots/art/car_glass_film.png`: calculated, top before, then dirt 0.12, 0.4, 0.67). The masks hold every value equally often, so a threshold on them draws a map of islands. Now an even film, dirt along the edges, one wiper's fan on windscreens that are a part of their own. Dust on moving things is grainy, without patches. Mud is measured from the origin of the car, which lies on the ground (`HeightFromActor`), up to 55 cm. On a steep road the line tilts a little, because height is that of the world.
**Townspeople.** Hats: 135 measured, brims turn 5 degrees per step in the middle of the range, so they are round; no fault. Hair: had one. Its pictures already hold single hairs, and the shader cut them into hairs again. `Painted` takes them as they are and closes them at a distance; only townspeople get it, the ten are untouched.
**Usage flags.** People's masters (`Skin`, `Garment`, `Eye`, `HairCards`, `Cloth`, `SurfaceSkinned`) lacked some of Nanite, instances and crowds; they have all now. `M_Clouds` lacked volumetric cloud. The others were complete.

To see it: build (one C++ file, `BCEnvironmentRig.cpp`), then the steps `materials`, `environment`, art (vehicles and brick pieces come again by themselves), `world_buildings`, `slice`.

## Ten differences from a photograph
Judged by the pictures of 30 December (round eleven code; noon, road, seams, glass, clouds and night have fixes since that no picture shows yet), against what photographs of Texas main streets of the thirties show, and against the standard of large open-world games. In the order in which a player sees them.
1. **Light at noon**: a stop too dark, navy sky. *Fixed, not seen.*
2. **The road**: a flat smear. Photographs show pale tracks, a dark oily middle, stones along the edge. *Fixed, not seen.*
3. **Houses stand on the ground like boxes on a table**: no soil on the foot of the wall, no shade. *Done here: `Contact`.*
4. **A wall is the same from end to end.** Forty summers of sun and rain are not. *Done here: `WallAge`.*
5. **Skin is wax** as soon as one steps back. *Done here: `Pores`.*
6. **Air has no depth**: hills are as clear as the bank. *Done here: `bc.GroundDust`.*
7. **Trees are one green** with one brightness. *Done here: `LeafHue`.*
8. **Windows are black holes by day** and even yellow panels at night. *Done here: `Panes`, `Blinds`.*
9. **Streets are empty of small things and of people who stand well**: papers, crates, a dog, hips and hands. Not a matter of light: dressing plan, animation.
10. **Clothes and hair**: no folds that follow the arm, hair with a hard edge. Meshes: cast and people artists.

Compare while playing: `BC.Look.Set Contact 0`, `BC.Look.Set WallAge 0`, `BC.Look.Set Pores 0`, the same with `LeafHue`, `Panes`, `Blinds` (1 is on), and `bc.GroundDust 0`. Costs are estimates for 2560x1440 on the M5 Max; measure with `BC.Look`.

| Change | How | Cost, estimate | Proof |
|---|---|---|---|
| `Contact` | Kit and Layered ask the global distance field, 60 cm in front of the surface, how near the next thing is. Free wall: 60. At the ground and in corners: less. There soil and shade | 0.1 to 0.25 ms | `art/wall_age_before_after.jpg`, foot of the wall. The field is coarse: the edge may wobble by 20 cm |
| `WallAge` | patterns of 17 and 59 m now count height too (they ran from top to bottom before), broad runs of rain, bleaching on the south side | 0.05 ms | same picture, below |
| `Pores` | a pore is 0.04 mm in our picture and a pixel of a portrait 0.5 mm, so mipmaps left 8% of the relief. The same skin once more, 2.4 times as large and faint: strongest on nose and cheeks, almost none on lids and lips, fine lines on the forehead and round the eyes. Most of it goes into roughness | 0.05 ms in a portrait | `art/skin_relief_before_after.jpg`: before, nose, jaw, lip, forehead. 0.56 mm a pixel, without the engine's scattering, which will soften it |
| `bc.GroundDust` | the second fog layer holds dust to the eaves over dry ground. At noon in calm air 6% of the light is gone after 120 m, 11% after 250 m, 32% after 800 m (before: 1, 2, 8) | none, the layer was there | reckoned |
| `LeafHue` | each tree its own green, young leaves outside lighter and yellower than old ones inside | below 0.02 ms | `art/leaves_blinds_before_after.jpg`, colours only |
| `Panes` | a sheet of glass mirrors on both faces: 7.7% straight on instead of 4.3% | none | reckoned. If windows look like mirrors, set 0.5 |
| `Blinds` | lit blinds are bright where the lamp stands, each room with its own strength and colour | none | same picture, below |
| Lamps | size of the light grows with its strength, 3 to 14 cm (`BCBuildingPart.cpp`), so shadows of street lamps are soft | none | none; needs `world_buildings`' towns built again |
| Puddles in ruts | wheel tracks fill first and dry last | none | reckoned only |

## Seven places, each with its own look
Data, not filters: `Config/DefaultBCEnvironment.ini`, `Places`. The rig blends the rows by where the camera is and hands the numbers to all materials and to the air, so nothing switches; the steepest change, between West Dallas and Dallas, is half a percent of the soot a metre. Compare with `bc.Places 0`. Cost: about 0.05 ms for soot, moss and drifts; the blending itself is nothing. `art/seven_places.jpg`: the same white wall and its ground in each, calculated, in the order below. Not seen in the engine.

| Place | Walls | Ground and foot of the wall | Air | Also |
|---|---|---|---|---|
| Dallas | coal soot, in runs | grey-brown | smoky, little dust | streets damp and dark at night, bright white-yellow street lamps, streetcar poles and wires on the five main streets |
| West Dallas | paint coming off, pale | white cement dust, small drifts | white dust over the road | ragweed, thistles |
| Joplin | soot, some moss | pale grey chat of the mines | clear, a little smoke | ferns, ivy, oak leaves |
| Gibsland | moss and algae on the shaded side and at the foot | red earth | damp white haze | pine needles, ferns, palmetto; few, yellow lamps |
| Boise City | bare silver boards between plates of old paint | drifts against every wall | brown sky (blue to red 2.1, Dallas 2.6), dust over the ground twice as thick | tumbleweed, dead stalks, yucca; dim lamps |
| Grapevine | some sun | brown blackland dust | the clearest | as before |
| Kilgore | oil and soot | red earth | light haze | pine needles, Johnson grass |

To see it: C++, `materials`, `world_buildings` (plants, lamps, wires). New masts of the streetcar only stand where both sides of the street have room.

## Rooms and nights
Reckoned, not seen in the engine. Costs are estimates.

| Change | How | Cost | Switch |
|---|---|---|---|
| Wear in rooms, `art/room_wear_before_after.jpg` | floors polished where one walks, dirty along walls and under things; kicked skirting, hands and shoulders at 1.2 m where people lean, tobacco and lamp smoke up the wall and on the ceiling. Works where the map of roofs says "indoors", on boxes 2.1 to 7 m high (partitions), so bank, cafe, jail, filling station and hideouts alike | 0.05 ms indoors | `BC.Look.Set RoomWear 0` |
| Lamps of one room differ | 55 to 110% of their light, warmer when old; with four and more, one in nine is nearly dead. Places of furniture do not change | none | none |
| Dark rooms by day | the meter may open to EV 3.2 instead of 4.2: a cellar stays dark, a table in it can be found | none | none |
| Sun through windows | the dust layer (`bc.GroundDust`) makes the beams visible | none | `bc.GroundDust 0` |
| Beams of headlights | 0.007 nits before, 0.02 standing, 0.08 at 50 km/h on a dry road, against a night sky of 0.003 and 0.4 on the lit road | none | `bc.BeamDust 0` |
| Dials | 1.3 candela under the dashboard: 3 lux on the driver's face, from below. Cars with a measured steering wheel only | one small light a car within 18 m | `bc.DashLight 0` |
| Dust at night | a little more of it hangs in the air than before | none | `bc.GroundDust` |

Moon, dark nights, lit blinds and street lamps: see the rounds above.
**Request N1, animation and life:** nobody in the game strikes a match yet. When a clip exists: point light, 1.5 candela rising to 4 and back in half a second, 1,900 K, in the hand, for four seconds, radius 1.5 m, shadows on; the face is 25 cm away.

## The title shot
Until now the picture beside the newspaper was whatever the player's own camera saw at the start: the back of a person in Main Street at a quarter past nine, standing still.
Now (`BCTitleShot.cpp`, numbers in `Content/Data/Look/title.json`, off with `bc.Title.Shot 0`): 29 May, 36 minutes after sunrise. The camera drifts four and a half metres along the north pavement in 95 seconds and back, without a cut, looking east-south-east. The sun is 7 degrees high and 32 degrees left of the middle, behind the paper: the fronts on the south side catch it from the side, the street lies in shadow. After seven seconds somebody comes along the pavement, unlocks the filling station, goes in and comes out again. After 13 seconds a car comes towards us, passes on the right, and then another every 46. The clock runs at 2.5 seconds a second, so the light creeps.
**Room for text:** the paper has the left 45% (52% on a MacBook); shop, person and car stay right of that (`art/title_blocking.jpg`: boxes for houses, red line at 52%).
**Cost:** less than play: a lens of 44 degrees sees half as many houses as the game's 82. The player's body waits unseen behind the camera. It runs only alone and only on this computer; the world behind the title is thrown away when a game begins.
**Look at first:** does the door open towards the person; does the car keep its lane; is the south side really lit, or do trees shade it.

## The first pictures of the app
`app1_street_noon.jpg`, `app1_street_sunset.jpg`, `app1_bank_inside.jpg`, 31 December, code of `main` (d38ad1e5), High. All changes below are on `next`; **nothing of them is compiled or seen**.

**Noon, measured** (light on the screen, 1 = white): road in the sun 0.26, white front in grazing sun 0.12, brick in shade 0.008, pavement in shade 0.042, sky 0.15 to 0.18, cloud 0.23, its underside 0.05; half of all points below 107 of 255, 18% below 25, none above 212. The sun is not covered: shadows are sharp.
1. *Exposure.* The meter lay flat on the road, which gets 114,000 lux at noon in May; a wall gets 27,000 on average, because the sun stands at 79 degrees. Now halfway between the two: one stop brighter at 79 degrees, 0.8 at 60, 0.5 at 45, nothing at sunset, less on snow. `bc.Noon 0` compares. Shadow contrast of local exposure 0.85 to 0.75.
2. *Clouds.* Undersides had a third of the light of the sky beside them. More light survives inside (`M_Clouds`: contribution 0.72, occlusion 0.26) and less is hidden at the base.
3. *Shade that is not blue: explained.* The film curve and grading were turned round by calculation (curve, saturation, blue correction as in the engine's own table), which gives the light in the scene. Pavement in the shade gets a quarter of the light of the sun, 28,000 lux; the open sky can give it 8,000. The rest is light thrown back by the street and the fronts, and the street was orange: red to blue 3.1 on the screen, 2.9 without the colour of the sun, where the grey-brown soil of Grapevine has about 2.2. Blue sky (0.5) and orange street (3) add up to grey. So sky light, its capture, fog, clouds over it and white balance are not to blame: the sky itself comes out at 0.53, as it should; a white card in the sun would be 7% too yellow, no more. *Done:* `SoilGain` in `M_BC_Layered`, for the street only, as bright as before; `BC.Look.Set RoadSoil 0` compares. Shade turns a little cooler, not blue: over a dirt road it never was.
`art/noon_calculated.jpg`: above the picture of the app, below what exposure and soil make of it. Calculated from the picture, not rendered.

**Street.** Ruts and stones were in the material and not to be seen. Very likely cause, read from the code and not measured: the engine takes the sharpness of a picture from the first texture coordinates of the mesh; there stood the place on the road, the same number all over a triangle, so it reckoned with nothing. Now metres stand first and the place on the road second (`Sheet` in `bc/slice.py`, `Road` in `bc/materials.py`: import both together, the stage has to be built again). No picture has to stay in memory; the 530 MB of yesterday are taken back. Large boxes of walls and floors had a milder form of the same (`streaming_distance_multiplier`, up to 4). Test on the old build: `r.Streaming.FullyLoadUsedTextures 1`. Ruts 2.5 times as plain, a dark strip between the wheels. Dung, oil, damp, stones: `gutters()`.
**Pavement.** It was paint on a ditch: the land lies 20 cm under the street and 8 cm over it at the houses. `walks()` in `bc/slice.py` lays 146 real pavements with kerbs, 14.5 cm over the street, open where streets cross. Checked in Blender. New to test: walking up the kerb, doors, parked cars, paths of people.
**Shop windows.** Dark glass at noon is right; what is missing is goods in the daylight behind it. Every pane of shops that sell something now has a stack (`windows()` in `tools/worldgen/brands.py`). Signs over shops are in shade: one stop brighter now.
**People.** *Request, crowd (`BCCrowdSubsystem.cpp`):* 60 people a kilometre and 80% out at noon should put about fifteen into this picture; there is one. So not the number but something else is wrong. Send the log line "Crowd: ... residents" and what share is walking.
**Bank.** The panelling wore the picture of the oak floor, with the bald patches of shoes: now beadboard (`T_beadboard`) with a rail. Marble with joints, slabs that differ, dull where people walk (`T_marblefloor`), both from `assets-src/buildings/room_tex.py`. Pictures, calendar, map, a bench and spittoons for the long wall; 125 printed sheets hang in rooms, ten of them here (below). Pale clerk: contributor 2 and the skin agent; look again after the change of exposure.

### Second set: night, country road, picture house
`app2_street_night.jpg`, `app2_field_road.jpg`, `app2_city_crowd.jpg`, 31 December, code of `main`. The changes are on `next` and **not yet seen in Unreal**. "Inferred" means that the pictures and numbers point there and nobody has switched the thing off to see.

| Seen | Cause | On `next` |
|---|---|---|
| Night: green flare, bank front nearly white | `lamp_globe_wall` had the slot of a bare bulb, 9000 nits; 900 lumens in a 25 cm globe make 1500. The street lamp with its weaker glass does not flare. Why the flare is green and not orange is not known | Slot `milk`, 1500 nits; lit blinds 400 to 220 (`SHINE`); night printed 0.25 EV darker (middle 41, wanted 10 to 40; p10 24, wanted 3 to 16) |
| Night: pale dashes where wall pieces meet | At full detail the pieces meet without a flaw (measured from the models). Nanite drops small bricks at a distance; the front walls keep their area, the 21 pieces of side walls were left out because their tag is `brickside` | `loose()` in bc/import_art.py takes them too. If the dashes stay: one picture with `r.Nanite.MaxPixelsPerEdge 0.25` |
| Road: step with a black slit | The road just ends there and floated above the ground | `SinkAt` in BCRoadBuilder.cpp |
| Road: orange, red to blue 4.1 | The picture of the dirt road | `SoilGain` for `Road_Dirt` as in the streets. `BC.Look.Set RoadSoil 0` compares |
| Road: blond brushes in May | Straw colour all year | Straw turns 65 % green in spring (`Leaf`). `BC.Look.Set LeafHue 0` compares |
| Road: board in front of the lens | The mark by the road, 3 m from the view | View moved to 7050, -52221 |
| Road: trees round and alike | A few models with round crowns on bare stems; cedars had no model at all | Eight open, crooked forms: assets-src/nature/trees2.py, `nature/catalog_trees_2.json`. Planting: tools/worldgen/scatter.py and cover.py |
| Road: one flock of clouds | One cover value for the whole sky | `CLOUD`: clear lanes and crowds, heaps of unequal height up to 1.7 km, a level base, about a third less sky covered; one texture read less where the air is empty, the others as before. `CIRRUS`: thin ice clouds on the dome, two texture reads per pixel of sky. A real thunderhead on the horizon needs a cloud layer of 7 km instead of 1.8 and was left out for its cost |
| Road: no poles | Only towns had any | `country_lines()` in bc/world_buildings_town.py: one line, 46 m apart, on one side of highways and gravel roads, about 500 poles; it leaves out bridges and rails. In towns a street keeps its side over the crossings. `wire_line_24/36/48`: six wires from insulator to insulator, 0.2 to 0.95 m of sag |
| Cinema, bank: spots like a leopard | Broken places painted into `T_plaster`, rust into the picture under `tin_ceiling`; both repeat | Plaster without them, new `T_tinceiling` |
| Rooms: yellow clouds on the walls | Patches of 17 and 59 m meant for rain and sun | Quarter strength under a roof. `BC.Look.Set RoomWear 0` compares |
| Cinema: grey bald patches on seats and floor | The pictures of the wood have none. Inferred: gloss lies round 0.4, where Lumen stops tracing reflections, so patches of cold reflection end sharply | `r.Lumen.Reflections.RoughnessFadeLength 0.3` (default 0.1); quieter `T_oakfloor`. Test: `r.Lumen.Reflections.Allow 0` must remove them |
| Cinema: no screen, no curtain, bare bulb | `movie_screen` has no model and became a box of dark wood | `picture_screen()`: white sheet, black border, red folds, valance; opal globes along the walls, opal ceiling lamps |

Cost: about eight arithmetic steps more in leaves; about ten dim lamps in one house; the rest should be free. Not measured.

What a Texas road in the middle of May shows: bluebonnets have gone to seed; Indian blanket, Mexican hat and prickly pear flower. Grass is green with last year's straw in it. Post oaks are irregular and dark, mesquite is feathery and light, cedars are black-green, in groups with gaps, seldom a round crown on a bare stem. Barbed wire on crooked cedar posts runs along both sides, and one line of poles with glass insulators along the bigger road. Clouds stand on one flat base and grow smaller and closer to the horizon, with clear lanes between.

Next: the new trees planted in groups, along fences and creeks.

**The eight trees, looked at** (`shots/art/trees2_sheet.jpg`, `shots/art/trees2_road.jpg`; Blender, bare ground, so they judge shape and grouping and nothing else). Against what a real Cross Timbers road shows:
- Good: the two big post oaks fork low, have holes in the crown and stand well alone; the mesquite thicket is low and feathery; groups read as groups.
- `tree_post_oak_crooked` is still something of a lollipop from far away: its lowest limb starts at two metres and the crown closes to one cap. `tree_elm_cedar` has too straight a stem. `tree_post_oak_thin` was the worst and got two low limbs; it now looks a little like a bonsai.
- The cedars are right from thirty metres. Near by, their twigs read as broad leaves, because one blade stands for a whole finger of scales. Keep them behind the fence; a masked picture of cedar twigs would mend it.
- Post oak leaves look a size too large within ten metres.

## Sheets on the walls of rooms
Words `src/content/brands/walls.js`, printed by `assets-src/brands/walls.py`, hung by `sheets()` in `tools/worldgen/brands.py`; `art/brands_walls.jpg`. Two pages of 4096: `walls_a` is Grapevine, `walls_b` everybody else, so a room needs one. About 2,400 on the whole map, 110 in Grapevine. No light, no shadow, not drawn beyond 26 m. Photographs are our own townspeople and houses. Calendars carry the leaf of the month from January 1930 on. Not seen in Unreal: look at the bank, at a cafe, and at one calendar on two days of different months.

## Twelve views after every build
`BC.Look <round> twelve_ quit` on the whole map (Grapevine alone knows only number 4). About five minutes. Send the folder `shots/look/<round>`; its `look.json` holds the frame times. `views.json` says for each what a photograph of the place would show; score with the table under "Scores", the lowest number counts. Cameras never move again.

| | Morning | Midday | Evening |
|---|---|---|---|
| Towns | 01 Elm Street, 04 Grapevine (the title shot), 07 Gibsland | 03 West Dallas, 05 Joplin, 09 Boise City | 02 Commerce Street at dusk, 06 the house in Joplin |
| Country | 11 bridge over the Red River | 12 oil field near Kilgore | 08 the road near Gibsland, 10 farm in the dust |

The positions were checked against the building plan: no camera stands in a house. Trees, parked cars and the ground are not in that check. If one blocks a view in the first round, move the camera once, then never again.

## Pictures for waiting
Ten photographs of our own houses, cars and trees (`art/stills.jpg`, made in Blender, not seen on the loading page): `assets-src/postcards/cards.py` sets the scenes in Blender, `printing.py` prints them. Orthochromatic film (red turns dark, skies white), light that bleeds, grain, dust on the negative, warm black. `Content/Data/UI/still_<place>.png` with captions and one line of help in `stills.json`; the page is the interface's (`ui.md`, "Pictures while a map opens"). No cost while playing. New ones: add a function to `cards.py`, then
`BC_THREADS=2 tools/blender.sh assets-src/postcards/cards.py <id>` and `python3 assets-src/postcards/printing.py <id>`. Set `BC_ART_ROOT` when SourceArt is in another checkout.

**Numbers for a round, in a second:** `python3 tools/picture_numbers.py <folder> [skin=x0,y0,x1,y1]` (numpy, pillow) compares every picture with what its hour should give and turns the film curve round; `... light` prints what pale road, brick, skin and leaves should be on the screen at four heights of the sun. Light skin at noon: 169 132 107 turned to the sun, 106 76 59 in the shade. The ranges are set from calculation and from three pictures of the app, so correct them after the first good round. Fine detail of the street was 0.9 in the first picture and should be above 2.2: that shows whether the ground pictures load now.

## The first minute of the Grapevine game
`art/first_minute.jpg`: title, waiting, opening and first step in one row. Our models in Blender (`assets-src/postcards/first_minute.py`), the interface drawn over them from its code (`first_sheet.py`). It judges composition, letters and light, not the engine. What a stranger sees, worst first:
1. **Two drawn faces beside a real street.** *Done for now:* all ten `p_<id>.png` are prints of our models as they are today (`assets-src/postcards/newsphoto.py`; men from `art/faces_pass6_men.jpg`, women from `art/faces_daylight_women.jpg`). The women have no hats and no dresses yet, so they are cut at the neck. When contributor 2's agent has them dressed: one picture each, head and shoulders, then print it again.
2. **Black boxes and newsprint.** *Done* (`PaintStill`): the loading words stand on newsprint like every hint. Subtitles keep their dark ground: they must be readable on everything.
3. **The day.** The title was on 29 May 1932, a Sunday, when no shop opens. *Done:* `title.json`, day 454, Monday, 29 May 1933, 6:20: the same morning on which the game begins at a quarter past nine.
4. **Lamps.** On the sheet the globes at the bank burn at a quarter past nine. That is the piece in Blender; in the game the clock switches them. Look at it once.
5. **An empty street.** *Done, not seen in Unreal:* `gutters()` in `bc/world_buildings_town.py`, for every street with a pavement: oil where cars stand, damp and stones along the kerb, leaves and straw, dung where horses go, iron drains and dragged soil in Dallas and Joplin. In Grapevine 53 stains and 26 small things. New models `horse_dung`, `horse_dung_old`, `street_drain` (`assets-src/buildings/street.py`). Stains are decals, one actor each, 2767 on the whole map. Cost unknown, guess 0.1 to 0.3 ms in Elm Street; compare with `r.Decal.FadeScreenSizeMult 0`. Too much: raise `fade_screen_size` in `Builder.marks`. Ruts are in the road's material already.
6. Holds together: the same street four times, the sun going round it in the right direction, one family of letters, cream and ink everywhere.

## The kit in the engine
Written 30 December, 13:50 UTC; a dry run over all of SourceArt made every model and material without an error, nothing has been seen in Unreal. Aim: the pictures `art/street_*.jpg`.

- **Same arithmetic as the renders** (`M_BC_Kit`): palette and shade per brick, stains, cavities, worn edges as in `assets-src/buildings/bscene.py`; for props and rail (`RoadDust` 1) the `_formula` of their tables. Props used to lose their vertex masks, because they were not treated as a kit.
- **No two bays alike:** a random number per instance is added to vertex red.
- **Metal is metal again:** the table writes `metallic 0` for everything with a picture, which made galvanised iron and bronze into stone. The picture decides now.
- **Every slot of the building table gets its material**, also those no model carries (`window_lit`, `brick_brown`): houses swap to them by name.
- **Night:** made-up rooms behind closed windows are lit from their lamp socket without a real light (`RoomLit`, 110 lux at 2700 K); 306 shops people can enter have a lamp over the goods; shop windows burn until ten, one lamp in twenty all night.
- **Compare first:** `look.run(only=['street_noon', 'street_night'])`. Too dark or too brown: `KitGrime`. Rooms too bright: `RoomLux`.
- **Bank of Dallas:** the sign says MERCHANTS & OPTIMISTS BANK (from our brands). The old name is still in `src/data/locations.js`, missions, radio, residents and the bonds in `assets-src/weapons/loot.py`; see `INTEGRATION.md`.

## Audit, by damage to the picture
**1. Far haze is lit wrongly (every outdoor view).** `r.SupportSkyAtmosphereAffectsHeightFog` gives height fog the mean colour of the sky and no sunlight, so where fog is opaque a dark blue wall stands on the horizon. In the test map 0.8 degrees tall; `ABCEnvironmentRig::DrawFog` (`BCEnvironmentRig.cpp:658`) lets haze reach 600 m up, so there the wall would be about 5 degrees tall. *Done:* `r.SupportExpFogMatchesVolumetricFog=True`, Epic's "Support Exponential Fog Matches Volumetric Fog", so far fog scatters the sun like near fog. *Request E1.*
**2. The ground (half of every picture).** The slice paints `BasicShapeMaterial` in one colour (`slice.py:41, 330`) and has no grass, no land beyond 260 m and no horizon. In the real materials the ageing pattern repeated every 7.3 m, a visible grid from any height (`shots/art/ground_repeat_before_after.jpg`, computed from our own mask). *Done:* patches of 17 and 59 m and shifting hue, small patterns fade with distance (`material_hlsl.py`, Weather). *Request S1 for the slice.*
**3. People: eyes, skin, stance.** `characters.py` `kind_of` keeps the imported plain material for eyes, and `build_master('skin')` uses subsurface shading without a profile, so the engine's default stands in. Hence dry skin and dull eyes. *Done:* `M_BC_Skin` with measured profile, second gloss, sweat, wounds, pallor, in the numbers of `UBCAppearanceComponent`; `M_BC_Eye` with bent iris, wet dome, shadow of the upper lid. *Requests P1 to P5.*
**4. Boxes with razor edges.** 860,000 pieces; every counter, sill, step and all missing art is a scaled cube. Nothing real has such an edge. *Done:* switch `BoxEdges` in `M_BC_Layered`: edges rounded by 0.7 cm and worn, used by `world_buildings.tiled` and the test map.
**5. Houses meet the ground in a ruled line.** *Done for Grapevine:* weeds, grass and straw along walls (`world_buildings_town.py`, `lived_in`). *Open:* no dirt skirts, no drifts, no tracks on the ground (W1).
**6. The same shop six times.** Lots of kind `blacksmith` all became tyre dealers: 6 of 13 businesses. *Done:* `KIND_OF` in `world_buildings_lots.py`: drug store, cafe, feed, dry goods, hardware, laundry, one smithy, one garage. `buildings.json` is written again.
**7. Wet weather would have drowned the towns.** Rig and `BCMaterialWeather.cpp` both wrote the same numbers with different values each frame, and at full wetness every flat surface was a mirror. *Done:* one writer; at most half of the ground stands under water.
**8. Windows from outside.** Panes nobody can enter were perfect mirrors with black rooms. *Done:* `M_BC_RoomWindow` with wavy, hanging glass, blinds at different heights, dust in the corners. Kit windows with real rooms: judge `street_noon` first.
**9. Street lamps in the wrong place, and a crash.** The new props list sockets by name only; `outdoors()` failed on the first street lamp, so no yard or street furniture would have been built. *Done:* places are read from the model; light at 3.46 m instead of 4.6.
**10. Lumen clipped noon.** `r.EyeAdaptation.CachedLightingPreExposure=8` in `DefaultEngine.ini`. Epic's variable list does not mention it. Search results of third parties agree on 8 and on a default of 4 that ends at EV 12, which fits the warning at 12 to 13; one gives about EV -4 to 16 for 8. A night without a moon goes to -5: watch for the warning there.
**11. Moving things are jagged** (`first_2.jpg`). Likely TSR at 62% rejecting the history of a moving car and its shadow. Unproven: compare a standing and a moving car, then `r.ScreenPercentage 75`. See wishes.
**12. Interiors.** Small things on shelves have no shadow in ray-traced light by design. Lamps are 3 cm balls (`BCBuildingPart.cpp:151`), too hard for shades and globes (B1).
**13. Lens.** 82 degrees is right for play and wrong for faces: conversations and cutscenes need 25 to 40 degrees from 1.5 m or more (P5).
**14. Cars.** Renders are at the bar. In the engine none has been seen; paint has its own gloss layer, dust and splash (`car_paint`). Watch panel gaps under Nanite and the 0.3 cm tyre contact.

## Requests
**E1, BCEnvironment author, `BCEnvironmentRig.cpp` `DrawFog`.** With the new fog setting `FogInscatteringColor` is ignored, so storms lose their glow. After `SetFogInscatteringColor(...)` add `Fog->SetVolumetricFogEmissive(FLinearColor(0.80f, 0.50f, 0.27f) * Glow * static_cast<float>(Rest));` (emission is a density: per metre times extinction; check at noon in `street_dust`, factor uncertain). Then compare the horizon at 13 h, `rise+0.35` and `set-0.5`. If it is still dark, `HeightFogContribution` of the atmosphere is the next thing to look at.
**S1, slice engineer, `slice.py`. Done, all four, each part may fail alone. Cellars have no ground over them now.** 1. In `build()`: `from bc import stage`, `slots = attempt('surfaces', lambda: stage.slice_materials(FOLDER)) or attempt('colours', materials, {})`. 2. After `attempt('ground', ...)`: `attempt('scenery', lambda: stage.slice_scenery(plan, heights, spawn, FOLDER))`: coarse land, horizon, all trees and grass of the real map. 3. `STEP = 1` for tiles within 60 m of Main Street, so that ruts can exist. 4. `ORDER` in `build_all.py`: run `slice` after `environment`.
**P1, owner of `characters.py`.** See "Faces".
**P2, cast and people artists.** A thin wet strip along each lower lid (roughness 0.05), and lashes that cast shadows. Ears and nose wings must be closed and thin: light only passes through real thickness.
**P3, cast.** Hat brims were visibly angular in the old Clyde; `wardrobe.py` now uses 96 steps. If the next picture still shows corners, the reduction in `thin_out` is to blame: keep the hat out of it at screen size above 0.25.
**P4, animation.** Nobody stands on two straight legs. Weight on one hip, 2 to 4 cm between shoulders, thumbs somewhere: three idles a person before any new walking style.
**P5, camera, `BCPlayerCameraManager`, missions.** Conversations: 32 degrees, f/2.8, focus on the nearer eye, never nearer than 1.4 m.
**B1, buildings (free, next round).** `AddLamp`: source radius 3 cm for bare bulbs, 12 for globes, 18 for shades, from the lamp's name in the plan.
**W1, combat effects or vehicles.** Tyre tracks: a strip of `decal_tyre_dirt` behind cars on dirt, 60 s, at most 40 strips. Footprints the same way at the bank.
**R1, brands.** 1. Uses in Grapevine changed: run `_assign.mjs` again. 2. Pages of signs: `materials.sign_page('<page>', color, orm)`, on brick `painted=True` (alpha is the paint). Rows as in `performance.md`. Letters come out upright and readable from both sides, whatever the box is turned to.
**F1, performance.** `InstanceTint` is in `Kit` and `Layered`, tested for wiring only. `BC.Perf.Count` before and after.

## Wishes for Ultra, after a measured flight
| Wish | Gain | Cost, estimate |
|---|---|---|
| Share drawn 62 to 70% | edges of moving things, grass, faces | 1.5 to 2 ms |
| Ground with real relief (Nanite tessellation from our height maps) within 25 m | ruts, pebbles, brick joints in low sun | 1 to 2 ms; experimental in Epic's list |
| Hit lighting for reflections of the player's car | right colours in paint and glass | 1.5 ms |
| `r.Lumen.ScreenProbeGather.DownsampleFactor=8` indoors, 16 today | contact shade under furniture | 2 ms, bank interior only |

## Dressing Grapevine
**Main Street, 185 m of dirt, 9.6 m wide.** The script places by `use` (`FRONT` in `world_buildings_town.py`). The rest is a target for the next rounds.

| Place | Stands there now (script) | Still to come |
|---|---|---|
| General store, porch | bench, barrels, milk cans, sacks, crate, chair | tin signs, a broom, a checkers board on a barrel, coal-oil can |
| Home Bank | bench | brass plate, wanted poster inside of the pane, blind half down, mat worn through |
| City Drug, opposite | bench, crate | scales, show globes in the window, thermometer sign |
| Cafe | chair, milk cans, crate | menu slate, screen door, flour sacks at the back |
| Feed, hardware | sacks, barrels, washtubs, buckets, drum | plough points, rope, stovepipe, chicken wire |
| Garage, smithy | tyres, drums, crates, chair | oil on the ground, wheels, a car on blocks |
| Barber, office, dry goods, laundry | chairs, spittoon, bench, trunk, buckets | striped pole, copper boiler, washing |
| Homes, 9 | rocking chair, bucket, milk can, roses, hollyhocks, sunflowers | washing lines with clothes, chicken wire, tricycle, porch swing |
| Behind every house | broken crates, firewood, drums, weeds | ash heap, privy path, cinders |
| The street | 11 lamps, 9 poles with wires, letter boxes, cans, a trough | five parked cars at an angle, one wagon with a mule, ruts, dung, a dog |

**Rooms** (`world_buildings_furnish.py` places large pieces and shelves; people have left no traces). By the look of the first `bank_inside`: *Banking hall*: deposit slips, ink blots, chained pen, worn path in the floor, calendar at the right month, spittoon. *Cage*: ledgers open, eyeshade, coin trays, a lunch pail. *Manager*: hat on the stand, two chairs that do not match. *Vault*: boxes with numbers, one door ajar. *Shops*: gaps on every shelf, one shelf half empty (it is 1932), paper and string on the counter, a stove with a chair pulled up. *Kitchens*: a meal under way in one of three, dish cloth, flypaper. *Bedrooms*: beds used, clothes on a chair, a trunk that never got unpacked.

**To make next, in this order** (missing or too weak, counted over the whole map):
1. `fence_picket` (400), `fence_rail` (246): boxes today, seen from every street
2. `stove_pot` with pipe (455): the middle of every shop and waiting room
3. `side_table`, `shelf_wall`, `mirror_wall` (4,300 together): boxes in every home
4. `sign_tin` set and `barber_pole`, with the brands team
5. `laundry_line` with four sets of clothes that move in the wind
6. `wagon` with harness; a mule
7. Leaves of trees: at distance the oaks read as even balls (`swarm_samples_1.jpg`); they need gaps, dead twigs, darker insides
8. Dust skirts and drifts: `decal_skirt_dust` 2.5 m wide for the foot of walls, `decal_ruts` for yards
9. Paper: letters, receipts, newspapers in five states of use

## Check when compiling
- Not in Epic's documentation, so uncertain: `r.EyeAdaptation.CachedLightingPreExposure`; the exact variable behind the fog setting (the name comes from the tooltip of `ExponentialHeightFogComponent`). The names of light, sky, fog and picture properties in `stage.py` were compared with Epic's 5.8 Python pages.
- `Transform` from instance to world must keep the scale. If rounded edges are absurdly wide or missing, it does not: then pass the scale as instance numbers in `box_space`.
- `PreSkinnedNormal` through an interpolator in `M_BC_Garment`; `Transform` is not needed there.
- Hair: if roots are thin and tips thick, `RootAt` is the wrong way round for that workshop (`materials.person`).
- `PreSkinnedPosition` in `M_BC_Cloth`, which curtains (static, Nanite) use too. If it fails there, build a second master with `skinned=False`.
- Ground sheets of the slice have no vertex colours. If only one surface shows, the importer gives black: set white there.
- `BCLook.cpp`: `FImageView`, `SaveImageByExtension`, `OnScreenshotCaptured` as in Epic's 5.8 pages. BCCore now lists `ImageCore`.

## What changes from one picture to the next
PLAYTEST 31, Grapevine, 31 December. Read from code and settings; nothing of it has been seen or measured. Costs are estimates for an M5 Max at Ultra. People, cars that come and go: `BCSight.h`.

| What | Where and how fast it was | On `next` | Cost, ms | Switch |
|---|---|---|---|---|
| Grass and litter | squares of 40 m filled up in steps from 140 m to about 35 m, each at once; stood still beyond 50 m | complete at 75 m, moves to 70 m. Beyond that in 20 small steps instead of 5 | 0.2 to 0.4 | `bc.NoPop.Grass`, `bc.NoPop.GrassSteps` |
| Shadows of grass | on for a whole square at 60 m (Ultra), 40 m (High) | 60 m for both | High 0.1 to 0.3 | `bc.GroundCover.ShadowDistance` |
| Trees | Nanite, no steps; wind stops at 140 m | as before. Models and colour are those of `main` | 0 | |
| Furniture, small things in rooms | gone at 90 and 45 m at once | small town: never | 0.1 to 0.3 | `bc.NoPop.Houses`, read when the map opens |
| Things in the street | gone at 60 to 260 m, by size | small town: from 160 m on never; panes and other things without Nanite end between 136 and 160 m | in the line above | the same |
| Panes | 180 m | as before | | |
| Lamps in rooms | drawn to 25, 40 or 70 m, faded over 5 to 15 m; switched at once by the hour or by somebody coming in | small town 70 to 160 m; come up and go down in 0.8 s | 0.1 to 0.3 | the same |
| Lit windows, signs that glow | at once | 0.8 s | 0 | the same |
| Shadows of lamps | with MegaLights all; without it the nearest 6, at once | **open** without MegaLights | | |
| Cars: lighter models | 80, 160, 300 m, a tenth of slack, at once | 120, 240, 450 m; still at once, but half as large in the picture | 0.1 to 0.3 | `bc.NoPop.Cars` (1: as before) |
| Cars: seats, wheel, number plate | 40 m, at once | 70 m | 0.05 to 0.1 | |
| Lamps of cars | head 140 or 90 m, tail 50 m, at once | faded over 30 to 40 m, 120 to 145 and 85 m | 0.05 at night | |
| Names on vans and wagons | 80 and 250 m | 150 and 400 m | 0 | |
| Cards on doors | 40 m | 90 m, where a card is four points wide | 0 | `bc.NoPop.Cards`, read when a door appears |
| Sharpness of pictures | sharper after each turn, and on coming near | nothing gets coarser behind one's back; from 64 GB on all that the town uses are loaded at full size | memory only, see below | `r.Streaming.HiddenPrimitiveScale`, `r.Streaming.FullyLoadUsedTextures` |
| Quality lowered or raised by itself | shadows, reflections, points drawn: in one picture, whenever it was decided | waits until the view turns fast, the screen is black or the game is paused, 30 s at most; 3 s below the limit of the level, where slow pictures are worse than a jump | 0 | `bc.FrameKeeper` |
| Exposure | 1.1 stops a second into the dark, 3 into the light | rooms 8, into the light 6 | 0 | |
| Sun, clouds, clock | PLAYTEST 25 | | | |
| Bounced light after a door or a quick turn | reckoned from the settings of Ultra at 40 pictures a second: each piece of the scene gets its direct light anew every 21 pictures (0.5 s), its bounced light every 43 (1.1 s); the screen itself mixes 10 pictures (0.2 s) | for 1.5 s after a door or a quarter turn twice as fast: 0.3 and 0.5 s. Rays still meet nothing beyond 120 m | 0.5 to 1 while it lasts | `bc.NoPop.Light` (1.5: as before) |
| Programs of the graphics chip | a thing is left out until its program is ready | `BCPreparing` goes round the town before the picture opens | loading time | |
| Horizon, wires, decals | no steps found | | | |

**The town as a whole**: `L_Grapevine` is not divided, so all of it is loaded and stays. Reckoned from the files of 31 December, not measured:

| | GB |
|---|---|
| Pictures: everything in `SourceArt`, one byte a point, at most 4096 wide, is 18.0 (surfaces 6.9, cars 2.8, signs 2.6, weapons 1.3, people 1.1, the rest 3.3). The town uses perhaps half to three quarters | 8 to 14 at full size; else the pool: 8, 4 or 1.8 |
| Shapes: 310 models of the town 10 million triangles, plants 15, all cars 71, people 9; about 15 bytes each | 1.5, held by the pool |
| Shapes for rays | up to 2 (pool) |
| Shadows, targets of the picture | 2.5 to 3 |
| Engine, game, sound | 3 to 4 |
| **Together** | **17 to 25** |

A Mac with 64 GB has room for that, also beside other programs, not beside an import (40 GB). By memory, in `ApplyMacPools`: from 60 GB on everything at full size; 37 to 59 GB a pool of 8 GB, about 17 to 18 in all; up to 36 GB 4, about 11; up to 18 GB 1.8, and what is behind one's back may get coarser again.

**The sum**: by the guesses above 0.5 to 1.3 ms more at noon, on top of the 25.0 ms that were measured there on an M5 Max, which is already the limit for 40 pictures a second. So measure noon and night with `bc.NoPop.Houses` and `bc.NoPop.Grass` at 1 and at 0 before both stay on.

**Test**: `BC.Look.Jumps` (console and automation). The camera goes 60 m on foot and the whole street at 40 km/h; each tile of the picture is looked for in the picture before, a little to all sides. What is found nowhere is a jump. `Saved/Jumps/jumps.txt` and the ten worst as pairs. Somebody who steps out of a door close by, and glass that mirrors, may be counted too: look at the pairs before believing the number.

## Reading the first pictures
The way the owner would look at them, before any number. For each picture, in this order:
1. **What would they laugh at?** Someone inside a wall, car or chair, floating or sunk feet, a T-shaped person, hands that miss the wheel or the gun, hats beside heads, twins next to each other, boxes and single colours, benches facing walls, doors in the air.
2. **What cannot be read?** Is it plain within two seconds where one is, what to do, what the key is? Text at half the size of the picture, faces against the light, black rooms, white ground.
3. **What is empty?** Streets without people or cars, bare walls, rooms without things, ground of one colour, a horizon with an edge.
4. Only then `python3 tools/picture_numbers.py <folder>` for light, and the sheet above. Each fault gets one line: picture, place in it, cause in the code, who mends it.
