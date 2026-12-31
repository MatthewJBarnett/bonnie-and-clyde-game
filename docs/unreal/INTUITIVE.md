# Is it intuitive? Every mechanic in Grapevine
The owner, 31 December 2026: "I'm so worried about game mechanics that aren't intuitive. EVERYTHING should be intuitive and just work naturally and seamlessly."

Judged as somebody who has played GTA, starts this for the first time and reads nothing. **By reading the code of `next` on 31 December 2026, not by playing**; nothing here was seen on a screen. Several people were changing these files meanwhile: a line number can be off by a few. File names without folder stand in `unreal/BonnieClyde/Source/BC*/Private`.

**130 mechanics: 58 KEEP, 27 SIMPLER, 45 OFF. 24 seams: 10 KEEP, 9 SIMPLER, 5 OFF.**

**State**: "changed" is written and linted, not compiled, not seen; "open" was not looked at again since the first reading, others may have changed it. The texts and lines in the rows describe the game before.

**KEEP**: a GTA player does the right thing. **SIMPLER**: the thing is right, the way is not; how, in one line. **OFF**: out of Grapevine, code stays for the big game. In doubt OFF. Presumed wrong: hidden meters, two keys at once, holding longer than half a second, timing games, failing without a visible reason, whatever has to be explained.

**Owners**, from `DESLOP.md`: screen = ad8c, jobs = a021, talking = a7b5, words = a2f8, bodies = aa18, houses = ab57, waiting and police = a286, sense = a04f, cars = contributor 2's cloud agent, playing = contributor 2's local agent. E, prompts and pages belong to "screen", robbing to "police" (`GTA.md` 23, 30).

## The ten worst, worst first
| | What a new player meets | Why, in the code | Make it so | Owner | State |
|---|---|---|---|---|---|
| 1 | **Whatever does not work, says nothing.** A burning car, a hold let go too early, full arms, an empty drawer, "kick once more", a key without a weapon: a short error sound, or not even that | In the small game every message that is not on a list of about ten is thrown away: `BCUISubsystem.cpp:1592`, list at `:1553`. The reasons are written (`BCVehicleSeats.cpp:330`, `BCInteractorComponent.cpp:292`), nobody sees them. Messages of tone Plain do not even make the sound (`BCPlayerController.cpp:1062`) | The refusal of what one has just pressed E at stands for two seconds, grey, two to four words, where the button was. All other messages stay away. Better still: no button where it cannot work | screen, words | open |
| 2 | **E has a second meaning that nobody can see.** At a closed store holding E kicks the door in, at a car it opens the trunk, at a clerk it opens a list. The screen shows only the first | One prompt is painted, and its second line only when it is refused: `SBCHud.cpp:629`. "Hold for more" and "Hold: ..." are written (`BCUISubsystem.cpp:2492`, `:2528`) and never painted | One thing, one action. What is second goes away or gets its own place. Kicking a closed door in: the button itself, "Hold E Kick in" | screen | changed |
| 3 | **"Get to the car" with the money: the car says "Hold E Load sack"**, not "Get in". This is the way out of the bank with the bell ringing | Load has order -10, Get in -5 (`BCInteractionSubsystem.cpp:1112`, `:1095`), and only the first is painted. A tap does get in, but nothing says so | "E Get in", always. The sack comes along. Load and Take sack OFF | screen, cars | changed |
| 4 | **Robbing somebody in the street: hands up, then a page with four answers**, the first of them "Keep quiet!", which ends the robbery | `BCNPCCharacter.cpp:1541` gives rob, hostage, quiet, send away; the first in order is a crime done by a tap, so tapping and holding both open the list (`BCInteractorComponent.cpp:198`). `GTA.md` 30 says that holding E takes the wallet; by the code it does not | They throw the wallet down, one walks over it. No button. Hostage, quiet, send away OFF | police | open |
| 5 | **Four pages before one can walk**: which device, new or saved with "who can join you?", ten characters with stars and a skill whose key is off, and the first time some minutes of preparing | `BCPagesFront.cpp` (`SBCTitlePage`, `SBCHostPage`, `SBCCastPage`), `BCUISubsystem.cpp:1197`, `:1220` | "New game" starts at once, alone. Device: noticed from what is used. Friends: Esc. The page of the ten characters stays, without stars (the owner) | screen | open: characters stay, one page |
| 6 | **The bank asks three times.** How do you go in (three ways), then the bell and "Open the safe / Leave now". Two of the ways bring a question with 14 seconds, a wait until 23:00, sneaking that fails when seen, and a game with a dial | `_steps.js:60`, stages `how`, `bell`, `box`, `con`, `dark` | Walk in, aim, money, car, police. Whoever wants the safe goes to it while the bell rings, whoever does not leaves. No page | jobs | open |
| 7 | **C in a car: the driver slides over to the other seat**, at any speed, and nobody drives. On foot C is crouch, so it will be pressed | `BCVehicleUserComponent.cpp:168`, no limit of speed between two inside seats: `BCVehicleSeats.cpp:845` | OFF for whoever sits at the wheel | cars | open |
| 8 | **Food and bandages do nothing when bought.** To eat: Esc, More, What you carry, the thing, Eat. Health comes back by itself only to half | `BCCounters.cpp:592`; only what is hot or served at the counter heals at once (`:587`). `BCPagesGame.cpp` (`SBCPausePage`, `SBCPocketsPage`). `BCCombatComponent.cpp:1921` | What is bought is eaten and heals, at once. Then nobody needs pockets | screen, sense | changed |
| 9 | **Running stops after nine seconds**, and starts again only after some seconds of rest. No bar, no word. Then jumping and climbing fail too | `BCCharacterMovement.cpp:477`, `:491`, `:387`, `:804`; nine seconds from `BCPlayStyle.h:29`. The screen shows nothing about it | OFF: run as long as the key is down | bodies | changed |
| 10 | **E at anybody in the bank during the robbery opens a page of crimes** ("On the floor!", "Take money", "Talk"). In the store of Mr. Hobbs only a third is in the till; the rest needs "Lift the hen off the box!" from such a page | `BCRobberySubsystem.cpp:386`, `:391`, `:381`; the hen: `:1757`, `:1767` | The gun says everything: they fill the bag until it is empty. All spoken orders and surprises OFF | police | open |

