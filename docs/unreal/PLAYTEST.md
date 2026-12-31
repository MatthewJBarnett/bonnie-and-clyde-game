# What people said who played
The most important page of this project. A point is closed only when a person has played it again and says so; "the test passes" does not close it.

## 1. Matthew, 30 December 2026, late evening, alone
Grapevine from `main`, Unreal 5.9 with `-game`, MacBook with M5 Max. Perhaps the import was not finished.

| | In their words | Who | State |
|---|---|---|---|
| 1 | "I didn't see a HUD. I had no idea how much ammo I had, what the controls were." | interface | open |
| 2 | "It felt like I didn't know what was happening." | interface | open |
| 3 | "It felt laggy, but maybe that was because I was loading multiple games at once." | speed | open |
| 4 | "When I tried running my car into someone, they suddenly moved out of the way and then one person clipped through my car." | movement | open |
| 5 | "When I shot someone, nothing happened." | shooting | mended on `next`, not compiled. Probable causes, from the code of `main`: beyond about 17 m passers-by are only figures without collision. Fired without aiming first, the bullet was aimed at the wall behind them and could pass beside them; and whoever became real through the bullet was set up one frame after it, which healed the wound and showed no jerk. Without imported combat pictures there was no blood and no track of the bullet; without a physics asset the dead stayed upright. The mark of a hit was missing with the HUD |
| 6 | "When I died, I think I went to a jail but I couldn't move" | law | open |
| 7 | "and then I had a dialogue tree that was impossible to get past and I couldn't do anything." | law | open |
| 8 | "Lots more than this was broken. The whole game definitely felt janky in practically every place." | all | open |
| 9 | "Some cars rendered partly as single-color low polygon objects" | look | mended on `next`, not compiled. Cause, from the code of `main`: until its model is loaded a car is three boxes, four plain wheels and two lamp cubes in its paint, with a real driver in it, and if the model fails it stays so for good. The disk was busy with several games. Now nothing is shown until all is there, near by the game waits for it, a broken model gives way to another whole car and says so in the log. Look for others: `BC.StandIns 100` in the console, test `BC.Look.StandIns` |
| 10 | "a guy randomly popped into existence in my view at one point" | world | open; lead: no look at the player's view where ordinary people are placed |
| 11 | "When I click things in the settings, the settings box blinks. Fix that" | interface | mended on `next`, not compiled: each click built the whole page anew, and it had no size for one picture. Values now change in place; pages that must be rebuilt get their size first |
| 12 | "The train is annoying. I feel like I constantly heard it" | sound | mended on `next`, not compiled: it whistled every 27 seconds all the way and carried 2,600 m. Now only for a player on the track ahead and when it leaves; from far away soft, at most every two minutes, never beyond 900 m |
| 13 | "There are so many janky things in this that I am getting worried that we should abandon this game" | all | the measure for everything here |
| 14 | "I have no idea how the hotwiring is supposed to work" | driving | mended on `next`, not compiled: the game with the wires does not open any more in ordinary cars. "No key. The engine starts by itself in 3 seconds. This car is stolen." |

**Until these are closed: no new features, no new missions, no new places.**

**The goal is smaller now: Grapevine only, and only four things: walking, shooting, driving and the bank must feel right to a person.** The rest of the map, the story, the side jobs, horses, trees and more voices wait until Matthew has played that and wants to go on.

## 2. Expected, not yet confirmed by a person
Read from the code of `next` on 31 December, not played: places where somebody who doesn't know the game probably gets no answer, a wrong one or a late one. Worst first. Times are what the code says, not measured, and the middle columns describe the game before it was mended. Several people are changing these files, so a line number can be off by a little.

**State** is one of: open; mended, not compiled; compiled; seen by machine; confirmed by a person. Whoever changes something changes this column too.

