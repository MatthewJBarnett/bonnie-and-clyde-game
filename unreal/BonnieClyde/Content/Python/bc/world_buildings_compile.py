"""Lots + designs -> every building of the world, solved, furnished and placed. Pure Python, the same result everywhere.

World positions here are Unreal axes in METRES (x north, y east, z up); the JSON files written from it are in centimetres.
"""
import array
import itertools
import math
import os
import struct
import sys
import zlib

try:
    from . import world_buildings_design as design_
    from . import world_buildings_furnish as furnish_
    from . import world_buildings_lots as lots_
    from . import world_buildings_plan as plan_
except ImportError:  # run outside the package
    import world_buildings_design as design_
    import world_buildings_furnish as furnish_
    import world_buildings_lots as lots_
    import world_buildings_plan as plan_

ALLEY = 2.5  # what a party building gives up when a back yard has no way out
CITY = {'dallas'}

# Things that stand outside: width (across), depth (along its front), height. Names of SourceArt/props where they exist.
YARD = {
    'fuel_pump_visible': (0.6, 0.6, 2.9), 'oil_can_rack': (0.9, 0.4, 1.1), 'air_hose': (0.4, 0.4, 1.3), 'oil_drum': (0.6, 0.6, 0.9), 'tyre_stack': (0.75, 0.75, 0.9), 'washtub_yard': (0.9, 0.9, 0.9), 'laundry_line': (5.0, 0.3, 2.0), 'bench_wood': (1.7, 0.55, 0.9),
    'chicken_coop': (2.0, 1.4, 1.5), 'picket_fence': (2.5, 0.1, 1.0), 'fence_rail': (2.5, 0.15, 1.2), 'iron_fence': (3.0, 0.1, 1.6), 'gate_post': (0.6, 0.6, 2.2), 'mailbox': (0.3, 0.3, 1.2), 'porch_swing': (1.5, 0.7, 1.2), 'fountain': (3.0, 3.0, 2.0), 'garden_bench': (1.6, 0.6, 0.9),
    'hedge': (5.0, 0.9, 1.3), 'garden_lamp': (0.35, 0.35, 2.6), 'tent_wall': (3.2, 3.8, 2.4), 'tent_lean': (2.8, 2.4, 1.8), 'jalopy_camp': (2.4, 5.0, 2.2), 'campfire': (1.1, 1.1, 0.4), 'rowboat': (1.4, 3.8, 0.7), 'pirogue': (1.0, 4.4, 0.5), 'fishing_rack': (1.6, 0.5, 1.6), 'car_wreck': (1.8, 4.2, 1.6),
    'car_wreck_stack': (2.0, 4.4, 3.2), 'scrap_heap': (4.0, 3.0, 1.8), 'crane_hand': (2.0, 2.0, 4.5), 'retaining_wall': (10.0, 0.5, 2.0), 'trash_can': (0.55, 0.55, 0.8), 'windmill': (2.6, 2.6, 11.0), 'water_trough': (2.2, 0.8, 0.6), 'wagon_old': (1.8, 3.6, 1.8), 'wood_pile': (2.2, 0.9, 1.2),
    'dust_drift_wall': (6.0, 1.6, 1.1), 'plough_buried': (1.5, 1.0, 0.7), 'fence_buried': (2.5, 0.3, 0.6), 'neon_sign_post': (1.2, 0.5, 5.5), 'biplane': (9.4, 7.0, 3.0), 'windsock': (0.5, 0.5, 7.0), 'beacon_tower': (3.0, 3.0, 15.0), 'prison_fence': (5.6, 0.2, 3.6), 'guard_tower': (3.0, 3.0, 9.0),
    'prison_gate': (5.5, 0.4, 3.8), 'bell_post': (0.8, 0.8, 3.0), 'water_tower_small': (4.0, 4.0, 12.0), 'dog_pen': (4.0, 3.0, 2.0), 'truck_scale': (3.0, 5.0, 0.15), 'grain_heap': (5.0, 5.0, 2.0), 'silo_steel': (5.0, 5.0, 9.0), 'headframe': (6.0, 8.0, 18.0), 'chat_pile': (14.0, 14.0, 9.0), 'mine_cart': (1.0, 1.6, 1.2),
    'rail_narrow': (0.8, 12.0, 0.1), 'timber_stack': (4.0, 1.6, 1.4), 'crate_stack': (1.5, 1.0, 1.5), 'crate': (0.9, 0.7, 0.65), 'barrel': (0.62, 0.62, 0.9), 'oil_derrick': (6.5, 6.5, 24.0), 'pump_jack': (1.6, 5.0, 4.0), 'oil_tank_wood': (5.0, 5.0, 3.6), 'pipe_stack': (1.6, 6.0, 1.0), 'mud_pit': (5.0, 4.0, 0.2),
    'boiler_steam': (1.6, 4.0, 3.2), 'gas_flare': (0.6, 0.6, 7.0), 'tent_pup': (2.1, 3.9, 1.3), 'burnt_house': (8.6, 7.4, 5.2), 'brush_arbor': (8.0, 10.4, 3.1), 'tent_leanto': (3.6, 3.5, 2.0), 'log_firewood': (1.2, 0.5, 0.6), 'chair_ladder': (0.5, 0.5, 1.0), 'bed_iron': (1.5, 2.1, 1.2), 'farm_wagon': (1.8, 6.0, 1.8), 'walking_plow': (0.7, 2.4, 0.9), 'sign_foreclosure': (1.1, 0.2, 1.9), 'sign_produce': (1.6, 0.2, 1.6), 'hay_bale': (1.2, 0.7, 0.6), 'milk_can': (0.45, 0.45, 0.65), 'stock_tank': (2.8, 2.8, 0.65), 'sandwich_board': (0.7, 0.5, 1.1),
    'market_stall_b': (2.7, 1.7, 2.5), 'scarecrow': (1.8, 0.5, 1.9), 'caboose': (3.0, 10.8, 4.5), 'prison_tower': (6.0, 6.0, 12.9), 'grave_wood': (1.0, 2.3, 1.0), 'grave_cross': (1.0, 2.4, 1.3), 'feed_trough': (1.8, 0.6, 0.5), 'tree_dead_oak': (1.0, 1.0, 8.9), 'wheelbarrow': (0.7, 1.7, 0.7), 'hand_pump': (1.0, 1.0, 1.3), 'stump_cut': (1.7, 1.7, 0.7), 'mud_ground': (12.0, 15.0, 0.1), 'mud_ruts': (3.2, 10.0, 0.1), 'truck_oil': (2.3, 6.8, 2.7), 'pipe_line': (0.6, 10.0, 0.15), 'track_open': (2.8, 10.0, 0.4), 'bumper_post': (2.5, 2.4, 2.0), 'boxcar': (3.0, 13.7, 4.4), 'baggage_cart': (1.4, 3.3, 1.7), 'crossbuck': (1.2, 0.3, 3.6), 'semaphore': (1.7, 0.9, 7.9), 'switch_stand': (0.8, 0.8, 2.4), 'cotton_bale': (1.4, 0.8, 0.8), 'dock_pier': (3.0, 9.0, 0.6), 'mooring_post': (0.35, 0.35, 1.1), 'net_rack': (2.4, 0.5, 1.8), 'hitching_rail': (2.4, 0.2, 1.1), 'grave_marker': (0.6, 0.2, 0.9), 'dead_tree': (1.0, 1.0, 7.0), 'well': (1.5, 1.5, 2.4),
    'tumbleweed': (0.7, 0.7, 0.6), 'ranch_gate': (6.0, 0.4, 4.6), 'water_tank_stock': (3.0, 3.0, 0.8), 'corral_panel': (3.6, 0.2, 1.6), 'cattle_chute': (1.2, 3.2, 1.8), 'log_pile': (6.0, 3.2, 2.4), 'sawdust_heap': (6.0, 6.0, 3.2), 'burner_teepee': (6.0, 6.0, 11.0), 'kiln_rotary': (3.4, 14.0, 5.5), 'smokestack': (2.6, 2.6, 28.0),
    'silo_concrete': (6.5, 6.5, 18.0), 'sack_stack': (1.1, 0.8, 0.7), 'crane_derrick': (3.0, 3.0, 12.0), 'stone_blocks': (3.0, 2.0, 1.4), 'conveyor': (1.2, 8.0, 3.0), 'ferris_wheel': (4.0, 13.0, 15.0), 'carousel': (9.0, 9.0, 5.0), 'market_stall': (2.5, 1.5, 2.3), 'flag_pole': (0.3, 0.3, 9.0), 'ticket_booth': (1.4, 1.4, 2.6),
    'radio_mast': (3.0, 3.0, 60.0), 'guy_anchor': (0.6, 0.6, 0.5), 'water_barrel': (0.7, 0.7, 1.0), 'soup_table': (2.4, 0.9, 0.8), 'tent_revival': (18.0, 24.0, 7.0), 'banner_post': (5.0, 0.3, 4.0), 'picnic_table': (1.8, 1.6, 0.8), 'swing_frame': (3.5, 1.6, 2.6), 'merry_go_round': (2.6, 2.6, 1.0), 'log_bench': (2.0, 0.5, 0.5),
    'dance_platform': (12.0, 11.0, 0.5), 'string_lights': (10.0, 0.1, 3.2), 'dog_house': (0.9, 1.2, 0.9), 'mash_barrels': (1.4, 0.7, 1.0), 'jug_row': (0.9, 0.25, 0.3), 'cotton_wagon': (2.2, 4.4, 2.4), 'mule_post': (0.4, 0.4, 1.3), 'suction_pipe': (0.8, 0.8, 5.0), 'hide_frame': (1.4, 0.3, 1.7), 'trap_rack': (1.4, 0.4, 1.5),
    'icebox_yard': (1.2, 0.7, 1.0), 'state_line_sign': (1.6, 0.2, 2.6), 'lantern_post': (0.2, 0.2, 2.0), 'barbecue_pit': (1.8, 1.0, 1.1), 'billboard': (7.6, 0.8, 5.4), 'street_lamp': (0.5, 0.5, 5.0), 'notice_board': (1.6, 0.3, 2.2), 'saw_table': (3.0, 1.4, 1.1), 'mine_shaft_collar': (3.0, 3.0, 3.5), 'trunk': (0.95, 0.55, 0.6), 'hand_truck': (0.5, 0.5, 1.3),
}
FLAT = {'truck_scale', 'rail_narrow', 'mud_pit', 'dance_platform', 'string_lights', 'laundry_line', 'dust_drift_wall', 'porch_swing', 'banner_post', 'dock_pier', 'tent_revival', 'corral_panel', 'mud_ground', 'mud_ruts', 'pipe_line', 'track_open'}
# What other things stand on.
UNDER = {'mud_ground', 'mud_ruts', 'pipe_line', 'track_open'}
# What lies along the slope: length, and how high its zero (the top of the rail) is above the ground.
ALONG = {'track_open': (10.0, 0.28), 'bumper_post': (2.4, 0.28), 'boxcar': (13.7, 0.28), 'pipe_line': (10.0, 0.0), 'mud_ruts': (10.0, 0.0)}
_ground = []


