# Mission review: hunted and hunting
`side_bounty.js`, `side_law.js` (22 missions, rebuilt where needed), and advice for contributor 2 on `side_banks.js`, `side_mystery.js`, `side_showbiz.js` (28 missions, not edited).
Judged by reading each stage the way the runner plays it, alone and with five. **Nothing here has been played.** A score is what I expect it to be worth if every stage works.
Marks 1 to 5: hook, set piece, doing and deciding, rising pressure, surprise, price of the choice, place and period, a job for everybody, ending. The number is the whole, and no mission may score above 3 if its *doing* is weak.

| | 1 | 2 | 3 | 4 | 5 | Average |
|---|---|---|---|---|---|---|
| Before | 0 | 4 | 8 | 8 | 2 | 3.4 |
| After | 0 | 0 | 1 | 16 | 5 | 4.2 |

## side_bounty
| Mission | Before | After | Why, and what changed |
|---|---|---|---|
| Five Thousand Dead | 4 | 4 | Soap pistols are a great image. New third way in: hang on the minute hand of the bank clock, because nobody may shoot before eleven. Being seen or late now makes the clock strike |
| The Receipt Book | 3 | 4 | The card game promised something and did nothing. Lose it, and the man is still on the stairs. The drain is a race with a flood; lose that, and the Hooverville reads the wet book aloud while you hold the levee |
| Paid in Full | 3 | 5 | Was a camp clear-out with a good villain. Now you can take the places of your own doubles, stand on the chalk mark, and be recognised with one second to act |
| Back Before the Count | 4 | 5 | Being seen was a retry. Now Reuben stands up in the light and gives himself up, so that nobody else pays: a third ending, and the strongest |
| The Dollar Posse | 4 | 4 | You can let Clem arrest you and be marched off by farmers. Still two sieges in one mission |
| Nobody Down There | 2 | 4 | A tunnel shoot-out and then a long confession. Now pay the ransom in washers: the hostage counts it, sees it, and lies for you. The confession happens in the car with the Harbins behind |
| Blue Cypress | 3 | 4 | Good song, ordinary dock fight. Now Lila can sing from the fog and draw the guards off while you go in behind it. The voice is the weapon |
| What the Bayou Keeps | 3 | 4 | Choose where four honest dogs end up: at the feed store, or in the thieves' own shed in front of the sheriff. Caught by the dogs, you have no proof, and only the river is left |
| The Wrong Man Out | 4 | 5 | The Daces sent for Eulis Crade. You may open the car door and let them have him; then find Hob in the dark while it gets quieter |
| Last Supper at Belle Rive | 4 | 4 | The search has a limit, the goose. Run out, and you accuse with what you know |
| The Patient in the Dust | 3 | 4 | One long siege is cut in two: the lamp is shot out, somebody must hold a light and cannot fight, the rest keep Latham off. Fail, and June finishes by feel. The errand at the start is still an errand |

## side_law
| Mission | Before | After | Why, and what changed |
|---|---|---|---|
| Somewhere Else at the Time | 2 | 4 | Talk, press, talk. Now you run the dead watchman's last round, count his keys, and photograph what he saw. No photograph: Dunning comes to the arrest alone |
| Fourteen Dollars and Costs | 4 | 4 | Buying Clyde for nine dollars needs little help. The waiting is now hauling sacks |
| Whorls and Loops | 2 | 3 | The best joke was a telephone call. Now lift the captain's mug from beside his ear under a hot towel, steal his trousers and badge, and chase him through Hot Springs in a towel. Still long, with two fetches in the middle |
| Eleven Cents | 3 | 4 | The auction was only heard. Now find two men with clean boots before the hammer. Take Gage's car, and he walks in nine miles later, without his money |
| Ten Cents a Look | 4 | 4 | Untouched. The widow in the queue is the best scene in the file |
| Everybody Is Bonnie Parker | 3 | 4 | Nine Bonnies were four telephone calls. Now parade Lila past five police posts with the window down; and during the operation cover the lantern while a patrol calls up the hill and Dunning decides |
| The Capture of Bonnie and Clyde | 4 | 4 | A four-minute tail between two good scenes is gone, and the jump to Friday with it |
| Three Stories | 2 | 4 | Three errands and a list. The guilty man now stands in all three rooms and nobody mentions him: spot him and you accuse no friend. The shoot-out is a flight through a kitchen, led by a man who cannot afford your death. The refund is played, door by door |
| Acting Sheriff | 5 | 5 | Untouched. Do not touch it |
| The Man on the Line | 3 | 4 | One wire to follow instead of three walks. Forge a correction on the police wire and win a quiet supper, or drive; too late, and you take two mothers out of a moving police car |
| Room Nine | 5 | 5 | Untouched. The note under the map is the best moment of the 22 |

