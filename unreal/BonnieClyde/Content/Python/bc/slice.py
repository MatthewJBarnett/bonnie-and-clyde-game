"""A piece of the real map by itself: Grapevine, the two roads out of it, the corner of Dallas where Knuckles Doyle waits, and the Barrow filling station to hide in.
Made for the first complete job, the bank of Grapevine (docs/unreal/slice.md).

A second stage, L_WestDallas, does the same for the first chapters of the story.

In the editor:  BC.Slice  or  BC.Slice st_01_hot_chocolate  builds what it needs once and starts it. By hand:  import build_all; build_all.run(['slice'])
Everything stands at its real coordinates and height, because missions, law, traffic and residents look places up in the map data. The ground is a plain sheet cut from the
same height map; the buildings are the real ones of bc/world_buildings.py, made of boxes where the art has not been imported. Nothing here waits for the terrain or the art:
what is missing is a line that begins with "slice:" in the log, never an error.

Outside of Unreal:  python3 Content/Python/bc/slice.py  works out the same plan and checks it."""
import array
import heapq
import itertools
import json
import math
import os
import random
import struct
import sys
import zlib

try:
    import unreal
except ImportError:
    unreal = None

FOLDER = '/Game/Generated/Slice'
if unreal:
    CONTENT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
    WORK = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport', 'slice')
else:
    CONTENT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    WORK = os.environ.get('BC_SLICE_WORK', '')
DATA = os.path.join(CONTENT, 'Data')

# Each stage is a map of its own. start: where the players stand, in front of the door. needed: buildings that must be there. stops: other places with ground.
# ways: roads between places. fine: where the ground has a point every metre.
STAGES = {
    'L_Grapevine': dict(start='dallas_boxing', needed=('dallas_boxing', 'grapevine_bank', 'grapevine_store', 'barrow_station', 'dallas_police',
                                # For the hours around the bank job (docs/unreal/first-hour.md): somebody who buys stolen things, guns, an evening, and two more jobs.
                                'west_dallas_scrap', 'west_dallas_church', 'hoover_camp', 'dallas_guns', 'dallas_theatre', 'dallas_speakeasy', 'dallas_station'), stops=('grapevine_road',), town='grapevine', fine='grapevine_bank',
                        ways=(('dallas_hotel', 'dallas_station'), ('west_dallas_store', 'hoover_camp'), ('dallas_boxing', 'grapevine_bank'), ('grapevine_bank', 'grapevine_road'), ('grapevine_store', 'west_dallas'), ('dallas_boxing', 'barrow_station'), ('west_dallas', 'barrow_station'), ('dallas_boxing', 'dallas_police'))),
    # The first three chapters of the story: the cafe, Nell's kitchen, the levee road, Swiss Avenue, Emma's house, the jail, the freight yard, the Star.
    'L_WestDallas': dict(start='dallas_cafe', needed=('dallas_cafe', 'west_dallas_store', 'parker_house', 'dallas_mansion', 'dallas_court', 'dallas_station', 'barrow_station', 'dallas_garage', 'dallas_jazz', 'dallas_police'),
                         stops=('cement_works', 'love_field'), town='west_dallas', fine='west_dallas_store',
                         ways=(('dallas_cafe', 'west_dallas_store'), ('west_dallas_store', 'cement_works'), ('cement_works', 'dallas_mansion'), ('west_dallas_store', 'parker_house'), ('dallas_cafe', 'dallas_court'), ('dallas_court', 'dallas_mansion'),
                               ('dallas_court', 'dallas_station'), ('barrow_station', 'dallas_garage'), ('dallas_garage', 'dallas_jazz'), ('dallas_cafe', 'dallas_police'), ('dallas_mansion', 'parker_house'), ('dallas_jazz', 'love_field'))),
    # The dance, the highway to the state line, and Emma's kitchen at the end.
    'L_Stringtown': dict(start='stringtown_dance', needed=('stringtown_dance', 'state_line_store', 'parker_house'), stops=(), town='stringtown', fine='stringtown_dance',
                         ways=(('stringtown_dance', 'state_line_store'),)),
}
MARGIN = 26000          # cm of ground on both sides of the roads people drive; the police come from up to 210 m
STEP = 2                # metres between two points of the ground; 1 near Main Street of Grapevine, so that ruts can exist
FINE = 14000            # cm around the bank
TILE = 128              # metres; small tiles keep the paths of people cheap to work out
ORIGIN, GRID = -252000.0, 5041      # as in FBCWorldData
COLOURS = {'Ground': (0.21, 0.16, 0.10, 0.96), 'Street': (0.30, 0.25, 0.19, 0.9), 'Walk': (0.38, 0.36, 0.33, 0.85), 'Deck': (0.24, 0.17, 0.11, 0.85)}


def log(text):
    unreal.log('slice: ' + text) if unreal else print(text)


def warn(text):
    unreal.log_warning('slice: ' + text) if unreal else print('warning: ' + text)


def read(*name):
    with open(os.path.join(DATA, *name), encoding='utf-8') as f:
        return json.load(f)


# ================================================================ the plan, plain Python
class Heights:
    """Rows of the height map, read when they are asked for."""

    def __init__(self):
        with open(os.path.join(DATA, 'World', 'height.bcz'), 'rb') as f:
            data = f.read()
        self.width, self.height, size, delta, raw, packed = struct.unpack('<6i', data[4:28])
        if data[:4] != b'BCZ1' or size != 2 or self.width != GRID:
            raise RuntimeError('height.bcz is not what it was')
        self.bytes, self.delta, self.rows, self.road = zlib.decompress(data[28:28 + packed]), delta == 1, {}, {}

    def row(self, y):
        if y not in self.rows:
            a = array.array('H')
            a.frombytes(self.bytes[y * self.width * 2:(y + 1) * self.width * 2])
            if sys.byteorder == 'big':
                a.byteswap()
            self.rows[y] = [v & 0xffff for v in itertools.accumulate(a)] if self.delta else a
        return self.rows[y]

    def at(self, ix, iy):
        """Centimetres, at a point of the map's own one metre grid: the road where there is one, else the land."""
        road = self.road.get((ix, iy))
        return road if road is not None else self.row(min(max(iy, 0), self.height - 1))[min(max(ix, 0), self.width - 1)] * 100.0 / 256.0

    def pave(self, plan):
        """The land lies 16 to 20 cm under the roads of network.json, to make room for the road meshes of BCRoadBuilder. A slice has none, so its ground itself rises to the road (pavements: walks()):
        the height of the network in the middle, seven centimetres less at the edges. Lanes, traffic and the law reckon with that height."""
        found = {}
        for e in plan.roads.edges:
            # Beside a pavement the street goes on under it, or its edge would fall into the ditch that the land leaves there.
            half, more = e['half'], 130 if e.get('walk') else 0
            for a, b in zip(e['pts'], e['pts'][1:]):
                low = [math.ceil((min(a[k], b[k]) - half - more - ORIGIN) / 100) for k in (0, 1)]
                high = [int((max(a[k], b[k]) + half + more - ORIGIN) / 100) for k in (0, 1)]
                if high[0] < plan.x0 or low[0] > plan.x1 or high[1] < plan.y0 or low[1] > plan.y1:
                    continue
                dx, dy = b[0] - a[0], b[1] - a[1]
                size = dx * dx + dy * dy
                if size < 1:
                    continue
                for ix in range(low[0], high[0] + 1):
                    for iy in range(low[1], high[1] + 1):
                        x, y = ORIGIN + ix * 100 - a[0], ORIGIN + iy * 100 - a[1]
                        t = min(max((x * dx + y * dy) / size, 0), 1)
                        away = math.hypot(x - t * dx, y - t * dy)
                        if away <= half + more:
                            z = a[2] + (b[2] - a[2]) * t - 7.0 * min(away / half, 1.0) ** 2 - (0 if away <= half else 1.5)
                            if z > found.get((ix, iy), -1e9):
                                found[ix, iy] = z
        # Bridges stay in the air: they get a deck.
        self.road = {key: z for key, z in found.items() if abs(z - self.at(*key)) < 50}

    def near(self, x, y):
        u, v = min(max((x - ORIGIN) / 100, 0), GRID - 1.001), min(max((y - ORIGIN) / 100, 0), GRID - 1.001)
        i, j = int(u), int(v)
        a, b = u - i, v - j
        return (self.at(i, j) * (1 - a) + self.at(i + 1, j) * a) * (1 - b) + (self.at(i, j + 1) * (1 - a) + self.at(i + 1, j + 1) * a) * b


