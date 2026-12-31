# Numbers to change while playing

Written on 31 December 2026 from the code, before anybody had compiled or played this state. Every value is a guess. The tables are sorted by how likely the guess is wrong; that order is a guess too.

**How to change one**
- **console** (key `~`): works right away, on this machine, until the game is closed. Example: `bc.Feel.Recoil 0.7`.
- **ini**: a file in `unreal/BonnieClyde/Config`, no compiling. Put the line under the section named here (add the section if it is not there) and start the game again. With several players the host's file counts, except for camera, mouse and stick.
- **data**: a file in `src`, then `node tools/export-data.mjs`, then start the game again.
- **code**: has to be compiled. When one of these is changed twice, move it into an ini.

Change one thing at a time, by a quarter or more: less is not felt. Write down the old and the new value.

## 1. Try these first
| What | Where | Now | Sensible |
|---|---|---|---|
| Bullets against a player: share of the damage | code `BCCombatComponent.cpp`, `ReceiveDamage` | 0.36, pellets 0.42. With 100 health a .38 needs 7 hits | 0.25 to 0.6 |
| Pause between two waves of police | code `BCLawDirector.cpp`, `31.5 - 1.5 * Stars` | 30 s at one star, 24 s at five | 20 to 60 s, never too short to load and help somebody up |
| Time between two cars of one wave | code `BCLawDirector.cpp`, `9.5 - Stars * 1.1` | 8.4 s to 4 s | 4 to 15 s |
| Officers' aim | ini DefaultGame `[/Script/BCLaw.BCLawSettings]` `Difficulty` | 1 | 0.6 to 1.4 |
| Mouse | console `bc.Feel.Mouse` | 1 | 0.6 to 1.5 |
| Kick of the guns | console `bc.Feel.Recoil` | 1 | 0.6 to 1.4 |
| Time until the gun is at the eye | console `bc.Feel.AimTime` | 1 | 0.7 to 1.4 |
| Cone of the guns | console `bc.Feel.Spread` | 1 | 0.7 to 1.3 |
| Grip of all tires | console `bc.Feel.Grip` | 1 | 0.85 to 1.15 |
| How fast the wheel turns | console `bc.Feel.Steer` | 1 | 0.7 to 1.4 |
| Camera behind the car | console `bc.Feel.CarCamera` | 1 | 0.6 to 1.6 |
| Brakes | console `bc.Feel.Brake` | 1 | 0.8 to 1.3 |

## 2. Police and jail
All `BCLawSettings` lines go into DefaultGame.ini under `[/Script/BCLaw.BCLawSettings]`.

