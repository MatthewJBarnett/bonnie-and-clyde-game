"""Do the terrain and the buildings agree? Reads the written files as the game does: Content/Data/World and buildings.json.
    python tools/worldgen/agree.py          (needs numpy; run it after gen.py and world_buildings_check.py --write)
Looks at every lot and building: ground under the walls and before the doors, water, rails, roads, openings for cellars, and at every place that
missions, shops, residents, encounters and collectibles name."""
import json, math, os, sys
import numpy as np
import geo, export
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'BonnieClyde', 'Content', 'Python', 'bc'))
import world_buildings_lots as added      # places without ground of their own: SITES

DATA = geo.DATA
STAND_IN_WATER = {'docks', 'lake', 'camp', 'cave', 'bridge', 'mill'}      # kinds of places that may reach over the shore
load = lambda n: json.load(open(os.path.join(geo.OUT, n[6:]) if n.startswith('World/') else os.path.join(DATA, n), encoding='utf-8'))


def turn(x, y, yaw): a = math.radians(yaw); return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)
def quad(x, y, w, d, yaw, grow=0.): return [(x + p, y + q) for p, q in (turn(a * (d / 2 + grow), b * (w / 2 + grow), yaw) for a, b in ((1, -1), (1, 1), (-1, 1), (-1, -1)))]
def inside_quad(X, Y, x, y, w, d, yaw):
    a = math.radians(yaw); u = (X - x) * math.cos(a) + (Y - y) * math.sin(a); v = -(X - x) * math.sin(a) + (Y - y) * math.cos(a); return (np.abs(u) <= d / 2) & (np.abs(v) <= w / 2)


