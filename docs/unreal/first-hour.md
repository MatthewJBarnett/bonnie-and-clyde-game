# The first hour
Written from the code, not from play. Use it as a test script: do the left column, compare the right one, write down the number and what was different. Start without `-BCSkipTitle`. For the hints to appear again, use a fresh settings file.

## The Grapevine game, alone
The app of `V1.md` opens this one. It has no story: steps 1 to 4 and 16 of the next table do not count here, 5 to 15 do, with these differences. Checked against the code on 30 December 2026, 23:45 UTC, not played.
| # | Do | See | Differs because |
|---|---|---|---|
| 1 to 4 | Start a game, Begin a new story, choose somebody | Main Street in Grapevine across from the bank, Monday, 29 May 1933, a quarter past nine, $12, a revolver, two cars of your own at the curb. About three seconds after the character page closes a scene of half a minute: the date (29 May 1933), who you are, the bank, Knuckles and his gym; it can be skipped. Then two lines: go to Knuckles; the Ford. The flag on the map leads to the gym in Dallas. A saved game shows no scene | `FindTownStart`, `UpdateOpening`, `opening_grapevine.js`, `SayWhereWorkIs` |
| | Go to Knuckles, now or later | He has the bank job until five in the afternoon, and does not send you away for the hour. A minute is an hour here: that is about eight minutes. After five he offers to wait for the morning | `IsMissionHour` |
| 5 | Walk about | Encounters only of the kind that needs no other town. Two more jobs at the Dallas hotel, around five in the afternoon and nine in the evening | `[TownGame]`, `Offers` |
| 6 | Buy something | Grapevine General Store, six to nine in the evening; Nell's in West Dallas the same | `shops.json` |
| 7 | Take a car that is not yours | Not one of the two at the start: those are yours and never red | |
| 10 to 11 | Let them call, get away | Only telephones of places that are on this map ring | `IsPlaceHere` |
| 12 | Rob a till | The store, or the bank itself between nine and three, also without Knuckles. Put the sack down and hold E: "Empty it into your pockets", or carry it home | |
| 13, 14 | Be arrested | Always the Dallas station; there is no prison here. You come out of its front door, on foot | `NearestJail` |
| | Die | You wake before the front door of the Dallas hospital, a part of the money is gone | `Respawn` |
| 15 | Sleep in a hideout | The back room of the Barrow filling station in West Dallas is yours from the first minute: bed, clothes, stash. "Until there is news" refuses, because there is no story to wait for. No raids here | `ServerPlayers` |

## Alone, with the story
| # | Do | See, hear, understand | Who answers |
|---|---|---|---|
| 1 | Title, Start a game, Begin a new story | A newspaper over a quiet town. Nothing of the story begins behind it. Then dark, for a few seconds | BCUI, BCOnline |
| 2 | Watch | The dark opens on Bonnie in the cafe. One card: chapter and date. No page to choose a character | BCMissions |
| 3 | `st_01` | One task at a time, one hint at a time (walk, use, drive), never while somebody speaks. E does the first thing on the prompt; the line below it says how to get the rest | BCMissions, BCUI |
| 4 | Finish it, Go on | One note: "The story goes on around six in the morning. Until then your time is your own". Nobody calls again before that hour. After half a minute, a hint what there is to do | BCMissions |
| 5 | Walk through West Dallas | At least two minutes without an encounter. Neighbours talk (small type). A marker is work, never a duty | BCLife, BCAI |
| 6 | Buy something | The shop page; one note with what it was, one line with the money, one sound | BCEconomy |
| 7 | Take a car that is not yours | The prompt is red; a hint says what red means. Without its key the engine takes about 14 seconds with the wires | BCVehicles, BCMinigames |
| 8 | Do it in front of a policeman | A small thing gets one warning, and no star. A stolen car counts at once | BCLaw |
| 9 | Do it in front of somebody else | "On the way to a telephone" over the head of the witness, one hint. Stop them, or go. Crimes of other crooks show no such mark | BCLaw |
| 10 | Let them call | A star. On foot you hear nothing of the police radio; in a car, or with a policeman near, the operator and the dispatcher speak | BCLaw |
| 11 | Get away | "You lost them", then, when it is quiet, a hint that the story of it travels. Next morning a note with the headline of the paper | BCLaw, BCLife |
| 12 | Rob a till: go in, aim at the clerk, hold E at the drawer | Clerk, bell or no bell, sack. No more than three notes at once; danger goes first | BCEconomy |
| 13 | Be arrested | "He has hold of you. Run!", then cuffs: go quietly, tear loose, offer money. Photograph, questions, cell. No chapter and no encounter begins in a cell | BCLaw |
| 14 | Pay or get out | 45 seconds for yourself. A job that was going on is where you left it | BCLaw, BCMissions |
| 15 | Sleep in a hideout | Morning at seven, healed, the headline. Nobody knocks within half a minute, not even a raid | BCEconomy |
| 16 | Go on living | Something you did comes back as a person: at the earliest 45 seconds after trouble, never in the middle of it | Ripples, BCMissions |

## A pair
Play 1 to 16 again, and look at these:
| # | Do | Expect |
|---|---|---|
| 17 | The second joins during `st_01` as Clyde | "… is here"; same task, same marker; no second Clyde |
| 18 | One robs, the other is two streets away | the other sees no witness mark, and hears of it only in a car |
| 19 | One is arrested during a job | the job goes on for the other, who can open the cell. When both are held it waits |
| 20 | One sleeps, the other does not | time does not jump; the sleeper wakes healed |
| 21 | The next chapter comes | both are asked; one "Not yet" of two is enough to put it off |

## Quiet times (`UBCMissionSettings`)
| After | Nothing big by itself for |
|---|---|
| a chapter or job | 75 s; encounters 125 to 185 s |
| an encounter | 45 s; the next encounter 90 s |
| a chase, a cell, a night's sleep | 45 s |
| a hint | 16 s until the next |
"By itself" means chapters, encounters and returns. What the player starts, starts at once.

## Not settled
- Whether one warning from the police is too kind, and 14 seconds with the wires too long.
- What the residents with minds of their own say on the first walk (`docs/MINDS.md`) was not touched and has no part in these quiet times.