| What | Where | Now | Sensible |
|---|---|---|---|
| Hiding until the stars fall | code `BCLawSubsystem.cpp`, `SearchNeed` | 13 s + 11 s a star | 10 + 6 to 20 + 20 |
| Largest circle of the search | same, `ZoneMax` | on foot 105 m + 34 m a star, by car 210 m + 62 m a star | 0.6 to 1.5 times |
| Speed of the hired truck when the rope is tight | code `BCLawBooking.cpp`, `TruckPullSpeed` | 2.5 m/s | 1.5 to 4 m/s |
| Rope: car near the window, speed when tight | same, `RopeReach`, `PullSpeed` | 9 m, 4 m/s | 6 to 14 m, 3 to 7 m/s |
| Fine | code `BCLawCustody.cpp`, `Judge` | $45 for the first arrest, $20 more for each later one, $35 a star; $25 to $400 | half to double |
| Time in handcuffs, for a rescue | ini `BCLawSettings`, `HeldSeconds`; 10 s more with a friend near | 14 s | 10 to 25 s |
| Until the handcuffs close | code `BCLawCustody.cpp`, `Touch` | 2.4 s, hands up 1.1 s | 1.5 to 4 s |
| Longest and lightest sentence | ini `BCLawSettings`, `MaxSentence`, `BaseSentence` | 100 s, 45 s | 60 to 100 s, 25 to 60 s |
| When the police fire | code `BCLawTypes.h`, `MayBeShot` | From two stars, or at one star for 60 s after firing within 70 m of an officer. At one star they order and arrest. Before: from one star | 1 to 3 stars |
| When a townsperson fires | code `BCBrainComponent.cpp`, `OnStimulus`, `OnHurt`, `OnThreatened` | A player has hit somebody with a bullet in the last 8 s, seen, within 15 m: 35 percent of the brave with a gun. Or shot at themselves, or robbed in their own store. One person within 60 m. Ends at 30 m, after 4 s out of sight, or when the gun is put away | 0 to 50 percent |
| Warning before that | code `BCBrainCombat.cpp`, `StartCombat`; `BCCombatShooting.cpp`, `bFirstGone` | "Drop the gun!", 3 s; the first bullet of everybody at a player goes 1.7 m over the chest | 2 to 5 s |
| The search ends at the latest | code `BCLawSubsystem.cpp`, `TickSearch`; `BCLawWitnesses.cpp`, `Sighting` | In Grapevine 110 s after they were last seen; calls of townspeople stop after 40 s. Usually 24 s at one star, 46 at three, outside the area | 60 to 180 s |
| New coat, car or colour | code `BCLawSubsystem.cpp`, `TickSearch`, `Match` | In Grapevine the search ends after 4 s unseen with no officer within 38 m. Elsewhere 1.7 times as fast | 2 to 10 s |
| Robbing a person | code `BCBrainComponent.cpp`, `OnThreatened`, `TickSurrender`; `BCNPCCharacter.cpp`, `PurseCents` | Aim within 9 m; 8 percent run instead; wallet after 1 s, they run 1.2 s later and tell it 2 s after that; $0.15 to $8.65, workers up to $4.35, rich ones up to $34 | 0.5 to 3 s |
| The bell after a store | code `BCLawTypes.cpp`, row `robbery` | 1 s after the last robber is out of the door. Before: 14 | 1 to 15 s |
| Clerk empties the drawer | code `BCRobberySubsystem.cpp`, `TickPeople` | By itself with a gun pointed at them, 3.6 s a drawer, 1.8 s after a shot | 1 to 5 s |
| Arrest in Grapevine | code `BCLawCustody.cpp`, `ShortSeconds`, `ShortHandsUp`, `SendHome`; ini `[TownGame] AfterArrest` | 5 s in handcuffs, then the street before the little jail, its door open (without it the Telephone Office); fine $20 at one star to $60 at five, never more than one has; weapons kept, stars gone, 20 s of peace. Hands up and nobody comes: 15 s | 3 to 8 s |
| Death in Grapevine | code `BCCharacter.cpp`, `Down.End`, `DeadTime`; ini `[TownGame] AfterDeath`, `BCEconomySettings` | Alone at once, with a friend within 60 m 20 s; then 5 s, then before City Drug; a tenth of the money, at most $40; weapons kept, stars gone, 20 s of peace | 3 to 8 s |
| Until the first officer is sent, after somebody has told | code `BCLawSubsystem.cpp`, `Delay`; `BCLawDirector.cpp`, `Station / 60` | 2 s when an officer saw it, else 5 s; then up to 12 s for the way from the station, then they drive the last 140 to 225 m. By calculation 20 to 35 s in Grapevine | 15 to 60 s |
| One pin of the lock, of four | code `BCLawCustody.cpp`, `PinSeconds` | 6 s | 4 to 9 s |
| The sergeant finds the saw in the pie | code `BCLawBooking.cpp`, `HandInPie` and `TickHelp` | 0.2, known name 0.6 | 0.1 to 0.7 |
| Help sent to somebody alone | code `BCLawTypes.h` `HelpIn`, `BCLawBooking.cpp` `HelpWay` | word after 10 s, help 20 s later | 5 to 20 s, 10 to 40 s |
| Police cars at once, officers at once | ini `BCLawSettings`, `MaxCars`, `MaxOfficers` | 8, 26 | 4 to 10, 12 to 30 |
| Stars for a crime | code `BCLawTypes.cpp`, `GetCrime`, third number is the least | bank 3, murder 2 | 1 to 4 |