def lie_ground():
    if not _ground:
        _ground.append(Ground())
    return _ground[0].raw is not None


def lie(p):
    """Rails and pipes follow the ground instead of the height of their lot."""
    if lie_ground():
        length, up = ALONG[p['n']]
        dx, dy = rot(length / 2, 0, p['yaw'])
        a, b = _ground[0].at(p['x'] + dx, p['y'] + dy), _ground[0].at(p['x'] - dx, p['y'] - dy)
        p.update(z=max((a + b) / 2, _ground[0].at(p['x'], p['y'])) + up, pitch=math.degrees(math.atan2(a - b, length)))
    return p
# Outdoor things people use. The marker stands `out` metres in front.
YARD_USE = {'bench_wood': ('seat', 0.0, 'idle'), 'garden_bench': ('seat', 0.0, 'idle'), 'porch_swing': ('seat', 0.0, 'home'), 'log_bench': ('seat', 0.0, 'idle'), 'fuel_pump_visible': ('fuel', 1.6, 'pump'), 'washtub_yard': ('work', 0.8, 'home'), 'campfire': ('stand', 1.1, 'camp'), 'soup_table': ('work', 0.8, 'cook'), 'market_stall': ('counter', 1.4, 'vendor'),
            'wood_pile': ('work', 0.9, 'home'), 'well': ('work', 1.1, 'home'), 'ticket_booth': ('counter', 1.0, 'clerk'), 'picnic_table': ('seat', 0.4, 'idle'), 'dog_house': ('animal', 1.0, 'dog'), 'dog_pen': ('animal', 2.0, 'bloodhound'), 'guard_tower': ('guard', 0.0, 'prison_guard'), 'hitching_rail': ('animal', 1.0, 'horse'), 'mailbox': ('loot', 0.5, 'mail')}


