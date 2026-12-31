# The fourth ending (spoilers)
Asked for by Matthew: Bonnie and Clyde can live past 23 May 1934, and it is hard. Nothing in the game, no trophy and no journal entry says that it exists. Do not mention it in texts, trailers, achievements or loading tips.
Files: `story_7_the_other_road.js`, the hidden check near the end of `st_32_black_lake`. Tool: `node tools/secret-ending.mjs` reads the conditions out of the missions, lists where each is set, and plays random games. `lint-missions.mjs` fails if no road leads there or if 2% of random games get in.

## What happens
On Monday night Ava Methvin, Henry's mother, walks through the rain to the Averill house and says that she would not come on Wednesday. If they stay away, Ivy hangs for warning them. So they send what Hamer always asks about: the car. Two straw people in their clothes roll down the Sailes road. The guns on the back seat go off in the fire, so nobody goes near until it is under the bayou. The dead are two sacks of chaff.
**What it costs:** the Ford, the guns, the saxophone, every poem, their names, being asked about, and both mothers. On Saturday they walk past Emma's gate through the crowd that has come to see their own funeral, hear Cumie shout across the street that she is putting on some RED BEANS, and may not turn their heads. Thirteen years later Bonnie pours coffee for a policeman while a man tells her that Bonnie Parker smoked cigars. She may not correct him.
**What people believe:** the papers: shot, burned, drowned, two shut coffins. Mr. Purvis says once, truthfully, "Not fit to be seen, and the families want it closed." No body is ever claimed, and nobody dies for them.
**Hamer:** two laced shoes by the pedals, and Barrow drove in his socks. He says nothing. He sits outside Emma's gate, because they always go home, and they do not come. "That's how I'll know." He was hired to make it stop, and it stopped. Years later there is a head of lettuce on the gatepost.
**The dead** are not made lighter: a trooper names Wiley Dunmore, and thirteen envelopes go out on Fridays. "It is not enough. It was never going to be."

## The door: all fourteen, checked as they put up the shelf
| # | Needs | Where | Why it is needed | Hint |
|---|---|---|---|---|
| 1 | `st_kind_waitress` | st_01: cover for the man with the pie | he knows the freight trains, and remembers | he speaks up again in st_05 |
| 2 | `st_told_emma`, or `st_emma_truth` | st_06: the truth; or late, st_31 | Emma has to understand a pot of beans, and keep it | Houston, in st_10 |
| 3 | `st_returned_rattle` | st_11: drive back with it | people who can take back what they stole and leave with nothing; W.D. says nothing about Louisiana | he hears the rattle in st_20 |
| 4 | `st_blanche_told`, or `st_read_blanche` | st_13: "Go home."; or late, st_24: read her letter aloud | Blanche will be asked, and has been told the truth | "But I want you to know that I remember it" |
| 5 | `st_burned_negatives` | st_17: burn them, instead of a poem or an interview | no clear picture of her face, and the first time she chose not to be known | Chief Ingram, st_30: the ones that nobody talks about are never caught |
| 6 | `st_undertaker_paid` | st_18: a lit farmhouse and five dollars | Purvis keeps the lid down | he says so in the car |
| 7 | `st_cory_gentle` | st_19: tied where they will be found | lawmen who will not swear to more than they saw | "I never swear to more than I saw with my own eyes" |
| 8 | `st_henry_welcomed` | st_26: "Everybody comes with us." | the reason Ava comes | she quotes it |
| 9 | not `st_hamer_knew` | st_28: follow the gray car unnoticed (skill) | otherwise he expects tricks | the open car door |
| 10 | `st_hat_off` | st_30: wait, hat in hand | stopping for the dead when it costs time | the miners |
| 11 | not `st_took_decoy` | st_31: do **not** lead the seven cars away | the kindest-looking choice shows Hamer the tan Ford | Tully, st_31: "As long as nobody sees us in it, he can't find us" |
| 12 | `st_warned_clyde` | st_32: tell him about the four fishermen | they cannot do this with a secret between them | Odessa: "Tell your husband about it" |
| 13 | not `st_help_late` | st_20: bring the doctor, or Billie, before the time is up (driving) | with a leg that never heals she cannot walk away | the question before the journey, and the objective on the way |
| 14 | `st_ray_let_go` | st_27: let Raymond keep the six hundred dollars (giving something up) | an angry Raymond tells the police how Clyde thinks | the mirror in the car, and the question itself |

