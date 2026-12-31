"""Solved building -> the pieces that stand in the map. Pure Python.

Kit pieces (SourceArt/buildings/KIT.md) are used wherever the catalog has them. Flat things (plaster, floorboards, skirting, treads,
slabs) are plain boxes in the tileable surfaces, which is what they are in reality. Anything the kit does not have yet falls back to boxes too,
so the world always closes; `python3 world_buildings_pieces.py` lists what fell back.

A piece: {m: 'kit:<name>' | 'art:<name>' | 'box', x, y, z, yaw, pitch, roll, s: (x, y, z) scale or size in metres for boxes,
          mat: surface of a box, swap: {slot: slot}, tint: {slot: 'rrggbb'}, g: group, c: collision profile or None, layer}
Building space: metres, x to the street, y right, z up from the ground floor.
"""
import json
import math
import os
import re

try:
    from . import world_buildings_compile as compile_
    from . import world_buildings_furnish as furnish_
    from . import world_buildings_lots as lots_
    from . import world_buildings_plan as plan_
except ImportError:
    import world_buildings_compile as compile_
    import world_buildings_furnish as furnish_
    import world_buildings_lots as lots_
    import world_buildings_plan as plan_

# BC_SOURCEART: the models of another checkout, for work in a second worktree.
ART = os.environ.get('BC_SOURCEART') or os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'SourceArt'))
SOLID = 'BCBuilding'

PAINT = dict(white='ece7d9', white_old='d9d2bf', cream='e2d3a8', green_old='7f9078', blue_old='8a9aa3', yellow_old='cdb06a', brown='7a5a40', grey_bare='9a9184', red='8c3a2a', barn_red='7a2a20')
TRIMS = ['e4dcc8', 'd9d0b8', '4a5a46', '5a3a2c', 'cfc6ae', '3e4a52']
DOORS = ['3d4a3a', '5a2f22', '2f3b45', '6b4a2e', '7a2a20', '4a4038']
AWNINGS = ['5b6b4a', '7a3a2c', '3f5566', '8a6a3a', '6a6a5a']
WALLS_IN = dict(rich=['c9b98f', 'a8b09a', 'b99a80', 'd0c6a8'], plain=['d8ceb4', 'cfc7b0', 'b9c0ae', 'c8b48e'], poor=['a89a7c', '9a8f78'])


class Catalog:
    """What the artists have delivered: SourceArt/<area>/catalog.json."""

    def __init__(self, art=ART):
        self.art = art
        self.rows = {}
        for area in ('buildings', 'furniture', 'props', 'rail', 'nature', 'weapons', 'vehicles'):
            folder = os.path.join(art, area)
            if not os.path.isdir(folder):
                continue
            for name in sorted(os.listdir(folder)):
                if not (name.startswith('catalog') and name.endswith('.json')):
                    continue
                with open(os.path.join(folder, name), encoding='utf-8') as f:
                    rows = json.load(f)
                rows = rows.get('pieces', rows) if isinstance(rows, dict) else rows
                if isinstance(rows, dict):
                    rows = [dict(v, name=k) for k, v in rows.items()]
                for row in rows:
                    if isinstance(row, dict) and row.get('name') and row['name'] not in self.rows:
                        self.rows[row['name']] = dict(row, area=area)
        self.missing, self.used, self.memo = {}, {}, {}
        # Real lettering for the names in the plan: text -> {board, painted, blade_neon, neon, carved, roof}.
        self.signs = {}
        path = os.path.join(art, 'buildings', 'signs.json')
        if os.path.exists(path):
            with open(path, encoding='utf-8') as f:
                self.signs = json.load(f)
        # Pages of signs drawn for the brand bible, and the pictures and calendars that bc/brands.py hangs instead of the kit's.
        self.brand_signs, self.replaced = {}, {}
        path = os.path.join(art, 'brands', 'signs', 'signs.json')
        if os.path.exists(path):
            with open(path, encoding='utf-8') as f:
                sets = json.load(f)['sets']
            self.brand_signs = {k: sets[k] for k in ('boards', 'painted') if k in sets}
            # What was drawn later, on pages of its own (assets-src/brands/signs.py --more).
            later = os.path.join(art, 'brands', 'signs', 'signs_2.json')
            if os.path.exists(later):
                with open(later, encoding='utf-8') as f:
                    for k, more in json.load(f)['sets'].items():
                        if k in self.brand_signs:
                            self.brand_signs[k]['items'] = {**more['items'], **self.brand_signs[k]['items']}
        path = os.path.join(art, '..', 'Content', 'Data', 'brand_placements.json')
        if self.brand_signs and os.path.exists(path):
            with open(path, encoding='utf-8') as f:
                self.replaced = json.load(f).get('replaced', {})

    def find(self, role, *patterns, area='buildings', pick=0):
        """The first pattern that matches gives the candidates; pick chooses among them. None is remembered as missing."""
        key = (role, patterns, area)
        if key not in self.memo:
            found = []
            for p in patterns:
                rx = re.compile(p)
                found = sorted(n for n, r in self.rows.items() if (area is None or r['area'] == area) and rx.fullmatch(n) and (not n.endswith('_broken') or 'broken' in p))      # wrecks are for when somebody has hit it
                if found:
                    break
            self.memo[key] = found
        found = self.memo[key]
        if not found:
            self.missing[role] = self.missing.get(role, 0) + 1
            return None
        name = found[pick % len(found)]
        self.used[name] = self.used.get(name, 0) + 1
        return name

    def wall(self, styles, hole, height, half=False, variant=None, pick=0):
        """A wall bay by what it is: style, opening, storey height, width."""
        key = ('wall', styles, hole, height, half, variant)
        if key not in self.memo:
            found = []
            for style in styles:
                rows = [r for r in self.rows.values() if r.get('style') == style and r.get('hole') == hole and abs(r.get('height', 0) - height) < 0.05 and abs(r.get('width', 0) - (1.25 if half else 2.5)) < 0.05]
                best = [r for r in rows if variant and str(r.get('variant') or '').startswith(variant)] or [r for r in rows if not r.get('variant')] or rows
                found = sorted(r['name'] for r in best)
                if found:
                    break
            self.memo[key] = found
        found = self.memo[key]
        if not found:
            role = '%s %s %.1f%s' % (styles[0], hole, height, ' half' if half else '')
            self.missing[role] = self.missing.get(role, 0) + 1
            return None
        name = found[pick % len(found)]
        self.used[name] = self.used.get(name, 0) + 1
        return name

    def has(self, name):
        if name in self.rows:
            self.used[name] = self.used.get(name, 0) + 1
            return True
        self.missing[name] = self.missing.get(name, 0) + 1
        return False

    def places(self, row, names):
        """Empties of a model by name, in Blender metres. glTF has Y up."""
        try:
            with open(os.path.join(self.art, row['area'], row['name'] + '.glb'), 'rb') as f:
                size = int.from_bytes(f.read(20)[12:16], 'little')
                nodes = json.loads(f.read(size)).get('nodes', [])
        except (OSError, ValueError):
            return {}
        above = {c: i for i, n in enumerate(nodes) for c in n.get('children', ())}
        out = {}
        for i, node in enumerate(nodes):
            if node.get('name') in names:
                x = y = z = 0.0
                at = i
                while at is not None:
                    t = nodes[at].get('translation') or (0, 0, 0)
                    x, y, z = x + t[0], y + t[1], z + t[2]
                    at = above.get(at)
                out[node['name']] = [x, -z, y, 0.0]
        return out

    def sockets(self, name, prefix):
        """Sockets of a piece in building axes: [(name, x, y, z, yaw)]. The catalog has Blender metres: front -Y, right -X."""
        row = self.rows.get(name) or {}
        given = row.get('sockets') or {}
        if isinstance(given, list):
            # Props, rail and weapons list only the names. The places are in the model.
            given = row['sockets'] = self.places(row, given)
        out = []
        for n, p in sorted(given.items()):
            if n == prefix or n.startswith(prefix + '_'):
                p = p.get('pos', p) if isinstance(p, dict) else p
                yaw = -float(p[3]) if len(p) > 3 and not isinstance(p[3], (list, tuple)) else 0.0
                out.append((n, -float(p[1]), -float(p[0]), float(p[2]), yaw))
        return out


# Names the artists may have given to the things furnish.py and compile.py ask for. The name itself is always tried first.
ALIAS = {
    'mirror_wall': ['cabinet_medicine'], 'meat_case': ['counter_display'], 'ticket_window': ['teller_cage'], 'feed_bin': ['crate_large'], 'washing_machine': ['washtub_yard'], 'ironing_table': ['table_fabric'], 'rack_clothes': ['coat_rack'],
    'shelf_shoes': ['shelf_store'], 'mirror_tall': ['dresser_mirror'], 'dress_form': ['coat_rack'], 'cell_toilet': ['bucket'], 'table_dining': ['table_kitchen'],
    'counter_shop': ['counter_store', 'counter_wood', 'shop_counter', 'counter'], 'counter_glass': ['counter_display', 'showcase', 'display_case', 'counter_showcase', 'glass_counter'],
    'counter_lunch': ['counter_diner', 'lunch_counter'], 'shelf_goods': ['shelf_grocery_[ab]', 'shelf_grocery', 'shelves_stocked.*', 'shelf_stocked.*', 'shelf_cans'],
    'shelf_dry': ['shelf_store', 'shelf_fabric', 'shelf_drygoods', 'shelf_cloth'], 'shelf_tools': ['shelf_store', 'shelf_hardware'], 'shelf_bottles': ['shelf_store', 'shelf_liquor', 'back_bar.*'],
    'shelf_drugs': ['shelf_pharmacy', 'shelf_medicine', 'drug_shelf'], 'table_display': ['table_fabric', 'display_table'], 'barrel_goods': ['cracker_barrel', 'barrel', 'barrel_crackers'],
    'sack_stack': ['sacks_pile', 'sacks.*', 'feed_sacks', 'flour_sacks'], 'rack_clothes': ['clothes_rack', 'garment_rack'], 'dress_form': ['mannequin.*'], 'mirror_tall': ['mirror_cheval', 'mirror_floor'],
    'scale_counter': ['scale.*'], 'icebox_soda': ['soda_cooler', 'cooler_soda'], 'bar_counter': ['bar', 'bar_front', 'saloon_bar'], 'back_bar': ['bar_back', 'backbar'], 'bar_stool': ['stool_bar', 'stool'],
    'booth': ['booth_diner', 'booth_seat', 'cafe_booth'], 'table_round': ['table_saloon', 'table_cafe'], 'table_square': ['table_saloon', 'table_small', 'table_cafe', 'table_kitchen'], 'table_poker': ['poker_table'],
    'jukebox_phonograph': ['phonograph_cabinet', 'phonograph.*', 'gramophone'], 'piano_upright': ['piano'], 'stove_kitchen': ['stove_wood', 'stove_cook', 'range', 'cookstove'],
    'stove_pot': ['stove_pot.*', 'stove_coal.*', 'stove_heater.*', 'stove_belly.*', 'stove_potbelly', 'potbelly_stove', 'stove_heating'], 'sink_kitchen': ['sink', 'kitchen_sink'],
    'cupboard': ['cabinet_hoosier', 'hoosier.*', 'kitchen_cabinet', 'cabinet.*'], 'bed_double': ['bed_wood', 'bed_iron', 'bed_iron_double', 'bed'], 'bed_single': ['bed_iron_single', 'bed_single_.*', 'bed_iron'],
    'cot': ['bed_cot', 'cot_army', 'camp_cot'], 'bunk_double': ['bunk_bed', 'bunk'], 'radio_cabinet': ['radio_console', 'radio_floor', 'radio.*'],
    'chair_wood': ['chair_(kitchen|ladder|bentwood|painted|cane)', 'chair_kitchen', 'chair_dining', 'chair.*'], 'chair_office': ['chair_swivel'], 'desk_plain': ['desk_sheriff', 'desk', 'desk_office', 'desk_clerk'],
    'desk_front': ['desk_reception.*', 'reception_desk', 'hotel_desk', 'front_desk', 'police_desk'], 'pew': ['church_pew', 'pew_.*'], 'cell_bunk': ['jail_bunk', 'cell_bed'], 'hospital_bed': ['bed_hospital'],
    'theatre_seats': ['theater_seats', 'theatre_seat.*', 'theater_seat.*'], 'lamp_table': ['lamp_table', 'lamp_banker', 'table_lamp', 'lamp_desk'], 'lamp_oil': ['oil_lamp', 'lamp_kerosene'],
    'lamp_oil_hanging': ['lantern_barn', 'lamp_oil', 'oil_lamp', 'lantern'], 'lamp_floor': ['floor_lamp'], 'lamp_bulb_bare': ['lamp_bare', 'bulb_bare', 'lamp_bulb'],
    'lamp_pendant_enamel': ['lamp_pendant', 'lamp_enamel', 'pendant.*'], 'lamp_schoolhouse': ['lamp_ceiling', 'schoolhouse_lamp', 'lamp_globe', 'lamp_pendant.*'],
    'lamp_globe': ['lamp_ceiling', 'globe_lamp', 'lamp_schoolhouse'], 'lamp_chandelier': ['chandelier.*', 'lamp_ceiling'], 'lamp_warehouse': ['lamp_pendant', 'lamp_factory', 'lamp_enamel', 'lamp_pendant.*'],
    'telephone_desk': ['phone_candlestick', 'telephone_candlestick', 'phone_desk', 'telephone'], 'telephone_wall': ['phone_wall', 'telephone_wall.*'], 'boxing_ring': ['ring_boxing'],
    'operating_table': ['table_exam', 'surgery_table'], 'medicine_cabinet': ['cabinet_instruments'], 'printing_press': ['press_printing.*', 'press_printing'],
    'shelf_storage': ['shelf_poor', 'shelf_wood', 'shelf_utility', 'shelf_garage'], 'crate_stack': ['crate_stack.*', 'crate', 'crates_stack', 'crates'], 'workbench': ['bench_work'],
    'tyre_stack': ['tire_stack', 'tires.*', 'tyres.*'], 'fuel_pump_visible': ['fuel_pump.*', 'gas_pump.*', 'pump_visible'], 'laundry_line': ['clothesline.*', 'washing_line'],
    'street_lamp': ['lamp_street.*', 'streetlamp.*', 'lamp_post.*'], 'market_stall': ['stall_market.*', 'stall.*'], 'tent_wall': ['tent_army', 'tent.*'], 'tent_lean': ['lean_to', 'tent.*'], 'water_trough': ['trough.*'],
    'windmill': ['windpump', 'aermotor'], 'oil_derrick': ['derrick.*'], 'guard_tower': ['prison_tower', 'watchtower'], 'grave_marker': ['grave.*', 'tombstone.*', 'headstone.*'],
    'fence_rail': ['fence_split.*', 'fence_farm', 'fence_wood.*', 'fence_board'], 'picket_fence': ['fence_picket.*'], 'iron_fence': ['fence_iron.*'], 'prison_fence': ['fence_barbed.*', 'fence_prison.*'], 'letter_box': ['mailbox.*'],
    'phone_booth': ['telephone_booth.*', 'booth_phone.*', 'booth_telephone.*'], 'news_stand': ['newsstand.*'], 'horse_trough': ['trough.*', 'water_trough', 'feed_trough'],
    'telegraph_pole': ['pole_telegraph.*', 'telephone_pole.*', 'utility_pole.*'], 'hydrant': ['fire_hydrant.*'], 'trash_can': ['ash_can', 'garbage_can', 'bin.*'], 'bench_wood': ['bench', 'bench_.*'],
    'jalopy_camp': ['ford_model_t', 'jalopy.*'], 'car_wreck': ['wreck.*', 'ford_model_t'], 'car_wreck_stack': ['wreck_stack', 'car_wreck', 'ford_model_t'], 'wagon_old': ['horse_wagon', 'wagon.*'],
    'dead_tree': ['tree_dead_oak', 'tree_dead_plains', 'tree_dead.*'], 'biplane': ['biplane.*'], 'headframe': ['mine_headframe', 'headframe.*'], 'radio_mast': ['mast_radio'], 'water_tower_small': ['water_tower.*'],
    'rowboat': ['boat_row', 'boat.*'], 'pirogue': ['boat.*', 'rowboat'], 'notice_board': ['relief_board', 'wanted_board'], 'billboard': ['billboard.*'], 'safe_small': ['safe'],
    'radio_desk': ['radio_transmitter.*', 'transmitter.*', 'radio_equipment'], 'ceiling_fan_lamp': ['ceiling_fan.*', 'fan_ceiling.*', 'lamp_ceiling'], 'coat_stand': ['coat_rack'], 'writing_stand': ['check_desk'],
    'picture_frame': ['picture_(sea|river|plains|cabin|photo_a|photo_b)'], 'calendar_wall': ['paper_calendar'], 'wanted_board': ['paper_wanted'], 'map_wall': ['picture_map'], 'poster': ['paper_poster_.*'],
    'bathtub': ['bath_claw'], 'sink_bath': ['washbasin'], 'washstand': ['washbasin'], 'waiting_bench': ['bench_waiting'], 'bookcase': ['bookcase_law'], 'clutter_papers': ['clutter_desk'],
    'clutter_plates': ['clutter_meal'], 'clutter_bottles': ['good_bottle_(beer|rye|bourbon|gin)'], 'luggage': ['suitcase'], 'dresser': ['dresser_mirror'], 'sewing_table': ['sewing_machine'],
    'rug': ['rug_oriental', 'rug_rag'], 'candy_jars': ['good_jar_candy'], 'jug_row': ['good_jug_moonshine'], 'log_pile': ['log_pile.*'], 'wood_pile': ['log_firewood'], 'hedge': ['hedge_box.*'],
    'tumbleweed': ['tumbleweed_[ab]'],
}
SHAPES = dict(  # what a missing thing is made of, for the fallback box
    glass='glass', default='rawwood', metal='galv')
METAL = re.compile(r'fuel|drum|tank|silo|stove|safe|iron|pump|pipe|car_|crane|lamp|mast|tower|boiler|sink|bath|toilet|furnace|cash|vault|deposit|locker|icebox|washing|derrick|machine|wash|trash')


class Out:
    """Collects pieces of one building."""

    def __init__(self, b, cat):
        self.b, self.cat, self.rows = b, cat, []
        self.rnd = lots_.seeded('pieces', b.id)

    def box(self, mat, x0, y0, z0, x1, y1, z1, c=SOLID, layer='shell', g=None, tint=None, yaw=0.0, pitch=0.0, roll=0.0, about=None, shadow=True):
        """An axis-aligned box, or one turned about its middle."""
        s = (x1 - x0, y1 - y0, z1 - z0)
        if min(s) < 0.002:
            return
        x, y, z = about or ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
        self.rows.append(dict(m='box', mat=mat, x=x, y=y, z=z, yaw=yaw, pitch=pitch, roll=roll, s=s, c=c, layer=layer, g=g, tint=tint, shadow=shadow))

    def kit(self, name, x, y, z, yaw=0.0, s=(1.0, 1.0, 1.0), c=SOLID, layer='shell', g=None, swap=None, tint=None, pitch=0.0, roll=0.0):
        self.rows.append(dict(m='kit:' + name, x=x, y=y, z=z, yaw=yaw, pitch=pitch, roll=roll, s=s, c=c, layer=layer, g=g, swap=swap, tint=tint, shadow=True))


