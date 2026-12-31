"""Building lots for the whole map. Pure Python: runs in the editor and offline.

A lot is {id, town, district, zone, loc, x, z, w, d, h, street}: metres, x east, z south, w along the street, d away from it,
h = heading of the front (0 faces south, pi/2 faces east), like the lots of the terrain generator.
The terrain generator's lot plan is used when it exists; until then the same street grid is laid out here.
"""
import json
import math
import os
import random
import zlib

DATA = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Data'))

# v: [x, z0, z1], h: [z, x0, x1]; a trailing 1 marks a main street.
GRID = {
    'dallas': dict(half=6, walk=3, v=[[-262, 540, 960], [-175, 436, 790], [-68, 540, 790], [32, 390, 960, 1], [124, 436, 1050], [214, 390, 1050, 1], [362, 320, 1050], [448, 320, 875], [512, 541, 880], [602, 541, 800]],
                   h=[[320, 362, 560], [390, -20, 362], [436, -175, 560], [541, -262, 602], [612, -262, 520, 1], [709, -262, 602, 1], [790, -262, 602], [875, 32, 520], [960, -20, 448], [1050, 60, 448]]),
    'west_dallas': dict(half=4, walk=0, v=[[-930, 470, 760, 1], [-815, 500, 770], [-740, 530, 790], [-662, 600, 760]], h=[[534, -1010, -690], [594, -1030, -620, 1], [690, -1010, -620], [766, -930, -640]]),
    'joplin': dict(half=6, walk=3, v=[[1068, -1500, -1150], [1158, -1500, -1120, 1], [1236, -1470, -1160]], h=[[-1450, 1000, 1300], [-1386, 1000, 1330], [-1322, 960, 1380, 1], [-1256, 980, 1380], [-1190, 1000, 1320]]),
    'gibsland': dict(half=5, walk=2, v=[[1556, 1320, 1560, 1], [1605, 1380, 1520]], h=[[1446, 1450, 1710, 1], [1395, 1480, 1640], [1500, 1490, 1660]]),
    'boise_city': dict(half=5, walk=2, v=[[-1594, -1160, -900, 1], [-1545, -1110, -960]], h=[[-1040, -1720, -1430, 1], [-985, -1700, -1480], [-1095, -1680, -1480]]),
}
# Ground reserved for each kind of place: width along the street, depth.
LOT = dict(bank=(18, 22), train_station=(60, 30), police=(22, 20), hotel=(22, 26), cafe=(14, 20), newspaper=(18, 22), theatre=(20, 30), gunsmith=(14, 20), clothing=(14, 20), garage=(22, 20),
           speakeasy=(16, 22), fence=(18, 22), armory=(36, 34), hospital=(40, 34), courthouse=(34, 28), safehouse=(24, 24), house=(20, 24), camp=(40, 40), store=(14, 20), church=(18, 30),
           docks=(36, 50), dancehall=(30, 30), motel=(50, 44), jewelry=(12, 20), doctor=(14, 20), prison=(130, 110), oilfield=(110, 100), mine=(70, 60), airfield=(110, 60), bathhouse=(44, 34),
           still=(26, 26), quarry=(60, 50), grain=(60, 50), racetrack=(110, 80), roadside=(0, 0), bridge=(0, 0), mill=(50, 46), market=(56, 40), barber=(11, 16), gym=(18, 24), radio=(40, 40),
           cave=(20, 20), lake=(30, 30), ruin=(90, 70), ranch=(90, 80))
LOT_ID = dict(dallas_mansion=(44, 46), dallas_bank=(24, 28), sharecropper_row=(90, 40), kilgore_saloon=(24, 28), kilgore_bank=(16, 20), stringtown_dance=(34, 34), hoover_camp=(70, 50), relief_camp=(80, 60),
              plantation_house=(60, 60), state_line_store=(24, 24), platte_store=(26, 24), drive_diner=(24, 22), huntsville_diner=(20, 22), methvin_farm=(50, 46), iowa_farm=(56, 50), dust_farm=(50, 46),
              pritchard_farm=(50, 46), cole_house=(30, 34), ozark_cabin=(26, 26), eastham_farm=(130, 110), juke_joint=(26, 28), commerce_garage=(22, 20), revival_tent=(50, 50), west_dallas_scrap=(34, 30))
