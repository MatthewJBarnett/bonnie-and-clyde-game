# BCCharacter: people, players, camera
**First version runs on 5.8.2. The parts under "Movement of the body", "Faces" and "Bleeding" (30 December 2026) are written, not compiled in Unreal.** They were checked with clang against stand-ins for the engine headers; the animation graph was also run that way with Clyde's skeleton and the real clips. That finds our own mistakes, not wrong ideas about the engine.
Owner: Matthew's side, except files whose names start with `Cast` (contributor 2).

| File | What it does |
|---|---|
| `BCCharacter` | One person: look, pose, seat, clips, ragdoll, knock-down, bleeding out, reviving, teleporting. `ABCPlayerCharacter` is the same and always relevant |
| `BCCharacterMovement` | Predicted movement: walk, sprint, crouch, cover, vault, step, climb, slide, ladder, swim, stamina, breath, hard landings |
| `BCPlayerController`, `BCPlayerCameraManager` | Input and camera: shoulder, aim, cover, car, first person, sweep between characters |
| `BCPartyComponent` (on the game state) | Solo partner, switching, guests taking over the partner, respawn, holding a character for 30 s after a lost connection |
| `BCPartnerController` | The computer's partner: follows, waits, takes cover, fights, revives, gets into the car |
| `BCAnimInstance`, `BCAnimGraph` | The animation graph, in C++; no Animation Blueprint is needed |
| `BCWeaponGrip` | How each weapon lies in the hand, and how the hands of a skeleton are built |
| `BCCharacterDowned`, `BCDragPrompts` | What people do while they bleed; dragging a friend |
| `BCCharacterTools` | Editor only: levels of detail for `characters.py` |
| `BCMotionMatching` | The only file that touches Pose Search |
| `BCAppearanceComponent`, `BCFaceComponent` | Meshes, hair, hats, masks, dirt, blood, wounds; expression, blinking, eyes, speech |
| `BCPlayStyle` | Play styles, bodies, animation sets and the interface for the cast |

Health, weapons, wounds and conditions belong to `BCCombat` (`IBCCombatantInterface`); this module reads them and never keeps its own copy.

## For contributor 2: plugging in the cast
Implement `IBCCastProvider` (`BCPlayStyle.h`) in a `Cast*` file, for example on a `UGameInstanceSubsystem`, and call `UBCPlayStyleSubsystem::SetProvider`.
- `GetPlayStyle(id, style)`: speeds, stamina, gait and mods. Without a provider they come from `Content/Data/cast.json`.
- `GetBody(id, body)`: a `UBCCharacterBody`. Without a provider it is `/Game/Generated/Characters/DA_Body_<id>`, which `bc/characters.py` makes.
- Each mod is read with `IBCCharacterInterface::GetStyleMod`. Used here: `reviveSpeed healing noise detection`.
- Specials are yours. `ABCCharacter::SetFreeVault(true)` is ready for Dillinger; combat has `SetDamageTakenScale`, vehicles have `Boost`.

### Files `bc/characters.py` expects
`SourceArt/cast/<id>.glb` or `SourceArt/cast/<id>/*.glb`; other people in `SourceArt/characters` in the same way. Everybody shares one skeleton (names in `docs/BLENDER.md`; also used if present: `eye_l eye_r`, `finger1_l`..., sockets `weapon` and `hat`).
Skinned nodes: `body`, `head`, `hair`, `outfit_<name>_<piece>`, `mask_<name>`. Rigid: `hat_<name>`. Body material slots called `covered_<outfit>_...` or `covered_all_...` are hidden under clothes.
Morph targets on the head: `blink smile frown brow_up brow_down eyes_wide jaw_open lips_round lips_wide`.

### Clips (`UBCAnimSet`)
In `SourceArt/characters/anim/*.glb`, made in place. Optional `clips.json` beside them: `{"walk":{"speed":150,"cycles":1}}`, in cm/s. **Every clip is optional.** Without clips the graph computes walking, running, crouching, swimming, climbing, sitting, driving, cover and lying, so people move from the first day.
- Movement: `idle walk run sprint crouch_idle crouch_walk` (each also `_b _l _r`), `aim_pistol aim_rifle jump fall swim swim_idle ladder cover_low cover_high vault step slide climb drive sit lean_out ride_motorcycle ride_horse down crawl`
- Actions: `reload reload_<weapon> reload_round equip melee melee_<n> melee_heavy takedown block parry throw grapple choke shove held stagger hit hands_up cuffed mask revive enter_car_l enter_car_r exit_car_l exit_car_r hotwire idle_<cast id>`
- `PlayWarpedClip` needs root motion and a Motion Warping window named `Target`; without the window the clip plays without bending.