SIDE_YAW = {'f': 0.0, 'r': 90.0, 'b': 180.0, 'l': 270.0}


def along(plan, side, u, out=0.0):
    """Point on the outside face of a side: u along the wall, out metres outside it."""
    hd, hw = plan.d / 2 + out, plan.w / 2 + out
    return {'f': (hd, u), 'b': (-hd, u), 'l': (u, -hw), 'r': (u, hw)}[side]


# family: storey heights of the kit, thickness, fillers needed, prefix
ALL = (4.4, 3.6, 3.0)
FAMILY = dict(brick=dict(h=ALL, t=0.30, fill='brick'), stone=dict(h=ALL, t=0.30, fill='ashlar'), stucco=dict(h=ALL, t=0.30, fill=None), clap=dict(h=(3.6, 3.0), t=0.15, fill=None), barn=dict(h=ALL, t=0.10, fill=None),
              shack=dict(h=ALL, t=0.10, fill=None), corr=dict(h=ALL, t=0.10, fill=None), field=dict(h=ALL, t=0.30, fill=None), sod=dict(h=(3.0,), t=0.5, fill=None))
# Style names of the kit: first for the street front, then for the other sides.
STYLES = dict(brick=(('brick',), ('brickside', 'brick')), stone=(('ashlar',), ('ashlar',)), stucco=(('stucco',),) * 2, clap=(('clap',),) * 2, barn=(('barn',),) * 2, shack=(('shack',),) * 2, corr=(('corr',),) * 2, field=(('field',),) * 2, sod=(('sod',),) * 2)
SUFFIX = dict(brick={4.4: '_g', 3.6: '', 3.0: '_30'}, ashlar={4.4: '_g', 3.6: '', 3.0: '_30'}, stucco={4.4: '_g', 3.6: '', 3.0: '_house'})
CORNERS = dict(stucco='stucco', clap='clap', barn='barn', shack='shack', corr='tin')
FALLBACK = dict(barn='siding', brick='brick_red', stone='stone', stucco='stucco', clap='siding', shack='rawwood', corr='rusttin', field='fieldstone', sod='dirt')


def storeys(wall, h):
    """Kit rows that make up a storey: [(height in the building, height of the piece)]."""
    heights = FAMILY[wall]['h']
    n = 1 if h <= heights[0] * 1.25 else int(math.ceil(h / (heights[0] * 1.12)))
    row = h / n
    native = min(heights, key=lambda q: abs(q - row))
    return [(row, native)] * n


OPENING = dict(w1='w1', w2='w2', w3='w3', w4='w4', bars='w4', church='w2', shop='w3', d1='d1', d2='d2', g1='g1')


def wall_name(o, wall, native, use, half, front, look):
    """The kit piece for one bay. use: None, a window code, 'shop', or a door size."""
    styles = STYLES[wall][0 if front else 1]
    hole = 'half' if half else OPENING.get(use, 'blank')
    variant = look['variant'] if hole == 'w1' else look['pair'] if hole == 'w2' else None
    name = o.cat.wall(styles, hole, native, half, variant, pick=o.rnd.randrange(6) if hole == 'blank' else 0)
    if name is None and hole in ('w2', 'w3') and not half:
        name = o.cat.wall(styles, 'w1', native, half, look['variant'])
    return name


def piece_holes(cat, name, use, scale):
    """Openings of a bay seen from inside: (offset along the wall, width, sill, height), from the sockets of the piece."""
    if use == 'shop':
        return [(0, 2.5, 0.06, 3.3)]
    code = (cat.rows[name].get('hole') if name else None) or OPENING.get(use, use)
    width, height = {'w1': (1.25, 2.0), 'w2': (0.833, 2.0), 'w3': (2.083, 2.0), 'w4': (0.833, 1.6), 'd1': (1.042, 2.2), 'd2': (1.667, 2.6), 'g1': (2.292, 2.4)}.get(code, (0, 0))
    places = cat.sockets(name, 'door' if code[0] in 'dg' else 'win') if name else []
    if places:
        return [(py, width, pz * scale, height * scale) for _, _, py, pz, _ in places]
    return [(a, b, c * scale, d * scale) for a, b, c, d in HOLES[use if use in HOLES else code]]


# Holes for the fallback and for the inside skin: list of (offset along the wall, width, sill, height)
HOLES = dict(w1=[(0, 1.25, 0.8, 2.0)], w2=[(-0.625, 0.833, 0.8, 2.0), (0.625, 0.833, 0.8, 2.0)], w3=[(0, 2.083, 0.8, 2.0)], w4=[(0, 0.833, 0.8, 1.6)], bars=[(0, 0.833, 0.8, 1.6)], church=[(-0.625, 0.833, 0.8, 2.0), (0.625, 0.833, 0.8, 2.0)], shop=[(0, 2.3, 0.55, 2.4)], d1=[(0, 1.042, 0.0, 2.2)], d2=[(0, 1.667, 0.0, 2.6)], g1=[(0, 2.292, 0.0, 2.4)])
DOOR_CODE = dict(front='d1', back='d1', double='d2', garage='g1', barn='g1', dock='g1', steel='d1', inner='d1')


def panels(lo, hi, z0, z1, holes):
    """Rectangles that fill a wall around its holes: [(u0, z0, u1, z1)]."""
    out, u = [], lo
    for h0, h1, s, t in sorted((max(lo, c - w / 2), min(hi, c + w / 2), z, z + h) for c, w, z, h in holes if c + w / 2 > lo and c - w / 2 < hi):
        if h0 > u + 0.001:
            out.append((u, z0, h0, z1))
        if s > z0 + 0.001:
            out.append((h0, z0, h1, min(s, z1)))
        if t < z1 - 0.001:
            out.append((h0, max(t, z0), h1, z1))
        u = max(u, h1)
    if u < hi - 0.001:
        out.append((u, z0, hi, z1))
    return out


FLOORS = dict(rich='oakfloor', plain='oakfloor', poor='rawwood')
FLOOR_OF = dict(banking='marblefloor', public='marblefloor', lobby='hextile', bath='hextile', wc='hextile', kitchen='lino', surgery='hextile', ward='lino', bathhouse='hextile', barber='hextile', garage='concrete', warehouse='concrete', work='concrete', cellar='concrete', tunnel='concrete', vault='concrete', cell='concrete', cellblock='concrete', guard='concrete', stable='dirt', barn='dirt',
                armoury='concrete', store='rawwood', storage='rawwood', still='dirt', hidden='concrete', waiting='hextile', court='oakfloor', teller='marblefloor', press='concrete')
TIN = {'shop', 'cafe', 'bar', 'banking', 'lobby', 'barber', 'pool', 'waiting', 'court', 'auditorium', 'floor', 'casino'}


def finish(b, room):
    """(wall surface, tint, floor, ceiling, wainscot) of a room."""
    wear, wall = b.spec.get('wear', 0.3), b.spec.get('wall', 'brick')
    rnd = lots_.seeded('finish', b.id, room.id)
    quality = 'rich' if b.spec.get('grand') or b.lot.get('district') == 'swiss_avenue' else 'poor' if wear > 0.65 or wall in ('shack', 'corr', 'sod') else 'plain'
    floor = FLOOR_OF.get(room.kind, FLOORS[quality])
    if quality == 'poor' and floor in ('lino', 'hextile') and wall != 'brick':
        floor = 'rawwood'
    if room.kind in ('cellar', 'tunnel', 'vault', 'cell', 'cellblock', 'armoury', 'hidden') or room.level < 0:
        return 'concrete', None, 'concrete' if floor != 'dirt' else floor, 'concrete' if room.kind in ('vault', 'cell') else 'rawwood', False
    if room.kind in ('garage', 'warehouse', 'work', 'press'):
        return ((b.spec.get('brick') or 'brick_red') if wall == 'brick' else 'rawwood'), None, floor, 'rawwood', False
    if room.kind in ('barn', 'stable', 'still') or (wall in ('shack', 'corr') and quality == 'poor'):
        return 'rawwood', None, floor, 'rawwood', False
    paper = room.kind in ('living', 'dining', 'bed', 'lobby') and rnd.random() < 0.6 and quality != 'poor'
    return ('wallpaper' if paper else 'plaster'), rnd.choice(WALLS_IN[quality]), floor, ('tin_ceiling' if room.kind in TIN and quality != 'poor' else 'plaster'), room.kind in ('court', 'banking', 'manager', 'bar', 'library', 'lobby', 'dining', 'guard', 'teller') and quality != 'poor'


def shell(o):
    b, plan, spec, cat = o.b, o.b.plan, o.b.spec, o.cat
    wall = spec.get('wall', 'brick')
    if wall == 'stone' and spec.get('use') == 'safehouse':
        wall = 'field'
    if wall == 'shack' and spec.get('tint') == 'barn_red' or spec.get('use') == 'barn':
        wall = 'barn'
    o.wall = wall
    fam = FAMILY[wall]
    t = fam['t']
    round_ = spec.get('use') in ('theatre', 'courthouse', 'hospital') or o.rnd.random() < 0.08
    look = dict(variant='round' if round_ else o.rnd.choice(['lintel', 'lintel', 'seg', 'seg', 'key', 'jack', 'hood']), pair=o.rnd.choice(['lintel', 'seg']), lights=o.rnd.choice(['11', '11', '21', '22', '66', '31']))
    o.look = look
    swap = {'brick_red': spec['brick']} if wall == 'brick' and spec.get('brick') and spec['brick'] != 'brick_red' else None
    trim = o.rnd.choice(TRIMS)
    tint = {'siding': PAINT.get(spec.get('tint'), 'd9d2bf'), 'trim': trim, 'stucco': PAINT.get(spec.get('tint'), 'dccdaa'), 'door_paint': o.rnd.choice(DOORS), 'metal_trim': trim, 'canvas': o.rnd.choice(AWNINGS)}
    base = spec['brick'] if wall == 'brick' and spec.get('brick') else FALLBACK[wall]
    if spec.get('stone'):
        # Another stone than the limestone of the kit: every piece and box of it in this colour, see coloured().
        tint['stone'] = spec['stone']

    # Foundation: down past any slope or drift; the plinth lifts the floor off the ground.
    deep = 3.4 + max(0.0, b.lot.get('drop', 0.0))
    stone = 'fieldstone' if wall in ('clap', 'shack', 'sod', 'field') else 'concrete'
    hd, hw = plan.d / 2, plan.w / 2
    cellar = plan.floor(-1)
    low = min(-deep, cellar.z - 0.4) if cellar else -deep
    for x0, y0, x1, y1 in ((hd - 0.35, -hw, hd, hw), (-hd, -hw, -hd + 0.35, hw), (-hd + 0.35, -hw, hd - 0.35, -hw + 0.35), (-hd + 0.35, hw - 0.35, hd - 0.35, hw)):
        o.box(stone, x0 - 0.02, y0 - 0.02, low, x1 + 0.02, y1 + 0.02, 0.0)

    doors = []
    for bay in plan.bays:
        floor = plan.floor(bay['level'])
        rows = storeys(wall, floor.h)
        z = floor.z
        yaw = SIDE_YAW[bay['side']]
        width = plan_.STEP if bay['half'] else plan_.BAY
        for i, (h, native) in enumerate(rows):
            use = bay['hole'] if i == 0 else None
            door = bay.get('door') if i == 0 else None
            code = DOOR_CODE.get(door['kind'], 'd1') if door else use
            front = bay['side'] == 'f' or spec.get('grand')
            x, y = along(plan, bay['side'], bay['u'])
            name = None
            front_set = 'shopfront' if native > 4 else 'shop36' if native > 3.3 else None
            if use == 'shop' and front_set:
                name = cat.find('shopfront window', front_set + '_win_' + o.look.setdefault('shop', o.rnd.choice(['wood', 'prism', 'tile'])))
            elif door and front_set and bay['side'] == 'f' and door['kind'] in ('front', 'double') and spec.get('shopfront', True) and spec.get('use') not in ('home', 'house', 'police', 'church', 'safehouse', 'ranch') and any(q['hole'] == 'shop' for q in plan.bays):
                name = cat.find('shopfront door', front_set + ('_entry_pair' if door['kind'] == 'double' else '_entry'))
                door['whole'] = name
            name = name or wall_name(o, wall, native, code if code != 'shop' else 'w3', bay['half'], front, look)
            holes = [] if bay['half'] or not code else piece_holes(cat, name, code, h / native)
            bay['holes'] = holes
            ks = (1.0, 1.0, h / native)
            if door:
                door['at'] = (x, y, z, yaw, name)
            if name:
                o.kit(name, x, y, z, yaw, s=ks, swap=swap, tint=tint)
            else:
                for u0, z0, u1, z1 in panels(-width / 2, width / 2, 0.0, h, holes):
                    a, c = along(plan, bay['side'], bay['u'] + (u0 + u1) / 2, -t / 2)
                    w, d = (t, u1 - u0) if bay['side'] in 'fb' else (u1 - u0, t)
                    o.box(base, a - w / 2, c - d / 2, z + z0, a + w / 2, c + d / 2, z + z1, tint=tint.get(base))
            if use and not door:
                window(o, plan, bay, name, x, y, z, yaw, code, holes, ks, tint, swap)
            if door:
                doors.append((bay, door, name, x, y, z, yaw))
    # Iron columns between the bays of a shopfront.
    shops = sorted((q for q in plan.bays if q['side'] == 'f' and q['level'] == 0 and not q['half']), key=lambda q: q['u'])
    for q, n in zip(shops, shops[1:]):
        if all(v['hole'] == 'shop' or (v.get('door') or {}).get('whole') for v in (q, n)):
            post = 'shopfront_column' if plan.floor(0).h > 4 else 'shop36_column'
            if cat.has(post):
                x, y = along(plan, 'f', (q['u'] + n['u']) / 2)
                o.kit(post, x, y, 0, tint=tint, c=None)
    if fam['fill']:
        fillers(o, plan, spec, wall, fam['fill'], swap)
    elif wall in CORNERS:
        for level in plan.floors:
            if level.level < 0:
                continue
            z = level.z
            for h, native in storeys(wall, level.h):
                stem = CORNERS[wall] + '_corner'
                n = stem + SUFFIX.get(wall, {4.4: '_44', 3.6: '_36', 3.0: ''}).get(native, '')
                n = n if cat.has(n) else None
                for x, y, yaw in ((hd, hw, 0), (hd, -hw, -90), (-hd, -hw, 180), (-hd, hw, 90)):
                    if n:
                        o.kit(n, x, y, z, yaw, s=(1, 1, h / native), tint=tint, c=None)
                    else:
                        o.box('trim' if wall == 'clap' else FALLBACK[wall], x - 0.05, y - 0.05, z, x + 0.05, y + 0.05, z + h, c=None, tint=trim if wall == 'clap' else tint.get(FALLBACK[wall]))
                z += h
    return tint, swap, t, doors


def window(o, plan, bay, name, x, y, z, yaw, code, holes, ks, tint, swap):
    """The sash in its hole, with the glass that can break, a dressing, and a fake room where nobody can go."""
    cat, b = o.cat, o.b
    a = math.radians(yaw)
    shopwindow = code == 'shop' and bool(name)
    if shopwindow and b.enter and bay['level'] == 0 and not any(q.get('window') for q in b.lights):
        # One lamp over the goods. It burns until ten, long after the door is locked: a street of dark shops looks dead.
        b.lights.append(dict(window=True, x=x - math.cos(a) * 0.85, y=y - math.sin(a) * 0.85, z=z + min(2.9, 0.72 * plan.floor(0).h), lm=2200, k=2700, r=7.0, f=0, sw='shop', shift=0.2))
    size = (cat.rows[name].get('hole') if name else None) or OPENING.get(code, code)
    variant = str((cat.rows.get(name) or {}).get('variant') or '')
    if not shopwindow:
        piece = None
        if code == 'church':
            piece = 'win_church_w2' if cat.has('win_church_w2') else None
        elif b.spec.get('use') in ('warehouse', 'mill', 'garage', 'grain', 'mine', 'airfield') and cat.has('factory_' + size):
            piece = 'factory_' + size
        if piece is None:
            arch = '_round' if variant.startswith('round') and size in ('w1', 'w2') else '_seg' if 'seg' in variant and size != 'w3' else ''
            tries = ['win_%s%s' % (size, arch)] if arch else []
            tries += ['win_w3_three'] if size == 'w3' else ['win_%s_%s%s' % (size, o.look['lights'], '_open' if o.look['lights'] == '11' and o.rnd.random() < 0.12 else '')]
            if b.spec.get('wear', 0) > 0.9 and size in ('w1', 'w4') and o.rnd.random() < 0.5:
                tries.insert(0, 'win_%s_broken' % size)
            piece = next((t for t in tries if t in cat.rows), None) or cat.find('window ' + size, 'win_%s_.*' % size)
        places = cat.sockets(name, 'win') if name else []
        spots = [(px, py, pz * ks[2]) for _, px, py, pz, _ in places] or [(-0.105, off, sill) for off, _, sill, _ in holes]
        curtain = o.look.setdefault('curtain', o.rnd.choice(['cbbd9c', 'a98f5f', 'b7b09a', '8a7a5c']))
        style = o.look.setdefault('dress', o.rnd.choice(['shade_half', 'lace', 'drapes', 'cafe', 'venetian', 'shade_low']))
        for px, py, pz in spots:
            wx, wy = x + math.cos(a) * px - math.sin(a) * py, y + math.sin(a) * px + math.cos(a) * py
            wz = z + pz
            if piece:
                o.kit(piece, wx, wy, wz, yaw, s=ks, tint=tint)
                wanted = 'dress_%s_%s' % (size, style if o.rnd.random() < 0.7 else o.rnd.choice(['shade_high', 'shade_half', 'shade_low']))
                if code not in ('church', 'bars') and wanted in cat.rows and o.rnd.random() < 0.8:
                    for _, dx, dy, dz, _ in cat.sockets(piece, 'dress')[:1]:
                        o.kit(wanted, wx + math.cos(a) * dx - math.sin(a) * dy, wy + math.sin(a) * dx + math.cos(a) * dy, wz + dz, yaw, s=ks, tint=dict(tint, curtain=curtain), c=None)
            else:
                hole = min(holes, key=lambda q: abs(q[0] - py)) if holes else (0, 1.0, 0.8, 1.6)
                w, h = hole[1], hole[3]
                for y0, z0, y1, z1 in ((-w / 2, 0, -w / 2 + 0.06, h), (w / 2 - 0.06, 0, w / 2, h), (-w / 2, 0, w / 2, 0.07), (-w / 2, h - 0.06, w / 2, h), (-w / 2, h / 2 - 0.02, w / 2, h / 2 + 0.03)):
                    mx, my = wx - math.sin(a) * (y0 + y1) / 2, wy + math.cos(a) * (y0 + y1) / 2
                    dx, dy = (0.07, y1 - y0) if bay['side'] in 'fb' else (y1 - y0, 0.07)
                    o.box('trim', mx - dx / 2, my - dy / 2, wz + z0, mx + dx / 2, my + dy / 2, wz + z1, c=None, tint=tint['trim'])
                dx, dy = (0.008, w - 0.1) if bay['side'] in 'fb' else (w - 0.1, 0.008)
                o.box('glass', wx - dx / 2, wy - dy / 2, wz + 0.06, wx + dx / 2, wy + dy / 2, wz + h - 0.05, c='BCGlass', g='glass')
            if (b.spec.get('bars') and bay['level'] == 0 or code == 'bars') and size in ('w1', 'w2', 'w4'):
                bars = 'bars_' + size
                if cat.has(bars):
                    o.kit(bars, wx + math.cos(a) * 0.05, wy + math.sin(a) * 0.05, wz, yaw, s=ks)
                else:
                    for i in range(5):
                        off = -0.32 + i * 0.16
                        o.box('iron', wx - math.sin(a) * off + math.cos(a) * 0.05 - 0.01, wy + math.cos(a) * off + math.sin(a) * 0.05 - 0.01, wz, wx - math.sin(a) * off + math.cos(a) * 0.05 + 0.01, wy + math.cos(a) * off + math.sin(a) * 0.05 + 0.01, wz + 1.6)
        if o.wall in ('clap', 'field') and b.spec.get('wear', 0) < 0.6 and size in ('w1', 'w4') and o.look.setdefault('shutters', o.rnd.random() < 0.35) and 'shutters_' + size in cat.rows:
            for px, py, pz in spots:
                o.kit('shutters_' + size, x - math.sin(a) * py, y + math.cos(a) * py, z + pz, yaw, s=ks, tint=tint, c=None)
    room = next((r for r in plan.rooms if r.id == bay['room']), None)
    if room is None or room.kind == 'solid':
        native = storeys(o.wall, plan.floor(bay['level']).h)[0][1]
        stem = {4.4: 'room44_', 3.6: 'room_', 3.0: 'room30_'}[native]
        what = 'store' if code == 'shop' or b.spec.get('use') in ('warehouse',) else 'flat' if b.spec.get('use') in ('home', 'hotel') or bay['level'] > 0 and o.look.setdefault('above', o.rnd.random() < 0.5) else 'office'
        fake = stem + what if cat.has(stem + what) else None
        group = 'lit%d' % o.rnd.randrange(4)
        if fake:
            o.kit(fake, x, y, z, yaw, s=ks, c=None, g=group)
        else:
            # A dark back wall two metres in, and a blind that glows.
            px, py = x - math.cos(a) * 0.34, y - math.sin(a) * 0.34
            dx, dy = (0.01, 2.2) if bay['side'] in 'fb' else (2.2, 0.01)
            o.box('window_lit', px - dx / 2, py - dy / 2, z + 0.7, px + dx / 2, py + dy / 2, z + 2.9 * ks[2], c=None, g=group, shadow=False)
    elif not bay['half'] and b.enter:
        # Stone or board on the inside.
        for off, w, sill, _ in holes:
            if 0.3 < sill:
                mx, my = x - math.cos(a) * (FAMILY[o.wall]['t'] + 0.06) - math.sin(a) * off, y - math.sin(a) * (FAMILY[o.wall]['t'] + 0.06) + math.cos(a) * off
                dx, dy = (0.14, w + 0.16) if bay['side'] in 'fb' else (w + 0.16, 0.14)
                o.box('trim', mx - dx / 2, my - dy / 2, z + sill - 0.03, mx + dx / 2, my + dy / 2, z + sill, c=None, tint=tint['trim'])
    # Boards hang in the map from the start and are hidden until the place is boarded up.
    if b.spec.get('boarded') or b.enter and bay['level'] == 0 and (b.loc or bay['side'] == 'f'):
        for off, w, sill, h in holes:
            boards = 'boards_' + size
            mx, my = x + math.cos(a) * 0.03 - math.sin(a) * off, y + math.sin(a) * 0.03 + math.cos(a) * off
            if size in ('w1', 'w2', 'w4') and cat.has(boards):
                o.kit(boards, mx, my, z + sill, yaw, g='boards')
                continue
            for i in range(3):
                bz = z + max(sill, 0.5) + (h - max(0, 0.5 - sill)) * (0.2 + 0.28 * i)
                dx, dy = (0.025, w + 0.3) if bay['side'] in 'fb' else (w + 0.3, 0.025)
                o.box('rawwood', mx - dx / 2, my - dy / 2, bz - 0.09, mx + dx / 2, my + dy / 2, bz + 0.09, g='boards', roll=(-3, 4, -1)[i] if bay['side'] in 'fb' else 0, pitch=0 if bay['side'] in 'fb' else (3, -4, 1)[i])


