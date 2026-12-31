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