### Movement of the body
- **Clips are made for a man of 1.75 m** (hips 94.1 cm). The hips move in proportion to the person's own hip height, and all other bones keep the person's own length: `characters.py` sets the shared skeleton to Animation Scaled on `hips` and Skeleton on the rest, and `FBCBodyNode` and `UBCNPCAnimInstance` do the same themselves when it is not set, never twice. Computed poses start from the person's own skeleton.
- **Cars.** `enter_car_*` and `exit_car_*` have no root motion: the hips carry the body. They play in the space of the door point (`FBCBoard`, `FBCBoardFrame`), and the way of the hips is bent to the real seat. The same for `get_in_*`, `get_out_*`, `drag_out_*` (the thief, stays at the door) and `dragged_out_*` (the driver); times in `BCCarClips.h`. Doors with the hinge at the back (Ford V-8 sedan, Packard) have the same clips as `get_in_rear_l` and so on: whoever shows the clip chooses them (`IsRearHinged`), everybody else says `get_in_l`. A hand is led to the handle, the lining or the edge of the door as it stands in this car (`BCCarClips::Touches`, `GetDoorPoint`); out of reach it stays with the clip. The capsule walks to the door (`TickCarWalk`), and the clip begins within 28 cm of it; `drive` or `sit` blends in within 0.15 s. Getting out: no walking until both feet stand, any movement after that ends the clip. Coming from the wrong side, people get in by the near door and slide across, if that seat is empty. Saddles, truck beds, running boards and the cab of the Mack have no such clip: there, and between two seats, the body follows within 0.4 s (`GetSeatSlip`). **Townspeople** sit or stand from one moment to the next, because their orders count on it; `ABCNPCCharacter::BeginRideShow` lets the body be seen walking to the door and climbing in, or coming out, after that.
- **Waiting.** After 3 s on one spot with empty hands: `idle_<cast id>`, for others `idle_2` or `idle_3`.
- **Guns.** The place of the gun comes first, both hands follow. Models lie at the zero point of the bone `weapon`, whose axes are not a gun's, so `FindWeapon` turns them. Grip, stock length and fingers per weapon: the table in `BCWeaponGrip.cpp`. The mark `hand_l` lies on the underside of the fore-end; the Thompson has an upright front grip, which the left hand closes round, and on the long pump gun and the automatic rifle the hand holds a little behind the mark (`ForeBack`).
- **Feet** stay where they were put down, up to 15 cm; the computed walk moves them exactly as fast as the ground. Turning on the spot: feet wait, hips and back twist, then one foot steps after the other from 40 degrees on.
- **Distance.** Everything within 40 m of the camera; leaning, gait and turning within 120 m; beyond that only the clip.

### Distance and hair
`people_glb.py` rewrites each GLB before the import (copy in `Saved/BCPeople`, source untouched): the hair is every mesh whose name begins with `hair` (`hair_blanche`); `hairlevel1` has a third of the strands at 1.7 times the width, `hairlevel2` a tenth at three times, both over a scalp in the colour of the hair; brows and lashes of the cast become `facehair`. None of these goes through the engine's reduction. `PickHair` shows the one that fits the level of the body. All other parts get levels at screen sizes 0.75, 0.35 and 0.14, in one pass; only heads and hats need two. Townspeople take their ready-made levels from `SourceArt/characters_lod` through `import_lod`, one part at a time; if the engine refuses the first one, a warning says so and it reduces all of them itself. Who has the same files and scripts is skipped. After a change in `people_glb.py` raise its `VERSION`.
A hair mesh above 20,000 triangles that gets no levels is reported with WILL LOOK BALD.
- **On foot, small things** (written, not compiled): from standing the body turns 1.7 times as fast when it has to go the other way (`RotationRate`), so that nobody runs the first metre backwards. A kerb or stair lifts the capsule in one frame; hips and feet follow (`StepSum`, `HipDrop`), the eyes in the head as well (`FeetZ`), and townspeople too. Down from a porch is a step and not a fall for the first 0.14 s (`FallFor`). A calm townsperson in the way steps aside when a player pushes (`UBCBrainComponent::MakeRoom`). To try: up and down the steps of a porch, round on the heel from standing, out of a shop past a customer in the door.