def fillers(o, plan, spec, wall, prefix, swap):
    cat = o.cat
    hd, hw = plan.d / 2, plan.w / 2
    sides = {}
    for side, u, half in plan_.bays(plan):
        sides.setdefault(side, []).append((u, plan_.STEP if half else plan_.BAY))
    party = set('lr') - set(o.b.sides)
    for floor in plan.floors:
        if floor.level < 0:
            continue
        z = floor.z
        for h, native in storeys(wall, floor.h):
            g = SUFFIX[prefix][native]
            s = (1, 1, h / native)
            seam = prefix + '_seam' + g if cat.has(prefix + '_seam' + g) else None
            corner = prefix + '_corner' + g if cat.has(prefix + '_corner' + g) else None
            for side, row in sides.items():
                row.sort()
                for (u, w), _ in zip(row, row[1:]):
                    if seam:
                        x, y = along(plan, side, u + w / 2)
                        o.kit(seam, x, y, z, SIDE_YAW[side], s=s, swap=swap, c=None)
            for x, y, yaw in ((hd, hw, 0), (hd, -hw, -90), (-hd, -hw, 180), (-hd, hw, 90)):
                if corner:
                    o.kit(corner, x, y, z, yaw, s=s, swap=swap, c=None)
            z += h
    if wall == 'stone' and spec.get('grand') and not party:
        quoin = cat.find('quoins', 'quoin_g' if plan.floor(0).h > 4 else 'quoin')
        for x, y, yaw in ((hd, hw, 0), (hd, -hw, -90)):
            if quoin:
                o.kit(quoin, x, y, 0, yaw, c=None)


def inside(o, thick):
    """Floors, ceilings, partitions, skins, skirting, stairs. Only for buildings one can enter."""
    b, plan = o.b, o.b.plan
    hd, hw = plan.d / 2, plan.w / 2
    done = set()
    shafts = {}
    for l in plan.links:
        shafts[l['low']] = shafts.get(l['low'], '') + 'up'
        shafts[l['high']] = shafts.get(l['high'], '') + 'down'
    for room in plan.rooms:
        if room.kind == 'solid':
            continue
        wall, tint, floor, ceiling, wainscot = finish(b, room)
        way = shafts.get(room.id, '')
        x0, y0, x1, y1 = room.rect
        z, h = room.z, room.h
        # Floor and ceiling. A shaft has a floor only at its landing when a stair comes up into it.
        if 'down' in way and room.kind == 'stair':
            fx0, fy0, fx1, fy1 = landing(room)
        else:
            fx0, fy0, fx1, fy1 = x0, y0, x1, y1
        if 'down' in way and room.kind == 'ladder':
            cx, cy = room.cx, room.cy
            strips = [(x0, y0, cx - 0.45, y1), (cx + 0.45, y0, x1, y1), (cx - 0.45, y0, cx + 0.45, cy - 0.45), (cx - 0.45, cy + 0.45, cx + 0.45, y1)]
        else:
            strips = [(fx0, fy0, fx1, fy1)]
        for a, c, e, f in strips:
            o.box(floor, a, c, z - 0.04, e, f, z)
            o.box('concrete' if floor in ('concrete', 'marble', 'marblefloor', 'hextile') else 'rawwood', a, c, z - plan_.SLAB + 0.03, e, f, z - 0.04)
        if 'up' not in way:
            o.box(ceiling, x0, y0, z + h, x1, y1, z + h + 0.03, c=None, tint='d8d0ba' if ceiling == 'plaster' else None)
        elif room.kind == 'ladder':
            ladder(o, room, h)
        # Skins and skirting, wall by wall.
        for side in 'fblr':
            axis = 'y' if side in 'fb' else 'x'
            c = {'f': x1, 'b': x0, 'l': y0, 'r': y1}[side]
            lo, hi = (y0, y1) if axis == 'y' else (x0, x1)
            outer_ = abs(abs(c) - (hd if axis == 'y' else hw)) < 0.01
            inset = thick if outer_ else 0.06
            holes = []
            for d in plan.doors:
                if d['level'] == room.level and d['axis'] == axis and abs((d['x'] if axis == 'y' else d['y']) - c) < 0.02 and room.id in (d['a'], d['b']):
                    holes.append((d['y'] if axis == 'y' else d['x'], d['w'] + 0.02, 0.0, d['h'] + 0.02))
            if outer_:
                for bay in plan.bays:
                    if bay['side'] == side and bay['level'] == room.level and bay['hole'] not in (None, 'door') and lo < bay['u'] < hi:
                        # Seen in the piece's own axes the offset runs the other way on the back and the left side.
                        holes += [(bay['u'] + off * (1 if side in 'fl' else -1), w, s, q) for off, w, s, q in bay.get('holes', ())]
            # The cages stand between the public and the tellers: a low panelled wall, open above.
            for q in plan.rooms:
                if q.level == room.level and {q.kind, room.kind} in ({'banking', 'teller'}, {'public', 'teller'}):
                    s_ = plan_shared(room, q)
                    if s_ and s_[0] == axis and abs(s_[1] - c) < 0.01:
                        at = [e for e in holes if e[2] < 0.05 and s_[2] < e[0] < s_[3]]
                        left = s_[2] + 0.06
                        for e in sorted(at) + [None]:
                            right = e[0] - e[1] / 2 - 0.12 if e else s_[3] - 0.06
                            if right - left > 0.2:
                                holes.append(((left + right) / 2, right - left, 1.05, h - 1.4))
                            left = e[0] + e[1] / 2 + 0.12 if e else right
            sign = {'f': -1, 'b': 1, 'l': 1, 'r': -1}[side]
            face = c + sign * inset
            for u0, z0, u1, z1 in panels(lo, hi, 0.0, h, holes):
                n0, n1 = sorted((face, face + sign * 0.02))
                if axis == 'y':
                    o.box(wall, n0, u0, z + z0, n1, u1, z + z1, c=SOLID if outer_ else None, tint=tint)
                else:
                    o.box(wall, u0, n0, z + z0, u1, n1, z + z1, c=SOLID if outer_ else None, tint=tint)
            gaps = [q for q in holes if q[2] < 0.05]
            trim = '4a3524' if wainscot else 'cfc6ae'
            for u0, z0, u1, z1 in panels(lo, hi, 0.0, 0.16, gaps):
                n0, n1 = sorted((face + sign * 0.02, face + sign * 0.038))
                if room.kind not in ('barn', 'stable', 'warehouse', 'tunnel', 'cell'):
                    o.box('trim', *((n0, u0, z + z0, n1, u1, z + z1) if axis == 'y' else (u0, n0, z + z0, u1, n1, z + z1)), c=None, tint=trim)
            if wainscot:
                for u0, z0, u1, z1 in panels(lo, hi, 0.16, 1.05, [q for q in holes if q[2] < 1.05]):
                    n0, n1 = sorted((face + sign * 0.02, face + sign * 0.034))
                    o.box('wainscot', *((n0, u0, z + z0, n1, u1, z + z1) if axis == 'y' else (u0, n0, z + z0, u1, n1, z + z1)), c=None)
                    if z1 > 1.0:
                        # The rail that keeps chairs off the plaster.
                        n0, n1 = sorted((face + sign * 0.02, face + sign * 0.052))
                        o.box('darkwood', *((n0, u0, z + z1 - 0.03, n1, u1, z + z1 + 0.035) if axis == 'y' else (u0, n0, z + z1 - 0.03, u1, n1, z + z1 + 0.035)), c=None)
            # Casing round the inner doors.
            for u, w, _, q in gaps:
                for u0, z0, u1, z1 in ((u - w / 2 - 0.1, 0, u - w / 2, q + 0.1), (u + w / 2, 0, u + w / 2 + 0.1, q + 0.1), (u - w / 2, q, u + w / 2, q + 0.1)):
                    n0, n1 = sorted((face + sign * 0.02, face + sign * 0.045))
                    if u0 > lo and u1 < hi:
                        o.box('trim', *((n0, u0, z + z0, n1, u1, z + z1) if axis == 'y' else (u0, n0, z + z0, u1, n1, z + z1)), c=None, tint=trim)
            # The partition itself, once for both rooms.
            if not outer_:
                key = (room.level, axis, round(c, 2), round(lo, 2), round(hi, 2))
                mine = [q for q in plan.rooms if q.level == room.level and q is not room]
                spans = []
                for q in mine:
                    s = plan_shared(room, q)
                    if s and s[0] == axis and abs(s[1] - c) < 0.01:
                        spans.append((s[2], s[3], q))
                for s0, s1, q in spans:
                    pair = (room.level, axis, round(c, 2), round(s0, 2), round(s1, 2))
                    if pair in done:
                        continue
                    done.add(pair)
                    core = 'concrete' if room.level < 0 or 'vault' in (room.kind, q.kind) or 'cell' in (room.kind, q.kind) else 'rawwood'
                    if 'cell' in (room.kind, q.kind) and {'hall', 'cellblock', 'guard'} & {room.kind, q.kind}:
                        cell_front(o, axis, c, s0, s1, z, h, holes)
                        continue
                    for u0, z0, u1, z1 in panels(s0, s1, 0.0, h, holes):
                        o.box(core, *((c - 0.06, u0, z + z0, c + 0.06, u1, z + z1) if axis == 'y' else (u0, c - 0.06, z + z0, u1, c + 0.06, z + z1)))
    for l in plan.links:
        if l['kind'] == 'stair':
            stair(o, plan, l, thick)


def plan_shared(a, b):
    """Like plan.shared, but also for walls too short for a door."""
    for axis, c, lo, hi in (('y', a.x1 if abs(a.x1 - b.x0) < 0.01 else a.x0 if abs(a.x0 - b.x1) < 0.01 else None, max(a.y0, b.y0), min(a.y1, b.y1)),
                            ('x', a.y1 if abs(a.y1 - b.y0) < 0.01 else a.y0 if abs(a.y0 - b.y1) < 0.01 else None, max(a.x0, b.x0), min(a.x1, b.x1))):
        if c is not None and hi - lo > 0.05:
            return axis, c, lo, hi
    return None


def cell_front(o, axis, c, lo, hi, z, h, holes):
    """Bars instead of a wall."""
    piece = o.cat.find('cell bars', 'cell_front.*', 'jail_bars.*', 'cell_bars.*', area=None)
    for u0, z0, u1, z1 in panels(lo, hi, 0.0, h, holes):
        n = max(1, int((u1 - u0) / 0.13))
        for i in range(n):
            u = u0 + (i + 0.5) * (u1 - u0) / n
            o.box('iron', *((c - 0.012, u - 0.012, z + z0, c + 0.012, u + 0.012, z + z1) if axis == 'y' else (u - 0.012, c - 0.012, z + z0, u + 0.012, c + 0.012, z + z1)), c=None)
        # One solid, unseen for the eye but not for people: the rails carry the collision.
        for q in (0.05, 1.1, h - 0.1):
            if z0 < q < z1:
                o.box('iron', *((c - 0.02, u0, z + q - 0.03, c + 0.02, u1, z + q + 0.03) if axis == 'y' else (u0, c - 0.02, z + q - 0.03, u1, c + 0.02, z + q + 0.03)))
    del piece


LAND = 1.0


def landing(room):
    x0, y0, x1, y1 = room.rect
    e = room.entry
    return {'f': (x1 - LAND - 0.1, y0, x1, y1), 'b': (x0, y0, x0 + LAND + 0.1, y1), 'l': (x0, y0, x1, y0 + LAND + 0.1), 'r': (x0, y1 - LAND - 0.1, x1, y1)}[e]


def stair(o, plan, l, thick):
    """A dog-leg stair: up along one side, a half landing at the far end, back along the other side. Starts and ends at the entry end."""
    x0, y0, x1, y1 = l['rect']
    e, z, rise = l['entry'], l['z'], l['rise']
    hd, hw = plan.d / 2, plan.w / 2
    x0, x1 = x0 + (thick + 0.02 if abs(x0 + hd) < 0.01 else 0.08), x1 - (thick + 0.02 if abs(x1 - hd) < 0.01 else 0.08)
    y0, y1 = y0 + (thick + 0.02 if abs(y0 + hw) < 0.01 else 0.08), y1 - (thick + 0.02 if abs(y1 - hw) < 0.01 else 0.08)
    # Work in a frame where v runs from the entry end into the shaft and w across it.
    length, width = (x1 - x0, y1 - y0) if e in 'fb' else (y1 - y0, x1 - x0)

    def put(mat, v0, w0, a, v1, w1, b_, **k):
        if e == 'f':
            o.box(mat, x1 - v1, y0 + w0, a, x1 - v0, y0 + w1, b_, **k)
        elif e == 'b':
            o.box(mat, x0 + v0, y0 + w0, a, x0 + v1, y0 + w1, b_, **k)
        elif e == 'l':
            o.box(mat, x0 + w0, y0 + v0, a, x0 + w1, y0 + v1, b_, **k)
        else:
            o.box(mat, x0 + w0, y1 - v1, a, x0 + w1, y1 - v0, b_, **k)
    steps = 2 * int(math.ceil(rise / 0.19 / 2))
    each = steps // 2
    up = rise / steps
    run = (length - 2 * LAND) / (each - 1) if each > 1 else length - 2 * LAND
    lane = width / 2 - 0.05
    for flight in range(2):
        for i in range(each - 1):
            zt = z + up * (i + 1 + flight * each)
            v = LAND + run * i if flight == 0 else length - LAND - run * i
            v0, v1 = (v, v + run) if flight == 0 else (v - run, v)
            w0, w1 = (0, lane) if flight == 0 else (width - lane, width)
            put('oakfloor', v0 - (0.03 if flight == 0 else 0), w0, zt - 0.035, v1 + (0.03 if flight else 0), w1, zt)
            put('trim', v0 if flight == 0 else v1 - 0.02, w0, zt - up, v0 + 0.02 if flight == 0 else v1, w1, zt - 0.035, c=None, tint='cfc6ae')
        # Handrail posts and the rail in short straight pieces.
        for i in range(0, each - 1, 2):
            zt = z + up * (i + 1 + flight * each)
            v = LAND + run * (i + 0.5) if flight == 0 else length - LAND - run * (i + 0.5)
            w = lane if flight == 0 else width - lane
            put('darkwood', v - 0.018, w - 0.018, zt, v + 0.018, w + 0.018, zt + 0.86, c=None)
            put('darkwood', v - run, w - 0.03, zt + 0.86, v + run, w + 0.03, zt + 0.92, c=None)
    middle = z + up * each
    put('oakfloor', length - LAND, 0, middle - 0.05, length, width, middle)
    put('rawwood', length - LAND, 0, middle - 0.2, length, width, middle - 0.05)
    # Closed underside, so nobody looks through the treads from the room below.
    if plan.floor(-1) is None or z >= 0:
        put('trim', LAND + run, lane - 0.02, z, length - LAND, lane, z + up * 2, c=None, tint='cfc6ae')


