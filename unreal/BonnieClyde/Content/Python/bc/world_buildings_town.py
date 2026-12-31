"""Street furniture of the towns: lamps, telegraph poles with their wires, hydrants, benches, letter boxes, ash cans. Pure Python.

Everything follows the streets of network.json and keeps clear of buildings, doors, crossings and other streets.
Returns yard props {n, x, y, z, yaw} and wires {x, y, z, x1, y1, z1} in Unreal metres.
"""
import math

try:
    from . import world_buildings_compile as compile_
    from . import world_buildings_lots as lots_
except ImportError:
    import world_buildings_compile as compile_
    import world_buildings_lots as lots_

SIZES = {'street_lamp': (0.5, 0.5, 5.0), 'telegraph_pole': (0.4, 0.4, 9.0), 'hydrant': (0.35, 0.35, 0.8), 'letter_box': (0.5, 0.45, 1.3), 'trash_can': (0.55, 0.55, 0.8), 'bench_wood': (1.7, 0.55, 0.9), 'phone_booth': (0.95, 0.95, 2.3), 'news_stand': (2.2, 1.0, 2.3), 'horse_trough': (1.8, 0.7, 0.7)}
# town: metres between lamps, metres between poles; 0 = none.
STYLE = dict(dallas=(26, 0), west_dallas=(0, 34), joplin=(28, 38), gibsland=(46, 36), boise_city=(44, 38), kilgore=(40, 34), grapevine=(50, 36), stringtown=(0, 36))
POLE_HEIGHT = 8.1
POLES_COUNTRY = 46.0  # metres between the poles of a line along a country road
TROLLEY = 5.7  # height of the streetcar's wire over the street

# What stands against the front of a house, by its use: first by the door, then outwards. Every town gets it. Weeds: how thick against dirt streets = 1.
DRESSED = dict(grapevine=1.0, gibsland=1.0, kilgore=0.7, stringtown=1.0, boise_city=0.45, west_dallas=0.9, joplin=0.3, dallas=0.12)
# Towns where people still come by horse: rails and troughs at the kerb in front of shops.
HORSES = {'grapevine', 'gibsland', 'kilgore', 'boise_city'}
FRONT = {
    'general': ['bench_wood', 'barrel', 'barrel', 'milk_can', 'milk_can', 'sacks_pile', 'crate', 'chair_ladder'], 'grocery': ['crate', 'crate', 'barrel', 'milk_can', 'milk_can', 'bench_wood'], 'feed': ['sacks_pile', 'sacks_pile', 'hay_bale', 'hay_bale', 'barrel', 'chair_ladder', 'milk_can'],
    'hardware': ['barrel', 'oil_drum', 'crate', 'bucket', 'bucket', 'washbasin', 'crate'], 'parts': ['tire_stack', 'tire_stack', 'oil_drum', 'crate', 'bucket', 'chair_ladder'], 'cafe': ['sandwich_board', 'chair_ladder', 'milk_can', 'crate'],
    'drugs': ['bench_wood', 'crate'], 'barber': ['chair_ladder', 'chair_kitchen', 'spittoon'], 'office': ['bench_wood'], 'bank': ['bench_wood'], 'dry': ['crate', 'crate', 'trunk'], 'laundry': ['bucket', 'bucket', 'barrel', 'crate'], 'shoes': ['crate'],
    'home': ['rocking_chair', 'bucket', 'milk_can'], 'bar': ['barrel', 'crate', 'bench_wood', 'spittoon'], 'pool': ['bench_wood', 'crate'], 'lobby': ['bench_wood', 'chair_ladder', 'trunk'], 'pawn': ['trunk', 'chair_ladder', 'crate'], 'radio': ['crate'], 'butcher': ['barrel', 'crate'], 'bakery': ['crate', 'milk_can', 'milk_can'],
    'warehouse': ['crate', 'crate', 'oil_drum', 'sacks_pile'], 'tailor': ['bench_wood'],
}
# Across the front, away from it, height; metres.
SMALL = {'hay_bale': (1.15, 0.65, 0.55), 'sandwich_board': (0.63, 0.45, 1.05), 'hitching_rail': (2.4, 0.15, 1.05), 'fuel_pump_visible': (0.6, 0.6, 2.9), 'farm_wagon': (1.8, 5.9, 1.7), 'litter_leaves_sparse': (1.8, 1.7, 0.1), 'straw_scatter': (1.8, 1.9, 0.09), 'barrel': (0.62, 0.62, 0.9), 'milk_can': (0.35, 0.35, 0.65), 'sacks_pile': (1.2, 0.8, 0.7), 'crate': (0.9, 0.7, 0.65), 'crate_broken': (0.9, 0.7, 0.4), 'chair_ladder': (0.5, 0.5, 1.0), 'chair_kitchen': (0.5, 0.5, 1.0), 'oil_drum': (0.6, 0.6, 0.9), 'bucket': (0.32, 0.32, 0.35),
         'washbasin': (0.7, 0.5, 0.9), 'tire_stack': (0.75, 0.75, 0.9), 'spittoon': (0.3, 0.3, 0.25), 'trunk': (0.95, 0.55, 0.6), 'rocking_chair': (0.7, 0.9, 1.1), 'bench_wood': (1.7, 0.55, 0.9), 'barrel_broken': (0.7, 0.7, 0.6), 'log_firewood': (0.5, 0.3, 0.25)}
