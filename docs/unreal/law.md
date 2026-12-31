# BCLaw: witnesses, heat, police, jail, courts of rumour, Frank Hamer
Written, not compiled. The sources pass a syntax and type check against hand-written stand-ins for the engine headers, nothing more.

## The idea
A crime costs nothing until somebody tells. A witness has to see it, make up their mind, reach a telephone that works and be believed. Everything the law knows is what somebody told it: a face, a coat, a car, a plate, a place. So a careful crew can work in silence, and a loud one can still get away by changing what the law is looking for.

## Fair for six
- **Only people who were seen are named.** Each witness carries a list of the people they saw, with how they looked. A report raises heat for those and nobody else. An alarm wire tells where, not who, unless somebody in the building was watching. A place with no names gets one car that looks around.
- **Heat is personal.** Standing beside a wanted friend, or riding as a passenger, is not a crime.
- **Shared heat** exists between people seen working together: taking an armed part in the same robbery (1.0), firing at officers who chase a friend (1.0), freeing a prisoner (0.9), driving a hunted person for five seconds in view of officers (0.85), carrying loot (0.6), getting somebody back on their feet (0.45). A member's stars are the higher of their own heat and the crew's heat times that number. A member's own later crimes lift the crew to 60% of them.
- Each person is searched for, escapes, crosses a state line and is arrested alone. Whoever gets away leaves the crew file.
- Officers fight only those who used violence against people or police. Everyone else is walked up to and handcuffed. Officers have no order against somebody who is not wanted; their aim lane is checked by `AttackTarget`, but a stray bullet is a real bullet.
- A player who has lost the connection, or who is in a cutscene of their own, is not seen, hunted or arrested meanwhile.
- One more car comes for every two wanted people after the first two. Crews far apart get their own pursuit within a shared limit.

## Pieces
| File | Does |
|---|---|
| `BCCore/Public/Interfaces/BCLawInterface.h` | everything other modules may use |
| `BCLawSubsystem` | server: people, heat, crews, recognition, search, state lines, memory, save |
| `BCLawWitnesses` | incidents, tellers, telephones, trunk lines, alarms |
| `BCLawDirector` | carloads, dispatch, roadblocks, pursuit driving |
| `BCLawMan` | orders for one officer. The body is an ordinary person of `BCAI` with the weapons of `BCCombat` |
| `BCLawCustody` | handcuffs, bribes, cells, lock picking, breakouts |
| `BCLawCourts` | what each town has heard and thinks |
| `BCLawHunter` | Frank Hamer |
| `BCLawStateComponent` | on the game state: the service, replicated world state, prompts |
| `BCLawPlayerComponent` | on each player state: replicated standing, requests |
| `BCLawProps` | terminal box or pole, roadblock |
| `BCLawRoadNet` | questions to the world map |

**Built on 31 December:** `python3 assets-src/props/export.py ../law/build --look`, without Blender. Seen there, not in Unreal. Models: `assets-src/law/build.py` makes `law_phone_box`, `law_barrier`, `law_nail_board` in the props area; the pole is `telegraph_pole` of `assets-src/props`. No editor script is needed: `import_art.py` brings them in, and plain shapes stand in until then.

## For other modules
Server: `IBCLawInterface::Get(this)->ReportCrime(...)` with who, whom, where. Repeats of the same crime by the same person within 2.5 s are ignored, so two modules may report the same thing. Crime ids: suspicion trespass speeding vandalism brandish sabotage moonshine theft mugging burglary bribery assault gunfire car_theft carjack hit_and_run arson explosion robbery bank_robbery train_robbery armory kidnap resisting murder murder_cop assault_cop jailbreak, and common synonyms.
- Heard without being called: combat shot, damage, death, explosion, surrendered, revived; vehicle hit person; sacks taken; `BC.Event.AI.Arrest`; `BC.Event.Crime`; `BC.Event.Robbery.Start` (Name = place).
- **Economy**: raise `BC.Event.Robbery.Start` with the robber as Instigator when a till, clerk or vault is attacked. Bribes and fines are already taken from the purse; `BC.Event.Law.Paid` says how much. `GetOpinion` can move prices.
- **Missions**: `SetHeat`, `ClearHeat`, `SpawnPolice`, `SilenceWitness`, `SetSuppressed(Reason, true, Player)` for one player's scene, without a player for everybody. `SpreadRumour(cast id, "eastham_raid", ...)` puts Hamer on the case; otherwise he starts in February 1934 (day 700), or once somebody has 60 federal points and two dead officers.
- **Life**: `SpreadRumour` for good deeds, `NotifySleep` for beds.
- **Interface**: `IBCLawPlayerInterface::Get(PlayerState)` for stars, zone, bulletin, arrest prompt and jail; `IBCLawInterface` for notices, calls, cut lines, alarms and verdicts. Show a notice when `About` is none or the player's cast id. During an arrest offer the three `EBCArrestChoice` until `Deadline`. In jail offer pay, bribe and a held key for picking; show `NextRound` as footsteps.
- **Audio**: ring a bell at each `GetAlarms()` entry until `Until`; `BC.Event.LawFX.WireCut`.
- **Online**: save `ExportSave()`, restore with `ImportSave()`. Records belong to the cast member, so somebody who comes back as the same person is as wanted as before.