def ladder(o, room, h):
    cx, cy, z = room.cx, room.cy, room.z
    for s in (-0.2, 0.2):
        o.box('rawwood', cx - 0.03, cy + s - 0.03, z, cx + 0.03, cy + s + 0.03, z + h + 1.1)
    for i in range(int((h + 0.9) / 0.3)):
        o.box('rawwood', cx - 0.02, cy - 0.2, z + 0.28 + i * 0.3, cx + 0.02, cy + 0.2, z + 0.32 + i * 0.3, c=None)


class Turned:
    """The footprint seen from its side, for roofs whose ridge runs along the street."""

    def __init__(self, plan):
        self.d, self.w, self.top, self.floors = plan.w, plan.d, plan.top, plan.floors


def roof(o, tint, swap, thick):
    spec, plan = o.b.spec, o.b.plan
    if spec.get('roof') in ('hip', 'gable') and not spec.get('steeple') and not spec.get('cross') and plan.w > plan.d * (1.0 if spec['roof'] == 'hip' else 1.3) + 0.1:
        start = len(o.rows)
        pitched_roof(o, tint, swap, thick, Turned(plan))
        for r in o.rows[start:]:
            r['x'], r['y'], r['yaw'] = -r['y'], r['x'], r.get('yaw', 0.0) + 90.0
    else:
        pitched_roof(o, tint, swap, thick, plan)


def pitched_roof(o, tint, swap, thick, plan):
    """Any roof, flat ones too. `plan` may be the turned footprint."""
    b, spec, cat = o.b, o.b.spec, o.cat
    hd, hw, top = plan.d / 2, plan.w / 2, plan.top
    kind = spec.get('roof', 'flat')
    wall = spec.get('wall', 'brick')
    wear = spec.get('wear', 0.3)
    rnd = o.rnd
    if spec.get('broken_roof'):
        for i in range(7):
            x = -hd + plan.d * (i + 0.5) / 7
            o.box('rawwood', x - 0.05, -hw, top, x + 0.05, hw, top + 0.18)
        return
    if kind == 'flat':
        if cat.has('roof_flat_a') and cat.has('roof_flat_h') and cat.has('roof_flat_q'):
            nx, ny = int(plan.d / 2.5 + 0.01), int(plan.w / 2.5 + 0.01)
            hx, hy = plan.d - nx * 2.5 > 0.6, plan.w - ny * 2.5 > 0.6
            for i in range(nx + hx):
                for j in range(ny + hy):
                    x = -hd + (i * 2.5 + 1.25 if i < nx else plan.d - 0.625)
                    y = -hw + (j * 2.5 + 1.25 if j < ny else plan.w - 0.625)
                    if i < nx and j < ny:
                        o.kit('roof_flat_b' if rnd.random() < 0.15 and 'roof_flat_b' in cat.rows else 'roof_flat_a', x, y, top + 0.06, rnd.choice([0, 180]))
                    elif i < nx:
                        o.kit('roof_flat_h', x, y, top + 0.06, 0)
                    elif j < ny:
                        o.kit('roof_flat_h', x, y, top + 0.06, 90)
                    else:
                        o.kit('roof_flat_q', x, y, top + 0.06, 0)
        else:
            o.box('tar', -hd + 0.05, -hw + 0.05, top - 0.02, hd - 0.05, hw - 0.05, top + 0.06)
        style = {'cornice': 'corbel', 'cornice_grand': 'dentil', 'plain': 'plain', 'corbel': 'corbel', 'pediment': 'panel', 'crenel': 'panel'}.get(spec.get('parapet', 'plain'), 'plain')
        family = 'brick' if wall in ('brick', 'stone') else 'stucco' if wall == 'stucco' else None
        pswap = {'brick_red': 'stone'} if wall == 'stone' else swap
        front_h = 1.2
        for side, u, half in plan_.bays(plan):
            x, y = along(plan, side, u)
            yaw = SIDE_YAW[side]
            name = None
            if wall == 'stone' and not half and 'ashlar_parapet' in cat.rows:
                name = cat.find('ashlar parapet', 'ashlar_parapet')
            elif family == 'brick':
                name = cat.find('brick parapet half', 'brick_parapet_plain_h') if half else cat.find('brick parapet ' + style, 'brick_parapet_%s' % (style if side == 'f' else 'plain'), 'brick_parapet_plain')
            elif family == 'stucco' and not half:
                name = cat.find('stucco parapet', 'stucco_parapet')
            w = plan_.STEP if half else plan_.BAY
            if family:
                if name:
                    o.kit(name, x, y, top, yaw, swap=pswap, tint=tint)
                else:
                    a, c = along(plan, side, u, -0.15)
                    dx, dy = (0.3, w) if side in 'fb' else (w, 0.3)
                    o.box((spec.get('brick') or 'brick_red') if wall == 'brick' else FALLBACK.get(wall, 'stone'), a - dx / 2, c - dy / 2, top, a + dx / 2, c + dy / 2, top + 1.2, tint=tint.get('stucco') if family == 'stucco' else None)
                cope = cat.find('coping', 'coping_%s%s' % ('stone' if wall == 'stone' or spec.get('grand') else 'clay', '_h' if half else ''))
                if cope:
                    o.kit(cope, x, y, top + 1.2, yaw, c=None)
                else:
                    a, c = along(plan, side, u, -0.15)
                    dx, dy = (0.38, w) if side in 'fb' else (w, 0.38)
                    o.box('stone' if wall == 'stone' else 'terracotta', a - dx / 2, c - dy / 2, top + 1.2, a + dx / 2, c + dy / 2, top + 1.29, c=None)
                crown = {'cornice_grand': 'cornice_grand', 'cornice': 'cornice_bracket', 'pediment': 'cornice_grand'}.get(spec.get('parapet'))
                if side == 'f' and crown and wall != 'stucco' and cat.has(crown):
                    # Hangs on the face of the parapet, its top level with the coping. A half bay is the same piece squeezed.
                    tall = cat.rows[crown].get('height') or cat.rows[crown]['size'][2]
                    o.kit(crown, x, y, top + 1.2 - tall, yaw, s=(1, w / plan_.BAY, 1), c=None, tint=tint)
            elif side == 'f' and spec.get('false_front'):
                front_h = 2.2
            else:
                a, c = along(plan, side, u, -thick / 2)
                dx, dy = (thick, w) if side in 'fb' else (w, thick)
                o.box(FALLBACK[wall], a - dx / 2, c - dy / 2, top, a + dx / 2, c + dy / 2, top + 0.45, tint=tint.get('siding'))
        if spec.get('false_front'):
            o.box(FALLBACK[o.wall], hd - 0.16, -hw, top, hd, hw, top + front_h, tint=tint.get('siding'))
            o.box('trim', hd - 0.2, -hw - 0.08, top + front_h, hd + 0.22, hw + 0.08, top + front_h + 0.12, c=None, tint=tint['trim'])
        roof_clutter(o, top + 0.06)
    elif kind == 'shed':
        rise = min(1.4, plan.d * 0.16)
        kit_rise = low_roof(o, spec, 'b', -hw - 0.25, hw + 0.25, 0.35, plan.d + 0.7, top - 0.04)
        if kit_rise:
            rise = kit_rise
        else:
            slope(o, spec, -hd - 0.35, hd + 0.35, -hw - 0.3, hw + 0.3, top + 0.02, top + rise, axis='x')
        for y in (-hw, hw - thick):
            wedge(o, FALLBACK[wall], tint, y, y + thick, -hd, hd, top, 0.0, rise - 0.08, axis='x')
        o.box(FALLBACK[wall], hd - thick, -hw, top, hd, hw, top + rise - 0.12, tint=tint.get('siding'))
        if spec.get('false_front'):
            o.box(FALLBACK[wall], hd - 0.1, -hw, top, hd + 0.04, hw, top + rise + 1.3, tint=tint.get('siding'))
    else:
        # The ridge runs from the street to the back; the gable looks at the street.
        half = hw
        rise = half * 2 / 3
        over = 0.4
        made = panel_roof(o, spec, plan, top, kind == 'hip')
        for s in () if made else (-1, 1):
            tiles(o, spec, s, hd + over, half + over, top - over * 2 / 3, rise + over * 2 / 3, hip=kind == 'hip')
        if not made:
            o.box('galv' if wall in ('corr', 'shack') else 'trim', -hd - over if kind != 'hip' else -hd + min(half, hd - 0.4), -0.09, top + rise + 0.05, hd + over if kind != 'hip' else hd - min(half, hd - 0.4), 0.09, top + rise + 0.13, c=None, tint=tint['trim'])
        if kind != 'hip':
            for x, yaw in ((hd, 0), (-hd, 180)):
                gable = None
                if wall == 'clap':
                    sizes = sorted((abs(float(n[-3:]) / 10 - plan.w), n) for n in cat.rows if re.fullmatch(r'clap_gable_\d{3}', n))
                    gable = sizes[0][1] if sizes and sizes[0][0] < plan.w * 0.35 else None
                if gable:
                    native = int(gable.rsplit('_', 1)[1]) / 10.0
                    q = plan.w / native
                    o.kit(gable, x, 0, top, yaw, s=(1, q, q), tint=tint)
                else:
                    n = int(rise / 0.2)
                    for i in range(n):
                        z0, z1 = rise * i / n, rise * (i + 1) / n
                        w = half * (1 - (i + 0.5) / n)
                        xx = (x - thick, x) if yaw == 0 else (x, x + thick)
                        o.box(FALLBACK[o.wall] if wall != 'brick' else spec.get('brick', 'brick_red'), xx[0], -w, top + z0, xx[1], w, top + z1, tint=tint.get('siding') if o.wall in ('clap', 'barn') else None)
        o.box('plaster' if wear < 0.7 else 'rawwood', -hd + thick, -hw + thick, top - 0.05, hd - thick, hw - thick, top, c=None)
    if spec.get('chimney') or (spec.get('use') in ('home', 'safehouse', 'house') and kind != 'flat' and wear < 0.95):
        pot = 'chimney_pipe' if wall in ('shack', 'corr') and not spec.get('chimney') else rnd.choice(['chimney_brick', 'chimney_brick', 'chimney_brick_wide'])
        pot = pot if cat.has(pot) else None
        x, y = -hd * 0.35, (hw * 0.45) * rnd.choice([-1, 1])
        z = top + (hw * 2 / 3 * (1 - abs(y) / hw) if kind != 'flat' else 0) - 0.4
        if pot:
            o.kit(pot, x, y, z, rnd.choice([0, 90]), c=SOLID)
        else:
            o.box('brick_red', x - 0.3, y - 0.3, z, x + 0.3, y + 0.3, z + 2.3)
            o.box('brick_red', x - 0.36, y - 0.36, z + 2.1, x + 0.36, y + 0.36, z + 2.25, c=None)


ROOF_KIND = dict(rusttin='rust', galv='tin', claytile='clay', cedar='cedar', asphalt='comp', tar='roll')


def panel_roof(o, spec, plan, top, hip):
    """Pitched roof from kit panels: rows of 2.5 and 1.25 m run, with eaves, verges, hips and a ridge. False when the kit lacks them."""
    cat = o.cat
    k = o.look.setdefault('roofing', o.rnd.choice(['comp', 'green']) if cover_of(spec) == 'asphalt' else ROOF_KIND.get(cover_of(spec)))
    if not k:
        # Sod houses: earth on boards, which slope() makes. There is no panel for it and none is missing.
        return False
    stem = 'roof_%s' % k
    if stem not in cat.rows or stem + '_run125' not in cat.rows:
        cat.has(stem)
        return False
    hd, hw = plan.d / 2, plan.w / 2
    tint = {'metal_trim': '6f7a68'} if k == 'seam' else None

    def lay(name, side, u, back, z, half=False, **more):
        """A piece whose origin lies on the eave line of a side, `back` metres inside it."""
        if cat.has(name):
            x, y = along(plan, side, u, -back)
            o.kit(name, x, y, z, SIDE_YAW[side], tint=tint, **more)

    def row(name, side, lo, hi, back, z, **more):
        """Fills lo..hi with 2.5 m pieces and one half piece."""
        n = int((hi - lo) / 2.5 + 0.01)
        for i in range(n):
            lay(name, side, lo + 1.25 + i * 2.5, back, z, **more)
        if hi - lo - n * 2.5 > 0.6:
            # half pieces: roof_x -> roof_x_h, roof_x_run125 -> roof_x_h_run125
            base, _, tail = name.partition('_run125')
            half = base + '_h' + ('_run125' if name.endswith('_run125') else '')
            lay(half, side, hi - 0.625, back, z, **more)
    runs = []
    rest = hw
    while rest > 0.6:
        runs.append(2.5 if rest > 2.4 else 1.25)
        rest -= runs[-1]
    sides = [('l', hd), ('r', hd)] + ([('f', hw), ('b', hw)] if hip else [])
    if hip and hd <= hw + 0.1:
        return False
    for side, long_ in sides:
        back, z = 0.0, top
        short = side in 'fb'
        if cat.has('eave_box' if hip else 'eave_open'):
            row('eave_box' if hip else 'eave_open', side, -long_, long_, 0, top, c=None)
        row(stem + '_eave', side, -long_, long_, 0, top, c=None)
        for run in runs:
            name = stem if run > 2 else stem + '_run125'
            lo, hi = -long_ + (back if hip else 0), long_ - (back if hip else 0)
            if hip:
                tail = '' if run > 2 else '_125'
                # l climbs from the piece's lower left corner: Blender's -x, which is the piece's +y here.
                high = 1 if side in 'fl' else -1
                for c, end in (('l', high), ('r', -high)):
                    lay('%s_hip_%s%s' % (stem, c, tail), side, (hi - run / 2) if end > 0 else (lo + run / 2), back, z)
                    if c == 'l' and run > 2:
                        lay('hipcap_' + k, side, (hi - run / 2) if end > 0 else (lo + run / 2), back, z, c=None)
                lo, hi = lo + run, hi - run
            if hi - lo > 0.6:
                row(name, side, lo, hi, back, z)
            back += run
            z += run * 2 / 3
        if not hip and not short:
            back, z = 0.0, top
            for run in runs:
                tail = '' if run > 2 else '_run125'
                for end in (-1, 1):
                    lay(stem + '_verge' + tail, side, end * (long_ + 0.15), back, z, c=None)
                back += run
                z += run * 2 / 3
    ridge_z = top + hw * 2 / 3
    length = 2 * (hd - hw) if hip else 2 * hd + 0.6
    n = max(1, int(length / 2.5 + 0.99))
    if cat.has('ridge_' + k) and length > 0.3:
        for i in range(n):
            o.kit('ridge_' + k, -length / 2 + length * (i + 0.5) / n, 0, ridge_z, 90, s=(1, length / n / 2.5, 1), c=None, tint=tint)
    return True


def low_roof(o, spec, side, lo, hi, out, depth, z, c=SOLID):
    """Shed and porch roof, 2 in 12: rises from `out` metres outside a wall line back over `depth`. Returns its rise, or None."""
    cat = o.cat
    k = {'rusttin': 'rust', 'galv': 'tin'}.get(cover_of(spec), 'roll')
    name = 'roof_%s_low' % k
    if not cat.has(name):
        return None
    n = max(1, int(depth / 2.5 + 0.99))
    q = depth / n / 2.5
    m = max(1, int((hi - lo) / 2.5 + 0.99))
    w = (hi - lo) / m
    for i in range(n):
        for j in range(m):
            x, y = along(o.b.plan, side, lo + w * (j + 0.5), out - i * depth / n)
            o.kit(name, x, y, z + i * 0.4167 * q, SIDE_YAW[side], s=(q, w / 2.5, q), c=c)
    return 0.4167 * q * n


def cover_of(spec):
    wall, wear = spec.get('wall', 'brick'), spec.get('wear', 0.3)
    return 'rusttin' if wall in ('corr', 'shack') and wear > 0.5 else 'galv' if wall in ('corr', 'shack') else 'dirt' if wall == 'sod' else 'claytile' if wall == 'stucco' else 'cedar' if wear > 0.45 else 'asphalt'


def slope(o, spec, x0, x1, y0, y1, z0, z1, axis):
    """One sloping sheet, rising from x0 to x1."""
    length = math.hypot(x1 - x0, z1 - z0)
    pitch = math.degrees(math.atan2(z1 - z0, x1 - x0))
    o.box(cover_of(spec), 0, 0, 0, length, y1 - y0, 0.06, about=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2 + 0.05), pitch=pitch)
    o.box('rawwood', 0, 0, 0, length - 0.1, y1 - y0 - 0.1, 0.06, about=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2 - 0.01), pitch=pitch, c=None)


def wedge(o, mat, tint, y0, y1, x0, x1, top, h0, h1, axis):
    n = max(3, int((x1 - x0) / 0.6))
    for i in range(n):
        a, b = x0 + (x1 - x0) * i / n, x0 + (x1 - x0) * (i + 1) / n
        o.box(mat, a, y0, top, b, y1, top + h0 + (h1 - h0) * (i + 0.5) / n, tint=tint.get('siding'))


def tiles(o, spec, s, hd, half, z0, rise, hip):
    """One side of a pitched roof: kit panels if there are any, else courses of the roofing surface, thick enough to cast an edge."""
    pitch = math.degrees(math.atan2(rise, half))
    length = math.hypot(rise, half)
    mat = cover_of(spec)
    rows = 18 if hip else 1
    for i in range(rows):
        t0, t1 = i / rows, (i + 1) / rows
        y = s * half * (1 - (t0 + t1) / 2)
        z = z0 + rise * (t0 + t1) / 2
        cut = min(half, hd - 0.4) * (t0 + t1) / 2 if hip else 0.0
        o.box(mat, 0, 0, 0, 2 * (hd - cut), length / rows + 0.02, 0.05, about=(0, y, z + 0.05), roll=pitch * s)
        o.box('rawwood', 0, 0, 0, 2 * (hd - cut) - 0.1, length / rows, 0.05, about=(0, y, z), roll=pitch * s, c=None)
    if hip:
        # The two ends, as courses that get shorter towards the ridge.
        reach = min(half, hd - 0.4)
        p2 = math.degrees(math.atan2(rise, reach))
        l2 = math.hypot(rise, reach)
        for i in range(rows):
            t0, t1 = i / rows, (i + 1) / rows
            x = s * (hd - reach * (t0 + t1) / 2)
            o.box(mat, 0, 0, 0, l2 / rows + 0.02, 2 * half * (1 - (t0 + t1) / 2), 0.05, about=(x, 0, z0 + rise * (t0 + t1) / 2 + 0.05), pitch=-p2 * s)


