"""What goes through what? The real shapes of the models (SourceArt) at the places where the game puts them: houses, furniture, goods and signs of bc/brands.py, doors in the whole of their swing,
street furniture, plants, wires, parked cars, and people at their places.
    tools/blender.sh tools/worldgen/pierce.py [--town grapevine] [--house grapevine_store | street] [--least 1] [--all] [--out list.txt] [--limit N] [--jobs N]        (BC_SOURCEART: where the models are)
Houses are measured beside each other, the street is a part of its own.
The depth of a pair is the shortest way, in centimetres, by which one of the two would have to be moved until they are apart (26 directions; steps 1, 2, 4, 8, 16, 32): a cup on a table comes free at once,
a chair in a wall does not. --limit N: fails when more than N pairs are left (tools/all-checks.sh). Bodies are plain boxes of a person's size and count from 5 cm, plants from 4."""
import argparse, collections, itertools, json, math, multiprocessing, os, re, struct, sys, time
import numpy as np
import bpy  # noqa: brings mathutils along
from mathutils.bvhtree import BVHTree
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); BC = os.path.join(ROOT, 'unreal/BonnieClyde/Content/Python/bc'); DATA = os.path.join(ROOT, 'unreal/BonnieClyde/Content/Data')
sys.dont_write_bytecode = True; sys.path[:0] = [BC]
import world_buildings_compile as compile_, world_buildings_pieces as pieces, world_buildings_town as town_, world_buildings_furnish as furnish_
ART = os.environ.get('BC_SOURCEART') or os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt')
STEPS = (.01, .02, .04, .08, .16, .32); WAYS = [np.array(d, float) for d in itertools.product((-1, 0, 1), repeat=3) if any(d)]
OPEN = 98.0                             # GOpenDegrees in BCBuildingDoor.cpp
CUBE = [(0, 1, 3), (0, 3, 2), (4, 6, 7), (4, 7, 5), (0, 4, 5), (0, 5, 1), (2, 3, 7), (2, 7, 6), (0, 2, 6), (0, 6, 4), (1, 5, 7), (1, 7, 3)]; CORNERS = np.array(list(itertools.product((-.5, .5), repeat=3)))
PLANT = re.compile(r'weed|grass|hollyhock|sunflower|rose_bush|shrub|yucca|fern|bramble|ivy|litter|straw|tumble|palmetto|daisy')


def glb(path):
    """{part: (triangles in Unreal's axes, metres; hinge)}, parts by the name of their topmost node. Without collision bodies."""
    b = open(path, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); o = 28 + n; out = {}
    kinds = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}

    def read(i):
        a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]; t = np.dtype(kinds[a['componentType']]); at = o + v.get('byteOffset', 0) + a.get('byteOffset', 0); step = v.get('byteStride') or t.itemsize * k
        return np.ndarray((a['count'], k), t, b, at, (step, t.itemsize)).copy()

    def walk(i, M, top):
        q = j['nodes'][i]; name = q.get('name', '')
        if name.startswith(('UCX', 'UBX', 'SOCKET')): return
        L = np.eye(4)
        if 'matrix' in q: L = np.array(q['matrix']).reshape(4, 4).T
        else:
            x, y, z, w = q.get('rotation', (0, 0, 0, 1)); L[:3, :3] = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]) * np.array(q.get('scale', (1, 1, 1))); L[:3, 3] = q.get('translation', (0, 0, 0))
        M = M @ L; top = top or name
        if name.startswith('door') and not top.startswith('door_l') and not top.startswith('door_r') and q.get('mesh') is not None and M[:3, 3].any(): top = name
        if 'mesh' in q:
            for r in j['meshes'][q['mesh']]['primitives']:
                if r.get('mode', 4) != 4: continue
                p = read(r['attributes']['POSITION']).astype(float) @ M[:3, :3].T + M[:3, 3]; k = read(r['indices']).ravel().astype(int) if 'indices' in r else np.arange(len(p))
                out.setdefault(top, ([], (M[2, 3], -M[0, 3], M[1, 3])))[0].append(np.stack([p[:, 2], -p[:, 0], p[:, 1]], 1)[k].reshape(-1, 3, 3))
        for c in q.get('children', ()): walk(c, M, top)
    for i in j['scenes'][j.get('scene', 0)]['nodes']: walk(i, np.eye(4), None)
    return {k: (np.concatenate(v).astype(np.float32), h) for k, (v, h) in out.items()}