One rule would mend 2, 3, 4 and 10 together: **`FindOption` never opens a list; one thing offers one action, the first.** (`BCInteractorComponent.cpp:186`)

## Every mechanic, by how many meet it in the first ten minutes
### Walking, looking
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 1 | Walk, look | W A S D, mouse | the same, `BCPlayerController.cpp:780`, `:796` | 1 | hint after 4 s of standing | KEEP | |  |
| 2 | Run | holds Shift | runs 9 s, then not until a quarter is back, `BCCharacterMovement.cpp:477` | 1 | same hint; the limit: never | SIMPLER: no limit | bodies | changed |
| 3 | Jump, climb over | Space | climbs if there is something, else jumps, `BCCharacter.cpp:861`; refused in silence when tired | 1 | tries it | SIMPLER: never refused | bodies | changed |
| 4 | Landing hard, hurt by a fall | expects it | slower for 0.25 to 1.1 s, `BCCharacterMovement.cpp:1165`; hurt above about 9.4 m/s, `BCCharacter.cpp:942` | 0 | sees it | KEEP | |  |
| 5 | Crouch | C | on and off, `BCPlayerController.cpp:865` | 1 | tries it | KEEP | |  |
| 6 | Arrow keys look round | nothing | for hands without a mouse, `:836` | 1 | nobody has to | KEEP | |  |
| 7 | Sit down on any chair | does not try | "E Sit down" at every chair, 4 to 16 in a store, `BCInteractionSubsystem.cpp:1010`; then only E gets up, W does not (`BCInteractorComponent.cpp:221`) | E | button | OFF: buttons in every room that lead nowhere | screen | changed |
| 8 | Wash up, warm your hands | does not try | a gesture and a sentence that is thrown away, `BCInteractionSubsystem.cpp:1281` | E | button | OFF | screen | changed |
| 9 | Swim, dive, breath | not in this town | exists, `BCCharacterMovement.cpp:1116` | C | never | KEEP, no water on Main Street found | |  |
| 10 | Ladder | walks at it | same key as climbing, `BCCharacter.cpp:867` | Space | tries it | KEEP | |  |

