# Minds: people who want something
Written, not compiled in Unreal. The thinking half is plain C++ and **does run here**: `tools/minds-check.sh` lives 120 days with it and with the node version and compares every line of every life. They are the same, letter by letter.

**The rule for the player:** some of the people in this world are doing what you do, or the opposite, for reasons of their own. They were at it before you came, they go on when you leave, and nobody announces it.

## Lives it made (nobody wrote these; 120 days, no players)
**Pike Lomax, seed 1.** 28 March: comes in on a coal truck. "One bank, done properly, and I never have to be clever again." 1 April: with Birch Nolan, the Miners State Bank, $660; somebody there describes him well. 24 April: with Hollis Quade, the Kilgore bank, $462; described again. That was his one bank, and now he wants the road to California. The next day they are waiting for him: 41 days. He comes out with $360 and the same shoes, buys drinks for the whole House of Lords, where they all see the roll, and two weeks later folds up the map.
**Dale Gandy, seed 2.** With his brother Ray he copies the couple in the newspaper. Two groceries in March, $27 and $25. Then the Kilgore bank, $990; in Ray's story a man dies there who had only come in to pay. The paper prints Dale's letter with one word cut. On 1 April he stops buying it. Forty days honest. A ring, wrapped twice. 1 June: Lupe Ortega says yes. A stall, and a store with his own name on the glass, from the bank they never robbed.

**Three more, and what other seeds did with the same people**
| | |
|---|---|
| Grady Fenn, laid off, three to feed, leaves every morning with the lunch pail so that the street will not know | Seed 1: steals with 14 cents in his pocket, joins Ray Gandy, is caught, gives Ray's name for a softer bed. Seed 2: two jails, says that was enough, tires of counting honest days. Seed 3: stands an hour in front of the cinema and goes home; three weeks later he does it; then forty honest days, and he walks Cora Pritchard home |
| Lucas Harmon, whose brother was shot for a pay envelope | Who did it differs by seed, and two of the seven who "know" name the wrong man. Seeds 1 to 7: he goes to the police between 14 March and 28 April, five times about Ned Carrow, twice about Hollis Quade. In seed 1 he then puts a watch on the street |
| Hetty Lowe, waitress, two suitors | Seeds 1 and 2: Edwin Pryor, who brings his own spoon, and the desk she trained for. After that one wants a roll of money in her pocket, the other her name on a shop, and neither gets it |

## One mind
| Part | What it is |
|---|---|
| Traits | nerve, greed, conscience, warmth, pride, patience, loose tongue: 0 to 1, a little different in every game, and they **move**: success makes bolder, crime wears the conscience, being broke with children wears it faster, kindness mends it |
| Skills | hands, guns, wheels, charm; grow with use |
| Means | cash, gun, car, truck, still, tools, ring, stall, shop, land |
| Relations | feelings -100 to 100 towards people and players; crew, love, spouse, debts |
| Knowledge | at most 14 beliefs with a source, an age and a certainty: what lies in a till, who robbed what, who is sought, who has a roll, who shot a brother. Second hand is less sure and sums are off by up to a quarter |
| A standing goal | an *ambition*: two to four milestones, with a next one after it is reached or given up. 30 of them |
| Something that came up | at most three *urges*: a score to settle, a friend to warn, a debt, somebody with too much money |
| One plan | steps backwards from the milestone |

**Choosing.** First what matters most: the ambition, or being broke, or the law being close, or an urge. Then `Solve` works backwards: which of the 71 things to do gives that, what does each need first (money, a gun, a car, a second man, having looked the place over), down to five steps. Each way has a cost in *feeling*: hours (the impatient mind them more), fear (chance times how bad, by nerve), shame (by conscience), pride, distance. The cheapest wins, if it is worth the goal.
The chance is what the trade says, corrected by what happened to **them**: three jobs that went well make the fourth look safe. That is how criminals fall. Some things are out of the question for a conscience; the line moves with need. Just below it somebody stands in front of a shop for an hour and goes home (`tempted`).
**Doing.** Each thing has hours, a place and a time of day, and ordinary work lies between two tries. What comes of it is decided by the real state of the place, not by what they believed.
**Changing.** Somebody was there first, a partner talked, the money was twice what he said: the plan falls and they think again. Weeks without a milestone, and they let it go; the next goal comes after some quiet days.

## Who
- **24 criminals and one deputy**, invented (`people.js`): sixteen from the start, eight who get off a train later, then newcomers with invented names. No group of people is tied to crime; nobody is under 19.
- **18 invented citizens** with as much of a will: a shop, a choir, a seat on the county board, the road west, a brother's killer, a column, a watch, honest again.
- **114 residents.** 81 with a goal written for them, the rest by their traits. `bound` ones (missions need them as they are) think, talk and strive, but nothing in their lives changes for good. **No resident breaks the law, goes to jail or leaves**, because BCLife cannot yet show that.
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
While somebody has a body near players, **no roll kills or arrests them** (`bLive`): that is for the street to settle. A hold-up in front of you is a man with a gun out, a clerk with his hands up, eleven seconds, running, a telephone, a car of deputies.