_models = {}


def model(cat, name, area=None):
    if name not in _models:
        area = area or (cat.rows.get(name) or {}).get('area') or 'buildings'; path = os.path.join(ART, area, name + '.glb'); _models[name] = glb(path) if os.path.exists(path) else {}
    return _models[name]


def turn(yaw, pitch=0.0):
    """Unreal: yaw from +X to +Y, a positive pitch lifts the nose."""
    a, p = math.radians(yaw), math.radians(pitch); return np.array([[math.cos(a), -math.sin(a), 0], [math.sin(a), math.cos(a), 0], [0, 0, 1]]) @ np.array([[math.cos(p), 0, -math.sin(p)], [0, 1, 0], [math.sin(p), 0, math.cos(p)]])


_shown = {}


class Thing:
    """kind: wall, furniture, sign, door, street, plant, wire, car, person. own: things with the same name do not count against each other."""
    __slots__ = ('kind', 'name', 'own', 'where', 'solid', 'make', 'n', 'lo', 'hi', 'x')

    def __init__(self, kind, name, make, own=None, where='', solid=False, x=None, bounds=None):
        """make: triangles, or what makes them when they are asked for (a stove has 100,000)."""
        self.kind, self.name, self.own, self.where, self.solid, self.make, self.x = kind, name, own, where, solid, make, x
        if bounds: self.lo, self.hi, self.n = bounds
        else: T = self.T; self.n = len(T); p = T.reshape(-1, 3); self.lo, self.hi = p.min(0), p.max(0)

    @property
    def T(self):
        if not callable(self.make): return self.make
        if id(self) not in _shown:
            if len(_shown) > 48: _shown.pop(next(iter(_shown)))
            _shown[id(self)] = (self, self.make())
        return _shown[id(self)][1]


def box(at, size, yaw=0.0, pitch=0.0):
    return (((CORNERS * np.array(size)) @ turn(yaw, pitch).T) + np.array(at))[np.array(CUBE)]


_whole = {}


def whole(cat, r):
    """All triangles of the model of a row, and the corners of its box."""
    kind, _, name = r['m'].partition(':')
    if (kind, name) not in _whole:
        parts = [t for k, (t, _) in model(cat, name).items() if kind == 'art' or not k.startswith('door')]; T = np.concatenate(parts) if parts else None
        if parts: p = T.reshape(-1, 3); lo, hi = p.min(0), p.max(0)
        _whole[kind, name] = (T, (CORNERS + .5) * (hi - lo) + lo) if parts else (None, None)
    return _whole[kind, name]


def frame(r, b):
    """Turn and place of a row in metres of the map."""
    R, at = turn(r['yaw'], r.get('pitch') or 0.0), np.array((r['x'], r['y'], r['z']), float)
    if b is not None: B = turn(b.yaw); R, at = B @ R, B @ at + np.array((b.x, b.y, b.z + b.plinth))
    return R * np.array(r['s'], float), at


def row_triangles(cat, r, b=None):
    """A row of world_buildings_pieces in metres of the map."""
    M, at = frame(r, b); T = CORNERS[np.array(CUBE)] if r['m'] == 'box' else whole(cat, r)[0]
    return None if T is None else (T @ M.T.astype(np.float32) + at).astype(np.float64 if len(T) < 5000 else np.float32)


def row_bounds(cat, rows, b=None):
    """The box round some rows, a little too large when they stand askew, without touching a triangle. And how many triangles there are."""
    P, n = [], 0
    for r in rows: M, at = frame(r, b); T, C = (None, CORNERS) if r['m'] == 'box' else whole(cat, r); P.append(C @ M.T + at); n += 12 if T is None else len(T)
    P = np.concatenate(P); return P.min(0), P.max(0), n


def tagged():
    """Every piece remembers which thing it is part of."""
    inner, depth, count = pieces.thing, [0], itertools.count()

    def thing(o, name, *a, **k):
        n = len(o.rows); depth[0] += 1
        try: return inner(o, name, *a, **k)
        finally:
            depth[0] -= 1
            if not depth[0]:
                u = next(count)
                for r in o.rows[n:]: r['thing'] = (u, name)
    pieces.thing = thing