def rot(x, y, yaw):
    a = math.radians(yaw)
    return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)


def quad(x, y, w, d, yaw, grow=0.0):
    out = []
    for a, b in ((1, -1), (1, 1), (-1, 1), (-1, -1)):
        dx, dy = rot(a * (d / 2 + grow), b * (w / 2 + grow), yaw)
        out.append((x + dx, y + dy))
    return out


def normal(lot):
    """The generator's lots and the built-in ones, in one form: x, y, z, yaw in Unreal axes, metres."""
    if 'yaw' in lot:
        return lot
    return dict(lot, x=-lot['z'], y=lot['x'], z=lot.get('ground', 0.0), yaw=(180.0 - math.degrees(lot['h'])) % 360.0)


class Building:
    """One solved building with its place in the world."""

    def __init__(self, bid, lot, spec, x, y, yaw, loc=None):
        self.id, self.lot, self.spec, self.loc = bid, lot, spec, loc
        self.x, self.y, self.z, self.yaw = x, y, lot['z'], yaw
        self.w, self.d = plan_.snap(spec['w']), plan_.snap(spec['d'])
        self.enter = spec.get('enter', True)
        self.plinth = spec.get('plinth', 0.12)
        self.plan, self.markers, self.lights, self.removed, self.flaws = None, [], [], [], []

    def quad(self, grow=0.0, porch=True):
        p = (self.spec.get('porch') or 0) if porch else 0
        dx, dy = rot(p / 2, 0, self.yaw)
        return quad(self.x + dx, self.y + dy, self.w, self.d + p, self.yaw, grow)

    def world(self, x, y):
        dx, dy = rot(x, y, self.yaw)
        return self.x + dx, self.y + dy

    @property
    def height(self):
        return self.plan.top + self.plinth