BACK = ['barrel_broken', 'crate_broken', 'oil_drum', 'crate', 'milk_can', 'log_firewood', 'log_firewood', 'log_firewood', 'tire_stack', 'bucket']
# No wall in such a town meets the ground in a clean line. Plants have no body.
WEEDS = ['weed_pigweed', 'weed_dock', 'grass_dust', 'grass_johnson', 'weed_ragweed', 'grass_bluestem_a', 'weed_dead_stalks', 'straw_scatter']
# What grows there instead: each town has its own country at the foot of its walls.
WEEDS_OF = dict(
    boise_city=['tumbleweed_a', 'tumbleweed_b', 'tumbleweed_a', 'weed_dead_stalks', 'weed_dead_stalks', 'grass_dust', 'shrub_dead', 'yucca'],
    gibsland=['fern_lady', 'fern_sword', 'fern_small', 'litter_pine', 'litter_pine', 'ivy_ground', 'weed_dock', 'grass_sedge', 'palmetto', 'bramble_a'],
    joplin=['grass_meadow_a', 'fern_small', 'ivy_ground', 'weed_dock', 'weed_milkweed', 'litter_oak', 'oxeye_daisy', 'bramble_b'],
    kilgore=['litter_pine', 'weed_ragweed', 'grass_johnson', 'grass_johnson', 'weed_dead_stalks', 'bramble_a'],
    west_dallas=['weed_ragweed', 'weed_pigweed', 'grass_dust', 'grass_dust', 'weed_dead_stalks', 'weed_thistle', 'grass_johnson'],
    dallas=['weed_pigweed', 'grass_short_a', 'weed_dead_stalks', 'litter_leaves_sparse'],
    stringtown=['grass_bluestem_a', 'litter_oak', 'weed_dock', 'shrub_sumac', 'grass_dust'])
FLOWERS = ['hollyhock', 'hollyhock', 'sunflower_garden', 'rose_bush']

# From the middle to the tip of the longest leaf, metres: half of the grass of a town grew through its walls into the rooms.
HALF = {
    'bramble_a': 1.45, 'bramble_b': 1.64, 'fern_lady': 0.63, 'fern_small': 0.29, 'fern_sword': 0.7, 'grass_bluestem_a': 0.56, 'grass_dust': 0.38, 'grass_johnson': 0.76, 'grass_meadow_a': 0.7, 'grass_sedge': 0.8,
    'grass_short_a': 0.52, 'hollyhock': 0.38, 'ivy_ground': 0.98, 'litter_leaves_sparse': 0.89, 'litter_oak': 0.89, 'litter_pine': 0.82, 'oxeye_daisy': 0.24, 'palmetto': 0.94, 'rose_bush': 0.79, 'shrub_dead': 0.78,
    'shrub_sumac': 1.42, 'straw_scatter': 0.95, 'sunflower_garden': 0.34, 'tumbleweed_a': 0.38, 'tumbleweed_b': 0.26, 'weed_dead_stalks': 0.77, 'weed_dock': 0.51, 'weed_milkweed': 0.23, 'weed_pigweed': 0.39,
    'weed_ragweed': 0.61, 'weed_thistle': 0.3, 'yucca': 0.6,
}


def use_of(b):
    use = str(b.spec.get('use') or '')
    return {'mercantile': 'general', 'shop': 'general'}.get(use, use)


# Lies flat in the street and has no body: models of the kit and of nature, and MARKS, which are painted onto the ground (decals of SourceArt/materials).
FLAT = {'litter_leaves_sparse', 'straw_scatter', 'horse_dung', 'horse_dung_old', 'street_drain', 'stones_gravel'}
# Name: the surface, and how far it reaches along the street and across it, in metres.
MARKS = {'mark_oil': ('decal_stain_oil', 1.5, 1.1), 'mark_damp': ('decal_stain_water', 3.4, 1.3), 'mark_spill': ('decal_stain_spill', 1.0, 0.9), 'mark_tracks': ('decal_tyre_dirt', 3.6, 1.9)}