def leaves(cat, b, d):
    """Triangles of the leaves of a door at several angles, both ways."""
    if not d['model'] or d['slides']: return
    name, x, y, z, yaw = d['model']; M, at = turn(yaw), np.array((x, y, z)); H, o = turn(d['yaw']), np.array((d['x'], d['y'], d['z']))
    for part, (T, hinge) in model(cat, name).items():
        if not part.startswith('door') or part == name: continue
        s = np.array(d['scale']); T = ((T * s) @ M.T + at - o) @ H; h = (np.array(hinge) * s) @ M.T @ np.eye(3) + 0; h = (M @ (np.array(hinge) * s) + at - o) @ H; side = 1.0 if h[1] < 0 else -1.0
        for way in (1, -1):
            if d['locked']: continue
            for k in (.25, .5, .75, 1.0):
                R = turn(-side * OPEN * k * way); W = ((T - h) @ R.T + h) @ H.T + o; yield way, k, W @ turn(b.yaw).T + np.array((b.x, b.y, b.z + b.plinth))


def body(m, b, floor):
    """Boxes of somebody who stands, sits or lies at a mark."""
    t = m['t']; r = m['r']; R = turn(b.yaw + r); base = turn(b.yaw) @ np.array((m['x'], m['y'], 0)) + np.array((b.x, b.y, b.z + b.plinth)); z = m['z']; put = lambda f, s, up, size: box(base + R @ np.array((f, s, 0)) + np.array((0, 0, up)), size, b.yaw + r)
    if t == 'seat': return [put(-.08, 0, z + .42, (.2, .38, .7)), put(.2, 0, z + .09, (.44, .32, .11)), put(.42, 0, (z + floor) / 2 + .04, (.1, .3, max(.1, z - floor - .08)))]
    if t in ('work', 'stand', 'guard', 'hostage', 'counter'): return [put(0, 0, floor + .5, (.2, .3, .8)), put(0, 0, floor + 1.25, (.22, .4, .7))]
    return []


def only(town):
    """The plan of one town: the lots of the others are left out, which changes nothing for this one."""
    load = compile_.lots_.load
    compile_.lots_.load = lambda *a, **k: (lambda q: dict(q, lots=[l for l in q['lots'] if l.get('town') == town]))(load(*a, **k))
    try: return compile_.world()
    finally: compile_.lots_.load = load