### E: doors, things, people
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 11 | Open a door | walks against it | "E Open" from 3 m, `BCInteractionSubsystem.cpp:978` | E | button | SIMPLER: unlocked doors open when one walks into them | houses | open |
| 12 | Close a door | never | "E Close" at every open door, `:966`; stands in the way of what is behind it | E | button | OFF | screen | changed |
| 13 | Closed store | tries it, looks for another way | grey "Closed until 9 in the morning"; that holding E kicks it in is not shown, `:983`, `SBCHud.cpp:630` | hold 0.8 to 1.4 s, once or twice | never | SIMPLER: "Hold E Kick in", one kick, 0.5 s | screen | changed |
| 14 | Store of Mr. Hobbs at night | the same | a page: Closed, Knock, Kick in, because he lives there, `BCLifeStateComponent.cpp:541`, `BCInteractorComponent.cpp:198` | E, choose | "or something else (2 more)" | SIMPLER: as 13; Knock OFF | talking | changed |
| 15 | Pick a lock, pry a door | kicks it | needs a tool; picking is a game with pins, prying 3 s, `BCEconomySubsystem.cpp:2017`, `:2024` | game, or 3 s | button only with the tool | OFF; crowbar out of the stores | sense | changed |
| 16 | Walk into any house, day and night | expects locked | homes are never closed, `BCBuildingSubsystem.cpp:653` | E | tries it | KEEP | |  |
| 17 | Search shelves and drawers | does not try, or expects money | "Hold E Search", 1.6 s, a crime; what was found is not told, food and tools vanish into the pockets, `BCEconomySubsystem.cpp:1980`, `:2265` | hold 1.6 s | button | OFF, except money that lies there and is taken by walking over it | screen | changed |
| 18 | Hold E at all | taps | tapping where one has to hold gives a sound without words, `BCInteractorComponent.cpp:292` | hold | "Hold E" | SIMPLER: a tap starts it and the bar fills by itself; exists as a setting (`input.interact_tap`), make it the rule | screen | open |
| 19 | List of E ("... or something else (3 more)") | presses E | a page, the street goes on behind it, `BCInteractorComponent.cpp:296` | E, number | text on the button | OFF | screen | changed |
| 20 | Talk to anybody | walks up, E | one sentence, `BCBrainComponent.cpp:1074`, `BCMindTalk.cpp:296` | E | button | KEEP | |  |
| 21 | Talk to a clerk | E | E is Buy; Talk only through the hidden list, `BCEconomySubsystem.cpp:2112` | hold E, choose | never | SIMPLER: the clerk says hello when one comes in; no Talk at a counter | talking | open |
| 22 | "Put your gun away first" at a counter | does not see why | Buy is refused with the gun in the hand, `:2114` | B, then E | grey text | KEEP: aimed, it is a robbery | |  |
| 23 | Step closer | walks on | the name in grey from 3 m, `BCUISubsystem.cpp:2446` | 0 | | KEEP | |  |
| 24 | Pick up money and things | walks over them | "E Take", `BCCarryActors.cpp:550` | E | button | SIMPLER: by walking over them, as ammunition already is (`BCWeaponPickup.cpp:205`) | screen | open |
| 25 | Pick up a gun | walks over it, or E | ammunition by walking, a new gun with E, `BCWeaponPickup.cpp:151` | E | button | KEEP | |  |
| 26 | Search a dead body | walks over it | hold 1.2 s, the gun only this way; the button says "or something else", `BCNPCCharacter.cpp:1523`, `BCInteractionSubsystem.cpp:1052` | hold 1.2 s | button | SIMPLER: money and gun lie beside the body, walk over them | police | open |
| 27 | Carry a body | never | hold 1 s, slow, puts the gun away, hold E to drop, look up to throw, `:1070`, `BCInteractorComponent.cpp:155` | hold 1 s | hidden list | OFF | screen | changed |
| 28 | Give something to a friend | Esc or E | "E Give" at every friend, opens a page, `BCEconomySubsystem.cpp:2124` | E, page | button | OFF | screen | changed |
| 29 | Cut the telephone wire, listen at it | never | hold 1.8 or 3 s; second offer Listen is not shown, `BCLawProps.cpp:186` | hold 3 s | button, red | OFF: the car and hiding are enough | police | open |