class Lines:
    """Polylines filed by 64 m squares: the distance from a point to the nearest one."""
    def __init__(s, rows): s.c = {}; [s.add(k, p, h) for k, p, h in rows]
    def add(s, key, pts, half):
        half = half if isinstance(half, list) else [half] * len(pts)
        for i in range(len(pts) - 1):
            a, b = pts[i], pts[i + 1]; r = max(half[i], half[i + 1]) + 1500
            for cx in range(int((min(a[0], b[0]) - r) // 6400), int((max(a[0], b[0]) + r) // 6400) + 1):
                for cy in range(int((min(a[1], b[1]) - r) // 6400), int((max(a[1], b[1]) + r) // 6400) + 1): s.c.setdefault((cx, cy), []).append((key, a, b, half[i], half[i + 1]))
    def near(s, x, y):
        """(distance beyond the half width, key, z of the line there)"""
        best = (1e9, None, 0.)
        for key, a, b, h0, h1 in s.c.get((int(x // 6400), int(y // 6400)), ()):
            dx, dy = b[0] - a[0], b[1] - a[1]; t = min(1, max(0, ((x - a[0]) * dx + (y - a[1]) * dy) / max(1, dx * dx + dy * dy))); d = math.hypot(x - a[0] - dx * t, y - a[1] - dy * t) - h0 - (h1 - h0) * t
            if d < best[0]: best = (d, key, a[2] + (b[2] - a[2]) * t)
        return best


def run():
    bad, soft = [], []
    N, S, L = load('World/network.json'), load('World/structures.json'), load('World/lots.json')['lots']; B = load('buildings.json'); places = {l['id']: l for l in load('locations.json')}
    H = export.readz('height').astype(np.float32) * (100 / 256); hole = export.readz('hole') > 127; lots = {l['id']: l for l in L}
    def at(x, y): u, v = min(max(x / 100 + 2520, 0), 5038.9), min(max(y / 100 + 2520, 0), 5038.9); i, j = int(u), int(v); a, b = u - i, v - j; return (H[j, i] * (1 - a) + H[j, i + 1] * a) * (1 - b) + (H[j + 1, i] * (1 - a) + H[j + 1, i + 1] * a) * b
    roads = Lines((e['id'], e['pts'], e['half']) for e in N['edges']); walks = Lines((e['id'], e['pts'], e['half'] + e['walk']) for e in N['edges'] if e['walk']); rails = Lines((r['id'], r['pts'], 0) for r in N['rail']); rivers = Lines((r['id'], r['pts'], r['half']) for r in N['rivers'] if not r['dry'])
    cut = {}
    for b in B:
        c = b.get('cut', []); [cut.setdefault((c[i], c[i + 1]), b['id']) for i in range(0, len(c), 2)]
    def water(x, y):
        g = at(x, y); d, k, z = rivers.near(x, y)
        if d < 0 and z > g + 5: return k
        for l in S['lakes']:
            if l['level'] > g + 5 and pip(l['pts'], x, y): return l['id']
    def pip(P, x, y):
        s = False; q = P[-1]
        for p in P:
            if (p[1] > y) != (q[1] > y) and x < (q[0] - p[0]) * (y - p[1]) / (q[1] - p[1]) + p[0]: s = not s
            q = p
        return s
    known = {b['lot'] for b in B}; steps = []; poke = []; stairs = []
    for b in B:
        lot = lots.get(b['lot'])
        if lot is None and b['lot'] in added.SITES: lot = dict(id=b['lot'], pos=[b['x'], b['y'], b['z']], drop=0)
        if lot is None: bad.append('%s stands on lot %s, which is gone: run world_buildings_check.py --write' % (b['id'], b['lot'])); continue
        if abs(b['z'] - lot['pos'][2]) > 180: bad.append('%s: floor %d cm from its lot' % (b['id'], b['z'] - lot['pos'][2]))
        kind = (places.get(lot.get('location')) or {}).get('type'); ring = [(p, q) for u in np.linspace(-1, 1, 7) for v in np.linspace(-1, 1, 7) if max(abs(u), abs(v)) == 1 for p, q in [turn(u * b['d'] / 2, v * b['w'] / 2, b['yaw'])]]; edge = [(b['x'] + p, b['y'] + q) for p, q in ring]
        wet = {water(*p) for p in edge + [(b['x'], b['y'])]} - {None}
        if wet: (soft if kind in STAND_IN_WATER or b['use'] == 'camp' else bad).append('%s stands in %s' % (b['id'], ', '.join(wet)))
        d = min((rails.near(*p) for p in edge + [(b['x'], b['y'])]), key=lambda q: q[0])
        if d[0] < 185: bad.append('%s stands %.1f m from the middle of the track %s' % (b['id'], d[0] / 100, d[1]))
        d = min((roads.near(*p) for p in edge + [(b['x'], b['y'])]), key=lambda q: q[0])
        if d[0] < -10: bad.append('%s reaches %.1f m into %s' % (b['id'], -d[0] / 100, d[1]))
        d = min((walks.near(*p) for p in edge), key=lambda q: q[0])
        if d[0] < -30: soft.append('%s reaches %.1f m over the pavement of %s' % (b['id'], -d[0] / 100, d[1]))
        gap = b['z'] - min(at(*p) for p in edge)
        if gap > 340 + max(0, lot['drop']): bad.append('%s: its foundation ends %d cm above the ground' % (b['id'], gap - 340))
        r = math.hypot(b['w'], b['d']) / 2; i0, i1, j0, j1 = [int(v / 100 + 2520) for v in (b['x'] - r, b['x'] + r + 100, b['y'] - r, b['y'] + r + 100)]; Y, X = np.mgrid[j0:j1, i0:i1]; m = inside_quad(X * 100. - 252000, Y * 100. - 252000, b['x'], b['y'], b['w'] - 40, b['d'] - 40, b['yaw'])
        if m.any():
            top = float(H[j0:j1, i0:i1][m].max()) - b['z']
            if top > -1: poke.append((top, b['id']))
        if b.get('enter') and any(r['l'] < 0 for r in b['rooms']) and not b.get('cut'): bad.append('%s has a cellar and the ground is not open over its stairs' % b['id'])
        for q in b['doors']:
            if 'out' not in (q['a'], q['b']) or q['l'] != 0: continue
            sx = (math.copysign(1, q['x']), 0) if q['ax'] == 'y' else (0, math.copysign(1, q['y'])); px, py = turn(q['x'] + sx[0] * 90, q['y'] + sx[1] * 90, b['yaw']); x, y = b['x'] + px, b['y'] + py; g = at(x, y); w = walks.near(x, y); own = roads.near(x, y)
            if w[0] < 0 and own[0] > 0: g = max(g, w[2] + 16)
            elif own[0] <= 0: g = max(g, own[2])
            s = b['z'] + q['z'] - g; steps.append(s)      # world_buildings_pieces.py builds steps down to the ground, at most 2.4 m
            if s > 240 or s < -18: stairs.append((s, '%s door %d (%s)' % (b['id'], q['i'], q['k'])))
    bad += ['%s: the ground comes %.0f cm through its floor' % (i, t) for t, i in sorted(poke, reverse=True)]
    bad += ['%s: step of %d cm' % (i, s) for s, i in sorted(stairs, key=lambda q: -abs(q[0]))]
    for l in L:
        k = l.get('location')
        if k and k not in places: bad.append('lot %s names an unknown place %s' % (l['id'], k))
        d = roads.near(*l['pos'][:2])
        if d[0] < 0: bad.append('the middle of lot %s lies in %s' % (l['id'], d[1]))
        front = roads.near(*l['front'][:2])
        if front[0] > 3500 and l['town'] != 'country': soft.append('lot %s lies %d m from its road' % (l['id'], front[0] / 100))
    # Openings must not undermine a road or a neighbour.
    for (ix, iy), i in cut.items():
        x, y = ix * 100 - 251950, iy * 100 - 251950
        if roads.near(x, y)[0] < -20: bad.append('the opening for the cellar of %s reaches under a road' % i)
    # What the content names.
    built = {b['loc'] for b in B if b.get('loc')}; ground = {l.get('location') for l in L}; used = {}
    def walk(o, f):
        if isinstance(o, dict): [walk(v, f) for v in o.values()]
        elif isinstance(o, list): [walk(v, f) for v in o]
        elif isinstance(o, str) and o in places: used.setdefault(o, set()).add(f)
    for f in ('missions', 'shops', 'residents', 'encounters', 'collectibles'): walk(load(f + '.json'), f)
    for k in sorted(places):
        if places[k]['type'] == 'town' or k in geo.NO_LOT: continue
        if k not in ground: bad.append('%s has no lot (used by %s)' % (k, ', '.join(sorted(used.get(k, ['nobody'])))))
        elif k not in built and k in used: soft.append('%s has ground but no building of its own (used by %s)' % (k, ', '.join(sorted(used[k]))))
        else:
            l = next(q for q in L if q.get('location') == k); far = roads.near(*l['front'][:2])
            if far[0] > 12000: soft.append('%s: %d m to the nearest road' % (k, far[0] / 100))
    print('%d lots, %d with a building, %d buildings, %d openings for cellars; doors: middle step %d cm, highest %d cm' % (len(L), len(known), len(B), len(cut), np.median(steps), max(steps)))
    for q in bad: print('FAIL  ' + q)
    if '--notes' in sys.argv: [print('note  ' + q) for q in soft]
    print('%d problems, %d notes' % (len(bad), len(soft))); return len(bad)


if __name__ == '__main__': sys.exit(1 if run() else 0)
