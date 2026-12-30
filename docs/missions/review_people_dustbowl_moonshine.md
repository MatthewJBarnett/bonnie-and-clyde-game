# Review: people, dust bowl, moonshine (33 missions)
Scores 1 to 5, before and after the rebuild. The mark follows the weakest thing that matters, not the average. **Nobody has played any of this**: the marks come from walking each mission in the head, and the "after" marks are the rebuilder's own, so take one off until somebody has tried it.

**What was wrong with the set.** The writing was already good. The play was not: 13 of 33 missions ended in the same siege (hold a spot, two waves of two men), clues were a row of prompts, and being late or seen only meant trying again. Now a siege is the price of a mistake in most of them, and losing a task often opens another scene (`onFail`, see `docs/unreal/INTEGRATION.md`). Until the runner reads `onFail`, those scenes are never seen and the task is simply retried.

| Mission | Before | After | Why, and what the player does now |
|---|---|---|---|
| **People** | | | |
| general_delivery | 2 | 4 | Was walk, talk, walk, talk. Now: reach a shell-shocked man without startling him or chase him; walk him through a club patrol; tail the "postman" and find your own client; teach Luther the letters, and if he muddles them Cora has known all along |
| breadline | 3 | 4 | Clear the cellar before the watch comes round: what you leave behind is missing from the cups. You fill the driver's cups, or his daughter's pan |
| house | 4 | 4 | Best premise here. Board E-14 now really falls off; go back for it or his wife has a window. Taking the house down is still prompts |
| dust_card | 3 | 4 | Seen: tear the safe open under fire. The player hands two men their cards in person, which is the mission |
| strike | 4 | 4 | Escalates well. Too late for the caps means stopping the train with a lantern |
| visiting | 4 | 4 | Hardly touched. Quiet, true, only possible here |
| masks | 4 | 4 | Not touched. Funny and cruel. Nothing happens if the study goes wrong |
| burial | 4 | 4 | You wear the veil and lead Weems off (before, Ennis could not have been in the car) |
| hooverville | 4 | 5 | Pays for five earlier missions. Late for Mrs. Sayre: her hands are burnt, and you hold her cup |
| cellar | 3 | 4 | The lamp is eating the air: birth in the dark, or your back under the hatch in the storm. Before, a prompt |
| widow | 3 | 4 | You mind the switchboard, and the sheriff asks for Dallas, about you. Deliberately still, some will find it slow |
| **Dust bowl** | | | |
| witch | 3 | 4 | Orpha walks three bank men after her stick while you take their car. Porch fight only if you want it or are seen |
| serum | 2 | 4 | Late means eight vials for nine people and a second watch. The deputy calls the fence posts for a blind driver; leave him, and you walk back for him |
| rain | 3 | 3 | Good con, good ending. The hotel search is ordinary. A lost balloon now hits the tabernacle |
| pike | 2 | 4 | Was lock, siege, drive. Warned: ring the town out of bed and face the arsonists before their mothers. Not warned: beat out the porch under fire. Then be the decoy in Adele's hat |
| crane | 4 | 4 | Best con of the three files. The deputy you once saved vouches for you; otherwise 45 seconds at the desk |
| green | 2 | 4 | Was four prompts in a field. Now a poisoned boy held to blame, a drive against his illness, a race with the men with the rope, and two arrivals |
| forty | 3 | 5 | The mission asks the question its story is about: somebody knocks in the storm, and you have twenty seconds. Enoch hears what you did |
| lion | 4 | 4 | Not touched. Light, varied, a lion breathing on the driver |
| sins | 3 | 3 | Great idea, still a talking mission in the first half. She can now hear you |
| scarecrow | 3 | 5 | Was a bluff that ended in a shoot-out anyway. Now it can be won without a shot: gather, stand among the straw, pull one cord. Few hats bring a scout; being seen brings the old siege |
| sky | 4 | 4 | Not touched. Strong because of what it remembers |
| **Moonshine** | | | |
| corn | 2 | 4 | Use the son's own trick: break every barrel before the collectors can count them. Too slow, and you must fight |
| jake | 3 | 4 | Too slow with the bottles, and one man drinks. Lead the chemist from bed to bed, or play the waltz he has to learn |
| hearse | 4 | 5 | The wake ends with the Human Cannonball's cannon, not with two waves |
| sugar | 2 | 4 | The set piece was a 12 second wait. Now the still comes out under three verses, past an agent holding his hat |
| recipe | 3 | 4 | Walk through four nephews who cannot see their boots, answering to "Virgil" |
| drain | 3 | 4 | The press branch is a race to five newsstands against Teller's car. The other two are thinner |
| dry | 3 | 4 | You flooded the church with whisky: now get five lit lamps out of a dancing crowd |
| strike | 2 | 4 | Thirty barrel rollers get to roll. The final choice is still told more than played |
| lastcall | 2 | 4 | A finale without an idea. Now four burning doorsteps in a drunken town (a group must split up), a smaller siege, the front door opened. Lose a door and Ada Pruitt loses her house |
| table | 3 | 4 | Lose first, work out why, then three ways to break the game. Turning up the lamp is the one to try |
| line | 3 | 3 | Win the stone race and nobody has to fight. The branch where you put the stone back is weak |