### Guns
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 30 | Aim | right button | draws and aims, `BCCombatComponent.cpp:1139` | 1 | hint | KEEP | |  |
| 31 | Shoot | left button | with the gun away the first click only draws, `:1130` | 1 | sees it | KEEP: no shot by accident | |  |
| 32 | Reload | R, or waits | by itself when empty, or R | 1 | number on the screen | KEEP | |  |
| 33 | Weapons 1 to 4 | 1, 2 | in the order in which they were found, `BCPlayerController.cpp:1130`; an empty number says nothing | 1 | tries it | KEEP | |  |
| 34 | Weapon wheel | holds Tab | time at a quarter, alone only, `BCUISubsystem.cpp:621` | hold, point | tries it | KEEP | |  |
| 35 | Mouse wheel | next gun | only with a gun in the hand, `BCPlayerController.cpp:1103` | 1 | tries it | KEEP | |  |
| 36 | Put the gun away | same number, fists on the wheel | same number, or B, `:1078` | 1 | marshal: "Put that gun away!" | KEEP | |  |
| 37 | Hold B: mask | never | half a second longer on the key that puts the gun away, `:540`; what it does to the police is told nowhere | hold 0.5 s | never | OFF; bandanna out of the stores | police | open |
| 38 | Hit | left button without a gun, V | the same, `:996` | 1 | tries it | KEEP | |  |
| 39 | Hard blow, block, grab | mashes | V held 0.32 s; right button without a gun; aim and V together, `:531`, `:656`, `:1011` | two keys | never | OFF: hold and grab. Block may stay | jobs | open |
| 40 | G: throw | G | goes through dynamite, bottle, gas; without any: nothing at all, `:1026` | G, then click | never | OFF until one has something to throw, then a place on the wheel | screen | open |
| 41 | Help for the aim | does not notice | gamepad and trackpad only, `:821`, `:851` | 0 | | KEEP | |  |
| 42 | No shot at friends and givers of jobs | tries it | nothing for the first second, `DESLOP.md`, "Shooting" | 0 | mark with a bar | KEEP | |  |
| 43 | Ears ring after shots | knows it from films | ringing and muffled sound, six seconds at most in the small game; nobody refuses Buy or Talk because of it, `BCHearingComponent.cpp` (`Strain`, `CanHear`) | waits | hears it | KEEP, decided by the owner: "gunfire should be able to deafen you" | | changed |
| 44 | Shot in the leg or arm | expects only health | 14 s at two thirds of the pace, or a worse aim, `BCCombatComponent.cpp:1707`, `:560` | waits | sees a limp | OFF for the player | jobs | open |
| 45 | Under fire the aim shakes | does not notice | `BCCombatShooting.cpp:1497` | 0 | never | OFF for the player | jobs | open |
| 46 | Health comes back | waits | after 5 s, up to half, `BCCombatComponent.cpp:1921` | 0 | bar | SIMPLER: to the full, slower above half | jobs | open |
| 47 | Use a bandage | picks it up, it works | five steps through Esc, `BCPagesGame.cpp` (`SBCPocketsPage`) | 5 | never | SIMPLER: see worst, 8 | screen | changed: healed when bought |

### Cars
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 48 | Get in, also with a driver in it | F or E | both keys; the driver is pulled out, `BCVehicleSeats.cpp:359`; starts by itself within a second (`BCVehicleTypes.h:358`) | 1 | button | KEEP | |  |
| 49 | A car that refuses | presses again | too fast, on fire, still loading: only a sound, `BCVehicleUserComponent.cpp:264` | | never | SIMPLER: see worst, 1; no button while it cannot work | cars | open |
| 50 | A car on its side | presses E | it is put back on its wheels, `BCVehicleSeats.cpp:378`; heavy ones refuse without a word | 1 | button | KEEP | |  |
| 51 | Drive, brake, handbrake | W A S D, Space | the same, `BCVehicleUserComponent.cpp:201` | 1 | hint | KEEP | |  |
| 52 | Get out | F or E | both, `:163` | 1 | hint | KEEP | |  |
| 53 | Look back | C or a key | Q is among the extra keys and does nothing, `BCInputSubsystem.cpp:169`; `GTA.md` 22 says that it does | none | never | SIMPLER: Q always on in a car | screen | open |
| 54 | C: change seats | crouch or camera | the driver leaves the wheel at speed, see worst, 7 | 1 | never | OFF at the wheel; for a passenger KEEP while the wheel is free | cars |  |
| 55 | Horn | E or H, left button | left button while the gun is away, `BCVehicleUserComponent.cpp:193` | 1 | finds it | KEEP | |  |
| 56 | Lamps | expects them on | by themselves in the dark; L | 0 | | KEEP | |  |
| 57 | Shoot from the car | aims, shoots | right button first, then left | 2 | hint for passengers | KEEP | |  |
| 58 | Bandage somebody in the car | never | Space on another seat than the first, `:123` | hold | button | OFF | cars | open |
| 59 | Running board: "Hop on", fall off | never | a place outside, when the inside is full; one can fall off, `BCInteractionSubsystem.cpp:1095` | E | button | OFF: the button takes a place inside or is not there | cars | changed |
| 60 | "Another car" | never | sets a flag on the map; what it means is said in a message that is thrown away, `BCInteractorComponent.cpp:451` | E | button | OFF | screen | changed |
| 61 | Trunk | never, or E behind the car | hidden behind Get in, 1.8 s, `BCEconomySubsystem.cpp:2064` | hold 1.8 s | never | OFF | screen | changed |
| 62 | Other license plates | never | with spare plates 4 s, `:2080` | hold 4 s | never | OFF | police | open |
| 63 | Flat tire, mending it | drives on or takes another car | needs a kit from a store and 5 s, `:2091` | hold 5 s | never | SIMPLER: a flat car limps, another car is the answer; kit OFF | cars | open |
| 64 | Damage, fire, bang | gets out when it burns | smoke, small flames, warning, then big ones (`DESLOP.md`) | 0 | sees it | KEEP | |  |
| 65 | Fuel, boiling engine | | off, `BCVehicleDamage.cpp:1505` | 0 | | KEEP off | |  |
| 66 | Engine out after a minute, dirt, wet road | does not notice | `BCVehicleDamage.cpp:1495` and after | 0 | | KEEP | |  |
| 67 | Mark of the car used last | looks at the map | `BCVehicleUserComponent.cpp:436` | 0 | map | KEEP | |  |
| 68 | Radio | a key | the key is off | none | never | KEEP off | |  |