## Safe for the game
- Per place: banks once in 40 days, shops once in 14 or more if it happened before; one robbery in four days in a town, two in Dallas; one bank in 15 days altogether. The purse of a place never goes below 70% by them, and comes back by a day's takings.
- Never a place that a mission holds, that the crew has begun to prepare, that is boarded or in mourning, or with players in the street unless the robber really stands there.
- At most one bystander in 12 days dies by them, with an invented name and a consequence. One person crosses the line in 10 days at most. One family leaves in 10 days.
- Fifteen busy criminals at most; empty rooms are let again after eight days. Grudges end after 20 days or one settling; watches fade when nothing happens.
- A mission never changes the date, and neither does this.

**Numbers, 120 days, six seeds for each kind of player**
| Players | Criminals free | Banks | Shops | Safes | Arrests | Dead | Reformed | Blamed wrongly | Beaten to it | Tills, all together, never below |
|---|---|---|---|---|---|---|---|---|---|---|
| none | 10 to 19 | 2 | 2.8 | 13 | 16 | 0.3 | 4 | 0.2 | 6 | 88% |
| quiet | 10 to 20 | 2.2 | 2.7 | 10 | 13 | 0 | 2 | 2.3 | 8 | 85% |
| loud | 7 to 18 | 1.8 | 2.2 | 10 | 15 | 0.7 | 2 | 3 | 12 | 77% |
| kind | 11 to 20 | 2.2 | 3.2 | 13 | 14 | 0.3 | 10 | 2.7 | 8 | 88% |
| rough on people | 9 to 19 | 2 | 2.5 | 12 | 19 | 3.7 | 3 | 0.3 | 7 | 86% |
On average 45 to 50 goals are reached and 58 to 63 given up. Two worlds of 800 days with loud players ran neither dry nor away (10 to 22 criminals).
**Weak points.** After a few months many people arrive at the same handful of quiet goals (the mare at the fairground above all); more ambitions in `ambitions.js` are the cure and need no code. Player styles in the simulation are rough guesses. Everything about bodies, scenes and talk is unplayed.

## Files
| | |
|---|---|
| `src/content/minds/methods.js ambitions.js people.js lives.js lines.js` | what can be done, wanted, who, and every word. Format at the top of `_kit.js`; exported as `minds.json` |
| `_engine.mjs`, `_sim.mjs`, `_lint.mjs` | the rules, the proof, the checks |
| `BCMindTypes.h`, `BCMindCore`, `BCMindDeeds`, `BCMindSave` | the same rules in C++. **Change both, then `tools/minds-check.sh`** |
| `BCMindSubsystem` | server: clock, players, what reaches the minds, what their deeds do |
| `BCMindBody`, `BCMindTalk`, `BCMindData`, `BCMindDev` | bodies and scenes, words, reading the files, console |
| `BCMindPlayerComponent` | the conversation, to its player only |
| `BCMindInterface.h`, `BCMindStateComponent` | for other modules. Requests to them: `INTEGRATION.md`, "Minds" |

`node src/content/minds/_sim.mjs seeds=1,2 style=kind show=5`, `who=pike_lomax`, `days=700`, `stats=1`.
**Console, on the host:** `BC.Mind` lists everybody; `BC.Mind pike follow` keeps goal, plan, reasons, the way not taken, knowledge with sources, and the story on the screen; `BC.Mind off`.
**A new ambition** is a line of milestones and four sentences; **a new thing to do** one line in `methods.js` with `do=gain` and a `tale`. Only new kinds of consequence need code, twice.

## Cost, network, saving
- Measured outside Unreal on a loaded four-core machine: 500 turns a game day, 2 to 4 microseconds each, one in a thousand above 60. A game day is 24 minutes, so this does not show in a frame. After sleeping, at most 0.15 ms a frame until it has caught up; no bodies are made meanwhile.
- Estimate for the bodies: at most 22, four looks a second, one route a step: under 0.1 ms, besides what BCAI people cost.
- Guests get people, lines and papers as always, and their own conversation (about 500 B a line). Late joiners need nothing else.
- Save: 50 KB late in the game, far above the 8 KB we aim for; rewritten once a game hour. Plans are not saved: everybody makes up their mind again. A report that has not reached an office when the game ends is lost.
- Deterministic from seed and events in the core. What bodies do near players is an event like any other.

## Check when compiling
- `TArray<TUniquePtr<FMind>>` in a class exported with `BCAI_API` (copying is deleted for that reason); nested plain structs and `enum class` in a header that UHT reads.
- `FName(FName, int32)` for `crowd_<n>`: number + 1. `FCString::Strtoui64`. `FMath::CountBits`.
- `FJsonObject::Values`: the key is read as `FString(Pair.Key)`.
- `FTimerDelegate::CreateWeakLambda` with a timer handle that goes out of scope.
- `FString::Printf` with `%u` and `%-22s`; `Replace` with `ESearchCase`.

## Test plan
1. `BC.Mind`, `BC.TimeScale 600`: people change place and plan. `BC.Mind lomax follow` until he has robbed something; the paper next morning; the place shut and guarded.
2. Walk behind somebody from 400 m to 5 m and away again: no blink, no jump. Ask what they are doing, as a stranger and after $20.
3. Stand in a shop when one is held up. Shoot him, stop him, or watch. `BC.Mind` afterwards.
4. Case a bank and do nothing for weeks. Say yes to a proposal, do the job, do not pay.
5. Rob a passer-by without a mask, walk round the block: they know you. Save, load: still.
6. Kill Grace Brown, wait for her successor, `BC.Mind grace_brown`: another person.
7. Two and six clients, `Net PktLag=100 PktLoss=2`: two talk to one person; the host sleeps for a week; the host leaves.