def collect(data, cat, town, house=None):
    """house: its walls and all that is in it. None: the street, with the walls of all houses."""
    out = []; there = [b for b in data['buildings'] if b.lot['town'] == town and (not house or b.id == house)]
    x0, x1 = min(b.x for b in there) - 40, max(b.x for b in there) + 40; y0, y1 = min(b.y for b in there) - 40, max(b.y for b in there) + 40; within = lambda x, y: x0 < x < x1 and y0 < y < y1
    for b in there:
        rows, doors = pieces.assemble(b, cat); things = collections.defaultdict(list)
        for r in rows:
            if r['m'] == 'box' and r.get('mat') == 'hull' or not house and (r.get('thing') or r['layer'] in ('inner', 'interior')): continue
            if r['m'] != 'box' and not [k for k in model(cat, r['m'].partition(':')[2]) if r['m'][:3] == 'art' or not k.startswith('door')]: continue
            T = lambda r=r, b=b: row_triangles(cat, r, b)
            if r.get('thing'): things[r['thing']].append((T, r))
            elif r.get('g') != 'boards' or b.spec.get('boarded'): out.append(Thing('wall', r['m'] if r['m'] != 'box' else 'box:' + str(r.get('mat')), T, own=b.id, where=b.id, solid=r['m'] == 'box', bounds=row_bounds(cat, [r], b)))
        for (u, name), parts in things.items():
            x, y = parts[0][1]['x'], parts[0][1]['y']; room = next((q.id for q in b.plan.rooms if q.x0 <= x <= q.x1 and q.y0 <= y <= q.y1 and q.z - .1 < parts[0][1]['z'] < q.z + q.h), '')
            out.append(Thing('furniture', name, lambda parts=parts: np.concatenate([p[0]() if callable(p[0]) else p[0] for p in parts]), where=b.id + ' ' + room, x=(b, x, y), bounds=row_bounds(cat, [p[1] for p in parts], b)))
        if b.enter and house:
            for d in doors:
                for way, k, T in leaves(cat, b, d): out.append(Thing('door', '%s door %d %s %d' % (d['kind'], d['i'], 'ab'[way < 0], k * OPEN), T, own=b.id + str(d['i']), where=b.id))
            for m in b.markers:
                parts = body(m, b, next((q.z for q in b.plan.rooms if q.id == m.get('room')), 0.0))
                if parts: out.append(Thing('person', m['t'] + ' ' + str(m.get('role') or ''), np.concatenate(parts), own='p', where=b.id + ' ' + str(m.get('room')), x=(b, m['x'], m['y'])))
    if not house:
        street, wires = town_.dress(data); props = [p for p in data['props'] + street if within(p['x'], p['y'])]
        for p in props:
            for r in pieces.outdoors([p], [], cat, (0, 0))[0]:
                T = lambda r=r: row_triangles(cat, r)
                if r['m'] == 'box' or whole(cat, r)[0] is not None: out.append(Thing('plant' if PLANT.search(p['n']) else 'street', p['n'], T, own='plant' if PLANT.search(p['n']) else id(p), where='%.1f %.1f' % (p['x'], p['y']), bounds=row_bounds(cat, [r])))
        for w in wires:
            if within(w['x'], w['y']):
                for r in pieces.outdoors([], [w], cat, (0, 0))[0]:
                    T = row_triangles(cat, r)
                    if T is not None: out.append(Thing('wire', 'wire', T, own='wire', where='%.1f %.1f' % (w['x'], w['y'])))
        out += parked(props)
    ids = {b.id for b in there}; P = json.load(open(os.path.join(DATA, 'brand_placements.json')))
    for r in P['places'] + P['changing']:
        if not (r.get('b') in ids if house or r.get('b') else within(r['x'] / 100, r['y'] / 100)) or not house and r['l'] in ('inside', 'small') and r.get('b'): continue
        yaw, pitch, w, h, d = r['yaw'], r.get('p', 0.0), r['w'], r['h'], max(r.get('d', .4), .2); at = np.array((r['x'], r['y'], r['z']))
        if r.get('g') in ('tin', 'bottle'): size = (w * .75, w * .75, h)
        elif pitch > 89: size, pitch, yaw, at = (h, w, d), 0.0, yaw + 180, at + (0, 0, d / 2)
        else:
            size = (d, w, h)
            if r['k'] not in ('neon', 'bracket', 'globe'): at = at + turn(yaw, pitch) @ np.array((d / 2, 0, 0))
        out.append(Thing('sign', r['k'] + ' ' + str(r.get('a') or r.get('id')), box(at / 100, np.array(size) / 100, yaw, pitch), own=None, where=r.get('b') or 'street'))
    for q in P['boxes'] + [m for m in P['models']]:
        if house or not within(q['x'] / 100, q['y'] / 100): continue
        if 's' in q: out.append(Thing('sign', 'board ' + q['m'], box(np.array((q['x'], q['y'], q['z'])) / 100, np.array(q['s']) / 100, q['yaw']), own='board', where='%.1f %.1f' % (q['x'] / 100, q['y'] / 100)))
        else:
            if model(cat, q['m'], q['area']): out.append(Thing('street', q['m'], lambda q=q: np.concatenate([t for t, _ in model(cat, q['m']).values()]) @ turn(q['yaw']).T + np.array((q['x'], q['y'], q['z'])) / 100, where='%.1f %.1f' % (q['x'] / 100, q['y'] / 100)))
    return out


def parked(props):
    """A car can stand anywhere along the kerb (UBCLaneGraphSubsystem::BuildParking), so the whole strip counts: 1.90 m, and a wheel's breadth over the kerb when it stands askew."""
    out = []
    for e in json.load(open(os.path.join(DATA, 'World/network.json')))['edges']:
        half = e['half'] / 100
        if not e.get('walk') or half * 2 < 7.8: continue
        for a, c in zip(e['pts'], e['pts'][1:]):
            A, C = np.array(a[:3]) / 100, np.array(c[:3]) / 100; n = np.hypot(*(C - A)[:2])
            if n < .1 or not any(abs(p['x'] - A[0]) < 30 and abs(p['y'] - A[1]) < 30 for p in props): continue
            yaw = math.degrees(math.atan2(C[1] - A[1], C[0] - A[0])); right = turn(yaw) @ np.array((0, 1, 0))
            for s in (-1, 1): out.append(Thing('car', 'place for a parked car', box((A + C) / 2 + right * s * (half - .9) + np.array((0, 0, .85)), (n, 1.86, 1.2), yaw), own='car', where=e['id']))
    return out