**Hints.** The table names one each. There are at least two for every condition, spoken before the last chance to act; the exact words are in `HINTS` in `tools/secret-ending.mjs`, and the linter fails if one is edited away or moved too late. Two conditions go against plain kindness, so theirs are the clearest: before 5 Opal asks, "do you want to be famous, or do you want to live somewhere in peace? You can't have both"; before 11 Clyde says of the tan Ford, "As long as nobody sees us in it, he can't find us", and Tully says that the mothers can come out by the laundry van anyway.

Two can be repaired, late, and at a price. 2: Emma's last evening is spoiled and there is no tune. 4: Blanche's letter has to be heard. Everything else closes for good. Always choosing the kindest answer does **not** get in: 5 and 11 go against it.
Then, at the door: give Ava a chair and ask her nothing.

## The four chapters
| Chapter | Hard because | If it goes wrong |
|---|---|---|
| `st_34_the_wheel` 22 May | a town full of strangers, counting six men in the dark, walking the grade; then everything loved goes in the car. Being seen once leaves a last, shorter chance. Keeping one poem back, twice, ends it | back to `st_33_sailes_road`: "It might be only a wheel" |
| `st_35_sixteen_seconds` 23 May | behind six rifles on one leg; not whistling while a child is on the road (if nobody answers, she whistles too soon); three things one after the other, each with its own few seconds | heard on the hill twice, or whistling too soon: back to `st_33`. From the burning rag on: the checkpoint |
| `st_36_red_beans_again` 26 May | Emma's back step, a street with Hamer in it, and one choice that turns her head if nobody answers | turning round is a fifth, short, sad ending, `the_porch`: tried and executed. Death again, one year later |
| `st_37_two_cups` outside the calendar | nothing. It is a morning | |

There is no fight in them, and no way to win one: everybody is disarmed. Any party can play: whoever is not Clyde or Bonnie carries, watches, counts and distracts, and the characters nobody plays are played by the computer. The lines are written for the two, like the rest of the story.

## What a normal player may notice
After the ordinary ending, page nine of the newspaper: Mrs. Ava Methvin had gone to their house on the Monday night and had turned round at the gate. Then one person says one sentence: whoever stands for the first of the fourteen conditions that was missing ("They left us on a bridge in the rain. I didn't owe them a favor."). That is the only place that says what it was, it comes afterwards, and it never says that there is another ending. A second game can therefore be played better; no menu, trophy, list or journal entry knows of it. If all fourteen were right and something went wrong later, nobody says anything.

## Numbers (31 December 2026, `node tools/secret-ending.mjs`)
The owner wants an ending that is hard to get: about one careful player in five. A model, not real players.
| Player | Door opens | Ending | Within two games |
|---|---|---|---|
| answers at random, loses 35% of losable tasks | 0.02% | under 0.01% | |
| always the most sympathetic answer | 0% | 0% | 0% |
| takes 80% of the hints, loses 15% | 38% | 15% | 27% |
| takes 90% of the hints, loses 15% | 54% | 25% | 44% |

At the car in st_35 there is one chance: tie, gas, rag, with a few seconds for each. The objective says so the evening before and again at the car.

## The Legend
`docs/LEGEND.md` did not exist when this was written, so nothing here depends on it. If it gives readable flags for how the public sees the crew, these would fit, as extra lines and never as a condition:
- **seen as gentlemen, or as people who pay:** Purvis, Rosa and the man on the freight say why they trust them.
- **seen as killers:** Purvis asks for the names of the dead before he answers. The hawker in `st_36` sells more glass.
- **thought to be ghosts, or in two places at once:** two bank men in `st_35` argue about whether they can be shot at all.
- **thought to be dead already:** the crowd in `st_36` has heard it before. Hamer has not.
- **the cigar:** if she denied it, one person in the crowd says that she never smoked them. She may not turn round.

## Not proven
Nobody has played it. To watch in play: the walk behind the posse, whether six pairs of eyes leave a gap, 41 m on foot in 12 s after the car rolls, and whether a player understands the Emma step without being told.