def place(lot, enter):
    """All buildings and yard props of one lot, not solved yet."""
    site = design_.design(lot, enter)
    if site is None:
        return [], []
    out = []
    for part, x, y, yaw, spec in site['parts']:
        dx, dy = rot(x, y, lot['yaw'])
        if lot['town'] == 'grapevine' and spec.get('hours') and spec.get('use') not in ('bank', 'train_station') and not spec.get('boarded'):
            # The first town: a new game begins at nine, and at six in the evening, thirteen minutes later, every second door was shut.
            spec = dict(spec, hours=(min(6, spec['hours'][0]), max(22, spec['hours'][1])))
        out.append(Building(lot['id'] + ('.' + part if part else ''), lot, spec, lot['x'] + dx, lot['y'] + dy, (lot['yaw'] + yaw) % 360, lot['loc'] if not part else None))
    yard = []
    for i, (name, x, y, yaw) in enumerate(site.get('yard', ())):
        dx, dy = rot(x, y, lot['yaw'])
        yard.append(dict(n=name, lot=lot['id'], x=lot['x'] + dx, y=lot['y'] + dy, z=lot['z'], yaw=(lot['yaw'] + yaw) % 360, hand=bool(lot['loc'])))
        if name in ALONG:
            lie(yard[-1])
        elif lot['id'] in lots_.SITES and lie_ground():
            # Nobody has levelled the ground of these: each thing stands on its own spot.
            yard[-1]['z'] = _ground[0].at(yard[-1]['x'], yard[-1]['y'])
    return out, yard


def inside(poly, x, y):
    sign = 0
    for i in range(4):
        ax, ay = poly[i]
        bx, by = poly[(i + 1) % 4]
        c = (bx - ax) * (y - ay) - (by - ay) * (x - ax)
        if abs(c) > 1e-9:
            if sign and (c > 0) != (sign > 0):
                return False
            sign = 1 if c > 0 else -1
    return True


class Raster:
    """One-metre map of what is walkable outdoors around a town."""

    def __init__(self, x0, y0, x1, y1):
        self.x0, self.y0 = int(math.floor(x0)), int(math.floor(y0))
        self.nx, self.ny = int(math.ceil(x1)) - self.x0 + 1, int(math.ceil(y1)) - self.y0 + 1
        self.solid = bytearray(self.nx * self.ny)

    def fill(self, poly, value=1, grid=None):
        grid = self.solid if grid is None else grid
        xs, ys = [p[0] for p in poly], [p[1] for p in poly]
        for i in range(max(0, int(min(xs)) - self.x0 - 1), min(self.nx, int(max(xs)) - self.x0 + 2)):
            for j in range(max(0, int(min(ys)) - self.y0 - 1), min(self.ny, int(max(ys)) - self.y0 + 2)):
                if inside(poly, self.x0 + i + 0.5, self.y0 + j + 0.5):
                    grid[i * self.ny + j] = value

    def cell(self, x, y):
        i, j = int(math.floor(x)) - self.x0, int(math.floor(y)) - self.y0
        return i * self.ny + j if 0 <= i < self.nx and 0 <= j < self.ny else None

    def flood(self, seeds, mark, grid):
        ny, size, solid = self.ny, self.nx * self.ny, self.solid
        stack = [s for s in seeds if s is not None and not solid[s] and not grid[s]]
        for s in stack:
            grid[s] = mark
        while stack:
            c = stack.pop()
            j = c % ny
            for n in (c + ny, c - ny, c + 1 if j < ny - 1 else -1, c - 1 if j else -1):
                if 0 <= n < size and not solid[n] and not grid[n]:
                    grid[n] = mark
                    stack.append(n)


