# Brands in the world: signs, posters, tins, scribbles
Written and checked offline; `bc/brands.py` ran against a stand-in for the editor, **not in Unreal**. Words and rules of taste: `docs/BRANDS.md`. Pictures of the result: `docs/unreal/shots/art/brand_map.jpg` (every sign), `brand_streets.jpg` (some fronts, straight on), `brand_extras.jpg` (what `brands_art.py` draws).

    node src/content/brands/_assign.mjs --write && node tools/export-data.mjs     # words, names of buildings
    python3 assets-src/brands/logos.py && python3 assets-src/brands/signs.py      # and print_all.py: pictures
    python3 tools/worldgen/brands_art.py                                          # running jokes, small place names, finds; 3 minutes
    python3 tools/worldgen/brands.py --map                                        # places everything, checks, map; 2 minutes
    python3 unreal/BonnieClyde/Content/Python/bc/world_buildings_check.py --write # names into buildings.json

Run the last three **whenever words, pictures or the map change**: the file holds places on picture pages, and those move when a page is drawn again.

| File | What |
|---|---|
| `tools/worldgen/brands.py` | decides what hangs where; `brands_kit.py` free walls, sight lines, roads; `brands_check.py` the checks and pictures |
| `Content/Data/brand_placements.json` | the result, for the editor and for the game |
| `bc/brands.py` | `populate(ctx)` puts it in the map, `material(page)` makes `MI_Signs_<page>` when first asked, `build()` all pages |
| `bc/world_buildings_design.py` | `christen()` gives a building its name from `building_names.json`; `pieces.brand_board()` hangs it, one box a sign (performance.md, 4) |

Names: about 780 shops and offices have their own sign. The old name is in `buildings.json` as `plain`. Where the old grammar wanted neon, the kit's word for the trade (DRUGS, EATS, LOANS) hangs beside the painted name.

## Rules the generator keeps
- Free wall is measured on the finished pieces of each house: windows, doors, awnings, drainpipes, fire escapes, party walls, lower neighbours.
- Big boards stand on the right, turned 14 degrees to the road, and only where a driver sees them from at least 35 m between the trees. Rhymes stand 28 m apart in the order they are driven past. Pairs follow each other.
- The same picture never twice within sight outdoors. Films and elections run in series, so that neighbours show different ones on every date.
- Nothing at Sailes Road, on Dove Road (but the two names in chalk), or where the mail driver lies east of the dust farm (`SOLEMN`).
- `brands.py` fails on: signs over each other, inside walls, on carriageways, on the driver's left; rhymes out of order; a town with views that have nothing to read; 400 m of road with nothing.

## `brand_placements.json`
Centimetres and Unreal axes. `x y z` is the middle of the **back** of the picture, `yaw` the way it looks, `w h d` its size.
| Key | Contents |
|---|---|
| `pages` | page -> `file` under `SourceArt/brands`, `painted` (alpha is paint on the wall) |
| `art` | picture -> `page`, `rect` (u0 v0 u1 v1) |
| `places` | what never changes: `a` picture, `k` kind, `l` layer (`far street small inside`), `t` town, `b` building, `p` pitch, `cut` a part of the picture, `g` `neon tin bottle` |
| `changing` | the same with `id`, `states: [{when, a, w, h}]`, `rotate` (days), `place` |
| `months` | the leaf on every wall calendar: `arts` 1932-01 to 1934-12 |
| `press` | paper id -> `ads` (firms of its region first), `comics`, `notice` (the undertaker's) |
| `fleet` | `doors` for vans by region or town, `trains` names of engines by station, `boxcars` |
| `boxes models tubes replaced rhymes` | posts and frames, billboards and stones, neon glass, kit pictures that ours take the place of, where each rhyme begins |

**`when`** is that of `docs/BRANDS.md`: `from before after not deed at count weather hours day`, and `legend` (hero butcher famous ghost: as the crew is known in that town); all must hold. A deed counts for a town only once word of it has reached that town. **The last state that holds is showing; a state without `a` shows nothing.** `count` is how often the deed has happened, at `at` if given, else anywhere. With `rotate`, all undated states take turns: number `(day / rotate) mod n`; a dated one that holds wins.

What changes: 40 films in their months; candidates before and after the vote; billboards that lose a throat; the Otts; the hole in Joplin; the ball of string; the widow's rhymes; every bank and 40 shops answer their own robberies and fires (`react_*`); a tourist court, a diner and a garage make money from the players' fame, until 2 April 1934.

**In the game:** `BCSignSubsystem` (BCWorldGen) shows the states on every machine, `BCSignStateComponent` (BCLife) counts what each town has heard, saved and replicated. Signs near the camera only, and only while nobody looks at them. Where somebody was killed, no sign answers deeds. `BC.Signs 50` lists the signs around you; `BC.SignDeed bank_robbery dallas_bank` tells all towns of one more. Written, not compiled.