def gutters(streets):
    """What a street that is used looks like: oil where cars stand, dung where horses go, damp and stones along the kerb, drains and dragged soil where it is paved.
    Every street rolls its own dice, so nothing else moves when this changes."""
    out = []
    for e in streets:
        if e['kind'] == 'alley' or not e['walk']:
            continue
        rnd = lots_.seeded('used', e['id'])
        horses, paved = e['town'] in HORSES, e['town'] in ('dallas', 'joplin')
        busy = 1.0 if e['main'] else 0.45

        def lay(name, x, y, z, dx, dy, side, off, turn=0.0, s=1.0):
            along = math.degrees(math.atan2(dy, dx)) + (180.0 if side < 0 else 0.0)
            out.append(dict(n=name, x=x - dy * side * off, y=y + dx * side * off, z=z, yaw=(along + turn) % 360, town=e['town'], size=s))
        for x, y, z, dx, dy in walk(e['pts'], 5.5, 4.0):
            for side in (-1, 1):
                # A car stands with its engine a metre and a half from the kerb.
                if rnd.random() < 0.42 * busy:
                    lay('mark_oil', x, y, z, dx, dy, side, e['half'] - rnd.uniform(0.9, 1.7), rnd.uniform(-40, 40) + rnd.choice((0, 180)), rnd.uniform(0.55, 1.2))
                if horses and rnd.random() < 0.17 * busy:
                    # Fresh ones were black lumps on the pale road, right in the first picture. The dice are thrown as before, so that nothing else moves.
                    fresh, off, turn = rnd.random() < 0.35, rnd.uniform(0.5, e['half'] - 0.7), rnd.uniform(0, 360)
                    if not fresh:
                        lay('horse_dung_old', x, y, z - 0.03, dx, dy, side, off, turn)
        for x, y, z, dx, dy in walk(e['pts'], 13.0, 6.0):
            side = rnd.choice((-1, 1))
            if rnd.random() < 0.5:
                lay('mark_damp', x, y, z, dx, dy, side, e['half'] - 0.45, rnd.uniform(-6, 6), rnd.uniform(0.6, 1.25))
            if not paved and rnd.random() < 0.4:
                lay('stones_gravel', x, y, z - 0.06, dx, dy, -side, e['half'] - 0.35, rnd.uniform(0, 360))
            if paved and rnd.random() < 0.3 * busy:
                lay('mark_spill', x, y, z, dx, dy, -side, rnd.uniform(0.6, e['half'] - 0.8), rnd.uniform(0, 360), rnd.uniform(0.6, 1.3))
            if paved and not e['main'] and rnd.random() < 0.35:
                lay('mark_tracks', x, y, z, dx, dy, side, e['half'] * 0.45, rnd.uniform(-8, 8))
        if paved:
            for x, y, z, dx, dy in walk(e['pts'], 45.0, 9.0):
                for side in (-1, 1):
                    lay('street_drain', x, y, z - 0.055, dx, dy, side, e['half'] - 0.32)
    return out


def at_curb(e, x, y, inwards):
    """The place on the walk of street e nearest to a house front, `inwards` metres from the kerb: x, y, z, yaw towards the street."""
    best = None
    for a, b in zip(e['pts'], e['pts'][1:]):
        dx, dy = b[0] - a[0], b[1] - a[1]
        t = ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1.0)
        t = min(1.0, max(0.0, t))
        px, py = a[0] + dx * t, a[1] + dy * t
        away = math.hypot(x - px, y - py)
        if best is None or away < best[0]:
            best = (away, px, py, a[2] + (b[2] - a[2]) * t)
    away, px, py, z = best
    if not e['half'] + e['walk'] - 0.3 < away < e['half'] + e['walk'] + 2.0:
        return None
    nx, ny = (x - px) / away, (y - py) / away
    off = e['half'] + inwards
    return px + nx * off, py + ny * off, z + 0.16, math.degrees(math.atan2(-ny, -nx))


def on_pavement(e, x, y, room):
    """Is a thing of this radius on the pavement or the carriageway of a street?"""
    for a, b in zip(e['pts'], e['pts'][1:]):
        dx, dy = b[0] - a[0], b[1] - a[1]
        t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1.0)))
        if math.hypot(x - a[0] - dx * t, y - a[1] - dy * t) < e['half'] + e['walk'] + room:
            return True
    return False