def roof_clutter(o, z):
    plan, spec, cat, rnd = o.b.plan, o.b.spec, o.cat, o.rnd
    hd, hw = plan.d / 2 - 1.2, plan.w / 2 - 1.2
    if hd < 2 or hw < 1.5:
        return
    items = [('rooftop vent', ['roof_vents', 'vent_.*', 'rooftop_vent.*'], (0.5, 0.5, 0.9), 'galv'), ('rooftop hatch', ['roof_stairhead'], (2.4, 1.6, 2.3), 'galv'), ('skylight', ['roof_skylight'], (2.0, 1.4, 0.5), 'glass'), ('chimney', ['chimney_brick', 'chimney_brick_short'], (0.6, 0.6, 1.8), 'brick_red'), ('rooftop vent', ['roof_vents'], (0.4, 0.4, 0.7), 'galv')]
    placed = []
    for role, patterns, size, mat in items[:2 + int(plan.w * plan.d / 90)]:
        for _ in range(6):
            x, y = rnd.uniform(-hd, hd), rnd.uniform(-hw, hw)
            if all(math.hypot(x - a, y - c) > 2.2 for a, c in placed):
                placed.append((x, y))
                n = cat.find(role, *patterns, pick=rnd.randrange(3))
                if n:
                    o.kit(n, x, y, z, rnd.choice([0, 90, 180, 270]))
                else:
                    o.box(mat, x - size[0] / 2, y - size[1] / 2, z, x + size[0] / 2, y + size[1] / 2, z + size[2])
                break
    if spec.get('water_tank'):
        n = 'water_tank' if cat.has('water_tank') else None
        x, y = -hd * 0.4, hw * 0.35
        if n:
            o.kit(n, x, y, z)
        else:
            for a in (-1, 1):
                for c in (-1, 1):
                    o.box('rawwood', x + a - 0.1, y + c - 0.1, z, x + a + 0.1, y + c + 0.1, z + 2.6)
            o.box('cedar', x - 1.3, y - 1.3, z + 2.6, x + 1.3, y + 1.3, z + 5.2)
            o.box('cedar', x - 1.3, y - 1.3, z + 2.6, x + 1.3, y + 1.3, z + 5.2, yaw=45)
    if spec.get('flag') and not spec.get('clock_tower'):
        n = 'flag_pole_roof' if cat.has('flag_pole_roof') else None
        if n:
            back = 3.6 if spec.get('gable') else 0.4
            o.kit(n, hd - back, 0, z)
            if cat.has('flag_48'):
                o.rows.append(dict(m='art:flag_48', x=hd - back, y=0, z=z, yaw=90 if o.b.yaw % 180 < 45 or o.b.yaw % 180 > 135 else 0, pitch=0.0, roll=0.0, s=(1, 1, 1), c=None, layer='shell', g=None, shadow=True))
        else:
            o.box('metal_trim', hd + 0.56, -0.04, z, hd + 0.64, 0.04, z + 6.5, c=None)


def wooden_steps(o, plan, side, u, out, ph, n):
    """Closed steps of boards, nailed to the porch: a tread and a riser for each, and the sides boarded up. The treads of the kit's flight stuck out through its sides, and it stood there like a loose ladder."""
    tall, run, half = ph / n, 0.28, 0.80

    def board(x0, y0, z0, x1, y1, z1, c=None):
        # x away from the wall, y along it.
        x, y = along(plan, side, u, out + (x0 + x1) / 2)
        a = math.radians(SIDE_YAW[side])
        v = (y0 + y1) / 2
        o.box('rawwood', x0, y0, z0, x1, y1, z1, about=(x - math.sin(a) * v, y + math.cos(a) * v, (z0 + z1) / 2), yaw=SIDE_YAW[side], c=c)
    for k in range(1, n + 1):
        top, back, front_ = -tall * k, run * (k - 1), run * k
        board(back - 0.01, -half, top - 0.035, front_ + 0.025, half, top, SOLID)
        board(front_ - 0.022, -half + 0.03, -ph - 0.25 if k == n else top - tall, front_, half - 0.03, top - 0.035)
        for s in (-1, 1):
            board(back, s * (half - 0.015) - 0.012, -ph - 0.25, front_ - 0.022, s * (half - 0.015) + 0.012, top - 0.035)


def front(o, tint, swap):
    """Porch, steps, awnings, signs, canopy, columns, fire escape, lamps at the door."""
    b, plan, spec, cat, rnd = o.b, o.b.plan, o.b.spec, o.cat, o.rnd
    hd, hw = plan.d / 2, plan.w / 2
    p = spec.get('porch') or 0
    ph = b.plinth
    first = plan.floor(0).h
    main = next((d for d in plan.doors if d.get('main')), None)
    if p:
        x1 = hd + p
        deck = p >= 2.4 and cat.has('porch_deck')
        for y, half in [(u, h) for s_, u, h in plan_.bays(plan) if s_ == 'f'] if deck else ():
            if half and not cat.has('porch_deck_h'):
                deck = False
                break
            o.kit('porch_deck_h' if half else 'porch_deck', hd, y, -0.01, s=(p / 2.5, 1, 1), tint=tint)
        if not deck:
            o.box('rawwood', hd, -hw, -0.12, x1, hw, -0.02)
        for i in range(int(plan.w / 2.5) + 1):
            y = -hw + 0.12 + (plan.w - 0.24) * i / max(1, int(plan.w / 2.5))
            o.box('fieldstone', x1 - 0.4, y - 0.18, -ph - 1.2, x1 - 0.05, y + 0.18, -0.12)
            if main and abs(y - main['y']) < 0.95 or spec.get('columns'):
                continue
            post = 'porch_post_' + ('rough' if spec.get('wear', 0) > 0.7 else o.look.setdefault('post', rnd.choice(['turned', 'square', 'pier', 'square'])) if not spec.get('columns') else 'column')
            if cat.has(post):
                o.kit(post, x1 - 0.15, y, -0.01, s=(1, 1, (first - 0.54) / 2.6), tint=tint)
            else:
                o.box('trim', x1 - 0.21, y - 0.06, -0.02, x1 - 0.09, y + 0.06, first - 0.55, tint=tint['trim'])
        if not spec.get('columns'):
            o.box('trim', x1 - 0.24, -hw, first - 0.55, x1 - 0.06, hw, first - 0.35, c=None, tint=tint['trim'])
        rise = 0.45
        length = math.hypot(p + 0.35, rise)
        if spec.get('columns'):
            pass
        elif low_roof(o, spec, 'f', -hw - 0.2, hw + 0.2, p + 0.3, p + 0.3, first - 0.36) is None:
            o.box(cover_of(spec), 0, 0, 0, length, plan.w + 0.5, 0.06, about=(hd + (p + 0.35) / 2, 0, first - 0.3 + rise / 2 + 0.05), pitch=-math.degrees(math.atan2(rise, p + 0.35)))
        if ph >= 0.4 and main:
            for y0, y1 in ((-hw + 0.15, main['y'] - 0.8), (main['y'] + 0.8, hw - 0.15)):
                rail = 'porch_rail_square' if o.look.get('post') in ('square', 'pier') else 'porch_rail'
                if y1 - y0 > 0.6 and cat.has(rail):
                    m = max(1, int((y1 - y0) / 2.5 + 0.7))
                    for i in range(m):
                        o.kit(rail, x1 - 0.15, y0 + (y1 - y0) * (i + 0.5) / m, 0, s=(1, (y1 - y0) / m / 2.5, 1), tint=tint)
                elif y1 - y0 > 0.6:
                    o.box('trim', x1 - 0.18, y0, 0.78, x1 - 0.12, y1, 0.86, tint=tint['trim'])
                    for i in range(int((y1 - y0) / 0.16)):
                        o.box('trim', x1 - 0.165, y0 + 0.08 + i * 0.16, 0.02, x1 - 0.135, y0 + 0.11 + i * 0.16, 0.78, c=None, tint=tint['trim'])
    # Steps at every outside door.
    for d in plan.doors:
        if 'out' not in (d['a'], d['b']):
            continue
        side = d['side']
        # Down to the real ground, which falls away behind houses on a slope. A pavement in front hides the difference.
        ph = d['fall'] if d.get('fall', 0) > b.plinth + 0.2 else b.plinth
        n = int(math.ceil(ph / 0.19)) - 1
        wide = d['w'] / 2 + (0.35 if d['kind'] not in ('garage', 'barn', 'dock') else 0.0)
        out = p if side == 'f' else 0.0
        if d['kind'] in ('garage', 'barn', 'dock'):
            # A ramp for wheels.
            ph = min(ph, max(b.plinth, 0.8))
            run = max(0.6, ph * 5)
            x, y = along(plan, side, d['y'] if side in 'fb' else d['x'], out + run / 2)
            o.box('concrete', 0, 0, 0, math.hypot(run, ph), d['w'] + 0.3, 0.12, about=(x, y, -ph / 2 - 0.05), yaw=SIDE_YAW[side], pitch=-math.degrees(math.atan2(ph, run)))
            continue
        n17 = int(ph / 0.17 + 0.6)
        flight = 'steps_%s_%d' % ('stone' if spec.get('wall') in ('stone', 'brick', 'stucco') else 'wood', max(1, min(4, n17)))
        if 0.12 < ph and n17 <= 4 and cat.has(flight):
            x, y = along(plan, side, d['y'] if side in 'fb' else d['x'], out)
            if 'wood' in flight:
                wooden_steps(o, plan, side, d['y'] if side in 'fb' else d['x'], out, ph, max(1, n17))
            else:
                o.kit(flight, x, y, 0, SIDE_YAW[side], s=(1, 1, ph / (max(1, n17) * 0.17)))
            continue
        for i in range(max(0, n) + 1):
            top = -ph + (n - i) * 0.19 if n > 0 else -ph + 0.0
            if i == n and n > 0:
                break
            x, y = along(plan, side, d['y'] if side in 'fb' else d['x'], out + 0.15 + i * 0.3)
            dx, dy = (0.3, wide * 2) if side in 'fb' else (wide * 2, 0.3)
            if n > 0:
                o.box('stone' if spec.get('wall') in ('stone', 'brick') else 'rawwood', x - dx / 2, y - dy / 2, -ph - 0.5, x + dx / 2, y + dy / 2, -ph + (n - i) * (ph / (n + 1)))
        if n <= 0:
            x, y = along(plan, side, d['y'] if side in 'fb' else d['x'], out + 0.12)
            dx, dy = (0.24, wide * 2) if side in 'fb' else (wide * 2, 0.24)
            o.box('stone', x - dx / 2, y - dy / 2, -ph - 0.4, x + dx / 2, y + dy / 2, -0.01)
    ph = b.plinth
    if spec.get('awning') and first > 3.3:
        for bay in plan.bays:
            if bay['side'] == 'f' and bay['level'] == 0 and not bay['half']:
                n = o.look.setdefault('awning', rnd.choice(['awning_stripe', 'awning_plain', 'awning_stripe'])) if spec.get('wear', 0) < 0.8 else 'awning_torn'
                if cat.has(n):
                    rail = 3.44 if first > 4 else 2.85
                    # The pavement of Grapevine is 1.80 m wide, and lamps and poles stand on its edge.
                    o.kit(n, hd + 0.01, bay['u'], rail, s=(0.6 if b.lot['town'] == 'grapevine' else 1, 1, 1), tint=tint, c=None)
                else:
                    o.box('canvas', 0, 0, 0, 1.75, 2.5, 0.02, about=(hd + 0.8, bay['u'], 2.75), pitch=-28, c=None, tint=tint['canvas'])
                    o.box('canvas', hd + 1.56, bay['u'] - 1.25, 2.1, hd + 1.58, bay['u'] + 1.25, 2.36, c=None, tint=tint['canvas'])
    if spec.get('canopy') and cat.has('station_canopy'):
        o.kit('station_canopy', hd, 0, -ph, tint=tint)
        if not any(q.get('canopy') for q in b.lights):
            b.lights.append(dict(canopy=True, x=hd + 2.6, y=0, z=2.7, lm=1600, k=2700, r=9.0, f=None, sw=spec.get('lamps', 'shop')))
    elif spec.get('canopy'):
        # Filling station: a roof on two posts over the pumps.
        for y in (-hw + 0.3, hw - 0.3):
            o.box('trim', hd + 4.2, y - 0.12, -ph - 0.3, hd + 4.45, y + 0.12, 3.1, tint=tint['trim'])
        o.box('trim', hd - 0.1, -hw - 0.2, 3.1, hd + 4.9, hw + 0.2, 3.32, c=SOLID, tint=tint['trim'])
        o.box(cover_of(spec), hd - 0.1, -hw - 0.3, 3.32, hd + 5.0, hw + 0.3, 3.4)
    if spec.get('columns'):
        height = first if not spec.get('grand') else min(plan.top, 2 * first)
        col = nearest(cat, 'column_ionic' if height > 5 else 'column_doric', height)
        # On the joints between the bays, so that no window hides behind one.
        joints = [-hw + plan_.BAY * i for i in range(1, int(plan.w / plan_.BAY + 0.01))]
        step = 1 if len(joints) < 6 else 2
        for y in [-hw + 0.55] + joints[::step] + [hw - 0.55]:
            if main and abs(y - main['y']) < 1.0:
                continue
            depth = p or 1.0
            if col:
                size = cat.rows[col].get('size') or [0.6, 0.6, height]
                o.kit(col, hd + depth - 0.3, y, 0, s=(1, 1, height / size[2]))
                continue
            for a in (0, 45):
                o.box('stone', hd + depth - 0.55, y - 0.24, 0, hd + depth - 0.07, y + 0.24, height, yaw=a)
        if cat.has('entablature_stone'):
            m = int(plan.w / plan_.BAY + 0.01)
            for i in range(m):
                o.kit('entablature_stone', hd + depth, -hw + plan.w * (i + 0.5) / m, height, s=(1, plan.w / m / plan_.BAY, 1))
            o.box('stone', hd, -hw, height, hd + depth - 0.5, hw, height + 0.3)
            gable = nearest(cat, 'pediment_stone', min(15.0, plan.w * 0.6) * 1.0) if spec.get('parapet') == 'pediment' else None
            wide = [n for n in cat.rows if n.startswith('pediment_stone_') and cat.rows[n].get('width', 99) <= plan.w - 2] if gable else []
            if wide:
                o.kit(max(wide, key=lambda n: cat.rows[n]['width']), hd + depth, 0, height + 1.4)
        else:
            o.box('stone', hd, -hw + 0.3, height, hd + depth, hw - 0.3, height + 0.6)
        o.box('stone', hd, -hw + 0.3, -ph - 0.4, hd + depth, hw - 0.3, -0.01)
    sign(o, tint)
    trade_marks(o)
    if spec.get('fire_escape') and plan.top > 6:
        side = 'b' if 'b' in b.sides else 'f'
        if plan.floor(1) is not None:
            escape(o, side)
    if spec.get('steeple'):
        n = cat.find('steeple', 'steeple.*', 'belfry.*')
        z = plan.top + hw * 2 / 3 - 0.9
        if n:
            o.kit(n, hd - 1.6, 0, z, tint=tint)
        else:
            o.box('siding', hd - 2.6, -1, z, hd - 0.6, 1, z + 2.6, tint=tint['siding'])
            for i in range(9):
                q = 1.15 * (1 - i / 9)
                o.box('cedar', hd - 1.6 - q, -q, z + 2.6 + i * 0.36, hd - 1.6 + q, q, z + 2.98 + i * 0.36, c=None)
    if spec.get('steeple') and 'steeple' not in cat.rows or spec.get('cross'):
        z = plan.top + hw * 2 / 3 + (5.0 if spec.get('steeple') else 0.1)
        x = hd - 1.6 if spec.get('steeple') else hd
        o.box('trim', x - 0.04, -0.04, z, x + 0.04, 0.04, z + 1.1, c=None)
        o.box('trim', x - 0.04, -0.32, z + 0.68, x + 0.04, 0.32, z + 0.76, c=None)
    if spec.get('clock_tower') and cat.has('clock_tower_courthouse'):
        o.kit('clock_tower_courthouse', hd - 5, 0, plan.top + 0.06, g='glow')
    elif spec.get('clock_tower'):
        z = plan.top
        o.box('stone', hd - 7, -2.5, z, hd - 2, 2.5, z + 8)
        o.box('stone', hd - 7.3, -2.8, z + 8, hd - 1.7, 2.8, z + 8.6)
        o.box('copper', hd - 6.2, -1.7, z + 8.6, hd - 2.8, 1.7, z + 10.4)
        clock = cat.find('clock face', 'clock_face.*', 'clock_tower.*', 'clock_.*')
        if clock:
            o.kit(clock, hd - 2, 0, z + 5.6, c=None, g='glow')
        else:
            o.box('window_lit', hd - 2, -1.1, z + 4.5, hd - 1.95, 1.1, z + 6.7, c=None, g='glow')
    if spec.get('silos'):
        for i in range(spec['silos']):
            o.box('concrete', -hd - 4.4, -hw + i * 2.2, 0, -hd - 0.2, -hw + 2.1 + i * 2.2, 21, yaw=0)
    if spec.get('grandstand'):
        for i in range(8):
            o.box('rawwood', hd + 0.2 + i * 0.75, -hw, -ph - 0.2, hd + 0.95 + i * 0.75, hw, 3.6 - i * 0.45)


