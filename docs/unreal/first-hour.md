# The first hour
Written from the code, not from play. Use it as a test script: do the left column, compare the right one, write down the number and what was different. Start without `-BCSkipTitle`. For the hints to appear again, use a fresh settings file.

## Ten things to try first
For the first person who has the new build in their hands. Written from the code, not played. Before it: `Scripts/check_next.sh` (at most 40 minutes, no person needed); what it says has failed need not be tried again. Allow about 40 minutes. For each: the number, what you saw, a picture if you can.
| # | Do | It is right when |
|---|---|---|
| 1 | Start the game, "New or saved game", "Start a new game", choose somebody | the first page looks like a finished game; no black screen without words; half a minute of scene; then you stand in Main Street and know where to go |
| 2 | Walk and run up and down Main Street, look at people and hands from close by | nobody slides, floats or stands inside another; the picture stays smooth |
| 3 | Shoot at a wall and at a bottle, with a revolver and a shotgun; reload | the gun feels heavy, the shot goes where you aim, sound and hole come at once |
| 4 | Drive to Dove Road and back, once fast into a bend, once into a fence | the car is easy to hold at 30 and hard at 60 miles an hour; you never need to look up a key |
| 5 | Go into the store and buy something, then rob it. Abner has a hen | you understand from the screen alone what to do and what happened |
| 6 | Run from the police with two or three stars: once by car, once hidden in a house | they come in groups with quiet in between, never every few seconds, and keep coming until you have got away; the line under the stars helps you |
| 7 | Let them arrest you, sit in the cell, pay, and go on | it is a scene and not a punishment; a job that was going on waits for you |
| 8 | The bank job from Knuckles Doyle to the share, alone, the way you like | every task is clear without help; note each place where you did not know what to do |
| 9 | The same with a friend: one stays outside. Hold 5 to say something | whoever waits outside has something to do and is paid; both see the same; nobody is lost |
| 10 | Save, leave, continue the next day | same money, car, day and place; the opening does not play again |

## The Grapevine game, alone
The app of `V1.md` opens this one. It has no story: steps 1 to 4 and 16 of the next table do not count here, 5 to 15 do, with these differences. Checked against the code on 30 December 2026, 23:45 UTC, not played.
| # | Do | See | Differs because |
|---|---|---|---|
| 1 to 4 | Start a game, Begin a new story, choose somebody | Main Street in Grapevine across from the bank, Monday, 29 May 1933, a quarter past nine, $12, a revolver, two cars of your own at the curb. About three seconds after the character page closes a scene of half a minute: the date (29 May 1933), who you are, the bank, Knuckles in front of the store; it can be skipped. Then two lines: go to Knuckles; the Ford. The flag on the map leads to the store. A saved game shows no scene | `FindTownStart`, `UpdateOpening`, `opening_grapevine.js`, `SayWhereWorkIs` |
| | Go to Knuckles, now or later | He stands in front of the store in Grapevine and has the bank job at any hour | `side_banks.js` |
| 5 | Walk about | No meetings and no other jobs until the bank job is done or turned down. Then five meetings, each with a reason one can see (`makes-sense.md`). Three more jobs in Dallas: at the newspaper in the morning, at the hotel in the afternoon, at the theatre in the evening | `[TownGame]`, `Offers` |
| 6 | Buy something | Grapevine General Store, six to nine in the evening; Nell's in West Dallas the same | `shops.json` |
| 7 | Take a car that is not yours | Not one of the two at the start: those are yours and never red | |
| 10 to 11 | Let them call, get away | Only telephones of places that are on this map ring | `IsPlaceHere` |
| 12 | Rob a till | The store, or the bank itself between nine and three, also without Knuckles. Put the sack down and hold E: "Empty it into your pockets", or carry it home | |
| 13, 14 | Be arrested | Always the Dallas station; there is no prison here. You come out of its front door, on foot | `NearestJail` |
| | Die | You wake before the front door of the Dallas hospital, a part of the money is gone | `Respawn` |
| 15 | Sleep in a hideout | The back room of the Barrow filling station in West Dallas is yours from the first minute: bed, clothes, stash. "Until there is news" refuses, because there is no story to wait for. No raids here | `ServerPlayers` |

## The first twenty minutes of the Grapevine game
Worked out from code and data on 31 December 2026 for a new game that begins on Monday, 29 May 1933 at a quarter past nine. A minute is an hour. Nothing here has been played; the map has to be built again first (`slice.py` has more places).

