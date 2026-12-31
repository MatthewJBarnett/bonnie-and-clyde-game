# BCMissions: missions, encounters, scenes, collectibles
Written, not compiled. The data (`missions.json`, `encounters.json`, `collectibles.json`) passes `python3 Content/Python/bc/missions.py`: every field is understood, every path ends. The C++ was read by clang against hand-made stand-ins for the engine; that finds typing mistakes, not wrong ideas about Unreal.

## Who does what
| File | Job |
|---|---|
| `BCMissionDef` | The content format as plain data, the same on every machine. Parser that reports unknown fields, `Check` that walks all branches |
| `BCMissionsComponent` | On the game state: offers, givers, next chapter, flags, fame, sympathy, rewards, clean-up, saving. `BCMissionsView.cpp` is what this machine shows |
| `BCMissionRun` | One mission or encounter being played. An always relevant actor. `...Server` course, votes, checkpoints, speech; `...Actors` people, cars, things; `...Stages` the tasks |
| `BCMissionPlayerComponent` | On each player controller: requests to the server |
| `BCMissionProp` | Scenery, things to take, prompts at a place |
| `BCMissionCinema` | Local: camera, lenses, focus, grades |
| `BCEncounterDirector` | When and where encounters begin, per group of players |
| `BCMissionTester` | Plays everything by itself |

## For other modules (`IBCMissionsInterface`)
`GetMissionView`, `IsMissionDone`, `StartMission`, `SetFlag`, `AddFame`, `AddSympathy`, `IsMissionActor`, `SetEncountersBlocked`. The interface asks the component as an `IBCUIProvider`; the save system as an `IBCSaveable` called `missions`. Events: `Config/Tags/missions.ini`.

## What the runner does by itself
- A task for somebody at the wheel whose place is a house, or the front of one, moves to the nearest road when that is further off than the circle (`CarGoal`, up to 130 m). `back`, `in` and bare points stay as written.
- One of the known faces who speaks during a task on the move comes along by themselves (`BringCompany`), and is fetched for a scene when left more than 60 m behind.
- Several pickups inside a house stand on tables, in front of its `seat` marks.
- More members than seats: another car is parked behind the one the task names (`ParkSpareCars`).
- `failIf` distance counts from the moment they have been together, at the latest after about 20 s and the way there. A teleport that lands outside the circle fails nobody.
- Looking at something works from 40 m; from up to 180 m when that is where the crew stands on foot when the task begins (a roof, a rise, a road). `radius` on `photograph` sets it by hand.
- A time limit is never shorter than the way: 17 m/s by road, 4.2 m/s on foot, plus 8 s (`AllowTime`, logged).
- No car within 150 m and the next task is a drive: the last car of the crew stands on the road beside them, else a Ford (`EnsureCar`). Not when the task says "any car", nor on the way to a `steal` or `enter any`: there the taking is the task.
- The car that has to be delivered is wrecked: failed, not stuck.
- Hot-wiring is about the car of the next `steal` or `enter`, or `opts.vehicle`: marker, somebody within 3.5 m, then the game. A picked lock opens the outer doors of its house, never the vault.
- A house the task leads into is open at any hour (`LeadsInside`), except while its lock is the task.
- Somebody to be fetched right after a teleport stays where they were and waits.
- `lose` with `failIf` detected: the other one knows nothing and must not.
- The same task failed three times: the crew may also vote "Go past this part". Choices on the way stay theirs.
- A giver or a person who is dead is followed by their stand-in (`IBCRippleInterface`): offer, name, looks, first words. A chapter of the story never waits for one. Encounters that need a `rip_` flag are chosen before all others.

## Playing together
- Who starts a story mission takes everybody along; a side mission takes friends within 60 m. The others get an invitation. Somebody new in the game joins the story, or work beside them, at once. Two missions can run. A mission brings its own weather only when everybody on the server is in it.
- Any member can meet a goal. `switch` and `setup.character` change the body only when one person plays alone; together the player with that character sees "This part is yours". Characters nobody plays stand in for scenes.
- A person in the data who is played by a member is that player: no copy is made. If they leave, the computer takes over.
- An arrest does not end a job. While everybody in it is in cuffs or in a cell it waits: no timers, no rules that fail it (`WaitOutArrest`). Afterwards it is at the same task, with the weapons it began with. Encounters do not wait.
- A chapter whose hour has not come is not announced again and again: one note says when, then it comes by itself. Nothing begins under the title page or in a cell. Quiet times: `first-hour.md`.
- Choices: everybody sees the question, **one decides**: the player whose part it is (`Star`), else whoever began the mission. The page says who and why. The others give advice, shown as numbers; it counts only when the one who decides has said nothing in time, or has left and nobody else has the part (`Ballot.Decider`). Waiting for an hour and trying again are still votes: 15 s after the first, 45 s at most. Scenes and lines are skipped when more than half of the viewers want it.
- Everybody down, or alone and taken away: failed. Vote to try again from the checkpoint or give up.
- Hostile groups and waves grow by 22% per member above the first. Each member gets the reward x (1 + 0.6 (n - 1)) / n.
- Money, flags, opinions and things are booked when the mission is passed, so trying again pays nothing twice. In encounters each choice stands also when the crew walks away.
- Whoever loses the connection is in again when they return with the same character. An empty run waits 75 s.