RESIDENTIAL = {'house', 'safehouse', 'camp'}


def seeded(*parts):
    """The same random stream on every machine and every run."""
    return random.Random(zlib.crc32('/'.join(str(p) for p in parts).encode()))


def read(name):
    path = os.path.join(DATA, name)
    if not os.path.exists(path):
        return None
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def district(town, x, z):
    if town != 'dallas':
        return town
    if z < 480 and x > 315:
        return 'swiss_avenue'
    if x > 455:
        return 'deep_ellum' if z < 850 else 'market'
    if z > 900 and x > 25:
        return 'market'
    if (x < 25 and z > 715) or x < -180:
        return 'railyards'
    if x < -80:
        return 'west_end'
    return 'downtown'


def corners(x, z, w, d, h, grow=0.0):
    c, s = math.cos(h), math.sin(h)
    out = []
    for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
        u, v = a * (w / 2 + grow), b * (d / 2 + grow)
        out.append((x + u * c + v * s, z - u * s + v * c))
    return out


def overlap(p, q, gap=0.0):
    """Separating axis test for two convex quads; gap > 0 lets them touch by that much."""
    for poly in (p, q):
        for i in range(4):
            ax, az = poly[i]
            bx, bz = poly[(i + 1) % 4]
            nx, nz = bz - az, ax - bx
            n = math.hypot(nx, nz) or 1.0
            nx, nz = nx / n, nz / n
            a = [nx * v[0] + nz * v[1] for v in p]
            b = [nx * v[0] + nz * v[1] for v in q]
            if max(a) <= min(b) + gap or max(b) <= min(a) + gap:
                return False
    return True


def _streets(town, grid):
    out = []
    for vertical, rows in ((True, grid['v']), (False, grid['h'])):
        for row in rows:
            c, a, b = row[:3]
            out.append(dict(v=vertical, c=c, a=a, b=b, m=grid['half'] + grid['walk'], half=grid['half'], main=len(row) > 3, town=town))
    return out


def _rect(s):
    if s['v']:
        return (s['c'] - s['m'], s['a'], s['c'] + s['m'], s['b'])
    return (s['a'], s['c'] - s['m'], s['b'], s['c'] + s['m'])


def _hit(a, b, m=0.1):
    return a[0] < b[2] - m and a[2] > b[0] + m and a[1] < b[3] - m and a[3] > b[1] + m


