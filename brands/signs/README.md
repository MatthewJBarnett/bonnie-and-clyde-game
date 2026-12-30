# Marks and signs of the brands
Rebuild everything (Python 3, Pillow, numpy; no fonts, no Blender, about 30 minutes on a slow machine):

    python3 assets-src/brands/logos.py && python3 assets-src/brands/signs.py && python3 assets-src/brands/signs_sheets.py

One family: `signs.py barn neon`. Look without writing: `signs.py --sheet out.jpg enamel [brand ...]`, `logos.py --sheet out.jpg [brand ...]`.
Text and inks come from `Content/Data/brands.json` and `building_names.json`; run the export first when they change.

**`../logos/logos.json`** `logos[brand]`: `page uv colors layout`. `T_logos_<page>_BC` clean, `_mono` one ink (white = ink), `T_logos_enamel_<page>_BC` chipped iron with bullet holes, `T_logos_worn_<page>_BC` sun and flaking. The worn and enamel cells serve as hanging signs.

**`signs.json`**
- `buildings[building or brand id]` = `{family: item name}`; `sets[family]` = `texture` (with `<page>`), `cell`, `metres` (width, height), `items[name]` = `{page, uv, brand}`. `uv` = left, top, width, height from the top left of the page.
- `boards` (fascia), `painted` (straight on the wall, alpha), `window` (gold leaf, alpha), `enamel`, `barn`, `roof`, `ghost` (two layers of paint, the rival's below), `neon`, `globe` (`<brand>.back` = rear), `door` (vehicles), `mailbox`, `gate`, `privy` (doors of sheds and privies), `cutout` (shapes on brackets).
- **On the building kit's meshes**: `boards` and `painted` use the kit's page grid. Place mesh `kit_mesh` (`sign_text_*`, `wallsign_*`) and put our page into its material slot `kit_slot`. Frame, size and position stay those of the kit; nothing in the kit changes.
- **Neon**: `_BC` daylight, `_light` the colour of the lit glass, `_mask` red = steady, green = letters that fail, blue = border that blinks. Turn green off and some signs say something else (`reads_when_failing`). `tubes` holds the centre lines of letters and border (0..1, y down) for real glass; the picture is only in the masks.
- Everything with alpha except `cutout`, `enamel` and `globe` belongs on decals, floating 10 mm off the wall.
