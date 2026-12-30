# Ripples: what you did goes on without you
Written, not compiled. The arithmetic runs in node, and the C++ of it, built against small stand-ins for the engine's containers, gives the same numbers to the last digit ("Proof").

**The rule for the player:** everything the crew does has true consequences for people, money and things. Nobody explains it. Now and then one of them comes back and stands in front of you, and does not know who you are.
**The hard rule:** the world stays playable for ever. Consequences hurt a little and mean a lot. Damage makes the world different, never empty.

Beside it, `docs/LEGEND.md` decides what people *know and say*. Ripples is what really *happened*. It reads the record of deeds and never tells anybody in the world who did it.

## Three of them, as a player lives them
1. You take the pay box of the lead mine on a Friday. Some days later, for no reason you can see, the paper says the union has opened a kitchen. Two weeks after that a man with a mattress on his back asks for a lift. He had a blue house with a step he made. He says: "If I met them I would not hit them. I would ask what they bought."
2. A shot goes wide in Gibsland. The next noon five men stand round a coffin looking for a sixth, and you are the first strong person on the road. Lucien Rideau hauled for the cafe and was never late. You may take the handle.
3. You gave a laundress some money and forgot it. Eight days on, a woman on a ladder is painting a very large letter D. "I would know them again, I said. And here I am talking, and I have not even looked down."

## The web
| | How many | What it has |
|---|---|---|
| Districts | 7: Dallas; West Dallas and Grapevine; Joplin; Gibsland and the river; Boise City; Kilgore and the bottoms; the Red River roads | fear, need, what must always be on sale |
| Places | 69, from `locations.json`, with their takings from `shops.json` | money in hand 0 to 1, owner, whether losses are insured, whether the wages of others are in the safe |
| Families | 25, with invented names | a purse, one job, one store that gives credit, some a bank |
| Things | 11: watch, gun, coat, car, medicine, numbered bills, collection plate, burnt ledger, a story, a pie plate, a guard's job | whose hands they are in, by hours after the deed |
| Returns | 46 scenes in 7 kinds: wages, savings, docked, death, gift, object, renewal | when, where, tone, how plainly the link can be seen |

Every night at four, money flows: employer to family, family to store, store to family on the book, church to whoever has nothing.
A family is *fine, short, owing, gone* (the house is lost), *settled* somewhere else, *bereaved, kin* (somebody of theirs has taken over), or *lifted* (better off than before).

**How a shock travels.** A robbed pay box empties the mine and the purses of everybody paid from it at once, most of all of those who live from Friday to Friday. A robbed bank takes its savers' money, until deposits are insured on 1 January 1934; that is history, and in the game it is true from that day.
A robbed shop earns less and pays its people less. Families without wages buy on the book, and that costs the store a little: the second ring. The third ring is a soup kitchen and a line in the paper.
**How it shrinks and ends.** Each night a place gets back 10% of what is missing, 17% if insured. After five nights on the floor, or 60 to 120 hours after a fire or a death, somebody else takes it over with fresh money. A family that lost its house has settled elsewhere after two to three weeks and stays part of the world. The dead stay dead; after 8 to 13 days a brother, sister or widow does the work. The poorest always get help. Nothing here feeds itself.

## How a return picks its moment
- **A budget.** One at a time. The first after half an hour of *play*, then 50 to 100 minutes apart. Sleeping for a week does not bring four strangers to the door.
- **Which.** Only what is true now, whose time has come (20 hours to 17 days after the deed, by return), not older than 45 days, near where a player is. Then the plainest link wins; people before things; not the same kind twice running; the same deed or the same tone twice only when there is nothing else; kinds seen often fall back.
- **How.** The chosen return raises one flag, `rip_<id>`. Its scene is an ordinary encounter that waits for this flag, so weather, hour, calm and distance are the encounter director's work. Not met within 12 game hours: withdrawn, another gets a turn.
- **Never explained.** The scene has one thing only you can recognise: which drawer, the chip in the grip, "thank you". No message, no journal entry, no "they will remember that". At the very end of the story the last page lists what came of it, a sentence each (`GetEpilogue`).

