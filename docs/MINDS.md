# Minds: people who want something
Written, not compiled in Unreal. The thinking half is plain C++ and **does run here**: `tools/minds-check.sh` lives months or years with it and with the node version and compares every line of every life. They are the same, letter by letter.

**The rule for the player:** some of the people in this world are doing what you do, or the opposite, for reasons of their own. They were at it before you came, they go on when you leave, and nobody announces it.

## Lives it made (nobody wrote these; no players)
**Leona Marsh, seed 2, two years.** 1 March 1932: "My husband left me a hat and a debt. In a year I want them to owe me." 20 March: a gun, for snakes. The next evening she waits for Finch Tolbert in the dark: $42, and 31 days. She says that was enough, and is honest for forty days. Then she prints money. The President keeps coming out worried; in August she throws the plates into the lake. A course by mail, six days in jail in the middle of it, a diploma with an eagle. In the new year she thinks of the man who took nine days in the dark for her tobacco, and pays for a lawyer nobody had asked for. Two more short stays; on 6 August 1933 she sells what will not fit and drives west with $132.
**Dale Gandy, seed 1, four months.** With his brother Ray he copies the couple in the newspaper. Two groceries, $34 and $35. The paper prints his letter with one word cut, and blames him for a cement works while he is asleep. On 28 March the Merchants & Optimists Bank, $528, and a headline with the name spelled right. The same day he wants something else: to be the man this town asks. By 18 May somebody else sits at the corner table, and he tells Ray that he is done.

**The same people in other seeds**
| | |
|---|---|
| Dale Gandy | Seed 2: warns Ray twice not to sleep at home, stops buying the paper, tries the river, 26 days. Seed 3: Kilgore bank with Ray, forty loads across the river |
| Lucas Harmon, whose brother was shot for a pay envelope | Seed 1: goes to the police about Ned Carrow, and they find the watch. Seeds 2 and 3: about Hollis Quade, and it was not Hollis Quade. After that a garden, a watch on the street, an evening class |
| Hetty Lowe, waitress, two suitors | Seed 1: Tom Garrity, the desk she trained for, and a very small chair. Seeds 2 and 3: Edwin Pryor and the desk; in seed 2 the map is out on the table within two weeks |

## One mind
| Part | What it is |
|---|---|
| Traits | nerve, greed, conscience, warmth, pride, patience, loose tongue: 0 to 1, a little different in every game, and they **move**: success makes bolder, crime wears the conscience, being broke with children wears it faster, kindness mends it |
| Skills | hands, guns, wheels, charm; grow with use |
| Means | cash, gun, car, truck, still, tools, ring, stall, shop, land |
| Relations | feelings -100 to 100 towards people and players; crew, love, spouse, debts |
| Knowledge | at most 14 beliefs with a source, an age and a certainty: what lies in a till, who robbed what, who is sought, who has a roll, who shot a brother. Second hand is less sure and sums are off by up to a quarter |
| A standing goal | an *ambition*: two to four milestones. 56 of them |
| Something that came up | at most three *urges*: a score to settle, a friend to warn, a debt, somebody with too much money |
| One plan | steps backwards from the milestone |

**Choosing.** First what matters most: the ambition, or being broke, or the law being close, or an urge. Then `Solve` works backwards: which of the 99 things to do gives that, what does each need first (money, a gun, a car, a second man, having looked the place over), down to five steps. Each way has a cost in *feeling*: hours (the impatient mind them more), fear (chance times how bad, by nerve), shame (by conscience), pride, distance. The cheapest wins, if it is worth the goal.
The chance is what the trade says, corrected by what happened to **them**: three jobs that went well make the fourth look safe. That is how criminals fall. Some things are out of the question for a conscience; the line moves with need. Just below it somebody stands in front of a shop for an hour and goes home (`tempted`).
**Doing.** Each thing has hours, a place and a time of day, and ordinary work lies between two tries. What comes of it is decided by the real state of the place, not by what they believed.
**Changing.** Somebody was there first, a partner talked, the money was twice what he said: the plan falls and they think again. Weeks without a milestone, and they let it go.
**Chapters.** What happens changes what somebody wants (`chapters.js`): a wedding, a fright, a funeral, jail, a birthday from 46 on, money, or a month without any. Each has its own wishes: after a wedding a house or a cradle, after a fright a will or a far town, after jail an honest trade or a debt to a man in the next cell. Fear and grief can break off a goal at once. Otherwise there is a quiet season first, then what follows from the last goal, weighed by who they are (`leaning`). The same goal does not come back within 18 months.

