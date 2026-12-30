# BCWorldGen: terrain, roads, water, foliage, map
Written, not compiled. This page covers `Terrain* Road* Water* Foliage* World*`, `Content/Python/bc/world.py` and `tools/worldgen`. Buildings and interiors in the same module have their own pages.

## Data formats (depend on these)
`tools/worldgen/gen.py` writes everything to `Content/Data/World/`. The same input always gives the same bytes. **All positions are Unreal centimetres** `[X north, Y east, Z up]`, all angles are Unreal yaw in degrees (0 = north, 90 = east), sizes in centimetres. Nothing here needs replicating: every machine loads the same files.

| File | Contents |
|---|---|
| `network.json` | roads, rail, rivers, footpaths as splines; junction nodes |
| `lots.json` | every building lot and site in towns and countryside |
| `structures.json` | bridges, culverts, levees, tunnels (storm drain, mine), crossings, lakes |
| `height.bcz` | ground height at 1 m, 5041 x 5041, 16 bit. Metres above datum = value / 256 |
| `weight_<layer>.bcz` | landscape paint layers, 1 m, 8 bit |
| `cover.bcz` | what grows or lies there, 1 m, one class per cell; the class names are listed in `scatter.json` |
| `trees.bin` | every tree, bush and large rock: species, position, yaw, scale |
| `scatter.json` | species table and ground-cover mixes per cover class |
| `horizon.bcz` | coarse height out to 40 km for the distant land |

### `lots.json`
`{ "lots": [ ... ] }`, each:
| Key | Meaning |
|---|---|
| `id` | stable, for example `dallas_elm_street_014`. Lots for a named place use the location id: `dallas_bank` |
| `location` | location id, or absent |
| `town` | `dallas west_dallas joplin gibsland boise_city grapevine kilgore stringtown`, or `country` |
| `district` | `downtown deep_ellum railyards market swiss_avenue residential`, or the town id |
| `zone` | `commercial civic industrial warehouse residential mansion shack farm site` |
| `kind` | what stands here: the location type, or a suggestion such as `shop house shack warehouse office farmhouse barn windmill billboard derrick` |
| `pos` | centre of the lot on the finished ground |
| `yaw` | the direction the **front** faces, towards its street. A model whose front is +X gets exactly this yaw |
| `w`, `d` | width along the street, depth away from it |
| `front` | middle of the front edge: where the pavement meets the door |
| `street`, `edge` | street name and road edge id it fronts |
| `walk` | pavement width in front, 0 if none |
| `corner` | true if a second street runs along one side |
| `partyL`, `partyR` | true if the neighbour on that side touches: use a blank party wall. Left and right as seen from the street |
| `floors` | suggested storeys |
| `drop` | fall of the natural ground from the back of the lot to the front, cm. Large values want a stepped cellar or stoop |

The ground inside a lot is graded flat at `pos.Z`, with a 3 to 6 m blend outside it.

### `network.json`
- `nodes`: `{id, pos, town?, place?}`. `place` is a location id.
- `edges`: `{id, name, kind, surface, a, b, half, walk, speed, town?, main?, pts}`. `kind`: `highway road dirt street alley`. `surface`: `asphalt brick concrete gravel dirt`. `half` is half the carriageway. `pts` is `[[X,Y,Z],...]` from node `a` to node `b`, 4 m apart, along the crown of the finished road. Join them with straight lines or a Catmull-Rom spline.
- `rail`: `{id, name, pts, stations:[{place, s}], gauge}` where `s` is the distance along the line and Z is the top of the rail.
- `rivers`: `{id, name, color, pts, half:[...], depth:[...], speed:[...]}`, running downstream; Z is the water surface.
- `paths`: `{id, kind, pts, half}`; `kind`: `foot farm_track river_trail`.

### `structures.json`
- `bridges`: `{id, type, over, edge|rail, edges, a, b, half, deck, pts}` (`edges`: every road that runs over it; `deck`: water level below); `type`: `viaduct truss_through truss_pony timber concrete low_water timber_trestle rail_truss`.
- `culverts`, `levees` `{id, pts, top}`, `crossings` (road over rail) `{pos, yaw, edge, rail}`.
- `tunnels`: `{id, kind, pts, half, height, portals:[{pos,yaw,type}], chambers:[{pos,r,name}]}`; Z is the floor. `kind`: `storm_drain mine cave`.
- `lakes`: `{id, name, color, level, depth, pts}` (closed outline).

### `.bcz` grids
Little endian: `"BCZ1"`, then int32 width, height, bytes per sample, filter, raw size, packed size, then a zlib block. Filter 1 means each row stores differences from the sample before it. Order is Unreal landscape order: index = `ix + iy * width`, `ix` runs north from X = -252000, `iy` runs east from Y = -252000.

### Hook for other map builders
`bc/world.py` creates `/Game/Generated/World/BC_World` and then calls `populate(ctx)` in any of these modules that exists: `bc/towns.py bc/interiors.py bc/rail.py bc/vehicles.py bc/environment.py`. `ctx.lots`, `ctx.network`, `ctx.structures` are the parsed files and `ctx.actors` is the editor actor subsystem. Actors made there should carry the tag `BCGenerated:<module>` and remove their own old ones first. Never place anything by hand-typed coordinates.