## The story with friends
Read from the data and the code as the second and as the sixth player, not played. `node tools/mission-friends.mjs` counts how long somebody stands about.

**In every chapter**
| Question | What happens |
|---|---|
| Who are they | their own character. If the story has an actor with that character (Clyde in the bean field, Buck, Blanche), the player is that actor. Anybody else is a friend who has come along; no line names them |
| What do they do | the main task is open to everybody, and one is enough. Beside it are second tasks (`_friends.js`): "If you have time: ...". Nobody needs them; alone nobody sees them; the player whose part it is is not asked |
| While others talk | they hear and read it, and can walk about, sit down, or search the room. The screen says so. No camera, no lock |
| Scenes | everybody within 180 m watches. New: in a chapter those who are further away are brought there first, except out of a moving car, a cell or while they are down. Skipping: hold Space, or Esc (on a gamepad hold X, or B); more than half of the viewers decide. Stepping out of the camera is gone since 31 December: it had a key of its own that nobody found |
| Choices | everybody sees them; the player whose part it is decides, else whoever began. The others advise |
| Games | poker, dice and saxophone: friends sit in. Safe: listen for steps, lock: hold the lamp (surer fingers and less noise for 15 s). Poem: clap the beat, and hear which word does not fit. Poker without money or chair: read a face, right three times in four. Whoever stands beside a game reads what happens in it |
| Cars | when the seats are not enough, Ford Model As stand behind the car of the mission (`ParkSpareCars`). One car at the goal is enough |
| Can they spoil it | yes: a shot where nobody may die, or running in front of a guard, fails it for all. A friend at a post ("Keep watch") cannot be seen |
| Can they skip it | no: scenes and lines need more than half of the votes. Whoever is quick can reach the next goal while the others are still on their way |
| One dies | the others go on, and the dead one comes back. Everybody down: vote to try again. `failIf` on a named character counts for the player too |
| Joins late | is in the chapter at once, at the task of the moment; "Go to a friend" brings them there |
| Leaves | the computer takes their character over. The rest go on |

**Second tasks** (`friends` on a stage): `watch` a post, `distract` the people of a sneak for 9 s (again after 20), or `steps` with `hold`, `who` (only this one), `not` (never this one), `party`, `time`. They stay until another stage brings its own or the story moves everybody.