Before: 8 at 2, 15 at 3, 10 at 4. After: 3 at 3, 26 at 4, 4 at 5.

## Still not good enough
- `sins`, `rain` and the second road of `line` need another idea, not more polish.
- Many single acts are a held button in the runner (beam, fire, birth, cannon). The situation around them carries the weight; hands-on versions would help most in `cellar`, `pike` and `strike`.
- Timers (45 to 270 s) are estimates and need play, above all the serum race, the lamps and the four doorsteps.
- "They cannot see in the dust" depends on the AI seeing less far in a storm.
- In `lose` tasks passengers do not ride along: the runner only makes people follow in `escort`, `rescue` and `deliver`.

## Second pass (lead mission director, 30 December 2026)
- *The Book of Sins*, 3 to 4: one evening in one tent. The letters come back in the hats, and a deaf organist is caught by everybody singing flat. Then you put your own ear to the pipe.
- *The Rainmaker*, 3 to 4: the balloons are made of his weather maps, and the truth comes down in sheets. The four minutes of rain have to be caught in every tub in town.
- *The Line Moves at Night*, 3 to 4: the second road wakes a couple who are only married in Missouri, and moves Grimes' slot machines to Oklahoma while he sleeps.
- Hooverville: six fires to put out instead of two waves. Breadline: two policemen turn up in the flour line.

Sameness, over all 128 missions of the swarm (`node tools/mission-stats.mjs --mine --endings`; a mission counts once per kind, whichever road leads there):
| | Before | After |
|---|---|---|
| Climax is "lose the police" | 45% | 2% |
| "Lose the police" anywhere | 57% | 6% |
| Climax is "hold N seconds" or a defence | 10% | 9% |
| Defence of two waves or more, anywhere | 15% | 9% |
| Held buttons with nothing at stake | 14% | 14% (210 of 1486, now 208 of 1520) |
| Missions with `stage.hour` | 35 | 9, each a real wait |
| Most common climax | lose the police, 45% | bring somebody somewhere, 19% |

Still weak: *The House Has Left* and *Six in a Cellar* are mostly held buttons, though good ones. The rain needs crowds that really run.

### Third pass, 30 December 2026
Sneaking past somebody was in 62% of the 128 missions and is now in 30% (39). It stayed where being seen changes the story. Elsewhere people now carry flour with the thieves, bring in the coal, sweep the preacher's church, roll drums, stand in a gap in the chain, and take the catfish in by the gate.
A policeman gives a head start twice in the whole set: Dunning's dinner (`st_24`) and Hamer's pie (*Room Nine*). Held buttons with nothing at stake: 14% to 13%.
The price: "gather these things" is in 70% of missions, from 66%. That is the next thing to watch.
