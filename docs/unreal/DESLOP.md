# Tonight's order
Matthew, 31 December 2026, 00:24 in Hawaii: "I will need the swarm to work all night de-sloppifying everything. That's a top priority after you fix the bugs that I've already mentioned."

**First** the open points of `PLAYTEST.md`, section 1. **Then**, all night, everything in Grapevine that is sloppy. No new features, missions, places or models. When in doubt, take it out.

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
| Picture: Teller at arm's length: pale, in the dark | Exposure changed; the face itself was not looked at tonight | The same | open: needs a picture |
| Picture: Gun in the hand | Nothing changed. In Blender the revolver is sound; no picture from the game shows it in a hand | Draw it | open: needs a picture |
| Picture: Ford at the curb: brown dust hides paint, lamps and plate; the whole street has the same brown car (`grapevine_car_close.jpg`) | Dry dust at 55%, mud at 90%: the paint shows | Compare three parked cars | changed |
| Picture: The Ford inside | Not judged, there is no picture | Sit in it | open: needs a picture |
| Picture: A face while one talks | Not judged; the pictures we have are older than the new faces | Talk to Knuckles Doyle | open: needs a picture |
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
| Words: what the newspaper itself prints about Grapevine | Not gone through yet | | open |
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