def rear_points(b):
    """Where the outside doors of a building open to, a metre in front of each."""
    out = []
    for d in b.plan.doors:
        if 'out' in (d['a'], d['b']):
            nx, ny = {'f': (1, 0), 'b': (-1, 0), 'l': (0, -1), 'r': (0, 1)}[d['side']]
            out.append(b.world(d['x'] + nx * 1.1, d['y'] + ny * 1.1))
    return out


def solve(b, others=()):
    """Rooms, doors and windows; blank walls where a neighbour stands close."""
    spec = b.spec
    if not b.enter:
        entry = spec.get('entry') or {}
        entry = [entry] if isinstance(entry, dict) else entry
        spec = dict(spec, floors=[(h, 'solid') for h, _ in spec['floors']], cellar=None, doors=[], arches=[], entry=[{k: v for k, v in dict(e, locked=True).items() if k != 'room'} for e in entry], back=False)
    sides = 'f'
    for side, n, u in (('b', (-b.d / 2 - 1.2, 0), (0, 1)), ('l', (0, -b.w / 2 - 1.2), (1, 0)), ('r', (0, b.w / 2 + 1.2), (1, 0))):
        length = (b.w if side == 'b' else b.d) / 2 - 1
        points = [b.world(n[0] + u[0] * t * length, n[1] + u[1] * t * length) for t in (-1, -0.5, 0, 0.5, 1)]
        if not any(inside(q, *p) for q in others for p in points):
            sides += side
    b.sides = sides
    spec = dict(spec, open_sides=sides)
    if 'b' not in sides:
        spec['back'] = False
    b.plan = plan_.solve(spec)
    return b


# Towns whose rooms get a second look, trade by trade: world_buildings_furnish.better.
SECOND_LOOK = {'grapevine'}
USE = {'mercantile': 'general', 'shop': 'general', 'grocery': 'general', 'tailor': 'dry'}


def furnish(b):
    if b.spec.get('boarded') and b.lot['town']:
        # Boards before the windows, and the door is locked. Whoever wants to go in picks the lock or kicks the door.
        for d in b.plan.doors:
            if 'out' in (d['a'], d['b']):
                d['locked'] = True
    if not b.enter:
        return
    rnd = lots_.seeded('furnish', b.id)
    keep = []
    for room in b.plan.rooms:
        if room.kind == 'solid':
            continue
        marks, lights, gone, flaws = furnish_.furnish(b.plan, room, rnd, b.spec.get('power', True), b.spec.get('wear', 0.3),
                                                    USE.get(b.spec.get('use'), b.spec.get('use')), b.spec.get('name'), lots_.seeded('better', b.id, room.id) if b.lot['town'] in SECOND_LOOK else None)
        for m in marks:
            m['id'] = '%s_%d' % (m['t'], sum(k['t'] == m['t'] for k in keep) + 1)
            keep.append(m)
        if b.spec.get('boarded'):
            for l in lights:
                l['dark'] = True
        b.lights += lights
        b.removed += [(room.id, g) for g in gone]
        b.flaws += [(room.id, f) for f in flaws]
    b.markers = keep


