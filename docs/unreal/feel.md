# How it feels in the hand
Shooting and driving, gone through in the code and worked out on paper on 31 December 2026. **Nothing here has been played yet.** The numbers are the best guess; a hand decides. Every table says what was, what that means, what is now, and why.

## Try these ten first
Open the console, type the name and a number, and go on playing. 1 is what the game is tuned to, 0 to 5 is allowed; nothing is saved. Say which number felt right and it goes into the code.

| | Console | What it does | Try | Where the real number is |
|---|---|---|---|---|
| 1 | `bc.Feel.Mouse` | speed of the view with the mouse | 0.6, 1.5 | `MouseSensitivity`, `BCPlayerController.h` |
| 2 | `bc.Feel.Stick` | speed of the view with the right stick | 0.8, 1.3 | `StickSensitivity`, same file |
| 3 | `bc.Feel.AimAssist` | slowing down and leaning towards a target, gamepad only | 0, 1.5 | `ApplyAimAssist`, `BCCombatMelee.cpp` |
| 4 | `bc.Feel.AimTime` | time until the gun is at the eye | 0.7, 1.4 | `ThirdPerson`, `BCPlayerCameraManager.cpp` |
| 5 | `bc.Feel.Recoil` | kick of all guns | 0.6, 1.4 | `KickUp`, `KickSide`, `BCWeaponTypes.cpp` |
| 6 | `bc.Feel.Spread` | width of the cone of all guns; for guests the host allows no less than 0.7 | 0.7, 1.3 | `Spread`, `Bloom`, same file |
| 7 | `bc.Feel.Steer` | how fast the wheel turns with keys and stick | 0.7, 1.4 | see driving |
| 8 | `bc.Feel.Grip` | grip of all tyres | 0.85, 1.15 | see driving |
| 9 | `bc.Feel.Brake` | strength of all brakes | 0.8, 1.3 | see driving |
| 10 | `bc.Feel.CarCamera` | how quickly the camera swings round behind the car | 0.6, 1.6 | see driving |

The settings page has mouse, stick, speed while aiming, help with aiming, field of view and shaking as well; both are multiplied.

## Shooting
### Looking and aiming
| | Was | For the hand | Now | Why |
|---|---|---|---|---|
| Mouse | 2 degrees for each unit of the action | unknown until played: either 8 cm of table for a full turn or half a centimetre, depending on whether the engine scales the action | 0.06 degrees for each step of the mouse, read past the action: 19 cm for a full turn at 800 dpi, 36 cm while aiming | the same on every engine version; 15 to 40 cm is where most people play |
| Stick, full | 165 degrees a second, no build-up | 2.2 s for a full turn: slow with somebody behind you | 185, and up to 268 after a third of a second right over; not while aiming | fast round, fine in the middle |
| Stick, aiming | 87 | good | 98 | goes with it |
| Up and down reversed | the help with aiming was reversed as well | it pushed away from the target | only the hand is reversed | fault |
| Help when the gun comes up | meant to be quick for a new target, but only for a single frame | nothing to be felt | for a quarter of a second up to 24 degrees a second, only within 5 degrees of somebody dangerous in plain sight | what a gamepad needs to compete with a mouse |
| Help afterwards | 4 degrees a second, only while the stick moves | lost while walking sideways round somebody | 6, also when only the legs move; turning is up to 50 % slower on the target (was 45 %) | |
| Gun to the eye | 90 % after 0.16 s | fine, a little soft | 0.13 s; down again 0.19 s | the first tenth decides |
| Camera | 335 cm behind, 165 cm and 56 cm to the side while aiming, 82 and 62 degrees | good | unchanged | |
| Being hit | two jolts for one hit, up to 1 degree for a pistol, and bullets follow the camera | every hit taken threw the shot | one jolt, and while aiming it mostly rolls the picture | losing should be the enemy's work, not the camera's |

### Guns
| | Was | For the hand | Now | Why |
|---|---|---|---|---|
| First shot, standing, aiming, calm | anywhere in the cone: revolver 0.7 degrees, at 25 m 74 % into the chest, Thompson 47 % | a good aim missed by dice | a fifth of the cone: 100 % at 25 m for all | the first bullet is a promise. Half a second of rest brings it back |
| Kick | only in the picture, all of it came back by itself, sideways by dice | nothing to learn, and pulling down made it worse | a third is a jolt; two thirds move the gun, 60 % of that returns after 0.14 s, less what the hand has already pulled back. The sway is the same every time, 7 to 12 % of chance | learnable: down, a little left in long bursts |
| Thompson | bloom to 3.4 degrees: 30 rounds for a deputy at 25 m | a hose | bloom to 1.3, the climb is about 4 degrees in the first second | the hand does the work, not the dice |

Rounds and seconds for a deputy (95 health), the crosshair kept on the chest, worked out with 4,000 tries each:

| | 10 m, was | 10 m, now | 25 m, was | 25 m, now |
|---|---|---|---|---|
| Revolver, 36 now 40 | 3.2, 0.79 s | 3.0, 0.72 s | 16.6 | 8.2 |
| Colt .45, 40 now 42 | 3.3, 0.45 s | 3.0, 0.38 s | 19.8 | 9.3 |
| Thompson, 21 now 24 | 5.0, 0.32 s | 4.0, 0.24 s | 30.3 | 6.2, 0.42 s |
| BAR, 46 | 3.0, 0.23 s | 3.0, 0.23 s | 3.4 | 3.0 |
| Springfield, 88 now 100 | 2, 1.15 s | 1 | 2 | 1 |
| Lever-action, 64 | 2, 0.95 s | same | 2 | same |

Eight rounds at 25 m for a pistol are for pulling the trigger as fast as it goes. Waiting half a second between shots makes it three. In the head one bullet of any gun is enough for a deputy, except the Thompson: two. A town marshal (80) falls to two revolver bullets now, was three. Pump gun: one shell up to about 12 m. The computer's people use the same guns; the wider cone of their long bursts stays about as it was, their damage rises by a tenth with the revolver and a seventh with the Thompson.

### Hits and cover
| | Was | For the hand | Now | Why |
|---|---|---|---|---|
| Hit | cross on the screen, blood, a flinch of 0.35 s | the ear got nothing beyond the noise at the wound | the wound is heard in the ear as well, lower and louder when it kills, dull metal for a car | the ear is faster than the eye |
| Out of cover | pull back for 0.22 s, hard | felt glued | 0.14 s and less exact | |
| Running out | nothing happened, and the end of the wall held you | the worst kind of sticking | whoever runs is out at once, back or past the open end | walking still stops at the end, so nobody falls into the open by accident |
| Leaning out | 0.22 s | | 0.17 s | |

