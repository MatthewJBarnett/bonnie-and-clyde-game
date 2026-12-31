# After the night: the first ten chapters, read again
31 December 2026, `st_01` to `st_10` with everything added in the last hours: `_friends.js`, being late, the reasons for failing, the card of the two years, `side_nights.js`. Read in text and code, not played. **Mended since then:** 1 to 3 and 7 to 21 by the adviser, 4 to 6 by the mission director; 22 stays, it is recorded. "Recorded" means that the line exists as audio and stays.

**In short:** it still tells one story in one voice. Nobody was found who knows something too early. The new texts are plain and do not sound different from the recorded ones. What is wrong is mostly in the seams: a place used twice, a task that stays open too long, a person who is not there.

## Wrong: the story contradicts itself
| | Place | Fault | Proposal |
|---|---|---|---|
| 1 | `st_05b_no_bill`, "Lead Clyde to the back door" | It has `arriveLate` and `onFail`. After 50 seconds the screen says "You're late, but you can keep going.", Clyde reaches the door, and then the policeman sees his hat in the bean field and Bonnie has to fetch him from there | Take `arriveLate:true` away. Then being late ends the task, as `onFail` was meant |
| 2 | `st_10_red_beans`, friend's task "Keep the fire going" | Its second step is "Bring Cumie a cup of coffee". Cumie is not at Sharecropper Row in this chapter. She was made at the gas station, and the marker points there | `['emma','Bring Emma a cup of coffee',1]` and `like('emma_parker')`. Or bring Cumie to the supper: then she needs a place in the scene |
| 3 | `st_04_mule_escape`, the choice at the ditch | "Go with the woman, and hope Clyde sees it from the field". If Bonnie was seen in the ditch, the deacon's wife never came, and there is no woman | "Stand up with your hands raised, and hope Clyde sees it from the field" |
| 4 | `st_04` and `st_05`, both at `grapevine_store` | On 19 April it is a hardware store whose owner is away, and the town hunts Clyde from its door. Eleven days later the same house is the store of Mr. and Mrs. Priddy, who live upstairs and know nothing of it | Give the hardware store of `st_04` another house in Grapevine. All spoken lines can stay |
| 5 | `st_01` and `st_02`, both at `dallas_mansion` | The house from which Bonnie steals the pistol is the house to which she brought the car back. Nobody notices, and the man on the porch is now "the owner who works at night" | Another house on Swiss Avenue for `st_02`. Until then the objective can say: "Follow Clyde's map to the house on Swiss Avenue. You have seen this street before" |
| 6 | `st_01`, a friend who plays Clyde | Clyde is a stranger until the evening. But his player wipes tables at Marco's and brings wood to Nell's stove, and then Bonnie asks, "Are you Nell's cousin?" | Tasks with `who:'clyde'` elsewhere: "You do not know Bonnie yet. Help your father at the gas station". The tasks at Marco's and Nell's for everybody but Clyde; that needs a small rule in the code |

## Tasks that break the mood
| | Place | Fault | Proposal |
|---|---|---|---|
| 7 | `st_01`, "Bring wood from behind the store" | No entry closes it. It can stay on the screen while Bonnie meets Clyde, during the drive, the police car and the talk on the cement works | Add `['Go for a drive']` to `_friends.js` |
| 8 | `st_05`, "Scrub the inside of the car", "Scrub the back seat" | Nobody bled in the car, so it hints at something that did not happen. It also stays open while Cumie says "That poor woman" | "Wipe the steering wheel and the doors", and close the task before the last scene |
| 9 | `st_10`, "Go and stand between the families and the trees" | Stays open during the good-bye | Add `['It is time to leave']` |
| 10 | `st_02`, task for Clyde: "Get ready for tonight, or go along with Bonnie: only the scenes show you behind bars" | Explains the machinery in the middle of a sad chapter | "You are in jail. Get ready for tonight". What else is possible belongs in the help |
| 11 | `sm_gang_wheel`, from 1 May 1932 | Mr. Priddy was shot on 30 April. The next evening Tully, who has just crushed the pistols, offers a robbery, and Clyde talks comically to an empty seat | `afterDay:75`, the middle of May. The mission itself is good, and it is sad enough by then |