**What there is on that day**
| | Before | Now |
|---|---|---|
| Jobs that can really be had | 2: the bank, "The Outlaw Hour" (14 to 20 o'clock). "One Short" was listed, but it opens in November | 4: also "Five Thousand Dead" (Opal Reeves, 7 to 13 o'clock) and "The Woman in the Box" (Hazel Quinn at the theatre, 16 to 22) |
| Meetings that can happen by themselves | 6 of 20 listed. The others need a later date, another state, or something that could not happen here | 5: the lunch pail, the bride with a flat tire, the sign painter and two that follow from him. The other 44 are off (`makes-sense.md`) |
| Meetings that answer what the players did (`rip_`) | 1 | off |
| Shops with a till and a clerk on Main Street | 25, and nobody said so | 25, and a hint says how |
| Somebody who buys stolen things | nobody | Tully Banks, scrap yard, West Dallas |
| Guns to buy | a revolver in the store, a rifle at the hardware shops | also the gunsmith in Dallas |
| A car worth stealing | whatever stands about | a Packard across the street, without its key |
| Somebody who knows the player's name | nobody, ever | now and then, only for Clyde, Bonnie, Buck and Blanche. Most of them stare, a few go to a telephone |

**Minute by minute**
| Minute | Before: alone | Now: alone | Now: what the second player has |
|---|---|---|---|
| 0 to 1 | the scene, then two hints: Knuckles, the Ford | the same | is in the scene |
| 1 to 3 | walk to Knuckles in front of the store, or nothing | after 20 s without a task: the hint about the tills | the hint how two rob a shop |
| 3 to 5 | first meeting, if one fits | the Packard; first meeting; somebody may know you | drives the other car, or keeps watch |
| 5 to 14 | the bank job, or shops without a word about them | the bank job, or shops, and a hint where to sell | a part in the job at every stage |
| 14 to 16 | the share, then no word of what comes next | the next job is named and marked | the same job, or the shops |
| 16 to 20 | the empty road to Dallas; only one job, and only in the afternoon | the road (1.6 km), one of three jobs in Dallas, scrap yard, guns, theatre, the bar in the evening; people who remember the robbery | the same |

**The answer of the police, in stages** (`BCLaw`, unchanged): nobody saw it, nothing happens; somebody saw it and walks to a telephone; the town marshal comes, about a quarter of a minute after the call; deputies; state police. A small thing in front of a policeman gets one warning.

**Still thin**
- Nobody with a name lives in Grapevine except Abner Hobbs in the store. No policeman walks there before something happens.
- Between two hints there are at least 45 seconds, and a meeting comes every two to three minutes. A pair that does not rob, talk or drive can still stand for two minutes with nothing new.
- 36 more houses stand in Dallas and West Dallas than before (237 lots). If the pictures per second fall, take `hoover_camp` out of `STAGES` first, and `sm_bounty_dead_only` out of `[TownGame]`.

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

## The first ten hours of the big game
Made by `node tools/first-hours.mjs --hours=10 --md` on 31 December 2026: a model, not a play. It takes each chapter when it calls, up to three jobs in between, four to six minutes of streets and shops after each, and sleeps when nothing is left. Speech is timed as in the game, ways by their length, the rest is a guess. Whoever drives badly, robs shops or looks at everything needs half as long again. Minutes 20 to 60 are described more closely above. "On the map besides" is what else is offered at that moment; "for the first time" is a list by hand in the tool. The money is without robberies and without anything bought.

