# Items, shops, robbery and money: the data
For the economy programmer (`BCEconomy`), and anyone who gives, sells or shows an item. Written as text in `src/content/items` and `src/content/shops`, exported to
`Content/Data/items.json` and `shops.json` (`node tools/export-data.mjs`). Read with `UBCDataSubsystem::FindEntry("items", Id)` and `("shops", Id)`. The data is the same on every machine: replicate only stock, cash left, cooldowns, hot marks and pockets.

Check after any change to missions, encounters, residents, items or shops:
- `node src/content/items/_check.mjs` (add `-v`): every item, pickup, prop and secret named by content exists; every `buy` stage and favour has a seller with enough stock; everything can be got and sold; no buying here and selling there at a profit, except trade goods.
- `node src/content/shops/_sim.mjs`: paper players walk through the six chapters; the typical one must stay inside `balance:curve`.

**Money is in dollars in the data.** Convert with `FMath::RoundToInt(Dollars * 100.0)`, never a plain cast: 0.29 * 100 is 28.999. Weight is kilograms. Dates are `YYYY-MM-DD` game dates.

## items.json
| Field | Meaning |
|---|---|
| `id` `name` `desc` | `desc` is the text on the shop page and in the pocket |
| `kind` | food drink medical gift paper tool part wear weapon ammo mod valuable trade quest prop |
| `price` `sell` | new in a shop; what an ordinary buyer gives. 0 = not for sale, worth nothing |
| `weight` `stack` | per piece; most one person carries. Fish (tag `by_pound`): price, sell and weight are per pound, count = pounds |
| `effect` | see below, or null |
| `tags` | what shops buy by, and `counter staple spoils`-like hints. `hot` = traceable, `bulky` = needs a car or truck, `trade` = meant to be moved for profit, `keep` = cannot be dropped or sold, `numbered` = told apart by a number at the end of the id (`photo_print_123`), all share this row |
| `legal` | `open`; `quiet` = only sold where it is in stock, ask first; `illegal` = also evidence if searched |
| `from` `until` | exists only from or until that day (3.2 beer, near beer) |
| `later` | `[{from, price?, sell?, desc?}]`, the last one reached wins (repeal, gold at $35) |
| `as` | counts as that item when somebody asks for it: a tin of coffee is `coffee`. `CountItem(id)` must include these, and taking uses the exact id first |
| `icon` `shape` | UI icon; stand-in model (list `SHAPES` in `_kit.js`) until a model named after the item exists |
| `pickups` | quest items only: `[{mission, key}]` |

**Labelled pickups.** Missions often reuse an everyday id under another label (`typewriter` for a notebook). When a pickup's `mission/key` is in a quest item's `pickups`, show and hold the quest item, do not add the everyday item to the pocket, and take it away when the mission ends. `quest:true` on the spawn means the same. An unknown item must never block a mission: use the label as its name.

**Props** are `prop_<name>` for a spawn's `prop:'<name>'`. `effect`: `cover` 0..1, `hp`, `carry`, `use`, `burns` seconds, `hide`, `loot` table.