## Who
- **24 criminals and one deputy**, invented (`people.js`): sixteen from the start, eight who get off a train later, then newcomers with invented names. No group of people is tied to crime; nobody is under 19.
- **18 invented citizens** with as much of a will: a shop, a choir, a seat on the county board, the road west, a brother's killer, a column, a watch, honest again.
- **114 residents.** 81 with a goal written for them, the rest by their traits. Whoever a mission names is **needed** until every such mission is over (`FindNeeds`, `SetNeeded`): never a criminal, never in jail, never away. The `bound` among them also do not change for good before that; the six `essential` ones never.
  The others may cross the line, sit (90 days at most) or leave and come home after 6 to 17 weeks. At most four criminals among them; when four are away the jail is full and there is a fine, so five at once is the most (a couple leaves together). They never die off screen. Every ten days the Depression finds one of them: a note called, a doctor's bill, a fire.
  **Why somebody is gone** can be asked in their town ("What became of ...?"). Those close to them know the true reason out of their life (`Reason`: poor, talked into it, greed, a mistake, grief, love, fright, a dream); others name somebody who would know.
- **Strangers.** Every passer-by has a small life: from which door, to which door, why, and what they carry, all from the walk they are really on. Ask twice, give, rob or threaten, and they become a full mind with their own name (at most 40; the one it meant least to is forgotten).
- **After a death.** `IBCRippleInterface::GetStandIn` names who takes a dead resident's place; that person gets a new mind behind the same resident id, so nobody exists twice. A dead, jailed-for-years or departed criminal's route, runners and gang go to the hungriest mate or rival (`Inherit`); his own shop to somebody who was saving for one.

## How they touch the world and the crew
| They do | You notice |
|---|---|
| rob a bank, a shop, a safe | the till is empty for you too, the place shut and guarded, a story in the paper, and somebody who says "Eleven cups of coffee I had in that place, and then you walk in" |
| case it | a man buying string, one piece at a time; in his coat a pencil plan with the guard's hours |
| are not seen | the paper puts somebody's name on it: another crook's, or, if you are famous, **yours** |
| you are not seen | the police call on one of them about it, and he remembers |
| need a second man | he comes up to you: "I've got a thing, and it needs two." Go, and he is your second man for one job. Pay his share, or a day and a half later he is an enemy |
| hear that you have money | a stranger in the evening: "I hear you had a good week" |
| like you, or not | "Don't sleep where you slept last night", or a tip to the office that looks after that street |

Players can also pass on a place they have cased, sell somebody, rob them, give money. Twenty dollars at the right moment turns about one criminal in three (`turned`): with a kind player 10 reform in 120 days, with a loud one 2.
**Legible.** Strangers get a cover story that fits (`cover:`), friends the truth (`say:`), and two partners in earshot speak of the real plan (`hear:`).

## Nobody knows what has not reached them
| From | How |
|---|---|
| their own eyes | being at the place at that hour; an open face, not a mask |
| each other | two people at the same place pass on one thing, never about friends, never about themselves; crooks do not tell strangers what they have looked over |
| the paper | the next morning, three in four of the town, two in five elsewhere |
| **the word** | whose work a player's deed was, only when `IBCWordInterface::TownKnows` says their town has it. `IBCRecordInterface` tells the core that a till is empty, never whom to blame |

