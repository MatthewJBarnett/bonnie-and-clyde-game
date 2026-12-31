# Ripples: what you did goes on without you
Written, not compiled. The arithmetic runs in node, and the C++ of it, built against small stand-ins for the engine's containers, gives the same numbers to the last digit ("Proof").

**The rule for the player:** everything the crew does has true consequences for people, money and things. No message announces it. Now and then one of them comes back and stands in front of you, and does not know who you are.
**The hard rule:** the world stays playable for ever. Consequences hurt a little and mean a lot. Damage makes the world different, never empty.

Beside it, `docs/LEGEND.md` decides what people *know and say*. Ripples is what really *happened*. It reads the record of deeds and never tells anybody in the world who did it.

## Three of them, as a player lives them
1. You take the pay box of the lead mine on a Friday. Some days later, for no reason you can see, the paper says the union has opened a kitchen. Two weeks after that a man with a mattress on his back asks for a lift. He had a blue house with a step he made. He says: "If I met them I would not hit them. I would ask what they bought."
2. A shot goes wide in Gibsland. The next noon five men stand round a coffin looking for a sixth, and you are the first strong person on the road. Otis Merriwether hauled for the cafe and was never late. You may take the handle.
3. You gave a laundress some money and forgot it. Eight days on, a woman on a ladder is painting a very large letter D. "I would know them again, I said. And here I am talking, and I have not even looked down."

## The web
| | How many | What it has |
|---|---|---|
| Districts | 7: Dallas; West Dallas and Grapevine; Joplin; Gibsland and the river; Boise City; Kilgore and the bottoms; the Red River roads | fear, need, what must always be on sale |
| Places | 69, from `locations.json`, with their takings from `shops.json` | money in hand 0 to 1, owner, whether losses are insured, whether the wages of others are in the safe |
| Families | 25, with invented names | a purse, one job, one store that gives credit, some a bank |
| Things | 11: watch, gun, coat, car, medicine, numbered bills, collection plate, burnt ledger, a story, a pie plate, a guard's job | whose hands they are in, by hours after the deed |
| Returns | 56 scenes in 9 kinds: wages, savings, docked, death, gift, object, renewal, blood, care | when, where, tone, how plainly the link can be seen |

Every night at four, money flows: employer to family, family to store, store to family on the book, church to whoever has nothing.
A family is *fine, short, owing, gone* (the house is lost), *settled* somewhere else, *bereaved, kin* (somebody of theirs has taken over), or *lifted* (better off than before).

**How a shock travels.** A robbed pay box empties the mine and the purses of everybody paid from it at once, most of all of those who live from Friday to Friday. A robbed bank takes its savers' money, until deposits are insured on 1 January 1934; that is history, and in the game it is true from that day.
A robbed shop earns less and pays its people less. Families without wages buy on the book, and that costs the store a little: the second ring. The third ring is a soup kitchen and a line in the paper.
**How it shrinks and ends.** Each night a place gets back 10% of what is missing, 17% if insured. After five nights on the floor, or 60 to 120 hours after a fire or a death, somebody else takes it over with fresh money. A family that lost its house has settled elsewhere after two to three weeks and stays part of the world. The dead stay dead; after 8 to 13 days a brother, sister or widow does the work. The poorest always get help. Nothing here feeds itself.

## What people do about robbers: *care*
A robbed place keeps less money about, and its neighbours a little less: 30% of the usual at the least. It fades within weeks. The first robbery pays in full; the fourth on one street hardly does.
- Shops: ten dollars in the till and a letter to the robbers, cheques, eggs, a hen worth sixty cents. The mine pays by cheque.
- Banks: the cash goes to Dallas at noon, by a different door each day, once in a church organ. A clerk sleeps on what is left.
- **Numbered notes**: once a district is careful, somebody copies out the numbers of large notes. For ten days a doer who spends $3 or more may be noticed by a shopkeeper with a list. He rings the sheriff, through `IBCWordInterface`, with no name and no face. (Dye in the money is an invention of the sixties, so there is none.)

## Whose county is it? The first hour
Blood and care of a district are 0 to 1, rise with killings and robberies, fade in days, and are heard before they are read. People within earshot say a line every five to nine minutes: what has happened, never who. In twenty worlds, after one hour of play (`_sim.mjs --first`):
| Crew | What an attentive player has met | How often, median minute |
|---|---|---|
| gentle | neighbours talking of somebody's good luck | 14 of 20, minute 24 |
| greedy | paper: tills kept empty; talk of shoes full of coins; a scene of it | 20, minute 17; 16, minute 40; 9, minute 43 |
| kills everybody met | paper: streets empty by eight; guards; "Bar it, and put the chair under it"; an undertaker working out of doors who measures you by eye | 20, minute 17; 20, minute 17; 20, minute 24; 15, minute 34 |
| six at their worst | all of both | 20, by minute 34 |
None of the killer's signs appeared in any world of the gentle or the normal crew. The model assumes that somebody is near enough to be heard. `GetMood(where)` lets the crowd join in: thinner streets after dark, people in pairs.