## Telephones
Every bank, shop, station and so on has a telephone. Banks, stores, police and a few more have a terminal box on the back wall; each town has one pole on its last wire. Hold the key 1.8 s at a box (one building, a day), 3 s at the pole (whole town, a day and a half; reinforcements are halved and take 2.4 times as long). A witness who finds a dead line tries one more, then rides for help, 50 to 80 s. Silencing works through the witness: `CanWitness()` false for 1.6 s is enough.

## Being recognised
Recognition fills with how well the person fits the bulletin, distance, attention and light: right outfit 1, other clothes 0.28, mask at least 0.85; car model 0.4, colour 0.3, plate 0.45. Somebody with no bounty and no memory in this state is never looked at twice, unless a gun is out. New clothes, another car, new plates or paint speed up the search by 1.7.

Search: the zone starts at 55 + 16 x stars metres and grows to 105 + 34 x stars on foot or 210 + 62 x stars by car. It ends after 13 + 11 x stars seconds outside; inside, time runs at 0.32, and at a fifth of that with an officer within 38 m. Citizens may telephone a sighting every 7 s.

State lines: marshals, deputies, state police, posse and Guard stop. The state remembers for heat / 0.55 days. A stolen car over the line adds federal points; at 30, 55 and 85 points, one, two or three stars cross with you.

## Who comes
| Stars | Cars |
|---|---|
| 1 | marshal, Model A |
| 2 | deputy, marshal |
| 3 | state, deputy, state; roadblocks |
| 4 | ranger, 2 state, deputy; nail boards, two roadblocks |
| 5 | ranger, posse, National Guard, state, ranger |

Limits: 8 cars for one pursuit, 14 in all, 26 men (Project Settings, BC Law). They appear on a road 165 to 210 m off, out of every player's sight, after a time that depends on the nearest police station. Chase places: 0 leans on the rear quarter, 1 pulls alongside, 2 gets in front and brakes, the rest hang back in two files. Where a town loves somebody (opinion above 0.4) no posse rides; state police come instead.

## Arrest and jail
Cuffs close in 2.4 s (1.1 s with hands up). Eight seconds to choose: go quietly, bribe (marshals and deputies, under three stars, no violence), tear loose. The prisoner is held 14 s, or 24 s while a free friend is within 500 m. With nobody near, the car comes 2.5 s after the choice. A friend can pull them loose in 3 s or stop the officer. Sentence 45 s x (0.6 + 0.47 x stars), lighter or heavier by up to 35% with the town's opinion, at most 100 s, for that player only. Whoever has had the hands up for 50 s without an officer getting through is taken to the cell anyway, so an arrest never takes more than three minutes (`check_next.sh cell`). Ways out: fine, turnkey (60% of the fine, 7 in 10), four pins of 6 s with hands off when the turnkey walks past every 14 to 26 s, a friend at the cell door for 6 s, dynamite within 6 m. Cells and doors come from `buildings.json` (marks with role `prisoner`). Four stars in Texas means Eastham.

### The papers of an arrest (`BCLawBooking.cpp`)
Players only, inside the sentence and never on top of it. Search 2.5 s, photograph 2 s, prints 2 s, then one question for 15 s; no answer is silence.
- **Search**: what they really carry. Sacks go to the station as they are, with their shares. Items that `items.json` calls `illegal` or `quiet`, and unlawful guns, go into a sack there: back room, records room, office or front desk. It can be stolen back. Lawful guns come back at the desk for whoever leaves by the front door, and join the evidence for whoever breaks out. In a mission guns are left alone, because checkpoints keep their own account of them. A marked map or a deed gives away a hideout.
- **Question**: made only of what lies in this office's file (`IBCWordInterface::GetFile`). Silence: nothing changes. Truth (the hideout): half the time. A lie (another roof in the state): three quarters, unless the map on the table says otherwise, then 15% more. Naming somebody they were seen with: 0.6. Never above 100 s. A lie that was checked and found empty (`bExposed`) is remembered: the next one saves no time.
- Everything goes to `IBCWordInterface::Book`, once. Without that module nothing happens. Who breaks out before the prints or the question leaves only what was taken so far.
- Friends get no message about it. The words are replicated to the prisoner only.