- **Talk, doors, cars** (written, not compiled): E at a person turns the player to them in at most 0.7 s (`TurnTowards`, any step ends it) and takes them into the picture (`TakeIn`), unless the player looks about. The other one stops at once, the head comes first, the body 0.2 s later and only beyond 30 degrees; on a chair only the head (`TalksSeated`). A door opens away from who opens it, or the other way when a wall or counter stands there and nobody is hit (`ABCBuildingDoor::HasRoom`), and shuts 2.5 s later when nobody stands near. Townspeople are let through also when the door was shut before their nose, and through the usual lock of a house (level 0 and 1). Into and out of a car the camera takes 0.9 s; in the first person it stays in the head. To try: speak to somebody who walks, to somebody on a chair, from behind; the back door of a shop; in and out of a car in both views.

- **Fences, guns, sack** (written, not compiled): Space climbs wire and rails up to 1.33 m that go on to one side at least (`FindThinVault`); not a post, a chair or an iron fence, and not at less than 24 degrees to the fence. The body goes up first, across at the top, down when the legs are over. The clips `vault`, `climb` and `step` carry their own way, which `PlaceHips` takes out, because the capsule goes it already. Drawing ends low before the body, putting away is a clip of its own (`holster`), long guns have `equip_long` and `holster_long`, and the gun changes hands when the hand is at the holster. The sack hangs on the chest bone, the left hand at its neck. The partner climbs after the player with the same function; townspeople do not climb. Test: `Scripts/check_next.sh fences`.

Cast, townspeople and all clips have the same 56 bones, parents and rest turns (checked in the files), so there is one skeleton asset. No clip has root motion, because the first bone is the hips.
Everybody but `default` uses the physics of `default` (at least eight bodies with `hips`); without it people do not fall over. `WatchFooting` puts a body back on its capsule and a person back on the ground.

### What to look at first: twelve seconds of movement
`Scripts/check_next.sh moves` (in the full check too) makes `Saved/CheckNext/moves.jpg`: twelve rows of six pictures, seen from the side. Not run in Unreal yet. A film of the same by hand says more, in this order:
| | Row | Every | Right when | Wrong, and what it means |
|---|---|---|---|---|
| 1 | walk | 0.18 s | the standing foot keeps its place on the ground | slides: size of the steps, `clips.json` not imported |
| 2 | turn | 0.18 s | head first, then chest, then hips | all at once like a statue: gaze has no weight |
| 3 | stop | 0.12 s | one last step, then the weight settles | feet skate or hop |
| 4 | draw | 0.14 s | the gun lies in the hand | floats beside it: grips |
| 5 | aim | 0.10 s | eye, sights and barrel in one line | the arm goes through the hat or the collar |
| 6 | hit | 0.08 s | that shoulder goes back, face winces | nothing for 0.3 s: the blow does not arrive |
| 7 | fall | 0.16 s | knees first, limp | stiff, or through the ground |
| 8 | get up | 0.32 s | hands push, no jump at the start | jumps to a standing pose |
| 9 | talk | 0.50 s | lips, brows, one hand on the word that counts | mouth only: `faces.json`, or shapes lost in the lighter version |
| 10 | door | 0.30 s | hand on the knob | hand in the wood |
| 11 | car | 0.34 s | steps in, turns, sits | a jump into the seat |
| 12 | wheel | 0.40 s | hands change on the rim, head under the roof | hands beside the wheel, hat through the metal |

**Low roofs.** The models of eight closed cars leave 70 to 79 cm from the hips to the metal, people with a hat need 77 to 83 (`check_clips.py --cast`). So the ten sink and lean back in them, and in the four lowest (`ford_v8_b400`, `plymouth`, `chevrolet_confederate`, `hudson_police`) the hat comes off. Townspeople do the same, without a hat in all eight. Better in the long run: seats 5 cm lower in the models.

