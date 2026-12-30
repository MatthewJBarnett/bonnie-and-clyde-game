# First playable: our own characters on the test map
Written, not compiled. Goal: 1 to 6 players on `L_Sandbox` with the real rules (`ABCOnlineGameMode`), each with their own `BCCharacter`, who walk, sprint, aim, shoot, drive and see each other. **No generated asset is needed.** Whatever is missing is a warning in the log and a stand-in on the screen.

## Start it
| Where | How |
|---|---|
| Editor, alone | console: `BC.First` |
| Editor, two players in one process, perfect line | `BC.First 2` |
| The same with 100 ms and 2% loss | `BC.First 2 100 2` |
| Two separate programs | `Scripts/play.sh 2 0 0`, later `2 100 2`, then `6`. `BCSANDBOX=1` keeps the old stand-in |
| A running `-game` program | console: `BC.Host`, the other one `open 127.0.0.1` |

`BC.First` opens the test map itself; no other map has to be saved or open. The console key is the one under Escape (`~`). The Play button still gives BCSandbox's stand-in, because the map names that game mode, so `Automation RunTests BC.Sandbox` keeps working.

Automatic tests: `-BCSkipTitle` on the command line (the same as `-bcplay`) skips the title and the page to choose a character, on every machine.

**Better bodies than the stand-in below:** run `python3 assets-src/characters/standin.py` (writes `SourceArt/characters/default.glb`, `clyde.glb`, `bonnie.glb`), then in the editor's Python console `import build_all; build_all.run(['characters'])`. Our own skeleton and animation graph then run; without them the engine's figure is shown.

## What you should see
1. A short black fade (under a second), then a figure from behind: the engine's tutorial body with a **coloured hat**, a different colour for each character. If the engine has no tutorial content: a cylinder with a head, a nose and the hat.
2. Alone: a second figure (Bonnie, played by the computer) that follows. With two or more players she is not there.
3. Up to three parked cars made of boxes, 7 to 17 m from the start.

| Try | Keys | Expected |
|---|---|---|
| Walk, sprint, crouch, jump, first person | WASD, Shift, C, Space, V | no sliding back, no jerks |
| Aim | hold the right button | the camera moves in; a dark box appears in the hand and points where you look. It draws the gun by itself |
| Shoot | left button | flash and noise events, kick, chips at the wall. The clip holds 6, 36 rounds in all. R loads, H puts it away. The gun is a revolver |
| Fists | F | a blow, with the gun away or out |
| Car | stand beside it, E; W S A D, Space; E gets out | sits down after 1.5 s; the body stands in the seat because it has no sitting pose yet |
| Take cover | Q at the brick wall | slides along the wall |

**Two players:** each window shows the other one with another hat, moving smoothly. Shoot at a wall: the other sees the box point and hears about it. Shooting a friend does nothing (friendly fire is off). Both get into one car: the driver drives, the other sits beside; look from both windows. Close the second window: its figure stays for 60 seconds.

## The path, step by step, for finding where it stops
| Step | Where | If it fails |
|---|---|---|
| Game mode | `GameModeOverride` in `BCPlayCommands.cpp`, or `?game=` in the address | log "BCOnline is not in this build" |
| Pawn and controller classes | event in `BCCharacterModule.cpp`; a mode with its own pawn keeps it | a flying camera without a body: the event did not run |
| Services on the game state | `ABCGameState::PostInitializeComponents`; Missions, Life and Environment are left out on test maps | log "Game state service not found" |
| May the guest in? | `ABCOnlineGameMode::PreLogin`; the editor's listen server counts as open | the client's log has the reason in words |
| Character name | `InitNewPlayer`: `?Cast=` or the first free one in `cast.json`, else ten built-in names | log "cast.json is missing" |
| Place | the `PlayerStart`; later players beside a friend | |
| Pawn, then `UBCPartyComponent::SetUpNewPlayer` one tick later | gives the name, holds the person until the ground is found | screen stays black: no floor that blocks `Pawn` under the start |
| Body | `UBCAppearanceComponent::LoadBody`, `DA_Body_default`, then `UBCStandInBody` | log "plays with a stand-in body" (expected) |
| Abilities, combat component | `UBCCombatSubsystem::Equip`, one frame after the pawn | no gun |
| First gun | `StartWeapons` in `BCCharacterSettings.h`, given in `ABCCharacter::ServerTick` | |
| Input | `ABCPlayerController::SetupInputComponent`, keys in `BCInputSubsystem.cpp` | nothing reacts: click into the window; then `showdebug enhancedinput` |
| Title page | skipped in the editor and with `-BCSkipTitle` | with `-game` without it the menu opens first |
| Cars | `ABCOnlineGameMode::ParkTestCars`, one second after the start | log "Test map: n cars parked" |

## Test maps and the real map
Every map outside `/Game/Generated/World/` is a test map (`BCTestMap.h`): no map heights, traffic, crowds or trains, no missions, residents or weather, nothing saved to disk. `BC.TestMap.Everything 1`, set before starting, turns it all on, to try those modules in the sandbox; people and places will then stand at the heights of the real map.
Hosting from the menu opens the test map as long as `BC_World` does not exist.

## Expected warnings
`No body for clyde yet`, `plays with a stand-in body`, `there are no combat visuals yet`, `No MPC_BC_World`, a missing audio bank, `there is no /Game/Generated/World/BC_World yet`.

## Please send back
In `docs/CONTRIBUTOR2.md`, for `BC.First` and then for `BC.First 2`:
1. Did it start? The step in the table above where it stopped, and the call stack if it crashed.
2. All lines with `Error` or `Ensure`, and the `LogBC*` warnings that are not in the list above.
3. A picture of each (`docs/unreal/shots/first_1.jpg`, `first_2.jpg`, under 500 KB).
4. Yes or no: walk, sprint, aim, shoot, enter, drive, leave, seen by the other window. Anything that jerks, slides or points the wrong way, above all: **does the figure face the way it walks, and do the box and the shots go where the camera looks?**
5. With `BC.First 2 100 2`: `p.NetShowCorrections 1` in the client's window while sprinting in circles; are there red shapes all the time or almost never?

If something in here crashes, turn off one part and go on: `net.Iris.UseIrisReplication 0` before the start (network), `bMotionMatching = false` in `BCCharacter.Build.cs` (animation).
