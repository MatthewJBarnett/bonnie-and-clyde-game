# The first complete job: Grapevine
Written, not compiled, never played. The bank job `bk_grapevine` from the offer to the getaway, alone or with up to six, on a piece of the real map. The data, the plan of the place and the bridges are checked by scripts; whether it plays well is for the first try to say.

## Start
| Where | How |
|---|---|
| Editor | console: `BC.Slice`. With numbers: `BC.Slice 2 100 2` is two players, 100 ms, 2% loss |
| Separate programs | `SLICE=1 Scripts/play.sh 2 100 2` |
| Only build the place | Python console: `import build_all; build_all.run(['slice'])` |

The first `BC.Slice` builds `/Game/Generated/Slice/L_Grapevine` (`Content/Python/bc/slice.py`), once, some minutes. Lines beginning with `slice:` in the log say what is missing; a gap is never an error. Check the plan anywhere with `python3 Content/Python/bc/slice.py`.

**What it is:** a cut of the real map at its real coordinates: Grapevine, Dove Road, the road to West Dallas, the gym and the police station in Dallas, the Barrow station to hide in. 161 tiles of ground from the real height map, finer around Main Street, with real surfaces, plants and the land beyond once they are imported (`bc/stage.py`), 190 lots with the real buildings (boxes where art is missing), three bridges, six starts. People, traffic, law and residents are on. The ground ends a few hundred metres beside the roads. In a test only this mission is offered, no encounters, no story, no raids. A game that somebody plays there is the small game of `packaging.md`: two jobs and some encounters more, it is saved, and begins as in `first-hour.md`. `BC.Slice.Mission <id>`, set before starting, offers another one near these roads.

## What should be seen
| # | Do | Expect |
|---|---|---|
| 1 | Start | a new game: on the pavement of Main Street in Grapevine, 30 to 50 m from the bank and across from it (`FindTownStart`), a quarter past nine, with $12, a revolver and two cars at the curb; two short lines name the bank, Knuckles and the car, and the flag on the map leads to the gym (`SayWhereWorkIs`; Knuckles Doyle waits at the gym, 900 m away by the road map). The automatic tests: in front of the gym on Main Street, parked cars near, a marker on the gym |
| 2 | E at Knuckles Doyle, accept | briefing; everybody within 60 m comes along, the others get an invitation |
| 3 | Drive to Grapevine (about 1 km) | marker on the street before the bank; the bank is open although it is early |
| 4 | Open an account at the counter | prompt through the bars of the cage; Frye at his window, Askew on a chair, Mrs. Loomis in the hall |
| 5 | Look at the safe with the camera key; talk to Askew | counts only from inside the bank; Askew stays seated |
| 6 | Walk behind the bank, choose one thing | **wire**: marker at the telephone line, cut it. **car**: leave a Chevrolet at Dove Road. **wagon**: a car left at the narrow part |
| 7 | "Ten minutes to twelve", choose a way in | the crew votes; later hours ask to wait or go on |
| 8a | **Front door**: aim at Askew | hands up, the robbery begins, "Take the lunch pail" at the first drawer, the bell unless the wire is cut. At least 340 dollars. Then, if you like, kick the safe |
| 8b | **Con**: speak to Frye | Mrs. Loomis is one woman, not two. He walks to the safe. Fourteen seconds for the answer; silence counts as the wrong one. "Turn round now" is at the safe |
| 8c | **After dark**: wait down the road | the guard walks round; the back door is locked, a lock game starts when somebody stands at it and it then opens; the safe game starts at the safe |
| 9 | Cigar box, get to a car | anybody's car will do |
| 10 | Leave | wagon: "Pull the wagon across" turns it over the road, traffic and police stop there for four minutes. Second car: change at Dove Road |
| 11 | Lose the law | heat falls out of sight; the first car comes for you by road if Frye had doubts |
| 12 | Back to Knuckles | the split, everybody's share, then the headline GRAPEVINE BANK LOSES ITS LUNCH in the next paper |

**Going wrong:** a dead Frye, Askew or Loomis fails it. Everybody votes to try again: people, doors and drawers are as at the last checkpoint, sacks of the failed attempt are gone. After the robbery is done the money stays yours. An arrest does not fail it: the job waits until somebody is free again.
**Joining late:** at any point; phase, task, markers, question, doors, robbery and sacks arrive with the state. Nobody has to restart.

## The opening of the story
`BC.Slice st_01_hot_chocolate [players] [ms] [loss]`, or `SLICE=st_01_hot_chocolate Scripts/play.sh 2`. The mission id chooses the stage, built once like the first one:
| Stage | Missions |
|---|---|
| `L_WestDallas` | `st_01`, `st_01b`, `st_02`, `st_03`, `st_05b` |
| `L_Grapevine` | `st_04`, `st_05`, `bk_grapevine` |
| `L_Stringtown` | `st_06` |