def allowed(a, b):
    k = {a.kind, b.kind}
    if a.own is not None and a.own == b.own: return True
    if k == {'wall'} or k == {'plant', 'wire'}: return True
    if k == {'door'} or k == {'door', 'wall'} or k == {'door', 'person'} or k == {'person', 'car'}: return True          # people wait for a door; a leaf in its own frame touches it by design
    names = {a.name.split(' ')[0], b.name.split(' ')[0]}
    if 'person' in k:
        p, o = (a, b) if a.kind == 'person' else (b, a)
        if p.name.startswith('seat') and o.kind == 'furniture' and o.name in SEATS and math.hypot(p.x[1] - o.x[1], p.x[2] - o.x[2]) < 1.0: return True
        if o.kind in ('sign', 'plant') or p.name.startswith('seat') and o.name.startswith('desk') or o.name == 'bar_stool': return True          # knees under a desk; whoever orders at the counter sits down
    if 'bumper_post' in names or ('telegraph_pole' in names and 'wire' in k) or (k == {'sign'} and 'board' in names): return True          # made to go into each other
    if 'plant' in k and names & {'straw_scatter', 'litter_leaves_sparse', 'litter_oak', 'litter_pine'} and k != {'plant', 'wall'}: return True
    if names & {'rug', 'rug_oriental', 'rug_rag'}: return True
    if k == {'plant', 'car'}: return False
    return False


SEATS = {'chair_wood', 'chair_office', 'chair_ladder', 'chair_kitchen', 'bar_stool', 'booth', 'sofa', 'sofa_leather', 'armchair', 'rocking_chair', 'bench_wood', 'waiting_bench', 'barber_chair', 'pew', 'theatre_seats'}


def clip(T, lo, hi):
    return T[((T.min(1) < hi) & (T.max(1) > lo)).all(1)]


def tree(T):
    p = T.reshape(-1, 3); return BVHTree.FromPolygons(p.tolist(), np.arange(len(p)).reshape(-1, 3).tolist(), epsilon=0.0)


def depth(a, b, least):
    """Metres, or 0."""
    lo, hi = np.maximum(a.lo, b.lo), np.minimum(a.hi, b.hi)
    if ((hi - lo) < least).any(): return 0.0
    if a.n > b.n: a, b = b, a
    mid = (lo + hi) / 2; S, U = a.T, b.T; A0, B0 = clip(S, lo - .001, hi + .001), clip(U, lo - .001, hi + .001)
    if len(A0) and len(B0) and tree(A0 - mid).overlap(tree(B0 - mid)):
        was = 0.0
        for s in STEPS:
            if s < least: was = s; continue
            B = tree(clip(U, a.lo - s, a.hi + s) - mid); A = clip(S, b.lo - s, b.hi + s) - mid
            for w in WAYS:
                if not len(A) or not tree(A + w * s).overlap(B): return was if was >= least else 0.0
            was = s
        return was
    # All of one inside a plain box of the other.
    for p, q in ((a, b), (b, a)):
        if q.solid and q.n == 12 and (p.lo > q.lo).all() and (p.hi < q.hi).all():
            c = (p.lo + p.hi) / 2; n = np.cross(q.T[:, 1] - q.T[:, 0], q.T[:, 2] - q.T[:, 0]); d = np.einsum('ij,ij->i', n, c - q.T[:, 0]); m = np.einsum('ij,ij->i', n, q.T.reshape(-1, 3).mean(0) - q.T[:, 0])
            if (d * m > 0).all(): return float((p.hi - p.lo).max())
    return 0.0