def lived_in(data, clear_doors):
    """Goods, chairs and buckets along the fronts, junk at the back, weeds along the walls."""
    out = []
    curbs, pumps = {e['id']: e for e in edges()}, []
    for b in data['buildings']:
        if b.lot['town'] not in DRESSED or b.plan is None:
            continue
        thick = DRESSED[b.lot['town']]
        rnd = lots_.seeded('lived', b.id)
        hd, hw = b.plan.d / 2, b.plan.w / 2
        porch = b.spec.get('porch') or 0
        mine = len(out)
        doors = [d for d in b.plan.doors if 'out' in (d['a'], d['b'])]

        def put(name, x, y, z, turn):
            wx, wy = b.world(x, y)
            out.append(dict(n=name, x=wx, y=wy, z=z, yaw=(b.yaw + turn) % 360, town=b.lot['town']))

        def free(side, u, half):
            return all(d['side'] != side or abs((d['y'] if side in 'fb' else d['x']) - u) > half + d['w'] / 2 + 0.45 for d in doors)
        main = '.' not in b.id
        # On the porch if there is one, else on the pavement, close to the wall: people need the rest of it.
        floor_ = b.z + b.plinth if porch else b.z + 0.02
        taken = []
        # At the kerb: a rail to tie horses to, a trough beside every other one, the pump of the garage. Nothing of it stands on the carriageway, and
        # where something is at the kerb nothing stands at the wall, so that one can always walk past.
        use = use_of(b)
        curb = curbs.get(b.lot.get('edge'))
        if main and curb and use != 'home' and not porch and curb['walk'] > 1.2:
            row = ['fuel_pump_visible'] if use == 'parts' and not any(math.hypot(b.x - x, b.y - y) < 70 for x, y in pumps) else []
            if row:
                pumps.append((b.x, b.y))
            if b.lot['town'] in HORSES and use in ('general', 'grocery', 'feed', 'hardware', 'dry', 'drugs', 'cafe', 'bank', 'bar', 'barber') and rnd.random() < 0.75:
                row += ['hitching_rail'] + (['horse_trough'] if rnd.random() < 0.45 else [])
            for name in row:
                w, d, _ = SMALL.get(name) or SIZES[name]
                for _ in range(10):
                    u = rnd.uniform(-hw + w / 2 + 0.1, hw - w / 2 - 0.1)
                    if not free('f', u, w / 2) or any(abs(u - v) < (w + o) / 2 + 0.5 for v, o in taken):
                        continue
                    spot = at_curb(curb, *b.world(hd, u), d / 2 + 0.12)
                    if spot and clear_doors(spot[0], spot[1], 0.4 + w / 2):
                        taken.append((u, w + 0.5))
                        out.append(dict(n=name, x=spot[0], y=spot[1], z=spot[2], yaw=spot[3] % 360, town=b.lot['town']))
                    break
        for name in FRONT.get(use_of(b), ()) if main and not b.spec.get('boarded') else (['crate_broken'] if main else ()):
            if use == 'home' and b.lot['town'] in SETTLED and lots_.seeded('door', b.id, name).random() < 0.45:
                # Chair, bucket and milk can stood at every single door.
                continue
            w, d, _ = SMALL[name]
            for _ in range(12):
                u = rnd.uniform(-hw + w / 2 + 0.15, hw - w / 2 - 0.15)
                if free('f', u, w / 2) and all(abs(u - v) > (w + o) / 2 + 0.08 for v, o in taken) and clear_doors(*b.world(hd + 0.4, u), 0.3):
                    taken.append((u, w))
                    lazy = name.startswith(('chair', 'rocking'))
                    put(name, hd + d / 2 + 0.07 + (0.08 if lazy else 0) + rnd.uniform(0, 0.08), u, floor_, rnd.uniform(-25, 25) if lazy else 0 if name == 'bench_wood' else rnd.uniform(-9, 9) + (90 * rnd.randrange(4) if name in ('crate', 'barrel', 'milk_can', 'oil_drum') else 0))
                    break
        if main:
            used = []
            if use in ('feed', 'hardware') and b.lot['d'] / 2 - hd > 5 and b.lot['town'] in HORSES and rnd.random() < 0.6:
                put('farm_wagon', -hd - 3.2, rnd.uniform(-1, 1), b.z, 90 + rnd.uniform(-20, 20))
            for name in rnd.sample(BACK, rnd.randint(2, 5)):
                w, d, _ = SMALL[name]
                u = rnd.uniform(-hw + 0.5, hw - 0.5)
                if free('b', u, w / 2) and all(abs(u - v) > (w + o) / 2 for v, o in used):
                    used.append((u, w))
                    put(name, -hd - d / 2 - 0.12, u, b.z, rnd.uniform(0, 360) if name != 'log_firewood' else 90 + rnd.uniform(-8, 8))
        # Weeds: thick at the back and the sides, thin in front, none where people walk in and out.
        home = use_of(b) == 'home'
        for side, long, across, chance in (('b', b.plan.w, hd, 0.75), ('l', b.plan.d, hw, 0.62), ('r', b.plan.d, hw, 0.62), ('f', b.plan.w, hd + porch, 0.4 if home else 0.1)):
            if side not in b.sides:
                # Nobody sees the gap between two houses.
                continue
            u = -long / 2 + rnd.uniform(0.2, 0.8)
            while u < long / 2:
                if rnd.random() < chance * thick and free(side, u, 0.6):
                    name = rnd.choice(FLOWERS) if home and side in 'flr' and rnd.random() < 0.3 else rnd.choice(WEEDS_OF.get(b.lot['town'], WEEDS))
                    # Leaves may touch the wall and no more; the foundation stands out a little.
                    off = across + (1.03 * HALF.get(name, 0.4) if name not in FLAT else HALF.get(name, 0.9)) + rnd.uniform(0.17, 0.37)
                    x, y = {'f': (off, u), 'b': (-off, u), 'l': (u, -off), 'r': (u, off)}[side]
                    turn = rnd.uniform(0, 360)
                    if side == 'f' and not home and not b.spec.get('boarded') and b.lot['town'] in SETTLED:
                        # Whoever keeps a shop pulls up what grows at its door.
                        name = None
                    wx, wy = b.world(x, y)
                    if b.lot['town'] in SETTLED and not home and any(on_pavement(e, wx, wy, 0.8 * HALF.get(name, 0.4)) for e in curbs.values() if e['town'] == b.lot['town'] and e['walk']):
                        name = None
                    if name and any(math.hypot(q['x'] - wx, q['y'] - wy) < HALF.get(name, 0.4) * 0.8 + 0.3 for q in out[mine:] if q['n'] not in HALF):
                        # Something stands there already.
                        name = None
                    if name:
                        put(name, x, y, b.z - 0.03, turn)
                u += rnd.uniform(0.55, 1.7)
    return out