### Faces
**A face means what it says** (31 December, not compiled). `BCMood` (BCCore) reads `Content/Data/faces.json`: calm, tense, angry, afraid, sad, amused, and hurt for a blow, each as weights of the nine shapes and the way the head is held. The file is written by `python3 assets-src/people/moods.py`: change faces, gestures and lines there, and run it after new lines (`moods.py list sad`, `moods.py read 50` to judge). Words and recording decide together: `voice_numbers.py` measures pitch, effort, pace and tone of each file (run it first after new recordings), and a line counts as raised or low only against the usual way of the same speaker. Two of three recorded lines are calm; `OWN` corrects by hand. A soft line shows less of its face than a shouted one. First wins, players and partners: hurt, mood of the line, afraid by the scene, a gun pointed at them (tense), somebody's joke within 5.5 m, the scene, own aiming. Townspeople: hurt, afraid by what they do, mood of the line, fighting (tense), a gun pointed at them (afraid), a joke. In and out over half a second, off beyond 12 m, nothing is sent. Wry (irony) is what Clyde, Nelson and Dillinger make of a quiet joke, with one corner of the mouth; wary is distrust. The ten get four more shapes in their next files: `brow_sad`, `lids_narrow`, `mouth_corner_l`, `mouth_corner_r`. A head without all four, and all townspeople, show the same face with frown, upper lids and smile instead.
**Wagons and horses, the side of the people** (31 December, not compiled). A vehicle that says `IsTeam()` (by itself: high seat and no steering wheel) has reins: `wagon_drive`, `wagon_go` (a flick when it starts), `wagon_stop` (a pull when it slows down), `wagon_sit` for the passenger, `climb_down_l` and `_r` from the bench. Read from the speed of the wagon, so everybody sees it with nothing sent. Up onto the bench there is no clip yet. Acts for `ShowAct`: `horse_hold` (on the left of its head, facing the same way; bridle 37 cm to the right, 27 ahead, 1.24 m up), `horse_pet` (facing the neck, 47 cm away), `hitch` (facing the rail, 47 cm away, rail 1.0 m high). They are for standing people; nobody chooses them alone before there are horses. Horses hear what people hear: `IBCAIService::Get(this)->GetBangs()->AddUObject(...)`, with place, reach, loudness and source, for shots, explosions and horns.
Test: drive the wagon off, let it stop, get down on both sides: no jump of the hips, hands at one height with the reins.

**Hands and body in talk** (31 December, not compiled). `FBCTalk` (BCCore) makes a few gestures at the beginnings of the sentences: open hand right or left, both hands, hand beating down, pointing, shrug, leaning in, turning away, hand on hip, arms crossed, laugh, nod, shake of the head. Mood and stress choose, words can ask for one ("no" shakes the head, "over there" points), listeners nod now and then. Nobody makes a gesture that somebody within 9 m is making. Hands stay down with a gun out, while aiming, carrying, reaching, crouching, sitting, in a car or walking faster than a stroll; with a wall, door, counter or person within 72 cm only the head moves. Each machine for itself, nothing is sent. New clips: `say_open say_left say_both say_down say_near say_away` (`clips.py`); without them everything is as before. Needs `characters.py`, then `ai.py`.
Test: a scene of three people for a minute: never two with the same gesture at once, no jerk between two gestures; draw a gun in the middle of a line: the arm obeys at once; talk to a clerk over the counter: no hand in the wood.

Test: stand 3 m in front of a clerk and aim: wide eyes, brows; lower the gun: gone after a second. Shoot a partner in the arm: a wince. "The Man at His Own Funeral": Ennis, Remy and you smile at the fish.

Nine shapes on every part that has them, teeth included; the jaw is a shape, the bone `jaw` is not turned. `Speak(seconds)` moves the lips by length alone. `SpeakLine(text, seconds)` follows the letters and `SetVoiceLevel(0..1)` the loudness of a recording. **Nobody calls these two yet:** in `UBCAudioSubsystem::Speak`, replace `Character->Speak(Seconds)` by `Character->SpeakLine(Line, Seconds)`.

### Motion matching
Used only when `DA_AnimSet` has a `StandingDatabase` that contains clips. Python cannot fill one reliably, so once the clips exist: make a Pose Search schema (bones `hips foot_l foot_r`, trajectory -0.4 to 1.0 s) and databases `/Game/Generated/Characters/MotionMatching/PSD_Standing` and `PSD_Crouched`, add the movement clips, and run `characters.py` again. Until then clips are blended by speed and direction.