| Chapter | Who a friend is | What there is to do beside the story | Longest wait, second / sixth player (second, with the talk) | Honestly |
|---|---|---|---|---|
| `st_01_hot_chocolate` | Bonnie's day at work. Clyde is a stranger until the evening; anybody else helps Marco | wipes tables, takes out the garbage, brings wood; watches the porch on Swiss Avenue | 26 / 26 s (26 s) | quiet: Bonnie and Clyde on the cement works. The others only watch that scene |
| `st_01b_good_cup` | guests at the Parkers' breakfast table | all hide the three tools; one keeps Emma company | 29 / 29 s (29 s) | Clyde is woken as a player, not as an actor |
| `st_02_borrowed_pistol` | Clyde: in jail. The others: Bonnie's lookouts | Clyde gets ready in his cell or goes along with Bonnie; lookouts at the mansion and the jail | 12 / 12 s (24 s) | **a compromise:** the cell is a place and not a lock. A Clyde who drives along is behind bars only in the scenes |
| `st_03_two_toes_short` | helpers of the Barrows, then the audience | windshield and tires; clapping beside the stage; the corner while the Buick is started | 15 / 15 s (32 s) | the drive with the glass is for one driver and passengers |
| `st_04_mule_escape` | burglars | the corner of the store, a stone at the sign; stones for the lanterns while Bonnie crawls | 25 / 25 s (38 s) | only two mules; the others walk beside them, at the same speed |
| `st_05_guitar_strings` | Raymond's side of the job | Mrs. Priddy at the counter; scrubbing the car | 26 / 26 s (40 s) | the shot must stay a shock: nothing to do beside it |
| `st_05b_no_bill` | Clyde: in the beans behind the house. The others: with Emma | Clyde goes there by himself and lies low until Bonnie leads him in; the rest carry glasses and hold a policeman in talk | 21 / 21 s (37 s) | the best chapter for two: each needs the other |
| `st_06_stringtown` | guests at the dance | dance, pay the fiddler, watch the road; later the car | 31 / 31 s (31 s) | the talk in the car after the shooting is for listening |
| `st_07_aunt_nettie` | the family on the farm | sacks for the ice, bowls, a wet towel against the dust, the guns out of the kitchen | 19 / 19 s (42 s) | the storm: all in one car |
| `st_08_birthday` | friends who prepare a birthday | wood, Mr. Brown, a ribbon, the Colonel's cards, coats, a dropped tray, lamps around the platform | 39 / 39 s (39 s) | the last poem is for two: the lamps lead the others away |
| `st_09_cotton_rows` | prisoners like Clyde | Aubrey's sack, a quarrel at the right moment, the corner of the yard; stones for the riders | 16 / 16 s (25 s) | the washroom is Clyde's alone, as a scene |
| `st_10_red_beans` | guests of the two families | the fire, coffee, Billie's camera; Clyde sits with his father | 22 / 22 s (56 s) | quiet |
| `st_11_christmas_boy` | W.D.'s and Clyde's companions | bottles for the shooting, lookout at the car and at the gin | 22 / 22 s (61 s) | six people at a widow's door are wrong: the others wait by the road with their hats off |
| `st_12_red_lamp` | half with Clyde, half with Bonnie | chapel, fog, a trash can | 19 / 19 s (23 s) | Clyde lies hit until Bonnie finds him, up to two minutes: he can only whistle |
| `st_13_full_pardon` | Buck's or Clyde's side | a fire, the ghost town; keep Mr. Tuttle under the cloth | 10 / 0 s (36 s) | Bonnie and Blanche on the steps: two people |
| `st_14_house_rules` | tenants who should not be here | block the stairs, listen beside the chief, curtains, dance | 10 / 10 s (13 s) |  |
| `st_15_the_cigar` | a lookout, then a guest at a picnic | count the doors, the bell at the front, the picnic | 31 / 31 s (31 s) | the pictures are Bonnie's; the last one shows everybody |
| `st_16_thirteenth_of_april` | everybody in the flat | rifles to the car, dishes with Blanche, bandages, the mouth of the cave | 0 / 0 s (22 s) |  |
| `st_17_developed` | Bonnie's helpers in town | the usher, the alley, the night editor, tomorrow's pages, the dock foreman | 10 / 10 s (25 s) | Opal's talk with Bonnie is long. Clyde may come along, although the scene has him wait at the gym |
| `st_18_undertaker` | passengers, in a second car if there are too many | food for Mr. Purvis | 24 / 24 s (43 s) | **small:** a drive full of talk. With three or more players it is the chapter with least to do |
| `st_19_wellington` | those who climbed out of the wreck | sand, water, the lamp, the window, a canteen | 19 / 19 s (27 s) |  |
| `st_20_burn_salve` | Bonnie: ill in bed. The others: nurses | spring water, wood, sitting with Bonnie; a trash can at the drugstore; branches off the track | 11 / 11 s (41 s) | **a compromise:** Bonnie may go along, or stay in bed for the length of the trip with three small things to do |
| `st_21_enid_armory` | soldiers of the crew | the corner, attention behind Clyde, the sentry, room in the car | 33 / 33 s (55 s) |  |
| `st_22_red_crown` | the other cabin | newspaper over the windows, the clerk, listening at the wall | 12 / 12 s (18 s) | the night watch is Clyde's alone and short |
| `st_23_dexfield_park` | the camp | bandages, rifles, the farmer's dog, a stone in the river, Blanche's hand | 12 / 12 s (46 s) | carrying Bonnie: one carries, the others cover |
| `st_24_cumies_birthday` | guests | a candle, coats against the wind, cake, the road; Clyde sits with his father | 11 / 11 s (38 s) | quiet |
| `st_24b_no_dogs` | passengers | listening in the ditch | 24 / 24 s (24 s) | **small:** the pedals and the wheel are for the two who are hit |
| `st_25_inner_tube` | the crew of the raid | tape, the fence, a stone, singing at the church door | 30 / 30 s (30 s) |  |
| `st_26_the_door` | the crew of the raid | lookout, stones, the horn, air for the trunk | 22 / 22 s (45 s) |  |
| `st_27_shares` | customers and robbers | a form, the door, the coin under the bench, lookouts; in the loud way the posts of the bank system | 18 / 18 s (36 s) | the fist fight is for one |
| `st_28_the_quiet_man` | those who lay the false trail | tracks, a lookout, footprints, a dead fire | 25 / 25 s (44 s) |  |
| `st_29_easter` | guests at a picnic | lettuce, the blanket | 13 / 13 s (36 s) | **quiet on purpose:** after the shots nobody has anything to do but leave |
| `st_30_mud` | the car's crew | boards under the wheels, the driver, plates at the church, the chief's wound | 24 / 24 s (80 s) | one decides about the roads, the others advise |
| `st_31_trails_end` | guests on the last evening | the gardener, dust on the paint, the fire, bread, dancing; Clyde sits with his father | 14 / 14 s (44 s) | quiet. The questions to the mothers belong to Bonnie and Clyde; the others are sent to the road |
| `st_32_black_lake` | visitors at the house | the ladder, the truck, the bed, the hotel, supper, the porch | 42 / 42 s (51 s) | the shelf is for two, the others cook |
| `st_33_sailes_road` | Bonnie and Clyde, and whoever comes along | the windows, the door, a last look at the street | 12 / 12 s (25 s) | **quiet on purpose:** no task in the car. With six players there are two cars, and the ambush means everybody |
| `st_34_the_wheel` | those who know the plan | the men on the porch, the coffin lid, the bend, under the beds | 0 / 0 s (20 s) |  |
| `st_35_sixteen_seconds` | those who know the plan | the window, good morning to everybody, the bend | 13 / 13 s (25 s) | the sixteen seconds are for one pair of hands. The story says that two escape; others are in it without a word about them |
| `st_36_red_beans_again` | mourners | a bowl, the back of the crowd | 12 / 12 s (29 s) | **quiet on purpose** |
| `st_37_two_cups` | Clyde in the garage; the others guests or help in the cafe | customers, cups, chairs, the wheel | 24 / 24 s (61 s) | years later: quiet |

The waits are a model: choices, games and single tasks in a row, on the road of the first answers. The number in parentheses adds the conversations, in which a friend is free to move but has nothing that must be done. Still for one alone: arm wrestling, fishing, shooting at bottles, pictures and starting a car. Smoking is not in: players have no such movement yet.