## 3. Shooting and wounds
| What | Where | Now | Sensible |
|---|---|---|---|
| Health of officers | code `BCLawTypes.cpp`, `Agencies`, first number | marshal 80, deputy 95, state 110, ranger 140, Hamer's men 160 | 60 to 160 |
| Their skill, 0 to 1 | same, second number | 0.25, 0.38, 0.5, 0.7, 0.8 | 0.15 to 0.8 |
| How many shoot at one person at once | ini DefaultGame `[/Script/BCAI.BCAISettings]` `ShootersPerTarget` | 4 | 2 to 6 |
| Damage of a gun | code `BCWeaponTypes.cpp`, first number after the way of loading | .38 40, .45 42, Thompson 24, BAR 46, rifle 100, pump 9 x 14, sawed-off 11 x 13 | 0.7 to 1.4 times |
| Time to bleed out | ini DefaultBCCharacter `[/Script/BCCharacter.BCCharacterSettings]` `BleedOutSeconds` | 45 s | 30 to 90 s |
| Time to help somebody up | same, `ReviveSeconds` | 4 s | 2.5 to 6 s |
| A friend's first stray bullets | code `BCCombatComponent.cpp`, `FriendShotFirst` | 0.3 of the damage for 0.8 s | 0.1 to 1 |
| Help with aiming, gamepad only | console `bc.Feel.AimAssist` | 1 | 0 to 1.5 |
| Dynamite: fuse, radius | code `BCWeaponTypes.cpp` | 4.2 s, 8.5 m | 3 to 6 s, 6 to 10 m |

## 4. Money and robberies
All `BCEconomySettings` lines go into DefaultBCEconomy.ini under `[/Script/BCEconomy.BCEconomySettings]`.

| What | Where | Now | Sensible |
|---|---|---|---|
| Time until the police come to a robbery | ini `ResponseScale` | 1 | 0.6 to 1.8 |
| Take of all robberies | ini `TakeScale`; not the sums written into missions | 1 | 0.5 to 2 |
| All prices | ini `PriceScale` | 1 | 0.5 to 2 |
| Grapevine bank by the front door | data `src/content/missions/side_banks.js` | $610 | $300 to $1000 |
| Empty a drawer, break open the boxes | code `BCRobberySubsystem.cpp`, `AddRob` | 1.7 s; 5 s, without a tool 15 s | 1 to 3 s; 3 to 8 s, 10 to 20 s |
| Far enough from the robbed place | ini `EscapeMetres` | 90 m | 60 to 200 m |
| Weight in the pockets | ini `PocketKilograms` | 35 kg | 20 to 50 kg |
| Doctor after a defeat | ini `DoctorShare`, `DoctorMost` (cents) | a tenth, at most $40 | 0.05 to 0.2 |
| Bonus and more enemies with friends | ini DefaultGame `[/Script/BCMissions.BCMissionSettings]` `ShareBonus`, `ExtraEnemies` | 0.6, 0.22 | 0.3 to 1, 0.1 to 0.4 |

## 5. Camera and walking
| What | Where | Now | Sensible |
|---|---|---|---|
| Lens and distance behind a person | settings page; code `BCPlayerCameraManager.h`, `BaseFov`, `Distance` | 82 degrees, 3.35 m | 70 to 95, 2.6 to 4.2 m |
| While aiming: distance, shoulder, lens | same, `AimDistance`, `AimShoulder`, `AimFov` | 1.65 m, 0.56 m, 62 degrees | 1.2 to 2.2 m, 0.4 to 0.7 m, 50 to 68 |
| Distance behind a car | code `BCPlayerCameraManager.cpp`, `Vehicle` | 1.75 x its size + 1.9 m | 1.4 to 2.2 |
| Running, sprinting, breath | data `src/systems/cast/roster.js`, `move` | Clyde 4 m/s, 6.1 m/s, 9 s; Bonnie 3.8, 5.6, 8 s | 3.5 to 5, 5 to 7.5, 6 to 20 s |
| Walking while aiming | code `BCCharacterMovement.h`, `AimSpeed` | 1.95 m/s | 1.5 to 2.8 m/s |

## 6. Cars
All in DefaultGame.ini under `[/Script/BCVehicles.BCVehicleSettings]`.