## Bleeding
45 s, and never idle. Combat already ignores all damage to somebody who is down, so a friend's bullet costs them nothing.
| Key while down | Does |
|---|---|
| Move | crawls, 45 cm/s |
| Jump, held | hand on the wound: half a second gained for each second, 20 s at most, no crawling |
| Melee | calls: everybody within hearing, enemies within 22 m too (`BC.Event.CharacterFX.Call`) |
| OrderPartner | points for 4 s at the enemy nearest to the middle of the view, or at the place (`BC.Event.CharacterFX.Point`) |
| Throw | tosses the last sack, else the loose rounds of a gun the friend also has, up to 11 m |
| Fire | with revolver or .45 in the hand: what is in it, at 2.8 times the spread, no reloading |

A friend gets the line "Drag by the collar": backwards at about a third of the speed, a pistol may stay out, a long gun is put away. State is in `FBCHelplessRep` and `Dragging`. The HUD does not yet draw a mark for the two events.

## Interface for other modules
`BCCore/Public/Interfaces/BCCharacterInterface.h`: `IBCCharacterInterface` (people), `IBCPlayerInterface` (controller), `IBCPartyInterface` (game state), `IBCPartnerBrain`, `IBCWaterProviderInterface`. Tags are in `Config/Tags/character.ini`.
- A player's character is `IBCPlayerInterface::GetPlayerCharacter()`, never the possessed pawn, which can be a car.
- Move people with `TeleportCharacter`. It holds them until the ground has loaded on both machines.
- Never set the movement mode from outside: use `SetMovementLocked` and `SetSpeedScale`.
- `CharacterFX` events are raised on every machine; the other events only on the server.
- Add components to every player with `ExtraComponents` in `Config/DefaultBCCharacter.ini`.

### Keys used here
From `BCInput`. Aim + Melee grabs. Holding Melee is a heavy blow. Holding Holster puts the mask on or off. Holding Interact while down gives up. OrderPartner while aiming sends the partner to that place. Other uses of Interact belong to `BCInteraction`, vehicle keys to `BCVehicles`.

## Network model
- **Owner predicts, server repeats.** Wishes travel in the four custom move flags: sprint, aim, cover, traverse. Stamina, breath, cover, vault and landing state are in `FBCMoveState`: saved with each move, sent in full with each correction. Each move carries the stamina as a byte; more than 12 points apart is an error.
- **Others see state.** Look, seat, clip with its start time, knock-down, bleeding out and pose are replicated push-model properties. The one cosmetic exception is where a ragdoll lies: each machine simulates it and is pulled to the server's place.
- **Late joiners** see people as they are: a person who is already down or dead does not fall again in front of them from a shot, and looping clips start at the right moment.
- **Seats**: movement stops ticking, the view goes to the server 12 times a second, and the place of getting out is replicated for the owner.
- **Checks on the server**: distance and state for reviving; free name for changing character; six requests in reserve and three more a second for switching, changing character and orders.
- **Bandwidth**: about 1.4 KB/s down for each other player at 30 Hz, about 4 KB/s up for one's own moves.
- `docs/unreal/network-review.md`: items 3, 5, 6, 7, 9, 19 and 21 are fixed here. From item 12, the key is no longer a bare name; closing the old connection and `IsReturningPlayer` are for `BCCore` and `BCOnline` (`IBCPartyInterface::IsHeld`).

## Tuning
- A lost player's character is kept 60 s (`ReconnectSeconds`), longer while they are loading. `StartWeapons`: a revolver when the save has none.
- The Special key: Clyde boosts the car, Buck takes half damage, Dillinger vaults without tiring; `BC.Event.Character.Special`.
- Clips the owner starts play at once; the server's own is then not started again (`PredictedClip`).
Speeds, stamina and gait: `cast.json`. Movement: defaults in `UBCCharacterMovement` (aim 195, cover 170, swim 155 and 270, ladder 150, crawl 45 cm/s; vault up to 130 cm, climb up to 262 cm). Camera: `ABCPlayerCameraManager`.
Bleeding out 45 s, reviving 4 s, waiting for a lost player 30 s: `DefaultBCCharacter.ini`. Falls hurt from 9.4 m/s (about 3.6 m) and knock down from 12.5 m/s.

