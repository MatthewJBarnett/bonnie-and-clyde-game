# The 40 chapters, played by machine
`unreal/BonnieClyde/Scripts/test_story.sh`, one night at most (`MINUTES=300`). Written and read, not compiled, not run. The player is `BCMissions/Private/BCStoryTest.cpp`.

## Step 19 of the first chapter, 30 December
That was the bank's bot (`test_slice.sh Opening`, 22:55 UTC), and the step was getting into Marco's Ford (today steps 24 and 25). "You didn't make it" four seconds later, and the picture from outside the world, point to **car and driver falling through the ground.** So it was none of the faults with E or with pages. An hour later came what is meant to stop it: a car is not let go before there is ground under it, and whoever falls stands on the road again (`efcd4c67`). Not played since.
**The same run probably hid the fault with E** (by the code, no log is left): the plates before it could not be picked up. After sixty seconds the time was over, the story went on another way, and the bot wrote "yes". Both bots now write NO for a task that was lost.

## Chapter 1, step by step
Numbers as in the lines of the test. Labels and jumps (7 to 9, 11, 12, 15, 17, 18, 20, 21, 23, 35, 37, 38, 40, 44, 46, 48, 49, 52 to 54) take no time.
| Step | A player with a keyboard | It is finished when | The bot |
|---|---|---|---|
| 0 | watches; Enter skips | the pictures are over, or skipped | votes to skip after 1.2 s; says who is missing in a picture |
| 1, 2 | walks with W past the chapel, on to the gas station | on foot within 9 m, then 14 m | is put there |
| 3, 4 | watches; is in the cafe afterwards | as 0 | as 0 |
| 5 | goes to the counter, E | E at the place has arrived, and three sentences are said | E |
| 6 | E at the coffee pot and every plate, 60 s | nothing is left; after 60 s it goes on with "slow" | E at each; lost time is NO |
| 10 | only when slow: listens; Space goes on | the sentence is over | goes on |
| 13 | E at the man by the window | as 5 | E |
| 14 | 1, 2 or 3 | an answer is given | the first (`ANSWER=1` the second) |
| 16, 19 or 22 | after the answer: E at the sergeant, or listens | as 5, as 10 | E, or goes on |
| 24 | E at the door of Marco's Ford | somebody sits in it | gets in beside the door |
| 25 | drives over the bridge to the store | in a car within 14 m. Lost when the Ford is a wreck | the car is put there; hangs until the road has loaded |
| 26 | watches | as 0 | as 0 |
| 27 | E at milk and sugar | both are taken | E at each |
| 28 | holds E for 3 s at the stove | as 5 | holds E |
| 29 to 31 | watches, answers, listens | as 0, 14, 10 | the same |
| 32 | gets into Clyde's car | as 24 | the same |
| 33 | drives through three gates in 200 s | the last gate, 14 m wide | from gate to gate |
| 34 | 1 flees, 2 stops | as 14 | flees |
| 36 | drives until the police car is 150 m behind for 3 s | that, or their driver is out | is put far away on a road |
| 39 | instead of 36: stands beside the sergeant, listens | within 4.5 m, and it is said | the same |
| 41, 42 | drives up to the cement works, watches | as 25, as 0 | the same |
| 43 | 1 brings the car back, 2 does not | as 14 | brings it back |
| 45 | drives to Swiss Avenue unseen | in a car within 9 m. Seen: it goes on with "loud" | is put there |
| 47 | E at the seat | as 5 | E |
| 50, 51 | only when loud: listens, gets away | no star left | the stars are taken away: HELP |
| 55 | watches | as 0, then the chapter is over | as 0; "continue" on the result page |

## Every kind of step in the 40 chapters
| Kind | How often | The bot |
|---|---|---|
| scene, talk, question, change of person | 132, 306, 79, 35 | does them. Skips the pictures; gives one answer everywhere, so other branches need a second night with `ANSWER=1` |
| go, sneak, race, deliver, get in, steal | 98, 33, 17, 11, 29, 6 | does the end of it, not the way: nobody walks or drives there |
| use, hold up, plant, fetch somebody, pick up | 75, 11, 4, 9, 56 | with E, three times from three sides. When E does nothing: NO, and by command |
| escort, follow, chase, shake off | 9, 3, 1, 12 | stays with them, or is put far off |
| defend, hold out, wait | 6, 4, 8 | all waves, the clock six times as fast |
| photograph | 15 | looks at it, then from other sides |
| burn, blow up | 2 | without E, directly |
| game (poem, saxophone, dice, wires, locks ...) | 29 | HELP: sees that it opens |
| rob, buy, escape from the police | 2, 8, 2 | HELP: the robbery begins, the thing is given, the stars are taken away |
| ending | 5 | reads which one it was |

**Waiting for an hour** (two steps): answers "Wait". **Failing:** tries again; the third time skips the part. **On purpose** every chapter fails once and is saved and loaded once; when a chapter is lost that way, it begins once more without. **A page** (new job, result) stops the clock of a game played alone, and would have stopped this test at the first one: it is closed now.

## Reading the result
`Saved/StoryChapters.txt`, also printed at the end and when the test is stopped:
```
st_01_hot_chocolate          alone
st_05_guitar_strings         with help at 2 of 41 steps: 09 the clock does not move; 33 the game sax opened and was not played
st_07_aunt_nettie            stopped after step 17: the program ended
st_08_birthday               not reached
```
"Alone" means that every task can be finished, not that it is easy to understand or good to play. Every step stands in `Saved/StoryTest.txt`.
