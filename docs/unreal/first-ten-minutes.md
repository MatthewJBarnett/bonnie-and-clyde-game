# The first ten minutes, moment by moment
Somebody alone, with a mouse, who has never seen the game. Read from code and data of `next` (`807f0f1b2`, the third state) on 31 December 2026, 13:40 UTC, with the small mends below; **not played**. The bank job itself has been played to its end by a test in `next-app-1`; the intro, the second job and the new partner by nobody. Seconds in talks are worked out from the letters (0.058 s each and 0.9 s of pause). "Text" counts what stands on the screen at the same time: three at most.

## The way
| Moment | On the screen | Heard | One presses | Does nothing for a minute | Does the wrong thing |
|---|---|---|---|---|---|
| Double click | the first time of all, minutes of preparing: a picture and one line | nothing | nothing | goes on by itself | Space: begins at once, the picture stutters for a while |
| First page | New game, Join a friend, Settings, Quit; after the first game Continue on top | music of the first page | New game | the page waits | Join: Esc comes back |
| Black | a picture with a caption | | nothing | ends by itself, 45 s at most | |
| Ten characters | ten posters, "Choose your character" | | click | waits | Esc keeps the one who is marked |
| Intro, 14.5 s | the street and "GRAPEVINE, TEXAS 1933" for 4 s; the two at their Ford; Knuckles, who nods. "Hold Space Skip" at the lower edge | three short lines, one after the other | nothing | plays to its end | skips: black for half a second, then in the street; the title stays until its 4 s are over, and the goal waits for it |
| 0 s of play | goal "Go to Knuckles Doyle" for 5 s, line, mark over him, 18 m away. Text: 1 | new goal | walks | after 4 s the keys for walking; after 60 s the goal again; after 100 s "Something wrong? Press I and tell us." | gets into a car: the line stays; the keys for driving |
| At Knuckles | "E Talk" from 3 m | the marshal waits with his good morning | E | nothing; he waits | shoots at him: no shot for the first second |
| Knuckles talks, 28 s | his words, "Space Go on". Text: 2 | the voices, and nobody else | Space for the next line | the talk goes on by itself | walks away: that is a no, he can be asked again |
| To the bank | "Go to the bank", mark in front of the door | new goal; music | walks across the street | after 30 s the mark lights up and the goal comes once more | with the gun out: the marshal, if he sees it |
| In the bank, gun away | "Aim at the guard", mark on him; within 10 m "Hold [Right click] Aim" | music | right button at the guard, 0.7 s | everybody waits | shoots the guard: it goes on |
| The guard has given up, 15 s | four sentences, "Space Go on"; the goal waits until they are over | guard and clerk; **the cries of the customers wait** | Space, or aims at Mr. Frye meanwhile | goes on by itself | |
| In the bank, gun out already | "Get the money" at once, the guard is skipped | one cries out, the others hold their breath | aims at Mr. Frye | an armed guard who is not aimed at shoots after about 3 s | |
| The money | "Get the money", mark at the till, "+ $..." with each drawer | bills, the drawer | keeps aiming, or E at the till | without a gun pointed at him he stops | shoots Mr. Frye: E at the till does it |
| Out | "Get to the car", mark on one's own Ford; stars | alarm; other music | E at any car | after 30 s mark and goal again | any other car counts as well; away on foot without stars: the step is over |
| Police | "Lose the police"; at the wheel for the first time the keys, then "Get out of sight. A different car helps." | sirens | drives | they come: arrest at one star, shots from two | arrested or dead: some seconds, then "Try again" from the car |
| Got away | the stars go: 54 s in the test, 110 s unseen at most | | drives on | ends by itself | |
| Back | "Go back to Knuckles", mark behind the store | new goal | drives | as above | |
| Knuckles again, 14 s | his words, "Space Go on" | voices | Space | goes on by itself | |
| Done | the name and the money, 3.5 s | the sound of a job that is done | nothing | | |
| And then | goal "Go to Opal Reeves", mark behind the newspaper, about 45 m from the bank | the street | walks | after 60 s the goal comes again | goes into a store: only there the hint how one robs it |
| Opal talks, 27 s | her words: three long sentences of eleven to thirteen seconds | her voice | Space | goes on | begins and walks away for good: then "Rob a store" |
| Second job | "Photograph the men at the bank"; from 20 m "E Take picture" | | E, once they are in view | they stand there | shoots at once: when Finn or Teddy dies, "Try again" |
| The picture is taken, 20 s | what the four men say, "Space Go on" | four voices | Space | goes on; **nobody shoots yet** | |
| Three against one or two | "Stop the fake deputies 0 / 3", a red mark on each | "Leave them alone!", shots, other music | shoots | they shoot | dead: "Try again" from here |
| Back to her | "Take the picture to Opal Reeves" | one sentence, 7 s | walks | | with police behind: she takes it all the same |
| After that | "Rob a store", until one has been robbed or one drives out of town | new goal | walks in, aims at the clerk | after 60 s the goal again | |