## Check when compiling
1. Pose Search: `bGenerateTrajectory`, `PoseCount`, `SamplingInterval`, `CollectedBones` on the history node; `SetDatabaseToSearch` and `EPoseSearchInterruptMode::InterruptOnDatabaseChange`. If they differ, set `bMotionMatching` to false in `BCCharacter.Build.cs` and carry on.
2. The C++ graph: `FPoseLink::SetLinkNode`, `GetCustomRootNode`, `GetCustomNodes`, and that `FAnimNode_Slot` runs without an Animation Blueprint.
3. `FCharacterMoveResponseDataContainer::ClientAdjustment`, `GetSavedMoveIndex`, `SavedMoves`, `ServerCheckClientError` (parameters), `PhysicsVolumeChanged`.
4. `AddOrUpdateWarpTargetFromLocationAndRotation`; `UGroomComponent::SetGroomAsset` and `SetBindingAsset`; `ShowMaterialSection`; `SetAllPhysicsPosition`.
5. `SetNetCullDistanceSquared`, `SetNetUpdateFrequency` in a constructor; `SetupIrisSupport`; `PreInitializeComponents` adding components.
6. Python: names of the Interchange pipeline properties, `override_pipelines`, `use_custom_primitive_data`, `MSM_CLOTH`. Each unknown property logs a warning and the script goes on.
7. The sign of mouse Y and `MouseSensitivity` (2 degrees for each unit), and which way fingers curl.

## Steps, voices and bangs (31 December 2026, written, not compiled)
- **Steps** (`FBCLocomotionNode`): steps per second follow from the ground that the mixture of clips shown now covers, with the size of the body and the direction. Slow walking means shorter steps. From standing one foot stays and the other goes first. New clips start in phase (they always started at 0).
- **Feet** (`FBCBodyNode::Rest`): below 190 cm/s in a stop, and standing, a foot holds and then takes one small step to its place instead of gliding. A foot that swings low is no longer taken for one that stands.
- Stand-in simulation, slide in cm before / after, with acceleration 900 and braking 1000 cm/s2: walk start 63 / 10, stop 3 / 2 (stops: see below); run start 32 / 18; sprint start 30 / 16. Walking steadily at 150 cm/s: 24 / 6 cm per metre.
- **Stops** (`FindStop`, `Rest`): with the input gone and the brakes on, the way that is left follows from braking and friction. The front foot lands where it will stand, the other lets go of the ground heel first when it trails by 36 cm and lands beside it a tenth of a second later. Any input ends it in the same frame. On other people's machines a stop is guessed from hard braking.
- Stops now, mean over ten phases of the step: walk 0.2 cm, run 3.5 (was 24), sprint 5 (was 31, single phases up to 13), run sideways 4, run back 5.4, walking and aiming in all directions under 3.5. Steady sideways and backward steps, aiming too: 0.3 to 1.1 cm per metre; running sideways 14. New input in the middle of a stop: 20 to 45 cm until the new run is under way, no jump of a foot.
- **Changing character**: not in handcuffs or a cell, and not with a star or more; the player is told why (`GetSwitchProblem`). Missions use `ChangeForStory`, which ignores stars but not custody.
- **Face**: mouth by `FBCLipSync` (BCCore), the same as for townspeople; loudness by `SetVoiceLevel`.
- `NoticeVoice`: head and eyes turn to whoever speaks beside them, unless they aim, run or have another gaze target. `NoticeBang`: a start at shots, explosions and horns, only with empty hands.
- Test: walk, run and sprint, stop each, from the side at 5 m; walk sideways and back; turn on the spot; stand on stairs. Then let a partner speak, and fire beside an unarmed player.