| | What they do | What they see and hear | What is wrong | Cause | Who | State |
|---|---|---|---|---|---|---|
| E1 | Is put in jail | 1 s: a page, mouse pointer, no walking. 5 s: "Ten black fingers on a card". 20 s: still that page | For the first 6.5 seconds the page has one answer only: pay the fine. It is at least about $50, and a new player has $12. Every press gives "That isn't enough money" | `BCLawView.cpp:92`, `BCLawCustody.cpp:397` | law | mended, not compiled: search, photograph and prints open no page now |
| E2 | Stays in the cell | The page lies over the cell the whole time (about 50 to 100 seconds) | An open question blocks walking and looking. Nothing says that they get out by themselves when "Time left" ends | `BCUISubsystem.cpp:1373`, `BCLawView.cpp:211` | law, interface | mended, not compiled: the list of the cell opens only from the menu, and the screen counts the seconds |
| E3 | Presses Esc to get rid of the question | 1 s: gone. 20 s: the same question is back | Every question that isn't answered opens again after 20 seconds and takes the keys away again | `BCUISubsystem.cpp:1339` | interface | open. In jail it is mended, not compiled; the questions of the bank job still come back |
| E4 | Offers the jailer a bribe with $12 | Nothing, no word and no sound | The answer for "not enough money" is missing, and the 15 seconds until the next try are not mentioned either | `BCLawCustody.cpp:581` | law | open |
| E5 | Is shot down, alone | 1 s: lies there, a ring runs. 5 s and 20 s: the same | 45 seconds with nobody who could help. The way out (hold [E]) is one line of text below the ring | `BCCharacterSettings.h:31`, `SBCHud.cpp:367` | law | open |
| E6 | Dies | 1 s: it gets dark. 4 s: wakes up in front of the Dallas hospital | 1.6 km from Main Street, on foot, without a word about how to get back | `BCPartyComponent.cpp:499` | law | open |
| E7 | Presses keys at once | 1 s: "Knuckles Doyle has a plan". 20 s: "The Ford at the curb is yours" | The two hints about the job come first and hold back the rest. The keys for walking come only after 4 seconds of standing still, and the keys for the gun come last of all | `BCUIFirstSteps.cpp:319`, `BCUIFirstSteps.cpp:183`, `BCUIFirstSteps.cpp:239` | texts | mended, not compiled: the keys stand in a list at the side, one line says what to do now, and the hint for the gun comes first |
| E8 | Draws the gun in the noise of the street | 5 s: maybe the hint with the keys, mostly not | Hints wait for any message, any line of a scene and any other hint. In trouble, when they are needed, they don't come | `BCUIFirstSteps.cpp:100` | texts | mended, not compiled: the hint for the gun no longer waits for anything |
| E9 | Starts the game a second time | Only the hints about the job, none about the keys | Hints are remembered on the computer, not in the game. Whoever missed them the first time never sees them again | `BCUISubsystem.cpp:1577` | interface | mended, not compiled: the list of keys stays until each has been used |
| E10 | Looks for the ammunition | The gun and the number are gone 3 seconds after the start | With the gun put away, the display hides both, and nothing says so | `BCUISubsystem.cpp:1968` | interface | open |
| E11 | Shoots a passer-by once | 1 s: a short jerk. 5 s: they run away as if nothing had hit them | One shot of the revolver takes 40 of 100. Close by, the clip for being hit is skipped and only the small jerk of the body is left | `BCWeaponTypes.cpp:69`, `BCNPCCharacter.cpp:918` | shooting | mended, not compiled: an ordinary person falls at the first bullet in body or leg |
| E12 | Presses G, 2, 3 or 4 at the start | Nothing, no word and no sound | There is only one gun and nothing to throw yet, but the game doesn't say so. The keys seem dead | `BCPlayerController.cpp:910`, `BCPlayerController.cpp:998` | interface | open |
| E13 | Follows somebody who runs away | 5 to 20 s: they reach a door and are gone | Whoever flees disappears at the door as soon as the danger is 12 metres away, also while the player is looking. Belongs to point 10 | `BCBrainComponent.cpp:1139` | world | mended, not compiled: nobody disappears while the player can see them |
| E14 | Runs somebody over in front of others | 5 s: the others walk on | Only the person who is hit hears of it. Bystanders get no fright unless somebody dies or the car crashes | `BCPerceptionSubsystem.cpp:404` | movement | open |
| E15 | Walks down the street with a gun in the hand | 1 s: some run. 5 s: often no word from anybody | A person says something in 4 of 10 cases, and only one voice within 14 metres and 1.6 seconds may speak | `BCPerceptionSubsystem.cpp:591`, `BCPerceptionSubsystem.cpp:1039` | shooting | open |
| E16 | Draws the gun beside the marshal | 1 s: nothing. Some seconds later: "Put that gun away!" | His greeting leaves out everybody with a gun, and the police first have to "recognise" the armed person. He should react at once | `BCMarshalSubsystem.cpp:180`, `BCLawSubsystem.cpp:1073` | law | open |
| E17 | Presses U | 1 s: hands up, no walking, no shooting. 20 s: the same | Nothing on the screen says that they have surrendered or that U ends it. Looks like a frozen game | `BCPlayerController.cpp:1013`, no text for it in `SBCHud.cpp` | texts | mended, not compiled: the screen says which key takes the hands down |
| E18 | Presses 1, or scrolls with a second gun | 1 s: the gun is out, people run | Choosing a gun also draws it. Two fingers on a trackpad scroll by accident, if "with a mouse" was chosen | `BCCombatComponent.cpp:840`, `BCPlayerController.cpp:972` | shooting | open |
| E21 | A job fails, presses Esc | The page stays | Esc does nothing on this page. Only its own buttons help | `BCUISubsystem.cpp:1347` | interface | open |
| E25 | Runs away after a crime | 20 s: "No police are near you now, but more are on the way" | The next group comes after about 30 seconds and it goes on until they are out of sight. How to end it is said once and never again | `BCLawDirector.cpp:628`, `BCUIFirstSteps.cpp:94` | law, interface | mended, not compiled: one line on the screen says how to get away, as long as it lasts |
| E27 | Leaves a question open and thinks | The street goes on, a car or the police can come | The game stops for every page except a question. Somebody who reads can be shot | `BCUISubsystem.cpp:1428` | interface | open |
| E28 | Is moved to jail, hospital or another place | 1 s: a black screen. 5 s: maybe still black | While the ground loads there is no picture, no word and no sound | `BCPlayerController.cpp:631` | speed, interface | open |
| E29 | Is given a job while driving or with the gun out | A message for about 8 seconds, then nothing | The offer is told once and then can be found only with Esc. After that somebody seems to have no job | `BCUISubsystem.cpp:1049` | interface | mended, not compiled: while no task is going on, one line keeps saying where Knuckles is |
| E30 | Does nothing for a minute | 20 s: one hint. 60 s: maybe one more | Ideas come at least 45 seconds apart, and only if no job, no message and no police are there | `BCUIFirstSteps.cpp:341` | texts | mended, not compiled: the same line, and no hint sends anybody to Dallas before the bank is done |

Struck on 31 December, because they lie outside of the smaller goal: E19 (keys for the view and the ears), E20 (buttons that nobody handles), E22 (buying with a gun in the hand), E23 (the wires of a stolen car; `BCMinigames` belongs to contributor 2), E24 (deep water), E26 (walking away from a talk). They come back when the goal grows.