**What minds do goes back the same way.**
1. The deed is written into the record like the crew's (`WriteDeed`: bank, shop, safe, truck, car, wallet, beating, killing), with the ids of the minds as `Doers`. So Ripples empties the till, docks the wages and lets families grieve (`bOthers`: none of it is laid at the crew's door).
2. One note goes to one place: the office that looks after the street, by telephone; with the wire down an hour and a half later; for a safe opened by night when the shop opens. It names whom people there *think* it was: nobody, a criminal (`Suspect`), or a famous player who was in bed (`Names`, `bWrong`).
3. Everything after that is `BCWord`: wires, mail, gossip. A paper prints a story only once the note lies on **its** desk, with the name that stands on that copy. Cut the wire or take the page, and Joplin never reads of it.

A tip about a player is a `Sighting` of where they really saw them, at most a day old. Beatings, hijacked trucks and robbed wallets are recorded, but these people do not go to the police with them.
Also applied: BCAI's passers-by and street police now go by the word (`UpdateRecognition`, `OfficeKnows`, `SawCrimeOf`).

## Three levels, one mind
| | What runs |
|---|---|
| Far | `BCMind::FCore`: hours and places. A walk takes as long as real legs need at 60 game seconds a second |
| Within 450 m | the same share of the same trip, along the real road |
| Within 140 m | a body with the existing behaviours. It decides nothing: it carries out the step, and the clock of that step waits for its legs (`Hold`). Made and removed only unseen |
**Off the stage** (`BCMindLeave`): nobody disappears in view. Who is done here walks away. Who is arrested is led to a parked county car within 60 m and driven off, or to a station within 90 m, or sits down and waits; all are removed once no player has seen them for a second.
While somebody has a body near players, **no roll kills or arrests them** (`bLive`): that is for the street to settle. A hold-up in front of you is a man with a gun out, a clerk with his hands up, eleven seconds, running, a telephone, a car of deputies.

## Safe for the game
- Per place: banks once in 40 days, shops once in 14 or more if it happened before; one robbery in four days in a town, two in Dallas; one bank in 15 days altogether. The purse of a place never goes below 70% by them, and comes back by a day's takings.
- Never a place that a mission holds, that the crew has begun to prepare, that is boarded or in mourning, or with players in the street unless the robber really stands there.
- At most one bystander in 12 days dies by them, with an invented name and a consequence. One person crosses the line in 10 days at most. One household leaves in 25 days.
- Fifteen busy criminals at most, and no newcomer while 24 are free; empty rooms are let again after eight days. Grudges end after 20 days or one settling; watches fade when nothing happens.
- A mission never changes the date, and neither does this.

**Numbers, 120 days, six seeds for each kind of player**
| Players | Criminals free | Banks | Shops | Safes | Arrests | Dead | Reformed | Blamed wrongly | Beaten to it | Tills, all together, never below |
|---|---|---|---|---|---|---|---|---|---|---|
| none | 10 to 24 | 1.8 | 3.3 | 12 | 14 | 0.2 | 3 | 0.3 | 5 | 88% |
| quiet | 9 to 23 | 1.9 | 3 | 11 | 14 | 0.3 | 4 | 2.8 | 6 | 85% |
| loud | 10 to 22 | 1.2 | 2.7 | 10 | 14 | 0.2 | 3 | 2.2 | 6 | 76% |
| kind | 11 to 24 | 2.1 | 2.8 | 10 | 13 | 0.5 | 12 | 1.2 | 6 | 88% |
| rough on people | 10 to 22 | 1.5 | 2.8 | 12 | 20 | 3.7 | 4 | 0.8 | 4 | 86% |

On average 42 to 46 goals are reached and 20 to 22 given up.
**24 months**, two seeds for each of none, loud, kind, rough: 10 to 31 criminals free, tills never below 78%, 480 to 600 goals reached, 180 to 280 given up. 2 to 4 goals in a hundred are one the same person has had before (before chapters most were); a quarter to a third begin because of something that happened. At most four residents away at once.
**Weak points.** Criminals begin more than they finish. Reforming with a kind player is common in the long run (about 95 times in two years, often the same people). Player styles in the simulation are rough guesses. Everything about bodies, scenes and talk is unplayed.