## What players can do about it
- **Before**: gifts of money or goods count for the family at whose door they are given, else for whoever in the district needs it most. Burning the mortgage books helps everybody who owed. Take the bank and leave the pay box. Rob the insured.
- **Face to face**: pay, work, lie, say nothing, or say it was you. Help puts a family on its feet (`rip_mend`), cruelty costs it more (`rip_worse`). Saying it was you raises `BC.Event.Ripple.Told`: from then on it is a matter for the word that gets round.
- **After**: helped families pass it on: bread for a freight train, rye that four neighbours copy, a truck that carries widows for nothing.

## The floors: never less than this
| In every district | How it is kept |
|---|---|
| Food, fuel, a doctor or medicine, guns or cartridges | At least two counters each, the second one sometimes a few minutes away. All shut or all dearer than 125%: the one left alone longest opens again after 3 hours |
| Half of the doors open | More shut than that for 12 hours: the one shut longest opens |
| Something worth robbing | Nothing left: after 36 hours a modest safe is full again, at most every 60 hours. Never the big one: that keeps its 14 to 42 days |
| Somebody to talk to | Every resident who can die has a written successor with a name and a first line, after 3 to 6 days; after 4 hours if fewer than three are left. After the successor come strangers who answered the advertisement, without end |
| Missions | Successors take over what the dead had promised. No side mission is lost by a death. The six residents marked `essential` (the Barrows, Mrs. Parker, the Methvins, Hamer) have no successor and must not die; **nothing in the code enforces that yet** |
| Prices | At most 125% for food somewhere in the district; the economy caps all of them at 190%. One counter is 15% cheaper while a district is hungry |
| Guards | After much fear, three places hire one for five days. Then they are let go, and one of them asks you whether anybody might rob a feed store |
| Families | At most two of a district have lost their house, and two are in mourning, at any time. The rest are held up by neighbours |
A car is always there: traffic is not part of the web. Work means missions, encounters and the odd jobs of the shops.

**What grows out of damage**: kitchens, a committee drilling with two shotguns, an insurance agent who charts your robberies, a new owner who bought a shop for a third of its price, a widow with a lunch cart, a guard out of work.

## Proof
`node src/content/ripples/_sim.mjs [--days=60] [--style=robber] [--verbose]` plays five crews hour by hour against the real shops, residents and missions, with today's rules of BCLife and BCEconomy around the web. It is a model of those rules, not the game. 60 days are 17 hours of play when the nights are slept. Seed 7:
| Crew | Robberies, dead | Food, fuel, doctor or guns missing, longest | Nothing to rob in a district, longest | Named people, worst moment | Doors open at noon, worst | Returns | Ordinary again, days after they stop |
|---|---|---|---|---|---|---|---|
| gentle | 26, 0 | 0 h | 0 h | all | 80% | 8: gifts and things | 0 |
| normal, two players | 79, 35 | 0 h | 33 h | 11 | 40% | 10, all tones | 12 |
| greedy, two players | 224, 24 | 2 h | 59 h | 11 | 40% | 11: wages, savings, deaths | 15 |
| kills everybody met | 59, 1,957 | 3 h | 6 h | nobody for 2 h | 20% | 8: deaths, things, renewal | 5 |
| six at their worst | 353, 5,304 | 3 h | 78 h | nobody for 3 h | 20% | 9, mostly deaths | 16 |

The same crews **without** Ripples, under the rules as they are today: killing everybody ends 107 of the 115 missions that a resident gives. Six at their worst leave Joplin with nothing to rob for 1,213 of 1,440 hours, Kilgore for 1,370, and the four needs missing in the Red River roads for 2,611 hours added together. With Ripples no mission is lost, by anybody.
Eight other seeds, and two of a whole year: longest need 3 hours, nobody to talk to 5 hours, food at most 118%, nothing to rob 59 hours, and 114 hours in one district for six at their worst. A return was never followed by one of its kind. Ordinary again after 3 to 26 days.
Weak points, said plainly:
- More doors stay open to rob, and safes fill again: over eight seeds a greedy pair earns 10% more than without Ripples, and six at their worst 51% more. `robEvery` and `minRob` turn it down.
- "Things" make up 35 to 50% of the returns, because every crew leaves some behind. More scenes of the other kinds change that.
- There are 46 returns. A crew that plays for a hundred hours has met most of those its style can cause; then only the slow part goes on.
`--parity=<file>` writes every step and result of three runs, for a program that feeds them to `BCRippleWeb.cpp`. Last time: 20,800 steps, no difference. Ninety days with six players take 0.06 s in C++.

