# BCEconomy: money, shops, hideouts, robberies, the plan
Written, not compiled. Checked only for syntax against hand-made stand-in headers. The bank plan of `docs/HEISTS.md` is implemented here; words and numbers come from `items.json` and `shops.json` (`docs/unreal/content-items.md`), with a smaller table in the code when they are missing.

| Class | Job |
|---|---|
| `UBCEconomyStateComponent` | game state: robberies, plan, place notes, hideouts. `IBCEconomyInterface`, `IBCSaveable` ("economy") |
| `UBCWalletComponent` | player state: pockets, wardrobe, open counter, requests. `IBCWalletInterface`, `IBCUIProvider` |
| `UBCEconomySubsystem` | shops, stash, gifts, sleep, rent, shares, clerks in open shops |
| `UBCRobberySubsystem` | casing, plan, robberies |
| `FBCEconomyContent` | reads the two data files |

## Transactions
Everything happens on the server in one call: checked completely, then done completely. No step waits for a client.
- Requests carry a rising number and the price that was shown. The server works out the rows anew; a higher price or a missing row refuses the deal.
- Handing over: into the other pocket first, then out of this one. Cars: out of the world in the same call as into the garage. Sacks: `TakeBag` works once.
- Shares belong to **characters** (cast id). Whoever is away is owed the money (saved) and gets it when they are back.
- The stash is one for the crew and is only sent to those who look into it.

## A robbery
1. **Case**: as a customer without gun or mask, look for two seconds at the guard, vault, counter, back door, telephone and manager. More than three in one visit can make the staff wary. Known facts help on the day.
2. **Plan** (`RequestOpenPlan`, or the pause menu): pick a bank, choose preparations (two; four with Ma Barker), roles, shares, agree. `Done` is worked out from the world: marked cars, dead line, dynamite in a pocket, paid captain, disguises.
3. **Start**: a gun pointed at somebody inside (`BC.Event.Combat.Threatened`), a till opened gun in hand, the examiner's story to a clerk (rich or law clothes, or `examiner_coat`), or anything opened after hours.
4. **People**: each has courage and fear. Guns pointed at them, shouting and shots raise fear; nobody looking lowers it. Then clerks reach for the button, guards draw, customers run.
5. **Alarm**: silent, bell, heard, or the owners' friends. Only then `BC.Event.Robbery.Start` tells BCLaw. A cut line, a bribe and a remote town buy time. The countdown shows with a lookout, a known wire, a radio at home, or when it can be heard.
6. **Safe**: manager, dial (minigame, else a long hold), dynamite (18% burns). The time lock opens for an hour at its hour and five hours later.
7. **Money** goes into sacks in banks and wherever a safe holds more than one load; small tills are divided on the spot.
8. **Away**: everybody 90 m from the door, or four minutes outside. `BC.Event.Robbery.Done` (Amount = cents). Share out at a hideout or where nobody hunts you. The hidden car halves the heat once.

## Two to six friends at a robbery
`src/content/shops/posts.js`, `BCRobberyTasks.cpp`. Every bank has it, also in missions. Alone nothing of it happens: tasks count players near the door, not companions.
- **Where somebody stands is what they do**: street, car, door, safe, people, or a customer whom nobody has seen with a gun. After three seconds one line says so, at most two in a robbery. The task at the top of the screen follows the place too.
- **Tasks** come one after the other (two at once from five players), each once: a guest or a policeman who walks to the door, the telephone, somebody in the room. The prompt is on that person or thing, with a mark. For guests and policemen the gun has to be away.
- **Door**: closing it works in banks now. Guests then turn round, and nobody runs out.
- **Car**: 15 s at the wheel, or "Get the car ready to leave", gives 25 s with 20% more power. The horn is heard inside and shows the time until the police come.
- **Customer**: "Stay calm" quiets everybody within 6 m, and the police do not learn of a friend who never showed a gun or a mask.
- **Share**: whoever waits within 60 m of the door for 4 s has a part. Before, only those who had been inside or carried a sack were paid.
- **Two cars in a chase**: friends more than 220 m apart share one response instead of getting one each (`FBCLawDirector::Staff`). The horn of a driver whom the police see draws them for 14 s (`LuredUntil`).
- A new task: one row. A task for one bank only: its id in `places`.

## For other modules
- `PrepareRobbery(Place, MinCents, bInDrawers, Till)` for a mission, also while it runs; `ResetRobbery(Place)` when a mission starts again; `StartRobbery` to begin at once; `GetRobberies()` for the state.
- `GiveItem`, `TakeItem`, `CountItem` understand items, clothes, cartridges and guns. `ClaimStaff(Place)` keeps the automatic clerks out.
- Events: `Config/Tags/economy.ini`. Sounds: `BC.Event.EconomyFX.Cue` on the player's own machine.
- Counters of every kind are `GetUIShop` with `shop.use` and `shop.close`.

## Network
Robberies are published at most five times a second and only while something changes: about 0.3 KB/s per robbery and player. Pockets and counters go to their owner only; a counter is 3 to 10 KB once, and again after each deal. All state is property replication; there is no multicast.

