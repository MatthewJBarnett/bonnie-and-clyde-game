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