| Minute | Date | Chapter or job, where, minutes | On the map besides | New | Money |
|---|---|---|---|---|---|
| 0 to 15 | 10 Jan 1930 | **Hot Chocolate** (`st_01_hot_chocolate`, by itself, 13, $3); **The Cup on the Drainer** (`st_01b_good_cup`, by itself, 3) | 0 | wait at tables, a chase on foot; the police at the door | $15 |
| 15 to 30 | 11 Mar 1930 | **The Borrowed Pistol** (`st_02_borrowed_pistol`, by itself, 10) | 0 | a jail break | $15 |
| 30 to 45 | 01 Mar 1932 | **Two Toes Short** (`st_03_two_toes_short`, by itself, 9, $8); Tully's Shopping List (`sm_driving_01`, west_dallas_scrap, 15, $140) | 0 | the filling station, the saxophone; the captain's round in his own car, somebody hidden in it | $23 |
| 45 to 60 | 02 Mar 1932 | on the road, shops |  |  | $163 |
| 60 to 75 | 02 Mar 1932 | Paste (`sm_robbery_paste`, dallas_pawn, 10, $85) | 2 | a false customer, a necklace swapped | $248 |
| 75 to 90 | 03 Mar 1932 | The Lion of Old Calico (`sm_dustbowl_lion`, ghost_town, 8, $50) | 1 | a lion, tracks, a fragile load | $298 |
| 90 to 105 | 04 Mar 1932 | **A Pair of Mules** (`st_04_mule_escape`, barrow_station, 7, $2); lie low | 6 | mules, prison for Bonnie | $300 |
| 105 to 120 | 20 Apr 1932 | Please Rob Us Quietly (`sm_robbery_yoder`, boise_church, 5, $20) | 5 | a dust storm, a bluff in the dark, a safe | $320 |
| 120 to 135 | 21 Apr 1932 | The Broken Barrels (`sm_moonshine_corn`, ozark_still, 6, $45) | 4 | moonshine, a watch at night | $365 |
| 135 to 150 | 21 Apr 1932 | The Man at His Own Funeral (`sm_people_burial`, bayou_camp, 8, $50) | 3 | a disguise, a funeral | $415 |
| 150 to 165 | 22 Apr 1932 | **A Set of Guitar Strings** (`st_05_guitar_strings`, wd_camp, 9, $13); lie low | 4 | a killing that cannot be undone | $428 |
| 165 to 180 | 01 May 1932 | Two Cents (`sm_gang_letter`, barrow_station, 3) | 5 | write a letter that cannot be sent | $428 |
| 180 to 195 | 01 May 1932 | Nobody at the Wheel (`sm_gang_wheel`, west_dallas_scrap, 8, $11) | 4 | a robbery alone, without the second one | $439 |
| 195 to 210 | 02 May 1932 | Five Thousand Dead (`sm_bounty_dead_only`, dallas_paper, 10, $60) | 3 | stop a clock, follow a car | $499 |
| 210 to 225 | 03 May 1932 | **Fourteen Glasses** (`st_05b_no_bill`, by itself, 4); Manna (`sm_robbery_manna`, dallas_barber, 10, $60); lie low | 1 | hide somebody under the eyes of the police; an airplane, fist fights, cards for money | $499 |
| 225 to 240 | 18 Jun 1932 | on the road, shops |  |  | $559 |
| 240 to 255 | 18 Jun 1932 | The Book of Sins (`sm_dustbowl_sins`, west_dallas_church, 10, $45) | 0 | eavesdropping, a poem in public | $604 |
| 255 to 270 | 19 Jun 1932 | Three O'Clock at Crane's (`sm_driving_02`, dallas_pawn, 10, $25); lie low | 0 | a race against a clock, the radio station | $604 |
| 270 to 285 | 20 Jun 1932 | Lunch (`bk_grapevine`, grapevine_store, 8); lie low | 1 | a bank | $629 |
| 285 to 300 | 01 Jul 1932 | Somewhere Else at the Time (`sm_law_alibi`, dallas_paper, 11, $75) | 1 | a detective's work, poker | $629 |
| 300 to 315 | 02 Jul 1932 | The Magpie (`sm_driving_04`, dallas_boxing, 6, $30) | 0 | the race track | $704 |
| 315 to 330 | 02 Jul 1932 | An Unidentified Youth (`sm_gang_ray_suit`, wd_camp, 9, $45); lie low | 3 | a cinema, clothes exchanged | $734 |
| 330 to 345 | 01 Aug 1932 | on the road, shops |  |  | $779 |
| 345 to 360 | 02 Aug 1932 | The Rainmaker (`sm_dustbowl_rain`, boise_store, 8, $25) | 2 | dynamite, balloons to shoot, rain | $804 |
| 360 to 375 | 03 Aug 1932 | Thunder (`bk_gibsland`, gibsland_store, 7) | 1 | a bank in a thunderstorm | $804 |
| 375 to 390 | 04 Aug 1932 | **The Last Dance at Stringtown** (`st_06_stringtown`, by itself, 10, $10); lie low | 1 | a dance, the first dead policeman | $804 |
| 390 to 405 | 06 Aug 1932 | General Delivery (`sm_people_general_delivery`, dallas_barber, 9) | 1 | calm a frightened man | $814 |
| 405 to 420 | 06 Aug 1932 | **Peach Ice Cream** (`st_07_aunt_nettie`, by itself, 9); lie low | 1 | a policeman as a hostage | $814 |
| 420 to 435 | 14 Aug 1932 | The Poisoned Ginger (`sm_moonshine_jake`, dallas_hospital, 9, $20) | 0 | a hospital ward, a chemist | $814 |
| 435 to 450 | 15 Aug 1932 | Payday, Less Deductions (`sm_robbery_payday`, joplin_saloon, 8, $110); lie low | 0 | a mine, a tunnel | $834 |
| 450 to 465 | 01 Sep 1932 | **Twenty-Two** (`st_08_birthday`, by itself, 12, $6); lie low | 6 of 10 open | fishing, a birthday | $944 |
| 465 to 480 | 01 Oct 1932 | What the Bayou Keeps (`sm_bounty_bayou_keeps`, bayou_camp, 7, $15) | 5 of 10 open | dogs on your trail, church bells | $950 |
| 480 to 495 | 02 Oct 1932 | Fourteen Dollars and Costs (`sm_law_costs`, barrow_station, 7, $60) | 5 of 10 open | let yourself be arrested, work in the cotton | $965 |
| 495 to 510 | 02 Oct 1932 | What They Have on You (`sm_law_file`, dallas_hotel, 5) | 5 of 9 open | the police file on this player | $1025 |
| 510 to 525 | 03 Oct 1932 | **The Cotton Rows** (`st_09_cotton_rows`, by itself, 10); The Scarecrows of Sharecropper Row (`sm_dustbowl_scarecrow`, sharecropper_row, 11, $55); lie low | 5 of 18 open | pick cotton, a look back in brown; an army of straw | $1025 |
| 525 to 540 | 10 Dec 1932 | on the road, shops |  |  | $1080 |
| 540 to 555 | 10 Dec 1932 | **Red Beans** (`st_10_red_beans`, west_dallas_church, 7) | 6 of 17 open | the family meeting | $1080 |
| 555 to 570 | 10 Dec 1932 | Flare Path (`sm_driving_03`, enid_airfield, 9, $35) | 5 of 17 open | light an airfield at night | $1115 |
| 570 to 585 | 11 Dec 1932 | The Whiskey Funeral (`sm_moonshine_hearse`, joplin_saloon, 8, $120) | 5 of 17 open | a hearse, a cannon | $1235 |
| 585 to 600 | 12 Dec 1932 | Forty Thousand Dollars (`bk_boise`, boise_store, 7) | 5 of 16 open | a bank in a dust storm | $1235 |

