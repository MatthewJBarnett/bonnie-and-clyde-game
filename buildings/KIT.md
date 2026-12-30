# Building kit
Modular pieces for every building in the game. Sources: `assets-src/buildings/*.py`. Machine-readable list with sizes, sockets, slots: `catalog.json`.
Materials: `materials.json` and `textures/`. Ready-made buildings as piece lists: `assemblies/*.json`.

## The grid (binding for the assembler)
| Thing | Value |
|---|---|
| Bay (width of one wall piece) | **2.5 m**; half pieces 1.25 m (`_h`). A town lot is 3 bays, 7.5 m (25 ft) |
| Ground storey, shops | **4.4 m** (`_g`) |
| Upper storey, commercial, stone, stucco | **3.6 m** |
| House and shed storey | **3.0 m** (`clap_*`, `shack_*`) |
| Parapet row | **1.2 m** (`_p`) on top of the last storey; copings and cornices stand on it or hang on its face |
| Wall depth | 0.30 m brick, stone, stucco; 0.15 m clapboard; 0.06 m shack. Interior wall skins stand on the inside face |
| Roof pitch | 8 in 12: 2.5 m of run rises **1.667 m**. Panels are 2.5 m along the ridge |
| Brick | course 66.7 mm (3 = 0.2 m), module 208.3 mm (12 = one bay) |

**Axes in the files** (metres, Blender): a wall piece spans x -1.25..1.25, its outside face is the plane **y = 0** and looks towards **-Y**, inside is +Y, z = 0 is its storey floor. Origin = bottom centre of the outside face.
Rotation is counter-clockwise seen from above, in degrees. For a footprint W x D centred on (0,0): front y=-D/2 rot 0; right side x=W/2 rot 90; back rot 180; left rot 270.

### Joints: one filler at every vertical joint
Brick and ashlar courses are staggered, so each bay leaves half-unit pockets at both ends. Every joint gets exactly one filler of the same height and material:
- `*_seam` between two bays in the same plane (origin on the joint),
- `*_corner` at an outside corner. Origin on the corner. Rot 0 = front-left corner (arms run +X and +Y), front-right 90, back-right 180, back-left 270,
- `*_end` at a free end or a party wall (closes a left end), `*_end_r` a right end,
- `pier_*` or `quoin*` may be laid over a joint in addition (0.1 m proud).

Clapboard, stucco, shack, tin, fieldstone and sod run through and only need `*_corner` (fieldstone: `quoin_house`, `quoin`, `quoin_g`).

### Names of wall pieces
`<family>_<part><height>[_variant][_h]`. Families: `brick`, `brick_side` (light version for alleys and party walls), `ashlar`, `ashlar_rust` (rusticated), `field` (fieldstone), `stucco`, `clap`, `shack`, `barn` (painted boards), `tin`, `sod`.
Height: nothing = the family's usual storey (3.6 m brick, ashlar, stucco; 3.0 m the others), `_g` = 4.4 m, otherwise `_30 _36 _44`; stucco at 3.0 m is `_house`. `_h` at the end = half bay.
The catalog has the same facts as fields: `style hole height width variant`.

| Hole | Opening | Part name | Fits |
|---|---|---|---|
| none | | `wall` | |
| `w1` | 1.25 x 2.0 at 0.8 | `win` (houses: `win_big`) | `win_w1_*` |
| `w2` | two of 0.833 x 2.0 | `win_pair` | `win_w2_*` |
| `w3` | 2.083 x 2.0 | `win_wide` | `win_w3_three`, `factory_w3` |
| `w4` | 0.833 x 1.6 | `win_small` (houses and brick_side: `win`) | `win_w4_*` |
| `d1` | 1.042 x 2.2 | `door` (`brick_door_d1`) | `door_d1_*` |
| `d2` | 1.667 x 2.6 | `door_d2` | `door_d2_*` |
| `g1` | 2.292 x 2.4 | `garage` | `door_g1_*` |

**Arched holes need arched windows**: walls with `seg` or `hood` in the name take `win_*_seg*`, walls with `round` take `win_*_round` or `win_church_w2`; `brick_side_win` is `seg`. The catalog field `arch` on windows says which.
Put windows and doors on the wall's sockets `win`, `win_l`, `win_r`, `door`: the depth in the wall is included. Dressings (`dress_w1_*` ...), `bars_*`, `boards_*`, `shutters_*` go on the same socket or on the window's `dress` socket.
Behind a window that cannot be entered put `room_*` (3.6), `room30_*`, `room44_*` with the same transform as the wall bay. A corner bay gets **one** room, the front one: its walls are one-sided, so the side window looks into the same room.

### Shopfronts (whole ground-floor bays)
`shopfront_*` 4.4 m, `shop36_*` 3.6 m: `win_wood|prism|tile`, `half_*`, `entry` (door in the wall plane), `entry_pair`, `recess_wood|tile` (door 1.1 m inside, needs that depth free). Put `shopfront_column` on every joint. Sockets: `sign awning blade gold goods lamp`.

### Roofs
- Flat: `roof_flat_a|b` 2.5 x 2.5 (`_h` 1.25 x 2.5, `_q` 1.25 x 1.25), origin at the middle, top at z=0. The slab is 0.2 m thick: keep it inside the walls (squeeze the field by 0.25 m on each side, `scale` in the assemblies), or its edge shows as a pale band in the brick. `roof_flashing` along parapets.
- Pitched: `roof_<cover>` one bay along the eave, 2.5 m of run; `_run125` = 1.25 m of run, `_h` = half bay. Covers: `comp green cedar tin rust clay seam roll`. Origin on the eave line (outside face of the wall, top of the wall); the plane climbs towards +Y. The next panel up goes on socket `up`.
- `_eave` strip and `eave_open|eave_box` at the same transform; `_verge` 0.15 m outside a gable wall with `verge_board`; `ridge_<cover>` on the ridge line.
- Hips: `_hip_l` at the left end of a side, `_hip_r` at the right end (`_125` = the 1.25 m step), `hipcap_<cover>` with the transform of `_hip_l`, `_eave_corner` on the building corner.
- Sheds and porches: `roof_tin_low`, `roof_rust_low`, `roof_roll_low`, 2 in 12.
- Gables: `clap_gable_050|062|075|087|100|125` = width in decimetres.

