# Review: the 33 story missions
Read, not played: nothing here has run in Unreal. Scores 1 to 5 are the mission as a whole; a 3 is "fine, and forgotten by Friday". Before and after 30 December 2026. **R** = structure rebuilt, **e** = one or two beats changed, **-** = left alone.

| Mission | Before | After | Why, and what changed |
|---|---|---|---|
| st_01 Hot Chocolate R | 2 | 4 | Pouring coffee, a drive, a drive back. Now a timed lunch rush, a stolen pie in front of the sergeant, Bonnie's first chase (or first lie), and a car theft done backwards |
| st_02 Borrowed Pistol R | 3 | 4 | Good smuggling, plain escape. Now the turnkey meets his own mistake at gunpoint, and the getaway drives in a circle back to the jail |
| st_03 Two Toes Short R | 3 | 4 | Harassment was told in a scene. Now Teller cuts a rope on a truckload of glass, or is paid and nobody stops you |
| st_04 A Pair of Mules R | 3 | 4 | The mules were a cart to keep up with. Now a chase at walking pace that stops to argue. Needs mules to be drawn |
| st_05 Guitar Strings R | 3 | 5 | Waiting was already right, but asked nothing. Now your hand is near the horn, and the answer stays in the story |
| st_06 Stringtown e | 4 | 4 | The three answers to the deputy are now things done, before the same end |
| st_07 Peach Ice Cream e | 4 | 4 | Dust storm with the deputy counting posts is a peak. Late ice is now a joke, not a retry |
| st_08 Twenty-Two R | 2 | 4 | Errands and a spa. The false name now has to be lived up to, and honesty gets your dress back; otherwise you leave in a bathrobe |
| st_09 Cotton Rows e | 4 | 5 | Being seen with the water no longer restarts: it costs what it cost |
| st_10 Red Beans - | 4 | 4 | Bottle, tail, supper. Warm; the man in the trees could threaten more |
| st_11 The Boy Who Came - | 4 | 4 | The killing is watched, not played. That is right, and it is still a long scene |
| st_12 Lamp in the Window e | 4 | 4 | Alley and porch now start two different fights |
| st_13 A Full Pardon R | 2 | 4 | Race, talk, cards, drive. Now a deputy arrives at lunch and Buck must not be seen with Clyde: hide five plates, or be the decoy. Either may be how Joplin is found |
| st_14 House Rules R | 3 | 4 | Chores. Now Bonnie dances with the chief of police while Clyde plays for his life |
| st_15 The Cigar R | 3 | 4 | The photographs were a list of pickups. The quarry now blasts in the middle of the picnic, and the last picture is of ghosts |
| st_16 Thirteenth of April e | 4 | 5 | The best action peak. It now knows what you did in March |
| st_17 Developed e | 4 | 4 | Being spotted in the cinema is a scene, not a retry |
| st_18 Mr. Purvis e | 4 | 5 | The constable was held up for nothing. Now the undertaker has to be an undertaker |
| st_19 Bridge That Wasn't There - | 5 | 5 | Crash, carry, two policemen as pillows. Do not touch |
| st_20 Burn Salve R | 3 | 4 | A fetch quest twice. Now a curtain, a patrolman dosed with castor oil, a clock, and a bed carried under fire |
| st_21 Too Many Guns e | 4 | 4 | Greed now breaks the springs, and you throw the crates away under fire |
| st_22 The Red Crown R | 4 | 5 | Bonnie's warning changed two lines. It now decides whether the siege finds you in your boots |
| st_23 Dexfield Park - | 4 | 4 | Strong and sad. The dawn fight itself is ordinary |
| st_24 Cumie's Birthday e | 4 | 4 | The sergeant's nine minutes are now nine minutes. Still a lot of standing in a field |
| st_25 The Inner Tube - | 4 | 4 | Dogs, liver, a rider talking to fog. Its second half is long |
| st_26 That Door R | 4 | 5 | It ended when the men reached the car. Now a voice is left behind and you go back for it: Henry, and the reason he counts on you in st_32 |
| st_27 Shares R | 3 | 4 | A bank like any other. Now nickels on the marble, or four loud minutes; Raymond cannot rob quietly, and Mary knows where the telephone is |
| st_28 The Quiet Man e | 4 | 4 | If Hamer notices you, he leaves the door open for you |
| st_29 Easter Sunday e | 5 | 5 | One second, a rabbit. One line for the horn |
| st_30 Tell the Public R | 3 | 4 | The drive out was empty. Now the shift stands in the lane with their hats off |
| st_31 The Last Page R | 3 | 4 | The families were simply there. Now you can show the last clean car to seven police cars to get two mothers out, and Hamer hears of it. The field is as quiet as before |
| st_32 House with a Porch e | 3 | 3 | Dread is good, the housekeeping is small prompts. The pair now sees Ivy pass twice and explains it away |
| st_33 Sailes Road - | 5 | 5 | Little to do, on purpose |