**Still not good enough.** *Whorls and Loops* has too many stops. *The Dollar Posse*, *Costs* and one road of *Bayou* still end in "hold for N seconds". Many missions still close with "lose the police". Tails on foot go at 1.4 m/s: two were cut from over 500 m to about 140 m; anyone writing `follow` should count 85 m a minute.
New in the rules: `failGoto` (see `docs/unreal/INTEGRATION.md`).

## Second pass (lead mission director, 30 December 2026)
Only `side_bounty.js` and `side_law.js`; nothing of contributor 2 was touched.
- *Whorls and Loops*, 3 to 4: three stops fewer. All ten fingers are taken in the barber's chair, and the card overtakes the captain to Hot Springs on the nine-forty, the same evening.
- *Costs*: the judge reads his oath while walking to the pickers through the gin riders. *Bayou*: ring the bell until the whole parish stands behind the Tolberts; then walk round the church at the sheriff's own speed.
- *Paid in Full* ends by passing Hamer on the road with one finger lifted off the wheel. *Belle Rive* ends with six sheriffs arresting one another. *The Capture* turns the projector on the captain.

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

Still weak: *Three Stories* begins with three drives in a row.

### Third pass, 30 December 2026
Sneaking past somebody was in 62% of the 128 missions and is now in 30% (39). It stayed where being seen changes the story. Elsewhere people now hold a deputy's ladder, catch mail sacks, hand out towels, and pass for wax. *The Dollar Posse* has one siege; at the end four hundred trucks come up the road, and Clem walks to the door with a tin badge.
A policeman gives a head start twice in the whole set: Dunning's dinner (`st_24`) and Hamer's pie (*Room Nine*). Held buttons with nothing at stake: 14% to 13%.
The price: "gather these things" is in 70% of missions, from 66%. That is the next thing to watch.

---
# For contributor 2: advice, mission by mission
These are the best written of all the files and you own them, so nothing was changed. Four general remarks.
1. **Mystery: the verdict is always a menu of three, and a wrong pick nearly always comes back to the same road.** Let the player show the answer by what they do or bring, and let a wrong answer keep its cost to the end. With `failGoto` and `onFail` a failed search can mean accusing with less knowledge.
2. **Showbiz: people watch too much.** The act should be played while something goes wrong behind it.
3. **Banks: planning is rich, robbing is thin.** `use, hold, money` stands where the tension should be. The one thing prepared should pay off *during* the job as well as on the road.
4. **Dates**: no mission moves the calendar any more. `hour` means that the crew waits. Check "Thursday", "Tomorrow", "In April" inside a mission.

## side_mystery
| Mission | Score | Proposal |
|---|---|---|
| Mile Forty-One | 3 | Six stops of evidence, one siege. Let the players rebuild the wreck: throw the switch themselves with a slow engine rolling (`train:{roll}`), and see from the platform which track it takes. Replace the siege: the detectives do not come to hit Cap, they come to buy the watch, and he is tempted |
| Nine Coffins | 4 | Digging up an empty coffin is unforgettable. Give the digging pressure: a lamp comes down the road (`interact` with `timeLimit`, `failGoto` to hiding *in* the grave). Instead of picking a bather from a list, act: `photograph` the man who ducks when the 3:10 whistles |
| All Aboard | 5 | The finale the trilogy earns. If the race to the switch is lost, do not retry: the train takes the siding again, slowly, in front of the families, and that *is* the proof |
| The Dead Write In | 4 | The acrostic should be found by the player: `collect` the letters in order, then type the word in the choice. Reading sixty names while the door is held is right. Put one name on the list that the players know from another mission |
| X Marks the Spot | 4 | Funny, and then not. Rather than fists against the mob, let them dig: thirty men can raise the car in one minute, and its lamps are switched on. Evidence stops the hanging, if somebody holds Slim that long |
| The Ghost Gave Notice | 4 | Bidding a sleepwalker down from a roof is the best stage in the file. Make the bids playable: three choices with a short `timeLimit`, each a step nearer; a wrong bid and he turns round |
| Two Thousand Years Old | 3 | The green water is strong, the middle is walking. Play Dewey's last minutes: the water rises while the players read the timber, and they must get out by the way he could not (`timeLimit`, `failGoto` to being dug out by Stan's men, which makes the men talk) |
| Lost, One Grey Glove | 4 | Go in as bait, and stay bait: disarmed in the van, the lock picked in the dark, then out through the drain with three frightened people. The kiln-house shoot-out is the only ordinary thing here |
| Supper on the Tables | 3 | Everything happened in 1884. Let the players live the night once: ring the bell, hear it stop at nine, run from house to house turning cups over against the clock. Then the empty rope means something. Drop the claim jumpers |
| One Short | 4 | Quiet and very good. Ride in the elevator with the man while Cobley waits on each floor: which floor do you call? Hiding the body belongs in the party, past the guests, not in one `rescue` |
| What the Saw Hit | 4 | The best wrong answer in the set: it brings Mallory to the porch. In the quiet road, stealing the paper should be a scene, with Mallory reading to you from it, not a `hold:4` |

