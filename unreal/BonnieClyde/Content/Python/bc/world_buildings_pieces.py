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
    from . import world_buildings_furnish as furnish_
    from . import world_buildings_lots as lots_
    from . import world_buildings_plan as plan_
except ImportError:
    import world_buildings_furnish as furnish_
    import world_buildings_lots as lots_
    import world_buildings_plan as plan_

ART = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'SourceArt'))
SOLID = 'BCBuilding'

PAINT = dict(white='ece7d9', white_old='d9d2bf', cream='e2d3a8', green_old='7f9078', blue_old='8a9aa3', yellow_old='cdb06a', brown='7a5a40', grey_bare='9a9184', red='8c3a2a', barn_red='7a2a20')
TRIMS = ['e4dcc8', 'd9d0b8', '4a5a46', '5a3a2c', 'cfc6ae', '3e4a52']
DOORS = ['3d4a3a', '5a2f22', '2f3b45', '6b4a2e', '7a2a20', '4a4038']
AWNINGS = ['5b6b4a', '7a3a2c', '3f5566', '8a6a3a', '6a6a5a']
WALLS_IN = dict(rich=['c9b98f', 'a8b09a', 'b99a80', 'd0c6a8'], plain=['d8ceb4', 'cfc7b0', 'b9c0ae', 'c8b48e'], poor=['a89a7c', '9a8f78'])


class Catalog:
    """What the artists have delivered: SourceArt/<area>/catalog.json."""

    def __init__(self, art=ART):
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

    def find(self, role, *patterns, area='buildings', pick=0):
        """The first pattern that matches gives the candidates; pick chooses among them. None is remembered as missing."""
        key = (role, patterns, area)
        if key not in self.memo:
            found = []
            for p in patterns:
                rx = re.compile(p)
                found = sorted(n for n, r in self.rows.items() if (area is None or r['area'] == area) and rx.fullmatch(n))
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

    def sockets(self, name, prefix):
        """Sockets of a piece in building axes: [(name, x, y, z, yaw)]. The catalog has Blender metres: front -Y, right -X."""
        row = self.rows.get(name) or {}
        out = []
        for n, p in sorted((row.get('sockets') or {}).items()):
            if n == prefix or n.startswith(prefix + '_'):
                p = p.get('pos', p) if isinstance(p, dict) else p
                yaw = -float(p[3]) if len(p) > 3 and not isinstance(p[3], (list, tuple)) else 0.0
                out.append((n, -float(p[1]), -float(p[0]), float(p[2]), yaw))
        return out


