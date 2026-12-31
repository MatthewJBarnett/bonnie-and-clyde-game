# The first ten minutes, moment by moment
Somebody alone, with a mouse, who has never seen the game. Read from code and data of `next` on 31 December 2026, 11:20 UTC, **not played and not compiled**. Seconds in talks are worked out from the letters (0.058 s each); how long the ways take depends on the player. "Text" counts what stands on the screen at the same time: three at most.

## The way
| Moment | On the screen | Heard | One presses | Does nothing for 30 s | Does the wrong thing |
|---|---|---|---|---|---|
| Double click | the window of the starter; the first time of all, minutes of preparing: a picture and "The first start takes a few minutes. [Space] skips the wait." | nothing | nothing | goes on by itself | Space: begins at once, the picture stutters for a while |
| First page | the title, New game, Join a friend, Settings, Quit. After the first game: Continue on top | music of the first page | New game | the page waits | Join: Esc comes back |
| Black | a picture with a caption and one line of help | | nothing | ends by itself, 45 s at most | |
| Ten characters | ten posters, "Choose your character" | | click | waits | Esc keeps the one who is marked |
| 0 to 3 s | Main Street, small map, health | the street | walks at once | | |
| about 3 s | "GRAPEVINE, TEXAS 1933" for 4 s, at the top left "Follow the red line to the star." for 6 s. Text: 2 | the street | | from 6 s on: the keys for walking | |
| about 7 s | goal "Go to Knuckles Doyle" for 5 s, line on the map, gold star over him | new goal, two notes | walks | after 60 s without getting nearer the goal stands there again | gets into a car: the line stays; the keys for driving |
| At Knuckles | "E Talk" from 3 m | | E | nothing; he waits | shoots at him: no shot for the first second |
| Knuckles talks, 24 s | title "The Grapevine bank" 3 s, his words, "Space Go on". Text: 3 for three seconds | the voices | Space for the next line | the talk goes on by itself | walks 12 m away: that is a no. The star stays and he can be asked again |
| To the bank | "Go to the bank", mark in front of the door | goal reached, new goal; music | walks across the street | after 30 s the mark lights up and the goal comes once more | with the gun out on the street: the marshal, if he sees it, "Put that gun away!" |
| In the bank, gun away | "Aim at the guard", mark on him; within 10 m "Hold [Right click] Aim" | music | right button at the guard, 0.7 s | everybody waits | E at somebody: they answer, nothing breaks. Shoots the guard: it goes on |
| In the bank, gun out already | "Get the money" at once, the guard is skipped | as above | aims at Mr. Frye | an armed guard who is not aimed at shoots after about 3 s | |
| The money | "Get the money", mark at the till, "+ $..." with each drawer | four sentences of guard, clerk and customer; bills | keeps aiming, or E at the till | without a gun pointed at him he stops, goes on when it points again | shoots Mr. Frye: E at the till does it |
| Out | "Get to the car", mark on one's own Ford; stars | alarm, new goal; other music | E at any car | after 30 s mark and goal again | another car, also with somebody in it: counts as well. No car near: one is brought |
| Police | "Lose the police"; at the wheel for the first time the keys, then "Get out of sight. A different car helps." | sirens | drives | they come: arrest at one star, shots from two | arrested or dead: five seconds, then "Try again" from the car |
| Got away | stars blink, area on the map, then gone: 110 s without being seen at most | | drives on | ends by itself | |
| Back | "Go back to Knuckles", mark behind the store | new goal | drives | as above | |
| Knuckles again, 12 s | his words, "Space Go on" | voices | Space | goes on by itself | |
| Done | "The Grapevine bank" and the money, 3 s | the sound of a job that is done | nothing | | |
| And then | after 6 s "The town is yours. Rob a store or steal a car.", later that one aims at the clerk, the marshal, the Packard | the street | what one likes | a hint every 45 s, four in all; then nothing any more | |