### Behind bars
Work on the lock; talk to the next cell (where the evidence lies, how many sheets this office has, today's headline, then half a hacksaw blade for $5: one pin less); the window at the foot of the front wall, a camera on the prisoner's machine only. From there one can call to friends within 60 m, and pass a note to somebody within 8 m. While a friend stands there the lock goes 1.6 times as fast. The fine can be paid at any moment, also at the desk. Nothing another player does makes a sentence longer.

> **Changed on 30 December 2026: `docs/LEGEND.md`.** Officers, reinforcements and roadblocks know only what the office that looks after the place has learned; an alarm tells where, never who; towns hear through `IBCWordInterface`. The two sections below are the fallback without `legend.json`, except the stages and moves of Hamer.

### Being caught, second by second (31 December 2026, not compiled, not played)
| | Before | Now |
|---|---|---|
| Handcuffs, alone, "Give up" | 14 s, nothing to do after the first choice | 2.5 s after the choice |
| Handcuffs with friends | 24 s, also with nobody near | 24 s with a free friend within 500 m, else as alone |
| Desk, first time | search, picture, prints 6.5 s, question up to 15 s | the same |
| Desk, office has the prints | the same again | search 2.5 s, then the question |
| A lie the second time | a quarter less time, always | nothing, once an earlier one was found empty |
| Longest sentence | 180 s | 100 s, and work, talk, window, bribe and fine from the first second in the cell |
| What was taken | a sack somewhere in the station | the prisoner sees where it goes, and has a marker on the map until somebody picks it up; saved |
| Friend at the desk | only the friend's own file | pays the fine; hands in a whole pie with a hacksaw in it |
| Friend at the window | note, keeps watch | also a rope or tow chain from the bars to the car |

- **Pie**: two of the four pins. The sergeant cuts it open first in 2 cases of 10, and in 6 of 10 when his office has the bringer's name. Then both things are gone and it counts as resisting.
- **Nobody to play with outside** (alone, or all friends in cells): after 10 s in the cell the partner, else the most loyal companion (50 or more), else a resident for whom they once did a favor (opinion 30 or more) sends word what they will do and comes 20 s later. "Send word: Stay away" calls it off. Money in the hideouts covers the fine: they pay it. Otherwise at night: a hired man with a truck and a rope. Otherwise a pie. Whoever is wanted can only send the truck. Not with less than 45 s left. Not saved: after loading they offer it again.
- **What everybody sees** (`ABCLawBars`): a barred window at the foot of the front wall, there from the first time somebody sits behind it; a hanging rope to the car; then the broken wall of BCCombat (`BreakWall`), rubble and bent bars. New bars are in when the cell is used again.
- **Rope**: the prisoner stands at the window, the friend's car within 9 m, a rope or tow chain in the friend's pockets. When the car is 15 m away it must be going 4 m/s, otherwise the rope comes loose. The rope is gone either way. It counts as a jail break, and the driver has helped.
- Only somebody who is not wanted can use the desk.
- **What remains**: picture and prints in this office for good, what was said, what was found in the pockets, a day of grace after the front door, a hunt after a break.

## Courts of rumour
Every deed rides to the other towns at 0.5 km per game hour, jumps over working wires when it is big, and is printed at six next morning. Each town adds it to its opinion (-1 to 1) and fame (0 to 1), a little larger with each telling. West Dallas starts friendly, Dallas cool. A bank robbery pleases everyone but the town whose bank it was. Opinion fades by 4% a day. It decides who looks away, who telephones, sentences and fines.

## Frank Hamer
He keeps a file on each player: places where they stop for 14 s, roads driven over and over (200 m squares), plates. Closeness 0 to 100 grows with habits and paying crimes, falls with new places, new cars and state lines. Stages at 1, 20, 45, 70, 90.
- From 2: two men in a parked sedan near a favourite place.
- From 3: a stopped truck on a road they always take, five men in the brush. There is always a warning 160 m before it.
- From 4: two dark cars at the door, more likely when they sleep where he expects.
One Hamer at a time. He can be hurt, which costs him three days, never killed. The men beside him have invented names. Losing him takes 38% off what he has. He never goes after somebody without a bounty or federal points.

## Network
- Everything is decided on the server. A client can only ask: surrender, arrest choice, jail choice (at most eight a second), and prompts, which `BCInteraction` checks for distance and time on the server.
- Late joiners get everything from replicated state: `BCLawPlayerComponent` (stars, crew, zone and custody to all; bulletin, prompt, jail, prices and warning to the owner), `BCLawStateComponent` (cut lines, calls, alarms, verdicts, Hamer, last six notices), box, pole and roadblock actors, and the people and cars of the other modules. Old notices are not announced again.
- Push model everywhere. Boxes are dormant until cut. Player states send once a second by themselves, so changes ask for an update at once.
- Estimate per player in a five-star chase: own component 0.4 KB/s, five others 0.5, state component 0.2, roadblock under 0.1. Officers and cars are in the budgets of `BCAI` and `BCVehicles`; at most about 10 officers and 5 cars are relevant to one player at a time.
- Server cost: at most 320 sight traces a second for the whole law, three to five feeler traces per police driver every third frame, officers think five times a second.

## What others must provide
- `BCAI`: a population look called `hamer`. While `CommandBehavior` or `CommandMove` holds, a person must not shoot on their own account; the law relies on it to arrest without firing. Passengers may shoot only after `SetEnemy` without a command.
- `BCVehicles`: `SetLawDriveInput` is called every frame while an officer drives.
- `BCEconomy`: `BC.Event.Robbery.Start`.
- `BCUI`: the arrest and jail panels, stars, zones, witness markers.

## Check when compiling
- `FJsonObject::Values` has shared-string keys in 5.8; the code uses `*Pair.Key`, which should fit both kinds.
- `FindComponentByInterface(UClass*)` and its use inside interface classes before the end of the class.
- `UWorld::OverlapAnyTestByObjectType`, `FCollisionObjectQueryParams::AllDynamicObjects`.
- `USceneComponent::SetVisibility(bool, bool)` on scene components with registered children.
- `ULocalLightComponent::SetIntensityUnits` in a constructor.
- Reflected `uint32` property `CellDoor` (replicated, not visible to Blueprints).
- Class path `/Script/BCLaw.BCLawStateComponent` in `BCLawModule.cpp`.
- `SetupIrisSupport(Target)` in `BCLaw.Build.cs`.

## Test plan
With 2 and 6 clients, `Net PktLag=100 PktLoss=2`:
1. A robs a store masked, B stands in the street. Only A gets stars. B drives A away in view of the police: after five seconds B is in the crew.
2. Cut the box behind Grapevine bank, rob it: no alarm, a teller runs, finds the line dead, rides for help. Cut the pole at Gibsland: a third player elsewhere sees the line on the map.
3. Three stars in a car: the first car presses, the second comes alongside, a roadblock stands ahead with one side open. Drive through the barrier; it lies flat for everyone.
4. Cross from Texas to Oklahoma: deputies stop, others in the crew who stay behind keep their stars.
5. One player is cuffed; a friend pulls them loose. Again without a friend: cell, pick the lock, get caught on the turnkey's round. A friend opens the door.
6. A fourth player joins during the chase: stars, zone, roadblock, cut lines and the prisoner's cell are all right, and no old notices appear.
7. Pull the cable of a wanted player for 20 s: officers lose interest in the body, stars are back after reconnecting.
8. `bHunterFromStart`, sleep three nights at the Barrow station: a sedan appears, then a raid. Change place and car: closeness falls.
9. `stat net` in the five-star chase against the estimate above.

## Waves, getting away, and being shot down
Written on 31 December 2026, not compiled and not played.
- **Waves.** A pursuit sends as many cars as the stars ask for (`GetResponse`), one after the other. When all of them are beaten or left behind, the next wave waits 30 seconds at one star, 22 at three, 14 at five; 1.6 times as long when the telephone line is cut. A worse crime calls the missing cars at once. Before, a new car came every four to eight seconds without end. `FBCOutlaw::WaveSize`, `WaveLeft`; people who are together share one wave.
- **What the player sees.** The first star says why: "Wanted: you fired a gun". At one star officers only order and arrest; they fire from two stars, or when somebody fires near them. Under the stars stands one of four sentences: the police can see you; they know this car, take another one; they are searching close to you, get further away; they have lost you, stay out of sight. The bar fills up until the police give up.
- **In Grapevine there is no cell and no waiting** (`FBCLawCustody::SendHome`, `OnRespawnedEvent`): arrested, five seconds, fine, street (and a job of which all are taken fails, with "Try again"); shot down, five seconds, doctor. The next line is the big game.
- **Shot down.** Whoever is not helped in time and has officers within 120 metres wakes up in the cell (`IBCLawInterface::CarryToCell`), and a job waits instead of failing. With no police near it is the doctor, as before, and alone the job has failed.
- **A friend in handcuffs** can be freed for 24 seconds instead of 14 when more than one person plays. Hints say how to free a friend from handcuffs and from a cell.
- **To measure:** alone after the bank, three stars: how many cars in five minutes (by calculation at most 48 before and 22 now, if every car is beaten at once), and whether 22 seconds are enough to reach a car.

## In the cell nobody is held by a page, 31 December 2026 (by code; not compiled)
**The likely cause of what the first player met:** the list of the cell counted as a question. It opened by itself, took the feet and the view, stayed after every answer, and came back 20 s after Esc, until the sentence was over.
- Now no page opens by itself in the cell. The list, and on the whole map "Where is your hideout?" (15 s, silence is an answer), are in one page that the player opens: menu, "Ways out of jail" (`FBCUIChoice::bOnlyAsked`). Its last line closes it. At the door of the cell E picks the lock, and pays the fine for whoever has the money. The screen says how long it still takes and what it costs.
- The officer's question in handcuffs (8 s) still opens by itself. Esc means: go along.
- Any question that is put away with Esc stays away. A line says that it waits in the menu.
- The small game has no search page, photograph, prints or hideout question.
- In the small game a sentence is 35 s at most (`LongestSentence`).
- **The guard for everything**, `ABCPlayerController::WatchStuck`: whoever blocks the keys says so in every frame; after about 10 s without that, or with locked feet and no reason, all is let go. The log says `Stuck: ...` and by whom.
- Test: `Scripts/check_next.sh shot`.

## What would look silly in a chase, 31 December 2026 (by code; not compiled, not seen)
Line numbers are those before the change. Worst first.
| | What a player would see | Where | State |
|---|---|---|---|
| 1 | Police cars mow down townspeople: people jump aside only for cars with a player at the wheel | `BCPerceptionSubsystem.cpp:667`, `UpdateCars` | changed |
| 2 | A police car drives into the same house again and again for about eight seconds, because the player is behind it | `BCLawDirector.cpp:1626`, `Pursue`; `:1247` | changed: round by the road after the first bump; close by they get out after the second |
| 3 | The stars are gone, and the police cars drive on to where the player hides | `BCLawDirector.cpp:1310`, `GoHome` | changed |
| 4 | Officers get in and out of cars in one moment, from up to 2.6 m away: they vanish and sit | `BCLawMan.cpp:380`, `Board`; `BCNPCCharacter.cpp:488`, `SetVehicle` | open: needs the clips of the doors |
| 5 | A police car leaves over the edge of the ground, where the town by itself ends | `BCLawDirector.cpp:1344`, `GoHome` | changed |
| 6 | After the chase, or in a search, somebody walks against a wall on the spot | `BCLawMan.cpp:301`, `OffDuty`; `:331`, `Search` | changed |
| 7 | Officers walk off and leave their car in the street, because it stands 50 m away | `BCLawDirector.cpp:1326`, `GoHome` | changed: 90 m |
| 8 | In a long search they get in and out of the car every forty seconds | `BCLawDirector.cpp:1263`, `Run`, `Fmod(Unit.InState, 40.f)` | open |
| 9 | Five cars come out of the same one or two streets and stand in a row, because Grapevine has only one road out | `BCLawDirector.cpp`, `FindSpawnRoad` | open: look at a picture first |
| 10 | Two officers on foot appear from between the houses, though no car came | `BCLawDirector.cpp:746`, `SeeToIt` | left: better than nobody |

**Right by code:** they arrive out of sight, 140 to 225 m away, on the road and in their lane; stop across the street 11 to 15 m away; take cover, fire in bursts and take turns. No shots through houses or through each other (`AttackTarget`, `bClear`, `bFriendInWay`). Sirens go off with the stars, and each unit is taken away once nobody sees it.