# Names the artists may have given to the things furnish.py and compile.py ask for. The name itself is always tried first.
ALIAS = {
    'counter_shop': ['counter_store', 'counter_wood', 'shop_counter', 'counter'], 'counter_glass': ['showcase', 'display_case', 'counter_showcase', 'glass_counter'], 'counter_lunch': ['lunch_counter', 'counter_diner'], 'shelf_goods': ['shelf_grocery', 'shelves_stocked.*', 'shelf_stocked.*', 'shelf_cans'],
    'shelf_dry': ['shelf_fabric', 'shelf_drygoods', 'shelf_cloth'], 'shelf_tools': ['shelf_hardware'], 'shelf_bottles': ['shelf_liquor', 'back_bar.*'], 'shelf_drugs': ['shelf_pharmacy', 'shelf_medicine', 'drug_shelf'], 'table_display': ['display_table'], 'barrel_goods': ['barrel_crackers', 'barrel'], 'sack_stack': ['sacks.*', 'feed_sacks', 'flour_sacks'],
    'rack_clothes': ['clothes_rack', 'garment_rack'], 'dress_form': ['mannequin.*'], 'mirror_tall': ['mirror_cheval', 'mirror_floor'], 'scale_counter': ['scale.*'], 'icebox_soda': ['soda_cooler', 'cooler_soda'], 'bar_counter': ['bar', 'bar_front', 'saloon_bar'], 'back_bar': ['bar_back', 'backbar'], 'bar_stool': ['stool_bar', 'stool'],
    'booth': ['booth_diner', 'booth_seat', 'cafe_booth'], 'table_round': ['table_cafe', 'table_saloon'], 'table_square': ['table_small', 'table_cafe', 'table_kitchen'], 'table_poker': ['poker_table'], 'jukebox_phonograph': ['phonograph.*', 'gramophone'], 'piano_upright': ['piano'], 'stove_kitchen': ['stove_cook', 'range', 'cookstove'],
    'stove_pot': ['stove_potbelly', 'potbelly_stove', 'stove_heating'], 'sink_kitchen': ['sink', 'kitchen_sink'], 'cupboard': ['hoosier.*', 'kitchen_cabinet', 'cabinet.*'], 'bed_double': ['bed_iron_double', 'bed'], 'bed_single': ['bed_iron', 'bed_iron_single', 'bed'], 'cot': ['cot_army', 'camp_cot'], 'bunk_double': ['bunk_bed', 'bunk'],
    'radio_cabinet': ['radio_console', 'radio_floor', 'radio.*'], 'chair_wood': ['chair_kitchen', 'chair_dining', 'chair.*'], 'chair_office': ['chair_swivel'], 'desk_plain': ['desk', 'desk_office', 'desk_clerk'], 'desk_front': ['reception_desk', 'hotel_desk', 'police_desk'], 'pew': ['church_pew', 'pew_.*'], 'cell_bunk': ['jail_bunk', 'cell_bed'],
    'hospital_bed': ['bed_hospital'], 'theatre_seats': ['theater_seats', 'theatre_seat.*', 'theater_seat.*'], 'lamp_table': ['table_lamp', 'lamp_desk'], 'lamp_oil': ['oil_lamp', 'lamp_kerosene'], 'lamp_oil_hanging': ['lamp_oil', 'oil_lamp', 'lantern'], 'lamp_floor': ['floor_lamp'], 'lamp_bulb_bare': ['bulb_bare', 'lamp_bare', 'lamp_bulb'],
    'lamp_pendant_enamel': ['lamp_enamel', 'lamp_pendant', 'pendant.*'], 'lamp_schoolhouse': ['schoolhouse_lamp', 'lamp_globe', 'lamp_pendant.*'], 'lamp_globe': ['globe_lamp', 'lamp_schoolhouse'], 'lamp_chandelier': ['chandelier.*'], 'lamp_warehouse': ['lamp_factory', 'lamp_enamel', 'lamp_pendant.*'], 'telephone_desk': ['telephone_candlestick', 'phone_candlestick', 'phone_desk', 'telephone'],
    'telephone_wall': ['phone_wall', 'telephone_wall.*'], 'boxing_ring': ['ring_boxing'], 'operating_table': ['surgery_table'], 'medicine_cabinet': ['cabinet_medicine'], 'printing_press': ['press_printing'], 'shelf_storage': ['shelf_wood', 'shelf_utility', 'shelf_garage'], 'crate_stack': ['crates_stack', 'crates', 'crate'], 'workbench': ['bench_work'],
    'tyre_stack': ['tire_stack', 'tires.*', 'tyres.*'], 'fuel_pump_visible': ['fuel_pump.*', 'gas_pump.*', 'pump_visible'], 'laundry_line': ['clothesline.*', 'washing_line'], 'street_lamp': ['lamp_street.*', 'streetlamp.*', 'lamp_post.*'], 'market_stall': ['stall_market.*', 'stall.*'], 'tent_wall': ['tent_army', 'tent.*'], 'tent_lean': ['lean_to', 'tent.*'],
    'water_trough': ['trough.*'], 'windmill': ['windpump', 'aermotor'], 'oil_derrick': ['derrick.*'], 'guard_tower': ['prison_tower', 'watchtower'], 'grave_marker': ['grave.*', 'tombstone.*', 'headstone.*'], 'fence_rail': ['fence_split.*', 'fence_farm', 'fence_wood.*'], 'picket_fence': ['fence_picket.*'], 'iron_fence': ['fence_iron.*'], 'prison_fence': ['fence_barbed.*', 'fence_prison.*'],
    'telegraph_pole': ['pole_telegraph.*', 'telephone_pole.*', 'utility_pole.*'], 'hydrant': ['fire_hydrant.*'], 'trash_can': ['ash_can', 'garbage_can', 'bin.*'], 'bench_wood': ['bench', 'bench_.*'], 'jalopy_camp': ['ford_model_t', 'jalopy.*'], 'car_wreck': ['wreck.*', 'ford_model_t'], 'car_wreck_stack': ['wreck_stack', 'car_wreck', 'ford_model_t'], 'wagon_old': ['horse_wagon', 'wagon.*'],
    'dead_tree': ['tree_dead.*'], 'biplane': ['biplane.*'], 'headframe': ['mine_headframe', 'headframe.*'], 'radio_mast': ['mast_radio'], 'water_tower_small': ['water_tower.*'], 'rowboat': ['boat_row', 'boat.*'], 'pirogue': ['boat.*', 'rowboat'], 'notice_board': ['relief_board', 'wanted_board'], 'billboard': ['billboard.*'], 'safe_small': ['safe'],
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
    hole = OPENING.get(use, 'blank')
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
FLOOR_OF = dict(banking='marble', public='marble', lobby='hextile', bath='hextile', wc='hextile', kitchen='lino', surgery='hextile', ward='lino', bathhouse='hextile', barber='hextile', garage='concrete', warehouse='concrete', work='concrete', cellar='concrete', tunnel='concrete', vault='concrete', cell='concrete', cellblock='concrete', guard='concrete', stable='dirt', barn='dirt',
                armoury='concrete', store='rawwood', storage='rawwood', still='dirt', hidden='concrete', waiting='hextile', court='oakfloor', teller='marble', press='concrete')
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
        # Joints between bricks and blocks.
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
            o.box('concrete' if floor in ('concrete', 'marble', 'hextile') else 'rawwood', a, c, z - plan_.SLAB + 0.03, e, f, z - 0.04)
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
                    o.box('darkwood', *((n0, u0, z + z0, n1, u1, z + z1) if axis == 'y' else (u0, n0, z + z0, u1, n1, z + z1)), c=None)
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


def roof(o, tint, swap, thick):
    b, plan, spec, cat = o.b, o.b.plan, o.b.spec, o.cat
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
        o.box('tar', -hd + 0.05, -hw + 0.05, top - 0.02, hd - 0.05, hw - 0.05, top + 0.06)
        style = {'cornice': 'corbel', 'cornice_grand': 'dentil', 'plain': 'plain', 'corbel': 'corbel', 'pediment': 'panel', 'crenel': 'panel'}.get(spec.get('parapet', 'plain'), 'plain')
        family = 'brick' if wall == 'brick' else 'stucco' if wall == 'stucco' else 'ashlar' if wall == 'stone' else None
        front_h = 1.2
        for side, u, half in plan_.bays(plan):
            x, y = along(plan, side, u)
            yaw = SIDE_YAW[side]
            name = None
            if family == 'brick':
                name = cat.find('brick parapet half', 'brick_parapet_plain_h') if half else cat.find('brick parapet ' + style, 'brick_parapet_%s' % (style if side == 'f' else 'plain'), 'brick_parapet_plain')
            elif family == 'stucco' and not half:
                name = cat.find('stucco parapet', 'stucco_parapet')
            elif family == 'ashlar' and not half:
                name = cat.find('ashlar parapet', 'ashlar_parapet.*', 'ashlar_balustrade.*')
            w = plan_.STEP if half else plan_.BAY
            if family:
                if name:
                    o.kit(name, x, y, top, yaw, swap=swap, tint=tint)
                else:
                    a, c = along(plan, side, u, -0.15)
                    dx, dy = (0.3, w) if side in 'fb' else (w, 0.3)
                    o.box(spec.get('brick') or 'brick_red' if family == 'brick' else FALLBACK.get(wall, 'stone'), a - dx / 2, c - dy / 2, top, a + dx / 2, c + dy / 2, top + 1.2, tint=tint.get('stucco') if family == 'stucco' else None)
                cope = cat.find('coping', 'coping_%s%s' % ('stone' if family == 'ashlar' or spec.get('grand') else 'clay', '_h' if half else ''))
                if cope:
                    o.kit(cope, x, y, top + 1.2, yaw, c=None)
                else:
                    a, c = along(plan, side, u, -0.15)
                    dx, dy = (0.38, w) if side in 'fb' else (w, 0.38)
                    o.box('stone' if family == 'ashlar' else 'terracotta', a - dx / 2, c - dy / 2, top + 1.2, a + dx / 2, c + dy / 2, top + 1.29, c=None)
                if side == 'f' and style in ('dentil', 'panel', 'corbel'):
                    cor = cat.find('cornice', 'cornice_%s.*' % ('grand' if style != 'corbel' else 'small'), 'cornice.*')
                    if cor and not half:
                        o.kit(cor, x, y, top, yaw, c=None, tint=tint)
            elif side == 'f' and spec.get('false_front'):
                front_h = 2.2
            else:
                a, c = along(plan, side, u, -thick / 2)
                dx, dy = (thick, w) if side in 'fb' else (w, thick)
                o.box(FALLBACK[wall], a - dx / 2, c - dy / 2, top, a + dx / 2, c + dy / 2, top + 0.45, tint=tint.get('siding'))
        if spec.get('false_front'):
            o.box(FALLBACK[wall], hd - 0.16, -hw, top, hd, hw, top + front_h, tint=tint.get('siding'))
            o.box('trim', hd - 0.2, -hw - 0.08, top + front_h, hd + 0.22, hw + 0.08, top + front_h + 0.12, c=None, tint=tint['trim'])
        roof_clutter(o, top + 0.06)
    elif kind == 'shed':
        rise = min(1.4, plan.d * 0.16)
        slope(o, spec, -hd - 0.35, hd + 0.35, -hw - 0.3, hw + 0.3, top + 0.02, top + rise, axis='x')
        for y in (-hw, hw - thick):
            wedge(o, FALLBACK[wall], tint, y, y + thick, -hd, hd, top, 0.02, rise, axis='x')
        o.box(FALLBACK[wall], hd - thick, -hw, top, hd, hw, top + rise - 0.05, tint=tint.get('siding'))
        if spec.get('false_front'):
            o.box(FALLBACK[wall], hd - 0.1, -hw, top, hd + 0.04, hw, top + rise + 1.3, tint=tint.get('siding'))
    else:
        # The ridge runs from the street to the back; the gable looks at the street.
        half = hw
        rise = half * 2 / 3
        over = 0.4
        for s in (-1, 1):
            tiles(o, spec, s, hd + over, half + over, top - over * 2 / 3, rise + over * 2 / 3, hip=kind == 'hip')
        o.box('galv' if wall in ('corr', 'shack') else 'trim', -hd - over if kind != 'hip' else -hd + min(half, hd - 0.4), -0.09, top + rise + 0.05, hd + over if kind != 'hip' else hd - min(half, hd - 0.4), 0.09, top + rise + 0.13, c=None, tint=tint['trim'])
        if kind != 'hip':
            for x, yaw in ((hd, 0), (-hd, 180)):
                gable = None
                if wall == 'clap':
                    gable = cat.find('clap gable', 'clap_gable_%03d' % int(plan.w * 10), 'clap_gable_075' if plan.w < 9 else 'clap_gable_100')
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
                        o.box(FALLBACK[wall] if wall != 'brick' else spec.get('brick', 'brick_red'), xx[0], -w, top + z0, xx[1], w, top + z1, tint=tint.get('siding') if wall == 'clap' else None)
        o.box('plaster' if wear < 0.7 else 'rawwood', -hd + thick, -hw + thick, top - 0.05, hd - thick, hw - thick, top, c=None)
    if spec.get('chimney') or (spec.get('use') in ('home', 'safehouse', 'house') and kind != 'flat' and wear < 0.95):
        pot = cat.find('chimney', 'chimney_brick.*', 'chimney.*')
        x, y = -hd * 0.35, (hw * 0.45) * rnd.choice([-1, 1])
        z = top + (hw * 2 / 3 * (1 - abs(y) / hw) if kind != 'flat' else 0) - 0.4
        if pot:
            o.kit(pot, x, y, z, rnd.choice([0, 90]), c=SOLID)
        else:
            o.box('brick_red', x - 0.3, y - 0.3, z, x + 0.3, y + 0.3, z + 2.3)
            o.box('brick_red', x - 0.36, y - 0.36, z + 2.1, x + 0.36, y + 0.36, z + 2.25, c=None)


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
    rows = 8 if hip else 1
    for i in range(rows):
        t0, t1 = i / rows, (i + 1) / rows
        y = s * half * (1 - (t0 + t1) / 2)
        z = z0 + rise * (t0 + t1) / 2
        cut = min(half, hd - 0.4) * t0 if hip else 0.0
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
            o.box(mat, 0, 0, 0, l2 / rows + 0.02, 2 * half * (1 - t0), 0.05, about=(x, 0, z0 + rise * (t0 + t1) / 2 + 0.05), pitch=-p2 * s)


def roof_clutter(o, z):
    plan, spec, cat, rnd = o.b.plan, o.b.spec, o.cat, o.rnd
    hd, hw = plan.d / 2 - 1.2, plan.w / 2 - 1.2
    if hd < 2 or hw < 1.5:
        return
    items = [('rooftop vent', ['roof_vent.*', 'vent_.*', 'rooftop_vent.*'], (0.5, 0.5, 0.9), 'galv'), ('rooftop hatch', ['roof_hatch.*', 'rooftop_hatch.*', 'bulkhead.*'], (1.1, 1.1, 0.7), 'galv'), ('skylight', ['skylight.*'], (2.0, 1.4, 0.5), 'glass'), ('chimney', ['chimney.*'], (0.6, 0.6, 1.8), 'brick_red'), ('rooftop vent', ['roof_vent.*', 'vent_.*'], (0.4, 0.4, 0.7), 'galv')]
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
        n = cat.find('rooftop tank', 'water_tank.*', 'rooftop_tank.*', 'roof_tank.*', area=None)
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
        n = cat.find('flag pole', 'flag_pole.*', 'flagpole.*', area=None)
        if n:
            o.kit(n, hd + 0.6, 0, z)
        else:
            o.box('metal_trim', hd + 0.56, -0.04, z, hd + 0.64, 0.04, z + 6.5, c=None)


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
        o.box('rawwood', hd, -hw, -0.12, x1, hw, -0.02)
        for i in range(int(plan.w / 2.5) + 1):
            y = -hw + 0.12 + (plan.w - 0.24) * i / max(1, int(plan.w / 2.5))
            o.box('fieldstone', x1 - 0.4, y - 0.18, -ph - 1.2, x1 - 0.05, y + 0.18, -0.12)
            if main and abs(y - main['y']) < 0.95:
                continue
            post = cat.find('porch post', 'porch_post.*', 'post_porch.*', 'porch_column.*', pick=0)
            if post:
                o.kit(post, x1 - 0.15, y, -0.02, tint=tint)
            else:
                o.box('trim', x1 - 0.21, y - 0.06, -0.02, x1 - 0.09, y + 0.06, first - 0.55, tint=tint['trim'])
        o.box('trim', x1 - 0.24, -hw, first - 0.55, x1 - 0.06, hw, first - 0.35, c=None, tint=tint['trim'])
        rise = 0.45
        length = math.hypot(p + 0.35, rise)
        o.box(cover_of(spec), 0, 0, 0, length, plan.w + 0.5, 0.06, about=(hd + (p + 0.35) / 2, 0, first - 0.3 + rise / 2 + 0.05), pitch=-math.degrees(math.atan2(rise, p + 0.35)))
        if ph >= 0.4 and main:
            for y0, y1 in ((-hw + 0.15, main['y'] - 0.8), (main['y'] + 0.8, hw - 0.15)):
                if y1 - y0 > 0.6:
                    o.box('trim', x1 - 0.18, y0, 0.78, x1 - 0.12, y1, 0.86, tint=tint['trim'])
                    for i in range(int((y1 - y0) / 0.16)):
                        o.box('trim', x1 - 0.165, y0 + 0.08 + i * 0.16, 0.02, x1 - 0.135, y0 + 0.11 + i * 0.16, 0.78, c=None, tint=tint['trim'])
    # Steps at every outside door.
    for d in plan.doors:
        if 'out' not in (d['a'], d['b']):
            continue
        side = d['side']
        n = int(math.ceil(ph / 0.19)) - 1
        wide = d['w'] / 2 + (0.35 if d['kind'] not in ('garage', 'barn', 'dock') else 0.0)
        out = p if side == 'f' else 0.0
        if d['kind'] in ('garage', 'barn', 'dock'):
            # A ramp for wheels.
            run = max(0.6, ph * 5)
            x, y = along(plan, side, d['y'] if side in 'fb' else d['x'], out + run / 2)
            o.box('concrete', 0, 0, 0, math.hypot(run, ph), d['w'] + 0.3, 0.12, about=(x, y, -ph / 2 - 0.05), yaw=SIDE_YAW[side], pitch=-math.degrees(math.atan2(ph, run)))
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
    if spec.get('awning') and first > 3.3:
        for bay in plan.bays:
            if bay['side'] == 'f' and bay['level'] == 0 and not bay['half']:
                n = cat.find('awning', 'awning_.*', 'awning')
                if n:
                    o.kit(n, hd, bay['u'], 3.0, tint=tint, c=None)
                else:
                    o.box('canvas', 0, 0, 0, 1.75, 2.5, 0.02, about=(hd + 0.8, bay['u'], 2.75), pitch=-28, c=None, tint=tint['canvas'])
                    o.box('canvas', hd + 1.56, bay['u'] - 1.25, 2.1, hd + 1.58, bay['u'] + 1.25, 2.36, c=None, tint=tint['canvas'])
    if spec.get('canopy'):
        # Filling station: a roof on two posts over the pumps.
        for y in (-hw + 0.3, hw - 0.3):
            o.box('trim', hd + 4.2, y - 0.12, -ph - 0.3, hd + 4.45, y + 0.12, 3.1, tint=tint['trim'])
        o.box('trim', hd - 0.1, -hw - 0.2, 3.1, hd + 4.9, hw + 0.2, 3.32, c=SOLID, tint=tint['trim'])
        o.box(cover_of(spec), hd - 0.1, -hw - 0.3, 3.32, hd + 5.0, hw + 0.3, 3.4)
    if spec.get('columns'):
        col = cat.find('column', 'column_.*', 'column', 'pillar_.*')
        height = first if not spec.get('grand') else min(plan.top, 2 * first)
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
            else:
                for a in (0, 45):
                    o.box('stone', hd + depth - 0.55, y - 0.24, 0, hd + depth - 0.07, y + 0.24, height, yaw=a)
        o.box('stone', hd, -hw + 0.3, height, hd + depth, hw - 0.3, height + 0.6)
        o.box('stone', hd, -hw + 0.3, -ph - 0.4, hd + depth, hw - 0.3, -0.01)
    sign(o, tint)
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
    if spec.get('steeple') or spec.get('cross'):
        z = plan.top + hw * 2 / 3 + (5.0 if spec.get('steeple') else 0.1)
        x = hd - 1.6 if spec.get('steeple') else hd
        o.box('trim', x - 0.04, -0.04, z, x + 0.04, 0.04, z + 1.1, c=None)
        o.box('trim', x - 0.04, -0.32, z + 0.68, x + 0.04, 0.32, z + 0.76, c=None)
    if spec.get('clock_tower'):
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


def sign(o, tint):
    b, plan, spec, cat, rnd = o.b, o.b.plan, o.b.spec, o.cat, o.rnd
    if not spec.get('sign'):
        return
    kind, text = spec['sign']
    hd, hw = plan.d / 2, plan.w / 2
    first = plan.floor(0).h
    p = spec.get('porch') or 0
    size = min(0.55, (plan.w - 0.8) / max(4, len(text)) / 0.68)
    wide = len(text) * size * 0.68
    z = first - 0.62 if first > 4 else first - 0.45
    if kind in ('blade_neon', 'neon'):
        # Hangs over the pavement; letters down both sides.
        n = len(text.replace(' ', ''))
        s = min(0.42, 3.4 / max(1, n) + 0.12)
        z0 = first + 0.3 if kind == 'blade_neon' and plan.top > first + 2 else first - 0.2
        if len(text) > 12 or kind == 'neon':
            words, s = text, min(0.5, (plan.w - 1.0) / len(text) / 0.68)
            o.box('iron', hd + p + 0.1, -len(words) * s * 0.36, z0, hd + p + 0.22, len(words) * s * 0.36, z0 + s * 1.7, c=None)
            o.rows.append(dict(m='text', text=words, x=hd + p + 0.235, y=0, z=z0 + s * 0.85, yaw=0.0, size=s, mat='neon_red' if rnd.random() < 0.6 else 'neon_blue', g='neon', layer='shell', c=None))
        else:
            y = hw - 0.9
            o.box('metal_trim', hd + 0.25, y - 0.09, z0, hd + 0.95, y + 0.09, z0 + (n + 0.4) * s * 1.15, c=None, tint='3a2420')
            for side, yaw in ((0.1, 90.0), (-0.1, -90.0)):
                for i, ch in enumerate(text.replace(' ', '')):
                    o.rows.append(dict(m='text', text=ch, x=hd + 0.6, y=y + side, z=z0 + (n - i - 0.3) * s * 1.15, yaw=yaw, size=s, mat='neon_red', g='neon', layer='shell', c=None))
        return
    if kind == 'carved':
        o.rows.append(dict(m='text', text=text, x=hd + 0.015 + (1.0 if spec.get('columns') and not p else p), y=0, z=(first if not spec.get('columns') else min(plan.top, 2 * first if spec.get('grand') else first)) + (0.3 if spec.get('columns') else -0.4), yaw=0.0, size=min(0.45, size), mat='stone_dark', g=None, layer='shell', c=None))
        return
    if kind == 'painted':
        top = plan.top
        z = top - 0.75 if spec.get('wall') in ('brick', 'corr') and top > first + 1 else top + 1.0 if spec.get('false_front') else z
        o.rows.append(dict(m='text', text=text, x=hd + (0.05 if spec.get('false_front') else 0.012), y=0, z=z, yaw=0.0, size=min(0.8, (plan.w - 1.0) / len(text) / 0.66), mat='sign_paint', g=None, layer='shell', c=None, tint=rnd.choice(['f0e8d0', 'e8dcc0', '2a2420']) if spec.get('wall') == 'brick' else '2a2420'))
        return
    board = cat.find('sign board', 'sign_board.*', 'signboard.*')
    x = hd + p + 0.02
    if board:
        bs = cat.rows[board].get('size') or [2.5, 0.08, 0.6]
        o.kit(board, x, 0, z - size * 0.8, s=(1, (wide + 0.6) / bs[0], size * 1.6 / bs[2]), tint=tint, c=None)
    else:
        o.box('trim', x, -wide / 2 - 0.3, z - size * 0.8, x + 0.05, wide / 2 + 0.3, z + size * 0.8, c=None, tint=rnd.choice(['2f3b2c', '3a2420', '23303c', 'e4dcc8']))
    o.rows.append(dict(m='text', text=text, x=x + 0.055, y=0, z=z, yaw=0.0, size=size, mat='sign_paint', g=None, layer='shell', c=None, tint='e0c078'))


def escape(o, side):
    plan, cat = o.b.plan, o.cat
    piece = cat.find('fire escape', 'fire_escape_(?!ladder).*', 'fire_escape.*')
    u = (plan.w / 2 - 2.6)
    for floor in plan.floors:
        if floor.level < 1:
            continue
        x, y = along(plan, side, u)
        yaw = SIDE_YAW[side]
        if piece:
            o.kit(piece, x, y, floor.z, yaw)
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
    for room in b.plan.rooms:
        for i in room.items:
            thing(o, i['n'], i['x'], i['y'], i['z'], i['r'], furnish_.ITEMS.get(i['n'], (0.35, 0.35, 0.4, 0)), 'interior', 'glow' if i['n'].startswith('lamp_') else None, small=not i.get('b'))
        # Things on hooks and tables have no collision; the rest does.
    for l in b.lights:
        if l.get('f'):
            thing(o, l['f'], l['x'], l['y'], l['z'], 0.0, (0.3, 0.3, 0.25, 0), 'interior', 'glow', small=True, hang=True)


HUNG = re.compile(r'picture|mirror_wall|clock_wall|calendar|map_wall|poster|wanted|telephone_wall|shelf_wall|key_rack|tool_board|tack_wall|cue_rack|newspapers|departures')


def thing(o, name, x, y, z, yaw, size, layer, group=None, small=False, hang=False):
    cat = o.cat
    found = cat.find('thing ' + name, re.escape(name), re.escape(name) + r'_[a-z0-9]+', *ALIAS.get(name, []), area=None, pick=o.rnd.randrange(4))
    collision = None if small else ('BCBuilding' if layer == 'interior' or size[2] > 1.2 else 'BCBuilding')
    if found:
        # Catalog sizes are x (across), y (front to back), z in Blender. Never stretch; only shrink what would stick out of its place.
        s = cat.rows[found].get('size') or [size[0], size[1], size[2]]
        fit = min(1.0, (size[0] * 1.12) / max(0.01, s[0]), (size[1] * 1.15) / max(0.01, s[1])) if layer == 'interior' else 1.0
        fit = max(0.8, fit)
        o.rows.append(dict(m='art:' + found, x=x, y=y, z=z, yaw=yaw, pitch=0.0, roll=0.0, s=(fit, fit, fit), c=collision, layer=layer, g=group, shadow=True))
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


def door_rows(o, outside, tint):
    """Doors as data for ABCBuildingDoor: which kit door, where its hinge is."""
    b, plan, cat = o.b, o.b.plan, o.cat
    rows = []
    for i, d in enumerate(plan.doors):
        if d['kind'] == 'arch':
            continue
        code = DOOR_CODE.get(d['kind'], 'd1')
        out = 'out' in (d['a'], d['b'])
        slides = d['kind'] in ('garage', 'barn', 'dock')
        role = 'door ' + d['kind']
        patterns = {'garage': ['garage_doors?.*', 'door_g1.*', 'door_garage.*'], 'barn': ['barn_doors?.*', 'door_barn.*', 'door_g1.*', 'garage_doors?.*'], 'dock': ['door_dock.*', 'door_warehouse.*', 'door_g1.*', 'garage_doors?.*'], 'double': ['door_d2.*', 'door_double.*'], 'vault': ['bank_vault_door'], 'cell': ['cell_door.*', 'door_cell.*', 'jail_door.*'],
                    'steel': ['door_steel.*', 'door_d1_steel.*'], 'front': ['door_shop.*', 'door_d1_glass.*', 'door_d1.*', 'door_front.*'] if b.spec.get('use') not in ('home', 'house', 'safehouse') else ['door_house.*', 'door_d1.*', 'door_front.*'], 'back': ['door_d1_plank.*', 'door_back.*', 'door_d1.*'], 'swing': ['door_swing.*', 'door_d1.*'],
                    'wide': ['door_d2.*', 'door_double.*'], 'hidden': ['door_hidden.*', 'door_int.*', 'door_d1.*']}.get(d['kind'], ['door_int.*', 'door_interior.*', 'door_panel.*', 'door_d1.*'])
        found = cat.find(role, *patterns, area=None, pick=0)
        # Its own +X looks into room b, or out of the building.
        if d['axis'] == 'y':
            yaw = 0.0
            behind = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cx < d['x']), None)
            ahead = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cx > d['x']), None)
        else:
            yaw = 90.0
            behind = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cy < d['y']), None)
            ahead = next((r for r in plan.rooms if r.id in (d['a'], d['b']) and r.cy > d['y']), None)
        x, y = d['x'], d['y']
        if out:
            # In the plane of the kit's door socket, 10 cm behind the outside face.
            nx, ny = {'f': (1, 0), 'b': (-1, 0), 'l': (0, -1), 'r': (0, 1)}[d['side']]
            x, y = x - nx * 0.105, y - ny * 0.105
        lock = 3 if d['kind'] == 'vault' else 2 if d['kind'] in ('steel', 'cell') or b.spec.get('use') in ('bank', 'police', 'armory', 'prison', 'jeweler') and out else 1
        rows.append(dict(i=i, kind=d['kind'], code=code, name=found, x=x, y=y, z=d['z'], yaw=yaw, w=d['w'], h=d['h'], a=behind.id if behind else None, b=ahead.id if ahead else None, lock=lock, locked=bool(d.get('locked')), outside=out, slides=slides, face=SIDE_YAW[d['side']] - yaw if out else 0.0, tint=tint))
    return rows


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
        inside(o, thick)
        for level in [f for f in b.plan.floors if f.rooms and f.rooms[0].kind == 'solid']:
            o.box('concrete', -b.plan.d / 2 + 0.3, -b.plan.w / 2 + 0.3, level.z - 0.25, b.plan.d / 2 - 0.3, b.plan.w / 2 - 0.3, level.z)
        furniture(o)
    else:
        for f in b.plan.floors:
            o.box('concrete', -b.plan.d / 2 + 0.3, -b.plan.w / 2 + 0.3, f.z - 0.2, b.plan.d / 2 - 0.3, b.plan.w / 2 - 0.3, f.z)
    roof(o, tint, swap, thick)
    front(o, tint, swap)
    return o.rows, door_rows(o, True, tint)