## Tuning
`Config/DefaultBCEconomy.ini` and `UBCEconomySettings`. Six people find 1.5 times what one finds. A place robbed within 45 days has 15% less per level.

## Raids and things made by hand
- **Raids**: once a day, by the `raid` number of the house and the heat of the crew; never while somebody is in a mission. A lookout gives 45 s of warning, the police radio 20. Somebody at home: two cars of deputies. Nobody: half the money and guns are gone unless there is a false floor, one car unless the garage is covered.
- **Recipes** of `shops.json` are rows "Make" in a hideout, once a part is in the pocket. `bench` needs the bench. `still` has no place yet.

## Seasons, causes, houses
- **Dated events** of `shops.json`: by date, every year, by weekday or by weather; per state and place. They change prices, what shops pay, what they refuse, and shut banks in March 1933. Not read: `opens`, `stock`, `gift`, `season`, `credit`, `patrols`, `service`.
- **Causes**: a row "A good cause" when giving something to the person it belongs to. Finished: the flag `cause_<id>`, sympathy, and a story in the papers that does not say who paid.
- **Upgrades**: twelve now. Curtains lower the chance of a raid; the second way out hides whoever is inside for 12 s when the cars arrive; the telephone tells what was read out about you on the wireless, for a nickel; the piano heals the room a little, once a day.

## Not done here
**Trunks** (`BCEconomyTrunks.cpp`): behind an empty car, hold the key. What lies there follows from plate, model and owner, once per car; somebody with plans has the tools for them. Taking a stranger's car tells in one line whose it was. **Credit**: at Nell's, short of money and with an opinion of 20, food and presents go in the book, up to $15 (`credit` in `shops.json`); she mentions it, and clearing it pleases her. **The owners** of a place with `mob` ring no police: for three weeks the encounter `enc_green_packard` wants 60% of the take; Knuckles Doyle takes it too. Food goes off: every morning one in `spoils` of each kind in the pockets is thrown away. After a raid with somebody at home the house is searched once they have gone. **A running robbery is saved and goes on after loading**: drawers, sacks, safe, alarm, the time until the law comes, crew and shares. The people in the building are found again, and the crew has a minute to be there before the place counts as left. A burning fuse is not saved. The chosen plan and a paid bribe are saved too; roles and shares of the plan are agreed anew.

## Check when compiling
- `FJsonObjectConverter::UStructToJsonObject` and `JsonObjectToUStruct` with check and skip flags 0.
- Overlap with `ECC_Pawn` as object type must find BCAI people whose capsule uses `BCCharacterCapsule`.
- `IBCAIPerson::CommandBehavior(Surrender | Cower | Flee | Work)` holds until `ReleaseCommand`.
- `IBCCombatWorldInterface::PlantDynamite` must end in `BC.Event.Combat.Explosion` within 3.3 m of the safe, also when it is shot.
- `FBCCharacterRecord` from `WriteRecord` on a client: outfit of the player's own character.

## Test plan
1. Each bank alone and with six: front door, con, after dark. Try for the last sack.
2. 100 ms and 2% loss: double-click every shop row; buy the last item with two players at once; sell the same car from two seats.
3. Leave the game in the middle of a deal, with a share owed, and while asleep. Return: money, pockets and share are right, and the body can walk.
4. Join during a robbery: countdown, safe, sacks and plan are there.
5. Save, load, and open a sack of an old job: the old shares are paid.
6. A changed client sends rows of another shop, negative counts and old numbers: nothing happens.

## No two shop robberies alike
`src/content/shops/twists.js` (record `twist` in `shops.json`), `UBCRobberySubsystem::DealTwist`, `TickTwist`, `AnswerTwist`. Not compiled, not played.
- The first hold-up of a game is a plain one: clerk, till, out. The second takes the first row of the deck that fits its shop, the third the next, and so on. A shop named in `places` always has its own: the hen on the money in the Grapevine store, the telephone at the gunsmith in Dallas.
- Kinds: a clerk who hates the bank and calls nobody; a customer who walks in; money in a cigar box; a shotgun under the counter; a telephone that has to be answered; a dog in the back yard; a clerk who knows your face (only without a mask, and only where the town has heard of you).
- One sentence of the clerk, one line on the screen, and mostly one thing to tell the clerk ("Where is the rest of the money?"). The clerk must be frightened enough, and on the telephone not too frightened.
- For the second player: "Close the door and turn the sign to Closed" on the front door. No customer comes in, and nobody runs out.
- Every wait is 6 seconds or less, the telephone rings for 15, the dog barks for 24. With one till and one answer that is under a minute inside.
- Never in banks, in places of the mob, or in a robbery that a mission orders.

**Town marshal** (`UBCMarshalSubsystem` in BCAI, `[TownGame]` in `DefaultGame.ini`): seven to nine in the evening, six stops, a round of about seven minutes, about one of them near the bank; those stops are left out below difficulty 0.8. He goes to a bell and to shots. Whether he sees somebody and what he does then is ordinary police work. After his death the town has a new one on the third day. He is not there in automatic tests.