## Said or done twice
| | Place | Fault | Proposal |
|---|---|---|---|
| 12 | The card before `st_03` (`TellNewDate` in `BCUISubsystem.cpp`) | "Two years later. Clyde came home from prison four weeks ago." Then the description says "Two years later Clyde has been let out of prison early", and Cumie's first line is "You've been home for four weeks" (recorded) | The card: "Two years later". The description: "Clyde has been let out of prison early. He wants to earn an honest living, but Captain Teller will not leave him alone." |
| 13 | `st_05b`, friend's task "Bring a glass to the policeman at the road as well" | This is `post_b`, the same man to whom Bonnie brings a glass right afterwards. He then says, "I shouldn't take anything from you" (recorded) | "Bring a glass to Mr. Lusby, the neighbor", with a place at his fence |
| 14 | `st_01`, "Give the old man there a roll" | A second hungry man behind the cafe, while Bonnie serves the hungry man inside. The first one loses weight, and he is the one who comes back in `st_05` | "Carry out the garbage, and sweep the step behind the cafe" |

## Small
| | Place | Fault | Proposal |
|---|---|---|---|
| 15 | `st_05`, starts at 18:30 | Mr. Priddy says "Good afternoon", and later his wife says "this afternoon" (both recorded) | `hour:16.5` |
| 16 | `st_02`, "Drive back to the jail before visiting time ends" | Bonnie then says, "I walked here in the rain" (recorded) | "Go back to the jail before visiting time ends" |
| 17 | `st_02`, newspaper | They "drove past the same policeman three times and waved". Whoever walks away met him less often | "On the night of the escape they drove in a circle and waved to a policeman" |
| 18 | `st_07`, "Bring the guns out of the kitchen" | The step says "Hide the guns under the flour sacks", so they stay in the kitchen | "Hide the guns in the kitchen, so the deputy does not see them" |
| 19 | `st_07`, "Stop the dust that comes in under the door" | The dust storm only comes later, and the deputy announces it | "Keep the flies away from the cream", prompt "Put a cloth over the cream" |
| 20 | `st_08`, "Draw the policeman away from the door" | Mr. Teasdale is the hotel's detective. The police have not come yet | "Draw the hotel detective away from the door" |
| 21 | `st_09`, description: "Tonight he does." | The chapter begins at five in the morning | "Now he does." |
| 22 | `st_08`, hotel photographer: "in the newspaper on Saturday" (recorded) | Today is Saturday | Leave it. If he is ever recorded again: "next Saturday" |

## Looked at and good
- The reasons for failing are short, name what happened, and blame nobody. "Nobody was supposed to die." fits Mr. Aldous and the deputy.
- Mrs. Priddy's ribbon and her grandchildren (`st_05`) are no joke: they make the evening worse. Keep them. The same is true of "Hold Emma's hand".
- Nothing to do for friends beside the shot at the Priddys', and nothing while Clyde and Raymond talk after Stringtown. Leave that empty.
- The letter, the shoes and the window on the third floor agree with "I haven't heard one word from Clyde" and "I went to the jail three times".
- The Colonel's cards and the dropped tray (`st_08`) are funny in a funny part. The minute for Deputy Cobb has no task beside it.

## st_11 to st_20
Read in the same way on 31 December. Still one story in one voice, and nobody knows too much. Mended in the same hour, unless it says otherwise.

| | Place | Fault | Now |
|---|---|---|---|
| 23 | `st_18`, description | "In Ruston, Louisiana, you steal one": the chapter plays in Gibsland, Mr. Purvis is from Gibsland, and so says the newspaper | "In Gibsland, Louisiana" |
| 24 | `st_12`, task for Clyde in the fog | "You are hit and lying in the fog." He is not hit: nobody speaks of a wound, and one medal is for coming out unhurt | "You are lying in the fog, and Bonnie does not know where" |
| 25 | `st_19`, tasks of a friend who plays Bonnie | She is told to throw sand on the acid "so the others can reach her", to fetch water for her own bed and to hold the lamp over her own leg | Not for Bonnie, by the new rule `not`. She has two quiet tasks of her own |
| 26 | `st_20`, tasks for Bonnie, twice | "Stay in bed, or go along: only the scenes show your leg": machinery in the saddest chapter | "You are the one who is sick. Stay in bed" |
| 27 | `st_11`, task at the dead man's house | "Six people at that door would frighten them", also when there are two | "So many people at that door would frighten them" |
| 28 | `st_11`, "Stand at the road and look out for cars" | Stays open while Bonnie says that W.D. has cried himself to sleep. That scene ends the chapter | Left: a watch asks for nothing |
| 29 | `st_18`, "Give him half of your sandwich" | Nothing closes it: it stays after Mr. Purvis has been let out | Closed at the policeman with the lantern |
| 30 | `st_13`, "Leave the two women alone" | A friend who plays Blanche is told that, too | Not for Blanche |
| 31 | `st_16`, "Wash the supper dishes with Blanche" | It is a quarter to four in the afternoon, and Blanche herself could be asked | "Dry the dishes for Blanche", not for Blanche |
| 32 | `st_17`, "Correct the spelling of \"Barrow\"" | A joke while Bonnie says that she will not be alive in ten years | "Read the last page" |
| 33 | `st_17`, objectives | "cinema" is British | "movie theater", "theater". The usher's recorded line keeps the word |

