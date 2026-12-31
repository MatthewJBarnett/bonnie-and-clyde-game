"""What tools/worldgen/brands.py works with: the pictures, the finished buildings, free wall, lines of sight. Metres, Unreal axes (x north, y east, z up)."""
import collections
import json
import math
import os
import random
import struct
import sys
import zlib

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
GAME = os.path.join(ROOT, 'unreal', 'BonnieClyde')
DATA = os.path.join(GAME, 'Content', 'Data')
ART = os.path.join(os.environ.get('BC_SOURCEART') or os.path.join(GAME, 'SourceArt'), 'brands')
# Last, because bc has a brands.py of its own.
sys.path.append(os.path.join(GAME, 'Content', 'Python', 'bc'))
import world_buildings_compile as compile_  # noqa: E402
import world_buildings_lots as lots_  # noqa: E402
import world_buildings_pieces as pieces_  # noqa: E402
import world_buildings_town as town_  # noqa: E402

rot, inside, quad = compile_.rot, compile_.inside, compile_.quad
REGION = dict(dallas='texas', west_dallas='texas', grapevine='texas', kilgore='texas', joplin='missouri', gibsland='louisiana', boise_city='oklahoma', stringtown='oklahoma')
SIDE_YAW = pieces_.SIDE_YAW


def read(*path):
    with open(os.path.join(*path), encoding='utf-8') as f:
        return json.load(f)


def seeded(*parts):
    return random.Random(zlib.crc32('/'.join(str(p) for p in parts).encode()))


class Art:
    """Every picture under one name: '<family>:<item>' for signs, the id of the bible for the rest. rect = u0 v0 u1 v1 on its page."""

    def __init__(self):
        self.all, self.pages = {}, {}
        signs = read(ART, 'signs', 'signs.json')
        self.sets = signs['sets']
        if os.path.exists(os.path.join(ART, 'signs', 'signs_2.json')):      # drawn later (assets-src/brands/signs.py --more)
            for fam, s in read(ART, 'signs', 'signs_2.json')['sets'].items():
                self.sets[fam]['items'] = {**s['items'], **self.sets[fam]['items']}
        for fam, s in self.sets.items():
            for name, it in s['items'].items():
                page = '%s_%d' % (fam, it['page'])
                self.page(page, 'signs/' + s['texture'].replace('<page>', str(it['page'])), fam not in ('boards', 'gate'))
                u, v, w, h = it['uv']
                self.all['%s:%s' % (fam, name)] = dict(page=page, rect=(u, v, u + w, v + h), m=tuple(s['metres']), brand=it.get('brand'), tubes=it.get('tubes'), reads=it.get('reads_when_failing'))
        for name, it in read(ART, 'logos', 'logos.json')['logos'].items():
            u, v, w, h = it['uv']
            page = 'logos_enamel_%d' % it['page']
            self.page(page, 'logos/T_%s_BC.png' % page, True)
            self.all['logo:' + name] = dict(page=page, rect=(u, v, u + w, v + h), m=(0.6, 0.6), brand=name)
        for file in ('billboards/billboards.json', 'posters/posters.json', 'print/print.json', 'extras/extras.json'):
            for name, it in read(ART, *file.split('/')).items():
                page = os.path.splitext(os.path.basename(it['sheet']))[0]
                page = {'billboards': 'bb_', 'extras': 'extra_'}.get(file.split('/')[0], '') + page
                self.page(page, it['sheet'], it['sheet'].endswith('.png'))
                self.all[name] = dict({k: v for k, v in it.items() if k not in ('sheet', 'rect', 'px')}, page=page, rect=tuple(it['rect']), m=tuple(it['m']))
        for name in [n for n in self.all if n.startswith('matchbook:')]:
            a = self.all[name]
            u0, v0, u1, v1 = a['rect']
            f = a['front']
            a.update(rect=(u0 + (u1 - u0) * f[0], v0 + (v1 - v0) * f[1], u0 + (u1 - u0) * f[2], v0 + (v1 - v0) * f[3]), m=(a['m'][0] * (f[2] - f[0]), a['m'][1]))

    def page(self, name, file, painted):
        self.pages.setdefault(name, dict(file=file, painted=painted))

    def names(self, start):
        return sorted(n for n in self.all if n.startswith(start))

    def __getitem__(self, name):
        return self.all[name]