def edges():
    return _edges(lambda e: e.get('town') in STYLE)


def country():
    """The highways and gravel roads between the towns."""
    return _edges(lambda e: not e.get('town') and e['kind'] in ('highway', 'road'))


def _edges(wanted):
    net = lots_.read('World/network.json')
    if not net:
        return []
    return [dict(id=str(e['id']), name=str(e.get('name') or e['id']), town=e.get('town') or 'country', kind=e['kind'], half=e['half'] / 100.0, walk=e.get('walk', 0) / 100.0, main=bool(e.get('main')), pts=[(p[0] / 100.0, p[1] / 100.0, p[2] / 100.0) for p in e['pts']]) for e in net['edges'] if wanted(e)]


def walk(pts, step, start):
    """Points every `step` metres along a line: (x, y, z, dx, dy)."""
    at, want = 0.0, start
    for (x0, y0, z0), (x1, y1, z1) in zip(pts, pts[1:]):
        n = math.hypot(x1 - x0, y1 - y0)
        while n > 0 and want <= at + n:
            t = (want - at) / n
            yield x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, z0 + (z1 - z0) * t, (x1 - x0) / n, (y1 - y0) / n
            want += step
        at += n


KERB_TOP = 0.16  # height of a pavement over the middle of its street, as in BCLaneGraph.cpp
SETTLED = {'grapevine'}  # towns whose things have been put on the ground one by one; the others follow when Grapevine has been played