### Effects
| Keys | Meaning |
|---|---|
| `heal` 0..100, `stamina` `focus` `drunk` 0..1 | added. `portions` = uses, shareable; `hot` tag = eaten on the spot |
| `spoils` days · `raw` cook first · `poison` · `habit` | after spoiling `heal` is halved, then lost |
| `bleed` `wound` `burn` `fever` `limb` `pain` `dust` `gas` | what it treats or keeps out. Below 1 = chance. `time` seconds, `uses` |
| `gift` | opinion gained if the person likes it, x1.25 at Christmas; a third of it for a repeat within a week. `likes` come from residents' favours |
| `tool` + `power` | pick pry cut drill torch blow listen light tie cuff glasses camera map mend saw dig chop climb tap glass jack pump wrench tow time compass; `breaks` chance per use, `noise` 0..1 |
| `fuel` share of a tank · `repair` share of damage · `tyres` `grip` `mud` `snow` `cool` `start` `power` `speed` `load` `range` `armor` `light` `horn` `siren` `plate` `paint` | car parts, fitted by a person (`time`) or a garage (service `fit_part`) |
| `outfit` `style` `hat` `mask` `disguise` `hide` | `outfit` goes to `SetOutfit`. `style` (poor plain work rich law church staff) is what people take you for. `disguise` names a role that opens doors; `hide` what can be carried under it |
| `carry` kg added to sacks, best one counts · `armor` points · `purse` dollars that survive an arrest · `draw` time factor | |
| `slot` `ammo` `rounds` `for` `mod` `weapon` | weapon ids are those of `BCWeaponTypes`; `for` is `EBCAmmo` without a prefix; `rounds` come with it. All other gun numbers belong to combat |
| `rest` `feeds` `horse` `charm` `rumour` `corner` `timer` `revive` `diagnose` `noise` `prints` `boots` `rain` `days` ... | small bonuses named after what they do. The economy may ignore any key it does not know: show the item, skip the effect |
| `cash` | face value · `opens` pieces inside a case · `bait` `fish` `cheat` `music` `write` `film` `distract` `tacks` `smuggle` `signal` | for minigames, missions and AI |

## shops.json: one list, told apart by `record`
| `record` | Id | What |
|---|---|---|
| `place` | location id | all 93 places on the map, shops or not |
| `use` | `use:cafe` | every ordinary building of that `use` in `buildings.json` |
| `service` | `service:haircut` | things done for you: `price`, game `hours`, `effect` |
| `vehicle` | `car:<model>` | `new`, `used`, `strip` (Tully, no papers), `cargo`, `heat` of driving it. Unknown model: `car:default` |
| `loot` | `loot:<table>` | what is in things |
| `recipe` | `recipe:<id>` | made by hand; `where` any camp stove bench still |
| `house` `upgrade` `cause` | `house:` `upgrade:` `cause:` | safehouses (`rent` a week, `raid` chance a week, `unlock` = mission that makes it free, `nights` at a stretch), improvements, and gifts that change a place |
| `event` | `event:<id>` | dates, weekdays and weather that change prices, stock or closing |
| `balance` | `balance:<subject>` | the rules; each has a `note` |

Which record a building uses: its `loc`, else the place before the dot in its id, else `use:<use>`, else the alias in `balance:buildings`.

### Place and use records
`hours [open, close]` (close below open = past midnight; `[0,24]` always), `closed` weekdays (0 Sunday), `keeper` resident id or null, `greet` for a keeper without a resident's own voice, `factor` on prices, `notes` for builders.
- `stock [{item, count, price?, from?}]`: `count` after a delivery. `price` replaces item price x factor.
- `buys [{what, rate, cash, hot?}]`: `what` is a kind, a tag or an item id; pays `sell x rate` until `cash` dollars that day are gone. The best matching line wins. Without `hot`, traceable goods are refused.
- `services [{id, price?}]`.
- **Price** = (`stock.price` or `item.price` x `factor`) x cast `prices` x friendship x `placeState.priceFactor` x events, kept within `balance:prices`. **Pay** = `sell` x `rate` x cast `fencePrice`, within `balance:trade`.
- Mission `buy` stages must always work: if the player cannot pay, the keeper gives credit; if stock is out, one more is found.