### Working examples
`assemblies/*.json` are complete buildings: `{piece, x, y, z, rot, swap, tint, scale}`, in the axes above. They show every joint done right: `dallas_hardware dallas_drugs dallas_palace dallas_dry_goods dallas_bank dallas_hotel joplin_saloon joplin_drugs joplin_white joplin_bank joplin_hideout tourist_court church depot courthouse farm_house shotgun_house shack_house`. Their generator is `assets-src/buildings/assemble.py`.

### Signs
`signs.json`: `{"MARCO'S CAFE": {"board": piece, "painted": piece, "blade_neon": piece, "neon": piece, "carved": piece, "roof": piece}}`. Real lettering, better than engine text. Add a name to `assets-src/buildings/signtext.py` (append only), then run `paint_signs.py` and `build.py`.
Decals `decal_*`: streaks, soot, posters, handbills, gold leaf for windows, house numbers, painted advertisements.

## Piece families
| Family | Pieces |
|---|---|
| Parapets, copings | `brick_parapet_plain|corbel|dentil|panel|date`, `stucco_parapet`, `ashlar_parapet`, `ashlar_balustrade`, `clap_falsefront`, `coping_clay|stone` |
| Cornices | `cornice_grand` (1.2 m), `cornice_bracket` (1.0), `cornice_small` (0.6): origin = their lower edge on the wall face; `zcornice_*_h|corner|end`; `pediment_metal`; `belt_stone|terracotta` |
| Awnings | `awning_stripe|plain|torn|zrolled|zside`, `canopy_metal` |
| Fire escapes | `fire_escape_a|b|top` one storey each, 5 m wide, `fire_escape_ladder`, `ladder_roof` |
| Porches | `porch_deck` (2.5 m deep), `porch_post_*` 2.6 m, `porch_beam`, `porch_rail`, `porch_lattice`, `steps_wood_1..4`, `steps_stone_1..4`, `steps_wide` (0.99 m) |
| Stairs | `stair_30|36|44`, `stair_outside_30|36`, `stair_landing` |
| On roofs | `chimney_*`, `water_tank`, `roof_skylight`, `roof_stairhead`, `roof_vents`, `roof_sign_frame`, `roofletters_*`, `flag_pole_roof` |
| Wires, drains, lamps | `wire_10|20|30`, `wire_single_*`, `wire_service`, `wire_crossarm`, `downspout*`, `gutter`, `lamp_wall_gooseneck`, `lamp_globe_wall`, `lamp_standard_bronze` |
| Interiors | wall skins `int_<finish>_<hole>[_house|_g]` (2 cm, on the inside of an outer wall) and partitions `part_*` (12 cm); finishes `plaster paper wainscot bead tile`; clear heights 3.35, 2.75, 4.15; `ceiling_*`, `floor_*`, `int_zcolumn`, `fireplace` |
| Civic | `column_ionic_56|68|80`, `column_doric_36|44`, `pilaster_stone_*`, `entablature_stone*` (1.4 m), `pediment_stone_050..150`, `stone_eagle`, `stone_urn`, `clock_tower_courthouse` |
| Theatre | `theatre_marquee_palace|jazz|small`, `theatre_blade_palace`, `theatre_ticket_booth`, `theatre_pier*`, `poster_case` |
| Depot, church, roadside | `depot_bay`, `depot_bracket`, `depot_platform_canopy`, `steeple`, `church_rose`, `church_cross`, `station_canopy`, `court_carport`, `outhouse` |

## Sockets
Empties in the GLB named `SOCKET_<name>`, repeated in `catalog.json` as `[x, y, z, degrees]`. `top` = where the next storey starts. Glass that can break is a node `window_*`; moving doors are nodes `door_*` with the origin on the hinge. `UCX_*` boxes are collision; a piece without them is not meant to be walked into.

## Materials
GLBs contain no images. Material names in the GLB are **slots**, listed in `materials.json` with textures, metres per tile (already in the UVs) and settings, including ready values for the master material `M_BC_Kit`. Normal maps are DirectX.
- `brick_red` can be swapped for `brick_brown`, `brick_buff`, `brick_white` (painted). `asphalt` for `asphalt_green`.
- Slots with `tint` take a colour per building; good period colours are in `palettes`.
- Vertex colour: R = random number per brick, board, tile; G = cavity (1 open, 0 deep); B = grime; A = edge wear. **Add the per-instance random to R** before choosing the palette colour, `frac(R + PerInstanceRandom)`, otherwise the same dark bricks repeat in every bay.
- Night: raise the emission of `window_lit`, `shade`, `bulb`, `milk`, `stained`, `neon_*`.

## Build
`/opt/blender/bin/python assets-src/buildings/btex.py` surfaces, `paint_signs.py` lettering, `build.py [words]` pieces (1.5 minutes for all), `assemble.py` example buildings. `assets-src/buildings/run.sh sheet.py <jobs>` renders.
The GLBs are written by `bk.write_glb`, not by Blender's exporter: smaller files, exact vertex colours, sockets.