## Mended on the way (changed, not compiled)
| | What was wrong | Now | File, owner |
|---|---|---|---|
| 1 | **The job ended with "Done" instead of the money**: what lay in the sack was not counted in the title | name and one's part of the sack | `BCMissionRunServer.cpp` (`Pass`), a021 |
| 2 | **After the job the only hint said "{Journal} shows all jobs", and there is none any more**: the three in Dallas are off since 11:14. It came after 30 s | after 6 s: "The town is yours. Rob a store or steal a car." | `BCUIFirstSteps.cpp`, ad8c |
| 3 | **With "Get to the car" the help box said "Get out of sight. A different car helps." or "Somebody saw you. Stop them before they reach a telephone."**: two voices, two directions | while a job has a goal, the witness is silent and the police hint waits for the wheel | the same |
| 4 | At the till of the bank: "Red means crime. Don't let anybody see you." And after 100 s "Something wrong? Press I", in the middle of the robbery | neither during a job | the same |
| 5 | On the way to Knuckles: "The Ford at the curb is yours", which leads away from him; and the keys for walking came only after it, at 25 s or later | the Ford has its mark when it is needed; the keys for walking after 6 s of standing | the same |
| 6 | Hints with keys that no longer do this: "If it says hold, keep it down", "Hold E at your friend", "Space to bandage somebody", "sleep at the Barrow filling station" (West Dallas) | one press; the last two gone | the same, `BCUIStill.cpp` |
| 7 | At the guard: "Hold Right click Aim at them", for one man, and "Hold" also for hands whose key stays down by itself | "Aim"; the mark says at whom | `BCMissionsView.cpp`, a021 |
| 8 | First start: 35 words about minutes, seconds and stuttering | ten | `BCUISubsystem.cpp`, a2f8 |

## Open, worst first
| | What | For |
|---|---|---|
| 1 | **"And then" has hints, but no goal, mark or line.** The next thing to do is a sentence that is gone after seven seconds. One mark would do: the nearest store that has not been robbed | owners decide; ad8c |
| 2 | Meetings after the bank: Mr. Frye stands on the road with his lunch pail, though he has just been robbed and the pail is out of the job; page with three answers, and he asks to be driven to the bank. The bride: page with three answers, two bars of 3 and 5 s. Both off until they are as short as the bank? (`Offers` in `DefaultGame.ini`) | a021 |
| 3 | In the bank "Aim at the guard" stays the goal while Mr. Frye fills the bag, when somebody aims at him first. Harmless, but the goal and the picture say different things | a021 |
| 4 | Whoever gets away on foot still has "Get to the car", and then "Lose the police" for 3 s with nobody there. The step should be skipped without stars | a021 |
| 5 | The marshal's greeting ("Good morning. I'm ...") can fall into Knuckles' talk: his stop is the same store. Only small talk keeps silent there; he does not ask | a7b5 |
| 6 | During Knuckles' first sentence the title of the job stands over his words for 3 s | a021 |
| 7 | "I've got a bank for you two": right only while the partner is there | words, recorded |

## Afterwards: driving, a store, the street
| Moment | On the screen | Heard | One presses | Does nothing | Does the wrong thing |
|---|---|---|---|---|---|
| Any car | "E Get in", red when it is a crime | driver: "Hey! That's my car!" | E | | burning, too fast: two seconds of why, no key |
| Driving about | keys once; after 25 s handbrake and horn | engine | W A S D | stands | a hit: people fall, stars only if somebody tells the police |
| Store, to buy | "E Buy", a page; **who isn't hurt sees all food in grey** | clerk says hello | E, choose; food heals at once | the page waits | with the gun in the hand: "Put your gun away first" |
| Store, to rob | nothing; "+ $..." with each drawer, about 4 s each, half of it when badly frightened | clerk begs | aims at the clerk | gun down: the clerk stops | shoots the clerk: E at the till, "Take money" |
| Out of the store | stars soon after | "Wanted: you ..." | drives | police come | the same store again within some days: hands go up, nothing in it, **and nobody says so** |
| Somebody in the street | "E Rob" while the hands are up | they beg | aims; after a second the wallet lies on the ground, walk over it, or E | they run off 1.2 s later, the wallet stays | aims from beyond 9 m: hands up, no wallet until one comes nearer |

**Open there:** the store that begins with a page of grey food for whoever is healthy (ad8c: other goods first, in an order that stays while the page is open); the empty store that says nothing (a286: a sentence of the clerk, "You took it all."); the wallet lies there without a mark, small and brown on a brown road, so it needs a glint (ad8c or a477); two ways to the same money, E and walking, are one too many, the button could go (a286).