### Robbery (`robbery`, null = nothing to rob)
| Field | Meaning |
|---|---|
| `till` `office` `casino` `vault` | `[low, high]` dollars, **total for the place**, shared evenly over its marks of that kind (`register/till` and `drawer`, `safe/office`, `safe/casino`, `safe/vault` with `loot/cash`) |
| `boxes` | how many rolls of `loot:boxes`, one per box forced |
| `loads` `load_s` | the safe money comes out in this many sacks, seconds each. Too many for one person on purpose |
| `payday` + `payday_vault/office/casino`, `payday_loads`, `payday_guards` | weekday (0 Sunday) and what is different then |
| `alarm` | seconds from alarm to the first law. 0 = nobody calls. See `balance:robbery` for cut lines and bells |
| `guards` `customers` `armed` | `armed` = chance that the keeper or a customer has a gun. `mob`: no police, see `balance:mob`. `posse`: townspeople shoot first |
| `hard` 1..5, `timelock` hour | safe; may not open before that hour |
| `cooldown` days, `severity` 0..5, `fame`, `bounty` dollars, `sympathy` | for law and life. `sympathy` is for a quiet job that hurts nobody |
| `table` `items`, `arms`, `shelf`, `cases`, `notes`, `scrip` | extra goods over the whole job; guns on the wall; table for shelves; glass cases; mortgage notes; worthless company money |
| `tips` | list of resident secrets that are about this job: knowing one shows the plan |

`hidden [{id, money?, items?, when{days,hours,storm}, how, secret, text}]`: takings kept somewhere odd. Shown once the player knows `secret` (`UBCLife`), but always there for a player who looks. `how` says what it takes.

### Loot tables
`rolls [low, high]`, `nothing` chance 0..1, `rows [{item, count} or {money}, weight]`. Tables named after a mark's `item` (`clothes flour_tin shelf cellar barn freight boxes office casino rifles ammo medicine whisky`) fill that mark. `loot/cash` holds its share of `vault` and rolls `loot:cash` only where a building has no `vault` amount. `stash/stock` gives 1 to 3 things from the shop's own stock. A robbed mark stays empty for `cooldown` days. Pockets: `balance:pockets`. Poor homes hold a tenth.

## The money curve
Everyone starts with $12. A typical player alone who does six side jobs in ten, robs three or four small places and one bank a chapter, ends each chapter with this much **after** spending:

| Chapter | Wallet | Missions bring | Robbery brings | It should feel like |
|---|---|---|---|---|
| 1 West Dallas | $200 to 800 | 800 | 900 | From counting nickels to a suit out of a window |
| 2 Running | $700 to 2,000 | 2,200 | 1,300 | A hundred dollars is safety for a fortnight |
| 3 Brothers | $500 to 1,700 | 850 | 650 | Rent paid, beer in the icebox |
| 4 The Bridge | $500 to 2,000 | 1,450 | 550 | Doctors, tyres and gasoline |
| 5 The Door | $400 to 2,500 | 700 | 600 | More than they have ever seen, nowhere to spend it |
| 6 The Net | $150 to 1,800 | 120 | 100 | It buys sandwiches |

| Sink | Dollars |
|---|---|
| Staying alive, one person, whole game | 760 |
| One of each gun, and ammunition | about 900 |
| Making a Ford yours: paint, plates, plate steel, heads, springs, tank | about 150 |
| All upgrades in one house | 498 |
| Losing: arrest at most 400 of what you carry; doctor 6 to 40 | |
| All 16 causes | 16,630 |

- **Greed is limited by hands and seconds, not by a rule.** The Thursday vault at Kilgore holds $14,000 in ten sacks; one person has time for three. The Dallas vault wants four people, better six.
- Six players split equally, so per person a bank gives about as much as a good solo job, corner shops stop paying, and prices stay the same.
- When there is nothing left to buy, the causes take the money and the map shows it: lamps in farm windows, a clinic, a ward, a name on a mailbox.
- The biggest hauls (Dallas on a Monday with six: about $31,000 for all) come late, need planning, and can still be lost with a dropped sack.

## Agreed with the content
Signs painted on buildings fix some prices: lunch 15c, shave 15c, rooms 50c, suits pressed 35c. So do residents: gas is 11c at the Barrows' and 18c at Slim's, coffee a nickel, a dance ten cents, a boat 15c an hour, the baths $1.10, a face forgotten 50c, corn 10c a bushel and coal 12c, a burial $20. Change both or neither.

## Not decided here
Damage and ballistics (combat), heat and wanted levels (law), what residents think (life), minigame rules. `powder_deal`, `mob` visits, credit at Nell's and dated events need code in `BCEconomy`; without it, those rows can be left out and nothing else breaks.