### Stores, money, robbing
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 69 | Buy | counter, E | a page with up to 24 lines, `BCPagesGame.cpp` (`SBCShopPage`) | E, choose | button | SIMPLER: six things at most, the most wanted first | screen | open |
| 70 | Seven kinds of beans, 15 medicines | does not know which | each heals another amount that is not shown as a number | | reads | SIMPLER: one food, one bandage, ammunition, clothes | sense | open: still many lines, but useless tools are gone |
| 71 | Shoe store | E | counter and clerk offer Buy; none of its goods passes the filter (`BCCounters.cpp:43`), what is left is one's own clothes and "Services" | E | button | OFF: no Buy there | sense | changed |
| 72 | Services: drink for somebody, new soles, shoe shine, letter, telephone, fit a part | never | lines on the page of a store, `:400` | choose | reads | OFF | sense | changed |
| 73 | Credit, prices by how much they like one, sold out until tomorrow | does not understand it | `:376`, `:315`, `:349` | | never | OFF: one price, always there | sense | changed |
| 74 | Sell things | expects it in a car or a pawn shop | tab "Sell" at some counters, `:247` | choose | finds it | OFF in Grapevine | sense | changed |
| 75 | New clothes | buys, wears | worn at once, `:598`; ends the search | choose | tries it | KEEP | |  |
| 76 | What you carry | never | page under Esc, More | 3 | never | OFF with worst, 8 | screen | open: nothing new to eat goes in, the page is still there |
| 77 | Rob a store | aims at the clerk | they fill the bag, 3.6 s a drawer, half of it when frightened, `BCRobberySubsystem.cpp:1605`, `:1570`; the money is in the pocket at once, `:2290` | aim | hint after the bank | KEEP | |  |
| 78 | Empty the till oneself | goes to it | hold 1.7 s, `:427` | hold 1.7 s | button | SIMPLER: a tap | police | open |
| 79 | Surprises in stores: hen, telephone, dog, second box, gun under the counter, visitor | does not see what is wanted | from the second robbery on, at Hobbs always; what to do is told in messages that are thrown away, `:1723`, `:1706` | list | never | OFF | police | open |
| 80 | The same store again | aims again | nothing there for some days; the reason is thrown away, `:1031`, `:2515` | | never | SIMPLER: the drawer stands open and empty, the clerk says "You took it all" | police | open |
| 81 | "Close up" at the door in a hold-up | never | hold 1.4 s, wins against Open, `:418`: whoever wants out is offered to shut the door | hold 1.4 s | button | OFF | police | open |
| 82 | Bluff a bank clerk | never | `:365`, only in fine clothes | hold 2 s | hidden | OFF | police | open |
| 83 | Safe outside of the job | shoots at it, E | a game with a dial, `BCFeelGame.h:23`; dynamite 1.6 s | game | button | SIMPLER: E opens it, the bar fills by itself; no dial, no dynamite | police | open |
| 84 | Break boxes, burn the books | never | 5 or 15 s; 2 s, `BCRobberySubsystem.cpp:485`, `:492` | hold 15 s | button | OFF | police | open |
| 85 | Sack: take, load, share it out | carries it along | on the back; 2.5 s to open; not while the police look, `BCEconomySubsystem.cpp:2039`; shared by itself at the end of the job, `BCMissionRunServer.cpp:1367` | hold 2.5 s | button | SIMPLER: money counts at once, the sack is only seen on the back | police | changed in part: stays with one, "Share it out" is the first thing at a sack on the ground |
| 86 | Tasks in a hold-up for two and more: stop the farmer, answer the telephone | does not see it | `BCRobberyTasks.cpp:50` | E, away from the crew | never | OFF | police | open |
| 87 | Rob somebody in the street | aims, waits for money | see worst, 4. By the numbers about seven in ten raise their hands, the others run or crouch, `BCBrainComponent.cpp:1436` | aim, E, choose | never | SIMPLER: see worst, 4; close by nobody runs | police | open |
| 88 | Hostage | never, or grabs | from the same page; a second way with aim and V | page | never | OFF | police | open |