**What was changed for this**
| Before | Now |
|---|---|
| Eleven to twenty jobs at once from August 1932 | at most six (`MaxOffers`), in the order of `src/content/missions/_alike.js`. One that nobody has taken for three lived days makes room and comes back later |
| Three jobs in March, one at a time, then none until June | nine: also the lion, the broken barrels, the Yoders' robbery, the funeral, the book of sins and the payroll from the airplane. After `st_04` six are on the map |
| *The Magpie* on 29 July, *Somewhere Else at the Time* on 4 July | both on 1 July, with the bank in Grapevine: a choice of three |
| "Until there is news" slept past all jobs | it also wakes for a new job when nobody has work for you. After four jobs since the last chapter the next chapter is the news |
| Up to ten minutes of waiting between the chapters of 1930 | the clock goes with the calendar when it jumps over weeks or years |

**What shows itself without a mission**
| From | What | How a player notices it |
|---|---|---|
| the first shop | word travels (`docs/LEGEND.md`) | somebody runs to a telephone; the next morning the plate is in the paper; in the next town a barber has heard of it |
| about 20 minutes after the first robbery | ripples (`docs/RIPPLES.md`) | tills kept empty, talk in the street; days later a person who pays for it or lives better |
| any police office, whenever somebody dares | the investigator's desk | hold the key 2.5 s: what they know, and the pins on the map for three days. `sm_law_file` leads there from October 1932 |

**Is there something to save for?**
| Hour | In the pocket | Next wish |
|---|---|---|
| 1 | $20 to $160 | a suit 14.75, a shotgun 32, a vest 45 |
| 2 to 3 | $250 to $500 | the back room of the Barrow station: beds 22, false floor 45, second way out 38, garage 85; a Thompson 225 |
| 4 to 6 | $500 to $900 | a Ford V8 with papers 430, a new one 650; the debts in Nell's book 420, new pumps for Henry Barrow 360 |
| 7 to 10 | $900 to $1,300, more with banks | Emma's house 1,150, a hospital for the relief camp 900, farms at 60 each |

**A robbery.** The bank in Grapevine brings about $690 alone, as much as ten jobs. New: when a share is paid out, the line says what it is now enough for, for example "Your share: $340. Now you have enough for a Thompson" (`NowEnoughFor`, `BCEconomySubsystem.cpp`). A shop's till stays small on purpose.