## Files
| | |
|---|---|
| `src/content/ripples/web.js` | tuning, districts, places, families, things, notices |
| `returns.js`, `standins.js` | what comes back; who takes over. Exported to `ripples.json` |
| `src/content/encounters/ripples.js` | hands the scenes to the encounters |
| `_web.js`, `_sim.mjs`, `_lint.mjs` | the arithmetic, the proof, the checks |
| `BCRippleWeb` | the same arithmetic in C++. Change both |
| `BCRippleData` | reads `ripples.json` |
| `BCRippleSubsystem` | server: hears deeds, keeps the clock and the floors, carries out orders, saves (`ripples`) |
| `BCRippleStateComponent`, `BCRippleInterface.h` | what every machine may know: successors, new owners, the last page |

**Deeds** come from `IBCRecordInterface` when it is there (robberies, killings, pockets, hostages), else from events. Gifts, cars, sold guns, burnt books and dead residents always come from events. Fires are seen in the state of the place.
**Orders** go through what exists: `RestorePlace`, `GuardPlace`, `SetPriceFactor` (never where missions set prices), `PublishStory`, `ResetRobbery`, `SetFlag`. Nothing is repaired or refilled within 120 m of a player, during a robbery, or where a mission holds the place: it waits an hour.
**A mission never changes the date**, and neither does this: it only looks at the clock. When players sleep for a week it does seven nights.

**Network**: three short lists on the game state, push model, sent when they change and whole to a late joiner. Under 2 KB late in the game, nothing per second.
**Cost**: one step a second that adds a number; each game hour (each minute) a look at 69 places and 46 returns. Estimate: 0.1 ms once a minute, nothing measurable per frame. **Save**: 5 to 7 KB after 60 days, 13 KB for six at their worst.
**Determinism**: whole hours, one hash, a seed made with the world and saved. The same seed and the same deeds give the same consequences.

## Console, on the host
`BC.Ripples` shows districts, families, tills and things. `step 7` lets seven days pass. `act bank joplin_bank 200000`, `act gift - 1500 food` do a deed. `bring hruska_road` makes that scene the next one near Joplin. `test 60` plays the worst crew against a copy and prints what is left and how long it took.

## Writing a return
`back(id, kind, tone, link, when, after, title, near, {hours}, spawn, stages, lastLine)` in `returns.js`; the words are those of `encounters/_kit.js`.
1. The person tells their own life. The robbery is one sentence in it, and they do not know.
2. One detail that only the crew can recognise. One picture. Something to do with the hands.
3. Never a lesson, never a child as the victim, no slurs. Funny is welcome, also beside a grave.
4. Three answers or fewer. One of them may be bad. Never free money for the crew that is worth more than the trouble.
5. `node src/content/ripples/_lint.mjs`, `node src/content/encounters/_lint.mjs`, then `node tools/export-data.mjs`.

## Check when compiling
- `FJsonObject::Values`: the key is read as `FString(Pair.Key)`, as in BCLife.
- `FJsonValue::TryGetArray`, `TryGetNumber(double&)`; `TArray` compared with `!=` for structs that have `==`.
- `TSharedPtr` of a class only declared in the header of a `UWorldSubsystem`: constructor and destructor are in the source file for that reason.
- A replicated component added to the game state in `OnWorldBeginPlay` (as BCLife does with player states).
- `MulticastDelegate.AddUObject` through a reference returned by an interface.

## Test plan
1. `BC.Ripples act rob commerce_mine 210000`, `BC.Ripples step 5`: Hruska owes. `step 12`: gone. Drive to the Red Crown: he is there within some minutes.
2. Kill a resident who gives missions: a successor after some days (needs the requests in `INTEGRATION.md`). Kill the successor.
3. Rob both food counters of Gibsland within an hour. One is open three hours later, not while you stand there.
4. Save while a return is waiting, load: it still waits, once.
5. Two and six clients: join late, compare `GetStandIn` and `GetNewOwner`; the host sleeps for a week with others.
