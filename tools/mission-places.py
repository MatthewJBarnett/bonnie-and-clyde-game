#!/usr/bin/env python3
"""Is every place that the content names a place where somebody can stand, and where a car fits? Worst first.
    python3 tools/mission-places.py [--all] [--id=sm_driving_02] [--json] [--quick] [--write] [--cameras] [--early]        (needs numpy; run tools/export-data.mjs before it)
Reads what the map is made from (Content/Data: buildings.json, World/*; the yard things and street furniture as world_buildings_town.py works them out, left out with --quick) and the
exported missions, encounters, residents and collectibles. A point is worked out as BCMissionWorld::PlaceToWorld and Ground do it in the game: by what it means (front door, inside, a use
point, part of a trip), then onto the road, into a room, onto a roof or out through a wall.
FAULT: nobody can stand there, or it is another place than the words say. CHECK: probably fine, look at it. --write: _ground.js for the story kit, after houses or tunnels have changed. Exit code 1 when there is a fault.
--early: in the order in which players come to them. --cameras: _cameras.js, after houses have changed.
Not known here: cars that the traffic parks. The game looks for a free spot around the point for people (up to 2.7 m)."""
import collections, heapq, json, math, os, struct, sys, zlib
import numpy as np
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); DATA = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Data')
load = lambda n: json.load(open(os.path.join(DATA, n + '.json'), encoding='utf-8'))
HALF = 252000


def readz(name):
    d = open(os.path.join(DATA, 'World', name + '.bcz'), 'rb').read(); w, h, b, f, n, z = struct.unpack('<6i', d[4:28])
    a = np.frombuffer(zlib.decompress(d[28:28 + z]), '<u2' if b == 2 else 'u1').reshape(h, w).copy(); return np.cumsum(a, 1, dtype=a.dtype) if f else a


class House:
    def __init__(s, b): s.b = b; s.id = b['id']; s.x, s.y, s.z = b['x'], b['y'], b['z']; a = math.radians(b['yaw']); s.c, s.s = math.cos(a), math.sin(a); s.hx, s.hy, s.h = b['d'] / 2, b['w'] / 2, b['h']; s._door()
    def local(s, x, y): dx, dy = x - s.x, y - s.y; return dx * s.c + dy * s.s, -dx * s.s + dy * s.c
    def world(s, u, v): return s.x + u * s.c - v * s.s, s.y + u * s.s + v * s.c
    def outside(s, x, y): u, v = s.local(x, y); return max(abs(u) - s.hx, abs(v) - s.hy)
    def _door(s):
        q = next((d for d in s.b['doors'] if d.get('main')), None)
        if q is None: s.entrance = (s.hx + 110, 0, 1, 0); return
        o = (math.copysign(1, q['x']), 0) if q['ax'] == 'y' else (0, math.copysign(1, q['y'])); s.entrance = (q['x'] + o[0] * 110, q['y'] + o[1] * 110, *o)