## Points and the real ground
`python3 tools/mission-places.py` works out every named point of missions, encounters, residents and collectibles as the game does and looks at walls, water, rails, slopes, yard things, ways on foot and cameras. Run it after `export-data`, and after houses, roads or `world_buildings_lots.py` have changed; `--write` first, when houses or tunnels have changed.
- `onGround` in `_story_kit.js` mends by rule, for every file that goes through `mission()` or `withCrew()`: a point a few steps from the middle of a house is inside it and no longer outside its nearest wall; mine and storm drain lie where the map has them. **Not covered:** `side_mystery.js` and `side_showbiz.js`, which use neither.
- A point further than 15 m from its house ("behind the Parkers' house, in the beans") is worked out again from the real house. Before that 175 of them lay 20 to 240 m from where the words put them.
- "On the road, 14 m past the door" (`R`, `RH`, `parked`) follows the real road past the real door (`ROADS` in `_ground.js`).
- **Cameras**: for each shot the tool goes from what is filmed back to the lens, as the game does, through houses, inner walls, furniture, yard things, trunks and hills. `--cameras`, on freshly exported data, looks for the smallest change that sees and writes `_cameras.js`; the kit applies it. Not looked at: whether somebody who speaks is outside the picture, and cars that the traffic parks.
- `--early` sorts by the order in which players come to the missions.
- A helper must keep `ref` ("front", "in", "back" of which house). Without it a point stays where the older town plan had the house.
- All seven cellars that the missions use are on the map now (houses with rooms below the ground floor); the points in them keep `level:'cellar'`.
- **A house that is no place on the map** goes by its id in `buildings.json`: `HOMES` in `tools/mission-places.py`, then `--write`, then `F`, `I`, `B` and `R` know it. `st_02` uses the house beside the Whitlocks', `st_04` Pierce Hardware.

## Who is in the picture
`python3 tools/mission-scenes.py` works out each shot of a scene as the camera of the game does (lens, wall behind it, eyes on the upper third) and says when a speaker is outside the frame, cut at the head or neck, smaller than a tenth of its height, seen from behind, or hidden by a wall, a person or a parked car of the mission, for people of 1.55 m and 1.90 m; and when the cameras of a talk between two change sides.
- Known faces without a mark used to stand wherever the player had stopped. `--write` gives them one, and moves cameras that miss the speaker: `_staging.js`, applied by the kit. A mark or a camera written in the mission wins; after changing one, delete its entry and run `--write --id=mission:stage`, then `export-data` again.
- `--sheet=mission:stage,...` draws every shot (houses as boxes, people as figures) into `docs/unreal/shots/art/scenes_*.jpg`.
- Players who sit in a car stay in it: such scenes are left out, and so are banks, *Showbiz* and *Mystery*. Not known: seated people, bystanders, the real furniture meshes.
- When a scene begins, `KeepParkingFree` takes ambient parked cars away around each lens and what it looks at. A car somebody has moved, damaged or sat in stays.

## Tasks done with E
`python3 tools/mission-hands.py` stands a person on every square of 20 cm around each thing that is used, taken or planted: is there a way in, a free line from the eyes, and does the key do this and not the door, the car or the stash beside it? `--words` lists objective, prompt and seconds of all of them for reading. Exit code 1 only for faults outside the banks, *Showbiz* and *Mystery*.
- `level:'top'` is the highest storey inside. `layer:'roof'` is the roof itself, and **nobody can get up there**: a player climbs 2.6 m, and fire escapes end below it.
- Something heavy, tied or dug takes 1.5 to 5 seconds of holding; talking, reading and handing over are one press.
- Second tasks and tasks for two find their stage by its first words, or better by `step:'key'` on the stage and `#key` in the table. One that finds nothing is dropped and reported by `lint-missions`; it no longer stops the mission from loading.
- Still open, contributor 2: `sm_mystery_glove`, `sm_mystery_short`, `sm_showbiz_carnival`, `sm_showbiz_hat`, `sm_showbiz_hour`, `sm_showbiz_other_side` (things on roofs), `sm_showbiz_box` (a ticket among the seats). `bk_grapevine` at the safe is reported because the vault door is locked in the plan: the way there depends on the robbery opening it.

## Side missions with friends
**Clear steps** (`_steps.js`, PLAYTEST 29): for a job, the objective in plain words with what, where and how, `help` for somebody who is stuck for 30 seconds, and `info` (`minutes`, `pays`) for its card. The left-hand text is the objective in the author's file; `lint-missions.mjs` fails when it finds nothing. Keys are written `{Interact}`. Steps without `help` get one by their kind (`HelpFor` in `BCMissionsView.cpp`).