## Afterwards: driving, a store, the street
| Moment | On the screen | Heard | One presses | Does the wrong thing |
|---|---|---|---|---|
| Any car | "E Get in", red when it is a crime | driver: "Hey! That's my car!" | E | burning, too fast: two seconds of why, no key |
| Driving about | keys once; after 25 s handbrake and horn | engine | W A S D | a hit: people fall, stars only if somebody tells the police |
| Store, to buy | "E Buy", a page; **who isn't hurt sees all food in grey** | clerk says hello | E, choose; food heals at once | with the gun in the hand: "Put your gun away first" |
| Store, to rob | "Get the money", "+ $..." with each drawer; five of the 22 also have a safe: "Open the safe or leave" | one cries out, the clerk begs | aims at the clerk | shoots the clerk: E at the till, "Take money" |
| Out of the store | "Get away" as long as somebody comes or there are stars, then the next goal | those outside run | drives | the same store again: "Closed until tomorrow" at its door |
| Somebody in the street | hands up, they throw the wallet | they beg | aims, walks over it | aims from beyond 9 m: hands up, no wallet until one comes nearer |

## Mended on this round (changed, not compiled)
| | What was wrong | Now | File |
|---|---|---|---|
| 1 | **Two voices at once:** up to three people in the street or in the bank could cry out while Knuckles, Opal or the guard was talking | they keep silent while the job talks; police orders are still given | `BCNPCCharacter.cpp` (`Say`) |
| 2 | The marshal could say good morning into Knuckles' words | he waits until the talk is over | `BCMarshalSubsystem.cpp` |
| 3 | **A goal that points to nothing:** after a store "Get away" could stand there for up to four minutes with nobody after one, as long as one stayed within 90 m, and it hid the next goal | it goes when no police are on the way and there are no stars | `BCWalletComponent.cpp` |
| 4 | "Follow the yellow line on the map." came first, although Knuckles stands 18 m away and the intro has just shown him; the keys for walking had to wait for it | not said within 40 m, the keys come after 4 s | `BCUIFirstSteps.cpp` |

## Open, worst first
| | What | For |
|---|---|---|
| 1 | After the picture 20 s of talk among men with guns, who wait politely. Two sentences would do ("Wait until they have the pistols ..." and "Teddy, this pistol isn't real.") | a021 |
| 2 | Opal's first talk is 27 s in three pieces; nobody can hear from it that one now goes to the bank with a camera | a021, words recorded |
| 3 | Three men with a shotgun, a rifle and a revolver against one or two: nobody has tried how hard that is | a test |
| 4 | The page of a cafe begins with grey food for whoever is healthy | ad8c |
| 5 | The bride with the flat tire: a page with three answers, two bars; not as short as the rest | a021 |
| 6 | "I've got a bank for you two": right only while the partner is there | recorded |