class Lines:
    """Polylines filed by 64 m squares."""
    def __init__(s, rows):
        s.c = collections.defaultdict(list)
        for key, pts, half in rows:
            half = half if isinstance(half, list) else [half] * len(pts)
            for i in range(len(pts) - 1):
                a, b = pts[i], pts[i + 1]
                for cx in range(int(min(a[0], b[0]) // 6400), int(max(a[0], b[0]) // 6400) + 1):
                    for cy in range(int(min(a[1], b[1]) // 6400), int(max(a[1], b[1]) // 6400) + 1): s.c[cx, cy].append((key, a, b, half[i], half[i + 1]))
    def near(s, x, y, reach):
        """(distance to the middle, half width, key, point, direction) or None"""
        best = None; r = int(reach // 6400) + 1; cx, cy = int(x // 6400), int(y // 6400)
        for ring in range(r + 1):
            if best and best[0] < (ring - 1) * 6400: break
            for i in range(-ring, ring + 1):
                for j in range(-ring, ring + 1):
                    if max(abs(i), abs(j)) != ring: continue
                    for key, a, b, h0, h1 in s.c.get((cx + i, cy + j), ()):
                        dx, dy = b[0] - a[0], b[1] - a[1]; t = min(1, max(0, ((x - a[0]) * dx + (y - a[1]) * dy) / max(1, dx * dx + dy * dy))); p = (a[0] + dx * t, a[1] + dy * t, a[2] + (b[2] - a[2]) * t); d = math.hypot(x - p[0], y - p[1])
                        if best is None or d < best[0]: n = max(1e-6, math.hypot(dx, dy)); best = (d, h0 + (h1 - h0) * t, key, p, (dx / n, dy / n))
        return best if best and best[0] <= reach else None


def pip(P, x, y):
    s = False; q = P[-1]
    for p in P:
        if (p[1] > y) != (q[1] > y) and x < (q[0] - p[0]) * (y - p[1]) / (q[1] - p[1]) + p[0]: s = not s
        q = p
    return s


class World:
    def __init__(s, quick):
        s.H = readz('height').astype(np.float32) * (100 / 256); N, S = load('World/network'), load('World/structures'); s.places = {l['id']: l for l in load('locations')}
        s.houses = [House(b) for b in load('buildings')]; s.by = {}; s.grid = collections.defaultdict(list)
        for h in s.houses:
            s.by.setdefault(h.id, h)
            if h.b.get('loc'): s.by[h.b['loc']] = h
            r = math.hypot(h.hx, h.hy)
            for i in range(int((h.x - r) // 3200), int((h.x + r) // 3200) + 1):
                for j in range(int((h.y - r) // 3200), int((h.y + r) // 3200) + 1): s.grid[i, j].append(h)
        s.net = N; s.roads = Lines((e['id'], e['pts'], e['half']) for e in N['edges']); s.rails = Lines((r['id'], r['pts'], 0) for r in N['rail'])
        s.rivers = Lines((r['id'], r['pts'], r['half']) for r in N['rivers'] if not r['dry']); s.lakes = S['lakes']; s.bridges = Lines((b['id'], b['pts'], b['half']) for b in S['bridges']); s.tunnels = [(t['id'], t['pts'] + [c['pos'] for c in t.get('chambers', [])]) for t in S['tunnels']]
        d = open(os.path.join(DATA, 'World', 'trees.bin'), 'rb').read(); n, _, nt = struct.unpack('<3i', d[4:16]); T = np.frombuffer(d[16 + 4 * (nt * nt + 1):], dtype=[('x', '<f4'), ('y', '<f4'), ('z', '<u2'), ('sp', 'u1'), ('v', 'u1'), ('yaw', 'u1'), ('s', 'u1'), ('t', 'u1'), ('d', 'u1')])
        P = load('World/scatter')['plants']; trunk = np.array([p.get('trunk', 0) if p.get('solid') else 0 for p in P], np.float32); r = trunk[T['sp']] * T['s'] / 100; m = r > 8; s.T = np.stack([T['x'][m], T['y'][m], r[m]], 1); s.tg = collections.defaultdict(list)
        for i, (x, y, _) in enumerate(s.T): s.tg[int(x // 1600), int(y // 1600)].append(i)
        s.graph = collections.defaultdict(list); s.edges = {e['id']: e for e in N['edges']}
        for e in N['edges']: l = sum(math.dist(p[:2], q[:2]) for p, q in zip(e['pts'], e['pts'][1:])); s.graph[e['a']].append((e['b'], l, e, 1)); s.graph[e['b']].append((e['a'], l, e, -1))
        s.routes = {}; s.things = collections.defaultdict(list); s.items = {}; s.fences = Lines((f['kind'], f['pts'], 0) for f in N.get('fences', []) if f['kind'] != 'half_buried')
        if not quick: s.dress()
    def dress(s):
        """Derricks, tanks, wagons, stalls, tents, poles and benches are in no file: the map maker works them out, the same every time."""
        bc = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Python', 'bc'); sys.path.insert(0, bc); sys.dont_write_bytecode = True
        import world_buildings_compile as c, world_buildings_town as t, world_buildings_furnish as f
        d = c.world(); street, _ = t.dress(d); size = {}
        for table in (t.SMALL, t.SIZES, c.YARD): size.update({k: v for k, v in table.items() if isinstance(v, (tuple, list)) and len(v) >= 2})
        get = lambda o, k: o[k] if isinstance(o, dict) else getattr(o, k)
        for o in list(d['props']) + list(street):
            n = get(o, 'n'); z = size.get(n)
            if n in c.FLAT or not z or n.startswith(('litter', 'straw')): continue
            x, y = get(o, 'x') * 100, get(o, 'y') * 100; a = math.radians(get(o, 'yaw')); s.things[int(x // 1600), int(y // 1600)].append((n, x, y, math.cos(a), math.sin(a), z[1] * 50, z[0] * 50, z[2] * 100 if len(z) > 2 else 200))
        for b in d['buildings']:
            rows = [(i['n'], i['x'] * 100, i['y'] * 100, i['z'] * 100, math.radians(i['r']), *[v * 100 for v in f.ITEMS[i['n']][:3]]) for q in b.plan.rooms for i in q.items if i.get('b') and i['n'] in f.ITEMS] if b.plan and b.enter else []
            if rows: s.items[b.id] = rows
    def thing(s, x, y, room):
        """The yard thing whose ground reaches to within `room` of the point."""
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                for n, px, py, c, q, hx, hy, _ in s.things.get((int(x // 1600) + i, int(y // 1600) + j), ()):
                    dx, dy = x - px, y - py; u, v = dx * c + dy * q, -dx * q + dy * c
                    if abs(u) < hx + room and abs(v) < hy + room: return n, hx, hy, min(hx + 0 - abs(u), hy - abs(v))
        return None
    def at(s, x, y): u, v = min(max(x / 100 + 2520, 0), 5038.9), min(max(y / 100 + 2520, 0), 5038.9); i, j = int(u), int(v); a, b = u - i, v - j; H = s.H; return float((H[j, i] * (1 - a) + H[j, i + 1] * a) * (1 - b) + (H[j + 1, i] * (1 - a) + H[j + 1, i + 1] * a) * b)
    def slope(s, x, y, r=100.): return math.degrees(math.atan(math.hypot(s.at(x + r, y) - s.at(x - r, y), s.at(x, y + r) - s.at(x, y - r)) / (2 * r)))
    def water(s, x, y):
        """(depth in cm, name)"""
        g = s.at(x, y); q = s.rivers.near(x, y, 9000)
        if q and q[0] < q[1] and q[3][2] > g + 5: return q[3][2] - g, q[2]
        for l in s.lakes:
            if l['level'] > g + 5 and pip(l['pts'], x, y): return l['level'] - g, l['id']
        return 0, None
    def house(s, x, y, reach=0.):
        """The nearest footprint, as FindFootprint finds it."""
        best = None; k = int(reach // 3200) + 1 if reach else 0
        for i in range(-k, k + 1):
            for j in range(-k, k + 1):
                for h in s.grid.get((int(x // 3200) + i, int(y // 3200) + j), ()):
                    o = max(h.outside(x, y), 0)
                    if o <= reach and (best is None or o < best[0]): best = (o, h)
        return best[1] if best else None
    def furniture(s, h, x, y, z, room=0.):
        """What stands in this house at a point (z above the ground floor)."""
        u, v = h.local(x, y)
        for n, px, py, pz, a, w, d, t in s.items.get(h.id, ()):
            if pz <= z < pz + t:
                dx, dy = u - px, v - py; c, q = math.cos(a), math.sin(a)
                if abs(dx * c + dy * q) < d / 2 + room and abs(-dx * q + dy * c) < w / 2 + room: return n
        return None
    def clear(s, target, tz, e, ez):
        """The game looks from what is filmed back to the lens. How far it gets: (share of the way, what is in the way)."""
        if target.slot == 'below': return 1., None
        D = math.dist((target.x, target.y), e); T = target.house if target.slot in ('in', 'mark') else None; L = math.hypot(D, ez - tz); n = max(4, int(L / 15)); room = None; u0 = v0 = 0
        for i in range(int(n * 45 / max(L, 90)) + 1, n + 1):
            k = i / n; x, y, z = target.x + (e[0] - target.x) * k, target.y + (e[1] - target.y) * k, tz + (ez - tz) * k; h = s.house(x, y)
            if T is not None:
                if h is not T: return k, 'the outer wall of ' + T.id
                u, v = T.local(x, y); lz = z - T.z; R = next((q for q in T.b.get('rooms', []) if q['x0'] <= u <= q['x1'] and q['y0'] <= v <= q['y1'] and q['z'] - 20 <= lz < q['z'] + q['h']), None)
                if R is None and room is not None: return k, 'the ceiling or a wall of ' + T.id
                if room is not None and R is not room:
                    if not any(abs((q['y'] if q['ax'] == 'y' else q['x']) - (v if q['ax'] == 'y' else u)) < q['w'] / 2 and abs((q['x'] if q['ax'] == 'y' else q['y']) - (u if q['ax'] == 'y' else v)) < 40 and lz < q['z'] + q['h'] for q in T.b['doors']): return k, 'a wall between two rooms of ' + T.id
                room = R; f = s.furniture(T, x, y, lz)
                if f and L * k > 90: return k, 'a ' + f
            else:
                if h and h.z - 50 < z < h.z + h.h: return k, h.id
                if s.at(x, y) > z + 10: return k, 'the ground'
                if L * k > 120:
                    t = s.thing(x, y, 8)
                    if t and z < s.at(x, y) + next(q[7] for c in [s.things] for i2 in (-1, 0, 1) for j2 in (-1, 0, 1) for q in c.get((int(x // 1600) + i2, int(y // 1600) + j2), ()) if q[0] == t[0]): return k, 'a ' + t[0]
                    if z < s.at(x, y) + 350 and s.tree(x, y, 8): return k, 'a tree'
        return 1., None
    def tree(s, x, y, room):
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                for t in s.tg.get((int(x // 1600) + i, int(y // 1600) + j), ()):
                    p = s.T[t]
                    if math.hypot(p[0] - x, p[1] - y) < p[2] + room: return True
        return False
    def route(s, a, b):
        """Along the roads between two points, like FindRoute."""
        key = (round(a[0]), round(a[1]), round(b[0]), round(b[1]))
        if key in s.routes: return s.routes[key]
        def ends(p):
            q = s.roads.near(p[0], p[1], 60000)
            if not q: return None
            e = s.edges[q[2]]; pts = e['pts']; return e, min(range(len(pts)), key=lambda i: math.dist(pts[i][:2], q[3][:2]))
        A, B = ends(a), ends(b); out = None
        if A and B:
            (ea, ka), (eb, kb) = A, B; ln = lambda P: sum(math.dist(p[:2], q[:2]) for p, q in zip(P, P[1:]))
            if ea is eb: out = ea['pts'][min(ka, kb):max(ka, kb) + 1]; out = out if ka <= kb else out[::-1]
            else:
                heads = {ea['a']: ea['pts'][:ka + 1][::-1], ea['b']: ea['pts'][ka:]}; tails = {eb['a']: eb['pts'][:kb + 1], eb['b']: eb['pts'][kb:][::-1]}; dist = {}; back = {}; k = 0; Q = [(ln(p), i, n, None) for i, (n, p) in enumerate(heads.items())]; heapq.heapify(Q); k = 9
                while Q:
                    d, _, n, via = heapq.heappop(Q)
                    if n in dist: continue
                    dist[n] = d; back[n] = via
                    for m, l, e, w in s.graph[n]:
                        if m not in dist: k += 1; heapq.heappush(Q, (d + l, k, m, (n, e, w)))
                T = [(dist[n] + ln(p), n) for n, p in tails.items() if n in dist]
                if T:
                    n = min(T)[1]; mid = []; j = n
                    while back[j]: p, e, w = back[j]; mid.append(e['pts'] if w > 0 else e['pts'][::-1]); j = p
                    out = heads[j] + [q for P in reversed(mid) for q in P] + tails[n]
        s.routes[key] = out; return out


WORD = dict(road='road', roof='roof', top='top', cellar='below', tunnel='below', drain='below', mine='below'); WORD['in'] = WORD['inside'] = 'in'
BACK = {'vault', 'closet', 'cell', 'stair', 'hidden', 'privy', 'tunnel', 'records'}
OPEN_AIR = ('camp', 'site', 'roadside', 'oilfield', 'bridge', 'racetrack', 'airfield', 'quarry', 'cave', 'lake', 'docks', 'still', 'dancehall')


class Spot:
    __slots__ = 'x y slot house notes far meant level'.split()
    def __init__(s, x, y, slot, house=None): s.x, s.y, s.slot, s.house, s.notes, s.far, s.meant, s.level = x, y, slot, house, [], 0, None, 0


def resolve(W, p, actors, anchor=None):
    """None: only known while playing."""
    if p is None: return None
    if isinstance(p, str): p = {'loc': p}
    slot = 'in' if p.get('indoor') else 'open'
    for k in ('side', 'snap', 'level', 'layer'): slot = WORD.get(p.get(k), slot)
    dx, dz = p.get('dx', 0) or 0, p.get('dz', 0) or 0
    if p.get('spawn'):
        q = actors.get(p['spawn'])
        if q is None: return None
        if not (dx or dz or slot != 'open'): return q
        return settle(W, Spot(q.x - dz * 100, q.y + dx * 100, slot))
    ref = p.get('ref'); loc = p.get('loc'); rid = ref[1] if ref else loc; h = W.by.get(rid) if rid else None; r = None
    if p.get('mark') or p.get('door'): slot = 'mark'
    if ref and ref[0] == 'way':
        A, B = W.places.get(ref[1]), W.places.get(ref[2]); path = A and B and W.route((A['ux'], A['uy']), (B['ux'], B['uy']))
        if path:
            L = sum(math.dist(a[:2], b[:2]) for a, b in zip(path, path[1:])) * ref[3]
            for a, b in zip(path, path[1:]):
                d = math.dist(a[:2], b[:2])
                if L <= d: k = L / max(d, 1); r = Spot(a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k, slot); break
                L -= d
            r = r or Spot(*path[-1][:2], slot)
    elif h is not None and p.get('mark'):
        kind, _, role = p['mark'].partition(':'); M = [m for m in h.b.get('marks', []) if m['t'] == kind]; m = next((m for m in M if not role or m.get('role') == role or m.get('item') == role), M[0] if M else None)
        if m: r = Spot(*h.world(m['x'], m['y']), 'mark', h)
    elif h is not None and p.get('door'):
        q = next((q for q in h.b['doors'] if (q.get('main') if p['door'] == 'main' else q['k'] == p['door'])), None)
        if q: side = q['x'] if q['ax'] == 'y' else q['y']; sg = (1 if side >= 0 else -1) if 'out' in (q['a'], q['b']) else 1; r = Spot(*h.world(q['x'] + (sg * 110 if q['ax'] == 'y' else 0), q['y'] + (0 if q['ax'] == 'y' else sg * 110)), 'mark', h)
    elif ref and h is not None and abs(ref[2]) <= 15 and abs(ref[3]) <= 15:
        if ref[0] == 'front': ex, ey, ox, oy = h.entrance; o = ref[3] * 100 - 110; r = Spot(*h.world(ex + ox * o - oy * ref[2] * 100, ey + oy * o + ox * ref[2] * 100), slot)
        elif ref[0] == 'back': r = Spot(*h.world(-h.hx - ref[3] * 100, ref[2] * 100), slot)
        else: r = Spot(*h.world(ref[3] * 100, ref[2] * 100), slot)
    if r is None:
        miss = p.get('mark') or p.get('door')
        if slot == 'mark': slot = 'in'
        if loc:
            l = W.places.get(loc)
            if not l: return None
            b = h if not l.get('radius') else None
            if b is not None and abs(dx) < .01 and abs(dz) < .01: r = Spot(*(b.world(*b.entrance[:2]) if slot == 'open' else (b.x, b.y)), slot)
            else: r = Spot((b.x if b else l['ux']) - dz * 100, (b.y if b else l['uy']) + dx * 100, slot)
        elif 'x' in p and 'z' in p: r = Spot(-(p['z'] + dz) * 100, (p['x'] + dx) * 100, slot)
        elif anchor: r = Spot(anchor[0] - dz * 100, anchor[1] + dx * 100, slot)
        else: return None
        if miss: r.notes.append(('CHECK', 40, f'{rid} has no "{miss}": somewhere in the house instead'))
    r.meant = rid; return settle(W, r)


def settle(W, r):
    ox, oy = r.x, r.y
    if r.slot == 'mark': return r
    if r.slot == 'road':
        q = W.roads.near(r.x, r.y, 30000)
        if q: d, half, _, p, (ax, ay) = q; lim = max(0, half - 120); side = max(-lim, min(lim, (r.x - p[0]) * -ay + (r.y - p[1]) * ax)); r.x, r.y = p[0] - ay * side, p[1] + ax * side
        else: r.notes.append(('FAULT', 80, 'no road within 300 m'))
    elif r.slot == 'below':
        best = min(((math.dist((r.x, r.y), t[:2]), t) for _, T in W.tunnels for t in T), default=(1e9, None), key=lambda q: q[0]); h = W.house(r.x, r.y, min(2500, best[0])); c = h and next((q for q in h.b.get('rooms', []) if q['l'] < 0), None)
        if c: r.house = h; u, v = h.local(r.x, r.y); k, m = min(80, (c['x1'] - c['x0']) / 2), min(80, (c['y1'] - c['y0']) / 2); r.x, r.y = h.world(min(max(u, c['x0'] + k), c['x1'] - k), min(max(v, c['y0'] + m), c['y1'] - m))
        elif best[0] < 6000: r.x, r.y = best[1][:2]
        else:
            o = W.house(r.x, r.y); q = min((math.dist((r.x, r.y), t[:2]), i) for i, T in W.tunnels for t in T); r.slot = 'in' if o else 'open'; r.house = o
            r.notes.append(('CHECK', 55, f'is meant below the ground: {o.id} has no cellar, so it is the ground floor') if o else ('FAULT', 85, f'is meant below the ground and lies in the open: no cellar within 25 m, {q[1]} is {q[0] / 100:.0f} m off'))
    elif r.slot in ('in', 'roof', 'top'):
        h = W.house(r.x, r.y, 1800)
        if h is None: r.notes.append(('CHECK' if W.places.get(r.meant or '', {}).get('type') in OPEN_AIR or r.meant is None else 'FAULT', 70, 'is meant inside a house, and none is within 18 m: under the open sky')); r.slot = 'open'
        else:
            r.house = h; u, v = h.local(r.x, r.y); u = min(max(u, -max(0, h.hx - 110)), max(0, h.hx - 110)); v = min(max(v, -max(0, h.hy - 110)), max(0, h.hy - 110))
            if r.slot == 'top':      # the highest storey inside
                r.slot = 'in'; r.level = max((q['l'] for q in h.b.get('rooms', [])), default=0); R = [q for q in h.b.get('rooms', []) if q['l'] == r.level and q['k'] not in BACK]
                q = min(R, key=lambda q: max(q['x0'] - u, u - q['x1'], 0) + max(q['y0'] - v, v - q['y1'], 0), default=None)
                if q: k, m = min(80, (q['x1'] - q['x0']) / 2), min(80, (q['y1'] - q['y0']) / 2); u, v = min(max(u, q['x0'] + k), q['x1'] - k), min(max(v, q['y0'] + m), q['y1'] - m)
                else: r.notes.append(('FAULT', 90, f'{h.id} has no rooms up there'))
            elif r.slot == 'in':
                if not h.b.get('enter'): r.notes.append(('FAULT', 90, f'is inside {h.id}, a house without a way in'))
                R = [q for q in h.b.get('rooms', []) if q['l'] == 0]; at = lambda a, b: next((q for q in R if q['x0'] <= a <= q['x1'] and q['y0'] <= b <= q['y1']), None); q = at(u, v)
                if q is None or q['k'] in BACK: e = h.entrance; q = at(e[0] - e[2] * 250, e[1] - e[3] * 250) or q
                if q: k, m = min(80, (q['x1'] - q['x0']) / 2), min(80, (q['y1'] - q['y0']) / 2); u, v = min(max(u, q['x0'] + k), q['x1'] - k), min(max(v, q['y0'] + m), q['y1'] - m)
                if r.meant and r.meant in W.by and W.by[r.meant] is not h and W.places.get(r.meant, {}).get('type') != 'town': r.notes.append(('FAULT', 75, f'is meant at {r.meant} and comes out inside {h.id}'))
            r.x, r.y = h.world(u, v)
    else:
        h = W.house(r.x, r.y)
        if h:
            u, v = h.local(r.x, r.y)
            if h.hx - abs(u) < h.hy - abs(v): u = math.copysign(h.hx + 160, u)
            else: v = math.copysign(h.hy + 160, v)
            r.x, r.y = h.world(u, v); again = W.house(r.x, r.y)
            if again and again is not h: r.notes.append(('FAULT', 95, f'is inside {h.id}, and the wall it is moved through leads into {again.id}'))
            elif math.dist((ox, oy), (r.x, r.y)) > 500: r.notes.append(('CHECK', 35, f'is inside {h.id} and is moved {math.dist((ox, oy), (r.x, r.y)) / 100:.0f} m out through the wall'))
    r.far = math.dist((ox, oy), (r.x, r.y)); return r


CAR = 260
def look(W, s, use, radius=0):
    """use: person, car (a car stands there), drive (somebody drives there), pass (a gate of a race)"""
    out = list(s.notes); add = lambda *a: out.append(a); x, y = s.x, s.y
    if abs(x) > HALF - 4000 or abs(y) > HALF - 4000: add('FAULT', 99, 'is at the edge of the world'); return out
    if s.slot in ('in', 'roof', 'mark', 'below') and s.house is not None:
        if use in ('car', 'drive') and s.house.b['use'] not in ('garage', 'barn', 'station'): add('FAULT', 88, f'a car has to be inside {s.house.id}')
        t = W.furniture(s.house, x, y, 60, 15) if s.slot == 'in' and not s.level else None
        if t:
            free = any(W.house(x + d * math.cos(a), y + d * math.sin(a)) is s.house and not W.furniture(s.house, x + d * math.cos(a), y + d * math.sin(a), 60, 36) for d in (90, 180, 270) for a in np.linspace(0, 5.5, 8))
            if not free: add('FAULT', 65, f'stands in a {t}, and there is no room within 2.7 m')
        return out
    if s.slot == 'below': return out
    br = W.bridges.near(x, y, 1500); onb = br and br[0] < br[1] + 50; dep, wet = W.water(x, y); road = W.roads.near(x, y, 13000); onroad = road and road[0] < road[1] + 60
    if dep > 60 and not (onb and (s.slot == 'road' or onroad)): add('FAULT' if dep > 130 or use != 'person' else 'CHECK', 92 if dep > 130 else 60, f'stands in {wet}, {dep / 100:.1f} m deep')
    elif dep > 25 and not onb: add('CHECK', 30, f'stands in {wet}, {dep:.0f} cm deep')
    a = W.slope(x, y); lim = 48 if use == 'person' else 24
    near = use in ('drive', 'pass') and road and road[0] < road[1] + radius      # the road itself lies inside the circle
    if near: return out
    if a > lim and not onroad and not onb: add('FAULT', 70 + min(20, a - lim), f'is on a slope of {a:.0f} degrees')
    elif a > lim - 12 and use != 'person' and not onroad and not onb: add('CHECK', 25, f'a car on a slope of {a:.0f} degrees')
    rl = W.rails.near(x, y, 1200)
    if rl and rl[0] < (170 if use == 'person' else 300) and use != 'pass': add('CHECK' if onroad and use != 'car' else 'FAULT', 78 if use == 'car' else 50, f'is on the rails, {rl[0] / 100:.1f} m from the middle of the track')
    t = W.thing(x, y, 20 if use == 'person' else 150)
    if use == 'person':
        if t and min(t[1], t[2]) > 80: deep = t[3]; add('FAULT' if deep > 270 else 'CHECK', 74 if deep > 270 else 22, f'is in the middle of a {t[0]}' if deep > 270 else f'is against a {t[0]}, the game moves it aside')
        if W.tree(x, y, 5): add('CHECK', 20, 'is in the trunk of a tree')
        return out
    q = W.fences.near(x, y, 600)
    if q and q[0] < 160 and not onroad: add('CHECK', 27, f'a fence ({q[2]}) runs {q[0] / 100:.1f} m from the car')
    if not onroad and not near:
        if not road and W.places.get(s.meant or '', {}).get('type') not in ('racetrack', 'airfield'): add('FAULT' if use != 'car' else 'CHECK', 72, 'is more than 130 m from any road')
        if t: add('FAULT' if use == 'car' and t[3] > 0 else 'CHECK', 66 if t[3] > 0 else 29, f'a car stands in a {t[0]}' if t[3] > 0 else f'a {t[0]} stands close to the car')
        if use == 'car':
            for k in range(8):
                h = W.house(x + CAR * math.cos(k * math.pi / 4), y + CAR * math.sin(k * math.pi / 4))
                if h: add('CHECK', 28, f'a car has less than {CAR / 100:.1f} m to the wall of {h.id}'); break
            if W.tree(x, y, 130): add('CHECK', 32, 'a tree stands where the car stands')
    return out


def walkable(W, a, b):
    """A way on foot between two points in the open: squares of 4 m, around houses, deep water and steep ground. None when there is none, else metres."""
    c = 400; ax, ay, bx, by = [int(round(v / c)) for v in (*a, *b)]; m = 45; x0, x1, y0, y1 = min(ax, bx) - m, max(ax, bx) + m, min(ay, by) - m, max(ay, by) + m; memo = {}
    def ok(i, j):
        if (i, j) in ((ax, ay), (bx, by)): return True
        if (i, j) not in memo:
            x, y = i * c, j * c; v = not W.house(x, y)
            if v:
                if W.water(x, y)[0] > 120: q = W.bridges.near(x, y, 1500); v = bool(q and q[0] < q[1] + 250)
                elif W.slope(x, y, 200) > 50: v = False
            memo[i, j] = v
        return memo[i, j]
    Q = [(0, 0, ax, ay)]; seen = set()
    while Q:
        _, g, i, j = heapq.heappop(Q)
        if (i, j) in seen: continue
        seen.add((i, j))
        if (i, j) == (bx, by): return g * 4
        if len(seen) > 60000: return -1
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                p, q = i + di, j + dj
                if (di or dj) and x0 <= p <= x1 and y0 <= q <= y1 and (p, q) not in seen and ok(p, q): n = g + math.hypot(di, dj); heapq.heappush(Q, (n + math.hypot(bx - p, by - q), n, p, q))
    return None


CAST = ('clyde', 'bonnie', 'buck', 'blanche', 'wd_jones', 'raymond', 'henry_methvin', 'player', 'p1')
def film(W, c, actors, here, off=None, move=True):
    """(where the camera is hung up, share of the way that is free, what is in the way, metres) for one shot, at its beginning and its end, whichever is worse."""
    cam = c['cam']
    def who(p):
        if isinstance(p, dict) and p.get('spawn') in CAST and p['spawn'] not in actors: return here
        return resolve(W, p, actors)
    a, b = who(cam.get('at')), who(cam.get('look') or cam.get('at')); seen = [p.get('spawn') for p in (cam.get('at'), cam.get('look')) if isinstance(p, dict)]
    # Players stand where the scene is; and whoever has walked since they came is not where they were put.
    if a and (b is None or math.dist((a.x, a.y), (b.x, b.y)) > 6000) and any(seen): b = a
    if b and (a is None or math.dist((a.x, a.y), (b.x, b.y)) > 6000) and any(seen): a = b
    if not a or not b: return None
    f = off or cam.get('from') or [0, 2, 5]; level = lambda q: q.house.z if q.house is not None and q.slot in ('in', 'mark') else W.at(q.x, q.y); look = cam.get('look') or cam.get('at'); worst = None
    tz = level(b) + (160 if isinstance(look, dict) and look.get('spawn') else 130 if not (isinstance(look, dict) and look.get('dy')) else 20 + look['dy'] * 100); mv = cam.get('move') or [0, 0, 0]
    for k in (0, 1) if move and cam.get('move') else (0,):
        g = [f[n] + mv[n] * k for n in range(3)]; e = (a.x - g[2] * 100, a.y + g[0] * 100); ez = max(level(a) + g[1] * 100, W.at(*e) + 25 if W.at(*e) - level(a) - g[1] * 100 < 120 and b.slot == 'open' else -1e9); d = math.dist((b.x, b.y, tz), (*e, ez))
        if d < 30: continue
        share, what = W.clear(b, tz, e, ez)
        if worst is None or share < worst[1]: worst = (a, share, what, d / 100)
    return worst


def better(W, c, actors, here):
    """The smallest change of the camera's place that lets it see. None when there is none."""
    f = c['cam'].get('from') or [0, 2, 5]; d = math.hypot(f[0], f[2]); a0 = math.atan2(f[2], f[0]); rows = []
    for turn in range(0, 181, 15):
        for sign in (1, -1):
            for size in (1, .85, .7, .55, .4):
                for up in (0, .6, -.5, 1.5, 3): rows.append((turn / 25 + (1 - size) * 5 + abs(up) * .8, turn * sign, size, up))
    for cost, turn, size, up in sorted(rows):
        if d * size < 1.1 and d > 1.1 or f[1] + up < .4: continue
        g = [round(d * size * math.cos(a0 + math.radians(turn)), 1), round(f[1] + up, 2), round(d * size * math.sin(a0 + math.radians(turn)), 1)]; q = film(W, c, actors, here, g)
        if q and q[1] >= .97: return g
    return None


shown = []
def missions(W, say):
    seen = 0
    for m in load('missions'):
        parked, came = {}, {}; actors = {}; setup = m.get('setup') or {}; here = None
        def spawns(rows, where):
            nonlocal seen
            for q in rows or []:
                s = resolve(W, q.get('at'), actors) if q.get('at') else None
                if s is None: continue
                seen += 1; [actors.__setitem__(k, s) for k in [q['key']] + [f"{q['key']}_{i}" for i in range(q.get('count') or 0)]]
                if q['type'] == 'vehicle' and s.slot != 'in':
                    for k, o in parked.items():
                        if any(z['type'] == 'jump' and not z.get('if') for z in m['stages'][came[k] + 1:int(where.split()[0]) if where[0].isdigit() else 0]): continue      # another branch
                        if k != q['key'] and math.dist((o.x, o.y), (s.x, s.y)) < 330: say(m['id'], where, f"vehicle {q['key']}", [('FAULT', 64, f'stands {math.dist((o.x, o.y), (s.x, s.y)) / 100:.1f} m from the car {k}')], s)
                    parked[q['key']] = s; came[q['key']] = int(where.split()[0]) if where[0].isdigit() else -1
                if not (q.get('type') == 'ped' and q.get('behavior') == 'drive'): say(m['id'], where, f"{q['type']} {q['key']}", look(W, s, 'car' if q['type'] == 'vehicle' else 'person'), s)
        g = m.get('giver')
        if g and g.get('location'):
            here = resolve(W, g['location'], actors); seen += 1
            if here: say(m['id'], 'giver', g['name'], look(W, here, 'person'), here)
        if setup.get('teleport'): here = resolve(W, setup['teleport'], actors); seen += 1; say(m['id'], 'setup', 'everybody', look(W, here, 'person'), here)
        spawns(m.get('spawn'), 'start')
        for i, st in enumerate(m['stages']):
            w = f"{i} {st['type']}"; t = st['type']
            if t == 'label': here = None      # several roads may lead here
            if st.get('teleport'):
                s = resolve(W, st['teleport'], actors); seen += 1
                if s: say(m['id'], w, 'everybody', look(W, s, 'person'), s); here = s
            for k in st.get('remove') or []: parked.pop(k, None)
            spawns(st.get('spawn'), w)
            for k in ('at', 'deliver'):
                p = st.get(k); s = resolve(W, p, actors) if p and not isinstance(p, bool) else None
                if s is None: continue
                seen += 1; drive = st.get('inVehicle') or t == 'deliver' and st.get('vehicle')
                if drive:
                    q = W.roads.near(s.x, s.y, 13000); named = isinstance(p, str) or p.get('loc') or (p.get('ref') or [''])[0] == 'front'
                    if named and q and q[0] > max(200, (st.get('radius') or 8) * 100 - 200): s = Spot(q[3][0], q[3][1], 'road')
                rows = look(W, s, 'drive' if drive else 'person', (st.get('radius') or 8) * 100)
                # A wide circle: beside the point is good enough.
                if (st.get('radius') or 0) >= 10 and not drive: rows = [('CHECK' if 'slope' in x or 'deep' in x or 'middle of a' in x else v, n, x) for v, n, x in rows]
                say(m['id'], w, 'goal', rows, s)
                if here and not drive and s.slot == here.slot == 'open' and not st.get('teleport'):
                    d = math.dist((here.x, here.y), (s.x, s.y))
                    if 300 < d < 40000 and (st.get('onFoot') or t in ('sneak', 'interact', 'plant', 'rescue') and d < 25000):
                        far = walkable(W, (here.x, here.y), (s.x, s.y))
                        if far is None: say(m['id'], w, 'way', [('FAULT', 86, f'no way on foot from the last place, {d / 100:.0f} m off')], s)
                        elif far > d / 100 * 3 + 80: say(m['id'], w, 'way', [('CHECK', 38, f'{d / 100:.0f} m off, and {far:.0f} m to walk')], s)
                here = s
            afoot = st.get('onFoot') or t == 'follow' and any(q['key'] == st.get('key') and q['type'] == 'ped' and q.get('behavior') != 'drive' for x in m['stages'] for q in x.get('spawn') or [])
            for k in ('checkpoints', 'path'):
                for n, p in enumerate(st.get(k) or []):
                    s = resolve(W, p, actors); seen += 1
                    if s: say(m['id'], w, f'gate {n + 1}', look(W, s, 'person' if afoot else 'pass', 1200), s); here = s
            for j in st.get('friends') or []:
                for q in j['steps']:
                    s = resolve(W, q['at'], actors); seen += 1
                    if s: say(m['id'], w, 'friend: ' + j['task'][:40], look(W, s, 'person'), s)
            for q in st.get('place') or []:
                s = resolve(W, q.get('at'), actors) if q.get('at') else None
                if s: seen += 1; actors[q['key']] = s; say(m['id'], w, 'actor ' + q['key'], look(W, s, 'person'), s)
            for n, c in enumerate(st.get('shots') or []):
                seen += 1; q = film(W, c, actors, here)
                if q is None: continue
                a, share, what, metres = q
                if share < .6: say(m['id'], w, 'scene', [('FAULT' if share < .25 or metres * share < 1.2 and metres > 2 else 'CHECK', 80 - share * 60, f'shot {n + 1}: {what} stands {metres * share:.1f} m from what is filmed; the lens should be {metres:.1f} m away')], a)
                shown.append((m, i, n, c, dict(actors), here))
    return seen


def others(W, say):
    n = 0
    for e in load('encounters'):
        for k in e['where'].get('near') or []:
            n += 1
            if k not in W.places: say(e['id'], 'where', k, [('FAULT', 90, 'no such place')], None)
        def walk(o, w):
            nonlocal n
            if isinstance(o, dict):
                if o.get('loc'):
                    s = resolve(W, o, {}); n += 1
                    if s: say(e['id'], w, o['loc'], look(W, s, 'person'), s)
                for k, v in o.items(): walk(v, k)
            elif isinstance(o, list): [walk(v, w) for v in o]
        walk(e.get('stages'), 'stage'); walk(e.get('spawn'), 'spawn')
    for r in load('residents'):
        for k in ('homeAt', 'workAt'):
            if not r.get(k): continue
            n += 1; s = resolve(W, r[k], {})
            if s is None: say(r['id'], k, str(r[k]), [('FAULT', 90, 'no such place')], None)
            elif r[k].get('dx') or r[k].get('dz') or W.by.get(r[k]['loc']) is None: say(r['id'], k, r[k]['loc'], [(('CHECK' if k == 'homeAt' else v), g, x) for v, g, x in look(W, s, 'person')], s)
        for q in r.get('routine') or []:
            a = q['at']; n += 1
            if a in ('home', 'work') or isinstance(a, dict): continue
            if a not in W.places: say(r['id'], 'routine', a, [('FAULT', 90, 'no such place')], None)
            else: s = resolve(W, a, {}); say(r['id'], 'routine', a, look(W, s, 'person'), s)
    for c in load('collectibles'):
        s = resolve(W, c['at'], {}); n += 1
        if s: say(c['id'], 'thing', c['title'][:30], look(W, s, 'person'), s)
    return n


# Houses which are no place on the map, and in which a mission happens all the same: by their id in buildings.json.
HOMES = {'dallas_swiss_avenue_003': 'house', 'grapevine_main_street_004': 'store'}


def write(W):
    """src/content/missions/_ground.js: what the story kit has to know of the real ground to put points into houses and tunnels."""
    m = lambda v: round(v / 100, 1); houses = {}; tunnels = {}
    for k in sorted([*W.places, *HOMES]):
        h = W.by.get(k)
        if h and (k in HOMES or W.places[k]['type'] != 'town'): houses[k] = [m(h.y), m(-h.x), m(h.hy), m(h.hx), h.b['yaw'], int(any(q['l'] < 0 for q in h.b.get('rooms', []))), m(h.entrance[0]), m(h.entrance[1]), round(h.entrance[2]), round(h.entrance[3]), int(bool(h.b.get('enter')))]
    for i, T in ((t['id'], t['pts']) for t in load('World/structures')['tunnels']):
        run, rows = 0, [T[0]]
        for a, b in zip(T, T[1:]):
            run += math.dist(a[:2], b[:2])
            if run > 600: rows.append(b); run = 0
        tunnels[i] = [[m(p[1]), m(-p[0])] for p in rows + [T[-1]]]
    # The road past the door of each place: points every 10 m, 12 to each side, straight on at crossings.
    roads = {}
    def walk(e, k, w, start):
        out, need, at = [], 1000, start; seen = {e['id']}; pts = e['pts'][k + 1:] if w > 0 else e['pts'][:k + 1][::-1]
        while len(out) < 12:
            for p in pts:
                d = math.dist(at[:2], p[:2])
                while d >= need and len(out) < 12: t = need / d; at = (at[0] + (p[0] - at[0]) * t, at[1] + (p[1] - at[1]) * t); out.append(at); d = math.dist(at[:2], p[:2]); need = 1000
                need -= d; at = p
            if len(out) >= 12: break
            n = e['b'] if w > 0 else e['a']; tail = pts[-3:] if len(pts) > 1 else [start, *pts]; hx, hy = tail[-1][0] - tail[0][0], tail[-1][1] - tail[0][1]; best = None
            for _, _, q, v in W.graph[n]:
                if q['id'] in seen or len(q['pts']) < 2: continue
                P = q['pts'] if v > 0 else q['pts'][::-1]; j = min(3, len(P) - 1); gx, gy = P[j][0] - P[0][0], P[j][1] - P[0][1]; c = (hx * gx + hy * gy) / max(1, math.hypot(hx, hy) * math.hypot(gx, gy))
                if best is None or c > best[0]: best = (c, q, v, P)
            if not best or best[0] < -.2: break
            _, e, w, pts = best; seen.add(e['id'])
        return out
    for k in sorted([*W.places, *HOMES]):
        l = W.places.get(k, {'type': HOMES.get(k)}); h = W.by.get(k)
        if l['type'] == 'town': continue
        x, y = h.world(*h.entrance[:2]) if h else (l['ux'], l['uy']); q = W.roads.near(x, y, 16000)
        if not q: continue
        e = W.edges[q[2]]; i = min(range(len(e['pts']) - 1), key=lambda i: math.dist(e['pts'][i][:2], q[3][:2]) + math.dist(e['pts'][i + 1][:2], q[3][:2])); a, b = walk(e, i, -1, q[3]), walk(e, i, 1, q[3]); roads[k] = [m(q[1]), len(a), *[[m(p[1]), m(-p[0])] for p in a[::-1] + [q[3]] + b]]
    with open(os.path.join(ROOT, 'src', 'content', 'missions', '_ground.js'), 'w', encoding='utf-8') as f:
        f.write('// Written by tools/mission-places.py --write from the data the map is made of. Not by hand.\n// house: place: [x, z, half across the front, half deep, yaw in Unreal, 1 with a cellar, the entrance point in the frame of the house (to the front, to the right) and the way out of the door]; tunnels: points every 6 m from the first entrance, x and z.\n')
        f.write('export const HOUSES=' + json.dumps(houses, separators=(',', ':')) + ';\nexport const TUNNELS=' + json.dumps(tunnels, separators=(',', ':')) + ';\n// place: half the width of the road past its door, the number of the point at the door, points every 10 m\nexport const ROADS=' + json.dumps(roads, separators=(',', ':')) + ';\n')


def cameras(W):
    """src/content/missions/_cameras.js: another place for every camera of the main story that sees a wall. Run it on freshly exported data."""
    p = os.path.join(ROOT, 'src', 'content', 'missions', '_cameras.js'); old = json.loads(open(p, encoding='utf-8').read().split('CAMERAS=')[1].rstrip().rstrip(';')) if os.path.exists(p) else {}
    missions(W, lambda *a: None); left = 0; done = 0
    for m, i, n, c, actors, here in shown:
        q = film(W, c, actors, here)
        if q is None or q[1] >= .6 or m['id'] in ('gv_opening',) or m['id'].startswith(('sm_mystery', 'sm_showbiz', 'bk_')): continue
        g = better(W, c, actors, here)
        if g is None: left += 1; print('no better place:', m['id'], i, n + 1, q[2]); continue
        f = c['cam']['from']; rows = old.setdefault(m['id'], []); r = next((r for r in rows if r[1] == f and r[2] == [i, n]), None); done += 1
        if r: r[1] = g
        else: rows.append([f, g, [i, n]])
    with open(p, 'w', encoding='utf-8') as f:
        f.write('// Written by tools/mission-places.py --cameras: a wall, a tree or a wardrobe stood in front of these cameras. mission: [[where the author hung it, where it hangs now, [stage, shot]], ...], metres in data axes.\n')
        f.write('export const CAMERAS=' + json.dumps(old, separators=(',', ':')) + ';\n')
    print(done, 'cameras moved,', left, 'left')


# How early somebody gets there, on the road of docs/unreal/first-hour.md: the day it opens, then the order in which jobs are offered.
def early():
    order = {}; rows = []
    for m in load('missions'):
        r = m.get('requires') or {}; day = r.get('afterDay'); day = r.get('rememberedDay', -999) if day is None else day; rows.append((day, m['kind'] != 'story', m.get('turn') or 999, m['id']))
    for n, q in enumerate(sorted(rows)): order[q[3]] = n
    return order


def main():
    if '--write' in sys.argv: write(World(True)); return 0
    if '--cameras' in sys.argv: cameras(World(False)); return 0
    only = next((a[5:] for a in sys.argv if a.startswith('--id=')), None); W = World('--quick' in sys.argv); rows = []
    def say(id, where, what, notes, s):
        if only and id != only: return
        for level, n, text in notes: rows.append((level != 'FAULT', -n, id, where, what, text, round(s.y / 100, 1) if s else 0, round(-s.x / 100, 1) if s else 0))
    n = missions(W, say) + others(W, say); rows = sorted(set(rows)); bad = [r for r in rows if not r[0]]
    if '--early' in sys.argv: o = early(); rows.sort(key=lambda q: (o.get(q[2], 999), q[1]))
    if '--json' in sys.argv: print(json.dumps(rows)); return len(bad)
    for r in rows:
        if r[0] and '--all' not in sys.argv and not only: continue
        print(f"{'CHECK' if r[0] else 'FAULT'} {-r[1]:3.0f}  {r[2]}  [{r[3]}] {r[4]}: {r[5]}  (x {r[6]}, z {r[7]})")
    print(f'{n} places, {len(bad)} faults, {len(rows) - len(bad)} to look at' + ('' if '--all' in sys.argv or only else ' (--all shows them)')); return len(bad)


if __name__ == '__main__': sys.exit(1 if main() else 0)