## Files
| | |
|---|---|
| `src/content/minds/methods.js ambitions.js seasons.js chapters.js people.js lives.js lines.js` | what can be done, wanted, who, and every word. Format at the top of `_kit.js`; exported as `minds.json` |
| `_engine.mjs`, `_sim.mjs`, `_lint.mjs` | the rules, the proof, the checks |
| `BCMindTypes.h`, `BCMindCore`, `BCMindDeeds`, `BCMindSave` | the same rules in C++. **Change both, then `tools/minds-check.sh`** |
| `BCMindSubsystem` | server: clock, players, what reaches the minds, what their deeds do |
| `BCMindBody`, `BCMindLeave`, `BCMindTalk`, `BCMindData`, `BCMindDev` | bodies and scenes, words, reading the files, console |
| `BCMindPlayerComponent` | the conversation, to its player only |
| `BCMindInterface.h`, `BCMindStateComponent` | for other modules. Requests to them: `INTEGRATION.md`, "Minds" |

`node src/content/minds/_sim.mjs seeds=1,2 style=kind show=5`, `who=pike_lomax`, `days=700`, `stats=1`.
**Console, on the host:** `BC.Mind` lists everybody; `BC.Mind pike follow` keeps goal, plan, reasons, the way not taken, knowledge with sources, and the story on the screen; `BC.Mind off`.
**A new ambition** is a line of milestones and four sentences; **a new thing to do** one line in `methods.js` with `do=gain` and a `tale`. Only new kinds of consequence need code, twice.

## Cost, network, saving
- Measured outside Unreal on a loaded four-core machine: 500 turns a game day, 2 to 4 microseconds each, one in a thousand above 60. A game day is 24 minutes, so this does not show in a frame. After sleeping, at most 0.15 ms a frame until it has caught up; no bodies are made meanwhile.
- Estimate for the bodies: at most 22, four looks a second, one route a step: under 0.1 ms, besides what BCAI people cost.
- Guests get people, lines and papers as always, and their own conversation (about 500 B a line). Late joiners need nothing else.
- Save: 12 KB after four months, 16 to 20 after two years (about 9 zipped); rewritten once a game hour. Everybody is made again from content and seed; the text holds goals, relations and what has become different, in base 36. Plans, small feelings and most memories are not in it: everybody makes up their mind again. An older save (`minds1`) starts the minds afresh. A report that has not reached an office when the game ends is lost.
- Deterministic from seed and events in the core. What bodies do near players is an event like any other.

## Check when compiling
- `TArray<TUniquePtr<FMind>>` in a class exported with `BCAI_API` (copying is deleted for that reason); nested plain structs and `enum class` in a header that UHT reads.
- `FName(FName, int32)` for `crowd_<n>`: number + 1. `FCString::Strtoui64`. `FMath::CountBits`.
- `FJsonObject::Values`: the key is read as `FString(Pair.Key)`.
- `FTimerDelegate::CreateWeakLambda` with a timer handle that goes out of scope.
- `FString(&Text[At])` from a `TCHAR` array, `switch` on a `TCHAR`; `TMap::CreateIterator` with `RemoveCurrent`; `FJsonValue::Type` with `EJson`.
- `FString::Printf` with `%u` and `%-22s`; `Replace` with `ESearchCase`.

## Test plan
1. `BC.Mind`, `BC.TimeScale 600`: people change place and plan. `BC.Mind lomax follow` until he has robbed something; the paper next morning; the place shut and guarded.
2. Walk behind somebody from 400 m to 5 m and away again: no blink, no jump. Ask what they are doing, as a stranger and after $20.
3. Stand in a shop when one is held up. Shoot him, stop him, or watch. `BC.Mind` afterwards.
   Let deputies arrest him: stay and watch, then turn away. With and without a county car, on two clients who look from different sides.
4. Case a bank and do nothing for weeks. Say yes to a proposal, do the job, do not pay.
5. Rob a passer-by without a mask, walk round the block: they know you. Save, load: still.
6. `BC.Mind` until a resident is in jail; ask two people in that town why: one knows, one sends you on. Kill Grace Brown, wait for her successor, `BC.Mind grace_brown`: another person.
7. Two and six clients, `Net PktLag=100 PktLoss=2`: two talk to one person; the host sleeps for a week; the host leaves.