The twenty that are offered first (without the banks and the two quiet nights for Clyde alone). Data only: `_two.js`. In each a friend can do something that leads to one line and one decision; it takes no time from the clock of the medals, which stands still during talk and choices. Read, not played.
| Mission | What only a friend can do | What you then agree on |
|---|---|---|
| `sm_driving_01` Tully's Shopping List | While the others see to the car, keep the bouncer at the door talking | The bouncer likes your friend. What now? Take the drink, and tip him two dollars / Leave in the middle of the joke |
| `sm_robbery_paste` Paste | Keep Mr. Fenn at the counter | One of you still has the wedding ring. It is brass. Give it to Sol for his window / Send it back to Mr. Fenn, with a piece of coal |
| `sm_dustbowl_lion` The Lion of Old Calico | Make friends with the lion; Somebody has to calm Duchess before the drive | Augusta gives you a cold chicken for the search. Duchess will follow whoever carries it. Keep the chicken for the lion / Eat the chicken. It is a long way |
| `sm_robbery_yoder` Please Rob Us Quietly | Keep the dust out while the others open the safe | Clem's hands are cold. What does he need? Loosen his collar, and give him water / Give him a sip of his own whiskey |
| `sm_moonshine_corn` The Broken Barrels | Get ready for the man with the axe | He limps, and he is carrying a heavy axe. Take the bell away before you follow him, so he does not get frightened / Leave the bell. It may ring again |
| `sm_people_burial` The Man at His Own Funeral | Keep the sheriff busy at the gate | Ennis is sitting beside you under a veil. What do you sing at his funeral? "Shall We Gather at the River" / "Bringing In the Sheaves", because it is short |
| `sm_bounty_dead_only` Five Thousand Dead | Stand in the soup line and listen | You both know why he asks. What do you tell the men in the line? "Don't take any work from him." / Nothing yet. He must not be warned |
| `sm_robbery_manna` Manna | Get the second fire ready; Walk around the dance hall and count the doors | The airplane is turning. The pilot is looking for one sign that nobody else would give. Wave a bedsheet, both of you / Lie down beside the cross, and make it longer |
| `sm_dustbowl_sins` The Book of Sins | Make a false confession of your own | They want two dollars, for a dog that never existed. Pay with two brass buttons / Pay two real dollars, so they feel safe |
| `sm_driving_02` Three O'Clock at Crane's | Look at the map with Hattie; Hold the crate | Two roads go north. Both of you are sure. Listen to the one with the map / Listen to the one at the wheel |
| `sm_law_alibi` Somewhere Else at the Time | Talk to the porters while the others talk to Mr. Sprague | The porter could lose his job if Sprague hears who said that. Write it down, without his name / Write it down with his name, because Opal needs a witness |
| `sm_driving_04` The Magpie | Only one of you can drive. Go into the crowd; Count the laps for the driver | A man in the crowd is holding out two dollars. The one who bets and the one who drives must both want it. Take the bet: two dollars on your friend / "I've seen my friend drive. Keep your money." |
| `sm_gang_ray_suit` An Unidentified Youth | Raymond wants to see himself from behind; Sit down behind one of the policemen | Raymond wants a purple lining. Nobody would see it, unless he ran. Purple. It is his suit / Gray. He will have to run |
| `sm_dustbowl_rain` The Rainmaker | Look into the professor's wagon; Count the balloons for the others | The professor has turned his back. The box is not locked. Open it. There is a sandwich inside / Leave it closed, and never find out |
| `sm_people_general_delivery` General Delivery | Play a game of checkers with Slats | One cup of coffee costs a nickel. You are two. Buy three cups: one for Luther / Share one cup, so he sees you do it |
| `sm_moonshine_jake` The Poisoned Ginger | Help the men in the camp; Ask the chemist for work, so he does not look at the others | Somebody has to tell the camp. The other one looks for the bottles. Say it loudly, to everybody at once / Say it quietly, from tent to tent, so nobody is ashamed |
| `sm_robbery_payday` Payday, Less Deductions | While the others hold him up, search his truck | Your friend has found four boxes of cigars under the seat. The miners were paid in paper. Pass them around to the miners / Count them as wages: one cigar, one day |
| `sm_bounty_bayou_keeps` What the Bayou Keeps | Prepare a second trail for the dogs; Push the benches against the door | The dogs have not eaten today. Nobody has told them what they are looking for. Leave your sandwiches on the second trail / Leave Mr. Tolbert's own hat there |
| `sm_law_costs` Fourteen Dollars and Costs | You are not a prisoner. Carry water to the men, and listen | Your friend is carrying sacks on the other side of the yard. How do you tell them? Whistle twice, and point at the office / Write it on the bottom of the water bucket |
| `sm_law_file` What They Have on You | Keep the policeman at the front door busy | The policeman has written down everything. Tomorrow it will lie in the file. Agree on the man with the wooden leg / "I was mistaken. It was only the wind." |

**Medals, alone and together**
| Medal | Alone | Together |
|---|---|---|
| time | possible: the road of the first answers takes 5 to 15 minutes, talk included, and talk does not count | easier: things to collect are shared |
| unseen | as written | harder with every pair of eyes that can be noticed; so every sneak among these twenty now has a post or a distraction, except those in which one person follows somebody |
| unhurt | as written | each for themselves; the common journal remembers it when one of you managed it |
| kill nobody | as written | one hothead spoils it for all, which is fair: it is the story of all |
| aim | was impossible for whoever solved it without a shot | *Please Rob Us Quietly*, *The Broken Barrels* and *What the Bayou Keeps* now ask for "Kill nobody" instead. It stays in *The Rainmaker*, where there are balloons to shoot |
| car | as written | the car driven last counts, also a friend's second car |