# Sign painter's block letters, drawn as strokes on a grid 4 wide and 6 high. They are thin strips of wood, paint or neon tube, so they stay sharp up close.
GLYPHS = {
    'A': [(0, 0, 0, 5), (0, 5, 1, 6), (1, 6, 3, 6), (3, 6, 4, 5), (4, 5, 4, 0), (0, 2.6, 4, 2.6)], 'B': [(0, 0, 0, 6), (0, 6, 3.2, 6), (3.2, 6, 4, 5.2), (4, 5.2, 4, 3.9), (4, 3.9, 3.2, 3.1), (0, 3.1, 3.2, 3.1), (3.2, 3.1, 4, 2.3), (4, 2.3, 4, 0.8), (4, 0.8, 3.2, 0), (3.2, 0, 0, 0)],
    'C': [(4, 4.8, 3, 6), (3, 6, 1, 6), (1, 6, 0, 5), (0, 5, 0, 1), (0, 1, 1, 0), (1, 0, 3, 0), (3, 0, 4, 1.2)], 'D': [(0, 0, 0, 6), (0, 6, 2.8, 6), (2.8, 6, 4, 4.8), (4, 4.8, 4, 1.2), (4, 1.2, 2.8, 0), (2.8, 0, 0, 0)], 'E': [(4, 6, 0, 6), (0, 6, 0, 0), (0, 0, 4, 0), (0, 3.1, 3, 3.1)],
    'F': [(4, 6, 0, 6), (0, 6, 0, 0), (0, 3.1, 3, 3.1)], 'G': [(4, 4.8, 3, 6), (3, 6, 1, 6), (1, 6, 0, 5), (0, 5, 0, 1), (0, 1, 1, 0), (1, 0, 3, 0), (3, 0, 4, 1), (4, 1, 4, 2.8), (4, 2.8, 2.2, 2.8)], 'H': [(0, 0, 0, 6), (4, 0, 4, 6), (0, 3, 4, 3)], 'I': [(2, 0, 2, 6)], 'J': [(4, 6, 4, 1), (4, 1, 3, 0), (3, 0, 1, 0), (1, 0, 0, 1.2)],
    'K': [(0, 0, 0, 6), (4, 6, 0, 2.4), (1.4, 3.6, 4, 0)], 'L': [(0, 6, 0, 0), (0, 0, 4, 0)], 'M': [(0, 0, 0, 6), (0, 6, 2, 2.6), (2, 2.6, 4, 6), (4, 6, 4, 0)], 'N': [(0, 0, 0, 6), (0, 6, 4, 0), (4, 0, 4, 6)], 'O': [(1, 0, 3, 0), (3, 0, 4, 1), (4, 1, 4, 5), (4, 5, 3, 6), (3, 6, 1, 6), (1, 6, 0, 5), (0, 5, 0, 1), (0, 1, 1, 0)],
    'P': [(0, 0, 0, 6), (0, 6, 3, 6), (3, 6, 4, 5), (4, 5, 4, 3.6), (4, 3.6, 3, 2.7), (3, 2.7, 0, 2.7)], 'Q': [(1, 0, 3, 0), (3, 0, 4, 1), (4, 1, 4, 5), (4, 5, 3, 6), (3, 6, 1, 6), (1, 6, 0, 5), (0, 5, 0, 1), (0, 1, 1, 0), (2.4, 1.6, 4.2, -0.4)], 'R': [(0, 0, 0, 6), (0, 6, 3, 6), (3, 6, 4, 5), (4, 5, 4, 3.6), (4, 3.6, 3, 2.8), (3, 2.8, 0, 2.8), (2, 2.8, 4, 0)],
    'S': [(4, 4.9, 3, 6), (3, 6, 1, 6), (1, 6, 0, 5), (0, 5, 0, 4), (0, 4, 1, 3.1), (1, 3.1, 3, 3.1), (3, 3.1, 4, 2.2), (4, 2.2, 4, 1), (4, 1, 3, 0), (3, 0, 1, 0), (1, 0, 0, 1.1)], 'T': [(0, 6, 4, 6), (2, 6, 2, 0)], 'U': [(0, 6, 0, 1), (0, 1, 1, 0), (1, 0, 3, 0), (3, 0, 4, 1), (4, 1, 4, 6)], 'V': [(0, 6, 2, 0), (2, 0, 4, 6)],
    'W': [(0, 6, 0.9, 0), (0.9, 0, 2, 3.6), (2, 3.6, 3.1, 0), (3.1, 0, 4, 6)], 'X': [(0, 0, 4, 6), (0, 6, 4, 0)], 'Y': [(0, 6, 2, 3), (4, 6, 2, 3), (2, 3, 2, 0)], 'Z': [(0, 6, 4, 6), (4, 6, 0, 0), (0, 0, 4, 0)], '&': [(4, 0, 0.6, 4.6), (0.6, 4.6, 1.2, 6), (1.2, 6, 2.2, 6), (2.2, 6, 2.6, 4.8), (2.6, 4.8, 0, 2), (0, 2, 0, 0.8), (0, 0.8, 0.9, 0), (0.9, 0, 2.2, 0), (2.2, 0, 4, 2.4)],
    "'": [(1.6, 6, 1.6, 4.8)], '.': [(1.8, 0, 2.2, 0)], '-': [(0.8, 3, 3.2, 3)], '0': [(1, 0, 3, 0), (3, 0, 4, 1), (4, 1, 4, 5), (4, 5, 3, 6), (3, 6, 1, 6), (1, 6, 0, 5), (0, 5, 0, 1), (0, 1, 1, 0)], '1': [(1, 5, 2, 6), (2, 6, 2, 0)], '3': [(0, 6, 4, 6), (4, 6, 2, 3.4), (2, 3.4, 3, 3.4), (3, 3.4, 4, 2.4), (4, 2.4, 4, 1), (4, 1, 3, 0), (3, 0, 1, 0), (1, 0, 0, 1)],
    '5': [(4, 6, 0, 6), (0, 6, 0, 3.4), (0, 3.4, 3, 3.4), (3, 3.4, 4, 2.4), (4, 2.4, 4, 1), (4, 1, 3, 0), (3, 0, 1, 0), (1, 0, 0, 1)], 'c': [(3.4, 5, 2.6, 5.8), (2.6, 5.8, 1.2, 5.8), (1.2, 5.8, 0.6, 5), (0.6, 5, 0.6, 3), (0.6, 3, 1.2, 2.2), (1.2, 2.2, 2.6, 2.2), (2.6, 2.2, 3.4, 3)],
}


def letters(text):
    """Signs are in capitals; only the c of 15c stays small."""
    return ''.join(ch if ch == 'c' and i and text[i - 1].isdigit() else ch.upper() for i, ch in enumerate(text))


def text_width(text, size):
    """Letters are two thirds as wide as they are high, with a quarter of that between them."""
    return sum({' ': 0.42, 'I': 0.34, "'": 0.22, '.': 0.24}.get(ch, 0.667) + 0.17 for ch in letters(text)) * size - 0.17 * size


def write(o, text, x, y, z, yaw, size, mat, deep=0.004, bold=0.17, tint=None, g=None):
    """Lettering on a wall: x, y, z = middle of the text on the wall's face, yaw = the way the wall looks."""
    text = letters(text)
    a = math.radians(yaw)
    pen = -text_width(text, size) / 2
    unit = size / 6.0
    for ch in text:
        narrow = {' ': 0.42, 'I': 0.34, "'": 0.22, '.': 0.24}.get(ch)
        wide = narrow or 0.667
        for u0, v0, u1, v1 in GLYPHS.get(ch, ()):
            # Reading runs to the reader's right, which is the wall's own left.
            shift = 2 - wide * 3 if narrow else 0
            du, dv = (u1 - u0) * unit, (v1 - v0) * unit
            length = math.hypot(du, dv) + size * bold * 0.86
            mu, mv = pen + ((u0 + u1) / 2 - shift) * unit, ((v0 + v1) / 2 - 3) * unit
            o.box(mat, 0, 0, 0, deep, length, size * bold, about=(x + math.cos(a) * deep / 2 + math.sin(a) * mu, y + math.sin(a) * deep / 2 - math.cos(a) * mu, z + mv), yaw=yaw, roll=math.degrees(math.atan2(-dv, -du)), c=None, g=g, tint=tint, shadow=deep > 0.01)
        pen += (wide + 0.17) * size


def nearest(cat, stem, height):
    """The piece <stem>_<decimetres> whose height comes closest."""
    found = sorted((abs(int(m.group(1)) / 10.0 - height), n) for n in cat.rows for m in [re.fullmatch(re.escape(stem) + r'_(\d+)', n)] if m)
    return found[0][1] if found else None


# Two names the kit has no lettering for: sign() writes them in strokes.
WRITTEN = {'LOVE FIELD HANGAR', 'STATE LINE FILLING STATION'}


def kit_sign(o, kind, text, hd, hw, first, p):
    """The kit's own lettering for this name. False when nobody has made it: then it is written in strokes."""
    cat, spec, plan = o.cat, o.b.spec, o.b.plan
    made = cat.signs.get(text) or {}
    name = made.get(kind)
    if name and name in cat.rows and kind == 'blade_neon':
        low, high = cat.rows[name]['bounds'][0][2], cat.rows[name]['bounds'][1][2]
        z = max(3.1, first - 0.6) - low
        if z + high > plan.top + 2.2:
            name, kind = made.get('neon'), 'neon'
    if not name and text in WRITTEN:
        return False
    if not name or name not in cat.rows:
        cat.missing['sign %s: %s' % (kind, text)] = cat.missing.get('sign %s: %s' % (kind, text), 0) + 1
        return False
    cat.used[name] = cat.used.get(name, 0) + 1
    (x0, _, z0), (x1, _, z1) = cat.rows[name]['bounds']
    wide, tall = x1 - x0, z1 - z0
    x, y, scale = hd + 0.004, 0.0, min(1.0, (plan.w - 0.5) / wide)
    if kind == 'blade_neon':
        y, scale = hw - 0.95, 1.0
    elif kind == 'carved':
        if spec.get('columns'):
            x, z = hd + (p or 1.0) + 0.004, (min(plan.top, 2 * first) if spec.get('grand') else first) + (0.635 if 'entablature_stone' in cat.rows else 0.3)
        else:
            z = first - 0.4
            if spec.get('wall') != 'stone':
                o.box('stone', x - 0.02, -wide * scale / 2 - 0.25, z - 0.36, x + 0.045, wide * scale / 2 + 0.25, z + 0.3, c=None)
                x += 0.046
    elif kind == 'painted':
        flat = spec.get('roof', 'flat') == 'flat' and spec.get('wall') in ('brick', 'corr', 'stucco')
        scale = min(1.7, (plan.w - 0.6) / wide)
        if spec.get('false_front'):
            x, z = hd + 0.02, plan.top + (1.1 if spec.get('roof', 'flat') == 'flat' else 1.3)
        else:
            z = plan.top + 0.55 if flat else first + 0.25 + tall * scale / 2 if spec.get('roof') in ('gable', 'hip') else first - 0.4
    elif kind == 'neon':
        z = first + 0.25 + tall / 2 if plan.top > first + 1 or not p else first + 0.6
        x += p * 0.0
    else:
        x += p if p and first < 4 else 0.0
        z = first - 0.59 if first > 4 else first - 0.45 if first > 3.3 and not p else first + 0.55
    o.kit(name, x, y, z, 0.0, s=(1.0, scale, scale), c=None, g='neon' if 'neon' in kind else None)
    for _, lx, ly, lz, _ in cat.sockets(name, 'light')[:1]:
        if not any(q.get('sign') for q in o.b.lights):
            o.b.lights.append(dict(sign=True, x=x + lx + 0.3, y=y + ly, z=z + lz * scale, lm=700, k=1800, r=9.0, f=None, sw='bar'))
    if kind == 'board' and cat.has('lamp_wall_gooseneck'):
        for q in (-0.3, 0.3):
            o.kit('lamp_wall_gooseneck', x, y + wide * scale * q, z + tall * scale / 2 + 0.1, c=None, g='glow')
    return True


def brand_board(o, kind, hd, hw, first, p):
    """The name from building_names.json on its page of signs, one box for each. False when the page has not been drawn on this computer."""
    cat, spec, plan = o.cat, o.b.spec, o.b.plan
    page = cat.brand_signs.get('painted' if kind == 'painted' else 'boards') or {}
    item = (page.get('items') or {}).get(spec.get('brand_sign'))
    if not item:
        return False
    wide, tall = page['metres']
    scale = min(1.25, (plan.w - 0.5) / wide)
    x = hd
    if kind == 'painted':
        flat = spec.get('roof', 'flat') == 'flat' and spec.get('wall') in ('brick', 'corr', 'stucco')
        if spec.get('false_front'):
            x, z = hd + 0.055, plan.top + (1.1 if spec.get('roof', 'flat') == 'flat' else 1.3)
        else:
            z = plan.top + 0.55 if flat else first - 0.4
            x += 0.05 if spec.get('wall') == 'corr' else 0.012
        o.box('atlas:painted_%d' % item['page'], 0, 0, 0, 0.004, wide * scale, tall * scale, about=(x, 0, z), c=None, shadow=False)
    else:
        x += p if p and first < 4 else 0.02
        # Above the shop windows, below those of the next storey.
        low = first <= 4
        scale = min(scale, 1.0) if low else scale
        z = first - 0.57 if not low else first - 0.26 if first > 3.3 and not p else first + 0.45
        if spec.get('canopy'):
            z = first + 0.6
        w, h = wide * scale, tall * scale
        o.box('atlas:boards_%d' % item['page'], 0, 0, 0, 0.05, w, h, about=(x + 0.03, 0, z), c=None, shadow=False)
    u, v, du, dv = item['uv']
    o.rows[-1]['data'] = (u, v, u + du, v + dv)
    o.rows[-1]['sign'] = spec['brand_sign']
    if kind != 'painted':
        frame = ('3a2a1c', '2a2622', '4a3a26', '23303c')[len(spec['brand_sign']) % 4]
        for sy in (-1, 1):
            o.box('trim', 0, 0, 0, 0.075, 0.05, h + 0.1, about=(x + 0.037, sy * (w / 2 + 0.025), z), c=None, tint=frame, shadow=False)
            o.box('trim', 0, 0, 0, 0.075, w, 0.05, about=(x + 0.037, 0, z + sy * (h / 2 + 0.025)), c=None, tint=frame, shadow=False)
        if cat.has('lamp_wall_gooseneck') and spec.get('power', True):
            for q in (-0.3, 0.3):
                o.kit('lamp_wall_gooseneck', x, w * q, z + h / 2 + 0.12, c=None, g='glow')
    return True


def trade_marks(o):
    """Things that tell a trade without words, and lamps beside important doors."""
    b, plan, spec, cat = o.b, o.b.plan, o.b.spec, o.cat
    hd, first = plan.d / 2, plan.floor(0).h
    main = next((d for d in plan.doors if d.get('main') and d['side'] == 'f'), None)
    if not main:
        return
    if spec.get('use') in ('barber',) and cat.has('barber_pole'):
        o.kit('barber_pole', hd, main['y'] + 1.2, 2.0, c=None, g='glow')
    if spec.get('use') in ('pawn', 'fence') and first > 3.3 and cat.has('pawn_balls'):
        o.kit('pawn_balls', hd, main['y'], 3.4, c=None)
    if spec.get('use') in ('police', 'hotel', 'bank', 'courthouse', 'train_station', 'hospital', 'armory') and not spec.get('columns') and cat.has('lamp_globe_wall'):
        for s in (-1, 1):
            o.kit('lamp_globe_wall', hd, main['y'] + s * 1.2, 2.5, c=None, g='glow')
        if not any(q.get('door') for q in b.lights):
            b.lights.append(dict(door=True, x=hd + 0.7, y=main['y'], z=2.6, lm=900, k=2700, r=9.0, f=None, sw='street'))
    if spec.get('marquee'):
        name = 'theatre_marquee_palace' if 'PALACE' in spec['marquee'] else 'theatre_marquee_jazz' if 'JAZZ' in spec['marquee'] else 'theatre_marquee_small'
        if cat.has(name):
            o.kit(name, hd, main['y'], 3.15, c=SOLID, g='glow')
            b.lights[:] = [q for q in b.lights if not q.get('marquee')] + [dict(marquee=True, x=hd + 1.4, y=main['y'] + s, z=2.9, lm=2200, k=2700, r=10.0, f=None, sw='bar') for s in (-2, 2)]
    if spec.get('roof_sign'):
        name = (cat.signs.get(spec['roof_sign']) or {}).get('roof')
        if name in cat.rows:
            o.kit(name, hd - 1.5, 0, plan.top + 0.06, g='neon')


def sign(o, tint):
    b, plan, spec, cat, rnd = o.b, o.b.plan, o.b.spec, o.cat, o.rnd
    if not spec.get('sign'):
        return
    kind, text = spec['sign']
    hd, hw = plan.d / 2, plan.w / 2
    first = plan.floor(0).h
    p = spec.get('porch') or 0
    if spec.get('brand_sign'):
        if brand_board(o, kind, hd, hw, first, p):
            if spec.get('neon_word') and hw > 2.4:
                kit_sign(o, 'blade_neon', spec['neon_word'], hd, hw, first, p)
            return
        if spec.get('plain_sign'):
            kind, text = spec['plain_sign']
    if kit_sign(o, kind, letters(text), hd, hw, first, p):
        return
    size = min(0.5, (plan.w - 1.2) / max(1.5, text_width(text, 1.0)))
    wide = text_width(text, size)
    z = first - 0.59 if first > 4 else first - 0.3 if spec.get('canopy') else first + size * 0.9 + (0.35 if p else 0.0)
    if kind in ('blade_neon', 'neon'):
        # Hangs over the pavement; letters down both sides.
        n = len(text.replace(' ', ''))
        s = min(0.42, 3.4 / max(1, n) + 0.12)
        z0 = first + 0.3 if kind == 'blade_neon' and plan.top > first + 2 else first - 0.2
        if len(text) > 12 or kind == 'neon':
            words, s = text, min(0.5, (plan.w - 1.0) / text_width(text, 1.0))
            z0 = first + 0.2 if p else z0
            o.box('iron', hd + p + 0.1, -text_width(words, s) / 2 - 0.25, z0, hd + p + 0.22, text_width(words, s) / 2 + 0.25, z0 + s * 1.7, c=None)
            write(o, words, hd + p + 0.25, 0, z0 + s * 0.85, 0.0, s, 'neon_red' if rnd.random() < 0.6 else 'neon_blue', deep=0.02, bold=0.055, g='neon')
        else:
            y = hw - 0.9
            o.box('metal_trim', hd + 0.25, y - 0.09, z0, hd + 0.95, y + 0.09, z0 + (n + 0.4) * s * 1.15, c=None, tint='3a2420')
            for side, yaw in ((0.1, 90.0), (-0.1, -90.0)):
                for i, ch in enumerate(text.replace(' ', '')):
                    write(o, ch, hd + 0.6, y + side * 1.15, z0 + (n - i - 0.3) * s * 1.15, yaw, s, 'neon_red', deep=0.02, bold=0.06, g='neon')
        return
    if kind == 'carved':
        x = hd + (1.0 if spec.get('columns') and not p else p) + (1.42 if spec.get('gable') else 0.0)
        z = (min(plan.top, 2 * first if spec.get('grand') else first) if spec.get('columns') else first) + (0.3 if spec.get('columns') else -0.36)
        size = min(0.4, size)
        if spec.get('wall') != 'stone' and not spec.get('columns'):
            # A stone tablet set into the wall.
            o.box('stone', x - 0.02, -text_width(text, size) / 2 - 0.25, z - size, x + 0.045, text_width(text, size) / 2 + 0.25, z + size, c=None)
            x += 0.045
        write(o, text, x + 0.002, 0, z, 0.0, size, 'stone_dark', deep=0.018, bold=0.13)
        return
    if kind == 'painted':
        top = plan.top
        z = top - 0.75 if spec.get('wall') in ('brick', 'corr') and top > first + 1 else top + 1.0 if spec.get('false_front') else z
        write(o, text, hd + (0.045 if spec.get('false_front') else 0.006), 0, z, 0.0, min(0.8, (plan.w - 1.0) / text_width(text, 1.0)), 'trim', tint=(rnd.choice(['f0e8d0', 'e8dcc0']) if spec.get('wall') == 'brick' else '2a2420'))
        return
    x = hd + p + 0.02
    o.box('trim', x, -wide / 2 - 0.3, z - size * 0.8, x + 0.05, wide / 2 + 0.3, z + size * 0.8, c=None, tint=rnd.choice(['2f3b2c', '3a2420', '23303c', '4a1f1a']))
    write(o, text, x + 0.05, 0, z, 0.0, size, 'trim', tint=rnd.choice(['e0c078', 'e8dcc0']))
    for y in (-wide * 0.3, wide * 0.3):
        if cat.has('lamp_wall_gooseneck'):
            o.kit('lamp_wall_gooseneck', x, y, z + size * 0.8 + 0.12, c=None, g='glow')


def escape(o, side):
    plan, cat = o.b.plan, o.cat
    u = plan.w / 2 - 2.6
    floors = [f for f in plan.floors if f.level >= 1]
    for i, floor in enumerate(floors):
        x, y = along(plan, side, u)
        yaw = SIDE_YAW[side]
        piece = 'fire_escape_top' if i == len(floors) - 1 and 'fire_escape_top' in cat.rows else 'fire_escape_' + 'ab'[i % 2]
        if plan.w >= 5.2 and cat.has(piece):
            o.kit(piece, x, y, floor.z, yaw)
            if i == 0 and 'fire_escape_ladder' in cat.rows:
                o.kit('fire_escape_ladder', x, y, floor.z, yaw)
            continue
        a = math.radians(yaw)

        def put(x0, y0, z0, x1, y1, z1, c=None):
            mx, my = (x0 + x1) / 2, (y0 + y1) / 2
            wx, wy = x + math.cos(a) * mx - math.sin(a) * my, y + math.sin(a) * mx + math.cos(a) * my
            o.box('iron', 0, 0, 0, x1 - x0, y1 - y0, z1 - z0, about=(wx, wy, floor.z + (z0 + z1) / 2), yaw=yaw, c=c)
        put(0.05, -1.6, -0.05, 1.05, 1.6, 0.0, SOLID)
        for z in (0.5, 1.0):
            put(1.0, -1.6, z - 0.015, 1.04, 1.6, z + 0.015, SOLID if z == 1.0 else None)
            for y0 in (-1.6, 1.57):
                put(0.05, y0, z - 0.015, 1.04, y0 + 0.03, z + 0.015)
        for i in range(9):
            put(1.0, -1.6 + i * 0.39, 0, 1.025, -1.575 + i * 0.39, 1.0)
        for i in range(int(floor.h / 0.3)):
            put(0.35, 1.15, -0.3 - i * 0.3, 0.75, 1.19, -0.27 - i * 0.3)
        for x0 in (0.33, 0.75):
            put(x0, 1.15, -floor.h + 0.3, x0 + 0.03, 1.19, 0.9)