class Rough:
    """When height.bcz cannot be read: every spot is as high as the nearest road, in steps of eight metres."""

    def __init__(self, network):
        self.points, self.known = [p for e in network['edges'] for p in e['pts']], {}

    def at(self, ix, iy):
        key = ix // 8, iy // 8
        if key not in self.known:
            x, y = ORIGIN + key[0] * 800 + 400, ORIGIN + key[1] * 800 + 400
            self.known[key] = min(self.points, key=lambda p: (p[0] - x) ** 2 + (p[1] - y) ** 2)[2] - 3
        return self.known[key]

    def near(self, x, y):
        return self.at(int((x - ORIGIN) / 100), int((y - ORIGIN) / 100))


def flat(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


class Roads:
    def __init__(self, network):
        self.nodes = {n['id']: n for n in network['nodes']}
        self.edges = network['edges']
        self.next = {}
        for e in self.edges:
            length = sum(flat(a, b) for a, b in zip(e['pts'], e['pts'][1:]))
            self.next.setdefault(e['a'], []).append((e['b'], length, e))
            self.next.setdefault(e['b'], []).append((e['a'], length, e))

    def node(self, x, y):
        return min(self.nodes.values(), key=lambda n: flat(n['pos'], (x, y)))['id']

    def between(self, a, b):
        """The edges of the shortest way."""
        best, via, todo = {a: 0.0}, {}, [(0.0, a)]
        while todo:
            cost, here = heapq.heappop(todo)
            if here == b:
                break
            if cost > best[here]:
                continue
            for there, length, edge in self.next.get(here, ()):
                if cost + length < best.get(there, 1e18):
                    best[there], via[there] = cost + length, (here, edge)
                    heapq.heappush(todo, (cost + length, there))
        out = []
        while b in via:
            b, edge = via[b]
            out.append(edge)
        return out[::-1]


class Plan:
    """What is built: a rectangle of ground in grid steps, the lots with houses on them, and where people start."""

    def __init__(self, stage='L_Grapevine'):
        self.stage, self.map, plan = stage, FOLDER + '/' + stage, STAGES[stage]
        # The first stage keeps its things where they were.
        self.folder = FOLDER if stage == 'L_Grapevine' else FOLDER + '/' + stage[2:]
        self.begin, self.needed, self.town, self.centre = plan['start'], plan['needed'], plan['town'], plan['fine']
        self.stops = self.needed + plan['stops']
        places = {p['id']: (p['ux'], p['uy']) for p in read('locations.json')}
        missing = [i for i in {*self.stops, *(i for way in plan['ways'] for i in way)} if i not in places]
        if missing:
            raise RuntimeError('not in locations.json: ' + ', '.join(missing))
        self.places = places
        self.roads = Roads(read('World', 'network.json'))
        node = lambda i: self.roads.node(*places[i])
        ways = {}
        for a, b in plan['ways']:
            for e in self.roads.between(node(a), node(b)):
                ways[e['id']] = e
        self.ways = list(ways.values())
        points = [p for e in self.ways for p in e['pts']] + [places[i] for i in self.stops]
        snap = lambda v, up: int((math.ceil if up else math.floor)((v - ORIGIN) / 100 / TILE)) * TILE
        self.x0, self.x1 = snap(min(p[0] for p in points) - MARGIN, 0), snap(max(p[0] for p in points) + MARGIN, 1)
        self.y0, self.y1 = snap(min(p[1] for p in points) - MARGIN, 0), snap(max(p[1] for p in points) + MARGIN, 1)
        # Whole tiles far from every road are left out.
        line = [p for e in self.ways for p in e['pts'][::2]] + [places[i] for i in self.stops]
        self.tiles = []
        for tx in range(self.x0, self.x1, TILE):
            for ty in range(self.y0, self.y1, TILE):
                middle = (ORIGIN + (tx + TILE / 2) * 100, ORIGIN + (ty + TILE / 2) * 100)
                if min(flat(middle, p) for p in line) < MARGIN + TILE * 71:
                    self.tiles.append((tx, ty))
        self.lots = self._lots(line)
        self.key_lots = [l['id'] for l in read('World', 'lots.json')['lots'] if l.get('location') in self.needed]
        self.start = self._start()
        self.cellars = [b for b in read('buildings.json') if b['lot'] in set(self.lots) and b.get('enter') and any(m['l'] < 0 for m in b.get('rooms', ()))]
        self.fine = {t for t in self.tiles if flat((ORIGIN + (t[0] + TILE / 2) * 100, ORIGIN + (t[1] + TILE / 2) * 100), places[self.centre]) < FINE}

    def _lots(self, line):
        """Whole Grapevine, and every house somebody passes: where the plan has a house and the map has none, its tills and beds would stand in the open."""
        out = []
        for lot in read('World', 'lots.json')['lots']:
            place = lot.get('location')
            close = min(flat(lot['pos'], p) for p in line)
            if place in self.needed or lot['town'] == self.town or flat(lot['pos'], self.places[self.begin]) < 11000 or close < 3500:
                out.append(lot['id'])
        return out

    def _start(self):
        """On the pavement in front of the gym, looking at the street, where the cars are parked: x, y, yaw."""
        for b in read('buildings.json'):
            if b.get('loc') == self.begin:
                door = next((d for d in b['doors'] if d.get('main')), None)
                yaw = math.radians(b['yaw'])
                x, y = (door['x'], door['y']) if door else (b['d'] / 2, 0)
                out = (math.copysign(1, x), 0) if not door or door['ax'] == 'y' else (0, math.copysign(1, y))
                x, y = x + out[0] * 420, y + out[1] * 420
                turn = lambda u, v: (u * math.cos(yaw) - v * math.sin(yaw), u * math.sin(yaw) + v * math.cos(yaw))
                at, away = turn(x, y), turn(*out)
                return b['x'] + at[0], b['y'] + at[1], math.degrees(math.atan2(away[1], away[0]))
        x, y = self.places[self.begin]
        return x, y, 0.0


def paint(plan, step=STEP):
    """Which cells of the ground are street or nothing: {(ix, iy): 'Street' or None} by the lower corner, in grid steps. None is a cellar under a house with a floor of its own."""
    out = {}
    for e in plan.roads.edges:
        half, walk = e['half'], e.get('walk', 0)
        reach = half + walk
        for a, b in zip(e['pts'], e['pts'][1:]):
            low = [int((min(a[k], b[k]) - reach - ORIGIN) / 100) // step * step for k in (0, 1)]
            high = [int((max(a[k], b[k]) + reach - ORIGIN) / 100) for k in (0, 1)]
            if high[0] < plan.x0 or low[0] > plan.x1 or high[1] < plan.y0 or low[1] > plan.y1:
                continue
            dx, dy = b[0] - a[0], b[1] - a[1]
            length = dx * dx + dy * dy or 1.0
            for ix in range(low[0], high[0] + 1, step):
                for iy in range(low[1], high[1] + 1, step):
                    x, y = ORIGIN + (ix + step / 2) * 100, ORIGIN + (iy + step / 2) * 100
                    t = min(max(((x - a[0]) * dx + (y - a[1]) * dy) / length, 0), 1)
                    away = math.hypot(x - a[0] - t * dx, y - a[1] - t * dy)
                    if away <= half + (80 if walk else 0):
                        out[ix, iy] = 'Street'
    for b in plan.cellars:
        # Only cells that lie wholly under the house, so that no gap shows along the wall.
        c, d = math.cos(math.radians(b['yaw'])), math.sin(math.radians(b['yaw']))
        reach = math.hypot(b['w'], b['d']) / 2
        low, high = [int((b[k] - reach - ORIGIN) / 100) // step * step for k in 'xy'], [int((b[k] + reach - ORIGIN) / 100) for k in 'xy']
        margin = step * 71 + 20
        for ix in range(low[0], high[0] + 1, step):
            for iy in range(low[1], high[1] + 1, step):
                x, y = ORIGIN + (ix + step / 2) * 100 - b['x'], ORIGIN + (iy + step / 2) * 100 - b['y']
                if abs(x * c + y * d) < b['d'] / 2 - margin and abs(y * c - x * d) < b['w'] / 2 - margin:
                    out[ix, iy] = None
    return out


FAR = (0.0, 1000.0)     # texture coordinates of ground that no road is near


def beside(plan, step=STEP):
    """Where a corner of the ground lies on its road, in metres: (across from the middle, half the width of the road). The Road part of M_BC_Layered draws ruts, loose stones
    and washed-out edges from it. Where roads cross nobody drives in lines: FAR."""
    out = {}
    for e in plan.roads.edges:
        half = e['half']
        reach = half + e.get('walk', 0) + 300
        for a, b in zip(e['pts'], e['pts'][1:]):
            low = [int((min(a[k], b[k]) - reach - ORIGIN) / 100) // step * step for k in (0, 1)]
            high = [int((max(a[k], b[k]) + reach - ORIGIN) / 100) + step for k in (0, 1)]
            if high[0] < plan.x0 or low[0] > plan.x1 + step or high[1] < plan.y0 or low[1] > plan.y1 + step:
                continue
            dx, dy = b[0] - a[0], b[1] - a[1]
            size = math.hypot(dx, dy)
            if size < 1:
                continue
            dx, dy = dx / size, dy / size
            # The same side counts as left whichever way the road was drawn, or the ruts would change sides from one piece to the next.
            turn = 1 if dx > 1e-6 or abs(dx) <= 1e-6 and dy > 0 else -1
            for ix in range(low[0], high[0] + 1, step):
                for iy in range(low[1], high[1] + 1, step):
                    x, y = ORIGIN + ix * 100 - a[0], ORIGIN + iy * 100 - a[1]
                    t = min(max(x * dx + y * dy, 0), size)
                    away = math.hypot(x - t * dx, y - t * dy)
                    if away > reach:
                        continue
                    side = (y * dx - x * dy) * turn
                    row = (away - half, math.copysign(away, side) / 100, half / 100, dx * turn, dy * turn)
                    have = out.get((ix, iy))
                    if have and row[0] < 100 and have[0] < 100 and abs(have[3] * row[4] - have[4] * row[3]) > .5:
                        out[ix, iy] = (min(have[0], row[0]), *FAR, row[3], row[4])
                    elif not have or row[0] < have[0] and have[2] != FAR[1]:
                        out[ix, iy] = row
    return {key: row[1:3] for key, row in out.items()}


class Sheet:
    """Triangles by material, written as a GLB. Unreal X north, Y east, Z up in centimetres is glTF Z, -X, Y in metres."""

    def __init__(self, x, y, z):
        self.at, self.slots, self.colours = (x, y, z), {}, {}

    def slot(self, name):
        return self.slots.setdefault(name, (array.array('f'), array.array('f'), array.array('I'), array.array('f')))

    def vertex(self, name, x, y, z, normal, uv=FAR, grown=(1.0, 1.0)):
        # grown: how much bare soil and how much dry grass lies here, for the layers B and C of the ground (class Grown).
        self.colours.setdefault(name, array.array('f')).extend((*grown, 1.0, 1.0))
        points, normals, _, places = self.slot(name)
        # Two sets of texture coordinates. The first counts metres of ground, two to a unit: no material reads it, but the engine reckons from it how sharp a picture has to be.
        # The second is the place on the road; when that stood first, every street got the smallest pictures there are.
        places.extend(uv)
        points.extend((-(y - self.at[1]) / 100, (z - self.at[2]) / 100, (x - self.at[0]) / 100))
        normals.extend((-normal[1], normal[2], normal[0]))
        return len(points) // 3 - 1

    def write(self, path):
        views, accessors, primitives, blob = [], [], [], bytearray()

        def add(data, target, component, kind, count, **more):
            views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data) * 4, target=target))
            blob.extend(data.tobytes())
            accessors.append(dict(bufferView=len(views) - 1, componentType=component, type=kind, count=count, **more))
            return len(accessors) - 1
        names = sorted(self.slots)
        for n, name in enumerate(names):
            points, normals, index, places = self.slots[name]
            low, high = [min(points[k::3]) for k in range(3)], [max(points[k::3]) for k in range(3)]
            primitives.append(dict(attributes=dict(POSITION=add(points, 34962, 5126, 'VEC3', len(points) // 3, min=low, max=high), NORMAL=add(normals, 34962, 5126, 'VEC3', len(normals) // 3), COLOR_0=add(self.colours[name], 34962, 5126, 'VEC4', len(points) // 3), TEXCOORD_0=add(array.array('f', (v / 2 + (points[i + 1] / 2 if i % 3 == 0 else 0) for i, v in enumerate(points) if i % 3 != 1)), 34962, 5126, 'VEC2', len(points) // 3), TEXCOORD_1=add(places, 34962, 5126, 'VEC2', len(places) // 2)),
                                   indices=add(index, 34963, 5125, 'SCALAR', len(index)), material=n))
        doc = dict(asset=dict(version='2.0', generator='bc/slice.py'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name='body', mesh=0)], meshes=[dict(name='body', primitives=primitives)],
                   materials=[dict(name=name) for name in names], buffers=[dict(byteLength=len(blob))], bufferViews=views, accessors=accessors)
        text = json.dumps(doc, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        with open(path, 'wb') as f:
            f.write(struct.pack('<4sII', b'glTF', 2, 12 + 8 + len(text) + 8 + len(blob)) + struct.pack('<I4s', len(text), b'JSON') + text + struct.pack('<I4s', len(blob), b'BIN\0') + blob)


class Grown:
    """What the painted map says about each metre of ground: soil, dry grass, green grass. Until 31 December the ground of a slice knew nothing of it and was a third dry grass and two thirds
    soil everywhere. At the end of May, after rain, new grass comes up in patches between the stalks of last year, with bare earth between, on paths, at walls and under trees."""
    BARE = dict(Packed=1.0, Soil_Red=.8, Soil_Brown=.8, Sand=1.0, Gravel=1.0, Mud=.8, Field=.75)
    # What stands against them in the material: the 'A Amount' of MI_Ground (bc/stage.py).
    GREEN = .6

    def __init__(self):
        self.maps = {name: self.read(name) for name in ('Grass_Lush', 'Grass_Dry', *self.BARE)}
        self.known, self.shade = {}, {}
        try:
            self.trees()
        except Exception as e:
            warn(f'no bare earth under the trees: {e}')

    @staticmethod
    def read(name):
        with open(os.path.join(DATA, 'World', f'weight_{name}.bcz'), 'rb') as f:
            data = f.read()
        width, height, size, delta, raw, packed = struct.unpack('<6i', data[4:28])
        if data[:4] != b'BCZ1' or size != 1 or width != GRID:
            raise RuntimeError(f'weight_{name}.bcz is not what it was')
        return zlib.decompress(data[28:28 + packed]), delta == 1, {}

    def trees(self):
        """Metres round each trunk where little grows: more under an old tree."""
        trunk = [p.get('trunk', 0) for p in read('World', 'scatter.json')['plants']]
        with open(os.path.join(DATA, 'World', 'trees.bin'), 'rb') as f:
            data = f.read()
        count, _, tiles = struct.unpack('<3i', data[4:16])
        for x, y, _, kind, _, _, scale, _, _ in struct.iter_unpack('<ffHBBBBBB', data[16 + 4 * (tiles * tiles + 1):]):
            if kind >= len(trunk) or trunk[kind] < 14:
                continue
            reach = .9 + trunk[kind] * scale / 100 * .045
            cx, cy = (x - ORIGIN) / 100, (y - ORIGIN) / 100
            for ix in range(int(cx - reach), int(cx + reach) + 2):
                for iy in range(int(cy - reach), int(cy + reach) + 2):
                    bare = .85 * min(max(1.5 * (1 - math.hypot(ix - cx, iy - cy) / reach), 0), 1)
                    if bare > self.shade.get((ix, iy), 0):
                        self.shade[ix, iy] = bare

    def value(self, name, ix, iy):
        raw, delta, rows = self.maps[name]
        if iy not in rows:
            row = raw[iy * GRID:(iy + 1) * GRID]
            rows[iy] = bytes(v & 255 for v in itertools.accumulate(row)) if delta else row
        return rows[iy][ix] / 255.0

    @staticmethod
    def patches(x, y):
        """0 to 1, soft, the same on every computer."""
        def dice(i, j):
            v = (i * 73856093 ^ j * 19349663) & 0xffffffff
            v = (v ^ v >> 13) * 0x5bd1e995 & 0xffffffff
            return ((v ^ v >> 15) & 0xffff) / 65535
        i, j = math.floor(x), math.floor(y)
        a, b = x - i, y - j
        a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
        return (dice(i, j) * (1 - a) + dice(i + 1, j) * a) * (1 - b) + (dice(i, j + 1) * (1 - a) + dice(i + 1, j + 1) * a) * b

    def at(self, ix, iy):
        ix, iy = min(max(ix, 0), GRID - 1), min(max(iy, 0), GRID - 1)
        if (ix, iy) not in self.known:
            lush, dry = self.value('Grass_Lush', ix, iy), self.value('Grass_Dry', ix, iy)
            bare = min(sum(self.value(name, ix, iy) * share for name, share in self.BARE.items()), .97)
            # Of what grows, so much is green: from next to nothing to three quarters, in patches of 5 and 17 metres. The rest is a third soil and two thirds last year's grass.
            wet = .42 * lush / max(lush + dry, .001) + 1.5 * (.62 * self.patches(ix / 17, iy / 17) + .38 * self.patches(ix / 5 + 7, iy / 5) - .5)
            share, grows = min(max(.40 + wet, .04), .78), (lush + dry) * (1 - self.shade.get((ix, iy), 0))
            bare = min(bare + (lush + dry - grows) + grows * (1 - share) * .34, .97)
            green = max(grows * share, .02)
            # The material takes the third power of its amounts.
            self.known[ix, iy] = tuple(min(self.GREEN * (part / green) ** (1 / 3), 1.0) for part in (bare, grows * (1 - share) * .66))
        return self.known[ix, iy]


def kept_clear():
    """Where people go and stand, so nothing grows: every outside door with its steps, and every place of street_spots.json. (x, y, radius) in centimetres."""
    out = []
    for b in read('buildings.json'):
        turn = math.radians(b['yaw'])
        put = lambda x, y, reach: out.append((b['x'] + x * math.cos(turn) - y * math.sin(turn), b['y'] + x * math.sin(turn) + y * math.cos(turn), reach))
        for d in b.get('doors', ()):
            if 'out' in (d.get('a'), d.get('b')):
                # A door in a wall along y opens along x. The steps begin at the porch, up to three metres before the door.
                ax, ay = (math.copysign(1, d['x']), 0) if d.get('ax') == 'y' else (0, math.copysign(1, d['y']))
                for far in (0, 120, 240, 360):
                    put(d['x'] + ax * far, d['y'] + ay * far, max(170, d.get('w', 90) / 2 + 80))
        for m in b.get('marks', ()):
            if m.get('room') in (None, '', 'out'):
                put(m['x'], m['y'], 170)
    return out + [(s[2], s[3], 170) for s in read('World', 'street_spots.json')['spots']]


def weeds(plan, posts=()):
    """What nobody pulls out: in the joints and along both edges of pavements, at the foot of posts and fences. Name of a model -> [(x, y, z, yaw, size)] in centimetres.
    posts: (x, y, z). The plan of the town already puts weeds at the walls."""
    dice, out, kept = random.Random(29), {}, {}
    for x, y, reach in kept_clear():
        kept.setdefault((int(x // 400), int(y // 400)), []).append((x, y, reach))
    streets = {}
    for e in plan.roads.edges:
        for a, b in zip(e['pts'], e['pts'][1:]):
            for i in range(int((min(a[0], b[0]) - e['half']) // 2000), int((max(a[0], b[0]) + e['half']) // 2000) + 1):
                for j in range(int((min(a[1], b[1]) - e['half']) // 2000), int((max(a[1], b[1]) + e['half']) // 2000) + 1):
                    streets.setdefault((i, j), []).append((a, b, e['half']))

    def driven(x, y):
        for a, b, half in streets.get((int(x // 2000), int(y // 2000)), ()):
            dx, dy = b[0] - a[0], b[1] - a[1]
            t = min(max(((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1.0), 0), 1)
            if math.hypot(x - a[0] - t * dx, y - a[1] - t * dy) < half:
                return True
        return False

    def grow(x, y, z, small, large, kinds):
        i, j = int(x // 400), int(y // 400)
        if any(math.hypot(x - q[0], y - q[1]) < q[2] for a in (-1, 0, 1) for b in (-1, 0, 1) for q in kept.get((i + a, j + b), ())) or driven(x, y):
            return
        out.setdefault(dice.choice(kinds), []).append((x, y, z, dice.uniform(0, 360), dice.uniform(small, large)))
    low, tall = ('grass_dust', 'weed_pigweed', 'grass_short_a'), ('grass_bluestem_b', 'grass_bluestem_b', 'grass_bluestem_a', 'weed_dock')
    for name, sheet in walks(plan):
        points, normals, _, places = sheet.slots['Walk']
        # Rows of a pavement, seven points each: 3 is the inner end of the kerb, 4 the edge towards the houses (walks()).
        for k in range(0, len(points) // 3):
            # Only what looks up; the faces of the kerb go down into the ground.
            if normals[3 * k + 1] < .9:
                continue
            across, half = places[2 * k], places[2 * k + 1]
            # Sheet turns the axes; this is the way back.
            x, y, z = points[3 * k + 2] * 100 + sheet.at[0], -points[3 * k] * 100 + sheet.at[1], points[3 * k + 1] * 100 + sheet.at[2]
            kerb, edge = abs(abs(across) - half - .03) < .004, abs(across) - half > 1.2
            clump = Grown.patches(x / 420, y / 420)
            if kerb and clump > .62 and dice.random() < .30:
                # The slabs of the picture are 120 cm wide and lie on the grid of the world. The next point is the edge of the same row.
                t = dice.uniform(.3, .7)
                x, y = x + ((points[3 * k + 5] - points[3 * k + 2]) * 100) * t, y - ((points[3 * k + 3] - points[3 * k]) * 100) * t
                if dice.random() < .5:
                    x = round(x / 120) * 120.0
                else:
                    y = round(y / 120) * 120.0
                grow(x, y, z - 1, .12, .28, low)
            elif edge and clump > .35 and dice.random() < .32:
                grow(x + dice.uniform(-8, 8), y + dice.uniform(-8, 8), z - 4, .2, .42, low + tall[:1])
    for x, y, z in posts:
        for _ in range(dice.choice((0, 1, 2, 2, 3))):
            way = dice.uniform(0, 6.283)
            grow(x + 17 * math.cos(way), y + 17 * math.sin(way), z - 2, .35, .75, tall)
    return out


def ground(heights, painted, tx, ty, step=STEP, lines=None, grown=None):
    """One tile. Vertices are shared inside a material and repeated between two."""
    x, y = ORIGIN + (tx + TILE / 2) * 100, ORIGIN + (ty + TILE / 2) * 100
    sheet, known = Sheet(x, y, round(heights.near(x, y))), {}

    lines, at = lines or {}, heights.at

    def height(ix, iy):
        # On the seam to a coarser neighbour the points in between lie on its edge, or there would be cracks.
        if step < STEP and ix in (tx, tx + TILE) and iy % STEP:
            return (at(ix, iy - 1) + at(ix, iy + 1)) / 2
        if step < STEP and iy in (ty, ty + TILE) and ix % STEP:
            return (at(ix - 1, iy) + at(ix + 1, iy)) / 2
        return at(ix, iy)

    def corner(name, ix, iy):
        key = name, ix, iy
        if key not in known:
            gx, gy = at(ix - 1, iy) - at(ix + 1, iy), at(ix, iy - 1) - at(ix, iy + 1)
            size = math.sqrt(gx * gx + gy * gy + 40000.0)
            known[key] = sheet.vertex(name, ORIGIN + ix * 100, ORIGIN + iy * 100, height(ix, iy), (gx / size, gy / size, 200.0 / size), lines.get((ix, iy), FAR), grown.at(ix, iy) if grown and name == 'Ground' else (1.0, 1.0))
        return known[key]
    for ix in range(tx, tx + TILE, step):
        for iy in range(ty, ty + TILE, step):
            name = painted.get((ix, iy), 'Ground')
            if not name:
                continue
            a, b, c, d = corner(name, ix, iy), corner(name, ix + step, iy), corner(name, ix + step, iy + step), corner(name, ix, iy + step)
            sheet.slot(name)[2].extend((a, c, b, a, d, c))
    return sheet


def decks(plan, heights):
    """Bridges: where a road runs more than half a metre above the land there has to be something to drive on."""
    out = []
    for e in plan.ways:
        run = []
        for p in e['pts'] + [None]:
            if p and p[2] - heights.near(p[0], p[1]) > 50:
                run.append(p)
                continue
            if run:
                i, j = e['pts'].index(run[0]), e['pts'].index(run[-1])
                run = e['pts'][max(0, i - 2):j + 3]
            if len(run) > 1:
                sheet = Sheet(run[0][0], run[0][1], run[0][2])
                half, rows = e['half'] + 60, []
                for k, q in enumerate(run):
                    a, b = run[max(0, k - 1)], run[min(len(run) - 1, k + 1)]
                    size = flat(a, b) or 1.0
                    side = (-(b[1] - a[1]) / size * half, (b[0] - a[0]) / size * half)
                    z = q[2] + 3
                    rows.append([sheet.vertex('Deck', q[0] + s * side[0], q[1] + s * side[1], z + dz, (0, 0, up)) for dz, up in ((0, 1.0), (-40, -1.0)) for s in (-1, 1)])
                index = sheet.slot('Deck')[2]
                for (a, b, c, d), (e2, f2, g, h) in zip(rows, rows[1:]):
                    index.extend((a, b, f2, a, f2, e2, c, g, h, c, h, d))
                out.append(('Deck_%s_%d' % (e['id'], len(out)), sheet))
            run = []
    return out


KERB = 14.5     # height of a pavement over the middle of its street; world_buildings_town.py puts lamps and barrels on it


def walks(plan):
    """Pavements with a kerb: a level strip along both sides of a street, left out where another street goes through. Until now they were only painted on the ground, which lies
    in a ditch there, so the slabs leaned against the houses."""
    out, cells = [], {}
    for e in plan.roads.edges:
        for a, b in zip(e['pts'], e['pts'][1:]):
            for i in range(int((min(a[0], b[0]) - e['half']) // 2000), int((max(a[0], b[0]) + e['half']) // 2000) + 1):
                for j in range(int((min(a[1], b[1]) - e['half']) // 2000), int((max(a[1], b[1]) + e['half']) // 2000) + 1):
                    cells.setdefault((i, j), []).append((e['id'], a, b, e['half']))

    def crossed(own, x, y):
        for other, a, b, half in cells.get((int(x // 2000), int(y // 2000)), ()):
            if other != own:
                dx, dy = b[0] - a[0], b[1] - a[1]
                t = min(max(((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1.0), 0), 1)
                if math.hypot(x - a[0] - t * dx, y - a[1] - t * dy) < half - 5:
                    return True
        return False
    for n, e in enumerate(plan.roads.edges):
        if not e.get('walk') or len(e['pts']) < 2:
            continue
        # Points at most 1.5 m apart, each with the direction of the street there.
        line = [e['pts'][0]]
        for a, b in zip(e['pts'], e['pts'][1:]):
            k = max(1, math.ceil(flat(a, b) / 150))
            line += [[a[i] + (b[i] - a[i]) * q / k for i in range(3)] for q in range(1, k + 1)]
        line = [p for k, p in enumerate(line) if not k or flat(p, line[k - 1]) > 1]
        if not any(tx * 100 + ORIGIN <= p[0] <= (tx + TILE) * 100 + ORIGIN and ty * 100 + ORIGIN <= p[1] <= (ty + TILE) * 100 + ORIGIN for tx, ty in plan.tiles for p in line[::4]):
            continue
        half, wide = e['half'], e['half'] + e['walk'] + 12
        sheet = Sheet(line[len(line) // 2][0], line[len(line) // 2][1], line[len(line) // 2][2])
        for side in (-1, 1):
            before, last = None, None

            def close(end, way):
                """The face at the end of a pavement, where a street comes in."""
                (x0, y0), (x1, y1), z, (dx, dy) = end
                q = [sheet.vertex('Walk', x, y, h, (dx * way, dy * way, 0), (side * u / 100, half / 100), (1.0, .1 if u == wide else .9)) for x, y, h, u in ((x0, y0, z - 42, half), (x0, y0, z, half), (x1, y1, z, wide), (x1, y1, z - 42, wide))]
                sheet.slot('Walk')[2].extend((q[0], q[1], q[2], q[0], q[2], q[3]) if side * way > 0 else (q[0], q[2], q[1], q[0], q[3], q[2]))
            for k, p in enumerate(line):
                a, b = line[max(0, k - 1)], line[min(len(line) - 1, k + 1)]
                size = flat(a, b)
                nx, ny = -(b[1] - a[1]) / size * side, (b[0] - a[0]) / size * side
                at = lambda off: (p[0] + nx * off, p[1] + ny * off)
                if crossed(e['id'], *at(half + 10)) or crossed(e['id'], *at(wide - 10)):
                    if before:
                        close(last, 1)
                    before = None
                    continue
                # Two pavements that meet at a corner do not flicker: each lies a hair higher than the last.
                top = p[2] + KERB + 0.35 * (n % 4)
                # Face of the kerb, its round edge, the walk with a fall of two centimetres to the street, and the edge towards the house.
                rows = [(half, top - 42, (-nx, -ny, 0)), (half, top - 3, (-nx, -ny, 0)), (half, top - 3, (-nx * .8, -ny * .8, .6)), (half + 3, top - .4, (-nx * .2, -ny * .2, .98)), (wide, top + 2, (0, 0, 1.0)), (wide, top + 2, (nx, ny, 0)), (wide, top - 60, (nx, ny, 0))]
                now = [sheet.vertex('Walk', *at(off), z, normal, (side * off / 100, half / 100), (1.0, .1 if off == wide else .9)) for off, z, normal in rows]
                if before:
                    index = sheet.slot('Walk')[2]
                    for i in (0, 2, 3, 5):
                        q = (before[i], now[i], now[i + 1], before[i + 1])
                        index.extend((q[0], q[2], q[1], q[0], q[3], q[2]) if side > 0 else (q[0], q[1], q[2], q[0], q[2], q[3]))
                last = at(half + 1), at(wide), top - 2, ((b[0] - a[0]) / size, (b[1] - a[1]) / size)
                if not before:
                    close(last, -1)
                before = now
            if before:
                close(last, 1)
        if sheet.slots.get('Walk') and len(sheet.slots['Walk'][2]):
            out.append(('Walk_' + e['id'], sheet))
    return out


def check(plan, heights):
    """Looks for what would spoil the first minute."""
    bad = []
    inside = lambda x, y: any(tx <= (x - ORIGIN) / 100 <= tx + TILE and ty <= (y - ORIGIN) / 100 <= ty + TILE for tx, ty in plan.tiles)
    for i in plan.stops:
        if not inside(*plan.places[i]):
            bad.append(i + ' lies outside of the ground')
    for b in read('buildings.json'):
        if b.get('loc') in plan.needed:
            gap = b['z'] - heights.near(b['x'], b['y'])
            if not -5 < gap < 200:
                bad.append(f"{b['loc']}: its floor is {gap:.0f} cm above the ground")
    if not inside(*plan.start[:2]):
        bad.append('the start lies outside of the ground')
    return bad


# ================================================================ in the editor
def materials(folder=FOLDER):
    parent = unreal.load_asset('/Engine/BasicShapes/BasicShapeMaterial')
    edit, assets, out = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, {}
    for name, (r, g, b, rough) in COLOURS.items():
        path = f'{folder}/MI_{name}'
        mi = unreal.load_asset(path) if assets.does_asset_exist(path) else unreal.AssetToolsHelpers.get_asset_tools().create_asset('MI_' + name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        edit.set_material_instance_parent(mi, parent)
        edit.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(r, g, b, 1))
        edit.set_material_instance_scalar_parameter_value(mi, 'Roughness', rough)
        edit.update_material_instance(mi)
        assets.save_loaded_asset(mi)
        out[unreal.Name(name)] = mi
    return out


def import_sheet(name, sheet, slots, folder=FOLDER):
    """The mesh of a sheet, or None."""
    path = os.path.join(WORK, name + '.glb')
    sheet.write(path)
    options = unreal.BCGlbOptions()
    for key, value in dict(folder=folder + '/Ground', model=name, missing_collision=unreal.BCMissingCollision.MESH, collision_error=.5).items():
        options.set_editor_property(key, value)
    result = unreal.BCGlbImporter.import_model(path, options, slots)
    model, messages = result if isinstance(result, tuple) else (result, [])
    for m in messages:
        warn(str(m))
    mesh = next((p.get_editor_property('mesh') for p in (model.get_editor_property('parts') if model else ()) if p.get_editor_property('mesh')), None)
    if mesh:
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
        unreal.EditorAssetLibrary.save_loaded_asset(model, False)
    try:
        os.remove(path)
    except OSError:
        pass
    return mesh


def spawner():
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    def spawn(cls, label, at, yaw=0.0):
        actor = actors.spawn_actor_from_class(cls, unreal.Vector(*at), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        actor.set_actor_label(label)
        return actor
    return spawn


def boxes(spawn, label, at, blocks, material):
    """One actor with boxes. Blocks: middle x, y, z and size x, y, z, in centimetres relative to the actor."""
    part = spawn(unreal.BCBuildingPart, label, at)
    transforms = [unreal.Transform(location=unreal.Vector(x, y, z), rotation=unreal.Rotator(0, 0, 0), scale=unreal.Vector(dx / 100, dy / 100, dz / 100)) for x, y, z, dx, dy, dz in blocks]
    options = unreal.BCPieceOptions()
    options.set_editor_property('collision', 'BCBuilding')
    part.add_pieces(unreal.load_asset('/Engine/BasicShapes/Cube'), transforms, options, [material] if material else [])
    return part


def terrace(heights, painted, tx, ty, spawn, slots):
    """A tile of ground out of boxes, when its sheet cannot be imported: steps in the grass, but one can walk and drive."""
    x, y, size, blocks = ORIGIN + (tx + TILE / 2) * 100, ORIGIN + (ty + TILE / 2) * 100, 4, []
    for ix in range(tx, tx + TILE, size):
        for iy in range(ty, ty + TILE, size):
            if painted.get((ix + STEP, iy + STEP), '') is None:
                continue
            z = heights.at(ix + size // 2, iy + size // 2)
            blocks.append((ORIGIN + (ix + size / 2) * 100 - x, ORIGIN + (iy + size / 2) * 100 - y, z - 200, size * 100, size * 100, 400))
    boxes(spawn, f'Terrace_{tx}_{ty}', (x, y, 0), blocks, slots.get(unreal.Name('Ground')))


def lay_ground(plan, heights, spawn, slots):
    """Sheets, and boxes for every sheet that fails. After three failures in a row the importer is not asked again."""
    painted, closely, sheets, terraces, failures = {}, None, 0, 0, 0
    grown = None
    try:
        grown = Grown()
    except Exception as e:
        warn(f'the ground is the same everywhere: {e}')
    lines, finely = {}, {}
    try:
        os.makedirs(WORK, exist_ok=True)
        painted, closely = paint(plan), paint(plan, 1)
    except Exception as e:
        warn(f'streets are not marked on the ground: {e}')
    try:
        lines, finely = beside(plan), beside(plan, 1)
    except Exception as e:
        warn(f'roads have no ruts: {e}')
    with unreal.ScopedSlowTask(len(plan.tiles), 'Laying the ground of the slice') as task:
        task.make_dialog(True)
        for tx, ty in plan.tiles:
            task.enter_progress_frame(1)
            if task.should_cancel():
                raise RuntimeError('cancelled: the ground is not complete')
            name = f'Ground_{tx}_{ty}'
            if failures < 3:
                try:
                    fine = closely is not None and (tx, ty) in plan.fine
                    sheet = ground(heights, closely if fine else painted, tx, ty, 1 if fine else STEP, finely if fine else lines, grown)
                    put(spawn, name, sheet, import_sheet(name, sheet, slots, plan.folder))
                    sheets, failures = sheets + 1, 0
                    if sheets % 40 == 0:
                        unreal.SystemLibrary.collect_garbage()
                    continue
                except Exception as e:
                    failures += 1
                    warn(f'{name}: {e}. Boxes instead')
            try:
                terrace(heights, painted, tx, ty, spawn, slots)
                terraces += 1
            except Exception as e:
                warn(f'{name}: no ground here at all: {e}')
    log(f'ground: {sheets} sheets, {terraces} tiles of boxes')
    for name, sheet in decks(plan, heights):
        try:
            put(spawn, name, sheet, import_sheet(name, sheet, slots, plan.folder))
        except Exception as e:
            warn(f'{name}: no bridge: {e}')
    laid = 0
    for name, sheet in walks(plan):
        try:
            put(spawn, name, sheet, import_sheet(name, sheet, slots, plan.folder))
            laid += 1
        except Exception as e:
            warn(f'{name}: no pavement: {e}')
    log(f'{laid} streets with pavements')


def net_below(plan, heights, spawn):
    """A plain floor twelve metres under the lowest ground: whoever falls through a gap lands there and does not fall for ever.
    Not nearer, or BCGroundRescue takes it for the floor of a cellar."""
    low = min(heights.at(tx + a, ty + b) for tx, ty in plan.tiles for a in range(0, TILE + 1, 16) for b in range(0, TILE + 1, 16)) - 1200
    x, y = [ORIGIN + (min(t[k] for t in plan.tiles) + max(t[k] for t in plan.tiles) + TILE) * 50 for k in (0, 1)]
    actor = spawn(unreal.StaticMeshActor, 'Floor_below', (x, y, low - 50))
    actor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    actor.static_mesh_component.set_collision_profile_name('BCBuilding')
    size = [(max(t[k] for t in plan.tiles) - min(t[k] for t in plan.tiles) + TILE) for k in (0, 1)]
    actor.set_actor_scale3d(unreal.Vector(size[0], size[1], 1))


def rim(plan, heights):
    """Where the ground of this small map ends: boxes as (middle x, y, z, size x, y, z), centimetres. Roads and fields go on by the map, but there is nothing under them: whoever drove on fell
    past the edge and saw the whole town from below, without a wall or a roof."""
    tiles, inside, thick, out = set(plan.tiles), 4, 1.0, []
    for axis, step in ((0, 1), (0, -1), (1, 1), (1, -1)):
        # Neighbours in a line become one wall.
        open_ = sorted((t for t in tiles if (t[0] + step * TILE * (axis == 0), t[1] + step * TILE * (axis == 1)) not in tiles), key=lambda t: (t[axis], t[1 - axis]))
        runs = []
        for t in open_:
            if runs and runs[-1][-1][axis] == t[axis] and runs[-1][-1][1 - axis] + TILE == t[1 - axis]:
                runs[-1].append(t)
            else:
                runs.append([t])
        for run in runs:
            across = run[0][axis] + (TILE - inside if step > 0 else inside)
            begin, end = run[0][1 - axis], run[-1][1 - axis] + TILE
            spots = [heights.at(*((across, v) if axis == 0 else (v, across))) for v in range(begin, end + 1, 8)]
            low, high, middle = min(spots) - 500, max(spots) + 3000, (begin + end) / 2
            x, y = (across, middle) if axis == 0 else (middle, across)
            size = (thick * 100, (end - begin) * 100) if axis == 0 else ((end - begin) * 100, thick * 100)
            out.append((ORIGIN + x * 100, ORIGIN + y * 100, (low + high) / 2, *size, high - low))
    return out


def raise_rim(plan, heights, spawn):
    """The boxes of rim(): solid and unseen."""
    cube = unreal.load_asset('/Engine/BasicShapes/Cube')
    for n, (x, y, z, dx, dy, dz) in enumerate(rim(plan, heights)):
        actor = spawn(unreal.StaticMeshActor, f'Rim_{n}', (x, y, z))
        actor.static_mesh_component.set_static_mesh(cube)
        actor.static_mesh_component.set_collision_profile_name('BCBuilding')
        actor.static_mesh_component.set_editor_property('cast_shadow', False)
        actor.set_actor_scale3d(unreal.Vector(dx / 100, dy / 100, dz / 100))
        actor.set_actor_hidden_in_game(True)


def raise_houses(plan):
    """The real buildings. Second try: only the ones the job needs, whatever the plan's own check says about the rest of the map."""
    from bc import world_buildings
    try:
        world_buildings.NOT_TAKEN = set(world_buildings.world_buildings_pieces.Catalog().rows) - models(plan.stage)
    except Exception as e:
        warn(f'the list of models: {e}')
    try:
        world_buildings.populate(None, tuple(plan.lots))
        return
    except Exception as e:
        warn(f'buildings: {e}. Only the important ones are tried now')
    kept = world_buildings._reload, world_buildings.world_buildings_check.check
    world_buildings._reload = lambda *a, **k: None
    world_buildings.world_buildings_check.check = lambda *a, **k: ([], [])
    try:
        for lot in plan.key_lots:
            try:
                world_buildings.populate(None, (lot,))
            except Exception as e:
                warn(f'{lot}: {e}')
    finally:
        world_buildings._reload, world_buildings.world_buildings_check.check = kept
    raise RuntimeError('only the important ones were built')


def stand_ins(plan, spawn, slots):
    """Where a needed building is missing: its floor, and its counter to stand at. Markers, prompts and people come from the data and work without walls."""
    cellars = {b['id'] for b in plan.cellars}
    labels = [a.get_actor_label() for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()]
    for b in read('buildings.json'):
        if b.get('loc') not in plan.needed and b['id'] not in cellars or any(l.startswith((b['lot'], b['id'])) for l in labels):
            continue
        blocks = [(0, 0, -20, b['d'], b['w'], 38)]
        for m in b.get('rooms', ()):
            # The cells of the police station are down there.
            if m['l'] < 0:
                blocks.append(((m['x0'] + m['x1']) / 2, (m['y0'] + m['y1']) / 2, m['z'] - 20, m['x1'] - m['x0'], m['y1'] - m['y0'], 38))
        for m in b.get('marks', ()):
            if m['t'] == 'counter':
                # The marker is where the customer stands, facing the counter.
                c, d = round(math.cos(math.radians(m['r']))), round(math.sin(math.radians(m['r'])))
                blocks.append((m['x'] + 60 * c, m['y'] + 60 * d, 50, 40 if c else 160, 160 if c else 40, 100))
        part = boxes(spawn, 'StandIn_' + b['id'], (b['x'], b['y'], b['z']), blocks, slots.get(unreal.Name('Walk')))
        part.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=b['yaw']), False)
        warn(f"{b['id']}: only a floor and a counter")


def put(spawn, name, sheet, mesh):
    if not mesh:
        raise RuntimeError('was not imported')
    actor = spawn(unreal.StaticMeshActor, name, sheet.at)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.static_mesh_component.set_collision_profile_name('BCBuilding')


def navigation(plan, spawn):
    """People find their way inside of this box. The paths themselves are made while playing, around people."""
    low, high = [min(t[k] for t in plan.tiles) for k in (0, 1)], [max(t[k] for t in plan.tiles) + TILE for k in (0, 1)]
    middle = [ORIGIN + (low[k] + high[k]) * 50 for k in (0, 1)]
    box = spawn(unreal.NavMeshBoundsVolume, 'Paths', (middle[0], middle[1], 5000))
    # A new volume is a cube of two metres.
    box.set_actor_scale3d(unreal.Vector((high[0] - low[0]) / 2, (high[1] - low[1]) / 2, 60))
    _, extent = box.get_actor_bounds(False)
    if extent.x < 1000:
        warn('the navigation volume has no size: people will walk in straight lines, which the game can do. By hand: Place Actors, Volumes, Nav Mesh Bounds Volume over the whole map')


def build(stage=None):
    """One stage by name, or all of them."""
    from bc import keep
    names, failed = [stage] if isinstance(stage, str) else list(stage or STAGES), []
    for number, name in enumerate(names):
        keep.say(f'Building the map {name[2:]} ({number + 1} of {len(names)}), some minutes')
        try:
            with keep.together():
                build_stage(name)
        except Exception as e:
            warn(f'{name}: {e}')
            failed.append(f'{name}: {e}')
    if failed:
        # Said aloud, or build_all.py would take the step for done and leave it out from now on.
        raise RuntimeError('; '.join(failed))


def first():
    build('L_Grapevine')


def rest():
    build([name for name in STAGES if name != 'L_Grapevine'])


_models = {}


def models(stage):
    """Names of all models of SourceArt that the houses and streets of this stage are put together from. Goes the same way as world_buildings.populate(), without making anything."""
    if stage in _models:
        return _models[stage]
    from bc import world_buildings as wb
    pieces = wb.world_buildings_pieces
    plan, data, catalog = Plan(stage), wb.plan(), pieces.Catalog()
    lots, here = tuple(plan.lots), {l['id']: l for l in data['lots']}
    out, near, cells = set(), {}, {}
    for l in data['lots']:
        if l['id'].startswith(lots) and l['town']:
            near.setdefault((int(l['x'] // 40), int(l['y'] // 40)), []).append((l['x'], l['y']))
    for b in data['buildings']:
        if b.lot['id'].startswith(lots):
            rows, doors = pieces.assemble(b, catalog)
            out |= {r['m'].partition(':')[2] for r in rows} | {d['model'][0] for d in doors if d['model']} | set(b.spec.get('landmark') or ())

    def beside(p):
        i, j = int(p['x'] // 40), int(p['y'] // 40)
        return any(math.hypot(p['x'] - q[0], p['y'] - q[1]) < 38 for di in (-1, 0, 1) for dj in (-1, 0, 1) for q in near.get((i + di, j + dj), ()))
    street, wires = wb.world_buildings_town.dress(data)
    for kind, things in ((0, [p for p in data['props'] if here[p['lot']]['id'].startswith(lots)] + [p for p in street if beside(p)]), (1, [w for w in wires if beside(w)])):
        for p in things:
            cells.setdefault((int(p['x'] // wb.CELL), int(p['y'] // wb.CELL)), ([], []))[kind].append(p)
    for key, (props, spans) in sorted(cells.items()):
        rows, lamps = pieces.outdoors(props, spans, catalog, key)
        out |= {r['m'].partition(':')[2] for r in rows + lamps if r.get('m')}
    _models[stage] = out & set(catalog.rows)
    return _models[stage]


def build_stage(stage):
    trouble = []

    def attempt(what, run, otherwise=None):
        """Whatever fails leaves a gap and a line in the log; the rest is still worth having."""
        try:
            return run()
        except Exception as e:
            trouble.append(what)
            warn(f'{what}: {e}')
            return otherwise

    plan = Plan(stage)
    heights = attempt('height map', Heights) or Rough(read('World', 'network.json'))
    if isinstance(heights, Heights):
        attempt('height of the roads', lambda: heights.pave(plan))
    for text in attempt('check', lambda: check(plan, heights), []):
        warn(text)

    def surfaces():
        from bc import stage
        return stage.slice_materials(plan.folder)

    def scenery():
        from bc import stage
        stage.slice_scenery(plan, heights, spawn, plan.folder)
    slots = attempt('surfaces', surfaces) or attempt('colours', lambda: materials(plan.folder), {})
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    spawn = spawner()
    attempt('ground', lambda: lay_ground(plan, heights, spawn, slots))
    attempt('scenery', scenery)
    attempt('floor below', lambda: net_below(plan, heights, spawn))
    attempt('rim', lambda: raise_rim(plan, heights, spawn))
    attempt('buildings', lambda: raise_houses(plan))
    attempt('stand-ins', lambda: stand_ins(plan, spawn, slots))
    attempt('paths', lambda: navigation(plan, spawn))

    def car_names():
        # The names on the doors of vans. The step brands makes them too, but it does not belong to the short import.
        from bc import brands
        for page in sorted(brands.fleet_pages()):
            brands.material(page)
    attempt('names on cars', car_names)

    def starts():
        x, y, yaw = plan.start
        side, ahead = math.radians(yaw + 90), math.radians(yaw)
        for n in range(6):
            off, on = (n % 3 - 1) * 130, 150 * (n // 3)
            sx, sy = x + math.cos(side) * off + math.cos(ahead) * on, y + math.sin(side) * off + math.sin(ahead) * on
            spawn(unreal.PlayerStart, f'Start {n + 1}', (sx, sy, heights.near(sx, sy) + 110), yaw)
    attempt('starts', starts)

    def rules():
        mode = unreal.load_class(None, '/Script/BCOnline.BCOnlineGameMode')
        if not mode:
            raise RuntimeError('BCOnline is not in this build')
        world.get_world_settings().set_editor_property('default_game_mode', mode)
    attempt('rules', rules)
    # Sun, sky and lamps come from BCEnvironment and the buildings while the game runs.
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, plan.map):
        raise RuntimeError('could not save ' + plan.map + ': is it read-only, or open elsewhere?')
    log(f'{stage}: {len(plan.lots)} lots, {len(plan.tiles)} tiles.' + (' Trouble with: ' + ', '.join(trouble) + '.' if trouble else ' Everything is there.') + ' Start it with BC.Slice')
    if trouble:
        raise RuntimeError('built and saved, but with trouble: ' + ', '.join(trouble))


if __name__ == '__main__' and not unreal:
    h, bad = Heights(), 0
    for name_ in STAGES:
        p = Plan(name_)
        print(f'{name_}: {len(p.tiles)} tiles, {len(p.fine)} of them fine, {len(p.cellars)} cellars, {len(p.lots)} lots, start {[round(v) for v in p.start]}, roads: ' + ', '.join(sorted({e["name"] for e in p.ways})))
        h.pave(p)
        for q in check(p, h):
            print('PROBLEM', q)
            bad += 1
        if WORK:
            os.makedirs(WORK, exist_ok=True)
            cells = paint(p)
            tile = min(p.tiles, key=lambda t: flat((ORIGIN + (t[0] + 64) * 100, ORIGIN + (t[1] + 64) * 100), p.places[p.centre]))
            ground(h, cells, *tile, lines=beside(p)).write(os.path.join(WORK, name_ + '.glb'))
            for name2, sheet_ in decks(p, h):
                sheet_.write(os.path.join(WORK, name2 + '.glb'))
                print('  bridge', name2)
    sys.exit(1 if bad else 0)