Before: three 2s, eleven 3s, sixteen 4s, three 5s. After: one 3, twenty-three 4s, nine 5s.

## The arc
- Each chapter has something to tell a friend: the mules; the dust storm; Joplin and the undertaker; the bridge and the Red Crown; the horn in the fog; Easter, then Sailes.
- Rhythm works from chapter 3 on: each killing is followed by a mission where somebody has to live with it. Chapter 1 now starts with a day worth losing.
- Causes now run further than one mission: pie to a warning, lunch to Joplin, clean boots to the siege, the voice in the fog to the smokehouse, the decoy to Hamer's notes.

## Not good enough yet
- `st_32` has the weakest play and carries the most story. It needs a real system: a house that visibly gets mended.
- The best minutes still come before or after shooting. Defence stages (`st_16`, `st_20`, `st_23`, `st_24`, `st_26`) are one idea in different places, unless the maps make them differ.
- Groups: many stages can be shared, but a few (`st_17`, the poems, `st_31` in the field) give four friends little to do.
- People taken in by a good lie: `st_13`, `st_14`, `st_18` lie to the law in one chapter. They differ in who is in danger, but it is close.
- Everything depends on `onFail`. Without it the missions work, but being late or seen is only a retry again.

## Second pass (lead mission director, 30 December 2026)
Read again, still not played. No chapter skips a night any more, and each opens on its true day.
- **Split where time passed:** the arrest is `st_01b`, jail and the grand jury are `st_05b` (fourteen deputies and a jug of lemonade), the ambush is `st_24b` (no dogs; two good feet for three pedals). `st_09`, `st_11`, `st_23` and `st_32` now happen within one morning or one day.
- `st_32`, 3 to 4: a roof mended before the rain, a wheel that rolls to the lake, pots under the drips, one shelf. The smokehouse scene comes after Henry's sandwiches, so the player doubts first and knows later.
- **Fooling the law in chapter 3:** `st_13` has no policeman now, but a photographer, and the V8 behind Buck. That picture is how Joplin is found.
- **Groups:** `st_17` has five frames to take down and four bundles to throw. In the fever (`st_20`) the words are caught, and the last verse (`st_31`) is made of a word from everybody. The Easter poem became a lost rabbit.
- `st_23`: five clean plates go back to the farm, and Clyde comes home through the backs of the posse.
- **A fourth ending** was added at Matthew's request: `docs/STORY_SECRET.md`.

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

Still weak: The held buttons only moved. `st_24b` and `st_26` need their maps. 

### Third pass, 30 December 2026
Sneaking past somebody was in 62% of the 128 missions and is now in 30% (39). It stayed where being seen changes the story. Elsewhere people now empty wastebaskets on the way to the desk, give a sentry a drill, ask a policeman the way to their own hideout, admire a gardener's roses, and carry a rattle up to the house with their hats off.
A policeman gives a head start twice in the whole set: Dunning's dinner (`st_24`) and Hamer's pie (*Room Nine*). Held buttons with nothing at stake: 14% to 13%.
The price: "gather these things" is in 70% of missions, from 66%. That is the next thing to watch.