**Good, and to be left alone:** the baby's rattle and the neighbors with their hats off (`st_11`); nothing to do for friends beside the Hollisters' daughter (`st_19`) and beside the talk about Marshal Samms (`st_20`); Mr. Tuttle under his cloth, the beer and the ring (`st_13` to `st_15`) are funny in the only happy weeks, and `st_16` is harder for it.

## st_21 to st_37 and the endings
Read on 31 December. The voice holds to the last page, and the two roads to the end do not hint at each other. Both endings are as they were: no word of them was changed. All points are mended unless it says otherwise.

| | Place | Fault | Now |
|---|---|---|---|
| 34 | `st_29`, "Spread the blanket for the picnic" | Stays on the screen while the two patrolmen are shot | Closed when Clyde goes to sleep |
| 35 | `st_30`, "Stay with the truck driver, and be friendly" | Stays while Constable Abbott is shot. The same in `st_16` with the dishes, in `st_23` with Blanche's hand, in `st_14` with the curtains | Closed before each |
| 36 | `st_21`, "Count the guns with Blanche" | Blanche stays at the airfield: the marker points 440 m back. A friend may also be playing her | "Count the guns in the car" |
| 37 | `st_23`, "Blanche cannot see. Take her by the hand" | Also shown to the friend who plays Blanche | Not for Blanche |
| 38 | `st_23`, "Look for berries for the children of the farm" | At four in the morning, in the dark, while Buck is dying | "Keep the fire small, so nobody sees it" |
| 39 | `st_22` | "Bonnie cannot walk", and Clyde says that she cannot even sit up (recorded). Then she walks across to the store | "Bonnie can hardly walk"; "she wants to fetch them herself" |
| 40 | `st_22`, "Pay for the rooms" | Blanche has just paid for them | "Pay for the five suppers", in small coins |
| 41 | `st_24`, "Put out the fire" | There is no fire at the cotton gin | "Put the plates in the car" |
| 42 | `st_30`, "Clean the wound" | Bonnie has cleaned it a minute before (recorded) | "Bring him a cup of coffee" |
| 43 | `st_31`, Clyde sits with his father twice, and Billie dances twice | The first dance is before there is music | He walks to the road; "Ask Billie how she is" |
| 44 | `st_32`, a friend who plays Clyde | He sits in the cafe while Odessa asks Bonnie to tell Clyde | He is across the street and buys the screws |
| 45 | `st_32`, "Sweep the porch" | Stays while somebody stands on it | Closed |
| 46 | `st_35`, starts at half past six | "Before it gets light": the sun has been up for an hour, and later a policeman says that it is dark (recorded) | Three o'clock. Not played: whether the clock then fits the later scenes has to be seen |
| 47 | `st_37`, "Lock the door" | Clyde is just coming in, and it is morning | "Put the chairs in their places" |
| 48 | Objectives and names in all chapters | "recognise", "number plates", "Travelling", "shop assistant" | American. Recorded lines keep their spelling |

## The twenty side missions with friends' tasks
Read in `_two.js`; the missions themselves had been read before. No friend is sent to somebody who is not there. Five questions counted the players as two ("You both know", "You are two"), although six can be there: reworded. Two spoken lines do the same, "You two have hymn books" and "One of you says left, and the other one says right". They are on the list for recording and were left: the first should become "You have hymn books" before anybody records it.

## The next forty side missions
Read on 31 December in the order in which a player meets them, `sm_gang_letter` to `sm_gang_wd_thursday`, 46 in all. They already speak in one plain voice. Every stage with a clock says why it failed. No structure was changed.

