# Tonight's order

**Before the branch `play` is made (the owner's update):** it is the state the other Mac has tested, PLUS the two files `Update and Play.command` and `Play Grapevine.command` of the newest `next` on top (the older ones can stop programs that are not ours), PLUS nothing else that has not been tested. Then send the owner `tools/first-update/Get the game.zip`. Not before the state has passed there and the reading for Unreal 5.9 is done.

## Until noon in Hawaii (22:00 UTC, 31 December)
Matthew, 01:17: "Keep working at least until noon today (in ~11 hours). I want to wake up to something pretty good."
**Pretty good means: a small Grapevine that one starts with a double click, in which walking, shooting, driving, the bank, a store and the street feel right. Not more things: fewer faults.** At every moment there is one newest version that is known to run; a new one replaces it only when it is better.

| Hawaii | UTC | |
|---|---|---|
| 02:00 | 12:00 | `next-app-1` closes. Compile, import, checks by real key presses, pictures |
| about 05:00 | 15:00 | `next-app-2`: only what the first one showed to be broken, worst first |
| about 08:00 | 18:00 | `next-app-3`: the same, plus looks that are proved by pictures (people, coats, fire, intro) |
| 10:00 | 20:00 | Last closing. After it only faults that stop somebody from playing |
| 11:30 | 21:30 | The best version that passed stands ready for both, `docs/MORNING.md` says honestly what was seen and what was not |

The times move with the compiler; the order does not. After each version: look at the pictures first, then choose the ten worst things a player would meet, one owner each. Nothing new is begun after 08:00.

Matthew, 31 December 2026, 00:24 in Hawaii: "I will need the swarm to work all night de-sloppifying everything. That's a top priority after you fix the bugs that I've already mentioned."

**First** the open points of `PLAYTEST.md`, section 1. **Then**, all night, everything in Grapevine that is sloppy. No new features, missions, places or models. When in doubt, take it out.

## The test for everything, above all other rules
Matthew: "Playing the game should feel extremely simple and intuitive in general, at basically every point."
**Whoever has to stop and think what to press, where to go or what is going on: it is too complicated. Make it simpler or take it out.** For walking, driving, shooting, shops, police, menus, friends, not only for jobs. Ask at every point:
1. Would somebody who has played GTA do the right thing here without reading? If not, make it work the way they would try first.
2. Does one key do it? Two keys at the same time, holding and choosing, timing: only for shooting and driving.
3. Is there more than one choice on the screen? Then the one most people want is the first, and E takes it.
4. If somebody does the wrong thing, does the game help or punish? It helps.
5. Can it be left out and nobody misses it? Then leave it out.

## What sloppy means
1. **Broken**: does nothing, does it half, does it only the first time, stays when it should go.
2. **Without a reason**: nobody can see why it is here, why now, why me.
3. **Unclear**: a player has to guess what it is, what to press, what happened, what to do next.
4. **Janky**: jumps, slides, floats, pops, flickers, goes through things, cuts off, comes late, is too loud or too often.
5. **Generic**: could stand in any game: filler lines, names, signs, rooms with the same things in the same order, people who all do the same.
6. **Half finished**: a box, a grey thing, an empty room, a button for later, a text for programmers.
7. **Too much**: two ways for one thing, five numbers where one is enough, a rule nobody needs.

## How
- Take the ten things a player meets most often in your part, one after the other: walk to it, look, press, wait 20 seconds, leave, come back. By code and data, frame by frame. Worst first.
- For each: mend it in the simplest way, or take it out. One line in the table below: what a player saw, what they see now, how a person can check it in ten seconds.
- **"Mended" is written only for what has been compiled and seen. Until then it is "changed".** Our tests said yes to a HUD that was never painted.
- Small steps: lint after each, never leave a file half done for longer than a few minutes, others compile from it.
- Two of us in one file: ask first.
- What people liked stays as it is (list in `PLAYTEST.md`).
- When your ten are done: the next ten, then swap parts with somebody and be the stranger in theirs.

## Clear like GTA, not with more words
Matthew: "Everything just needs to be clearer: how to do the missions, how to initiate them, what to do on the missions, what's happening, etc. Don't make instructions wordy or have a lot of text. [...] it should have GTA-level clarity [...] Nothing needs to be long sentences or elaborations." This overrides the long sentences that were asked for earlier tonight.
- **The picture says it, the words only name it.** Mark at the place, line on the map, button at the thing, light on what matters. If a sentence has to explain where or how, the mark or the button is wrong: mend that.
- **Goal: two to six words, verb first, the thing in yellow.** "Go to the **bank**." "Take the **money**." "Lose the **police**." "Get back in the **car**." One goal at a time. It comes, stands for five seconds in the middle below, then small under the map.
- **Button: one to three words.** "E Talk". "Hold E Cut wire". The goal never names a key.
- **Help box, top left: at most ten words, once in a game, only for something new.** "Hold right click to aim." No second sentences.
- **Failed: at most six words.** "The guard died." "You left Knuckles behind." Then: Try again.
- **Beginning a mission: walk into the mark, press E, it begins.** No page to read first. At most the name for three seconds, as a title.
- **People explain in talk, not the screen.** What Knuckles Doyle says is why; the goal says what.
- **Done: name of the mission, money, two seconds.**
- Nobody reads while running, driving or shooting: then nothing new appears except the goal.

## Nothing goes through anything
Matthew: "make sure nothing clips through anything". Measured, not looked for: a script puts the real models together as the game does and says how many centimetres go through; more than 1 cm where one can see it is a fault.
- **Bodies** (aa184a9a003cd1fff): hands and arms through coat, belt, skirt; hat through head or roof; gun through leg, coat, door; coat through legs when sitting and running; feet through floor and stairs; two people who talk, pass each other, are held, are helped up.
- **Houses and things** (ab5751479068bf2e0): furniture in walls and in each other, goods through shelves, signs and awnings through poles and roofs, doors through furniture, plants through walls and roads, people at their places in counter, chair or bed.
- **Cars** (contributor 2's cloud agent): people through seat, wheel, roof, door; wheels through fenders and road; parked cars in each other, in kerbs, posts and houses; what is carried in the back.
- **Camera** (aa184a9a003cd1fff): never inside of a wall, head, hat, car or tree; goes nearer or lets the thing fade.

## Scenes
Every scene shows at once who speaks and what it is about: faces lit and free, both in the picture, nobody walks through, all loaded and standing still before the picture opens. Three shots are better than ten. Judged from pictures, not from numbers. The intro is being made anew as the measure for all.

## Who
| Part | Agent |
|---|---|
| Screen, menus, prompts, sizes | ad8c4d5e67325b8dd |
| Jobs: finding, doing, failing, being paid | a021b1fdc253d1a2b |
| Talking: all five kinds | a7b51de2c09558adb |
| Words, signs, what is said by chance | a2f86df4a751b97c2 |
| Bodies: walking, hands, doors, cars from inside | aa184a9a003cd1fff |
| Houses, rooms, lamps, street | ab5751479068bf2e0 |
| Picture: popping, light, materials | a477e4c9812f96cc5 |
| Faces and clothes of the townspeople | a5c13ae9f740a18ec |
| What does nothing and says nothing; whatever waits for ever | a286db6b6f020ba5e |
| Police, being hunted, arrest, cell | a286db6b6f020ba5e |
| Does it make sense; reads all states before they are compiled | a04f9c63fa39e51b8 |
| Driving, cars, how they feel and sound | contributor 2's cloud agent |
| Compiling, playing by the keyboard, pictures | contributor 2's local agent |

## Changed tonight
| What a player saw | What they see now | Check in ten seconds | State |
|---|---|---|---|
| Picture: Ground: heaps of yellow autumn leaves on Main Street in May (`app1_street_noon.jpg`); blurred blotches instead of ruts | No fallen leaves in the streets of towns, only straw. Ruts and sharpness were changed before tonight | Look down in front of the store | changed |
| Picture: Front of the store and all wood of the houses: posts, door jambs, table legs with the grain across, like piles of slices (hitching rail in `app1_street_sunset.jpg`, opening in `app1_bank_inside.jpg`) | The grain runs along every board and post | Stand before a porch post | changed |
| Picture: Bank from across the street and at the door: at night a green flare, the front nearly white, pale dashes between bricks | Lamps a sixth as bright, side walls keep their bricks | 22:00, opposite the bank | changed before tonight; cause of the dashes inferred |
| Picture: Counter: bald patches on the panels, stains and spots on walls and ceiling, marble without joints | Beadboard with a rail, quiet plaster, slabs with joints | Stand at the counter | changed before tonight |
| Picture: Teller and Knuckles Doyle at 1.5 m, talking: teeth like a comb, jacket and waistcoat like a balloon, collar off the neck; skin, eyes, hat good | Told to the makers of the faces. Blender, not the game: `shots/art/close_1.jpg` | Talk to both | open |
| Picture: Gun in the hand | Rendered by aa184a9a003cd1fff with the poses of the game; first person and Bonnie not looked at | Draw it | open |
| Picture: Ford at the curb: brown dust hides paint, lamps and plate; the whole street has the same brown car (`grapevine_car_close.jpg`) | Dry dust at 55%, mud at 90%: the paint shows | Compare three parked cars | changed |
| Picture: The Ford inside, first person: the eye is behind the sun visor, one sees hood and ground and no street | At 56 cm over the hips instead of 69 the street, horizon and dials are there (`shots/art/close_1.jpg`); asked of aa184a9a003cd1fff, whose file it is. Cloth, dials, handles are sound | Sit in it, V | requested |
| Picture: Sack, bundles, coins on a table | Sound in Blender: size, print and seams; the open drawer too: coins, no notes | Rob the bank | seen in Blender |
| Picture: Sky at noon: heavy grey undersides, one flock of clouds, the picture too dark | Lighter undersides, clear lanes, one stop brighter | 12:00, look up | changed before tonight |
| Picture: Street at night: one lamp blinds, the rest is brown | Lamp globes weaker, night a quarter of a stop darker | 22:00, walk to the bank | changed before tonight |
| Words: Knuckles in front of the store in Grapevine said "this is my gym" and "Watch his feet!" | He says that he runs a gym in Dallas; eight of his lines fit wherever he stands | Hold E at Knuckles, Talk, three times | changed |
| Words: Mr. Frye in the brick bank warned of the low door of a chicken coop, a roof that leaks, a room at the back | He says that this is his bank in Kilgore | Talk to him on Monday between 10 and 12 | changed |
| Words: every clerk within 45 m of the bank, the butcher too, asked "Do you have an account with us?"; cafes never offered coffee | Who stands in a house speaks of that house | Say hello in a cafe and at the butcher's | changed |
| Words: the marshal's greeting "I'm on duty until ten" (he goes at nine); "You can't park in front of the bank", where cars are parked | Both gone | Talk to him | changed |
| Words: Abner Hobbs offered four roads, and the job says there is only one | "Are you driving to Dallas? There's only one road" | Talk to him in the store | changed |
| Words: barber, telephone office and newspaper office: a sign, a clerk, and nothing one can do | The clerk says so: every chair is taken; this is only the office. They still say a general hello at times | Speak to the barber | changed |
| Words: passers-by asked for things nobody can do (tell the time, walk with them, pick up change), waited for a bus and spoke of children who aren't there | 12 such lines gone | Walk past ten people | changed |
| Words: people who ran from a drawn gun or a car cried "They're shooting!" and rang for a doctor | 14 lines gone that name a shooting nobody heard; what is left is true each time | Draw the gun, don't shoot | changed |
| Words: a robbed clerk named eleven dollars, whatever was in the drawer, and "the third time since spring" | Gone, and two jokes that fit no store | Rob a store | changed |
| Words: the partner in the car spoke of a state line, a bridge, a shorter way and an empty tank that weren't there | Six lines gone | Drive to Dallas | changed |
| Words: Main Street had a joke on nearly every front; "He Told Me Everything", "Hinges, Squeak" don't say what is sold | Six plain signs from the kit: Waffles & Coffee, Blue Plate Lunch, Union Barber Shop, City Drug, Model Dry Goods, Pierce Hardware. The others stay | Walk down the street once | changed; the signs come with the next town step |
| Words: the bank job: Clyde says "Leave your gun in the car", which nobody can do | Not said any more. With a gun in the hand the task says "Put your gun away first: 1" | Go to Mr. Frye with the gun out | changed |
| Words: the hint about the newspaper led to a button that isn't there | "press Esc, then choose More and Newspaper" | Read the hint in the morning | changed |
| Words: the page of the characters promised a skill whose key is off | It says where to turn the key on | New game, any poster | changed |
| The Ford at the start stood up the side street, and the second car across the middle of the crossing on Main Street, with the traffic waiting behind it | Both stand at the kerb of Main Street, the Ford 4.5 m from the player, the Packard on the other side | New game: look round | changed |
| A key held for one second at 50 km/h turned the car right round; it hung on kerbs and in walls; the view looked at the door after getting in | It holds its lane, gets free, stands up again, the view turns to the road | 30 mph, hold D for a second, let go | changed |
| Traffic on Main Street stopped behind every car at the kerb, waited 2.5 s and swung out, or drove up to 33 cm deep through it | The lane lies where there is room: 40 cm of air to the parked cars, 1.2 m between two that meet | Stand at the bank and watch three cars pass a parked one: none stops, none touches it | changed |
| At night the lamps of a coming car went out about 60 m away; no real car of the traffic had any | Lamps stay on, and come on by themselves when a player takes the wheel in the dark (L turns them off) | At night look down Main Street until a car has passed you | changed |
| A car had another colour as soon as it was 90 m away, and other dirt and another driver when it came near | Colour, dirt, driver and pace stay the same both ways | Follow one light-coloured car with the eyes from far to near and away again | changed |
| When a car came near there were two for 0.4 s, one of them standing in the road; it coughed as if just started | One car, engine running | Look at a car coming from 80 m to 40 m | changed |
| Cars near the player ran over passers-by who stood 17 to 60 m away, because these have no body yet | They stop for them, and for other cars further off | Watch somebody cross Main Street 40 m away before a car | changed |
| Four cars in ten turned into Dooley Street, 50 m long, turned round on the spot and came back | Traffic goes through; nobody drives into a dead end | Stand at the corner of Dooley Street for two minutes | changed |
| Cars appeared far down the street in plain sight, those at the kerb at 130 m | New ones only where nobody sees them within 260 m; those at the kerb are drawn from 260 m on | Walk along Main Street from one end and look ahead | changed |
| The street filled up: each car that came near was replaced by a new one | Those near by count as well | Stand still for three minutes: about as many cars as at the start | changed |
| A car stood in the road with its driver in it and never drove on ("breakdown") | Taken out | Nothing to see | changed |
| Each car sounded its horn at somebody in the way only from afar, near by it was silent | Sounds the horn after 3 s, then every 7 to 14 s | Stand in front of a car | changed |
| A driver pulled out of the car stood up and strolled off, and nobody turned round | Driver and people within about 11 m run, others look; one line says that the car is stolen | Press E at a car that has stopped for you | changed |
| Got out beside a house and stood inside it | Out on the other side or behind the car | Park with the left side close to a wall and press E | changed |
| A car one had left ran on, lamps and all, until its tank was empty | Switches itself off after a minute; W starts it again | Leave the Ford running, come back after a minute | changed |
| A parked car could appear inside the car of a player or of a job | No car is parked where one stands | Take a parked car, bring it back to the same place after a walk | changed |
| For a siren cars pulled over into the parked ones | Only where the kerb is free | Have the marshal come with his siren | changed |
| Turning the key: silence, then a starter although the engine already ran, then more than a second of nothing while the car drove off | The engine catches and runs in the same moment, no gap. The starter before it needs one line in `BCVehicle.cpp` (`Out.bCranking`) | Get into the Ford, listen without touching anything | changed |
| An idling car could hardly be heard on a laptop: nearly all of its sound lay below 150 Hz | Same loudness, more bark between 300 and 1500 Hz; the idle repeats after 8 s, not 3 | Stand beside a waiting car, laptop speakers, count to ten | changed, sounds must be made anew |
| Main Street full of parked cars and the driving ones silent: the 14 nearest took all places, parked or not | Whoever makes a noise comes first; parked cars take no place | Stand between parked cars, let one drive by | changed |
| Engines, tyres and horns probably came out dull and at half loudness, because the car's own body counted as a wall | The sound sits where the way to the ears leaves the car; one's own car is in the ears | Walk round a running car: no side is suddenly dull | changed, cause read from the code |
| Two clunks for each gear, and the engine raced in between | One clunk; the engine falls for half a second, then pulls again | Hold W from standing to 40 mph | changed |
| S at speed: the engine roared as if at full throttle | It goes down, and the tyres on the dirt are heard | At 30 mph hold S | changed |
| A tap on the horn was nearly nothing: it swelled for a quarter of a second | There at once, gone at once | Tap the horn | changed |
| A car driving past started its engine in passing | It just goes on | Watch cars come up the street from 80 m | changed |
| Cars in the street jumped between two pitches at town speed | Three gears that do not hunt, gliding | Listen to a car from the corner to the other end | changed |
| All waiting cars sounded like one car; pitch wobbled when one looked round | Each tuned a little differently; only real movement changes the pitch | Beside a running car, swing the view quickly | changed |
| Driving into a wall at walking pace made no sound below about 12 mph | A soft blow | Roll into a wall at 5 to 8 mph | changed |
| Bangs like shots from healthy cars every few times one let go of W | Only from a sick engine | Drive up and down, let go ten times | changed |
| Every police car had its siren at full | The nearest in full, the next at half and a quarter, no more | Be chased by three cars | changed |
| A wreck hissed for ever | Silent once it has burnt out | Stand beside a wreck | changed |
| Words: the newspaper showed the papers of Joplin, Gibsland and Boise City too, and called Grapevine "Dallas" | One paper, the Dallas Dispatch. A robbery in Grapevine is printed as one in Grapevine. Five texts that claimed too much are plainer | Rob the bank, buy the paper the next day | changed |
| Words: after the bank job the paper joked about a lunch | "Grapevine bank robbed": plain, nobody hurt | Buy the paper the day after the job | changed |
| Words: a garage asked "Do you need gas?" and offered to check tires and oil, and neither exists | Both lines gone. Talk of Hamer starts only in 1934 | Speak to somebody at a garage | changed |
| Words: the car radio sang a verse of the ballad about you, though that is switched off | Not sung any more. The radio's key is off until "More keys". A script comes again only after all the others that fit the hour; songs of 75 seconds come round in order | More keys on, sit in a car, change the station | changed |
| Words: goals of up to 24 words with keys and places, and a second sentence | Two to six words, one thing in yellow: "Go to the *bank*". Bank, three Dallas jobs, five meetings. `lint-missions.mjs` refuses longer ones in the four jobs | Start the bank job | changed; the yellow is painted by the interface |
| Words: messages of up to 24 words, and some that tell what one sees | Eight words at most. Gone: a full gun, a simpler picture, "more police are on the way" (it stands under the stars). List and how often: `ui.md`, "Messages" | Press R with a full gun: silence | changed |
| Words: talks of the bank job of up to 28 s, the rivet explained twice, "So that's how they do it" | 20 lines out, the longest talk now 24 s, answers of four words at most. 13 lines are still longer than 15 words, because only cutting was allowed: `VOICES.md`, "Later, shorter" | Listen to Knuckles with a watch | changed; times calculated, not heard |
| Words: the long goals of the big game | Not touched, only listed: `node tools/long-goals.mjs`, with `--all` for every one | | open, waits for Grapevine |
| Words: about 77 kinds of messages could come over the picture | Ten, five words at most; the rest is said by money, stars, marks or a sound. `ui.md`, "Messages" | Take a car, pay a fine, reload a full gun: no words | changed |
| Words: "Go into the general store", "Steal this motorcycle", "Close the door and turn the sign to Closed", "Get them back on their feet" | One verb for one kind of thing: Open, Get in, Close up, Help up. `ui.md`, "Buttons at things" | Walk up to a door, a car, a person | changed; two in a car still long (contributor 2) |
| Words: pages with introductions, help texts and up to 20 lines | A table with the words of every page, `ui.md`, "Words of the pages" | Open Esc | open: words written, pages not built yet |
| Words: people in the street spoke all the time, two at once, also while Knuckles talks | Small talk at most every 30 s, 4 s after any other voice nearby, never during a talk of a job | Stand in Main Street for two minutes and count | changed |
| Words: about 1,000 words in the first ten minutes | About 567. Townspeople say one sentence of ten words at most, the paper has two sentences. Counted and limited by `tools/words.py`, `WORDS.md` | Talk to anybody three times | changed; counted, not heard |
| Words: the map had a card of seven lines and a legend of twenty lines beside it (seen, `hands_1/big_map.jpg`) | Words for a card of three lines and a row of signs with one word each: `ui.md` | Press M | open: words written, page not built |
| Words: talks that had been cut answered nothing or spoke of a lunch pail and a share that nobody had mentioned | Read aloud in the order of the short job and of the three Dallas jobs; whole lines back where the sense hung on them | Do the bank job and listen | changed |
| Words: people in the street moved their lips and only murmured | Whoever has a recorded line says that one; small talk without a recording is left out. `tools/voice-check.mjs`, `VOICES.md` | Say hello to five people | changed |
| Words: people beside the jobs spoke of queues, forms, roofs and windows that are not there, or explained themselves unasked | 58 lines beside the jobs gone. Police take a recorded line first. The partner says nothing twice in an hour | Walk through the bank and be chased once | changed |
| Words: hints of up to 45 words | Ten words at most, about 30 hints | Draw the gun, get in a car | changed |
| Words: the first scene ended with "Let's go and hear what he wants", though it had just said what he wants | Gone: the scene is 6 s shorter, about 30 s. It says who you are, the place and the bank; Space skips it | New game | changed |
| Words: "The car is on fire" | "Your car is on fire. Get out!" | Shoot at the hood | changed |
| Words: settings: "VSync", "Field of view", "Frame rate limit", "Switch shoulder", "First weapon" | "No torn pictures", "How wide you see", "Pictures per second, at most", "Look over the other shoulder", "Take your gun out, put it away" | Esc, Settings, Picture and Keys | changed |
| Waiting: Host a game for friends, and the sign-in window of Epic never answers: "Opening the world" for ever | After 60 s the game opens without it and says so. A world that does not open within 90 s brings back the first page with a reason | Host for friends over the internet, close the window of Epic | changed |
| Waiting: Open a running game to friends while the disk is full: a new, empty game opened and the old one was gone | The game goes on and says that it cannot be saved | By code only | changed |
| Waiting: Cancel while a game opens: it could open later behind the first page | It is forgotten | Start a game for friends, leave at once | changed |
| Failing: "Try again" while a friend or oneself sits in a cell: put back into the job, then hunted for breaking out | The answer counts when everybody is free | Two players, one arrested, job lost | changed |
| New game: a question put away in the last game kept the first question of the next one away | Every game begins without old answers | Esc at a question, new game | changed |
| Keys: give a key to something else, turn on "More keys": two things on one key, or a thing without any | The keys that are off are counted too | Settings, give X to Journal, then More keys | changed |
| Things of a job whose model does not load: a button in the air, no word in the log | The same, but the log names it (`SILENT`) | `grep SILENT` in the log | changed |
| Two new games, out to the first page and back, five deaths in a row, loading in the middle of the bank job: nobody had looked | `check_next.sh twice leave die job`, each with the page READY at the end; `soak.sh` writes it too | Run it | changed: test written, not run |
| Your own person makes the same gesture again and again while standing | Once through, then 9 to 24 s of simply standing | Do not touch anything for a minute | changed |
| Customers, and people who wait for you, write in the air; the teller writes all day | Only clerks write, and only now and then; the others wait like people | Stand in the bank for 30 s | changed |
| Everybody at work walks to the shelf and back every 14 s; guards turn slowly like on a turntable | Pauses of 22 to 75 s; a step round now and then, still in between | Watch one clerk for a minute | changed |
| Passers-by walk on the spot against you | They go round you two steps before | Stand in the middle of the sidewalk | changed |
| Your partner runs up and stops dead every time, and stands with the back to you | The last steps at a walk; turns to you after a moment | Walk ten steps, stop, wait | changed |
| Shotgun: the left hand holds the tube behind the wood; Bonnie's does not reach it | The hand lies on the wood, the body turns as far as it needs | Aim with the shotgun, look from the left | changed |
| A shot moves the picture, but hardly the one who shoots, and every gun the same | The gun kicks into arm and shoulder, each as hard as it is | Fire revolver, shotgun and Thompson | changed |
| Empty cases appear where the gun was when it fired | They leave the gun where it is now; with the pump or bolt, not before | Fire the shotgun while walking | changed |
| Somebody who is hit jerks and goes on as if nothing had happened | A hand goes to the wound for some seconds, also after getting up | Shoot at a leg | changed |
| A townsperson hit in the arm, or hit a second time without dying, stayed on their feet | They fall at every bullet, cry out and bleed, and run away bent | Shoot a passer-by in the arm | changed |
| Putting a gun away looks like drawing it once more | The hand takes it back to the holster | Draw, then put it away | changed |
| Shooting: left click with the gun put away drew it, and fired 350 ms later if the button was still down | It only draws (350 ms). The next click fires in the next picture, 16 to 25 ms | Gun away, hold the left button for two seconds: no shot | changed |
| Shooting: a click in the pause after a shot was lost after 150 to 250 ms; two clicks within one picture counted as one | One click is kept until the gun is ready, for 1000 ms at most | Shotgun: click twice quickly, two shots | changed |
| Shooting: right click drew the gun, and the camera went to the shoulder in about 330 ms | Gun ready in 350 ms; the picture gets closer and goes to the shoulder in about 190 ms | Gun away, hold and let go of the right button | changed |
| Shooting: a reload went on through running, jumping and getting in a car | These stop it at once; the rounds stay where they are. An empty gun reloads by itself 350 ms after the last shot, or at the next click | Reload and start to run; the number stays, R works again | changed |
| Shooting: another gun took 450 ms, without its name | 350 ms; the name stands over it for 2000 ms; the same number puts it away | Press 1, 2, 2 | changed |
| Shooting: the mark was red or pale, also with a wall before the gun or out of reach | Red: a shot hits. Lying cross: a wall is in the way. Empty ring: too far. Ring with a bar: a friend or the giver of a job. Asked every 50 ms | Stand behind a corner and aim past it at somebody | changed |
| Shooting: one could shoot Knuckles Doyle by accident | No shot goes off at friends and givers of jobs until one has aimed at them for 1000 ms | Click at Knuckles without aiming | changed |
| Shooting: weak help on trackpad and gamepad | Slows down by 60 instead of 50 percent near an armed person, leans 10 instead of 6 degrees a second. None for the mouse | Gamepad: aim beside a policeman with a gun | changed |
| Shooting from the car: the camera took 300 ms to aim | About 200 ms. Right button aims, left shoots, the keys go on steering. With the gun away a click of the driver is the horn | Drive, hold the right button, click | changed |
| Jobs: nobody knew what to do after the first scene | One job, one sentence with the distance, a gold star, a red line on the map | Start a new game and look at the screen | changed |
| Jobs: the bank robbery was called "Lunch" and ended with a drive to Dallas | "The Grapevine bank"; Knuckles waits behind the store | Open Jobs | changed |
| Letters: soft and as small as 1.8 mm on a MacBook | Sharp, at least 2.7 mm, with a dark plate | Read the street name from an arm's length | changed |
| Police: stars appeared on foot without a word: the dispatcher is only heard in a car or beside an officer | "Wanted: you fired a gun", one short line for each crime | Shoot in the air on Main Street, wait half a minute | changed |
| Police: during an arrest every officer ran onto the same spot | One takes hold, the others stand round at five steps | Two stars, hands up | changed |
| Police: "I'm unarmed!" from an officer with a gun; sheds, ditches and footprints on Main Street; "We've been looking for you for a long time" a minute after the first crime | Five lines gone; the last one only to somebody who has escaped before | Get away and listen to them | changed |
| Arrested: choices, a cell, 35 s | Five seconds, a fine of $20 to $60, in front of the little jail, no stars, weapons kept. The cell stays for the big game | One star, hands up; `check_next.sh arrest cell` | changed |
| Shot: ten seconds on the ground, then a cell or the store, and the police came again | Five seconds, in front of City Drug, a tenth of the money, no stars, weapons kept | `check_next.sh shot` | changed |
| Getting away: the searched area only showed in a car; a new coat only shortened the wait | The area is always on the map; coat, other car or new paint, four seconds unseen, and it is over | Shoot, run, change the coat | changed |
| Robbing a store: point the gun, then find the key that orders the clerk to the drawer | He goes by himself | Point the gun at the clerk | changed |
| Robbing somebody in the street: hold a key for "Take the wallet", among four buttons | Point the gun, they throw it down, walk over it; one button "Rob". They run and tell the police | Aim at somebody on Main Street | changed |
| Marshal: "Put that gun away!" every seven seconds in the same words | Three lines | Stand before him with the gun out | changed |
| Police, read and left: who tells and how one stops them, the first car 140 m away and out of sight, waves with pauses of 24 to 30 s, how one gets away, shot down, who comes to the bank | The same | `docs/unreal/law.md` | not played |
| Arrested in the middle of the bank job: the stars were gone, so "lose the police" counted as done | "Arrested", then "Try again" from the checkpoint. With friends the others go on | `check_next.sh caught` | changed |
| With a friend: only who stood within 60 m was in the job; "Try again" waited for both; both caught one after the other had got away | Both are in it, one answer is enough, caught is caught | Two players, bank job; list in `docs/unreal/online.md` | changed |
| Hold-up: E at people opened a page of orders ("On the floor!", "Take money", the hen), a cloth for the face, bribes, wires, plates, hostages | All out in Grapevine; the clerk empties the drawers and opens the safe by themselves; the whole sum is in the till | Rob the store and the bank without E at anybody | changed |
| Getting away could take for ever: townspeople called again and again | They stop after 40 s, and after 110 s unseen it is over | Hide with three stars | changed |
| Townspeople: one with a gun shot at whoever bumped them with a car, hit them or aimed at them, without a word | Only at somebody who shoots people before their eyes or robs their store; one in a street; "Drop the gun!", three seconds, the first bullet misses; gun away or gone, and it is over | Bump people with the car: nobody shoots | changed |
| Police shot from the first star | At one star orders and handcuffs; bullets from two, or when shot at | One star, walk up to an officer | changed |
| Crooks with an old grudge drew a gun on a player who knew nothing of it | They come and say it | Cannot be forced; play an hour | changed |
| A car burnt after six shots and blew up 6.5 s later (PLAYTEST 48) | Holes, steam, a stuttering engine; after about thirty rounds 16 s of thickening smoke, 14 s of small flames with a warning, then big ones; three in ten blow up, never before 25 s | Empty five cylinders into the hood of a parked car, then wait beside it | changed |
| Talking: Knuckles Doyle, no job open: "Do you want to box or to bet?", and nobody boxes in Grapevine | A plain greeting; "Talk about a job" comes first when he has one | E at Knuckles twice | changed |
| Talking: Mr. Hobbs in the store: a list with "What have you heard?" and "Take care", then the same list again; things "behind the lamp oil", a tunnel, eggs that aren't there | One sentence each time: hello, what he has heard, goodbye. No list | E at him four times | changed |
| Talking: Teller, waitress, clerks: the same hello for ever; "take whatever you need, pay me later" and half price, which the till knows nothing of | Hello, two sentences of talk, then goodbye. After two minutes it begins again. Nothing for free | E four times in the cafe | changed |
| Talking: Marshal: no page, a short sentence; stayed as it was | The same, written large | E at the marshal | changed |
| Talking: Passer-by twice in a row: a list about plans, grudges and money; or where the police are, for somebody nobody is looking for | One sentence each time. Where the police are only when they are looking for you | E twice | changed |
| Talking: Partner: "Mr. Clyde, can I drive?" to Bonnie; small talk while the police shoot | Names only for whoever is there; "I'm right behind you" when the police are after you | E at the partner with a star | changed |
| Talking: Partner in the car: E is "get out" there, so nobody can be spoken to | Not changed: they speak by themselves | Drive for a minute | changed |
| Talking: Somebody who saw you shoot, or a clerk you robbed or aimed at: "Hello. What would you like?" | Afraid or angry: "Please leave me alone." | Rob the store, put the gun away, E at the clerk | changed |
| Talking: Visitors in the store (a cotton gin owner, a widow by a river) spoke of a gin and a bridge that are not here | They talk like anybody in town | 12:00 to 14:00 in the store | changed |
| From behind, the hat hides the revolver; the butt of a long gun goes through the collar | The revolver is held beside the head, the butt in front of the shoulder, the elbow lower | Aim, look at your own back | changed |
| The gun stays up when a friend steps before it | It goes down until you mean it | Aim at your partner | changed |
| In the Ford with the eyes of the driver: hood and visor, no street | The eye is below the visor | V in a Ford sedan | changed |
| The camera goes into parked cars, and into the heads of people behind you | It stops before a car; who is around the lens is not drawn | Stand with your back to a car, turn | changed |
| People leap away from every car | Half do not see it; they need a moment; who runs keeps running | `tools/car-meeting.py`; drive down Main Street at 30 | changed |
| Bank job: ten errands and four pages of questions | Knuckles, the bank, guard, money, car, police, Knuckles. No page. A gun drawn in the bank goes straight to the money (`town` in `_steps.js`, `ABCMissionRun::TickGun`) | Start a new game, walk into the bank with the gun out | changed |
| Picture: Burning car: round puffs, a white blot at night | Tongues, black smoke, sparks, flickering light; calculated: `shots/art/fire_before_after.jpg` | Shoot at a hood until it burns | changed |
| Popping: the partner vanished or stood there suddenly, seen by a friend or from the front | Left behind more than 70 m, they catch up only when no player sees the place they leave or the place 12 m behind you (`BCPartnerController.cpp`) | Run far from the partner, look back | changed |
| Popping: the marshal appeared on Main Street and vanished at nine at night, asked only by distance | Comes and goes where nobody sees it, and never nearer than 30 m when he goes (`BCMarshalSubsystem.cpp`) | Stand in Main Street at nine | changed |
| Popping: people with a job for you appeared at 90 m in plain sight | They are made at 140 m; one sees a person come up to 120 m (`BCMissionsComponent.cpp`, `GiverWake`) | Walk towards the star along a straight street | changed |
| Popping: a new job is offered while you look at the place from near by: its giver appears there (`UpdateGivers`) | To do: let them come out of the nearest door, or wait some seconds until nobody looks. Never wait for ever: then the job has nobody | Finish Knuckles' job beside the next star | changed, second state |
| Popping: a giver who is no resident is taken away when their job starts, and the job makes its own at once (`ReleaseGivers`) | To do: hand the same body over to the job | `BC.Sight.Watch 180`, start such a job | changed, second state |
| Popping: three friends of the owners appear 5 to 9 m before the door in a robbery, a visitor at 8 m (`BCRobberySubsystem.cpp`, "posse" and "visitor") | To do: ask `BCSight::IsSeen`; if seen, behind the next corner, and they walk | Rob a place of the gangs, look out of the window | changed, second state |
| Popping: a gang member who leaves you is gone 20 s after they arrive, or after 180 s, seen or not; police cars left behind after 240 s, fallen officers after 120 s (`SetLifeSpan` in `BCGangSubsystem.cpp`, `BCLawDirector.cpp`) | To do: give them to the common clearing away, which asks who looks | Stay beside a police car that was left behind | changed, second state |
| Popping: for 1.5 s after a jump of the clock the street fills in plain sight (`TurnedUntil` in `BCCrowdSubsystem.cpp`) | Meant for dark screens: title, sleep, loading. To do: see that the screen is dark each time, above all when a chapter sets its hour (`BCMissionsComponent.cpp`) and for friends who are awake | Sleep in the hotel, watch the first second | changed, second state |
| Popping: cars that nobody uses are cleared away by their own rule: 400 m and the direction of view, no walls (`IsLookedAt`, `BCVehicleSubsystem.cpp`) | Stricter than the common rule, so nothing pops; only one more rule | none | open |
| Hands sit in the trousers when somebody sits, forearms go through the belly at the counter and when reloading (up to 7.4 cm) | Sitting 0.5 to 3.1 cm, at the counter and reloading 0 | `python3 assets-src/people/through.py --who banker --only write,reload,sit` | changed |
| A long gun comes through the coat when drawn, and its butt out of Bonnie's shoulder | It comes up at the side, in front of the body; the butt stays before the shoulder | `docs/unreal/shots/art/guns_in_hand_2.jpg` | changed |
| Grapevine, shops: every trade had the same stove, table, three filing cabinets, and shelves with nothing on them | Each trade has its own goods, back room and office; the shelves of tools, cloth and shoes are filled | Go into the hardware store, then the shoe store | changed |
| Grapevine: the calaboose without a bed; two small bedrooms and an office empty; a kitchen without a stove | A cot in the cell; beds, desk and stove where there is room | Look into the cell | changed |
| Newspaper and telephone office looked like a railway station | Desks with typewriters or telephones, a counter, one bench | Go into the Gossip | changed |
| Weeds before open shops; bucket, chair and milk can at every home | Gone; not at every home | Walk down Main Street | changed |
| Furniture stood up to 20 cm in walls and in other things in every town: the models are not in the middle of their own box | Put right by a measured table (`MIDDLE`); `tools/worldgen/pierce.py` measures what goes through what | Look at a cupboard beside a wall | changed |
| Wooden steps before a porch looked like a loose ladder; measured, they do lie square before the opening and the door | Boards behind the treads | Look at the steps of the store | changed |
| Music from nowhere | A radio on the counter of the store, the barber and the drug store | Go into the store and listen | changed |
| Friends: a new game had to be opened again before a friend could come in | A new game has its code from the beginning; games at home are listed, the first time with the code. In Grapevine everybody is in the same job | Two Macs: New game, then Join a friend | changed, second state |
| Police cars mow down townspeople, drive into a house, drive on to where the player hides | People jump aside; round by the road after the first bump; they go home when the stars are gone (`law.md`) | Get three stars, hide behind a house | changed, second state |
| Robbed stores: closed for days, no reason to rob a second one | Closed until six the next morning; "Rob a store" with a mark after the bank; money is taken by walking over it | Rob the store, come back the next day | changed, second state |
| Hits: no blood on other computers, the gun stays in the hand for ever | Blood where it hit on every computer; a red mark for people, a white one for cars; the gun goes away after 20 s without use, never during a robbery | Shoot, then walk about for 20 s | changed, second state |
| Popping: the five open cases above | The street is full before the picture opens; people on benches stay seated; givers come out of the nearest house; what is taken away goes only when nobody looks (`BCSight::TakeAway`); after a jump of the clock the street changes in the dark | `BC.Sight.Watch 180`, load a saved game | changed, second state |
| Map: the route led out of the town and back, houses were soft from close up | The route follows the streets on the map, at most twice the straight way; houses are drawn sharp | Press M beside the store, zoom in | changed, second state |
| Hurt: a red picture, and no idea from where | A red arc near the edge on the side it came from, for a second; whoever hits you is red on the small map | Be shot at from the left | changed, second state |
| Voices: forty moments without a recorded cry | Forty new ones; whoever is pulled out of a car or robbed says them | Pull a driver out with the gun drawn | changed, second state |
| Fire: flames without a place, smoke with a gap | It comes out of the seams of the hood, the wheels and the windows; the paint blackens round them | Shoot at a hood until it burns | changed, second state |
| Rooms: the camera under the ceiling or in the back, the button on one's own back | Near behind the shoulder; a small step to the till, the safe, the door; the button beside the body | Go into the bank, open the till | changed, second state |
| Hit by a car: carried along for 50 m | Over the hood or to the side; whoever is still before the bumper is pushed off it; the metal stays solid. Nobody gets up under a car | `check_next.sh runover` | changed, second state |
| Trackpad: aim with F, then shoot with Space | A click raises the gun and shoots. A tap on the key for aiming keeps it raised, holding it aims until it is let go; a mouse works beside it without a choice | Draw the gun on a trackpad, click | changed, second state |
| Pauses while standing still | What is not needed is thrown away behind the curtain and behind pages, otherwise only every four minutes | Stand still for two minutes | changed, second state |
| Shoots first: whoever kills Knuckles or robs the bank without a word is stuck | The job goes on without him; the bank counts as done; a burnt car is replaced; "Try again" brings the sack back | Shoot Knuckles, then rob the bank | changed, second state |
| Escape: one friend is arrested, and the job says they got away | Only those whom the police were after count | Two players, one robs and is arrested | changed, second state |
| Sky: walls of rain and dust stand over the town | One weather for the whole sky; a shower in the afternoon of one day in six | Look round at noon | changed, second state |
| Robbed or killed in a store: boarded up and shut for days; a partner who falls ends the game; a car before the door shuts one in; four words about one death | Open again at six; the partner gets up after eight seconds; a car before a door moves after five seconds; "Dead" or "Arrested", and E tries again | Shoot a clerk; let the partner be shot; park before the bank | changed, second state |
| Import: Unreal filled the memory of the computer | It is closed and opened again by itself and goes on where it was | `tools/import-parts-check.py` | changed, second state |
| Characters: a list of names with cut-off lines | Ten large faces with names, Bonnie and Clyde larger in the middle | New game | changed, second state |
| Skirts tore into stripes between the legs, coats under raised arms (contributor 2's `leg_weights`, `room`, `off_arm`, put into the finished bodies) | 21 women walking: 168 edges drawn out over 4 times before, 28 now; aprons lie on the dress. `assets-src/people/drape.py`, `shots/art/skirts_and_coats.jpg` | Women walk past; aim at a man in a suit | changed, second state |
| Hands hung in the coat of broad people | They hang 2 cm further out: farmer 4.1 to 3.3 cm walking, 5.0 to 4.7 talking; not solved for the broadest. 63 clips, `shots/art/hands_beside.jpg` | A farmer stands and talks | changed, third state |
| Long guns went through chest and arm at the ready, the stock through the neck when aimed up | Worst of shotgun and Thompson in 7 poses: Clyde 7.9 to 5.4 cm, Bonnie 6.6 to 4.5; the stock still touches the right sleeve (about 4) | Crouch with the shotgun; aim at a roof | patch waits, not compiled |
| The wallet of the robbed appeared on the ground; the officer arrested from 2 m without touching | One hand stays up, the other takes it from the pocket at the hip and throws it (`shots/art/wallet_from_the_hip.jpg`); the officer takes an arm, turns the player round and cuffs them. New clips `throw_wallet`, `throw_purse`, `arrest`, `arrested`, `shots/art/arrest_and_wallet.jpg` | Aim at somebody in the street; give up to an officer | clips made, code waits, not compiled |
| Standing like a post with both arms alike; whoever is hit bends with both arms hanging | The weight on one leg, the other knee loose, shoulders against the hips; one hand to the wound, the other arm keeps the balance. Clips `idle`, `hit`, `stagger`, `shots/art/idle_and_hit.jpg` | Stand still for two seconds; shoot at somebody | clips made, not seen in the game |
| Helping up: the hands never met (15 to 25 cm apart); the flash of a shot was nearly out before it was drawn | They meet (5 to 11 cm between the middles of the hands of two of average height; the two clips are in, the distance for short people waits in the patch); the first picture has the whole flash and its light | Help a friend up; shoot at night | clips changed, patch waits, not compiled |

**For the state after the third:** the voice `vo_652ca2a1_woman` (on `voices-40`, not in `keep-voices-fourth`); `publish_job2b` (54 variations of townspeople); models for the train's `coach` and `stockcar`; `PromoteOnRay` (BCCrowdSubsystem.cpp:1259) tries the next nearest figure, three at most, when the nearest cannot become a person.