def _town(town, places):
    tid = town['id']
    rnd = seeded('lots', tid)
    streets = _streets(tid, GRID[tid])
    roads = [_rect(s) for s in streets]
    placed, lots = [], []

    for loc in sorted(places, key=lambda l: l['id']):
        w, d = LOT_ID.get(loc['id']) or LOT.get(loc['type'], (14, 20))
        best = None
        for h, vx, vz in ((0.0, 0, 1), (math.pi, 0, -1), (math.pi / 2, 1, 0), (-math.pi / 2, -1, 0)):
            ax, az = (d / 2, w / 2) if vx else (w / 2, d / 2)
            along, across = (loc['z'], loc['x']) if vx else (loc['x'], loc['z'])
            for s in streets:
                if s['v'] != bool(vx) or along < s['a'] + 2 or along > s['b'] - 2:
                    continue
                gap = (s['c'] - across) * (vx or vz) - s['m'] - d / 2
                # A place keeps its coordinates unless the pavement needs the ground, or the street is only a few metres off.
                if gap < -d or gap > 60:
                    continue
                shift = gap - 0.1 if gap < 45 else 0.0
                for slide in (0, 2, -2, 4, -4, 6, -6, 9, -9, 12, -12, 15, -15, 19, -19, 23, -23, 27, -27):
                    x, z = loc['x'] + vx * shift + (0 if vx else slide), loc['z'] + vz * shift + (slide if vx else 0)
                    r = (x - ax, z - az, x + ax, z + az)
                    bad = sum(_hit(r, q, 0.05) for q in roads + placed)
                    score = bad * 500 + abs(shift) + abs(slide) * 1.5 + max(0.0, gap - 14)
                    if best is None or score < best[0]:
                        best = (score, x, z, h, r, bad)
        if best is None:
            best = (0, loc['x'], loc['z'], 0.0, (loc['x'] - w / 2, loc['z'] - d / 2, loc['x'] + w / 2, loc['z'] + d / 2), 0)
        placed.append(best[4])
        lots.append(dict(id=loc['id'], town=tid, zone='residential' if loc['type'] in RESIDENTIAL else 'commercial', loc=loc['id'], x=best[1], z=best[2], w=w, d=d, h=best[3]))

    number = 0
    for s in sorted(streets, key=lambda q: not q['main']):
        for side in (-1, 1):
            u = s['a'] + 2.0
            while u < s['b'] - 8:
                mid = (s['c'] + side * 20, u + 8) if s['v'] else (u + 8, s['c'] + side * 20)
                away = math.hypot(mid[0] - town['x'], mid[1] - town['z']) / town['radius']
                dist = district(tid, *mid)
                if tid == 'west_dallas' or dist == 'swiss_avenue':
                    zone = 'residential'
                elif dist in ('railyards', 'west_end', 'market'):
                    zone = 'industrial' if rnd.random() < 0.6 else 'commercial'
                else:
                    zone = 'commercial' if away < (0.95 if tid == 'dallas' else 0.55 if tid == 'joplin' else 0.42) else 'residential'
                want = rnd.randint(26, 34) if dist == 'swiss_avenue' else rnd.randint(18, 26) if zone == 'industrial' else rnd.randint(9, 17) if zone == 'commercial' else rnd.randint(12, 17)
                deep = (34, 28, 22) if dist == 'swiss_avenue' else (26, 22, 18, 14)
                done = False
                for w in (want, max(8, int(want * 0.7)), 8):
                    for d in deep:
                        if u + w > s['b']:
                            continue
                        near, far = s['m'] + 0.1, s['m'] + 0.1 + d
                        lo, hi = (s['c'] + near, s['c'] + far) if side > 0 else (s['c'] - far, s['c'] - near)
                        r = (lo, u, hi, u + w) if s['v'] else (u, lo, u + w, hi)
                        x, z = (r[0] + r[2]) / 2, (r[1] + r[3]) / 2
                        if any(_hit(r, q, 0.05) for q in roads + placed) or math.hypot(x - town['x'], z - town['z']) > town['radius']:
                            continue
                        h = (-math.pi / 2 if side > 0 else math.pi / 2) if s['v'] else (math.pi if side > 0 else 0.0)
                        placed.append(r)
                        number += 1
                        lots.append(dict(id='%s_%03d' % (tid, number), town=tid, zone=zone, loc=None, x=x, z=z, w=w, d=d, h=h))
                        u += w + (1.4 if zone == 'residential' else 0.0 if zone == 'commercial' else 1.0)
                        done = True
                        break
                    if done:
                        break
                if not done:
                    u += 1.5
    return streets, lots


def _countryside(places, towns, links):
    by_id = {l['id']: l for l in places}
    out = []
    for loc in places:
        w, d = LOT_ID.get(loc['id']) or LOT.get(loc['type'], (24, 24))
        if not w:
            continue
        # Without the road plan the front looks along the first road that leaves the place.
        h = 0.0
        for a, b, _ in links:
            other = b if a == loc['id'] else a if b == loc['id'] else None
            target = by_id.get(other) or towns.get(other)
            if target:
                h = math.atan2(target['x'] - loc['x'], target['z'] - loc['z'])
                break
        out.append(dict(id=loc['id'], town=None, zone='site', loc=loc['id'], x=loc['x'], z=loc['z'], w=w, d=d, h=h))
    return out


