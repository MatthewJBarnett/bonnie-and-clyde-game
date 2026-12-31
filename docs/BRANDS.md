# Brands, signs and jokes on the walls
The shared universe behind every sign, tin, poster, billboard and scribble. Text: `src/content/brands/*.js`. Game data: `Content/Data/brands.json` (1,038 records) and `Content/Data/building_names.json` (1,409 buildings).

    node src/content/brands/_lint.mjs && node src/content/brands/_assign.mjs --write && node tools/check-content.mjs brands && node tools/export-data.mjs

Run it after any change here or in `buildings.json`. `_lint.mjs` fails on broken references, names other content already uses, real brands, repeated lines, and jokes in the solemn places.

## Tone
- **Clear first, silly second** (Matthew, 30 December 2026: "Ads should be clear, understandable, just a bit silly"). Somebody driving past at 40 miles an hour must know at once what is sold and get the joke without thinking. One joke an ad. If a line needs explaining, a second reading, or knowledge of another sign, change it. "Nobody for Assessor" was his example of a bad one.
- **A straight face.** Whoever made the sign believes it. Never draw a wink, "ha ha" lettering or a cartoon where a real 1932 painter would have painted a proud ham.
- Laugh at power, greed, advertising, quacks, pomposity, human nature. Never at being poor, race, disability, tragedy; no slurs; no children as the butt.
- **No jokes** at Sailes Road, on Dove Road, at Forty Steps, or on graves the story grieves for. Records noted "no joke" are drawn plainly. After 1 April 1934 several signs stop joking (`bonny_blade`, `ready_when`, `sure_pane`). Keep that: it is the point.
- Everything is invented. A new mark must not look like a real one: change the shape, not one letter.
- `joke` is for us. Never print it.
- **Before you add a line, five questions.** Is the product or service named in plain words, on this very sign? Would somebody of today, who knows nothing about the 1930s, get it in two seconds? Is it one joke? Does it stand alone, without its rival, its next board or its history? Would you smile? One no, and it goes.
- Short everyday words, American spelling. Plain claim, silly twist: "Pete Has Not Slept Since 1919. Percolator Pete's Coffee". "Gas and Eggs. Different Hoses". "What Hole? Mayor Clodfelter".
- Shop names say the trade: in the name or in the second line (`TOO MANY TRUMPETS ~ MUSIC SHOP`). A brand's second line on its mark (`logos_marks_*.py`) does the same.
- A running joke is a bonus for those who come back. Every step must also work for somebody who sees only that one.

**Rewritten on 30 December 2026** to these rules, about 2,900 lines. No `brand`, sign, poster or mark id was removed or renamed, so placed pictures stay valid. Only lists of shop names that mixed several trades were split by trade (`names:joplin_shoes_barber` is now `names:joplin_shoes` and `names:joplin_barber`, and so on); nothing refers to those ids.

## Records
Every record has `id` and `record`. Ids of everything but brands start with the record, for example `film:fog_two`.

| `record` | Count | Fields |
|---|---|---|
| `brand` | 269 | `name` `kind` `group` `owner?` `town?` `region` `since` `motto` `slogans[]` `products[]` `look` `appears[]` `rivals[]` `joke` `fate?` |
| `billboard` | 61 | `brand` `road:[a,b]` or `at` `headline` `small` `art` `later[]` |
| `rhyme_boards` | 24 | `brand` `road` `boards[]` in the order they are driven past, from `road[0]` to `road[1]`, about 30 m apart |
| `film` | 40 | `title` `studio` `stars[]` `released` (month its posters go up) `genre` `taglines[]` `art` |
| `election` | 30 | `brand` (or `-`) `office` `town?` `region` `when` `headline` `small` `defaced` (what somebody did to it) |
| `handbill` | 40 | `town?` `region` `style` (a lettering) `when` `headline` `body` `foot` |
| `window_card` | 60 | `uses[]` (building uses) `town?` `region` `text` |
| `wall` | 125 | `kind` `uses[]` `rooms[]` (`bank:manager`) or `at[]` (one building) `town?` `region` `when` `m` (metres) `paper` `lettering` `brand?` `headline` `lines[]` `column?` (pairs, "left ... right") `foot` `art` `rank` (1 = large, few words, hang first). What hangs indoors: `walls.js` |
| `mark` | 132 | `how` (chalk paint carved pencil scratched soap charcoal dust nails) `by` `at` or `road` `when` `text` `note` |
| `church_board` | 31 | `church` (brand or place) `town?` `region` `when` `lines[]` |
| `epitaph` | 30 | `name` `years` `at` `lines[]` |
| `place_name` | 60 | `kind` `name` `at` `why`. Small names beside those of the map, never instead of them |
| `running` | 32 | `title` `about` `steps[{when,surface,at,text}]` |
| `building_names` | 90 | `towns[]` (`deep_ellum` is the district) `uses[]` `names[{text,sub?,brand?}]` |
| `households` | 1 | `surnames[]` `gates[]` |

**`look`**: `colors` (hex, ground first, then lettering, then accent), `inks` (their names), `lettering`, `symbol` (what to draw), `era` (`1890s` `1900s` `1920s` `1930s`: the style of the layout, from the year the firm began; its later goods may be newer).
**`lettering`**: gothic condensed egyptian tuscan roman script spencerian deco blackletter stencil showcard typewriter rope chalk hand. Described in `LETTERING` in `_kit.js`; so are the inks and the 32 surfaces of `appears`.
**Text in brackets** describes what is seen, it is not lettering: `(a grin, and no words)`. ` / ` inside a running joke separates two signs or two lines.
`region: all` = sold everywhere. A record without `town` hangs anywhere in its region.

**`when`** (absent or empty = always): `from` and `before` (story date), `after` / `not` (mission id), `deed` (a news event) with `at` (place) and `count` (times it has happened), `weather`, `hours`, `day`. All must hold. For `later[]` and `steps[]` the **last** entry that holds is showing. Dates come from the game's calendar; nothing here changes it.

## Names of buildings
`_assign.mjs` gives each ordinary building one name and never the same twice: shops by town and use, 51 barns a painted advertisement, homes a letter box (40 of them with a `gate` line as well), a hundred sheds and privies a painted door. Named places of the story keep their own names and are not in the file.
`building_names.json`: `{id, surface: sign|mailbox|barn|door, text, sub?, brand?, gate?}`, `id` as in `buildings.json`. With a `brand`, use its `look`; without one, the district's usual sign painter.
`world_buildings_design.py` reads this file and falls back to its own short lists. Feuding shops (`FEUDS` in `_assign.mjs`) trade places until they are neighbours. Where everything else hangs: `docs/unreal/brands.md`. `finds.js`: small marks for the drain, roofs and cellars, and signs that answer what the players do.

## Worth placing with care
- **Feuds are better with sight lines**, though every sign works alone: the two Otts across one Dallas street; Lem and Clem; Contrition Soap facing the bank; Mabry's two promises on the two sides of one board; Purdy at street level, Gustafson's window directly above.
- **Pairs that like to be neighbours**: Last Chance and First Chance Gas 300 m apart; Gassaway's two billboards in a row.
- **Threads in the marks**: Kildare, who travels the wrong way; M + J on the lake bench; the convict who counts; O.F., who corrects spelling by lantern; the noughts and crosses of two strangers at the station. Same hand every time, never explained.
- **Endings that turn kind**: the Otts, the marathon couple, Widow Lane, the two churches, Noah's umbrellas, the one green field at Enid. Let the player find them.
- Two or three jokes in a view at most. Most of a street should be plain signs, or none of them is funny.