## Hands, blows and getting up (31 December 2026, written, not compiled)
- **`PlayReach(clip, loop, place)`**: the hands go to a place in the world, on every machine, with the clip or without one. `UBCInteractorComponent::FindHandPoint` gives it: knob of the door, till, safe, stash, somebody's hand. Kinds by the name of the clip: one hand (`reach`, `use`, `pickup`), one after the other into the bag (`grab_money`, `search`), both with weight (`pry`, `repair`, `work`), fine turning (`crack_safe`, `pick_lock`), open palm (`give`). Back and knees go along for low things. Simulated: palm within 0 to 5 cm of door, till, dial, stash and hand, 9 near the floor.
- Heights and depths of tills, safes and so on are guesses by kind (48 cm ahead of the mark); correct them in `FindHandPoint`.
- **Missing clips have stand-ins** (`PlayLocal`): kick_door uses `kick`, grab_money `search`, crack_safe and pick_lock `use`, pry and work `repair`, plant `pickup`, shout `talk_2`, give `serve`.
- **Own clips**: `assets-src/people/acts.py` to `SourceArt/people/anim`: `light_cigarette`, and `help_up` with `helped_up`, one scene for two who stand 95 cm apart (hands 4 to 7 cm apart while they hold). Played after a revive when the ground is level and there is room, 1.45 s without walking.
- **Townspeople smoke** (three in ten men, one in eight women, from 20 years): cigarette, match with the light of request N1 in GRAPHICS.md, sound `match`. Only within 12 m of the camera.
- **Blows**: `FBCHitCode` puts body part and direction into the `Variant` of `HitReact`. Head, arm, leg and trunk react differently, players and townspeople. Thrown at a wall within 85 cm, a free hand goes to it.
- **Falls** keep the speed of the runner and follow the last blow; bodies use CCD, and hips or neck under a floor are lifted out four times a second.
- Test: open doors of both hinges, empty a till, search the stash; shoot somebody in each limb from the left and from behind; shoot a runner on stairs; revive a friend and watch from both screens; stand near townspeople in the evening until one lights up.
- **Steering wheel** (`TurnWheel`): each hand holds the drawn rim and goes with it, lets go at the end of its half and takes hold further round, up to 210 degrees at full lock; never both at once. Horn: right hand on the hub. After 5 to 18 s of straight cruising the left arm goes to the window; height and distance of the sill are one guess for all cars (`SillAt`).
- **Getting up hand in hand** (`BCPair::StandUp`): players, partners and companions in any mixture. People without the clips get up as before.
- Test: full lock both ways at a standstill and in a bend, horn, gear change in a bend, a long straight road, every kind of car once for the sill.

## Test first (30 December 2026)
Build C++, run `tools/blender.sh assets-src/cast/anim.py build`, delete `Content/Generated/Characters` and `Saved/bc_characters.json` once, then `materials`, `characters`.
1. Log of `characters.py`: vertices for each level, no "no clips for", no "no skin material".
2. A picture from 1.6 m and from 30 cm: hat, head and clothes stay. Brows are there from 10 m.
3. Revolver, Thompson, rifle: hanging, ready, aimed, while walking. Does the gun lie in the fist, the left hand on the fore-end, the barrel on the target? If it points to the side, `F.GunInHand` and the axes of `weapon` do not agree.
4. Get in on both sides of a Ford and a truck, from the wrong side, from a rolling car; get out; with two players, and join while somebody gets in. Hips on the seat, no jump at 1.5 s, door in time with the hand. `p.NetShowCorrections 1`.
5. Drive curves and change gear: hands on the rim, right hand to the lever and back.
6. Aim and turn on the spot, stop from a sprint, stand on stairs: feet do not slide, knees do not snap.
7. Two players: one goes down, crawls, presses, calls, points, tosses, shoots; the other drags them round a corner. Join late while it happens. Leave the game while dragging.
8. Stand still for 4 s: the personal idle.

Uncertain: whether `delete_asset` frees meshes in use; `bRemapMorphTargets` (looked up by name; if it is missing faces freeze at level 1, though heads with brows stay whole there); the glTF parameter name `BaseColorFactor`; whether `Find("down")` lies on its back in the final clip (which way the head points when dragged); the place of the gear lever (a guess, 45 cm ahead and 27 to the right of the hips).

## Test plan
Two clients, then six, with `Net PktLag=100` and `Net PktLoss=2`; again with 250 ms.
1. Sprint until exhausted, turn, crouch, jump, for a minute: `p.NetShowCorrections 1` shows almost none.
2. Vault, step, climb, ladder and low and high cover 50 times each; lean out and shoot; destroy the cover.
3. Swim across a river, dive until breath runs out, climb out.
4. Get in and out of a moving car; shoot from the seat; compare aim on all machines.
5. Go down, be revived, let the helper disconnect half way, bleed out, respawn at the doctor.
6. Solo: switch near, 2 km apart, during a fight. A guest joins as Bonnie and stands where the partner stood.
7. Pull the cable and return at 5 s and at 25 s; stay away for 40 s.
8. Join late while others are masked, seated, down, dead, in cover and playing a looping clip.
9. No art at all, then a body without clips, then with clips: nobody freezes or slides in a T-pose.