def furniture(o):
    b, cat = o.b, o.cat
    gone = set(cat.replaced.get(b.id, ()))
    for room in b.plan.rooms:
        for i in room.items:
            if gone and '%s@%.2f,%.2f,%.2f' % (i['n'], i['x'], i['y'], i['z']) in gone:
                # bc/brands.py hangs something of its own here.
                continue
            thing(o, i['n'], i['x'], i['y'], i['z'], i['r'], furnish_.ITEMS.get(i['n'], (0.35, 0.35, 0.4, 0)), 'interior', 'glow' if i['n'].startswith('lamp_') else None, small=not i.get('b'))
        # Things on hooks and tables have no collision; the rest does.
    for l in b.lights:
        if l.get('f'):
            # Hanging lamps have their origin where they are screwed to the ceiling. The light sits at the bottom of the model.
            n = len(o.rows)
            if l['f'] == 'lamp_oil_hanging' and cat.has('lantern_barn'):
                # A barn lantern stands on its foot: it hangs from a wire, with its handle and not its foot at the ceiling.
                thing(o, 'lantern_barn', l['x'], l['y'], l['z'] - 0.17, 0.0, (0.3, 0.3, 0.35, 0), 'interior', 'glow', small=True)
                o.box('iron', l['x'] - 0.004, l['y'] - 0.004, l['z'] + 0.16, l['x'] + 0.004, l['y'] + 0.004, l['top'], c=None, layer='interior')
                continue
            thing(o, l['f'], l['x'], l['y'], l['top'], 0.0, (0.3, 0.3, 0.25, 0), 'interior', 'glow', small=True, hang=True)
            for r in o.rows[n:]:
                if r['m'] == 'box':
                    r['z'] = l['z'] + 0.12
                    o.box('iron', l['x'] - 0.006, l['y'] - 0.006, l['z'] + 0.24, l['x'] + 0.006, l['y'] + 0.006, l['top'], c=None, layer='interior')
                else:
                    l['z'] = l['top'] - (cat.rows[r['m'][4:]].get('size') or [0, 0, 0.6])[2] * r['s'][2] - 0.04


HUNG = re.compile(r'picture|mirror_wall|clock_wall|calendar|map_wall|poster|wanted|telephone_wall|shelf_wall|key_rack|tool_board|tack_wall|cue_rack|newspapers|departures')


def joinery(o, name, x, y, z, yaw, size, layer, collision):
    """Plain things that nobody has modelled, put together from boards and sheet iron, so that they are not one block. False: not one of these."""
    w, d, h = size[:3]
    if name in LEAVE_OUT:
        return True
    a = math.radians(yaw)
    if name == 'shelf_wall':
        # Its back is at the point given.
        x, y = x + math.cos(a) * d / 2, y + math.sin(a) * d / 2
    parts = []      # material, from depth, width, height, to depth, width, height; the front is +depth

    def put(mat, x0, y0, z0, x1, y1, z1, tint=None):
        parts.append((mat, x0, y0, z0, x1, y1, z1, tint))
    if name in ('side_table', 'table_dining'):
        t, leg = 0.03, 0.045
        put('darkwood', -d / 2, -w / 2, h - t, d / 2, w / 2, h)
        put('darkwood', -d / 2 + 0.03, -w / 2 + 0.03, h - 0.12, d / 2 - 0.03, w / 2 - 0.03, h - t)
        for sx in (-1, 1):
            for sy in (-1, 1):
                cx, cy = sx * (d / 2 - 0.05), sy * (w / 2 - 0.05)
                put('darkwood', cx - leg / 2, cy - leg / 2, 0, cx + leg / 2, cy + leg / 2, h - 0.12)
    elif name == 'cartons':
        for i in range(2):
            off = 0.012 * math.sin(x * 9.1 + y * 5.3 + i * 2)
            put('curtain', -d / 2, -w / 2 + off, i * h / 2, d / 2, w / 2 + off, i * h / 2 + h / 2 - 0.003, ('8a7452', '6e5a44', '9a8a70', '5c4a3c', '7c6a5c')[int(abs(x * 31 + y * 17) + i) % 5])
    elif name == 'shelf_wall':
        put('darkwood', -d / 2, -w / 2, h - 0.03, d / 2, w / 2, h)
        for s in (-1, 1):
            put('darkwood', -d / 2, s * w * 0.35 - 0.015, h - 0.2, d / 2 - 0.05, s * w * 0.35 + 0.015, h - 0.03)
    elif name == 'bookshelf_low':
        put('darkwood', -d / 2, -w / 2, 0, -d / 2 + 0.015, w / 2, h)
        for s in (-1, 1):
            put('darkwood', -d / 2, s * w / 2 - 0.015, 0, d / 2, s * w / 2 + 0.015, h)
        colours = ('5a2a22', '2f3b2c', '4a3a24', '26303c', '6b5a3a')
        for i in range(4):
            level = 0.04 + i * (h - 0.06) / 3
            put('darkwood', -d / 2, -w / 2, level - 0.02, d / 2, w / 2, level)
            u, k = -w / 2 + 0.04, i
            while i < 3 and u < w / 2 - 0.12:
                thick = 0.05 + 0.07 * abs(math.sin(k * 2.7 + x))
                put('curtain', -d / 2 + 0.03, u, level, d / 2 - 0.05, min(u + thick, w / 2 - 0.03), level + 0.18 + 0.07 * abs(math.sin(k * 1.9 + y)), colours[k % 5])
                u, k = u + thick + 0.006, k + 1
    elif name == 'deposit_boxes':
        put('iron', -d / 2, -w / 2, 0, d / 2 - 0.02, w / 2, h)
        rows, lines = 9, 5
        for i in range(lines):
            for j in range(rows):
                y0, z0 = -w / 2 + 0.03 + i * (w - 0.06) / lines, 0.12 + j * (h - 0.18) / rows
                put('galv', d / 2 - 0.02, y0 + 0.008, z0 + 0.008, d / 2 - 0.008, y0 + (w - 0.06) / lines - 0.008, z0 + (h - 0.18) / rows - 0.008)
                put('bronze', d / 2 - 0.008, y0 + (w - 0.06) / lines / 2 - 0.012, z0 + 0.09, d / 2, y0 + (w - 0.06) / lines / 2 + 0.012, z0 + 0.125)
    elif name == 'stove_pot':
        for sx in (-1, 1):
            for sy in (-1, 1):
                put('iron', sx * 0.17 - 0.02, sy * 0.17 - 0.02, 0, sx * 0.17 + 0.02, sy * 0.17 + 0.02, 0.18)
        # Three belts, the middle one widest, and the pipe up to the ceiling.
        for half, low, high in ((0.24, 0.16, 0.22), (0.19, 0.22, 0.40), (0.23, 0.40, 0.72), (0.18, 0.72, 0.92), (0.22, 0.92, 0.96)):
            put('iron', -half, -half * 0.6, low, half, half * 0.6, high)
            put('iron', -half * 0.6, -half, low, half * 0.6, half, high)
        put('iron', 0.23, -0.09, 0.44, 0.245, 0.09, 0.66)
        put('iron', -0.075, -0.075, 0.96, 0.075, 0.075, 2.6)
    else:
        return False
    for mat, x0, y0, z0, x1, y1, z1, tint in parts:
        lx, ly = (x0 + x1) / 2, (y0 + y1) / 2
        o.box(mat, x0, y0, z0, x1, y1, z1, c=collision, layer=layer, tint=tint, yaw=yaw, about=(x + lx * math.cos(a) - ly * math.sin(a), y + lx * math.sin(a) + ly * math.cos(a), z + (z0 + z1) / 2))
    return True


# Small things that are nothing but a block without a model: better not there.
LEAVE_OUT = {'coffee_urn', 'pie_case', 'flag_stand'}


def picture_screen(o, x, y, z, yaw, size, layer):
    """The end wall of a picture house: the white sheet in its black border, red curtains drawn aside in folds, and a valance over it all."""
    d, w, top = size[1], size[0], size[2]
    a = math.radians(yaw)

    def put(mat, x0, y0, z0, x1, y1, z1, tint, c=None):
        lx, ly = (x0 + x1) / 2, (y0 + y1) / 2
        o.box(mat, x0, y0, z0, x1, y1, z1, c=c, layer=layer, tint=tint, yaw=yaw, about=(x + lx * math.cos(a) - ly * math.sin(a), y + lx * math.sin(a) + ly * math.cos(a), z + (z0 + z1) / 2))

    put('curtain', -d / 2, -w / 2, 0.0, -d / 2 + 0.06, w / 2, top, '0b0a0a', SOLID)
    put('curtain', -d / 2 + 0.06, -w / 2 + 0.75, 0.75, -d / 2 + 0.075, w / 2 - 0.75, top - 0.45, 'f0ece2')
    folds = 9
    for s in (-1, 1):
        for i in range(folds):
            # The folds are uneven, as cloth hangs.
            deep = 0.05 * (i % 2) + 0.012 * math.sin(i * 2.3 + s)
            y0 = s * (w / 2 - 0.105 * i) - 0.0525
            put('curtain', -d / 2 + 0.085, y0, 0.03, -d / 2 + 0.15 + deep, y0 + 0.105, top - 0.02, '5a1418')
    for i in range(int(w / 0.15)):
        y0 = -w / 2 + 0.15 * i
        put('curtain', -d / 2 + 0.16, y0, top - 0.42 - 0.03 * (i % 2), -d / 2 + 0.25 + 0.03 * (i % 2), y0 + 0.15, top, '6a1a1c')


# Where the middle of a model's box lies from its origin (forward, to the right, lowest point), metres, where that is more than a centimetre. The rooms are planned with the middle of
# the box: without this a cupboard stood 7 cm in the wall beside it. Measured by tools/worldgen/pierce.py --middles.
MIDDLE = {
    'bar_counter': (0.09, 0, 0), 'barber_chair': (0.077, -0.039, 0), 'bed_cot': (0, 0, -0.012), 'bed_hospital': (0.049, 0, 0), 'bench': (-0.011, 0, -0.01), 'bench_broken': (-0.011, 0, -0.01), 'bucket': (0.013, 0, 0),
    'cabinet_hoosier': (0.06, -0.07, 0), 'cabinet_instruments': (0.021, 0, 0), 'cash_register': (0.006, -0.04, 0), 'cell_bunk': (-0.02, 0, 0), 'chair_bentwood': (-0.035, 0, -0.003), 'chair_cane': (-0.035, 0, -0.003),
    'chair_kitchen': (-0.055, 0, -0.002), 'chair_ladder': (-0.027, 0, -0.001), 'chair_office': (-0.045, 0, -0), 'chair_painted': (-0.055, 0, -0.002), 'check_desk': (0, -0.025, -0), 'clutter_desk': (-0.027, 0.001, -0.012),
    'clutter_dresser': (-0.027, -0.063, -0.008), 'clutter_kitchen': (-0.02, 0.007, -0.001), 'clutter_meal': (0.005, 0, -0.016), 'clutter_workbench': (0.117, 0, 0), 'coat_rack': (-0.014, -0.001, 0),
    'coffee_grinder': (0, -0.033, -0), 'desk_school': (-0.025, 0, -0.013), 'engine_hoist': (0, 0, -0.012), 'gas_welder': (-0.019, 0, 0), 'grindstone': (0, -0.067, -0.007), 'icebox': (0.017, 0, 0), 'lamp_banker': (-0.055, 0, 0),
    'lamp_table': (-0.014, 0, 0), 'lantern_barn': (0.016, 0, 0), 'market_stall': (0.167, 0, -0), 'market_stall_b': (0.167, -0, -0.001), 'market_stall_broken': (0.167, 0, -0), 'newspapers': (-0.02, -0.212, -0),
    'pew': (-0.082, 0, 0), 'phone_candlestick': (-0.01, -0.018, 0), 'phonograph_cabinet': (-0.025, -0.044, -0.007), 'phonograph_horn': (0.085, -0.006, 0), 'pulpit': (-0.02, 0, -0), 'radio_cathedral': (-0.037, -0.01, -0.003),
    'radio_mast': (6.232, -0.308, -0.15), 'rocking_chair': (-0.039, 0, -0.004), 'sack_flour': (-0.018, 0.001, 0), 'sack_stack': (-0.019, -0.001, 0), 'sacks_pile': (-0.004, -0.035, -0.019), 'safe': (0.056, 0.001, -0),
    'safe_small': (0.056, 0.001, -0), 'screen_folding': (-0.002, 0.043, 0), 'sewing_machine': (0.016, 0, -0.005), 'slot_machine': (0.04, -0.03, 0), 'stove_wood': (0.038, -0.064, -0.014), 'suitcase': (0, 0, -0.012),
    'table_exam': (0.08, 0.003, 0), 'teller_cage': (0.02, 0, -0), 'theatre_seats': (-0.055, 0, 0), 'tire_rack': (0.18, 0, -0.28), 'toilet': (-0.045, -0.067, 0), 'typewriter': (0.001, 0.014, 0),
    'walking_plow': (-0.148, -0.01, -0.001), 'wardrobe': (0.028, 0, 0), 'washtub_yard': (0, -0.18, -0.003), 'workbench': (0.117, 0, -0),
}
# Longer from front to back than from side to side, against what the plan says.
ACROSS = {'sack_stack'}


# What shines in a lamp of the furniture: opal glass, or the cloth of a shade.
LAMP_GLASS = dict(lamp_ceiling='milk_lamp', lamp_pendant='milk_lamp', lamp_bare='milk_lamp', lamp_banker='milk_lamp', lamp_table='shade_lamp', lamp_floor='shade_lamp')


def thing(o, name, x, y, z, yaw, size, layer, group=None, small=False, hang=False):
    cat = o.cat
    if name == 'crate_stack' and cat.has('crate'):
        # Two beside each other and one across them.
        a = math.radians(yaw)
        for along, up, turn in ((-0.37, 0.0, 90.0), (0.37, 0.0, 87.0), (0.05, 0.655, 4.0)):
            thing(o, 'crate', x - math.sin(a) * along, y + math.cos(a) * along, z + up, yaw + turn, (0.9, 0.7, 0.65), layer, group)
        return
    if name == 'movie_screen' and not cat.has('movie_screen'):
        return picture_screen(o, x, y, z, yaw, size, layer)
    found = cat.find('thing ' + name, re.escape(name), re.escape(name) + r'_[a-z0-9]+', *ALIAS.get(name, []), area=None, pick=o.rnd.randrange(4))
    collision = None if small else ('BCBuilding' if layer == 'interior' or size[2] > 1.2 else 'BCBuilding')
    if found:
        # Catalog sizes are x (across), y (front to back), z in Blender. Never stretch; only shrink what would stick out of its place.
        s = cat.rows[found].get('size') or [size[0], size[1], size[2]]
        fit = min(1.0, (size[0] * 1.12) / max(0.01, s[0]), (size[1] * 1.15) / max(0.01, s[1])) if layer == 'interior' else 1.0
        fit = max(0.8, fit)
        if layer == 'interior':
            if found in ACROSS:
                yaw, fit = yaw + 90.0, 1.0
            fx, fy, low = MIDDLE.get(found, (0.0, 0.0, 0.0))
            a = math.radians(yaw)
            x, y, z = x - (math.cos(a) * fx - math.sin(a) * fy) * fit, y - (math.sin(a) * fx + math.cos(a) * fy) * fit, z - low * fit
        o.rows.append(dict(m='art:' + found, x=x, y=y, z=z, yaw=yaw, pitch=0.0, roll=0.0, s=(fit, fit, fit), c=collision, layer=layer, g=group, shadow=True))
        if found in LAMP_GLASS:
            o.rows[-1]['swap'] = {'window_lit': LAMP_GLASS[found]}
        return
    if layer == 'interior' and joinery(o, name, x, y, z, yaw, size, layer, collision):
        return
    w, d, h = size[:3]
    mat = 'glass' if 'glass' in name else 'galv' if METAL.search(name) else 'curtain' if re.search(r'bed|sofa|arm|cot|matt|rug|curtain|laundry|tent', name) else 'darkwood' if layer == 'interior' else 'rawwood'
    if name in ('campfire', 'tumbleweed', 'grain_heap', 'chat_pile', 'sawdust_heap', 'scrap_heap', 'dust_drift_wall'):
        mat = 'dirt'
    dz = -h if hang else 0
    if HUNG.search(name):
        # Hung things have their back at the point given.
        a = math.radians(yaw)
        x, y = x + math.cos(a) * d / 2, y + math.sin(a) * d / 2
    o.box(mat, 0, 0, 0, d, w, max(0.01, h), about=(x, y, z + dz + h / 2), yaw=yaw, c=collision, layer=layer, g=group)


DOOR_MODELS = dict(
    garage=['door_g1_carriage'], barn=['door_g1_slide'], dock=['door_g1_slide'], vault=['bank_vault_door'], cell=['cell_door.*', 'jail_door.*', 'door_d1_steel'], steel=['door_d1_steel'], back=['door_d1_plank', 'door_d1_four'],
    swing=['door_d1_half', 'door_d1_four'], wide=['door_d2_four'], hidden=['door_d1_plank'])


