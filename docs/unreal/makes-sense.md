# Does it make sense?
31 December 2026. The owner found "Play the saxophone" and "Throw dice" in the Esc menu, asked why they have a saxophone on them, and then wrote: "Don't just remove the saxophone and dice. Extrapolate what I meant."

What we take from it: **everything has to make sense by itself.** For each thing a player of the Grapevine game can meet: why is it here, why now, why me, would somebody who has played GTA expect it, can one see where it comes from? What fails is moved to its place in the world, explained in one sentence when it matters, or switched off. When in doubt, off.
Found by reading code and data, not by playing. Everything under "Now" is on `next`, not compiled.

**The switch**: `LeftOut` and `Offers` under `[TownGame]` in `Config/DefaultGame.ini`. A line there takes a rule, a message or a button out of the small game (`BCTestMap::IsLeftOut`); the big game keeps all of it.

## Worst first
| | What one met | What was wrong | Now |
|---|---|---|---|
| 1 | After the bank, 49 meetings could begin by themselves: "Talk to the two men who are fighting over a watch", "Listen to the man who is telling a story" | A task on the screen without a reason, many of them in Dallas, 27 of them answers to things the player may have forgotten | 44 off. 5 stay, the ones one sees from far away and understands: a car that has broken down, a bride with a flat tire, a sign painter and what comes of him |
| 2 | Stores sold about 100 things that do nothing: an alarm clock, a thermometer, bait, a branding iron, darkroom chemicals. "Use" gave a sentence and no effect | Money for nothing. One tries three of them and stops believing in the stores | off: stores sell only what heals, is worn, opens something, loads a gun or mends a tire. Offices and the barber have no counter any more |
| 3 | Clothes one bought were nowhere to be seen | They went into a wardrobe that nobody had spoken of | changed: one wears them when one has paid |
| 4 | Buttons "Tell them that we were civil", "Leave your name", "Leave a hat of the Satterlees'", "Ring the sheriff with a story", "Write to the newspaper" | They feed a legend that nothing in the small game explains | off |
| 5 | In the journal: "One last look", a police file, "How they knew", "What they say, and what happened", a song. A hint to read them. Children behind a fence who sing about the player | The same legend, seen from the other side | off |
| 6 | "Newspaper" in the menu from the first minute, and each morning a headline by itself | Where does it come from? The saxophone again | changed: the drugstore sells it. The menu has it only for somebody who has bought one; a hint says so once |
| 7 | "You'll wake up at the nearest doctor", and then one stood before the store in Grapevine | The words told of another place | changed: the words name the store, and why it costs money |
| 8 | "The back room of the Barrow filling station in West Dallas belongs to you" | Why me, if I play Dillinger? | changed: "Clyde's parents have a filling station in West Dallas. They let you use the back room" |
| 9 | Abner and others: "Is there anything you need?", "You look worried. What's wrong?", "Take a dollar", "Don't tell anybody you saw me, or you'll be sorry", "Give something" | Rules about what somebody thinks of the player, without a word that they exist | off. One can still ask what they have heard, be healed, and hide |
| 9a | A passer-by one has never seen tells of a plan, a grudge or a job, on a page with answers | Nobody tells a stranger that | off ("strangers"). They say one sentence, and half of them where they are going. No page |
| 10 | Gas that runs out, engines that boil, cans of gasoline | A parked car could be nearly empty, and there is no pump on Main Street. Nobody who comes from GTA expects it | off, with the gauge. The bar for damage stays |
| 11 | In bed: "Stay hidden here for a week", "until the story continues" | There is no story in the small game, and a jump of a week has no reason | off. "Sleep until morning" stays |
| 12 | Somebody in the street photographs a robber: "Two dollars for the film in your camera" | A rule of its own (film, darkroom, prints) without a beginning | off, and the stores sell no cameras |
| 13 | "Frank Hamer is hunting you", after two dead officers | A name nobody has heard, and he was hired nine months later | off |
| 14 | "Fame: 12 of 100", "Sympathy: 40 of 100" in the menu | Numbers without a use one can see | off |
| 15 | "Spoiled and thrown away: Sandwich" | Punishes somebody for a rule they never heard of | off |
| 16 | "The police here have stopped looking for you. But the news spreads ... the next town" | The small game has no next town to go to | off |
| 17 | "Give a dollar" at passers-by | What for? | off |
| 18 | "Take a photograph" in the menu | With what camera? | changed: "Photo mode", as other games call it |

## Looked at, and it stays
- **At the start**: $12, a revolver with 36 rounds, the clothes one wears, two cars at the curb. The first scene says who one is and why money is needed; a hint says that the Ford is theirs.
- **Being known by name**: only the four Barrows, and only in Dallas. The first scene says that the police or the papers know them.
- **Doors** that nobody opens: "Knock", once. **Sit down, wash up, warm your hands**: seen in the room, expected, costs nothing.
- **Stars, "On the way to a telephone", the word crime**: a hint or a line explains them.
- **Jail and back**: a sentence of 35 seconds at most, and a line says who drove them back.
- **The marshal**: a hint names him.
- **Three jobs in Dallas**: each has a person, a place, a reason and pay on its card, and waits until the bank is done.

## Open
| | What | Who |
|---|---|---|
| A | The bank job could end with a drive to the gym in Dallas to give Knuckles his share, though he waited in Grapevine | changed: he waits behind the store in Grapevine |
| B | The job was called "Lunch". Nobody looks for a bank robbery under that name | changed: "The Grapevine bank" |
| C | "Open the trunk" was always a crime, also at one's own Ford; "Get in" at somebody else's car never said that it is one | changed: one's own trunk is no crime, and behind a stranger's wheel the button says "Steal this car" |
| D | A passer-by who was asked twice opened a page about plans, grudges and work | changed: see 9a |
| E | The barber cuts no hair, and the telephone office connects no calls. Both have a sign and a clerk: a line from the clerk, or a closed door | changed: the clerks say so most of the time (words). Decided: both doors stay open. The telephone office has a telephone on its wall, for whoever wants to call; the barber has a radio and chairs to wait in |
| F | The hideout stands on the map from the first minute; the hint that explains it comes much later | pages: comes off the maps until the hint has been seen |
| G | `first-hour.md` listed the meetings that are off | changed |