### Police, hurt, dead
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 89 | Stars | knows them | one: arrest, two: they shoot | 0 | sees them, "Wanted: ..." | KEEP | |  |
| 90 | Witness runs to a telephone | does not notice | no stars until they have rung, `BCUIFirstSteps.cpp:75`; a mark on the map | 0 | hint | KEEP | |  |
| 91 | Marshal and a gun in the hand | walks past | a sentence at once, `BCMarshalSubsystem.cpp:168` | | hears it | KEEP | |  |
| 92 | Get away | drives off, hides | out of the area; coat, car or paint, `BCLawSubsystem.cpp:1255` | 0 | map | KEEP | |  |
| 93 | Bribe an officer | never | "E Bribe: $40" between one and three stars, works about 8 in 10 times, `BCLawCustody.cpp:263`; if not, another crime | hold 0.7 s | button | OFF: chance, and it lies on E in the middle of an arrest | police | open |
| 94 | Give up | stands still | standing near an officer is enough, 2.4 s, `:70`; hands up only through Esc, More | 0 or 3 | sees it | KEEP; line in the menu OFF | police |  |
| 95 | Pay the desk to lose a file | never | only at a police station, none here | | never | OFF | police | open |
| 96 | What each town knows, posters, memory of the police | never | runs behind everything; nobody sees it, `BCWord.cpp`, `BCLawCustody.cpp:295` | 0 | never | OFF where it changes prices, stars or what clerks do | police | open |
| 97 | Shot down with a partner near by | waits for the doctor | 20 s on the ground; crawl, press the wound (Space), call (V), throw (G), give up (hold E 1.5 s), `BCCharacter.cpp:494`, `BCPlayerController.cpp:582`; none of it is told, the message is thrown away | five keys | never | SIMPLER: the partner helps or it is over in five seconds; the five keys OFF when alone | police | open |
| 98 | Help a friend up | runs there, E | hold 4.4 s, order before all else, `BCInteractionSubsystem.cpp:1035` | hold 4.4 s | button, hint | SIMPLER: a tap starts it, 2 s | police | open |
| 99 | Drag a friend by the collar | never | second offer at the same body, hidden, `BCDragPrompts.cpp:20` | E | never | OFF | police | open |