| | Place | Fault | Now |
|---|---|---|---|
| 49 | `sm_robbery_express`, blurb and Opal | "Tomorrow the President closes all the banks", at seven in the evening on 5 March 1933: the order was not signed until that night | "People say that the new President is about to close every bank" |
| 50 | `sm_moonshine_hearse`, epilogue | A joke about a wreath on the grave of a man who never lived, directly after the widow's farewell. And there is no such grave | "Katya Novak never let anybody fire the cannon again." |
| 51 | `sm_bounty_nobody_down_there`, newspaper | The Chief who "shouted into the mine" is a joke, and Cobb Harbin may be lying dead there | The joke is gone |
| 52 | `sm_bounty_blue_cypress`, newspaper | Rafferty "had left in a hurry", also when the players have shot him | Only that he owned the liquor |
| 53 | Bank jobs, after an answer | "Keep it going" and "That went badly" do not say what happened, and the second stands beside a boy whose father was killed | "That was the right answer. Go on" and "That was the wrong answer. Listen" |
| 54 | `bk_kilgore` | "Get the drop on them" | "Point your guns at them" |
| 55 | `bk_dallas` | "Take the lobby before the guards know it is taken"; "Feed the stove" | "Get control of the lobby before the guards notice you"; "Burn the papers in the stove" |
| 56 | `sm_dustbowl_serum`, Doc Finch | "The ice lasts about four minutes": the game's clock, not a doctor | "Not long. The engine makes the car warm." The clock is on the screen |
| 57 | `sm_people_cellar`, epilogue | "One more person came out of that cellar than went into it": a riddle for a neat ending | "Mary Tandy has the picture. She shows it to everybody who visits her." |

## The last side missions
The 53 that nobody had read as a reader, read on 31 December. One voice; every failure has a reason; nobody knows the future. Mended:

| | Place | Fault | Now |
|---|---|---|---|
| 58 | `sm_gang_third_july`, epilogue | Repeats the last line of the talk word for word | "Eddie Poole has his piano again." |
| 59 | `sm_moonshine_drain`, epilogue | A hole in Marco's wall, which nobody could break | He still listens at the wall in the evening |
| 60 | `sm_people_strike`, Chief Maddox, 11 April 1933 | "Your photograph is hanging at the front door": the pictures were found on 13 April | "My men are at the front door" |
| 61 | `sm_people_masks`, newspaper | Whitlock's silver spoons are missing, which nobody took | An account book is missing |
| 62 | `sm_dustbowl_forty`, newspaper | "A letter he was carrying has now been delivered": there is no letter | Gone |
| 63 | `sm_driving_11`, Moses Tate | "It comes to one barbershop" | "It comes to the price of a barbershop" |

**For contributor 2, only listed, nothing changed** (`side_banks.js`, `side_mystery.js`, `side_showbiz.js`):
- `sm_showbiz_hat`: Joe Delk is to be executed at Eastham. All executions in Texas took place at Huntsville.
- `sm_mystery_aboard`, 25 March 1933: Crewe says "these people are wanted in six states". That is too early, and he could hardly know them by sight before the Joplin pictures.
- `sm_showbiz_hour`, April 1933: the writer's first ending is the ambush of May 1934, almost exactly. She may guess it, but it reads as if she knew.
- `sm_mystery_short` and `sm_robbery_express` both have a Mr. Loomis.
- `side_banks.js`: points 53 to 55 above were changed there and have been taken back, because the file is contributor 2's. The new words are a proposal: `docs/unreal/side-banks-words.patch`.

## What the world says about the player
Read on 31 December: newspapers (`src/content/news`), gossip, later headlines, letters and posters (`src/content/legend`), Hamer's notebook, and the forms for papers, radio and gossip in `BCLifePress.cpp` and `BCLifeTalk.cpp`. The radio files themselves say nothing about the player's deeds; the announcer reads the forms.

The rule now: the first report says only what the deed itself proves: what, where, when, how much, whom, and who was recognized. Whatever else stands there is opinion, or something said by somebody who has a reason. Exaggeration belongs to gossip and to the later headlines, where the paper names whoever claims it.

