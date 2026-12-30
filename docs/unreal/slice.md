# The first complete job: Grapevine
Written, not compiled, never played. The bank job `bk_grapevine` from the offer to the getaway, alone or with up to six, on a piece of the real map. The data, the plan of the place and the bridges are checked by scripts; whether it plays well is for the first try to say.

## Start
| Where | How |
|---|---|
| Editor | console: `BC.Slice`. With numbers: `BC.Slice 2 100 2` is two players, 100 ms, 2% loss |
| Separate programs | `SLICE=1 Scripts/play.sh 2 100 2` |
| Only build the place | Python console: `import build_all; build_all.run(['slice'])` |

The first `BC.Slice` builds `/Game/Generated/Slice/L_Grapevine` (`Content/Python/bc/slice.py`), once, some minutes. Lines beginning with `slice:` in the log say what is missing; a gap is never an error. Check the plan anywhere with `python3 Content/Python/bc/slice.py`.

**What it is:** a cut of the real map at its real coordinates: Grapevine, Dove Road, the road to West Dallas, the gym in Dallas, the Barrow station to hide in. 141 tiles of plain ground from the real height map, 145 lots with the real buildings (boxes where art is missing), three bridges, six starts. People, traffic, law and residents are on. The ground ends a few hundred metres beside the roads. Only this mission is offered, no encounters, no story, nothing is saved, no raids. It is Monday 11 July 1932, 8:30. `BC.Slice.Mission <id>`, set before starting, offers another one near these roads.

## What should be seen
| # | Do | Expect |
|---|---|---|
| 1 | Start | in front of the gym on Main Street, parked cars near, a marker on the gym |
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

**Going wrong:** a dead Frye, Askew or Loomis fails it. Everybody votes to try again: people, doors and drawers are as at the last checkpoint, sacks of the failed attempt are gone. After the robbery is done the money stays yours.
**Joining late:** at any point; phase, task, markers, question, doors, robbery and sacks arrive with the state. Nobody has to restart.

## Report
Copy the last 200 lines of `Saved/Logs/BonnieClyde.log` with `slice:`, `LogBC`, `Mission` and `Warning`, and say: how many players, which number above, what you saw instead. A picture helps. Put it under "For the swarm" in `docs/CONTRIBUTOR2.md`.
Shortcuts: `BC.Mission.Next <answer>` finishes the task of the moment, `BC.Mission.Start bk_grapevine` begins at once.

## Most likely to need work first
1. `slice.py`: `BCGlbImporter.import_model` from Python, the size of the navigation volume, time to import 141 tiles. If the ground fails, it is laid out of boxes.
2. Walking paths through doors and round the counter; people who do not arrive stand where they are and the task goes on.
3. Reach through the teller cage (`UBCInteractionSubsystem::IsAcrossCounter`, 1.3 m and 2.7 m).
4. The hay wagon is the model `wagon`, a station wagon.