def world(progress=None):
    """Everything: (buildings, yard props, lots, plan). Raises nothing; problems are found by world_buildings_check."""
    source = lots_.load()
    lots = [normal(l) for l in source['lots']]
    buildings, yards, errors = {}, {}, []

    # Which ordinary buildings of the city can be entered: a share per district, and at least one per street front.
    fronts, enter = {}, {}
    for lot in lots:
        if lot['loc'] or lot['town'] not in CITY:
            enter[lot['id']] = True
            continue
        style = design_.DISTRICTS.get(lot['district'], design_.DISTRICTS['residential'])
        share = 0.0 if lot['district'] == 'swiss_avenue' else style['enter']
        enter[lot['id']] = lots_.seeded('enter', lot['id']).random() < share
        key = lot.get('edge') or (round(lot['yaw']), round((lot['x'] if round(lot['yaw'] / 90) % 2 == 0 else lot['y']) / 14), int((lot['y'] if round(lot['yaw'] / 90) % 2 == 0 else lot['x']) // 110))
        fronts.setdefault(key, []).append(lot)
    for group in fronts.values():
        if group and not any(enter[l['id']] for l in group):
            best = max(group, key=lambda l: (min(l['w'], 14) * min(l['d'], 20), l['id']))
            enter[best['id']] = True
    enter.update((l, True) for l in lots_.OPENED if l in enter)

    def redo(lot):
        try:
            buildings[lot['id']], yards[lot['id']] = place(lot, enter[lot['id']])
        except (plan_.PlanError, KeyError, ValueError) as e:
            errors.append('%s: %s' % (lot['id'], e))
            buildings[lot['id']], yards[lot['id']] = [], []

    for lot in lots:
        redo(lot)

    def quads_near(b, cells):
        cx, cy = int(b.x // 40), int(b.y // 40)
        return [o.quad() for i in (-1, 0, 1) for j in (-1, 0, 1) for o in cells.get((cx + i, cy + j), ()) if o is not b]

    def index():
        cells = {}
        for group in buildings.values():
            for b in group:
                cells.setdefault((int(b.x // 40), int(b.y // 40)), []).append(b)
        return cells

    def solve_all(ids=None):
        cells = index()
        for lid, group in list(buildings.items()):
            if ids is not None and lid not in ids:
                continue
            for b in list(group):
                try:
                    solve(b, quads_near(b, cells))
                except plan_.PlanError as e:
                    errors.append('%s: %s' % (b.id, e))
                    group.remove(b)

    solve_all()
    # Alleys: where a back door leads into a yard without a way out, one house of the row gives up a bay for a passage.
    towns = {}
    for lot in lots:
        if lot['town']:
            towns.setdefault(lot['town'], []).append(lot)
    by_id = {l['id']: l for l in lots}
    for town, group in towns.items():
        for _ in range(8):
            raster = Raster(min(l['x'] for l in group) - 45, min(l['y'] for l in group) - 45, max(l['x'] for l in group) + 45, max(l['y'] for l in group) + 45)
            owner = {}
            for lot in group:
                for b in buildings[lot['id']]:
                    raster.fill(b.quad(porch=False))
            reached = bytearray(raster.nx * raster.ny)
            seeds = []
            for lot in group:
                dx, dy = rot(lot['d'] / 2 + 1.6, 0, lot['yaw'])
                seeds.append(raster.cell(lot['x'] + dx, lot['y'] + dy))
            raster.flood(seeds[:1] + [0], 1, reached)
            raster.flood(seeds, 1, reached)
            shut = []
            for lot in group:
                for b in buildings[lot['id']]:
                    for p in rear_points(b):
                        c = raster.cell(*p)
                        if c is not None and not reached[c] and not raster.solid[c]:
                            shut.append(c)
            if not shut:
                break
            pockets = bytearray(raster.nx * raster.ny)
            changed = set()
            for c in shut:
                if pockets[c]:
                    continue
                pocket = bytearray(raster.nx * raster.ny)
                raster.flood([c], 1, pocket)
                for i, v in enumerate(pocket):
                    if v:
                        pockets[i] = 1
                # The widest ordinary building between this yard and the street.
                best = None
                for lot in group:
                    if lot['loc'] or lot['w'] < 7.4 or lot['id'] in changed or len(buildings[lot['id']]) != 1 or lot['zone'] not in ('commercial', 'industrial', 'warehouse', 'civic'):
                        continue
                    dx, dy = rot(-lot['d'] / 2 + 1.0, 0, lot['yaw'])
                    behind = raster.cell(lot['x'] + dx, lot['y'] + dy)
                    dx, dy = rot(-lot['d'] / 2 - 1.0, 0, lot['yaw'])
                    further = raster.cell(lot['x'] + dx, lot['y'] + dy)
                    if (behind is not None and pocket[behind]) or (further is not None and pocket[further]):
                        score = (lot['w'], lot['id'])
                        if best is None or score > best[0]:
                            best = (score, lot)
                if best:
                    lot = best[1]
                    dx, dy = rot(0, -ALLEY / 2 - 0.05, lot['yaw'])
                    lot.update(w=lot['w'] - ALLEY - 0.1, x=lot['x'] + dx, y=lot['y'] + dy, alley=True)
                    changed.add(lot['id'])
            if not changed:
                break
            for lid in changed:
                redo(by_id[lid])
            near = {l['id'] for l in group if any(abs(l['x'] - by_id[c]['x']) < 45 and abs(l['y'] - by_id[c]['y']) < 45 for c in changed)}
            solve_all(near)

    flat = [b for group in buildings.values() for b in group]
    for i, b in enumerate(flat):
        furnish(b)
        if progress and i % 200 == 0:
            progress('%d of %d buildings' % (i, len(flat)))

    falls(flat)
    # Small things in ordinary yards give way to buildings and to each other; hand-placed ones are checked, not moved.
    cells = index()
    props = []
    for lid, items in yards.items():
        kept = []
        for p in items:
            w, d, _ = YARD.get(p['n'], (0.6, 0.6, 1.0))
            q = quad(p['x'], p['y'], w, d, p['yaw'], -0.05)
            p['q'] = q
            if p['n'] == 'mud_ruts' and any(lots_.overlap(q, o.quad()) for i in (-1, 0, 1) for j in (-1, 0, 1) for o in cells.get((int(p['x'] // 40) + i, int(p['y'] // 40) + j), ())):
                # Nobody drives through a house.
                continue
            if not p['hand'] and p['n'] not in UNDER:
                near = [o for i in (-1, 0, 1) for j in (-1, 0, 1) for o in cells.get((int(p['x'] // 40) + i, int(p['y'] // 40) + j), ())]
                if any(lots_.overlap(q, o.quad(porch=p['n'] != 'porch_swing')) for o in near) or any(lots_.overlap(q, k['q']) for k in kept if k['n'] not in UNDER):
                    continue
                if any(inside(quad(p['x'], p['y'], w + 0.9, d + 0.9, p['yaw']), *r) for o in near for r in rear_points(o)):
                    continue
            kept.append(p)
        props += kept
    return dict(buildings=flat, props=props, lots=lots, source=source['source'], streets=source['streets'], errors=errors)


GRID_EDGE = 2520  # metres from the middle of the map to the first sample of the landscape


class Ground:
    """Heights of World/height.bcz in metres, a row at a time. None everywhere when the file is not there."""

    def __init__(self):
        self.rows, self.raw = {}, None
        path = os.path.join(lots_.DATA, 'World', 'height.bcz')
        if os.path.exists(path):
            with open(path, 'rb') as f:
                data = f.read()
            self.width, self.height, size, self.delta, _, packed = struct.unpack('<6i', data[4:28])
            if data[:4] == b'BCZ1' and size == 2:
                self.raw = zlib.decompress(data[28:28 + packed])

    def row(self, y):
        if y not in self.rows:
            a = array.array('H')
            a.frombytes(self.raw[y * self.width * 2:(y + 1) * self.width * 2])
            if sys.byteorder == 'big':
                a.byteswap()
            self.rows[y] = [v & 0xffff for v in itertools.accumulate(a)] if self.delta else a
        return self.rows[y]

    def at(self, x, y):
        if self.raw is None:
            return None
        u, v = min(max(x + GRID_EDGE, 0), self.width - 1.001), min(max(y + GRID_EDGE, 0), self.height - 1.001)
        i, j = int(u), int(v)
        a, b = u - i, v - j
        low, high = self.row(j), self.row(j + 1)
        return ((low[i] * (1 - a) + low[i + 1] * a) * (1 - b) + (high[i] * (1 - a) + high[i + 1] * a) * b) / 256.0


def falls(buildings):
    """How far the ground lies below each outside door: d['fall'] in metres, for the length of its steps. Behind a house on a slope it is more than the plinth."""
    ground = Ground()
    if ground.raw is None:
        return
    for b in buildings:
        for d in b.plan.doors:
            if 'out' in (d['a'], d['b']) and d['level'] == 0:
                nx, ny = {'f': (1, 0), 'b': (-1, 0), 'l': (0, -1), 'r': (0, 1)}[d['side']]
                out = 1.0 + ((b.spec.get('porch') or 0) if d['side'] == 'f' else 0)
                d['fall'] = round(min(2.4, b.z + b.plinth - ground.at(*b.world(d['x'] + nx * out, d['y'] + ny * out))), 2)


def cellar_cuts(b):
    """Where the landscape must be open under a building, and how far those openings reach out from its walls.

    The ground runs through under every house. A flight of stairs into the cellar has to pass it, and under a high plinth it would hang below the
    cellar's ceiling. Returns (squares, aprons): one-metre squares of the landscape by their lower corner (ix, iy), and {side: (from, to)} in metres
    along the walls that need a paved strip outside, because squares cannot follow a wall. Sides f b l r as in the plan."""
    if not b.plan or not b.enter:
        return [], {}
    low = [r for r in b.plan.rooms if r.level < 0 and r.kind != 'solid']
    if not low:
        return [], {}
    ids = {r.id for r in low}
    must = [l['rect'] for l in b.plan.links if l['low'] in ids]
    if b.plinth > 0.25:
        must += [r.rect for r in low]
    hd, hw = b.d / 2, b.w / 2
    cells, aprons = [], {}
    for x0, y0, x1, y1 in must:
        corners = [b.world(x, y) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]
        for ix in range(int(math.floor(min(p[0] for p in corners))), int(math.ceil(max(p[0] for p in corners)))):
            for iy in range(int(math.floor(min(p[1] for p in corners))), int(math.ceil(max(p[1] for p in corners)))):
                square = [(ix, iy), (ix + 1, iy), (ix + 1, iy + 1), (ix, iy + 1)]
                if not lots_.overlap(square, corners, 0.02):
                    continue
                cells.append((ix + GRID_EDGE, iy + GRID_EDGE))
                for px, py in square:
                    u, v = rot(px - b.x, py - b.y, -b.yaw)
                    for side, out, along in (('f', u - hd, v), ('b', -hd - u, v), ('l', -hw - v, u), ('r', v - hw, u)):
                        if out > 0.02:
                            lo, hi = aprons.get(side, (along, along))
                            aprons[side] = (min(lo, along), max(hi, along))
    return sorted(set(cells)), {k: (round(v[0] - 1.0, 2), round(v[1] + 1.0, 2)) for k, v in aprons.items()}


def yard_markers(props):
    out = []
    for p in props:
        use = YARD_USE.get(p['n'])
        if use:
            kind, off, role = use
            dx, dy = rot(YARD[p['n']][1] / 2 * (1 if off else 0) + off, 0, p['yaw'])
            out.append(dict(t=kind, role=role, lot=p['lot'], x=p['x'] + dx, y=p['y'] + dy, z=p['z'] + (0.45 if kind == 'seat' else 0), r=(p['yaw'] + (180 if off else 0)) % 360))
    return out


def export(data):
    """Rows for Content/Data/buildings.json, in centimetres. Short keys because the file holds tens of thousands of markers."""
    cm = lambda v: int(round(v * 100))
    extra = {}
    for m in yard_markers(data['props']):
        extra.setdefault(m['lot'], []).append(m)
    # What a player reads over the counter. A place without a name of its own here has it in locations.json.
    known = {place['id']: place.get('name') for place in lots_.read('locations.json')}
    rows = []
    for b in data['buildings']:
        s = b.spec
        base = b.z + b.plinth
        row = dict(id=b.id, name=s.get('name') or known.get(b.loc or b.id) or b.id, use=s.get('use', 'home'), town=b.lot['town'] or 'country', district=b.lot['district'], lot=b.lot['id'], x=cm(b.x), y=cm(b.y), z=cm(base), yaw=round(b.yaw, 2), w=cm(b.w), d=cm(b.d), h=cm(b.plan.top), enter=b.enter,
                   lamps=s.get('lamps', 'home'), power=s.get('power', True), wear=round(s.get('wear', 0.3), 2))
        if b.loc:
            row['loc'] = b.loc
        for key in ('owner', 'hours', 'plain', 'brand'):
            if s.get(key):
                row[key] = s[key]
        for key in ('boarded', 'phone_line'):
            if s.get(key):
                row[key] = True
        row['panes'] = len(b.plan.windows)
        row['doors'] = [dict(i=i, l=d['level'], k=d['kind'], x=cm(d['x']), y=cm(d['y']), z=cm(d['z']), ax=d['axis'], w=cm(d['w']), h=cm(d['h']), a=d['a'], b=d['b'], **({'lock': True} if d.get('locked') else {}), **({'main': True} if d.get('main') else {})) for i, d in enumerate(b.plan.doors)]
        cut = cellar_cuts(b)[0]
        if cut:
            # Squares of the landscape that bc/world.py opens: ix, iy, ix, iy...
            row['cut'] = [v for c in cut for v in c]
        if b.enter:
            row['rooms'] = [dict(id=r.id, k=r.kind, n=r.label, l=r.level, x0=cm(r.x0), y0=cm(r.y0), x1=cm(r.x1), y1=cm(r.y1), z=cm(r.z), h=cm(r.h)) for r in b.plan.rooms if r.kind != 'solid']
            row['marks'] = [dict(id=m['id'], t=m['t'], room=m['room'], x=cm(m['x']), y=cm(m['y']), z=cm(m['z']), r=m['r'], **{k: m[k] for k in ('role', 'item', 'high', 'outside') if k in m}) for m in b.markers]
        if b.id == b.lot['id'] or '.' not in b.id:
            for n, m in enumerate(extra.pop(b.lot['id'], ())):
                dx, dy = rot(m['x'] - b.x, m['y'] - b.y, -b.yaw)
                row.setdefault('marks', []).append(dict(id='yard_%d' % (n + 1), t=m['t'], room='out', x=cm(dx), y=cm(dy), z=cm(m['z'] - base), r=round((m['r'] - b.yaw) % 360, 1), role=m['role']))
        rows.append(row)
    return rows