**Still thin**
- Between 19 April and 17 June there is no new job: Bonnie is in jail. What was left over from March fills it.
- *A Nickel a Month* needs W.D., so it comes after hour ten.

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

## Minute 20 to 60 of the big game
After `st_01`, `st_01b`, `st_02` and `st_03`: about 22 minutes, 8 of them speech (1,060 words). It is 1 March 1932, West Dallas, about 15 o'clock. Worked out from code and data on 31 December 2026, not played. A minute is an hour, a day 24 minutes. The next chapter, `st_04`, opens on 19 April: 49 days, or 19 hours of play for somebody who does not sleep.
| Minute | Before | Now | A friend |
|---|---|---|---|
| 20 to 24 | the end of `st_03`; the Barrow station is a hideout | the same | plays Clyde or somebody else |
| 24 to 27 | free, and nobody says for how long | after 75 s without a task: the date on which the story continues, and that one can sleep until then | the same hint |
| 27 to 35 | shops, tills, neighbours; the first meeting after about 5 minutes. **No job at all**: the first opened on 16 March, six hours of play away | the same, and on the first evening a job close by: Tully Banks at the scrap yard, two cars to steal (1 March) | shares each job |
| 35 to 48 | another meeting or two (5 to 11 minutes apart, 23 fit Texas in March) | the next day Sol Adler at the pawnshop in Dallas: "Paste" (2 March) leads to Joplin, and "The Lion of Old Calico" and "The Broken Barrels" are open too: a long drive, radio, weather, gas stations, police of another state | drives, navigates, shoots |
| 48 to 60 | nothing new, unless they sleep. Then `st_04` | 4 March: Opal Reeves, the bankers' reward, and "Please Rob Us Quietly". On 8 March the funeral and "The Book of Sins", on 18 March "Manna". Or sleep: `st_04`, the mules, and `st_05`, the first death | the same |

**Still thin**
- March now has nine jobs instead of three. After `st_04` there is no new one until 17 June; what was left over from March fills that time. The table of the first five hours above has the days.
- Meetings keep 5 to 11 minutes of distance. For somebody who only walks through West Dallas that is long.

## Two, four and six friends
Read through the code for the second player, not played. What each phase gives somebody who does not hold the wheel or stand at the orange mark:

| Phase | What the second player does | Was missing, is there now |
|---|---|---|
| Bank job | Guard, door, street, wheel. Any member can meet a goal | A hint says so (`pair`, `many` from three, `two_cars` from five) |
| Shop | Gun on the clerk, or till, or door. Money is divided at once | |
| Chase, beside the driver | Shoots 92 degrees to both sides of the own window, throws, changes seat | `Handbrake` helps somebody up or puts on a bandage; `ChangeSeat` takes the wheel from a driver who is down. A flag on the map leads the driver |
| After it | Patches tyres, fills the tank, buys, hands over things and money within 4.5 m | |

- **Talking without a voice**: hold `Ping` for a wheel of eight calls, press it to point. Beside the driver the wheel says left, right, stop, faster. On a gamepad: weapon wheel, then `SwitchCharacter`. The words also stand over the friend's head for four seconds.
- **Losing each other**: friends page, "Go to this friend", from 150 m. Not while wanted, in custody, in a car or carrying a sack; once a minute. If the friend is driving, into the car when a seat is free.
- **In each other's way**: people of the crew walk through each other (`ABCCharacter::LetFriendsPass`), so nobody blocks a door.
- **Stray bullets**: a friend's bullets do 30% for the first 0.8 s, and both are told. After that they hurt as before, until nobody has hit for ten seconds. The switch on the friends page is unchanged.
- **One wants to stop**: pause page, "Leave this job"; the others go on. Before, that was only possible after a job had failed.
- **Reloading for the driver** is not possible: drivers load their own gun.
- **Four and six**: nobody chooses a seat. The first at the driver's door drives, the next take the nearest free door, the fifth and sixth stand on the running boards: they hold on with one hand, shoot to their side (125 degrees each way), see the car from their own side, are warned and then thrown off when the car pulls outward with more than 0.45 g for about a second and a half. `ChangeSeat` takes them in as soon as a seat is free, up to 40 miles an hour. Whoever finds only a running board, or no place, can ask for "another car": a flag on the nearest empty one. Questions are voted on, at most 45 s. Six in one bank room stay the weakest point: two work, four wait, therefore the hints about street and second car.

To test: two players, one shot down at the wheel at 60 km/h, the other takes the wheel and helps from the new seat; a guest goes to a host who is driving; six walk through one shop door with `Net PktLag=100`.