### Jobs, pages, keys
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 100 | Begin a job | walks into the mark | E at the person, it begins, `BCMissionsView.cpp:335`; walking off says no | E | star, line, button | KEEP | |  |
| 101 | Next line in a talk | Space, click | the same, `BCMissionPlayerComponent.cpp:61`, `:91` | 1 | tries it | KEEP | |  |
| 102 | Aim at the guard | aims | 0.7 s within 10 m, `BCMissionRunStages.cpp:2185` | aim | mark | KEEP | |  |
| 103 | Kill the guard, the clerk or Mrs. Loomis | shoots first | the job fails, page "Try again" | E | red words | KEEP | |  |
| 104 | Kick the safe, talk to Mr. Frye | taps | hold 3 s; hold 2 s | hold 3 s | "Hold E" | SIMPLER: a tap | jobs | open |
| 105 | As bank examiners | does not know what it is | talk, question with 14 s, more talk | page | reads | OFF | jobs | open |
| 106 | Tonight, by the back | expects to break in now | "Wait until eleven?", black, sneak, failed when seen, dial, 2 s of waiting | page, game | reads | OFF | jobs | open |
| 107 | Open the safe or leave; church money | runs | a page while the bell rings | page | reads | OFF | jobs | open |
| 108 | Lose the police, share | knows it | `BCMissionRunStages.cpp:849` | 0 | goal | KEEP | |  |
| 109 | Skip this part | hopes for it | after three failures | E | page | KEEP | |  |
| 110 | The three jobs in Dallas | drives there | sneak, follow, photograph, pick a lock, write a poem, throw dice (`sm_showbiz_hour`, `sm_showbiz_box`, `sm_bounty_dead_only`) | games | list of jobs | OFF until each has been gone through like the bank; `Offers` in `DefaultGame.ini` | jobs | changed: off. `sm_bounty_dead_only` is shortened (`town` in `_steps.js`: Opal, camp, the man, his car, the soap pistols, the deputies, Opal) and comes back with one line in `[TownGame]` once it has been played; its people speak of eleven o'clock, so it still asks for its hour. `sm_showbiz_hour` cannot: a poem, dice, three questions, the roof, a story about things the player never did. `sm_showbiz_box` cannot yet: a goal between the theater seats, a hard lock, three questions, three things to find, one of them among seats |
| 111 | Five meetings on the road | stops or not | begin by themselves after the bank; hold 3 to 5 s, questions, a game with a brush at the sign painter | E | sees them | OFF: the sign painter and what follows. Others SIMPLER: one E | jobs | open |
| 112 | Things to collect | never | two of 110 lie here, `BCMissionsView.cpp:1085` | 0 | never | OFF | jobs | open |
| 113 | Map, flag | M | the same | 1 | tries it | KEEP | |  |
| 114 | Esc | Esc | seven lines, the rest under More | 1 | knows it | KEEP | |  |
| 115 | More | looks once | friends, pockets, newspaper, hands up, photo, keys, note | 2 | finds it | SIMPLER: friends, stop the job, note. The rest away | screen | open |
| 116 | J: journal, I: note, H: goal again | by accident | J and I open a page in the middle of anything, `BCUISubsystem.cpp:459`, `:467` | 1 | by accident | SIMPLER: J off, jobs are on the map. I stays while we test | screen | open |
| 117 | Newspaper | never | bought in the drugstore, read under More | 4 | hint | OFF | screen | open |
| 118 | Extra keys | never finds them | cover, hands up, skill, other camera, partner, photo: a page switches them on | page | never | KEEP off; the page away too | screen |  |
| 119 | Special skill of a character | tries the key of the poster | off, and the poster tells so, `BCPagesFront.cpp` (`SBCCastPage`) | none | poster | OFF, also on the poster; choosing among the ten stays | screen | open |
| 120 | Partner: follows, gets in, shoots | expects it | by themselves, `BCPartnerController.cpp`; not followed line by line | 0 | sees it | KEEP | |  |
| 121 | Friends: code, voice, giving | Esc | page of the friends | 2 | looks for it | KEEP, not judged | |  |
| 122 | Hints | reads one | ten words, once | 0 | | KEEP | |  |

### Runs by itself
| | Mechanic | A GTA player first | What happens (code) | Keys, seconds | How one learns of it | Verdict | Owner | State |
|---|---|---|---|---|---|---|---|---|
| 123 | Hunger, tiredness, sickness | | there is none | 0 | | KEEP: none | |  |
| 124 | Day, night, opening hours | knows it | stores close at 18 to 22, the bank opens 9 to 15; one day is 35 minutes (`PLAYTEST.md` 25), and a new game begins at 9:15, so the first stores shut about 13 minutes after the start | 0 | grey words at the door | SIMPLER: stores in Grapevine are always open | houses | open |
| 125 | Sleep | a bed | no bed in Grapevine can be used: only the hideout in Dallas and houses that let rooms, `BCEconomySubsystem.cpp:1943`, `:1958` | hold 1 s | hint sends one to Dallas | OFF, with its hint | sense | open |
| 126 | Weather | looks | rain makes the road slippery; storms, dust, a whirlwind are possible, `BCClimate.cpp:187` | 0 | sees it | KEEP rain; OFF whirlwind and dust storm until seen by a person | sense |  |
| 127 | Train at the depot, levers in the cab | rides on it | "Speed up", "Brake", second offer Whistle hidden, `BCInteractionSubsystem.cpp:906` | E | button | OFF: the cab. The train may pass | cars | open |
| 128 | Animals to ride, wagon | gets on | not found in the town game outside of the long bank job | | | KEEP: none | |  |
| 129 | Grudges, fame, legend, letters, film | | off by `LeftOut` | 0 | | KEEP off | |  |
| 130 | Cards, dice, fishing | | no such place in Grapevine by the data | 0 | | KEEP: none | |  |