def door_rows(o, tint):
    """Doors as data for ABCBuildingDoor: the kit model and where it stands. Parts called door_* move, the rest is frame."""
    b, plan, cat, spec = o.b, o.b.plan, o.cat, o.b.spec
    use, wear = spec.get('use'), spec.get('wear', 0.3)
    home = use in ('home', 'house', 'safehouse', 'ranch', 'ruin', 'shed', 'camp')
    rows = []
    for i, d in enumerate(plan.doors):
        if d['kind'] == 'arch':
            continue
        out = 'out' in (d['a'], d['b'])
        kind = d['kind']
        if kind == 'front':
            names = ['door_d1_plank'] if wear > 0.7 else ['door_d1_five', 'door_d1_four'] if home else ['door_d1_shop']
        elif kind == 'double':
            names = ['door_d2_bronze'] if use in ('bank', 'courthouse') else ['door_d2_oak', 'door_d2_four'] if use in ('church', 'police', 'prison', 'armory', 'home') else ['door_d2_shop']
        elif kind == 'inner':
            names = ['door_d1_plank'] if wear > 0.75 else ['door_d1_office'] if use in ('office', 'bank', 'newspaper', 'police', 'hospital', 'courthouse') else ['door_d1_four', 'door_d1_five']
        else:
            names = DOOR_MODELS.get(kind, ['door_d1_four'])
        whole = d.get('whole')
        found = whole or cat.find('door ' + kind, *names, area=None)
        # The actor's own +X looks into room b; none = outdoors.
        if d['axis'] == 'y':
            yaw = 0.0
            behind = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cx < d['x']), None)
            ahead = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cx > d['x']), None)
        else:
            yaw = 90.0
            behind = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cy < d['y']), None)
            ahead = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cy > d['y']), None)
        x, y, z = d['x'], d['y'], d['z']
        model = None
        if out:
            bx, by, bz, byaw, piece = d['at']
            a = math.radians(byaw)
            socket = cat.sockets(piece, 'door') if piece else []
            px, py = (socket[0][1], socket[0][2]) if socket else (-0.105, 0.0)
            if d['side'] == 'f' and socket and whole:
                x, y = bx + math.cos(a) * px - math.sin(a) * py, by + math.sin(a) * px + math.cos(a) * py
                model = [whole, bx, by, bz, byaw]
            else:
                x, y = bx + math.cos(a) * px - math.sin(a) * py, by + math.sin(a) * px + math.cos(a) * py
                model = [found, x, y, z, byaw] if found else None
        elif found:
            # Frames are 16 cm deep, the partition 12: centred, facing the room people come from.
            deep = 0.06
            a = math.radians(yaw)
            model = [found, x + math.cos(a) * deep, y + math.sin(a) * deep, z, yaw]
        if kind == 'vault' and found:
            model = [found, d['x'] + (0.3 if d['axis'] == 'y' else 0.0), d['y'] + (0.3 if d['axis'] == 'x' else 0.0), z, yaw]
        size = cat.rows[found].get('size') if found else None
        fits = {'d1': (1.042, 2.2), 'd2': (1.667, 2.6), 'g1': (2.292, 2.4)}.get((cat.rows.get(found) or {}).get('fits'))
        scale = (1.0, 1.0, 1.0)
        if model and not whole and fits and not out:
            # Inner doors are narrower than the kit's outside ones.
            scale = (1.0, (d['w'] + 0.02) / fits[0], (d['h'] + 0.02) / fits[1])
        elif model and out and kind == 'double' and fits and d['h'] < 2.5 and d.get('at', (0,) * 5)[4] is None:
            scale = (1.0, 1.0, d['h'] / fits[1])
        lock = 3 if kind == 'vault' else 2 if kind in ('steel', 'cell') or use in ('bank', 'police', 'armory', 'prison', 'jeweler') and out else 1
        rows.append(dict(i=i, kind=kind, model=model, scale=scale, whole=bool(whole), x=x, y=y, z=z, yaw=yaw, w=d['w'], h=d['h'], a=behind.id if behind else None, b=ahead.id if ahead else None, lock=lock, locked=bool(d.get('locked')), outside=out, slides=kind in ('barn', 'dock') or (kind == 'garage' and not found),
                         tint=tint, size=size, swap=dict(glass='glass_shut' if b.spec.get('boarded') else 'glass_shop') if out and o.b.enter and kind in ('front', 'double') and not home else None))
    return rows


class Loose(Out):
    """Collects things that belong to no building."""

    def __init__(self, seed, cat):
        self.b, self.cat, self.rows, self.look = None, cat, [], {}
        self.rnd = lots_.seeded('loose', seed)


# Lumens and colour of the street lamps: a city with a power company of its own, and a town that saves.
STREET_LAMP = dict(dallas=(4600, 2850), joplin=(4000, 2800), kilgore=(3000, 2600), grapevine=(3000, 2650), gibsland=(2200, 2450), boise_city=(1500, 2250))


def outdoors(props, wires, cat, seed):
    """Yard props and street furniture, in world metres. Returns (pieces, lamps)."""
    try:
        from . import world_buildings_compile as compile_
        from . import world_buildings_town as town_
    except ImportError:
        import world_buildings_compile as compile_
        import world_buildings_town as town_
    o = Loose(seed, cat)
    lamps = []
    for p in props:
        size = compile_.YARD.get(p['n']) or town_.SIZES.get(p['n']) or town_.SMALL.get(p['n']) or (0.6, 0.6, 1.0)
        plant = p['n'] in town_.WEEDS or p['n'] in town_.FLOWERS or any(p['n'] in names for names in town_.WEEDS_OF.values())
        if (plant or p['n'] in compile_.UNDER) and p['n'] not in cat.rows:
            # A box is no weed, and a plate of boards no mud.
            continue
        if p['n'] in town_.MARKS:
            # Painted onto the ground: Builder.marks() in world_buildings.py.
            continue
        if p['n'] in town_.FLAT:
            if p['n'] in cat.rows:
                o.rows.append(dict(m='art:' + p['n'], x=p['x'], y=p['y'], z=p['z'], yaw=p['yaw'], pitch=0.0, roll=0.0, s=(1, 1, 1), c=None, layer='yard', g=None, shadow=False))
            continue
        if p['n'] == 'hitching_rail' and not cat.has('hitching_rail'):
            # Two posts and a pole, worn smooth: `size` runs along the kerb.
            t = math.radians(p['yaw'])
            for u in (-1.05, 1.05):
                o.box('rawwood', 0, 0, 0, 0.12, 0.12, 1.45, about=(p['x'] - math.sin(t) * u, p['y'] + math.cos(t) * u, p['z'] + 0.32), yaw=p['yaw'], layer='yard')
            o.box('rawwood', 0, 0, 0, 0.09, 2.5, 0.09, about=(p['x'], p['y'], p['z'] + 0.95), yaw=p['yaw'], layer='yard')
            continue
        if p['n'] == 'billboard' and cat.replaced:
            # bc/brands.py builds the boards with what is on them.
            continue
        thing(o, p['n'], p['x'], p['y'], p['z'], p['yaw'], (*size, 1), 'yard', 'glow' if 'lamp' in p['n'] or 'neon' in p['n'] else None, small=plant or p['n'] in ('laundry_line', 'string_lights', 'mailbox', 'campfire', 'mud_ground', 'mud_ruts', 'pipe_line', 'bucket', 'spittoon', 'log_firewood'))
        if p.get('pitch'):
            o.rows[-1]['pitch'] = p['pitch']
        a = math.radians(p['yaw'])
        if p['n'] == 'street_lamp':
            name = o.rows[-1]['m'].partition(':')[2]
            at = (cat.sockets(name, 'lamp') or cat.sockets(name, 'light')) if name in cat.rows else []
            fx, fy, fz = at[0][1:4] if at else (0.0, 0.0, 4.6)
            lamps.append(dict(x=p['x'] + math.cos(a) * fx - math.sin(a) * fy, y=p['y'] + math.sin(a) * fx + math.cos(a) * fy, z=p['z'] + fz, lm=STREET_LAMP.get(p.get('town'), (3000, 2650))[0], k=STREET_LAMP.get(p.get('town'), (3000, 2650))[1], r=17.0, sw='street'))
        elif p['n'] == 'gas_flare':
            lamps.append(dict(x=p['x'], y=p['y'], z=p['z'] + 7.9, lm=9000, k=1900, r=30.0, sw='street'))
        elif p['n'] == 'garden_lamp':
            lamps.append(dict(x=p['x'], y=p['y'], z=p['z'] + 2.4, lm=900, k=2650, r=9.0, sw='street'))
        elif p['n'] == 'string_lights':
            for i in (-3, 0, 3):
                lamps.append(dict(x=p['x'] - math.sin(a) * i, y=p['y'] + math.cos(a) * i, z=p['z'] + 3.0, lm=450, k=2500, r=8.0, sw='street'))
        elif p['n'] == 'campfire':
            lamps.append(dict(x=p['x'], y=p['y'], z=p['z'] + 0.5, lm=1400, k=1850, r=10.0, sw='street'))
    for w in wires:
        dx, dy, dz = w['x1'] - w['x'], w['y1'] - w['y'], w['z1'] - w['z']
        length = math.hypot(dx, dy)
        names = sorted((abs(float(n[5:]) - length), n) for n in cat.rows if re.fullmatch(r'wire_\d+', n))
        yaw = math.degrees(math.atan2(dy, dx))
        six = sorted((abs(float(n[10:]) - length), n) for n in cat.rows if re.fullmatch(r'wire_line_\d+', n)) if w.get('line') else ()
        if six:
            # From insulator to insulator: they stand 13 cm in front of the pole and 9 cm above its mark.
            name = six[0][1]
            o.kit(name, w['x'] + dx / length * 0.135, w['y'] + dy / length * 0.135, w['z'] + 0.095, yaw + 180, s=(length / float(name[10:]), 1, 1), c=None, layer='yard', pitch=-math.degrees(math.atan2(dz, length)))
        elif names:
            # The kit's wire runs along its +Y in Blender, which is backwards here.
            name = names[0][1]
            o.kit(name, w['x'], w['y'], w['z'], yaw + 180, s=(length / float(name[5:]), 1, 1), c=None, layer='yard', pitch=-math.degrees(math.atan2(dz, length)))
        else:
            for off in (-0.3, 0.0, 0.3):
                o.box('iron', 0, 0, 0, math.hypot(length, dz), 0.012, 0.012, about=(w['x'] + dx / 2 - dy / length * off, w['y'] + dy / 2 + dx / length * off, w['z'] + dz / 2 - 0.2), yaw=yaw, pitch=math.degrees(math.atan2(dz, length)), c=None, layer='yard')
    return o.rows, lamps


def coloured(b, rows):
    """The stone of one building in another colour. Boxes take one colour, models a table of slots."""
    colour = b.spec.get('stone')
    for r in rows if colour else ():
        if r['m'] == 'box':
            if r['mat'] == 'stone' and not r.get('tint'):
                r['tint'] = colour
        elif r['layer'] == 'shell':
            r['tint'] = dict(r.get('tint') or {}, stone=colour)
    return rows


def turrets(o):
    """Round towers at the corners, as the old red courthouse of Dallas has them."""
    hd, hw = o.b.plan.d / 2, o.b.plan.w / 2
    if o.b.spec.get('gable') in o.cat.rows:
        main = next((d for d in o.b.plan.doors if d.get('main')), None)
        o.rows.append(dict(m='art:' + o.b.spec['gable'], x=hd, y=main['y'] if main else 0.0, z=0.0, yaw=0.0, pitch=0.0, roll=0.0, s=(1, 1, 1), c=SOLID, layer='shell', g=None, shadow=True))
    if o.b.spec.get('turrets') and 'court_turret' in o.cat.rows:
        for x, y, yaw in ((hd, -hw, -45), (hd, hw, 45), (-hd, hw, 135), (-hd, -hw, -135)):
            o.rows.append(dict(m='art:court_turret', x=x - math.copysign(0.35, x), y=y - math.copysign(0.35, y), z=0.0, yaw=yaw, pitch=0.0, roll=0.0, s=(1, 1, 1), c=SOLID, layer='shell', g=None, shadow=True))


def assemble(b, cat):
    """All pieces of one building. Returns (pieces, doors)."""
    o = Out(b, cat)
    if b.spec.get('prefab'):
        name = cat.find('prefab ' + b.spec['prefab'], b.spec['prefab'] + '.*', 'privy.*', area=None)
        if name:
            o.rows.append(dict(m='art:' + name, x=0, y=0, z=0, yaw=0, pitch=0, roll=0, s=(1, 1, 1), c=SOLID, layer='shell', g=None, shadow=True))
            return o.rows, []
    tint, swap, thick, _ = shell(o)
    if b.enter:
        n = len(o.rows)
        inside(o, thick)
        for r in o.rows[n:]:
            # What nobody can bump into is only needed close by. Floors and partitions are loaded with the furniture but not hidden before it.
            r['layer'] = 'interior' if r['c'] is None else 'inner'
        for level in [f for f in b.plan.floors if f.rooms and f.rooms[0].kind == 'solid']:
            o.box('concrete', -b.plan.d / 2 + 0.3, -b.plan.w / 2 + 0.3, level.z - 0.25, b.plan.d / 2 - 0.3, b.plan.w / 2 - 0.3, level.z)
        furniture(o)
    else:
        for f in b.plan.floors:
            o.box('concrete', -b.plan.d / 2 + 0.3, -b.plan.w / 2 + 0.3, f.z - 0.2, b.plan.d / 2 - 0.3, b.plan.w / 2 - 0.3, f.z)
    aprons(o)
    roof(o, tint, swap, thick)
    front(o, tint, swap)
    turrets(o)
    show_windows(o)
    bodies(o)
    return coloured(b, o.rows), door_rows(o, tint)


# What stands in the show window, by trade: name, size (across, front to back, height). Beside the stacks of tins, which bc/brands.py puts in the middle of the pane.
SHOWN = dict(general=['bucket', 'lantern_barn', 'milk_can', 'cartons', 'scale_counter'], hardware=['bucket', 'lantern_barn', 'cartons', 'bucket'], feed=['milk_can', 'bucket', 'good_sack_flour', 'good_sack_flour'], bakery=['good_jar_candy', 'cartons', 'good_sack_flour', 'scale_counter'],
             butcher=['scale_counter', 'milk_can', 'good_sack_flour'], cafe=['good_jar_candy', 'coffee_grinder', 'milk_can'], parts=['good_bottle_oil', 'lantern_barn', 'cartons', 'bucket'], drugs=['good_jar_candy', 'cartons', 'scale_counter'], dry=['cartons', 'cartons', 'suitcase_up', 'cartons'],
             shoes=['cartons', 'cartons', 'cartons'], laundry=['cartons', 'bucket', 'good_box_soap'], barber=['good_bottle_tonic'], bar=['good_bottle_rye'])


def show_windows(o):
    """What one can enter must look open from across the street: clean panes, and right behind them goods before a pale board, which the daylight falls on. A closed shop has dusty panes and its blinds down."""
    b, plan, cat = o.b, o.b.plan, o.cat
    shut = bool(b.spec.get('boarded')) or not b.enter
    fronts = [r for r in o.rows if r['m'].startswith('kit:shop') and r['layer'] == 'shell']
    if not b.enter:
        return
    use = {'mercantile': 'general', 'shop': 'general', 'grocery': 'general', 'store': 'general', 'tailor': 'dry'}.get(b.spec.get('use'), b.spec.get('use'))
    # No window like the one beside it.
    shown, turn_ = list(SHOWN.get(use) or ()), 0
    lots_.seeded('shown', b.id).shuffle(shown)
    for r in fronts:
        r['swap'] = dict(r.get('swap') or {}, glass='glass_shut' if shut else 'glass_shop')
        if '_win_' not in r['m'] or abs(r['yaw']) > 1 or r['z'] > 0.1:
            continue
        x, y, top = r['x'], r['y'], min(2.75, 0.76 * plan.floor(0).h)
        if shut:
            o.box('curtain', x - 0.20, y - 1.08, 0.95, x - 0.19, y + 1.08, top, c=None, layer='shell', tint='4a4233')
            continue
        # The board behind the goods: one looks over it into the room.
        o.box('trim', x - 0.70, y - 1.10, 0.60, x - 0.68, y + 1.10, 1.22, c=None, layer='shell', tint='ddd3bb')
        rnd = lots_.seeded('window', b.id, round(y, 1))
        for i, at in enumerate((-0.90, 0.92)) if shown else ():
            if abs(y + at) > plan.w / 2 - 0.62:
                # The side wall is there.
                continue
            name = shown[turn_ % len(shown)]
            turn_ += 1
            n, turn = (name[:-3], 90.0) if name.endswith('_up') else (name, 0.0)
            size = {'cartons': (0.32, 0.18, 0.22)}.get(n) or (cat.rows.get(n) or {}).get('size')
            if not size:
                continue
            if n == 'cartons':
                for k in range(3):
                    thing(o, n, x - 0.44 - 0.02 * (k % 2), y + at, 0.62 + 0.22 * k, 6.0 * (k - 1), (*size, 0), 'interior', small=True)
            else:
                thing(o, n, x - 0.42, y + at, 0.62, turn + rnd.uniform(-12, 12), (*size, 0), 'interior', small=True)


def aprons(o):
    """Paved strips along the walls where the landscape is cut open for the stairs to a cellar: the cut goes by whole metres, the wall does not."""
    b = o.b
    hd, hw, wide = b.plan.d / 2, b.plan.w / 2, 1.5
    stone = 'fieldstone' if o.wall in ('clap', 'shack', 'sod', 'field') else 'concrete'
    # Just above the ground, below the pavement (17 cm) and below every floor.
    top = 0.03 - b.plinth
    for side, (lo, hi) in sorted(compile_.cellar_cuts(b)[1].items()):
        x0, y0, x1, y1 = {'f': (hd, lo, hd + wide, hi), 'b': (-hd - wide, lo, -hd, hi), 'l': (lo, -hw - wide, hi, -hw), 'r': (lo, hw, hi, hw + wide)}[side]
        o.box(stone, x0, y0, top - 0.3, x1, y1, top)


# Metres. Higher than this nobody reaches a cornice or a sign from the street.
REACH = 4.0
# The plain body of a closed house stands this far behind its real walls, so that near players always meet the real ones first.
HULL_INSET = 0.35


def bodies(o):
    """Decides which pieces are solid all the time. Every piece used to be, 411,000 bodies in Dallas (docs/unreal/performance.md).

    b='near': the body exists only while a player is near or aims at it (UBCBuildingSubsystem). Window panes, and all of a house nobody can enter.
    b='hull': one unseen box that stops people, cars and bullets at a closed house at any distance.
    Rows without b are solid as c says. Panes of kit windows are found by the builder: it makes them 'near' by itself."""
    b, plan = o.b, o.b.plan
    hd, hw = plan.d / 2, plan.w / 2
    for r in o.rows:
        name = r['m'].partition(':')[2]
        if name.startswith(('win_', 'factory_')):
            # The pane stops people; the frame round it is too thin to matter.
            r['c'] = None
        if r.get('c') is None or r['layer'] not in ('shell', 'inner') or r.get('g') == 'boards':
            continue
        beyond = abs(r['x']) > hd + 0.1 or abs(r['y']) > hw + 0.1
        if (r['c'] == 'BCGlass' and r['layer'] == 'shell') or (not b.enter and (not beyond or r['z'] > REACH)) or (beyond and r['z'] > REACH):
            r['b'] = 'near'
    if not b.enter and plan.top > 1.0:
        deep = 1.45 if any('recess' in r['m'] for r in o.rows) else HULL_INSET
        o.box('hull', -hd + HULL_INSET, -hw + HULL_INSET, -b.plinth - 0.3, hd - deep, hw - HULL_INSET, plan.top - 0.3, shadow=False)
        if o.rows[-1]['mat'] == 'hull':
            o.rows[-1]['b'] = 'hull'


if __name__ == '__main__':
    import world_buildings_compile as compile_
    import world_buildings_town as town_
    data = compile_.world()
    catalog = Catalog()
    total = sum(len(assemble(q, catalog)[0]) for q in data['buildings'])
    street, lines = town_.dress(data)
    extra, lit = outdoors(data['props'] + street, lines, catalog, 'all')
    print('%d buildings, %d pieces; %d outdoor things, %d outdoor lamps, %d spans of wire' % (len(data['buildings']), total, len(data['props']) + len(street), len(lit), len(lines)))
    print('kit and models used: %d of %d' % (len(catalog.used), len(catalog.rows)))
    print('made of boxes for now, most frequent first:')
    for role, count in sorted(catalog.missing.items(), key=lambda q: -q[1]):
        print('  %6d  %s' % (count, role))