| What | Name | Now | Sensible |
|---|---|---|---|
| Power of all engines | `TorqueScale` | 1 | 0.8 to 1.4 |
| Damage to cars | `DamageScale` | 1 | 0.5 to 1.5 |
| Starting without a key | `HotWireSeconds` | 3 s | 5 to 20 s |
| Getting in, getting out | `EnterSeconds`, `LeaveSeconds` | 1.2 s, 1 s | 0.7 to 1.8 s |
| Fuel, how much faster than in life | `FuelScale` | 22 | 8 to 40 |
| Shaking on dirt roads | `RoadShake` | 1 | 0.3 to 1.3 |

## 7. The world and its pace
| What | Where | Now | Sensible |
|---|---|---|---|
| Length of a day | console, host: `BC.TimeScale 60`; for good: code `BCGameFramework.h`, `TimeScale`, both places | 60: a minute is an hour | 30 to 90 |
| Time between two meetings on the road | ini DefaultGame `[/Script/BCMissions.BCMissionSettings]` `EncounterMinMinutes`, `EncounterMaxMinutes` | 5, 11 | 3 to 8, 7 to 20 |
| Rest after a job before the next one calls | same, `RestSeconds` | 75 s | 30 to 180 s |
| Side jobs on the map | same, `MaxOffers` | 6 | 3 to 8 |
| Text on the screen: a letter, the shortest line | same, `LetterSeconds`, `LineMin` | 0.058 s, 1.7 s | 0.045 to 0.075 s, 1.2 to 2.5 s |
| People for each kilometer, town and city | ini DefaultGame `[/Script/BCAI.BCAISettings]` `TownPeoplePerKm`, `CityPeoplePerKm` | 60, 120 | 30 to 90, 60 to 180 |
| Cars around one player | same, `CarsPerPlayer` | 24 | 8 to 32 |
| Opinion at which a resident is a friend, hides you | ini DefaultGame `[/Script/BCLife.BCLifeSettings]` `FriendAt`, `HideAt` | 25, 38 | 15 to 40, 25 to 60 |
| How far one hears a friend's voice | ini DefaultGame `[/Script/BCAudio.BCAudioSettings]` `ChatFar` | 45 m | 25 to 80 m |
| Light at night | ini DefaultBCEnvironment `[/Script/BCEnvironment.BCEnvironmentSettings]` `NightHelp` | 1.2 | 1 to 2 |

More about the `bc.Feel` ten, and which line of code each touches: `docs/unreal/feel.md`.

## What the test player can tell by itself
`Scripts/check_next.sh` asks whether something works, not whether it is right. It also prints what it has measured on the way, in `send_back.txt`.

| How | Values |
|---|---|
| **It prints the number.** Compare it with the table | `walk`: metres in two seconds (at 4 m/s about 7). `shoot`: seconds until the gun is at the eye, cone, kick of one shot. `drive`: seconds to get in and out, metres in four seconds, from how many km/h it brakes in how many metres. `rob`: dollars from one till, and how long the key was down. `arrest`: seconds from hands up to handcuffs (with the officer's way), to the cell (3 of them the test waits by itself), the whole sentence, the fine. `bank`: seconds until the first officer is within 90 m and until the stars have fallen, the whole drive with stops and state of the car. `two`: seconds until a friend is arrested and until the cell door is open |
| **It could work out**, but no step goes there | Hits until somebody falls, for each gun and officer. Bleeding out and helping up. Starting without a key. Search circle, pause between waves, cars of one wave, cars and officers at once. One pin of the lock, breaking open boxes. Rope, hired truck, help sent to the cell, the saw in the pie. Fuel. Length of a day. Time between two meetings, rest between jobs. People and cars around the player |
| **Only people can say it** | Mouse, stick, help with aiming, all three cameras, lens. Whether kick and cone feel right. How fast the wheel turns, shaking. Officers' aim, damage of a friend's stray bullets. All prices, the doctor, bonuses. Speed of text. How far a voice carries. Light at night. Side jobs on the map. Opinion of a friend |

A number from the test says what is. Whether it is fun is in the folder "Grapevine notes": F8 in the game, `docs/unreal/ui.md`.
