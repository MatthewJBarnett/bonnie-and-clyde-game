# BCCharacter: people, players, camera
**Written, not compiled in Unreal.** The C++ was type-checked with clang against hand-written stand-ins for the engine headers. That finds our own mistakes, not wrong ideas about the engine.
Owner: Matthew's side, except files whose names start with `Cast` (contributor 2).

| File | What it does |
|---|---|
| `BCCharacter` | One person: look, pose, seat, clips, ragdoll, knock-down, bleeding out, reviving, teleporting. `ABCPlayerCharacter` is the same and always relevant |
| `BCCharacterMovement` | Predicted movement: walk, sprint, crouch, cover, vault, step, climb, slide, ladder, swim, stamina, breath, hard landings |
| `BCPlayerController`, `BCPlayerCameraManager` | Input and camera: shoulder, aim, cover, car, first person, sweep between characters |
| `BCPartyComponent` (on the game state) | Solo partner, switching, guests taking over the partner, respawn, holding a character for 30 s after a lost connection |
| `BCPartnerController` | The computer's partner: follows, waits, takes cover, fights, revives, gets into the car |
| `BCAnimInstance`, `BCAnimGraph` | The animation graph, in C++; no Animation Blueprint is needed |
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
- Actions: `reload reload_<weapon> reload_round equip melee melee_<n> melee_heavy takedown block parry throw grapple choke shove held stagger hit hands_up cuffed mask revive enter_*_l enter_*_r leave_*`
- `PlayWarpedClip` needs root motion and a Motion Warping window named `Target`; without the window the clip plays without bending.

### Motion matching
Used only when `DA_AnimSet` has a `StandingDatabase` that contains clips. Python cannot fill one reliably, so once the clips exist: make a Pose Search schema (bones `hips foot_l foot_r`, trajectory -0.4 to 1.0 s) and databases `/Game/Generated/Characters/MotionMatching/PSD_Standing` and `PSD_Crouched`, add the movement clips, and run `characters.py` again. Until then clips are blended by speed and direction.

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