## Time and dates
No mission, stage, checkpoint or retry touches the clock or the calendar; `freezeTime` is ignored. Days pass by playing, waiting and resting only.
- `setup.hour`: the mission can begin within three hours either side. Otherwise the briefing names the hour, and accepting means waiting there. With others on the server all of them are asked (30 s), one no is enough. The very first scene begins at any hour.
- A chapter that is due at the wrong hour begins when all say "now" (then the time passes), or comes back when its hour has come.
- `stage.hour`: more than an hour away, the crew votes "Wait" or "Go on now". With other players busy elsewhere it goes on at once at the present hour. A retry does not ask again.
- `requires.afterDay`: the journal shows the opening day: chapters always, other work a month ahead.
- `requires.beforeDay` does not end work with Raymond, W.D., Buck or Blanche before the chapter in which they are lost: `IsStillHere` in `BCMissionsComponent.cpp`. New gang missions need the same id prefix or a new row.
- Beds in hideouts (`BCEconomy`): until morning, for a week, until there is news (`GetNextStoryDay`). Everybody has to lie down; the shortest rest anybody chose counts. It works only once the chapters have `requires.afterDay`.

## Server and network
The server decides everything; members' requests are checked for membership, distance, state and number of the question, and limited to 12 a second. No multicasts: phase, stage, members, markers, prompts, counters, timer, line, question, scene and result are replicated properties, so a late joiner has all of it. Lines carry their start time: one that is nearly over is not repeated.
Estimate per player: about 1.5 KB when a run begins, then below 150 bytes a second; a scene costs about 60 bytes per shot once. People and cars are replicated by their own modules.
Members in a scene cannot move or be hurt, and the law does not see them. Somebody further than 180 m keeps playing and only hears it.
Nothing is made until a player is within 230 m and there is ground under it. Heights come from the map data, so goals far away are right too. Leftovers go when nobody is within 90 m and nobody looks; a car a player drives stays theirs.

## Scenes
The shot data gives place, offset, travel and vertical angle. The camera is 24.89 x 14 mm film behind the nearest of twelve primes. Faces are filmed through a lens 1.6 times longer from further back, unless a wall is in the way. Aperture f/2 close to f/8 far, f/2.8 at most at night; focus on the eyes, pulled slowly. Hand-held movement grows in chases. A shot lasts as long as its lines. `grade`: sepia, newsreel, noir.

## Added to the content format
- `at` may carry `snap:'road'`, `side`, `layer`, `level`, `indoor`, `dy`. Without `loc`, `x` or `spawn` it is the anchor of an encounter plus `dx, dz`. A point inside a building, but not marked as inside, is moved out through the nearest wall.
- `say` of interact, hold_up, photograph, buy and plant is spoken when it is done.
- `chase.distance` below 60: get this close. From 60: they may not get further away.
- `follow.min` below 5: a guide, who waits. Otherwise a tail that may notice you.
- A minigame lost twice lets the story go on and sets `<mission>_lost_<game>`.
- An `optional` stage can be skipped by vote and never fails by time.
- `onFail`, `failGoto`: a lost stage books `onFail` instead of `onDone` and goes on at the label, or with the next stage. The checkpoint moves there. Everybody down still fails. An optional stage that runs out or is voted off counts as lost.
- **Meaning instead of metres.** `ref` is written by the helpers of `_story_kit.js` (front, back, in, way) and lets the game find the place in the real building or on the real road when the old point is close by. `mark:'work:teller'` names a marker of the building, `door:'back'` a door. Setup: `holds:[place]` keeps a place for the mission (open from 7 to 20 h, no other staff, no other robbery). Stages: `doors:{'place/back':'open|shut|locked|unlocked'}`, `move:{who:place}`, `cuts:place` (telephone line), `across:key` (this car is pulled over the road), `till:'text'` (the whole take lies in the drawers, and what the first is called).
- **Bank missions need none of these** (`FBCMissionDef::Understand`): people who work stand at the teller's place, "in, five metres back" is the safe, `lockpick` after a point behind the bank is its back door, "Cut the ... wire" cuts the line, a car left on a road and used there again is pulled across it.
- People with the same name in one mission are one person, also under another key. Whoever appears in a room with players comes in by the door. Whoever explains a safe or a door walks over to it.
- A `choice` with `timeLimit` and `failGoto`: no answer in time goes there.
- Trying again resets doors, drawers and sacks, unless the robbery was finished before the checkpoint.
- "Any crew" lines (third item of a line), `crew` text, `requires.cast`, `setup.limp`: `BCMissionCrew`. The server decides once per line, so all hear the same.
- Finishing a set of collectibles pays 6 dollars per piece to everybody and sets `set_<name>`.

## What does not exist yet
Every mission is meant to be playable to the end without these; the words then promise more than the screen shows. Sorted by missions gained. Counted by reading names and tasks, so a number may be off by one or two.
| Missing | Kind | Missions | Until then |
|---|---|---|---|
| Papers and small objects of their own: `registered_mail` stands for many things, about 60 other items have only a general shape | model | 30 and more | letter, book, box, bag, bottle |
| Henry Methvin | person | 8 | a passer-by |
| Raymond Hamilton | person | 7 | a passer-by |
| Dog that runs, sits and barks | animal | 7 | spoken of, not seen |
| Hay wagon with a team | model | 5 | `wagon` without horses |
| Carrying somebody: the clips `carry` and `carry_walk` exist, no code uses them in a rescue | code | 4 (37 have a rescue) | the person walks along |
| Hens; cattle | animals | 4; 4 | one hen to pick up; nothing |
| Camera on three legs; film projector | models | 3; 3 | a crate; nothing |
| Boat to sit in | vehicle | 3 | along the bank on foot |
| Horse with rider (`ride_horse` exists) | animal | 3 | a guard on foot |
| Mule to lead and ride | animal | 2 | a rope, and a walk |
| Coffin; piano to play; candle that burns down | models | 2 each | nothing |
| Aeroplane | vehicle | 2 | nothing |
| Fist fight as a game (`opts.brawl`) | code | 1 | arm wrestling |

