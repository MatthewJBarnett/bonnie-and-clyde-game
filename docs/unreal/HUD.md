# What is on the screen while one plays
Matthew, 31 December 2026: "I just saw a HUD preview and it looked pretty wordy and not as intuitive as I'd like. I want everything to be as simple and intuitive as possible. Take that very seriously."
**Approved by Matthew, 01:00 in Hawaii: "Yes, those pictures looked quite good."** Nothing is added to it without asking them.
**The picture to match: `shots/art/hud_goal.jpg`** (a drawing over pictures of the game; its map and bearings are examples). What is not in this list is not on the screen. Whoever wants more takes something else away.

| | Where | When | Words |
|---|---|---|---|
| Small map with route, goal, police; N | bottom left | always | none |
| Health, one thin bar | under the map | always | none |
| Compass: a thin line with N, NE ..., the mark of the goal | top middle | always | letters only |
| Mark over the goal | in the world | while there is a goal | "120 yd" |
| Goal | bottom middle | five seconds when new, again on H or after 60 s without progress (then mark and route light up once); the last half minute of a time limit all the time | two to six |
| Button | at the thing itself; beside one's own back when that is in front of it | within 2 m all round and 3 m where one looks. The likeliest with E; under it a second thing with F (a car always has F); what is left with "Hold E": by name when it is one, "More" when it is several, and then a list opens | a key and one to three, three lines at most |
| Why not | where the button was | two seconds, when what one just pressed did nothing; instead of the button | the reason, grey, two to seven words, no key |
| Dot, cross while aiming | middle | gun in the hand | none |
| Gun, "6 / 30" | top right | gun in the hand | numbers |
| Money, "+ $20" | top right under it | three seconds when it changes; while in a shop | numbers |
| Stars | top right | while wanted; blink out of sight | none |
| Speed, damage of the car | nothing; smoke and sound say it | | none |
| Help box | top left | once in a game for each thing, five seconds | at most ten |
| Subtitles | above the goal, the goal hides | while somebody speaks | what is said; name only when one cannot see who speaks |
| Down, with a friend near | the ring of the twenty seconds and "Hold E Give up"; nothing else, no map | until helped up | three |
| Dead | "YOU DIED", dark after a second and a half; nothing else | three seconds, then in front of City Drug | two |
| Friends | name over the head, small arrow at the edge | with friends | name |

**Never**: two sentences; a list of keys; a sentence that tells where or how; titles over things ("OBJECTIVE", "HEALTH"); the place, date or weather; explanations; percentages; more than three lines at a button, or two that cannot be told apart; more than three pieces of text at once; anything in the middle of the picture except dot and button.
**Letters**: goal 38, button 27, numbers 30, small ones 21 at 900 lines, with a dark edge of 3. **Colours**: goal yellow, danger red, friends blue, all else cream.
**The pages** (map, jobs, shop, settings, Esc) follow the same: one glance, one thing to do, the likely answer first and marked, no introduction.
**Test**: somebody looks at a picture for two seconds and can say what to do.
**As the code paints it**: `shots/art/hud_now.jpg`, made by `python3 tools/ui-shots/hud_sheet.py`. Not in the list, but there: the small turning ring at the lower right while the game saves, and a friend's call for help as a mark without words.
