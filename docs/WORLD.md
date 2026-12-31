# The world: large enough to explore, dense and connected

> **Do not run `tools/worldgen/gen.py` for a small change.** The streets were renamed on 31 December 2026 (docs/HISTORY.md, "Places"). Lots are dealt street by street in the order of the names, so a new run deals part of West Dallas and Stringtown differently from the data in Content/Data/World, by which missions, houses and maps already built were made. Do not run it for small changes: a house, a trade or a thing in a yard goes into CHANGED, KIND_OF and SITES of Content/Python/bc/world_buildings_lots.py. After a real change of the land, rebuild everything named in docs/unreal/build-the-world.md, "The data".
One seamless 4.4 x 4.4 km map (about 19 square km), compressed and inspired by real places, the way GTA compresses real cities. No loading screens, no
separate areas. **Depth beats size.** It should feel big, with real countryside to explore, but never larger than we can fill. Do not add towns or enlarge it until every place here is rich.

## Places
- **Dallas**, the one city. Districts: *Downtown* (bank, courts, hotel, newspaper, neon Elm Street), *Deep Ellum* (jazz, pawn shops, barber, Black-owned businesses at the
  centre of the city's music), *Railyards and Union Terminal*, *Market and warehouses*, *Swiss Avenue* (mansions). **West Dallas** lies across the Trinity levees and viaduct: shacks, the Barrow filling station, river camp, cement works, scrapyard. The richest and poorest streets are a two-minute walk apart.
- **Joplin**, a hilly lead-mining town in the Ozarks: steep brick streets, saloons, miners, quarry, the garage apartment. Hollows with stills, cabins, springs.
- **Gibsland**, a pine and bayou village: porch gossip, church, trappers, moss, river docks. Everyone knows everyone, which is the danger.
- **Boise City**, a town dying in the dust: half-buried fences, closed shops, a bank everybody hates, a tabernacle, a relief camp, sudden black blizzards.
- **Between them** something worth stopping for every 200 to 300 m: ranch, ghost town, lake, juke joint, border radio station, cave, Hooverville, lumber mill, oil field and boomtown dance hall, prison farm, cotton gin, Red River bridge, airfield, fairground, mine, tourist court, dance platform, farms with families.

## Density rules
1. **Every building has a purpose.** In Joplin, Gibsland, Boise City and West Dallas every building near the player is enterable or has a use (rob, buy, hide, eavesdrop, break in, sit). In Dallas at least 60 enterable, and no street without one.
2. **Three layers per place**: what you see, what you find by looking (back rooms, cellars, rooftops, sewers and culverts, hidden stashes), and what changes with time (day, night, weather, season, story).
3. **People, not crowds.** 60 or more named residents with a home, job, daily routine, relations and memory of what you did, plus anonymous passers-by.
4. **Consequences stay.** A robbed shop hires a guard, boards its window, raises prices or closes; helped families feed and hide you; burnt buildings stay burnt for weeks; papers and gossip carry it to other towns.
5. **Vertical and hidden routes**: roofs, fire escapes, alleys, storm drain from Downtown to the river, mine tunnel, grain elevator catwalk, freight cars.
6. **Unmistakable places**: each area has its own skyline, colours, sounds, vehicles, accents, food, weather and crime. A screenshot should tell you where you are.
7. **Winding roads and hills hide distances.** You should rarely see one settlement from another, though all can be reached by road, and most on foot, rail or river.

## Shared residents (writers and systems use these; add more in `src/content/residents/`)
Dallas: *Marco Bellini* (cafe owner, Marco's), *Opal Reeves* (reporter, Dispatch), *Sgt. Walt Dunning* (honest cop, HQ), *Capt. Roy Teller* (crooked captain), *Lila Fontaine* (singer, Jazz Hall), *Moses Tate* (barber who hears everything), *Sol Adler* (pawnbroker and fence), *Harlan Whitlock* (banker, mansion), *Dr. Irene Voss* (Parkland), *Knuckles Doyle* (boxing trainer, fixer).
West Dallas: *Emma Parker*, *Cumie and Henry Barrow*, *Pastor Eli Greer* (chapel), *Nell Ortega* (grocery, extends credit), *Tully Banks* (scrap dealer, car stripper).
Joplin: *Ada Pruitt* (hideout landlady), *Big Stan Kowalski* (miners' union), *Chief Orrin Maddox* (police), *Ruby Lamar* (saloon keeper), *Doc Hollis Finch* (drugstore, treats wounds quietly).
Gibsland: *Rosa Pomeroy* (cafe), *John Averill*, *Ivy and Henry Methvin's family*, *Sheriff Amos Kern*, *Remy Thibodeaux* (trapper, smuggler), *Sister Odessa* (church).
Boise City: *Clem and Hattie Yoder* (mercantile), *Mr. Silas Crane* (foreclosing banker), *Brother Josiah Pike* (tabernacle preacher), *June Hadley* (relief nurse), *Wes Tolliver* (crop-duster pilot, airfield).
Roads: *Frank Hamer*, *Slim Dawkins* (Slim's Castle), *Granny Fitch* (moonshiner, Ozark still), *Warden Cole Sutter* (Eastham), *Jack Rusk* (oil wildcatter).

## One world: who is who
`node tools/people-check.mjs` knows 614 people with a record and every name of two words in the texts. It fails on two people with one name, a resident with another name in a mission, a name misspelled by a letter, an age that differs, and a choice in a chance meeting that nobody remembers. `--who="Dell Harker"` prints every sentence about somebody, `--facts` and `--near` are for reading. Names that may look alike: `tools/people-ok.json`.
**Chance meetings are remembered.** A choice leaves a flag `enc_...`; the game tells the residents, and whoever has a line `+ enc_... text` in `src/content/residents` says it once, at the next greeting. `^ enc_... | gone` takes somebody off the map for good: Hazel Quinn, when she has gone to Chicago.

## A drive on every road
`python3 tools/worldgen/drive.py` drives each road between the towns at 80 km/h, in the data, and measures the longest time in seconds without anything worth looking at; `--strong` leaves out
painted boards, plain crossings and what stands there many times (barns, windmills, cabins). Goal: under 25 s. It was met before by the first count (longest 13 s) and is met now by the hard one too
(before: 6 stretches over 25 s, longest 64 s; now none, longest 23 s). Thirteen sights did it, each of which stands once, in the manner of its region: a melon stand, a brush arbor for a camp meeting and a
farm being sold up on Grapevine Road; an aeroplane that gives rides and a family going west on the West Dallas Highway; a burnt farm, cattle pens and cotton wagons in line toward the gin; a caboose
somebody lives in where Oklahoma turns into the Ozarks; a deserted watch tower and numbered graves at Eastham; a wagon in the sand near the fairground; the men who lay a pipeline toward Gibsland.
They are in `SIGHTS` (`world_buildings_design.py`) and `SITES` (`world_buildings_lots.py`). Forty kinds of country things that were plain boxes until now have models too (`assets-src/places/country.py`).

| Road | m | Everything, before | after | Only what one remembers, before | after |
|---|---|---|---|---|---|
| Grapevine Road | 1432 | 7 | 6 | 64 | 21 |
| West Dallas Highway | 1279 | 9 | 7 | 49 | 17 |
| Caldwell Cotton Gin Track | 1500 | 10 | 10 | 36 | 15 |
| Highway 73 | 1011 | 11 | 11 | 34 | 21 |
| Eastham Prison Farm Track | 1174 | 8 | 8 | 29 | 16 |
| County Fairground Road | 1844 | 7 | 7 | 24 | 19 |
| Gibsland Road | 1505 | 7 | 7 | 23 | 21 |
| Eastham Prison Farm Road | 499 | 7 | 5 | 22 | 13 |
| Joplin Highway | 941 | 11 | 11 | 21 | 21 |
| Boise City Road | 475 | 7 | 7 | 20 | 20 |
| Highway 75 | 1155 | 7 | 7 | 18 | 18 |
| Hot Springs Bathhouse Road | 1205 | 8 | 8 | 17 | 17 |
| Caldwell Cotton Gin Road | 672 | 7 | 7 | 16 | 16 |
| Highway 80 | 1232 | 5 | 5 | 15 | 15 |
| Brown's Grocery Road | 865 | 13 | 13 | 15 | 15 |
| Enid National Guard Armory Road | 469 | 8 | 8 | 13 | 13 |
| Dove Road | 338 | 5 | 5 | 12 | 12 |
| Stringtown Dance Platform Road | 988 | 8 | 8 | 12 | 12 |
| Love Field Road | 256 | 3 | 3 | 11 | 11 |
| Kilgore Oil Field Road | 1187 | 6 | 6 | 10 | 10 |
| Highway 71 | 576 | 5 | 5 | 10 | 10 |
| Highway 66 | 326 | 4 | 4 | 10 | 10 |
| Sixty-Six Diner Road | 500 | 6 | 6 | 10 | 10 |
| State Line Filling Station Road | 271 | 6 | 6 | 8 | 8 |
| Highway 64 | 621 | 4 | 4 | 8 | 8 |
| Commerce Street Viaduct | 335 | 4 | 4 | 8 | 8 |
| White Rock Lake Boathouse Road | 170 | 3 | 3 | 6 | 6 |
| Trinity Cement Works Road | 226 | 5 | 5 | 5 | 5 |

## What a walker finds on the main streets
`python3 tools/worldgen/streets.py` counts it in the data, for every 100 m of main street, both sides; `--weak` lists the weakest stretches with what is wrong there, `--parts` the pieces round the bank of Dallas. Grapevine had weeks of care and Dallas had
not: 70 points of 100 against 77, and only 3.6 houses to enter in 100 m against 11. Points: how much of a full street each kind of thing reaches (`FULL` in the script), less empty fronts, blank walls and repeated houses. Parked cars are
what the game's own rule gives on average; signs, goods and people are those that are placed. 31 December 2026, after the changes below; nothing of it has been seen in Unreal.

| Town | m | houses to enter | signs | notes and jokes | goods in windows | people at work | people standing | parked cars | lamps | things on the walk | to rob | missions begin | % of the front empty | longest blank wall, m | same houses side by side | points before | points | weakest |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Joplin | 763 | 13 | 24 | 3.7 | 128 | 19 | 34 | 2.4 | 6.8 | 39 | 29 | 0.3 | 12 | 6 | 0.0 | 0.0 | **90** | 87 |
| Kilgore | 418 | 11 | 29 | 3.1 | 109 | 17 | 30 | 2.4 | 4.5 | 39 | 19 | 1.0 | 19 | 5 | 0.0 | 0.0 | **87** | 83 |
| Grapevine | 287 | 11 | 33 | 3.1 | 92 | 15 | 25 | 2.4 | 4.2 | 37 | 15 | 0.4 | 25 | 3 | 0.3 | 0.3 | **84** | 79 |
| Boise City | 552 | 6.9 | 19 | 2.7 | 55 | 13 | 25 | 2.4 | 5.3 | 37 | 14 | 1.8 | 24 | 6 | 0.0 | 0.0 | **84** | 66 |
| Stringtown | 180 | 10 | 56 | 3.3 | 106 | 12 | 13 | 0.0 | 0.0 | 48 | 12 | 0.0 | 26 | 1 | 0.0 | 0.0 | **81** | 78 |
| Dallas | 3796 | 4.8 | 13 | 3.3 | 74 | 13 | 38 | 4.8 | 8.8 | 26 | 21 | 0.9 | 17 | 5 | 0.0 | 0.0 | **80** | 51 |
| West Dallas | 400 | 10 | 30 | 2.5 | 76 | 7.5 | 15 | 0.0 | 0.0 | 56 | 10 | 2.8 | 35 | 3 | 3.0 | 1.0 | **74** | 66 |
| Gibsland | 843 | 8.4 | 6.5 | 1.2 | 19 | 9.1 | 7.1 | 2.4 | 5.2 | 23 | 12 | 1.2 | 34 | 5 | 0.4 | 0.2 | **62** | 41 |

**What was done**, by data only and without a new model: 38 plain houses, warehouses and empty lots became shops (`KIND_OF`), houses of Dallas and shops of Boise City that had been locked can be entered (`OPENED`), and weak streets got more on the
pavement and in the gaps between the houses (`LIVELIER`), all in `world_buildings_lots.py`. Names: `building_names.js`; whoever had a name keeps it, except five garages in Dallas (`WAS` in `_assign.mjs`).

| Stretch | Points | Houses to enter | Goods in windows | Things on the walk | People at work | % empty |
|---|---|---|---|---|---|---|
| Dallas, Harwood Street, part 1 of 8 | **21 → 51** | 0 → 1 | 0 → 0 | 5 → 21 | 0 → 2 | 36 → 11 |
| Dallas, Akard Street, part 1 of 8 | **23 → 71** | 1 → 6 | 0 → 2 | 4 → 33 | 1 → 13 | 43 → 15 |
| Dallas, Harwood Street, part 2 of 8 | **33 → 58** | 1 → 1 | 0 → 0 | 5 → 26 | 2 → 2 | 31 → 6 |
| Dallas, Akard Street, part 8 of 8 | **44 → 85** | 1 → 4 | 2 → 224 | 24 → 40 | 1 → 6 | 15 → 12 |
| Dallas, Elm Street, part 3 of 8 | **50 → 60** | 2 → 2 | 6 → 7 | 7 → 26 | 6 → 6 | 27 → 15 |
| Dallas, Houston Street, part 1 of 6 | **51 → 89** | 3 → 7 | 0 → 20 | 5 → 30 | 10 → 23 | 38 → 14 |
| Dallas, Akard Street, part 2 of 8 | **51 → 86** | 4 → 8 | 3 → 38 | 8 → 34 | 6 → 13 | 45 → 19 |
| Dallas, Commerce Street, part 1 of 10 | **54 → 90** | 2 → 7 | 10 → 227 | 25 → 45 | 2 → 10 | 23 → 21 |
| Dallas, Commerce Street, part 3 of 10 | **54 → 87** | 2 → 7 | 6 → 96 | 20 → 22 | 2 → 11 | 21 → 21 |
| Dallas, Akard Street, part 6 of 8 | **63 → 84** | 2 → 4 | 6 → 72 | 14 → 34 | 10 → 17 | 26 → 13 |
| West Dallas, Eagle Ford Road, part 4 of 4 | **26 → 66** | 8 → 8 | 0 → 8 | 25 → 45 | 1 → 6 | 59 → 31 |
| West Dallas, Eagle Ford Road, part 1 of 4 | **29 → 78** | 10 → 10 | 0 → 85 | 31 → 60 | 1 → 8 | 56 → 39 |
| West Dallas, Eagle Ford Road, part 2 of 4 | **29 → 70** | 11 → 11 | 0 → 104 | 22 → 53 | 3 → 8 | 58 → 38 |
| Gibsland, Depot Lane, part 1 of 1 | **23 → 66** | 4 → 5 | 0 → 23 | 3 → 35 | 4 → 5 | 70 → 24 |
| Gibsland, Bayou Street, part 1 of 1 | **26 → 64** | 8 → 8 | 0 → 4 | 6 → 34 | 5 → 6 | 62 → 19 |
| Gibsland, Main Street, part 3 of 3 | **36 → 63** | 6 → 6 | 1 → 8 | 4 → 30 | 9 → 10 | 68 → 32 |
| Boise City, Main Street, part 3 of 3 | **29 → 88** | 1 → 7 | 0 → 65 | 17 → 42 | 0 → 10 | 41 → 17 |
| Boise City, Railroad Avenue, part 1 of 3 | **50 → 87** | 2 → 8 | 19 → 72 | 12 → 40 | 5 → 13 | 50 → 24 |
| Boise City, Railroad Avenue, part 3 of 3 | **58 → 91** | 4 → 6 | 3 → 43 | 18 → 40 | 6 → 9 | 39 → 23 |
| Grapevine, Dooley Street, part 1 of 1 | **60 → 79** | 7 → 7 | 19 → 22 | 9 → 33 | 8 → 9 | 41 → 20 |
| Grapevine, Main Street, part 1 of 2 | **85 → 85** | 12 → 12 | 137 → 137 | 36 → 38 | 20 → 20 | 27 → 27 |
| Grapevine, Main Street, part 2 of 2 | **88 → 88** | 15 → 15 | 120 → 120 | 38 → 39 | 16 → 16 | 29 → 28 |
| Kilgore, Drillers Row, part 1 of 1 | **81 → 83** | 9 → 9 | 69 → 74 | 24 → 32 | 11 → 11 | 24 → 17 |
| Kilgore, Main Street, part 2 of 2 | **84 → 87** | 11 → 11 | 86 → 92 | 41 → 48 | 17 → 17 | 36 → 23 |
| Kilgore, Derrick Street, part 1 of 1 | **87 → 88** | 12 → 12 | 159 → 163 | 36 → 42 | 22 → 22 | 26 → 23 |
| Joplin, Main Street, part 1 of 4 | **87 → 90** | 14 → 14 | 88 → 89 | 52 → 55 | 21 → 21 | 22 → 16 |
| Joplin, Second Street, part 1 of 3 | **87 → 87** | 10 → 10 | 69 → 72 | 28 → 31 | 16 → 16 | 18 → 17 |
| Joplin, Second Street, part 2 of 3 | **88 → 88** | 10 → 10 | 77 → 81 | 25 → 30 | 20 → 20 | 22 → 18 |
| Stringtown, Highway 73, part 1 of 2 | **75 → 78** | 9 → 9 | 97 → 99 | 38 → 43 | 11 → 11 | 51 → 36 |
| Stringtown, Highway 73, part 2 of 2 | **78 → 84** | 11 → 11 | 111 → 112 | 49 → 53 | 13 → 13 | 39 → 16 |

Swiss Avenue's end of Harwood Street stays the emptiest: gardens and mansions, as it was. **Pieces** (instances), against the limits of `docs/unreal/performance.md`, section 21: at most 5,600 more within 120 m of any stretch in Dallas (limit 8,000), 26,800 within
400 m (40,000), 10 more kinds of things in one place (30), no lamps in the streets. After an edit: the row of commands in `docs/unreal/buildings.md`, "Places of history", then `tools/street-spots.py`.