def pairs(things, street=False):
    outside = {'street', 'plant', 'wire', 'car'}
    cells = collections.defaultdict(list); size = 4.0; seen = set()
    for i, t in enumerate(things):
        for x in range(int(t.lo[0] // size), int(t.hi[0] // size) + 1):
            for y in range(int(t.lo[1] // size), int(t.hi[1] // size) + 1): cells[x, y].append(i)
    for _, c in sorted(cells.items()):
        for i, j in itertools.combinations(c, 2):
            a, b = things[i], things[j]
            if (i, j) in seen or (a.lo > b.hi - .01).any() or (b.lo > a.hi - .01).any() or allowed(a, b): continue
            if street and not {a.kind, b.kind} & outside and not (a.kind == 'sign' and b.kind == 'sign') and not any(t.kind == 'sign' and t.where == 'street' for t in (a, b)): continue          # the house has looked at these
            seen.add((i, j)); yield a, b


def middles():
    """The table MIDDLE of world_buildings_pieces.py."""
    cat = pieces.Catalog(ART); keep = dict(fireplace=(.145, 0, -.02), clutter_workbench=(.117, 0, 0))      # a hearth may stand in its wall; tools lie as on the bench
    used = {i for n in furnish_.ITEMS for i in [n, *pieces.ALIAS.get(n, [])]}
    for m, r in sorted(cat.rows.items()):
        if r['area'] not in ('furniture', 'props') or not any(re.fullmatch(u + r'(_[a-z0-9]+)?', m) for u in used) or re.match(r'picture|paper|lamp_(bare|ceiling|pendant|school|bulb)|phone_wall|tool_wall|clock_wall|curtains|cabinet_medicine|bank_vault|cell_front|window|string|billboard|tent|tree', m): continue
        t = [t for t, _ in model(cat, m).values()]
        if not t: continue
        p = np.concatenate(t).reshape(-1, 3); lo, hi = p.min(0), p.max(0); c = (lo + hi) / 2; v = keep.get(m) or (round(float(c[0]), 3), round(float(c[1]), 3), round(min(0.0, float(lo[2])), 3))
        if abs(v[0]) > .012 or abs(v[1]) > .012 or v[2] < -.008: print('%r: (%g, %g, %g),' % (m, *v))


def measure(part):
    data, cat, a = _all; street = part == 'street'; things = collect(data, cat, a.town, None if street else part); worst = {}
    for x, y in pairs(things, street):
        k = {x.kind, y.kind}; d = depth(x, y, max(a.least / 100, .08 if 'person' in k else .04 if 'plant' in k else .02 if 'car' in k else 0))
        if d:
            if x.kind == 'wall': x, y = y, x
            key = (x.kind, re.sub(r' [ab] \d+$', '', x.name), x.where, y.kind, y.name if y.kind != 'wall' else y.name.partition(':')[2], y.where if y.where != x.where else '')
            if d > worst.get(key, 0): worst[key] = d
    return part, worst


def main():
    p = argparse.ArgumentParser(); p.add_argument('--town', default='grapevine'); p.add_argument('--house'); p.add_argument('--least', type=float, default=1.0); p.add_argument('--out'); p.add_argument('--all', action='store_true'); p.add_argument('--limit', type=int); p.add_argument('--jobs', type=int); p.add_argument('--middles', action='store_true'); a = p.parse_args()
    if a.middles: return middles()
    global _all; t0 = time.time(); tagged(); data, cat = only(a.town), pieces.Catalog(ART); _all = (data, cat, a)
    parts = [a.house] if a.house else ['street'] + [b.id for b in sorted(data['buildings'], key=lambda b: -sum(len(r.items) for r in b.plan.rooms) if b.plan else 0) if b.lot['town'] == a.town and b.enter]
    worst = {}
    with multiprocessing.get_context('fork').Pool(min(len(parts), a.jobs or os.cpu_count() or 4), maxtasksperchild=6) as pool:
        for part, found in pool.imap_unordered(measure, parts): worst.update(found)
    print('%d parts, %.0f s' % (len(parts), time.time() - t0))
    rows = sorted(worst.items(), key=lambda q: -q[1]); lines = ['%4.0f cm  %-9s %-34s %-9s %-34s %s %s' % (d * 100, k[0], k[1][:34], k[3], k[4][:34], k[2], k[5]) for k, d in rows]
    if a.out: open(a.out, 'w').write('\n'.join(lines) + '\n')
    kinds = collections.Counter(' in '.join(sorted((k[0], k[3]))) for k, _ in rows); print('\n'.join(lines if a.all else lines[:40])); print('%d pairs go through each other by more than %g cm in %s:' % (len(rows), a.least, a.house or a.town), dict(kinds.most_common()))
    if a.limit is not None and len(rows) > a.limit: sys.exit('more than the %d that are known' % a.limit)


if __name__ == '__main__': main()
