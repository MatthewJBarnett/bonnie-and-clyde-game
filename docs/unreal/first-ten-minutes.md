# The first ten minutes, word by word
The way of somebody who knows nothing, alone, from the first page to "Your share". Read from code and data on 31 December 2026, **not played**. The bank job alone is about fifteen minutes, so the second half goes beyond ten.

**The times** begin when the character is chosen. In scenes and talks they are worked out from the length of the lines (0.8 s and 0.058 s for each letter; a recording has its own length). Everything between depends on how fast somebody walks, so there only the length of the talk is given. Keys are those of somebody with a mouse.

## Before the game
| What is on the screen | What to do | Clear? |
|---|---|---|
| Once: "How do you play?" With a mouse, On a laptop without a mouse, With a gamepad | choose | yes |
| "New or saved game" | choose | yes |
| "First: who can join you?", then "Start a new game" | "Nobody. I'm playing alone" | yes |
| "Choose your character": ten posters, a text, a special skill | click one | yes. The line above the posters was too long and spoke of the main story, which this game doesn't have: shortened. **Open:** the page promises a special skill, but its key X is off until somebody turns on "More keys" |

## The first minute
| Second | On the screen | Heard | Clear? |
|---|---|---|---|
| 0 to 3 | the street, or a dark screen | | |
| 3 | "Grapevine, Texas, 29 May 1933" for 4.5 s. Below on the right "Hold [Space] Skip" | | yes |
| 3 to 11 | the words below | "Good morning, everybody in Grapevine, Texas. It's Monday, May 29th, 1933. One in four American workers has no job." | yes |
| 11 to 24 | the words below | who you are, then who is with you | yes |
| 24 to 31 | the words below | "That's the Home Bank of Grapevine. Knuckles Doyle has a plan to rob it, and he needs help." | yes |
| 31 to 37 | the words below | "Knuckles is waiting for us in front of the store. Let's go and hear what he wants." | yes |
| 37 | NOW: "Go to Knuckles Doyle in front of the store in Main Street. He has a job for you. (… yards ahead of you)". A list of keys at the side | | yes: what and where |
| 37 to 46 | hint: "Follow the red line on the small map to the star. Walk up to the person under it and press [E]." | | yes: how. It had 33 words for nine seconds of walking; now 20 |
| 46 to 54 | hint: "The Ford at the curb is yours. You need it later: walk to its door and press [E] to get in. [M] opens the map." | | yes. "Later" is new: before, the second hint led away from the first |
| 58 or later | hint with the keys for walking, if somebody stands still for four seconds | | late, but the list at the side has them |
| 67 and later | after 30 s without getting nearer: "Follow the red line on the small map. It leads to the mark." | | yes |

At Knuckles: "[E] Talk about a job". The page: "A job for you", "LUNCH", two sentences, what it takes and pays, "Accept the job", "Not now". Clear.

## The job, step by step
"Task" is what stands at the top left. After 30 s without anything new a second sentence comes below it. All of them are in `src/content/missions/_steps.js`.

| | Task | Talk | Clear? |
|---|---|---|---|
| 1 | Listen to Knuckles Doyle. He tells you about the bank | 35 s, 6 lines | yes. [Space] goes on |
| 2 | Go to the yellow mark in Main Street and look at the bank from there | 8 s | **Clyde says "Leave your gun in the car. Today we only look around." Nobody can do that.** The task doesn't ask for it, and the next one says "Don't take out a gun" |
| 3 | Go into the bank and hold [E] at Mr. Frye to open an account | 20 s | yes |
| 4 | Look straight at the safe behind the counter and stand still for two seconds | 12 s | yes. The second sentence now says that one has to stay in the bank |
| 5 | Hold [E] at the guard to talk to him. He sits to the right of the front door | 12 s | yes |
| 6 | Leave the bank and walk around it to the back door | 17 s | yes |
| 7 | Question: one road out, prepare one thing: the wire, a second car, the hay wagon | | yes. The game stands still |
| 8a | Hold [E] at the telephone pole behind the bank to cut the wire | 13 s | yes |
| 8b | Get into the red-brown Chevrolet near the store and drive it to Dove Road. Then: Drive back to the bank | 13 s | yes. Whoever drives the Chevrolet there needs another car for the way back. Clyde says that the other one follows in your car; whether it really comes has to be played |
| 8c | Get on the hay wagon by the store and drive it to the yellow mark on the road out of town. Then: Go back to the bank | 14 s | yes |
| 9 | Question: front door, bank examiner, or tonight | | yes |
| | **The front door** | | |
| 10 | Walk to the front door of the bank. Don't take out your gun yet | 9 s | yes |
| 11 | Go in and hold [Right click] to point your gun at the guard. Don't shoot | 16 s | yes. The second sentence sent people to the weapon wheel; now it says that aiming takes the gun out |
| 12 | Point your gun at Mr. Frye and press [E]. He puts the money in your bag | 13 s | yes. The second sentence had 45 words and two ways to do it, in the middle of a robbery; now one way and 20 words |
| 13 | Question: open the safe, leave, or say goodbye | | yes |
| 14 | Go behind the counter and hold [E] at the safe to kick it open | 14 s | yes. "At the side of the counter" is now "to the left" |
| | **The bank examiner** | | |
| 10 | Go into the bank and hold [E] at Mr. Frye. Say you are from the state | 19 s | yes. Two questions follow; the second has 14 seconds |
| 11 | Wait while Mr. Frye opens the safe | 15 s | yes |
| 12 | Go behind the counter and hold [E] at the safe to take the money. Then: Hold [E] at Mr. Frye to sign his receipt | 14 s, 5 s | yes |
| | **Tonight** | | |
| 10 | Get in a car and park at the yellow mark down the road. You wait there until 11 at night | 11 s | yes |
| 11 | Get to the back door of the bank. The guard must not see you | 5 s | yes |
| 12 | Press [E] at the back door to pick the lock. Then: Go in and press [E] at the safe to open it with the dial | 10 s | yes. The keys stand on the screen of the lock |
| | **For all** | | |
| 15 | Run to a car and get in with [E] | | yes |
| 16 | Drive to the yellow mark on the road out of town, or to the Chevrolet, or through the gap beside the hay wagon | 5 to 17 s | yes |
| 17 | Get away from the police | | yes |
| 18 | Drive to the Trinity Boxing Gym in Dallas and give Knuckles Doyle his share | | yes. About a mile |
| 19 | Listen to Knuckles Doyle | 15 to 20 s | yes |
| 20 | The page "Job done": cash, time, dead, four medals, "Continue" | | yes. "Dead" is now "People killed" |

In all about three and a quarter minutes of talk with the wire, whichever way one goes in.

## What was found
**Mended in words:** the line above the posters, two hints, six sentences of the job, one word on the page "Job done".

**Open:**
| | What | Who |
|---|---|---|
| 1 | `JobIcon` is used three times in `BCPagesGame.cpp`, and nothing in the source declares it: it can't compile. The picture `i_goal` in the same list doesn't exist | jobs, interface |
| 2 | Texts say "yellow mark". Over things it is light orange; on the map every mark is dark red (`SBCMap.cpp`) | interface |
| 3 | The special skill on the character page has no key until "More keys" is on | controls |
| 4 | "Leave your gun in the car": a recorded line that asks for something nobody can do. Only a new recording helps | texts |

**Keys:** no text on this way names a wrong key. One text in `BCPagesGame.cpp` has "Esc" written by hand; it is right as long as Esc stays Esc.