## Seams: where one waits, loses the keys, sees black, jumps, or has to close something
| | Seam | What happens (code) | Seconds, keys | Verdict | Owner | State |
|---|---|---|---|---|---|---|
| S1 | First start of all | a picture and a long sentence while the town is prepared, Space ends it, `BCUISubsystem.cpp:1220` | minutes, once | SIMPLER: a bar, no sentence | screen | open |
| S2 | How do you play? | page, once, `BCPagesFront.cpp` (`SBCTitlePage`) | 1 click | OFF: notice it | screen | open |
| S3 | New or saved game, who can join | page, `SBCHostPage` | 1 to 2 clicks | SIMPLER: New game starts alone | screen | open |
| S4 | Curtain, then choose your character | black, then ten posters, `BCUISubsystem.cpp:1197` | 1 click | KEEP, decided by the owner: one page, "Anyone, any time" | |  |
| S5 | Name of the town over the street | 4 s, one can walk meanwhile, `BCMissionPlayerComponent.cpp:244` | 0 | KEEP | |  |
| S6 | First goal | nothing for up to 8 s after the title, `BCUIFirstSteps.cpp:285` | 8 | SIMPLER: goal and line at once | jobs | open |
| S7 | Knuckles talks | one stands and listens, can walk 12 m | 24 at most, Space | KEEP | |  |
| S8 | Questions of the bank | page takes the keys, alone the game stands still | 2 to 4 pages | OFF, see worst, 6 | jobs | open |
| S9 | "Wait until eleven?" | page, black, the clock jumps, `BCMissionRunServer.cpp:247`, `BCEnvironmentRig.cpp:600` | page and black | OFF with 106 | jobs | open |
| S10 | List of E | page over the street, which goes on | until answered | OFF, see 19 | screen | changed |
| S11 | Store | page, Esc closes it | 1 | KEEP | |  |
| S12 | Getting into a car | about 1.2 s and up to 0.8 s for a car without a key, `BCVehicleTypes.h:374`, `:358` | 2 | KEEP | |  |
| S13 | Drawing a gun, changing it | 0.35 s | 0.35 | KEEP | |  |
| S14 | Hold bars | the key stays down until the bar is full; out of reach it ends | 0.5 to 15 | SIMPLER: none over 0.5 s, except helping a friend | screen | open |
| S15 | Dead | grey to black in 3 s, 5 s in all, then before the drugstore, `BCPlayerController.cpp:730`, `BCCharacter.cpp:529` | 5 | KEEP | |  |
| S16 | Shot down with a partner near | 20 s on the ground, then S15 | 25 | SIMPLER: see 97 | police | open |
| S17 | Arrested | 5 s without keys, then one stands before the jail **without any black between**: the fade is only for the dead and for ground that still loads, `BCPlayerController.cpp:724`, `BCLawCustody.cpp:825` | 5 and a jump | SIMPLER: black for half a second around the jump | police | open |
| S18 | Ground still loading after a jump | black, a line after half a second | unknown | KEEP | |  |
| S19 | Job failed | page; Esc twice stops the job | E | KEEP | |  |
| S20 | Job done | name and money, 3 s, the street goes on, `BCMissionsView.cpp:219` | 0 | KEEP | |  |
| S21 | A question put away with Esc | does not come back; "A question is waiting: [Esc]" | 2 | SIMPLER: no questions, no line | jobs | open |
| S22 | Weapon wheel | feet stop, time at a quarter | while held | SIMPLER: walking goes on | screen | open |
| S23 | Sitting on a chair | only E gets up, every other key is dead, `BCInteractorComponent.cpp:221` | E | OFF with 7; until then any step gets up | bodies | changed |
| S24 | I or J by accident | a page in the middle of a chase | Esc | SIMPLER: see 116 | screen | open |

## What the code cannot tell
- Whether the first offer painted is the one a player means: that depends on where they look. The order and the painting are read, the picture is not.
- How long the first preparing and the loading after death last, and whether the jump after an arrest is noticed.
- How often a storm or a whirlwind comes over Grapevine, and whether a train stops here in the small game.
- Whether aiming and driving feel right: here only the keys were judged, never the feel.
- With friends: only what differs in the code is noted.
- Whether one can walk while a hold bar fills, or whether the gesture keeps the feet in place.
- Whether W gets one up from a chair: no code for it was found, which is not proof.