class Wall:
    """One outside face of a building: what already hangs there and how low a neighbour hides it. u runs along the wall as in the plan, z up from the ground floor."""

    def __init__(self, b, side):
        self.b, self.side = b, side
        half = (b.plan.w if side in 'fb' else b.plan.d) / 2
        self.lo, self.hi, self.top = -half + 0.12, half - 0.12, b.plan.top - 0.12
        self.taken, self.skin = [], 0.0

    def block(self, u0, u1, z0, z1, pad=0.0):
        self.taken.append((u0 - pad, u1 + pad, z0 - pad, z1 + pad))

    def free(self, u, z, w, h):
        u0, u1, z0, z1 = u - w / 2, u + w / 2, z - h / 2, z + h / 2
        return u0 >= self.lo and u1 <= self.hi and z1 <= self.top and not any(u0 < b and u1 > a and z0 < d and z1 > c for a, b, c, d in self.taken)

    def fit(self, w, h, lo, hi, rnd, near=None, step=0.25):
        """Middle (u, z) of a free piece of wall w x h with its lower edge between lo and hi; near = wished u. None when there is none."""
        us = []
        u = self.lo + w / 2
        while u <= self.hi - w / 2 + 1e-6:
            us.append(u)
            u += step
        zs = [lo + h / 2]
        while zs[-1] + step <= hi + h / 2:
            zs.append(zs[-1] + step)
        if near is None:
            rnd.shuffle(us)
        else:
            us.sort(key=lambda q: abs(q - near))
        for z in zs:
            for u in us:
                if self.free(u, z, w, h):
                    return u, z
        return None

    def at(self, u, z, out=0.0):
        """World place and yaw of a point on the wall."""
        x, y = pieces_.along(self.b.plan, self.side, u, 0.0)
        a = math.radians(SIDE_YAW[self.side])
        o = self.skin + out
        wx, wy = self.b.world(x + math.cos(a) * o, y + math.sin(a) * o)
        return wx, wy, self.b.z + self.b.plinth + z, (self.b.yaw + SIDE_YAW[self.side]) % 360


def bounds(row, cat):
    """The box of a piece in building space: x0, x1, y0, y1, z0, z1."""
    sx, sy, sz = row['s']
    if row['m'] == 'box':
        lo, hi = (-sx / 2, -sy / 2, -sz / 2), (sx / 2, sy / 2, sz / 2)
    else:
        c = cat.rows.get(row['m'].partition(':')[2]) or {}
        if c.get('bounds'):
            (a0, b0, c0), (a1, b1, c1) = c['bounds']
        else:
            w, d, h = c.get('size') or (0.5, 0.5, 0.5)
            a0, a1, b0, b1, c0, c1 = -w / 2, w / 2, -d / 2, d / 2, 0, h
        lo, hi = (-b1 * sx, -a1 * sy, c0 * sz), (-b0 * sx, -a0 * sy, c1 * sz)
    tilt = math.radians(max(abs(row.get('pitch', 0)), abs(row.get('roll', 0))))
    if tilt > 0.02:
        r = math.sqrt(sum(max(abs(a), abs(b)) ** 2 for a, b in zip(lo, hi)))
        lo, hi = (-r,) * 3, (r,) * 3
    pts = [rot(x, y, row.get('yaw', 0)) for x in (lo[0], hi[0]) for y in (lo[1], hi[1])]
    return row['x'] + min(p[0] for p in pts), row['x'] + max(p[0] for p in pts), row['y'] + min(p[1] for p in pts), row['y'] + max(p[1] for p in pts), row['z'] + lo[2], row['z'] + hi[2]