def on_the_ground(props, wires, streets):
    """What was put at the height of its house or street, and not of what lies under it: up onto the pavement, plants and poles down to the soil. Porches keep what stands on them."""
    ground, moved = compile_.Ground(), {}
    lines = [(a, b, e['half'], e['walk']) for e in streets if e['town'] in SETTLED and e['walk'] > 0.6 for a, b in zip(e['pts'], e['pts'][1:])]
    for p in props:
        if p['town'] not in SETTLED or p['n'] in FLAT or p['n'] in MARKS or p.get('pitch'):
            continue
        x, y, best = p['x'], p['y'], None
        for a, b, half, wide in lines:
            dx, dy = b[0] - a[0], b[1] - a[1]
            t = min(max(((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1.0), 0.0), 1.0)
            d = math.hypot(x - a[0] - dx * t, y - a[1] - dy * t) - half
            if best is None or d < best[0]:
                best = (d, wide, a[2] + (b[2] - a[2]) * t)
        soil = ground.at(x, y)
        if soil is None:
            return
        top = max(best[2] + KERB_TOP, soil) if best and 0 <= best[0] <= best[1] else soil
        rooted = p['n'] in ('telegraph_pole', 'street_lamp') or p['n'] in WEEDS or p['n'] in FLOWERS or any(p['n'] in names for names in WEEDS_OF.values())
        if 0.03 < top - p['z'] < 0.8 or rooted and 0.03 < p['z'] - top < 0.8:
            if p['n'] == 'telegraph_pole':
                moved[round(x, 3), round(y, 3)] = top - p['z']
            p['z'] = top
    # The wires go up and down with their poles.
    for w in wires:
        w['z'] += moved.get((round(w['x'], 3), round(w['y'], 3)), 0.0)
        w['z1'] += moved.get((round(w['x1'], 3), round(w['y1'], 3)), 0.0)


def one_side(streets):
    """{edge id: 1 or -1}: a street has its poles on one side from end to end, though it is cut into an edge at every crossing."""
    axis, out = {}, {}
    chord = lambda e: (e['pts'][-1][0] - e['pts'][0][0], e['pts'][-1][1] - e['pts'][0][1])
    for e in streets:
        dx, dy = chord(e)
        # Twice the angle: a street that runs north and one that runs south are the same street.
        x, y = axis.get((e['town'], e['name']), (0.0, 0.0))
        n = math.hypot(dx, dy) or 1.0
        axis[e['town'], e['name']] = (x + (dx * dx - dy * dy) / n, y + 2 * dx * dy / n)
    for e in streets:
        x, y = axis[e['town'], e['name']]
        a = math.atan2(y, x) / 2
        dx, dy = chord(e)
        along = 1 if dx * math.cos(a) + dy * math.sin(a) >= 0 else -1
        out[e['id']] = along * (1 if lots_.seeded('poles', e['town'], e['name']).random() < 0.5 else -1)
    return out


def join_lines(ends, wires, longest):
    """Wires over the crossings: the last pole of one edge to the first of the next one of the same street."""
    for (town, name), rows in sorted(ends.items()):
        pairs = []
        for i, (a, da, one) in enumerate(rows):
            for j in range(i):
                b, db, other = rows[j]
                n = math.hypot(a['x'] - b['x'], a['y'] - b['y'])
                if one == other or not 4 < n < longest:
                    continue
                # Straight on, not across to a parallel piece: both ends look at each other.
                ux, uy = (b['x'] - a['x']) / n, (b['y'] - a['y']) / n
                if ux * da[0] + uy * da[1] > 0.8 and -ux * db[0] - uy * db[1] > 0.8:
                    pairs.append((n, i, j))
        used = set()
        for n, i, j in sorted(pairs):
            if i not in used and j not in used:
                used |= {i, j}
                a, b = rows[i][0], rows[j][0]
                wires.append(dict(x=a['x'], y=a['y'], z=a['z'] + POLE_HEIGHT, x1=b['x'], y1=b['y'], z1=b['z'] + POLE_HEIGHT, town=town, line=True))


def country_lines(props, wires, clear):
    """One line of poles along every highway and gravel road, between the ditch and the fence. It strides over rivers and stays off the rails."""
    roads, ground, ends = country(), compile_.Ground(), {}
    if ground.raw is None:
        return
    side, net = one_side(roads), lots_.read('World/network.json')
    near = {}
    for r in list(net['edges']) + list(net['rail']):
        half = r.get('half', 200) / 100.0
        for p in r['pts']:
            near.setdefault((int(p[0] // 1000), int(p[1] // 1000)), []).append((p[0] / 100.0, p[1] / 100.0, half, str(r['id'])))
    for e in roads:
        off, last, first = e['half'] + 2.7, None, None
        for x, y, z, dx, dy in walk(e['pts'], POLES_COUNTRY, 14.0):
            s = side[e['id']]
            for slide in (0, 3, -3, 6, -6):
                px, py = x - dy * s * off + dx * slide, y + dx * s * off + dy * slide
                high = ground.at(px, py)
                # Bridges, dams and deep cuttings: no ground beside the road that would bear a pole.
                if abs(high - z) > 2.2:
                    continue
                i, j = int(px // 10), int(py // 10)
                if any(q[3] != e['id'] and math.hypot(q[0] - px, q[1] - py) < q[2] + 2.2 for a in (-1, 0, 1) for b in (-1, 0, 1) for q in near.get((i + a, j + b), ())):
                    continue
                yaw = math.degrees(math.atan2(dy, dx))
                if not clear(px, py, SIZES['telegraph_pole'], yaw, e['id']):
                    continue
                p = dict(n='telegraph_pole', x=px, y=py, z=high - 0.05, yaw=yaw % 360, town='country')
                props.append(p)
                if last and math.hypot(px - last['x'], py - last['y']) < 125:
                    wires.append(dict(x=last['x'], y=last['y'], z=last['z'] + POLE_HEIGHT, x1=px, y1=py, z1=p['z'] + POLE_HEIGHT, town='country', line=True))
                if first is None:
                    first = (p, (-dx, -dy))
                last, way = p, (dx, dy)
                break
        if last:
            ends.setdefault(('country', e['name']), []).extend([(*first, e['id']), (last, way, e['id'])])
    join_lines(ends, wires, 125)


def dress(data):
    """data is the result of world_buildings_compile.world()."""
    streets = edges()
    cells, doors = {}, {}
    for b in data['buildings']:
        cells.setdefault((int(b.x // 40), int(b.y // 40)), []).append(b.quad(0.15))
        for p in compile_.rear_points(b):
            doors.setdefault((int(p[0] // 10), int(p[1] // 10)), []).append(p)
    strips = {}
    for e in streets:
        for a, b in zip(e['pts'], e['pts'][1:]):
            strips.setdefault((int(a[0] // 40), int(a[1] // 40)), []).append((e['id'], a, b, e['half']))
    for p in data['props']:
        cells.setdefault((int(p['x'] // 40), int(p['y'] // 40)), []).append(p['q'])

    def clear(x, y, size, yaw, own):
        q = compile_.quad(x, y, size[0], size[1], yaw)
        ci, cj = int(x // 40), int(y // 40)
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                if any(lots_.overlap(q, o) for o in cells.get((ci + i, cj + j), ())):
                    return False
                for other, a, b, half in strips.get((ci + i, cj + j), ()):
                    dx, dy = b[0] - a[0], b[1] - a[1]
                    n = dx * dx + dy * dy or 1.0
                    t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / n))
                    if math.hypot(x - a[0] - dx * t, y - a[1] - dy * t) < half + (0.25 if other == own else 1.5):
                        return False
        di, dj = int(x // 10), int(y // 10)
        return not any(math.hypot(x - p[0], y - p[1]) < 1.7 + size[0] / 2 for i in (-1, 0, 1) for j in (-1, 0, 1) for p in doors.get((di + i, dj + j), ()))

    props, wires = [], []
    side_of, ends = one_side(streets), {}

    def put(name, x, y, z, yaw, own):
        size = SIZES[name]
        if not clear(x, y, size, yaw, own):
            return None
        p = dict(n=name, x=x, y=y, z=z, yaw=yaw % 360, town=town)
        props.append(p)
        cells.setdefault((int(x // 40), int(y // 40)), []).append(compile_.quad(x, y, size[0] + 0.5, size[1] + 0.5, yaw))
        return p

    def extra(name, size, x, y, z, yaw, own, where, room):
        if not clear(x, y, (size[0] + room, size[1] + (0.2 if room < 1 else 0.6)), yaw, own):
            return False
        props.append(dict(n=name, x=x, y=y, z=z, yaw=yaw % 360, town=where))
        cells.setdefault((int(x // 40), int(y // 40)), []).append(compile_.quad(x, y, size[0] + 0.6, size[1] + 0.6, yaw))
        return True

    for e in streets:
        town = e['town']
        rnd = lots_.seeded('street', e['id'])
        length = sum(math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(e['pts'], e['pts'][1:]))
        lamp, pole = STYLE[town]
        kerb = e['half'] + 0.55
        up = 0.15 if e['walk'] else 0.0
        if e['kind'] == 'alley':
            lamp, pole, kerb = 0, 30 if town in ('dallas', 'joplin') else 0, e['half'] + 0.3
        if lamp and length > 18:
            for i, (x, y, z, dx, dy) in enumerate(walk(e['pts'], lamp / 2, 9.0)):
                side = 1 if i % 2 else -1
                nx, ny = -dy * side, dx * side
                # The arm reaches over the carriageway.
                put('street_lamp', x + nx * kerb, y + ny * kerb, z + up, math.degrees(math.atan2(-ny, -nx)), e['id'])
        if pole and length > 25:
            rnd.random()
            side = side_of[e['id']]
            last = first = None
            # In Grapevine not at the very corner: whoever begins a game had a pole before their nose.
            for x, y, z, dx, dy in walk(e['pts'], pole, 24.0 if town == 'grapevine' and e['main'] else 7.0):
                nx, ny = -dy * side, dx * side
                spot = kerb + (0.0 if e['walk'] else 0.5)
                p = None
                for slide in (0, 1.5, -1.5, 3, -3):
                    p = put('telegraph_pole', x + nx * spot + dx * slide, y + ny * spot + dy * slide, z + up, math.degrees(math.atan2(dy, dx)), e['id'])
                    if p:
                        break
                if p and last and math.hypot(p['x'] - last['x'], p['y'] - last['y']) < 60:
                    wires.append(dict(x=last['x'], y=last['y'], z=last['z'] + POLE_HEIGHT, x1=p['x'], y1=p['y'], z1=p['z'] + POLE_HEIGHT, town=town, line=True))
                if p:
                    first = first or (p, (-dx, -dy))
                    last, way = p, (dx, dy)
            if last and e['kind'] != 'alley':
                ends.setdefault((town, e['name']), []).extend([(*first, e['id']), (last, way, e['id'])])
        if town == 'dallas' and e['main'] and e['walk'] and length > 40:
            # The streetcar: a pair of poles every 34 m, a wire across, and the live wire over each track.
            before = None
            for x, y, z, dx, dy in walk(e['pts'], 34.0, 4.0):
                pair = [put('telegraph_pole', x - dy * side * kerb, y + dx * side * kerb, z + up, math.degrees(math.atan2(dy, dx)), e['id']) for side in (1, -1)]
                if not all(pair):
                    # A pole that finds no room does not stand alone.
                    for p in pair:
                        if p:
                            props.remove(p)
                    continue
                a, b = pair
                wires.append(dict(x=a['x'], y=a['y'], z=a['z'] + TROLLEY + 0.35, x1=b['x'], y1=b['y'], z1=b['z'] + TROLLEY + 0.35, town=town))
                over = [(x - dy * side * 1.5, y + dx * side * 1.5, z + TROLLEY) for side in (1, -1)]
                if before and math.hypot(x - before[0], y - before[1]) < 80:
                    for (x0, y0, z0), (x1, y1, z1) in zip(before[2], over):
                        wires.append(dict(x=x0, y=y0, z=z0, x1=x1, y1=y1, z1=z1, town=town))
                before = (x, y, over)
        if e['walk'] and length > 30:
            busy = town in ('dallas', 'joplin')
            for x, y, z, dx, dy in walk(e['pts'], 21.0, 13.0):
                side = rnd.choice([-1, 1])
                nx, ny = -dy * side, dx * side
                name = rnd.choice(['hydrant', 'trash_can', 'trash_can', 'bench_wood', 'letter_box'] + (['news_stand', 'phone_booth'] if busy and e['main'] else []) + (['horse_trough'] if not busy else []))
                size = SIZES[name]
                off = kerb + size[1] / 2 - 0.1
                # Letter boxes, booths and newspapers are used from the walk. A bench at the kerb looks at the street.
                put(name, x + nx * off, y + ny * off, z + up, math.degrees(math.atan2(ny, nx)) + (180.0 if name == 'bench_wood' else 0.0), e['id'])
    # What makes weak stretches livelier: LIVELIER in bc/world_buildings_lots.py. After everything else, so that nothing that stood there moves.
    for e in streets:
        kerb_things, gap_things = next((v for k, v in lots_.LIVELIER.items() if e['id'].startswith(k)), ((), ()))
        rnd, town, up = lots_.seeded('livelier', e['id']), e['town'], 0.15 if e['walk'] else 0.0
        bag = []

        def draw(names):
            if not bag:
                bag.extend(rnd.sample(names, len(names)))
            return bag.pop()
        if kerb_things:
            for i, (x, y, z, dx, dy) in enumerate(walk(e['pts'], 4.5, 6.5)):
                side, name = 1 if i % 2 else -1, draw(kerb_things)
                if not name:
                    continue
                w, d = (SIZES.get(name) or SMALL[name])[:2]
                off = e['half'] + (0.5 if e['walk'] else 1.0) + d / 2
                n = len(props)
                if extra(name, (w, d), x - dy * side * off, y + dx * side * off, z + up, math.degrees(math.atan2(-dx * -side, -dy * side)), e['id'], town, 0.7):
                    props[n]['yaw'] = (props[n]['yaw'] + (rnd.uniform(-9, 9) if name in ('crate', 'barrel', 'milk_can') else 180 if name == 'bench_wood' else 0)) % 360
        bag = []
        if gap_things:
            for x, y, z, dx, dy in walk(e['pts'], 3.0, 9.0):
                for side in (1, -1):
                    name = gap_things[int(rnd.random() * len(gap_things))]
                    if not name:
                        continue
                    w, d = compile_.YARD[name][:2]
                    long = d > w * 1.5     # a wagon stands along the street, not across the pavement
                    deep = w if long else d
                    off = e['half'] + (e['walk'] or 1.6) + 0.5 + deep / 2
                    px, py = x - dy * side * off, y + dx * side * off
                    face = math.degrees(math.atan2(dx * -side, dy * side)) + (90 if long else 0)
                    if name not in ('hedge', 'picket_fence', 'iron_fence', 'fence_rail', 'dust_drift_wall') and rnd.random() < 0.5:
                        continue
                    extra(name, (w, d), px, py, (compile_.lie_ground() and compile_._ground[0].at(px, py)) or z, face, e['id'], town, 1.6)
    def by_door(x, y, size):
        di, dj = int(x // 10), int(y // 10)
        return not any(math.hypot(x - p[0], y - p[1]) < 0.75 + size for i in (-1, 0, 1) for j in (-1, 0, 1) for p in doors.get((di + i, dj + j), ()))
    # Leaves and straw that the wind has left in the gutters. Flat, without a body.
    for e in streets:
        rnd = lots_.seeded('gutter', e['id'])
        if e['kind'] == 'alley' or not e['walk']:
            continue
        for x, y, z, dx, dy in walk(e['pts'], 7.0, 3.0):
            if rnd.random() < 0.45:
                side, off = rnd.choice([-1, 1]), e['half'] - rnd.uniform(0.1, 0.7)
                props.append(dict(n='straw_scatter' if e['town'] in HORSES and rnd.random() < 0.6 else 'litter_leaves_sparse', x=x - dy * side * off, y=y + dx * side * off, z=z - 0.07, yaw=rnd.uniform(0, 360), town=e['town']))
    join_lines(ends, wires, 62)
    country_lines(props, wires, clear)
    props += gutters(streets)
    # Street furniture that is there already goes first.
    there = [(q['x'], q['y']) for q in props if q['town'] in DRESSED]
    props += [p for p in lived_in(data, by_door) if not any(math.hypot(p['x'] - x, p['y'] - y) < 0.75 for x, y in there)]
    on_the_ground(props, wires, streets)
    return props, wires