## Tuning
Project Settings, BC Missions (`UBCMissionSettings`): all numbers above, encounter waits (5 to 11 minutes), stealth, line length. Pace of runaways, races and tails: `BCMissionRunStages.cpp`.

## Tests
1. `python3 unreal/BonnieClyde/Content/Python/bc/missions.py`, anywhere.
2. Automation `BC.Missions.Data`: one test per mission, no world needed.
3. Everything, headless, with every answer of every choice; exit code 1 on a problem, report in `Saved/MissionTest.json` (`missing` counts people who did not appear):
   `UnrealEditor-Cmd BonnieClyde.uproject /Game/Generated/Missions/L_MissionTest -game -nullrhi -nosound -unattended -BCMissionTest`, shorter with `-BCMissionFilter=st_01`. It finishes stages by command: it proves that data, spawns, branches and rewards work, not that a task can be done by hand.
4. **The whole story by its real conditions** (`BCStoryTest.cpp`): `unreal/BonnieClyde/Scripts/test_story.sh`; side missions `test_story.sh side`; some of them `test_story.sh sm_robbery_`; in a running game `BC.Story.Test <story|side|part of an id>`. It takes the first of `BC_World`, `BC_Grapevine` and `L_Grapevine` that has been built. Missions open in their order, each on its day, and both roads to the endings are played. Table of the kinds of steps, the first chapter step by step and how to read it: `story-test.md`. One line per stage: `yes`, `NO` with the reason, `HELP` for what the test cannot do, or `PLACE` when this map does not have the place, which is no fault. Each mission also fails once on purpose, and is saved and loaded once. A stage that does not work is finished by command and the story goes on; after a crash or a hang the test starts again behind that mission. All lines: `Saved/StoryTest.txt`.
   What it does not do: walk or drive the long ways, fight, play the lock and card games, empty drawers, buy at the till, shake off the law. `BC.Slice` has some of these.
5. By hand: `BC.Mission.List`, `BC.Mission.Start <id>`, `BC.Mission.Next <answer>`.
6. With 2 and 6 clients, `BC.Net 50 2` on both ends: vote with different answers; skip a scene with 3 of 6; join during a scene, a vote and a race; pull the plug on a member and return; everybody down, then retry; the leader leaves; drive the car of a finished mission away; save, load, continue at the checkpoint.

## Check when compiling
- `UCineCameraComponent::SetFilmback`, `SetLensSettings`, `SetFocusSettings`, `SetCurrentAperture`; `APlayerCameraManager::SetGameCameraCutThisFrame`.
- `EAutomationTestFlags` in `IMPLEMENT_COMPLEX_AUTOMATION_TEST` (an enum class in newer versions).
- Key type of `FJsonObject::Values`: read as `FString(*Pair.Key)`.
- `FStreamableManager::RequestAsyncLoad` with a delegate that carries a soft pointer.
- `IBCPlayerInterface::RequestCast` and `RequestSwitchCharacter` are called on the server and rely on server functions running at once there.
- `missions.py`: Geometry Script names in Python (`GeometryScript_Primitives`, `GeometryScript_NewAssetUtils`, `GeometryScript_AssetUtils`, `material_id`).

## Needs from others
- BCAI: looks for `clyde bonnie buck blanche wd_jones raymond henry_methvin hamer`; `CommandMove` must reach places on roofs, in cellars and tunnels, or give up.
- BCCharacter: clips `talk use pickup hands_up sit sleep dance cower crawl run die_back`.
- Art: a booth, sandbags, haystack, organ and lion cage worthy of close-ups. The script makes plain ones.

## Playing a finished mission again
Journal, "Play this again" (host only, `journal.replay`). `UBCOnlineServiceBase::StartReplay` saves the game and opens a copy of the save with a section `replay` in it, guests included. A world with that section is never written to disk. `UBCMissionsComponent::UpdateReplay` waits for the crew (45 s at most), forgets the flags that this mission itself sets, puts the calendar on its day and starts it. Nothing is paid or remembered. When it is over or given up, `EndReplay` opens the game itself again from the disk, and `TakeReplayMedals` adds the medals and the best time; the ending stays the one of the story.
If the host leaves in the middle, whoever takes over can finish the mission and is then told that the game itself is on the host's computer. Not compiled, not played. To test: alone; with a guest; giving up; leaving to the title page in the middle; money, date and flags before and after.

## Captain Teller, one line of story
Each mission stands alone, and each tells one thing that was not known before.
| Mission | New | How it is played |
|---|---|---|
| *Tully's Shopping List*, March 1932 | he takes envelopes every Tuesday; half of it goes to "H.W." | drive his round in his own car |
| *The Receipt Book*, October 1932 | forty dollars for each signature, "half to H.W." | cards, a safe, a flooded drain |
| *Two Cups of Flour*, November 1932 | "Half to H.W., Merchants Bank" | serve the line |
| *Whorls and Loops*, December 1932 | H.W. is Harlan Whitlock, and he denies knowing him | arrested in a towel |
| *The Man in the Storm Drain*, May 1933 | he is a debtor himself: five years of paying, and he owes more than at the start | barman for one glass, or a race of newspapers |
| *The Capture of Bonnie and Clyde*, September 1933 | even his fame is borrowed | his mistakes on the screen |
| *Inventory*, January 1934 | the debt makes him sell rifles | move while the hammers are loud |
| *Thirty Minutes to Daylight*, February 1934 | he cannot say no to Whitlock | sixty people and a fire |
| *The Dawn Run*, April 1934 | the end: it is Tuesday, he dips his lamps, and nobody comes out. Then a man comes for his envelope | the round of the first mission, backwards |