What comes before the chosen chapter counts as done. A chapter without a giver begins by itself.
| # | st_01, alone | Expect |
|---|---|---|
| 1 | Start | no page to choose a character; Bonnie in the cafe, the first scene |
| 2 | Coffee pot and five plates | they stand on tables, not on the floor. Standing still for four seconds shows how to walk, a prompt left alone shows which key, each once |
| 3 | Nell's Ford to the store | the goal is on the road before the store; the driving keys are shown to somebody who does not drive off |
| 4 | Milk, sugar, stove, Clyde | his scene in the kitchen |
| 5 | Clyde's car | he gets in too, and is in the car in the later scenes |
| 6 | Levee road, the man behind you | a deputy follows; get 100 metres and more away |
| 7 | Cement works, Swiss Avenue | roll past the porch; being seen is another way on, not the end |
| 8 | Emma's house | last scene, next chapter |

With friends: everybody picks a character; whoever plays Clyde is Clyde and no second one appears. If the crew has more people than the car has seats, another car stands behind it.

## The first check after a build
`Scripts/check_next.sh`: starts, first page, new game, opening, walk, shoot, drive, twelve movements as a strip of pictures (`moves.jpg`), shop, robbery, arrest, save, load, keys (`keys.md`), the bank alone, and the bank with two. A time limit for each, a picture of each, and a crash costs one test only. The result is `Saved/CheckNext/send_back.txt`. The player is `BCMissions/Private/BCNextCheck.cpp`; unlike the tests below it plays the real small game, with the opening and the marshal. What a failure means, and who mends it: `night-reading.md`.

## The automatic test
The marshal, the opening, other jobs and meetings are left out in these tests (`GIsAutomationTesting`). Measurements (`perf_passes.sh`, `measure_new.sh`, `soak.sh`) leave out the opening with `-BCNoOpening`.

`Scripts/test_slice.sh` plays by itself and prints one line per step. One name runs one test:
| Name | |
|---|---|
| `Alone`, `TwoPlayers` | the front door; the second program joins with 50 ms each way and 1% loss |
| `Con`, `Night` | the other two ways in. The lock games are seen to open and then skipped |
| `Drive` | gets in and drives 800 m towards Grapevine with W, A, S, D, no teleport |
| `Opening` | `st_01`, alone, from the first second: the story begins by itself, the player is Bonnie, plates, car, gates, Clyde rides along, the deputy. Needs `L_WestDallas` |
| `StoryTwo` | the same while a second program joins during the first scene, as Clyde: he is in the story, there is one Clyde, he rides along |
| `Cell` | the guest puts the hands up, is arrested, searched and asked, talks to the next cell, looks out of the window; the host opens the cell |

Two players without a person: `Scripts/check_two.sh` starts two games on one computer and compares what both see (walking, clothes, a shot, a ride, the bank, an arrest, leaving and coming back, ping and corrections). At most ten minutes; pictures of both screens and the answers are in `Saved/CheckTwo`. Written, not yet compiled or run.

```
SLICE alone 09 yes  use: Go in as a customer and open an account
SLICE alone 10 NO   look at: Get a good look at the safe  [not done after 50 s, no prompt. ]
SLICE alone result: 31 lines, 1 NO
```
It presses real keys: W, E, Enter, 1 to 4, right mouse button. Long ways are skipped by moving everybody to the last metres. What the keys do not achieve is written down as NO, with the prompt that was on the screen, and then done directly, so one run tells about every step. `SCREEN=1` shows a window and takes a picture of every NO. In a running `-game` program: `Automation RunTests BC.Slice`. The code is `BCMissions/Private/BCSliceTest.cpp`.

## Report
Best: the output of `Scripts/test_slice.sh`. By hand: copy the last 200 lines of `Saved/Logs/BonnieClyde.log` with `slice:`, `LogBC`, `Mission` and `Warning`, and say: how many players, which number above, what you saw instead. A picture helps. Put it under "For the swarm" in `docs/CONTRIBUTOR2.md`.
Shortcuts: `BC.Mission.Next <answer>` finishes the task of the moment, `BC.Mission.Start bk_grapevine` begins at once.

## If something is missing
Every part of `slice.py` survives failure, with a warning that begins with `slice:`.
| Fails | Then |
|---|---|
| Height map | ground as high as the nearest road, in steps |
| Import of a ground tile | that tile out of boxes; after three failures in a row, all of them |
| Buildings | the four important ones are tried alone; what still fails gets a floor and a counter. Prompts, people and money come from the data and work without walls |
| Navigation volume | people walk in straight lines |
| Everything else | six metres below the ground lies a plain floor, so nobody falls for ever |

- People who get no nearer to where a mission sends them for 8 seconds are put there if nobody looks, and otherwise stay. The task never waits for them. The log names them.
- At a counter, the clerk can be spoken to and threatened through the bars (`IsAcrossCounter`, 1.3 m and 2.7 m).
- The hay wagon is the model `wagon`, the two-horse farm wagon. The horses are still missing.
