# Printed matter
Pictures for `src/content/brands`, drawn in code. Command: top of `print_all.py`. Words come from `Content/Data/brands.json`, so run it again after a change there.

| File | Makes | In `SourceArt/brands/` |
|---|---|---|
| `billboards.py` | 61 boards and what they say later, rhyming boards | `billboards/*.jpg` 2048 x 1024, `rhymes_*.jpg`, `billboards.json` |
| `posters.py` | films, elections, circus and boxing bills | `posters/films_*`, `elections_*`, `bills_*`, `posters.json`, `torn_masks.png` |
| `print.py` | labels, round tins, matchbooks, calendars, fans, cards, notes, handbills, window cards, church boards, wall writing, grave stones, newspaper advertisements, comic strips, framed pictures | `print/<group>_*`, `print.json` |

`print_kit.py` curves, lettering, engraving, wear. `print_folk.py` people, hands, beasts, machines. `print_goods.py` labels and small goods. `print_fonts/` open fonts (OFL). The small pictures on labels are those of `logos_marks_*.py`.

**JSON**: id -> `sheet`, `rect` (left, top, right, bottom, 0..1 from the top left), `px`, `m` (width and height in metres), and the record's own `when town region at road uses brand`. `id#1`, `id#2` are the entries of `later[]`; `rhyme_boards:id#n` is board n in driving order.
- `tins` (round lids), `fans`, `marks`, `stones` have transparency; use `marks` and `stones` as decals. Everything else is opaque. Not aged further: sun, dust and holes are painted in.
- `torn_masks.png`: 8 grey masks (4 x 2) for the opacity of any pasted poster.
- Labels have the proportions of the furniture kit's `can_*`, `box_*`, `lab_*` cells, cards and notes those of `cards`, `cardback`, `bill_*`: put our sheet in the slot and move the uv from the old cell to ours.
- `calendar:*` has `pad`, the place for the page `month:YYYY-MM` of the game's date.
- `matchbook:*` is the cover laid flat; `front` is the part a player sees.
- `picture:*` has `title` for a small plate or a caption.
- No joke is printed on `film:farm_picture`, `church_board:grape_easter`, `mark:grape_flowers`, `picture:black_sunday`. Keep them so.