## Alike
`_alike.js` puts side missions that feel the same into groups. For one lived day after one is done, the others of its group say "Come back tomorrow." (`IsTooAlike`). Not in the small game, and forgotten when a game is loaded.

## When a scene turns
31 December 2026; read and worked out from the data, not compiled, not played.
- **Music.** `src/content/missions/_mood.js`, used by `tools/export-data.mjs`: when a calm conversation begins under the music of a chase or a gunfight, the export writes `music: null` there. It follows every branch. In the middle of the action it leaves the music alone. Authors need to do nothing. If the police are still after them, the game plays a chase by itself (`BCAudioMusic.cpp`).
- **Deaths.** The export sets `hush` on a scene in which somebody dies (a pose `die_...`, or `flash: 'gunshot'`). From then on, and as long as sad music plays, the run is hushed for a minute (`ABCMissionRun::HushUntil`, asked through `IBCMissionsInterface::IsHushed`). Within 60 m nobody greets, begs, preaches or chats, companions keep their chance words, advice on the screen goes away and new advice waits. Warnings, calls for help and orders are still heard. After the end of the mission the minute goes on for the people, but not for the advice on a guest's screen.
- **Friends' tasks** must be closed before a shot, a farewell, a silence or a chase: `lint-missions.mjs` stops there.
- **Deaths that are only told** (a letter, a newspaper, a telephone call): `TOLD` in `_mood.js` names the mission or meeting and the words of the line; the export sets `hush` there, too. It stops when nobody says those words anymore.
- **Killings in the street:** whoever is within 30 m and can see it makes no small talk for 20 seconds (`BCCrewVoice.cpp`, on `BC.Event.Combat.Death`; `UBCBrainComponent::Shock`). The rest of the town goes on.
- **Titles:** the card with a new date, and a next chapter that starts by itself, wait until the quiet is over (`BCUISubsystem.cpp`, `BCMissionsComponent.cpp`).

## Shots that have never been looked at with the right height
Until 31 December the game lost the height that the data gives the point looked at (`lookUp` in the mission files): the camera looked at the ground there. `UBCMissionCinema::LookPoint` keeps it now. These 37 shots therefore show something else than before. Nobody has seen them since: look at each once when its mission is played.
| Mission | Stage | Shots, with the height |
|---|---|---|
| `st_02_borrowed_pistol` | 0 | 1 (6 m) |
| `st_02_borrowed_pistol` | 16 | 2 (4 m) |
| `st_05_guitar_strings` | 15 | 1 (3 m) |
| `st_06_stringtown` | 0 | 1 (2 m) |
| `st_08_birthday` | 16 | 1 (4 m) |
| `st_09_cotton_rows` | 3 | 1 (2 m) |
| `st_11_christmas_boy` | 12 | 3 (1 m) |
| `st_13_full_pardon` | 11 | 1 (3 m) |
| `st_13_full_pardon` | 51 | 1 (4 m) |
| `st_14_house_rules` | 0 | 1 (4 m) |
| `st_14_house_rules` | 27 | 1 (4 m) |
| `st_15_the_cigar` | 21 | 2 (6 m) |
| `st_16_thirteenth_of_april` | 1 | 1 (3 m) |
| `st_17_developed` | 3 | 1 (5 m) |
| `st_18_undertaker` | 30 | 1 (3 m) |
| `st_19_wellington` | 2 | 3 (1 m) |
| `st_21_enid_armory` | 23 | 1 (3 m) |
| `st_22_red_crown` | 0 | 1 (2 m) |
| `st_22_red_crown` | 27 | 1 (1 m) |
| `st_23_dexfield_park` | 44 | 2 (5 m) |
| `st_25_inner_tube` | 14 | 1 (3 m) |
| `st_26_the_door` | 3 | 2 (1 m) |
| `st_28_the_quiet_man` | 0 | 1 (5 m) |
| `st_29_easter` | 23 | 1 (1 m) |
| `st_30_mud` | 0 | 1 (3 m) |
| `st_30_mud` | 8 | 1 (2 m) |
| `st_32_black_lake` | 0 | 1 (2 m) |
| `st_32_black_lake` | 16 | 1 (3 m) |
| `st_32_black_lake` | 126 | 1 (2 m) |
| `st_33_sailes_road` | 0 | 1 (2 m) |
| `st_33_sailes_road` | 65 | 3 (16 m) |
| `st_33_sailes_road` | 66 | 1 (30 m) |
| `st_33_sailes_road` | 109 | 2 (4 m) |
| `st_34_the_wheel` | 0 | 1 (2 m) |
| `st_35_sixteen_seconds` | 40 | 2 (16 m) |
| `st_35_sixteen_seconds` | 41 | 1 (30 m) |
| `st_37_two_cups` | 14 | 2 (2 m) |