def build_fallback():
    locations = read('locations.json')
    world = read('world.json')[0]
    towns = {l['id']: l for l in locations if l['type'] == 'town'}
    places = [l for l in locations if l['type'] != 'town']
    lots, streets, used = [], [], set()
    for tid, town in towns.items():
        inside = [l for l in places if math.hypot(l['x'] - town['x'], l['z'] - town['z']) < town['radius']]
        used.update(l['id'] for l in inside)
        s, l = _town(town, inside)
        streets += s
        lots += l
    lots += _countryside([l for l in places if l['id'] not in used], towns, world['roads'])
    return dict(source='grid', lots=lots, streets=streets)


def _strip(ax, ay, bx, by, half):
    """The rectangle round a piece of road."""
    n = math.hypot(bx - ax, by - ay) or 1.0
    nx, ny = -(by - ay) / n * half, (bx - ax) / n * half
    return [(ax + nx, ay + ny), (bx + nx, by + ny), (bx - nx, by - ny), (ax - nx, ay - ny)]


# The generator only knows shops and smithies, which gave Grapevine six tyre dealers on one street. A cotton town of 900 people has one of each. Kinds as in KINDS of
# world_buildings_design.py.
# Trades of single lots, where the generator's choice is wrong. The business blocks are dealt in tools/worldgen/towns.py (CORE).
# docs/HISTORY.md, "Places": there was no oil west of Dallas, so what stands on those lots pumps water.
KIND_OF = {'country_oil_derrick_%s' % n: 'windmill' for n in ('017', '021', '024', '085', '097', '182')}
# Gibsland had thirteen feed stores in one village.
KIND_OF.update(gibsland_main_street_008='hardware', gibsland_main_street_020='drygoods', gibsland_church_street_002='doctor_office', gibsland_church_street_005='sawmill_office', gibsland_church_street_010='livery', gibsland_depot_lane_004='cotton_house')
# The weakest stretches of the main streets (tools/worldgen/streets.py --weak): among houses that all look alike there is a corner shop now, as there was.
_n = lambda street, **kinds: {'%s_%s' % (street, k[1:]): v for k, v in kinds.items()}
KIND_OF.update({
    **_n('dallas_harwood_street', _003='drugstore'), **_n('dallas_akard_street', _001='cafe', _005='grocer', _008='barber', _010='bakery', _012='laundry'), **_n('dallas_houston_street', _001='grocer', _003='barber', _005='cafe'),
    **_n('dallas_elm_street', _015='watchmaker'), **_n('dallas_commerce_street', _003='garage', _013='cafe', _027='cafe'),
    **_n('gibsland_depot_lane', _001='cafe', _002='laundry'), **_n('gibsland_bayou_street', _003='grocer', _004='shoeshine', _006='hardware'), **_n('gibsland_main_street', _022='butcher', _024='cafe', _025='grocer'), **_n('grapevine_dooley_street', _003='shoeshine'),
    **_n('west_dallas_eagle_ford_road', _001='grocer', _005='cafe', _008='barber', _010='garage', _012='grocer', _013='laundry', _016='cafe', _015='shoeshine', _020='feed_store', _026='garage', _027='grocer', _029='cafe', _032='barber', _037='pool_hall'),
    **_n('boise_city_main_street', _020='office', _023='cafe', _022='house'), **_n('boise_city_railroad_avenue', _003='office', _004='barber', _006='pool_hall', _007='garage', _010='cafe', _011='garage'),
})
# Houses of the city that can be entered besides those the dice choose (`enter` in DISTRICTS); in other towns shops that have not failed.
OPENED = {
    *_n('dallas_harwood_street', _001=1, _003=1, _005=1, _007=1, _011=1), *_n('dallas_akard_street', _001=1, _002=1, _005=1, _007=1, _008=1, _010=1, _012=1, _017=1, _028=1, _036=1, _040=1, _049=1, _050=1, _051=1),
    *_n('dallas_houston_street', _001=1, _003=1, _005=1, _006=1, _017=1), *_n('dallas_elm_street', _014=1, _015=1), *_n('dallas_commerce_street', _001=1, _002=1, _003=1, _006=1, _007=1, _010=1, _012=1, _013=1, _015=1, _019=1, _027=1, _038=1, _041=1, _042=1, _045=1),
    *_n('dallas_good_street', _031=1), *_n('boise_city_dust_street', _003=1), *_n('boise_city_main_street', _012=1, _015=1, _016=1, _018=1, _019=1, _020=1, _023=1, _022=1), *_n('boise_city_railroad_avenue', _002=1, _003=1, _004=1, _005=1, _006=1, _007=1, _010=1, _012=1, _013=1), *_n('gibsland_main_street', _014=1),
}
# More to see and to use on the pavement of these streets (edges of network.json that begin so) and in the gaps between their houses: (at the kerb, in the gaps). bc/world_buildings_town.py
# puts them where nothing is in the way.
_city, _poor, _village = ('news_stand', 'sandwich_board', 'bench_wood', 'phone_booth', 'crate', 'milk_can', 'letter_box'), ('barrel', 'crate', 'oil_drum', 'bench_wood', 'tire_stack'), ('barrel', 'milk_can', 'bench_wood', 'crate', 'sandwich_board')
LIVELIER = {
    **{'dallas_harwood_street_%02d' % i: (('bench_wood', 'letter_box', 'milk_can', 'news_stand'), ('garden_bench', 'iron_fence', 'hedge')) for i in (1, 2, 3)}, **{'dallas_akard_street_%02d' % i: (_city, ('garden_bench', 'picket_fence', 'market_stall_b')) for i in (1, 2, 3)},
    **{'dallas_houston_street_%02d' % i: (_city, ('garden_bench', 'picket_fence', 'market_stall_b')) for i in (1, 2)}, 'dallas_akard_street_08': (_city, ('market_stall', 'crate_stack')), **{'dallas_elm_street_%02d' % i: (_city, ('market_stall_b',)) for i in (3, 4, 5, 6)},
    'dallas_commerce_street_01': (_city, ('crate_stack', 'market_stall_b')), 'dallas_commerce_street_03': (_city, ('crate_stack', 'market_stall_b')), 'dallas_akard_street_06': (_city, ('market_stall_b',)),
    'gibsland_depot_lane': (_village, ('farm_wagon', 'market_stall', 'picket_fence', 'wood_pile')), 'gibsland_bayou_street': (_village, ('rowboat', 'market_stall_b', 'picket_fence', 'wood_pile')), 'gibsland_main_street_03': (_village, ('market_stall', 'picket_fence', 'farm_wagon')),
    # The game begins at this corner. One barrel here, one crate there and two metres of fence round nothing looked like a box of toys. None: nothing stands there.
    'grapevine_dooley_street': (('bench_wood', 'hitching_rail', None, None, None), ('wood_pile', 'wood_pile', 'market_stall_b', None, None, None, None, None)), 'boise_city_main_street_04': (_village, ('dust_drift_wall', 'farm_wagon', 'fence_rail')), 'boise_city_railroad_avenue': (_village, ('dust_drift_wall', 'farm_wagon', 'crate_stack')),
    'west_dallas_eagle_ford_road': (_poor, ('jalopy_camp', 'market_stall', 'fence_rail', 'wagon_old', 'wood_pile', 'market_stall_b')), 'kilgore_main_street': ((), ('market_stall_b', 'pipe_stack', 'crate_stack')), 'kilgore_drillers_row': ((), ('market_stall', 'pipe_stack', 'crate_stack')),
    'kilgore_derrick_street': ((), ('market_stall_b', 'crate_stack')), 'joplin_main_street': ((), ('market_stall_b', 'crate_stack')), 'joplin_second_street': ((), ('market_stall', 'crate_stack')), 'stringtown': ((), ('farm_wagon', 'market_stall', 'fence_rail', 'wood_pile')),
}
# Lots that history needs otherwise than the generator dealt them: metres on the map (x east, z south). None: the ground has gone to the neighbour.
CHANGED = {
    # The Magnolia Building takes the corner of Akard and Commerce Street and the lot beside it.
    'dallas_akard_street_038': dict(kind='magnolia', x=146.2, z=779.65, w=37.2, d=20.9, floors=3),
    'dallas_akard_street_039': None,
    # The county courthouse of 1926 at the middle crossing of Boise City. It stood in a square of its own; ours has the corner and the empty ground beside it.
    # The Connor Hotel, the pride of Joplin, at Fourth and Main.
    'joplin_main_street_027': dict(kind='connor', floors=8),
    'boise_city_main_street_013': dict(kind='county_courthouse', z=-1028.0, w=25.0, floors=2),
}
# Things without ground of their own in lots.json: the terrain stays as it is, they stand on what is there. id: kind, x, z, yaw (0 looks north), width, depth, town.
SITES = {
    # More than eleven hundred wells stood inside the town of Kilgore, between the houses. Clear of every place the missions name.
    'kilgore_well_01': ('kilgore_well', 925, 740, 0, 16.0, 16.0, 'kilgore'),
    'kilgore_well_02': ('kilgore_well', 925, 760, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_03': ('kilgore_well', 924, 786, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_04': ('kilgore_well', 911, 808, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_05': ('kilgore_well', 925, 880, 270, 16.0, 16.0, 'kilgore'),
    'kilgore_well_06': ('kilgore_well', 924, 906, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_07': ('kilgore_well', 1024, 811, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_08': ('kilgore_well', 1004, 874, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_09': ('kilgore_well', 1037, 879, 0, 16.0, 16.0, 'kilgore'),
    'kilgore_well_10': ('kilgore_well', 996, 738, 0, 16.0, 16.0, 'kilgore'),
    'kilgore_well_11': ('kilgore_well', 1024, 737, 180, 16.0, 16.0, 'kilgore'),
    'kilgore_well_12': ('kilgore_well', 1005, 917, 270, 16.0, 16.0, 'kilgore'),
    'kilgore_camp_01': ('tent_camp', 906, 790, 0, 14.0, 13.0, 'kilgore'), 'kilgore_camp_02': ('tent_camp', 908, 888, 90, 14.0, 13.0, 'kilgore'), 'kilgore_camp_03': ('tent_camp', 1022, 893, 180, 14.0, 13.0, 'kilgore'),
    'kilgore_camp_04': ('tent_camp', 1042, 810, 270, 14.0, 13.0, 'kilgore'),
    # One sight each for the long empty stretches of road (SIGHTS in world_buildings_design.py), clear of every place of the missions.
    'road_melon_stand': ('melon_stand', -1081, 370, 178, 17.0, 15.0, None),
    'road_camp_meeting': ('camp_meeting', -1261, 248, 342, 19.0, 15.0, None),
    'road_farm_sale': ('farm_sale', -903, 108, 336, 18.0, 16.0, None),
    'road_burnt_farm': ('burnt_farm', -923, 1913, 270, 16.0, 14.0, None),
    'road_loading_pens': ('loading_pens', -880, 1607, 135, 26.0, 19.0, None),
    'road_barnstormer': ('barnstormer', -1377, 626, 343, 23.0, 20.0, None),
    'road_going_west': ('going_west', -1706, 707, 341, 15.0, 13.0, None),
    'road_caboose_home': ('caboose_home', 436, -773, 342, 24.0, 12.0, None),
    'road_cotton_queue': ('cotton_queue', -230, 1202, 204, 25.0, 11.0, None),
    'road_old_watch': ('old_watch', 827, 1795, 180, 28.0, 14.0, None),
    'road_prison_graves': ('prison_graves', 396, 1997, 85, 15.0, 14.0, None),
    'road_sand_wagon': ('sand_wagon', -988, -934, 354, 17.0, 12.0, None),
    'road_pipeline_crew': ('pipeline_crew', 442, 1264, 354, 28.0, 20.0, None),
    # The smallest jail in the game, of 1909, and the depot of the Cotton Belt, by which Grapevine lived.
    'grapevine_calaboose': ('calaboose', -618, 78, 0, 4.0, 5.5, 'grapevine'), 'grapevine_depot': ('cotton_belt', -612, 122, 0, 76.0, 36.0, 'grapevine'),
    # Two railroads crossed at Gibsland and made the town.
    'gibsland_depot': ('rail_crossing', 1663, 1565, 90, 76.0, 76.0, 'gibsland'),
    'kilgore_flare_01': ('gas_flare', 896, 772, 0, 8.0, 8.0, 'kilgore'), 'kilgore_flare_02': ('gas_flare', 1052, 846, 0, 8.0, 8.0, 'kilgore'),
    'kilgore_tanks_01': ('oil_yard', 902, 748, 90, 14.0, 10.0, 'kilgore'), 'kilgore_tanks_02': ('oil_yard', 1050, 898, 90, 14.0, 10.0, 'kilgore'),
}


def on_the_ground():
    """SITES as lots. Their height is that of the ground in their middle."""
    try:
        from .world_buildings_compile import Ground
    except ImportError:
        from world_buildings_compile import Ground
    ground, out = Ground(), []
    for lid, (kind, x, z, yaw, w, d, town) in SITES.items():
        out.append(dict(id=lid, loc=None, town=town, district=town or 'country', zone='site', kind=kind, x=-float(z), y=float(x), z=ground.at(-z, x) or 0.0, yaw=yaw % 360.0, w=w, d=d, edge=None, floors=0, drop=0.0, corner=False))
    return out


def from_generator():
    """Content/Data/World/lots.json and network.json, written by tools/worldgen (docs/unreal/worldgen.md)."""
    data, net = read('World/lots.json'), read('World/network.json')
    if not data or not net:
        return None
    lots = []
    for l in data['lots']:
        zone = {'mansion': 'mansion', 'civic': 'commercial'}.get(l['zone'], l['zone'])
        lots.append(dict(id=l['id'], loc=l.get('location'), town=None if l['town'] == 'country' else l['town'], district=l.get('district') or l['town'], zone=zone, kind=KIND_OF.get(l['id'], l.get('kind')), x=l['pos'][0] / 100.0, y=l['pos'][1] / 100.0, z=l['pos'][2] / 100.0, yaw=l['yaw'] % 360,
                         w=l['w'] / 100.0, d=l['d'] / 100.0, edge=l.get('edge'), floors=l.get('floors'), drop=l.get('drop', 0) / 100.0, corner=bool(l.get('corner'))))
    for lid, new in CHANGED.items():
        lot = next((l for l in lots if l['id'] == lid), None)
        if lot and new:
            new = dict(new)
            lot.update(x=-new.pop('z', -lot['x']), y=new.pop('x', lot['y']), **new)
        elif lot:
            lots.remove(lot)
    lots += on_the_ground()
    streets = []
    for e in net['edges']:
        p = e['pts']
        streets.append(dict(id=e.get('name') or str(e['id']), town=e.get('town'), quads=[_strip(a[0] / 100.0, a[1] / 100.0, b[0] / 100.0, b[1] / 100.0, e['half'] / 100.0) for a, b in zip(p, p[1:])]))
    return dict(source='worldgen', lots=lots, streets=streets)


def load():
    plan = from_generator()
    if plan:
        return plan
    plan = build_fallback()
    for lot in plan['lots']:
        lot['district'] = district(lot['town'], lot['x'], lot['z']) if lot['town'] else 'country'
    for i, s in enumerate(plan['streets']):
        a, b = ((s['c'], s['a']), (s['c'], s['b'])) if s['v'] else ((s['a'], s['c']), (s['b'], s['c']))
        # Unreal axes: x = -z, y = x.
        s.update(id='%s_%d' % (s['town'], i), quads=[_strip(-a[1], a[0], -b[1], b[0], s['half'])])
    return plan