class World:
    def __init__(self):
        self.data = compile_.world()
        self.street, self.wires = town_.dress(self.data)
        self.cat = pieces_.Catalog()
        # The pictures are planned for the bare walls, not for those that an older plan has emptied.
        self.cat.replaced = {}
        self.buildings = {b.id: b for b in self.data['buildings']}
        self.lots = {l['id']: l for l in self.data['lots']}
        self.net = read(DATA, 'World', 'network.json')
        self.struct = read(DATA, 'World', 'structures.json')
        self.ground = compile_.Ground()
        self.places = {l['id']: l for l in read(DATA, 'locations.json')}
        self.cells = collections.defaultdict(list)
        for b in self.data['buildings']:
            b.q = b.quad(porch=False)
            b.roof = b.z + b.plinth + b.plan.top
            self.cells[int(b.x // 40), int(b.y // 40)].append(b)
        self.props = [dict(p, town=self.lots[p['lot']]['town'], w=compile_.YARD[p['n']][0], d=compile_.YARD[p['n']][1], h=compile_.YARD[p['n']][2]) for p in self.data['props']]
        for p in self.street:
            s = town_.SIZES.get(p['n']) or town_.SMALL.get(p['n']) or (0.4, 0.4, 0.4)
            self.props.append(dict(p, lot=None, w=s[0], d=s[1], h=s[2]))
        self.pcells = collections.defaultdict(list)
        for p in self.props:
            self.pcells[int(p['x'] // 20), int(p['y'] // 20)].append(p)
        self.edges = [dict(id=e['id'], name=e['name'], kind=e['kind'], a=e['a'], b=e['b'], town=e.get('town'), half=e['half'] / 100, walk=(e.get('walk') or 0) / 100, pts=[(p[0] / 100, p[1] / 100, p[2] / 100) for p in e['pts']]) for e in self.net['edges']]
        self.seg = collections.defaultdict(list)
        for e in self.edges:
            for a, b in zip(e['pts'], e['pts'][1:]):
                self.seg[int(a[0] // 40), int(a[1] // 40)].append((a, b, e['half'] + (e['walk'] if e['town'] else 0), e))
        self.rails = collections.defaultdict(list)
        for r in self.net['rail']:
            for p in r['pts']:
                self.rails[int(p[0] // 4000), int(p[1] // 4000)].append((p[0] / 100, p[1] / 100))
        self.wet = [(p[0] / 100, p[1] / 100, h / 100) for r in self.net['rivers'] for p, h in zip(r['pts'], r['half'])]
        self.wetcells = collections.defaultdict(list)
        for x, y, h in self.wet:
            self.wetcells[int(x // 40), int(y // 40)].append((x, y, h))
        self.trees = self._trees()
        self._walls, self._rows = {}, {}

    def _trees(self):
        path = os.path.join(DATA, 'World', 'trees.bin')
        out = collections.defaultdict(list)
        self.species = [p.get('id') or p.get('name') for p in read(DATA, 'World', 'scatter.json')['plants']]
        with open(path, 'rb') as f:
            d = f.read()
        n, _, side = struct.unpack('<3i', d[4:16])
        at = 16 + 4 * (side * side + 1)
        for x, y, _, sp, _, _, scale, _, _ in struct.iter_unpack('<ffHBBBBBB', d[at:at + 16 * n]):
            out[int(x // 1000), int(y // 1000)].append((x / 100, y / 100, sp, scale / 100))
        return out

    def trees_near(self, x, y, r):
        n = int(r // 10) + 1
        return [t for i in range(-n, n + 1) for j in range(-n, n + 1) for t in self.trees.get((int(x // 10) + i, int(y // 10) + j), ()) if math.hypot(t[0] - x, t[1] - y) < r]

    def near(self, x, y, reach=1):
        i, j = int(x // 40), int(y // 40)
        return [b for a in range(-reach, reach + 1) for c in range(-reach, reach + 1) for b in self.cells.get((i + a, j + c), ())]

    def props_near(self, x, y):
        i, j = int(x // 20), int(y // 20)
        return [p for a in (-1, 0, 1) for c in (-1, 0, 1) for p in self.pcells.get((i + a, j + c), ())]

    def height(self, x, y):
        return self.ground.at(x, y)

    def road_gap(self, x, y):
        """Metres from the nearest edge of a carriageway or pavement; negative on it."""
        best, i, j = 99.0, int(x // 40), int(y // 40)
        for a in (-1, 0, 1):
            for c in (-1, 0, 1):
                for p, q, half, _ in self.seg.get((i + a, j + c), ()):
                    dx, dy = q[0] - p[0], q[1] - p[1]
                    t = max(0.0, min(1.0, ((x - p[0]) * dx + (y - p[1]) * dy) / (dx * dx + dy * dy or 1)))
                    best = min(best, math.hypot(x - p[0] - dx * t, y - p[1] - dy * t) - half)
        return best

    def open_ground(self, x, y, r, trees=True):
        """Nothing solid within r metres: buildings, props, roads, rails, water, trees."""
        q = quad(x, y, 2 * r, 2 * r, 0)
        if any(lots_.overlap(q, b.quad(0.1)) for b in self.near(x, y)):
            return False
        if any(p['n'] not in compile_.FLAT and math.hypot(p['x'] - x, p['y'] - y) < r + max(p['w'], p['d']) / 2 for p in self.props_near(x, y)):
            return False
        if self.road_gap(x, y) < r * 0.6:
            return False
        i, j = int(x // 40), int(y // 40)
        cells = [(i + a, j + c) for a in (-1, 0, 1) for c in (-1, 0, 1)]
        if any(math.hypot(px - x, py - y) < 3.2 + r for c in cells for px, py in self.rails.get(c, ())):
            return False
        if any(math.hypot(px - x, py - y) < h + 2 + r for c in cells for px, py, h in self.wetcells.get(c, ())):
            return False
        return not trees or not self.trees_near(x, y, r + 0.8)

    def sees(self, x0, y0, z0, x1, y1, z1, skip=None):
        """No building between two points. The heights count: a sign above a low roof is seen."""
        n = math.hypot(x1 - x0, y1 - y0)
        done = set()
        for k in range(int(n // 25) + 2):
            t = min(1.0, k * 25 / max(n, 1e-6))
            for b in self.near(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t):
                if b.id in done or b is skip:
                    continue
                done.add(b.id)
                cut = clip(b.q, x0, y0, x1, y1)
                if cut and min(z0 + (z1 - z0) * cut[0], z0 + (z1 - z0) * cut[1]) < b.roof + 0.4:
                    return False
        return True

    def rows(self, b):
        if b.id not in self._rows:
            self._rows[b.id] = pieces_.assemble(b, self.cat)[0]
        return self._rows[b.id]

    def walls(self, b):
        """{side: Wall} with everything entered that the building already has on its faces."""
        if b.id in self._walls:
            return self._walls[b.id]
        out = {s: Wall(b, s) for s in 'fblr'}
        hd, hw = b.plan.d / 2, b.plan.w / 2
        for r in self.rows(b):
            if r['layer'] != 'shell' or (r.get('g') or '').startswith(('boards', 'lit')):
                continue
            x0, x1, y0, y1, z0, z1 = bounds(r, self.cat)
            for side, o0, o1, u0, u1 in (('f', x0 - hd, x1 - hd, y0, y1), ('b', -x1 - hd, -x0 - hd, y0, y1), ('l', -y1 - hw, -y0 - hw, x0, x1), ('r', y0 - hw, y1 - hw, x0, x1)):
                if o0 > 1.4 or o1 < 0.004:
                    continue
                if o1 > 0.09:
                    out[side].block(u0, u1, z0, z1, 0.03)
                elif z1 - z0 > 1.5 and u1 - u0 > 1.0:
                    out[side].skin = max(out[side].skin, o1)
                elif o1 > out[side].skin + 0.01 and min(u1 - u0, z1 - z0) > 0.05 and not (z1 - z0 > 2 and u1 - u0 < 0.5):
                    out[side].block(u0, u1, z0, z1, 0.02)
        for q in b.plan.windows:
            u = q['y'] if q['side'] in 'fb' else q['x']
            out[q['side']].block(u - q['w'] / 2, u + q['w'] / 2, q['z'], q['z'] + q['h'], 0.2)
        for q in b.plan.doors:
            if 'out' in (q['a'], q['b']):
                u = q['y'] if q['side'] in 'fb' else q['x']
                out[q['side']].block(u - q['w'] / 2, u + q['w'] / 2, q['z'] - 1, q['z'] + q['h'], 0.18)
        for side, wall in out.items():
            wall.block(-99, 99, -9, 0.35 - min(0.0, b.plinth))
            u = wall.lo
            while u <= wall.hi:
                for far in (0.3, 1.1, 2.2):
                    px, py, _, _ = wall.at(u, 0, far)
                    for o in self.near(px, py):
                        if o is not b and inside(o.q, px, py):
                            wall.block(u - 0.3, u + 0.3, -9, o.roof + 1.5 - b.z - b.plinth)
                u += 0.5
        self._walls[b.id] = out
        return out


def clip(poly, x0, y0, x1, y1):
    """The part of a line inside a four-sided shape, as (from, to) 0..1; None when it misses."""
    t0, t1 = 0.0, 1.0
    cx, cy = sum(p[0] for p in poly) / 4, sum(p[1] for p in poly) / 4
    for i in range(4):
        ax, ay = poly[i]
        bx, by = poly[(i + 1) % 4]
        nx, ny = by - ay, ax - bx
        if nx * (cx - ax) + ny * (cy - ay) > 0:
            nx, ny = -nx, -ny
        d0 = nx * (x0 - ax) + ny * (y0 - ay)
        d1 = nx * (x1 - ax) + ny * (y1 - ay)
        if d0 > 0 and d1 > 0:
            return None
        if d0 * d1 < 0:
            t = d0 / (d0 - d1)
            if d0 > 0:
                t0 = max(t0, t)
            else:
                t1 = min(t1, t)
    return (t0, t1) if t1 - t0 > 1e-4 else None
