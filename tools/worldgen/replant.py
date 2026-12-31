"""Plants the open country anew with the trees that are there: clumps instead of single dots, broken rows along the fences, crowded banks. Not one plant more than before.
    python tools/worldgen/replant.py [--any]        (numpy, scipy; a minute; then brands.py, tools/mission-places.py)
Changes Content/Data/World/trees.bin only: what stands alone moves to its neighbours, and trees from the inside of thick woods, where nobody misses them, go to fences and creeks. Everything else keeps its place.
It starts from the file that gen.py wrote (BASE) and leaves any other alone, so that nothing is planted twice; --any after a new gen.py. The plan is by the maker of the trees (assets-src/nature/trees2.py).
West: mesquite. East: oak, cedar, pecan. Never on a road, a lot, a field that is ploughed, in water, in a town, near a place of a mission or in front of a board."""
import collections, hashlib, importlib.util, json, math, os, struct, sys
import numpy as np
from scipy.spatial import cKDTree
HERE = os.path.dirname(os.path.abspath(__file__)); BASE = 'b4bb352810fe2717207555617b09e9c29c8db5be'; sys.dont_write_bytecode = True; sys.path[:0] = [HERE, os.path.join(HERE, '..')]
spec = importlib.util.spec_from_file_location('mission_places', os.path.join(HERE, '..', 'mission-places.py')); mp = importlib.util.module_from_spec(spec); spec.loader.exec_module(mp)
from cover import CV, SP; from scatter import PLANTS
import brands_kit
FILE = os.path.join(mp.DATA, 'World', 'trees.bin'); REC = [('x', '<f4'), ('y', '<f4'), ('z', '<u2'), ('sp', 'u1'), ('var', 'u1'), ('yaw', 'u1'), ('scale', 'u1'), ('tilt', 'u1'), ('seed', 'u1')]
CROP = [CV[k] for k in ('cotton', 'corn', 'wheat', 'hay', 'ploughed', 'blown_field', 'orchard', 'water', 'road', 'town', 'bare', 'swamp', 'bed_shallow')]
R = np.random.default_rng(1935); FENCE, CREEK = 2200, 1100