## side_showbiz
| Mission | Score | Proposal |
|---|---|---|
| Five Dollars a Side | 4 | One group plays the horn while the others open the trunk, at the same time: if the tune is lost (`onFail`), Stroop comes back early and the trunk stage gets a `timeLimit`. Heat should cost the wax something |
| Nine Thousand Labels | 4 | Sixty people pasting to a saxophone is lovely. Give the watchman a round to be delayed, so that the pasting has an enemy other than the clock |
| The Other Side of the Record | 5 | A convoy of sixty cars to a shack without a rope. Keep. Let a cut wire be real: lose the pole, and half the country hears the song through a telephone held up to her |
| It's Only a Picture | 4 | Best premise of the file. Let the players be *in* the take: told to stand by the door and do nothing while a real robbery passes them, with the choice made during it, not after a cutscene |
| The Understudies | 5 | Being shot in front of six hundred people for applause. In `die`, make falling at the right moment the task (`interact` with a short window); too early and Pruett walks up to check |
| The Woman in the Box | 4 | In the box, hands on the catch, with the music running out: right. The search below stage could happen *during* the act, with the trap opening above you |
| Nobody's River | 4 | Rounds as arm wrestling do not say "corner man". Better three short choices between rounds, by what you saw: water, ice, or stop the fight. The bridge defence is one siege too many |
| The Outlaw Hour | 5 | Playing yourselves on the air, badly. If the reading is lost, the police believe you and go to the *right* place |
| Yours Truly | 5 | The needle scene and "Is she all right?" are the best writing here. Cut nothing. The chase may be shorter |
| The Same Hat | 3 | A darkroom, two talks, a drive, a gatehouse. The midnight drive should lose something on the way: a flat, a guard who must read the plate by a match, the plate cracked (`onFail`) so that Kettering has to say it aloud |
| One Night Only | 4 | Four collections before the tent goes up. Let players split and fetch in any order (one `collect` of three keys), and use the time for the show: catching Magda, holding the pole, the cannon |

## side_banks
| Mission | Score | Proposal |
|---|---|---|
| Lunch | 5 | Mr. Frye is the best character in the six. In the con, make the opening of the safe a thing you must *not* watch: turn your back while a customer comes in |
| Thunder | 4 | Making thunder with roofing tin while a friend empties drawers is the picture of what these jobs should be. Do the same for the other two ways in. Sheriff on the landing: keep |
| Forty Thousand Dollars | 3 | Taking the money is one `hold:4` and Crane helps. In the duster, let the rope matter inside: money and notes carried by hand, one player on the rope, the deputy feeling his way along the same rope from the other end |
| Payday | 5 | Paying two hundred men through the window under the eyes of the owners. Make it playable: read the name, count the pay, next, while the overcoats work it out |
| Sundries | 4 | Lunch with the police chief is great and is told as `survive 40`. Turn it into three questions with a short limit, each buying one bag; a poor answer and he looks round. Effie's sixty seconds before the scream: a real timer |
| The Morning the Banks Opened | 4 | The most moving end. It has the least to do in the vault: let people choose at the same time, box upstairs or bags below, with the street filling. The two empty `wait` stages can go |

Five best of these 28: Payday, Yours Truly, The Understudies, All Aboard, Lunch. Weakest: The Same Hat, Mile Forty-One, Supper on the Tables, Two Thousand Years Old, Forty Thousand Dollars.