| | Place | Fault | Now |
|---|---|---|---|
| 64 | Escapes: Dispatch, Courier, C++ form | Nine police cars, forty officers, two fenders and a mailbox: three stories of one chase | No numbers |
| 65 | Escape in the Argus | "To the Kansas line", also for a chase in Dallas | Only for Joplin |
| 66 | Freed hostages: Dispatch, Argus, Messenger, C++ form | A dollar for the bus, sandwiches, a fast drive: none of it happened | Home, and unhurt |
| 67 | Gifts: Dispatch, Courier, Pick and Lamp, C++ form | An envelope, a towel at the barber's, a hat: one gift, three ways. Rent, coal and sick fund at once | Given, and nobody will say by whom. What the money was for is not told |
| 68 | Killings: "shot dead", "gunshot wounds" | Also after a fire or a fist | "Killed" |
| 69 | Bank robberies: Argus, C++ form | "No one hurt", also when somebody was | Gone |
| 70 | Bank robberies: "faces from photographs" | Before the Joplin pictures, for everybody | A description, compared with the files |
| 71 | Messenger, bank | Nineteen men fired, the depot was hit; the postmistress buys stamps in the bank | The men keep their guns by the door; Mr. Lemoine asks for patience |
| 72 | Mugging: Argus, Pick and Lamp | A traveler; a miner on a Friday, whatever the day and the victim | The victim as he, she or they were |
| 73 | Burned mortgages | "In the stove", though they burn in the street in Boise City; and Horace Pell, who is the auctioneer, saves his farm | Burned; "a farmer" |
| 74 | Stores | An owner's mother of eighty-one, a guard with a shotgun, people on the floor: nobody saw them | Gone |
| 75 | Arrests | A chase of four miles; Chief Maddox's lock, also in other towns | Gone; only for Joplin |
| 76 | `plai_shut` | "Closed for good", then it opens again | "Has closed" |
| 77 | Later headlines on hostages, gifts, a ditch, a dog, a melon grower | Told by the paper as facts | Told by somebody, and somebody else denies it |
| 78 | Gossip | "I was standing in line" after a robbery at night; "It wasn't in the newspaper", though it was; every hostage is a man | Outside the bank; "I read"; he, she or they |
| 79 | Hamer's notebook | "Eighty miles away", "four counties": numbers that nobody counted | "Far away", "other counties" |

## What a new player reads before any mission
Read on 31 December in the order in which it comes, as somebody who has never played such a game: title, new game, who can join, choice of character, first hints, settings, keys, prompts, death, arrest, failure, connection, friends, map, journal, shop, garage, pockets. Most of it is clear. Neither "heat" nor "legend", "slice" or "beat" is ever shown. All changes are words in C++; not compiled.

| | Place | Fault | Now |
|---|---|---|---|
| 80 | Who can join | "People I give the code to" at the start, "People with the code" later | "People with the code" |
| 81 | A new host | Does not say what a host is | "The game now runs on your computer" |
| 82 | Playing something again | "Mission" here, "job", "chapter" and "story" everywhere else | "While you replay something" |
| 83 | After too long on the ground | "You died. A doctor nearby will patch you up." | "You passed out. A doctor nearby will treat you." |
| 84 | Ammunition | Bullets, cartridges, rounds and ammunition for one thing | Ammunition |
| 85 | Weapons | Tear gas, grenade or bomb; Bowie or hunting knife; ash or baseball bat; petrol | The names in `items.json` |
| 86 | Garage, pump | "She is full", "It is clean", "It stands outside" | "The tank is full", "The car is clean", "The car is outside" |
| 87 | Plan of a robbery | "The wire", "of the take", "Leave it here for the switch", "Say you're in first" | "The telephone", "of the money", "to change cars later", "First choose Count me in" |
| 88 | Locomotive | "Open the regulator" | "Speed up" |
| 89 | Cards, dice, wires, race | "stands pat", "makes it", "gets up lighter", "craps", "She catches", "is in" | Plain words |
| 90 | Jail | "The corridor again", "It comes along the floor in a sock", "The turnkey" | Who does what, and what it is good for |
| 91 | Hamer | "The Governor has called in an old Ranger. He works alone": the prison system hired him, and he did not work alone | Texas has hired him; what he does, so that one can act on it |
| 92 | British words | tyres, licence, travelling, grey, armoury, favour, turn round, railway | American |

**For contributor 2, only listed:** the characters' own texts (`src/systems/cast/roster.js`), the first thing a new player reads about each person.
- "Floor It: A burst of speed and grip in any car": better "Any car you drive is faster and holds the road better for 8 seconds". The same for the others: say what it does and for how long.
- Blanche: "within 150 m". Everywhere else the game counts in yards.
- Idioms: "Soaks up punishment", "cannot take a beating", "short of stature and shorter of temper", "before the clock is a problem", "The people's outlaw".
- Bonnie: "she made sure of the photographs". The film was left behind in Joplin and printed against her will.

**More than words, changed by the reader of the C++:** the camera showed meters and shows feet now, the fishing line shows yards.

## What the lint now looks for
`node tools/lint-missions.mjs` stops at a second task that
- is still open when a scene with a shot begins (a watch may stay),
- sends a friend to Bonnie, Clyde, Buck or Blanche without `not` or `who`: a friend may be playing them,
- is meant for one of them and speaks of the same one as somebody else,
- points at a person who was last seen more than 300 m away,
- speaks about "only the scenes", or counts the people.
It knows places from the data only: it cannot see whether a task is silly or sad.