def main():
    raw = open(FILE, 'rb').read()
    if hashlib.sha1(raw).hexdigest() != BASE and '--any' not in sys.argv: sys.exit('trees.bin is not the one that gen.py wrote: planted already? (--any: plant all the same)')
    n, tile, nt = struct.unpack('<3i', raw[4:16]); T = np.frombuffer(raw[16 + 4 * (nt * nt + 1):], REC).copy(); X = np.stack([T['x'], T['y']], 1) / 100.; W = brands_kit.World(); cover = mp.readz('cover') & 63
    M = mp.World(True); net = mp.load('World/network'); boards = [(r['x'] / 100, r['y'] / 100, math.radians(r['yaw'])) for r in mp.load('brand_placements')['places'] + mp.load('brand_placements')['changing'] if r['l'] in ('street', 'far') and r['t'] == 'country']
    lots = [(l['pos'][0] / 100, l['pos'][1] / 100, math.hypot(l['w'], l['d']) / 200) for l in mp.load('World/lots')['lots']]; lot_tree = cKDTree([l[:2] for l in lots]); places = cKDTree([(l['ux'] / 100, l['uy'] / 100) for l in mp.load('locations') if l['type'] != 'town'])
    board_tree = cKDTree([b[:2] for b in boards]); streets = cKDTree([(p[0] / 100, p[1] / 100) for e in net['edges'] if e.get('town') for p in e['pts']]); near = collections.defaultdict(list)
    for x, y in X: near[int(x // 4), int(y // 4)].append((x, y))

    def before_board(x, y):
        for i in board_tree.query_ball_point((x, y), 95):
            bx, by, a = boards[i]; f = (x - bx) * math.cos(a) + (y - by) * math.sin(a); s = abs(-(x - bx) * math.sin(a) + (y - by) * math.cos(a))
            if f > -2 and s < 4 + .12 * max(f, 0): return True
        return False

    def free(x, y, gap, road):
        if max(abs(x), abs(y)) > 2150 or cover[int(round(y + 2520)), int(round(x + 2520))] in CROP or streets.query((x, y))[0] < 45 or places.query((x, y))[0] < 28: return False
        if any(math.hypot(lots[i][0] - x, lots[i][1] - y) < lots[i][2] + 3 for i in lot_tree.query_ball_point((x, y), 40)): return False
        r = W.road_gap(x, y)
        if r < road or not W.open_ground(x, y, 1.2, False): return False
        if before_board(x, y): return False
        if M.water(x * 100, y * 100)[0] > 0 or M.slope(x * 100, y * 100) > 24: return False
        k = int(gap // 4) + 1; i, j = int(x // 4), int(y // 4)
        return all((a - x) ** 2 + (b - y) ** 2 > gap * gap for p in range(-k, k + 1) for q in range(-k, k + 1) for a, b in near.get((i + p, j + q), ()))

    def put(i, x, y, kind, var=None, lo=.7, hi=1.25):
        old = X[i]; c = near[int(old[0] // 4), int(old[1] // 4)]; c[:] = [q for q in c if q[0] != old[0] or q[1] != old[1]]
        X[i] = x, y; near[int(x // 4), int(y // 4)].append((x, y)); T[i]['x'], T[i]['y'] = x * 100, y * 100; T[i]['z'] = round(M.at(x * 100, y * 100) * 2.56); T[i]['sp'] = SP[kind]; T[i]['scale'] = round(100 * (lo + (hi - lo) * R.beta(2, 2)))
        # Leaning trees lean by 3 to 9 degrees. Cedars take one of the two cedars, not the bush that stands in for them.
        T[i]['tilt'] = R.integers(85, 256) if kind in ('mesquite', 'post_oak') else R.integers(0, 256); T[i]['var'] = var if var is not None else R.integers(0, 120) // 3 * 3 + R.integers(0, 2) if kind == 'cedar' else R.integers(0, 240)

    def kind(y, west, east):
        """From one row of shares to the other, from west to east."""
        t = min(1, max(0, (y + 1500) / 3000)); names = list(west); p = np.array([west[k] * (1 - t) + east[k] * t for k in names]); return names[R.choice(len(names), p=p / p.sum())]
    trees = [SP[k] for k in ('live_oak', 'post_oak', 'cottonwood', 'pecan', 'loblolly', 'cypress', 'mesquite', 'orchard', 'dead', 'sapling', 'cedar')]; big = np.where(np.isin(T['sp'], trees))[0]; K = cKDTree(X[big]); d2 = K.query(X[big], k=2)[0][:, 1]
    crowd = np.array([len(q) for q in K.query_ball_point(X[big], 11)]); count = collections.Counter()

    # 1. What stands alone in the open: two to five of one kind, 6 to 15 m apart; one group in three is a single wide oak.
    alone = [i for i in big[(d2 > 14)] if T['sp'][i] in [SP[k] for k in ('live_oak', 'post_oak', 'mesquite', 'cottonwood', 'cedar', 'pecan')] and streets.query(X[i])[0] > 45]; R.shuffle(alone); left = set(alone); A = cKDTree(X[alone]); where = {i: X[i].copy() for i in alone}
    for i in alone:
        if i not in left: continue
        left.discard(i); x, y = where[i]; road = W.road_gap(x, y); what = kind(y, dict(mesquite=.62, post_oak=.2, live_oak=.08, cedar=.05, dead=.05), dict(mesquite=.06, post_oak=.6, live_oak=.12, cedar=.17, dead=.05))
        if what == 'cedar' and road < 8: what = 'post_oak'
        if road < 3: continue
        if R.random() < 1 / 3:
            put(i, x, y, 'post_oak' if y > -900 or R.random() < .4 else 'live_oak', 1 + 5 * R.integers(0, 40), 1., 1.25); count['single oaks'] += 1; continue
        put(i, x, y, what); more = int(R.integers(1, 5)); got = 0
        for j in sorted((q for q in (alone[k] for k in A.query_ball_point((x, y), 130)) if q in left), key=lambda q: math.dist(where[q], (x, y))):
            if got == more: break
            for _ in range(8):
                a, r = R.uniform(0, 2 * math.pi), R.uniform(6, 15); px, py = x + r * math.cos(a), y + r * math.sin(a)
                if free(px, py, 4.5, 8 if what == 'cedar' else 4): left.discard(j); put(j, px, py, what); got += 1; count['moved into clumps'] += 1; break
        count['clumps'] += got > 0

    # From here the trees come out of the thick of the woods: eight or more within 11 m, not seen from a road or a house.
    pool = [i for i, c in zip(big, crowd) if c >= 8 and T['sp'][i] in (SP['post_oak'], SP['loblolly'], SP['sapling'], SP['pecan']) and W.road_gap(*X[i]) > 30]; R.shuffle(pool); gone = collections.Counter()
    def give():
        while pool:
            i = pool.pop(); c = (int(X[i][0] // 12), int(X[i][1] // 12))
            if gone[c] < 1: gone[c] += 1; return i

    # 2. Fences: rows of three to nine with gaps of 10 to 60 m, a step off the wire.
    rows = [f for f in net['fences'] if f['kind'] != 'half_buried' and len(f['pts']) > 8]; R.shuffle(rows)
    for turn in range(2):
        for f in rows:
            p = np.array([q[:2] for q in f['pts']]) / 100; s = R.uniform(4, 40); long = 3.6 * (len(p) - 1); side = R.choice((-1, 1))
            while s < long - 4 and count['along fences'] < FENCE:
                run = int(R.integers(3, 10)); y0 = p[min(len(p) - 1, int(s / 3.6))][1]
                for _ in range(run):
                    q = int(s / 3.6)
                    if q >= len(p) - 1: break
                    a, b = p[q], p[q + 1]; t = s / 3.6 - q; dx, dy = (b - a) / max(.1, math.dist(a, b)); off = side * R.uniform(1.3, 2.6); x, y = a[0] + (b[0] - a[0]) * t - dy * off, a[1] + (b[1] - a[1]) * t + dx * off
                    what = kind(y0, dict(mesquite=.55, cedar=.1, hardwood_bush=.35), dict(mesquite=.08, cedar=.52, hardwood_bush=.4)); s += R.uniform(2.6, 5) if what == 'hardwood_bush' else R.uniform(4, 8)
                    if what == 'cedar' and W.road_gap(x, y) < 8: what = 'hardwood_bush'
                    if free(x, y, 2.4 if what == 'hardwood_bush' else 3.5, 3.5):
                        i = give()
                        if i is None: break
                        put(i, x, y, what); count['along fences'] += 1
                s += R.uniform(10, 60)

    # 3. Creeks: pecan and cottonwood, close together, from the water's edge to 14 m.
    banks = [(q[0] / 100, q[1] / 100, h / 100, r['pts'][k + 1]) for r in net['rivers'] if not r.get('dry') for k, (q, h) in enumerate(zip(r['pts'][:-1], r['half']))]; R.shuffle(banks)
    for x0, y0, h, to in banks:
        if count['on banks'] >= CREEK: break
        a = math.atan2(to[1] / 100 - y0, to[0] / 100 - x0); side = R.choice((-1, 1)); what = 'pecan' if R.random() < .5 else 'cottonwood'
        for _ in range(int(R.integers(3, 8))):
            u, v = R.normal(0, 7), h + R.uniform(3.2, 14); x, y = x0 + u * math.cos(a) - side * v * math.sin(a), y0 + u * math.sin(a) + side * v * math.cos(a)
            if free(x, y, 3.2, 4):
                i = give()
                if i is None: break
                put(i, x, y, what if R.random() < .85 else 'sapling', None, .75, 1.3); count['on banks'] += 1

    # 4. Where a kind stands everywhere, the same rules of size and lean.
    q = np.isin(T['sp'], [SP['mesquite'], SP['post_oak']]); T['tilt'][q] = np.maximum(T['tilt'][q], 85); c = T['sp'] == SP['cedar']; T['var'][c] = T['var'][c] % 80 * 3 + (T['seed'][c] & 1)
    # Near by, the twigs of the cedars look like broad leaves, and for years a bush stood there: it stays beside roads and before boards. The thicket is 10 m wide: not where it would hang into a road or a house.
    for i in np.where(c)[0]:
        if W.road_gap(*X[i]) < 8 or before_board(*X[i]): T['var'][i] = T['var'][i] // 3 * 3 + 2
    for i in np.where(T['sp'] == SP['mesquite'])[0]:
        if T['var'][i] % 4 == 0 and (W.road_gap(*X[i]) < 6.5 or not W.open_ground(*X[i], 5.5, False)): T['var'][i] += 1 + T['seed'][i] % 3
    ti = np.clip((T['x'] + 252000) // tile, 0, nt - 1).astype(int) + nt * np.clip((T['y'] + 252000) // tile, 0, nt - 1).astype(int); o = np.lexsort((T['x'], T['sp'], ti)); T = T[o]; assert len(T) == n
    open(FILE, 'wb').write(raw[:16] + np.searchsorted(ti[o], np.arange(nt * nt + 1)).astype('<i4').tobytes() + T.tobytes()); name = {v: k for k, v in SP.items()}
    print(n, 'plants as before;', dict(count), '\n', {name[k]: v for k, v in collections.Counter(T['sp'].tolist()).most_common()}, '\n', hashlib.sha1(open(FILE, 'rb').read()).hexdigest())


if __name__ == '__main__': main()