## One person, one name
- **Successors are made here and nowhere else**: `GetStandIn` gives name, sex, kin, first words, looks and an id of their own (`after_<resident>_<n>`). BCLife gives them the body and the day of the resident, the minds (`FCore::StandIn`) their wants under that same id.
- **A counter has one keeper.** Where a resident lives, a robbery only costs them money. Where one has died, the new owner *is* the successor. Only places without a resident get another owner: somebody of `docs/MINDS.md` who had been saving for it, else a stranger with a new name.
- **The name of a dead stranger** decides who grieves. Somebody known by name keeps it. Otherwise the record asks `NameVictim`: Wendell Ames, who drove the ice wagon, and his brother comes for the horse. Those eight names, with a line each, are on the record's own list too (`src/content/legend/names.js`), so it is one name in the papers, the songs and at the graveside, whichever way it was chosen. Until the record asks (`INTEGRATION.md`), one stranger in six is one of the eight, by chance; the simulation counts on it asking. Nobody of them dies twice. Any other name from the list has no family here.
- Crimes of others (`bOthers`) empty a till like any other. They never come back to the players.
- `_lint.mjs` fails when a name here is also in residents or minds, or when one of the eight is missing from the list of the dead.

## How a return picks its moment
- **A budget.** One at a time. The first after half an hour of *play*, then 50 to 100 minutes apart. Sleeping for a week does not bring four strangers to the door.
- **Which.** Only what is true now, whose time has come (20 hours to 17 days after the deed, by return), not older than 45 days, near where a player is. Then the plainest link wins; people before things; what the county is living through, killings or robberies, before the rest; not the same kind twice running; the same deed or the same tone twice only when there is nothing else; kinds seen often fall back.
- **How.** The chosen return raises one flag, `rip_<id>`. Its scene is an ordinary encounter that waits for this flag, so weather, hour, calm and distance are the encounter director's work. Not met within 12 game hours: withdrawn, another gets a turn.
- **Clear (31 December, `docs/DIALOGUE.md`):** the person says in whole sentences what happened to them and what they want now, and the choice names what you did. They need not know that it was you. No message of the game and no journal entry is needed for it. The scene also has one thing which only you can recognise: which drawer, the chip in the grip, "thank you". No message, no journal entry, no "they will remember that". At the very end of the story the last page lists what came of it, a sentence each (`GetEpilogue`).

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
| Missions | Successors take over what the dead had promised. No side mission is lost by a death. The six residents marked `essential` (the Barrows, Mrs. Parker, the Methvins, Hamer) have no successor; BCLife knocks them out instead, and they lie in bed for two days |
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
| normal, two players | 74, 36 | 0 h | 57 h | 11 | 40% | 11, all tones | 7 to 12 |
| greedy, two players | 215, 21 | 2 h | 59 h | 11 | 40% | 12: care, wages, things | 10 to 20 |
| kills everybody met | 52, 1,969 | 3 h | 8 h | nobody for 2 h | 40% | 11: blood, deaths, things | 5 to 17 |
| six at their worst | 357, 5,318 | 3 h | 69 h | nobody for 2 h | 40% | 9: blood, deaths, things | 16 to 22 |

The same crews **without** Ripples, under the rules as they are today: killing everybody ends 107 of the 115 missions that a resident gives. Six at their worst leave Joplin with nothing to rob for 1,213 of 1,440 hours, Kilgore for 1,370, and the four needs missing in the Red River roads for 2,611 hours added together. With Ripples no mission is lost, by anybody.
Other seeds and two of a whole year: longest need 6 hours, nobody to talk to 4 hours, food at most 118%, nothing to rob 59 hours, and up to 118 hours in one district for six at their worst. A return was never followed by one of its kind.
**Takings** against a world without Ripples, 24 seeds: normal 8% less, greedy pair 18% less, six at their worst 6% less. `UBCRobberySubsystem::Start` multiplies by `GetTakeFactor`; without that line six would earn half as much again.
Weak points, said plainly:
- "Things" make up a third of the returns, half for a gentle crew, because every crew leaves some behind. More scenes of the other kinds change that.
- There are 56 returns. A crew that plays for a hundred hours has met most of those its style can cause; then only the slow part goes on.
`--parity=<file>` writes every step and result of three runs, for a program that feeds them to `BCRippleWeb.cpp`. Last time: 20,900 steps, no difference. Ninety days with six players take 0.06 s in C++.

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

**Deeds** come from `IBCRecordInterface` (robberies, killings, pockets, hostages); without a record nothing starts. Gifts, cars, sold guns, burnt books and dead residents come from events. Fires are seen in the state of the place.
**Orders** go through what exists: `RestorePlace`, `GuardPlace`, `SetPriceFactor` (never where missions set prices), `PublishStory`, `ResetRobbery`, `SetFlag`. Nothing is repaired or refilled within 120 m of a player, during a robbery, or where a mission holds the place: it waits an hour.
**A mission never changes the date**, and neither does this: it only looks at the clock. When players sleep for a week it does seven nights.

**Network**: four short lists on the game state, push model, sent when they change and whole to a late joiner. Under 2 KB late in the game, nothing per second.
**Cost**: one step a second that adds a number; each game hour (each minute) a look at 69 places and 46 returns. Estimate: 0.1 ms once a minute, nothing measurable per frame. **Save**: 6 to 7 KB after 60 days, 14 KB for six at their worst.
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
- `RegisterService` called from `Initialize` of a world subsystem: that must run before the game state is made. If not, `StartUp` makes the component a moment later and others may miss it.
- `MulticastDelegate.AddUObject` through a reference returned by an interface.

## Test plan
1. `BC.Ripples act rob commerce_mine 210000`, `BC.Ripples step 5`: Hruska owes. `step 12`: gone. Drive to the Red Crown: he is there within some minutes.
2. Kill a resident who gives missions: a successor after some days (needs the requests in `INTEGRATION.md`). Kill the successor.
3. Rob both food counters of Gibsland within an hour. One is open three hours later, not while you stand there.
4. Save while a return is waiting, load: it still waits, once.
5. Two and six clients: join late, compare `GetStandIn` and `GetNewOwner`; the host sleeps for a week with others.
