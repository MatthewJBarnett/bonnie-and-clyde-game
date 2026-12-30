"""Lots: what stands where. Every place in locations.json gets its ground first, then the streets and roadsides fill up."""
import numpy as np
from scipy.spatial import cKDTree
import geo, num, network
from num import ss

class Rects:
    def __init__(s): s.r = []
    def add(s, c, a, w, d): s.r.append((c[0], c[1], a, w / 2, d / 2))
    def hit(s, c, a, w, d, gap=0.):
        if not s.r: return False
        R = np.array(s.r); f = np.array([np.cos(a), np.sin(a)]); t = np.array([-f[1], f[0]]); D = R[:, :2] - c; near = np.hypot(D[:, 0], D[:, 1]) < np.hypot(w, d) / 2 + np.hypot(R[:, 3], R[:, 4]) + gap; R = R[near]; D = D[near]
        for (x, z), (_, _, b, hw, hd) in zip(D, R):
            g = np.array([np.cos(b), np.sin(b)]); q = np.array([-g[1], g[0]]); ok = False
            for ax, own, oth in ((f, d / 2, None), (t, w / 2, None), (g, None, hd), (q, None, hw)):
                p = abs(x * ax[0] + z * ax[1]); mine = d / 2 * abs(f @ ax) + w / 2 * abs(t @ ax); their = hd * abs(g @ ax) + hw * abs(q @ ax)
                if p >= mine + their + gap - .02: ok = True; break
            if not ok: return True
        return False

class Lots:
    def __init__(s, H, net, rail, rv, levees):
        s.H, s.net, s.rects, s.lots = H, net, Rects(), []; P = []; R = []
        for e in net.edges: P.append(e['pts'][:, :2]); R.append(np.full(len(e['pts']), e['half'] + e['walk']))
        for r in rail.values(): P.append(r['pts'][:, :2]); R.append(np.full(len(r['pts']), 6.))
        for v in levees: P.append(v['pts'][:, :2]); R.append(np.full(len(v['pts']), 11.))
        s.P = np.vstack(P); s.R = np.concatenate(R); s.W = np.vstack([r['line'][:, [0, 1, 3]] for r in rv]); s.tp = cKDTree(s.P); s.tw = cKDTree(s.W[:, :2])
    def blocked(s, c, a, w, d, gap=0.):
        f = np.array([np.cos(a), np.sin(a)])
        r0 = np.hypot(w, d) / 2 + gap
        for T, P, R, m in ((s.tp, s.P, s.R, 12), (s.tw, s.W[:, :2], s.W[:, 2] * 1.15 + 3, 55)):
            k = T.query_ball_point(c, r0 + m)
            if not k: continue
            D = P[k] - c; R = R[k]; u = np.maximum(np.abs(D @ f) - d / 2, 0); v = np.maximum(np.abs(D @ np.array([-f[1], f[0]])) - w / 2, 0)
            if (np.hypot(u, v) < R + gap - .25).any(): return True
        for l in geo.LAKES:
            if np.hypot(c[0] - l['x'], c[1] - l['z']) < max(l['rx'], l['rz']) * .95 + min(w, d) / 2 and not l.get('swamp'): return True
        return s.rects.hit(c, a, w, d, gap)
    def put(s, id, c, a, w, d, y, edge=None, **k):
        """a is the direction the front faces, atan2(dz, dx)."""
        f = np.array([np.cos(a), np.sin(a)]); s.rects.add(c, a, w, d); fr = c + f * d / 2; bk = c - f * d / 2; g = num.sample(s.H, [fr[0], bk[0]], [fr[1], bk[1]], geo.HALF); s.lots.append(dict(id=id, x=float(c[0]), z=float(c[1]), y=float(y), a=float(a), w=float(w), d=float(d), front=fr, edge=edge, drop=float(g[1] - g[0]), **k)); return s.lots[-1]

PLAN = dict(  # width range, depth range, gap between, storeys, (zone, kinds)
    downtown=((11, 24), (20, 34), 0, (3, 8), 'commercial', 'office shop office cafe tailor_shop drugstore bank_office hotel shop newsstand_hall shoe_shop department_store'), deep_ellum=((8, 14), (18, 28), 0, (1, 3), 'commercial', 'shop pawnshop barber cafe tenement shop pool_hall music_shop hotel laundry shoeshine flat'),
    railyards=((16, 30), (20, 34), 1.5, (1, 4), 'warehouse', 'warehouse workshop warehouse cold_store garage flophouse'), market=((16, 32), (20, 36), 1, (1, 4), 'warehouse', 'warehouse wholesaler warehouse feed_store produce_house garage cafe'),
    residential=((13, 17), (24, 32), 2.5, (1, 2), 'residential', 'house house house boarding_house house duplex'), swiss_avenue=((24, 34), (30, 44), 5, (2, 3), 'mansion', 'mansion mansion mansion large_house'), west_dallas=((9, 14), (16, 26), 3, (1, 1), 'shack', 'shack shack shack house shack shed_house'),
    joplin=((8, 15), (18, 28), 0, (1, 3), 'commercial', 'shop saloon shop miners_hall hotel cafe shop pool_hall drygoods hardware flat'), gibsland=((9, 15), (16, 24), 4, (1, 1), 'residential', 'house house shop house feed_store'), boise_city=((9, 16), (18, 26), 3, (1, 2), 'commercial', 'shop_closed shop house shop_closed house garage house_abandoned'),
    grapevine=((10, 15), (18, 26), 3, (1, 1), 'residential', 'house house house duplex'), kilgore=((8, 14), (16, 24), 1, (1, 2), 'commercial', 'shop saloon flophouse cafe supply_store tent_house shop'), stringtown=((10, 15), (16, 24), 5, (1, 1), 'residential', 'house shop house garage'), joplin_side=((11, 15), (20, 28), 2.5, (1, 2), 'residential', 'house miners_cottage house miners_cottage boarding_house'))
PARTY = {'downtown', 'deep_ellum', 'joplin'}
# The business block of a small town, as photographs of the time show it: narrow fronts wall to wall, right at the walk, an alley here and there; houses with
# gardens only further out. Metres from the crossing along Main Street; the trades are dealt like cards, so none comes twice before all have come once.
CORE = dict(
    grapevine=(66, 'drugstore cafe feed_store drygoods hardware barber office blacksmith garage laundry shop shop_closed'), gibsland=(48, 'shop feed_store barber drygoods drugstore office blacksmith shop_closed'),
    kilgore=(80, 'saloon cafe supply_store flophouse shop hardware pool_hall garage barber drugstore office laundry'), boise_city=(80, 'shop_closed hardware shop_closed feed_store cafe shop_closed drugstore garage shop_closed barber office shop_closed'), stringtown=(42, 'shop garage feed_store blacksmith'))
# Named places that are shops stand at the walk like the others.
AT_WALK = {'bank', 'store', 'cafe', 'jewelry', 'doctor', 'gunsmith', 'clothing', 'barber', 'speakeasy', 'fence', 'newspaper'}
RURAL = dict(texas='farmhouse barn windmill billboard cotton_shed picnic_ground sharecropper_cabin roadside_stand oil_derrick family_cemetery', oklahoma='farmhouse_abandoned windmill dugout billboard barn dead_orchard stranded_truck farmhouse sod_house relief_board', missouri='farmhouse cabin springhouse billboard lookout sawpit barn mine_shaft', arkansas='cabin farmhouse springhouse orchard_stand billboard barn trapper_hut lookout', louisiana='shotgun_house barn bait_shop billboard tobacco_shed farmhouse river_shack chapel cemetery')
RSIZE = dict(farmhouse=(34, 30, 1), farmhouse_abandoned=(32, 28, 1), barn=(26, 24, 1), windmill=(10, 10, 0), billboard=(9, 5, 0), oil_derrick=(16, 16, 0), dugout=(14, 12, 1), cabin=(18, 16, 1), lookout=(14, 12, 0), family_cemetery=(18, 14, 0), cemetery=(26, 20, 0), chapel=(16, 24, 1), stranded_truck=(8, 6, 0), relief_board=(6, 5, 0), roadside_stand=(10, 8, 0), orchard_stand=(20, 14, 0), dead_orchard=(40, 34, 0), picnic_ground=(24, 18, 0), mine_shaft=(18, 16, 0), sawpit=(20, 16, 0))

def surf(e, p):
    k = int(np.hypot(e['pts'][:, 0] - p[0], e['pts'][:, 1] - p[1]).argmin()); return float(e['pts'][k, 2]), k

def build(H, net, rail, rv, levees, log):
    L = Lots(H, net, rail, rv, levees); by = {}
    for e in net.edges:
        if e.get('town'): by.setdefault((e['town'], e['name']), []).append(e)
    for id, l in geo.LOC.items():                                         # 1. named places in towns, on their proper street
        t = network.in_town(id)
        if l['type'] == 'town' or not t: continue
        w, d, fl = network.size(id); p = np.array([l['x'], l['z']], float); es = by[(t, geo.FACE[id])]; e = min(es, key=lambda q: np.hypot(*(q['pts'][:, :2] - p).T).min()); q = e['pts'][:, :2]; u = q[-1] - q[0]; u /= np.linalg.norm(u); n = np.array([-u[1], u[0]]); sd = np.sign((p - q[0]) @ n) or 1.; off = e['half'] + e['walk']; dist = abs((p - q[0]) @ n); want = dist - off
        d = float(np.clip(d, max(6, want + 1), max(d, 6))) if want < d else d; setback = max(0, want - d / 2) if want > d / 2 else 0; setback = 0 if l['type'] in AT_WALK else min(setback, 22); a = np.arctan2(*(-sd * n)[::-1]); done = False
        for shrink, setback in [(k, setback) for k in (0, 3, 6)] + [(k, min(max(0, want - d / 2), 22)) for k in (0, 3, 6, 9, 12)]:
            for sh in sorted(np.arange(-26, 26.1, 1), key=abs):
                D = max(10, d - shrink); W = max(8, w - shrink * .6); c = q[0] + u * ((p - q[0]) @ u + sh) + n * sd * (off + setback + D / 2)
                if not L.blocked(c, a, W, D): done = True; break
            if done: break
        if not done: log('no room for ' + id); continue
        y, k = surf(e, c); L.put(id, c, a, W, D, y + .12, e, location=id, town=t, district=geo.district(t, *c), zone=dict(bank='commercial', store='commercial', house='residential', camp='site', church='civic', police='civic', hospital='civic', courthouse='civic', train_station='civic', armory='civic').get(l['type'], 'commercial') if id != 'dallas_mansion' else 'mansion', kind=l['type'], floors=fl, corner=False)
    for id, l in geo.LOC.items():                                         # 2. places in the country
        if l['type'] == 'town' or network.in_town(id) or id in geo.NO_LOT: continue
        w, d, fl = network.size(id); a = net.place[id]['a']; c = np.array([l['x'], l['z']], float); dd, e, k = net.nearest((net.place[id]['x'], net.place[id]['z'])); road = float(e['pts'][k, 2]); ys = num.sample(H, c[0] + np.linspace(-.4, .4, 7)[:, None] * w, c[1] + np.linspace(-.4, .4, 7)[None] * d, geo.HALF); y = float(np.clip(np.median(ys), road - 1.6, road + 2.4))
        if l['type'] in ('quarry', 'docks', 'lake', 'cave', 'camp'): y = float(np.median(ys))
        c, fell = settle(L, c, a, w, d)
        if fell: log('%s overlaps something' % id)
        L.put(id, c, a, w, d, y, e, location=id, town='country', district=geo.region(*c), zone='farm' if l['type'] in ('house', 'ranch') else 'site', kind=l['type'], floors=fl, corner=False)
    fill(L, net); roadside(L, net, log); marks(L); log('%d lots' % len(L.lots)); return L

def settle(L, c, a, w, d):
    for r in (0, 3, 6, 10, 15, 21, 28):
        for t in np.arange(0, 6.28, .785 if r else 7):
            q = c + r * np.array([np.cos(t), np.sin(t)])
            if not L.blocked(q, a, w, d): return q, False
    return c, True

def fill(L, net):
    cnt = {}; middle = {}; hand = {}
    for t in CORE:                                                        # where Main Street meets the busiest side street
        arms = {}
        for e in net.edges:
            if e.get('town') == t: [arms.setdefault(k, []).append(e) for k in (e['a'], e['b'])]
        k = max((k for k in arms if any(e.get('main') for e in arms[k])), key=lambda k: (len(arms[k]), -k)); middle[t] = np.array([net.nodes[k]['x'], net.nodes[k]['z']])
    def deal(t):
        if not hand.get(t): cards = CORE[t][1].split(); hand[t] = [cards[i] for i in np.random.default_rng(len(cnt) + len(t) * 31).permutation(len(cards))]
        return hand[t].pop()
    for e in sorted([e for e in net.edges if e['kind'] == 'street'], key=lambda e: (not e.get('main'), e['town'], e['name'], e['pts'][0, 0], e['pts'][0, 1])):
        q = e['pts'][:, :2]; T = num.arclen(q)[-1]; u = q[-1] - q[0]; u /= np.linalg.norm(u); n = np.array([-u[1], u[0]]); off = e['half'] + e['walk']; t = e['town']
        for sd in (1., -1.):
            a = np.arctan2(*(-sd * n)[::-1]); s = 2.; rng = np.random.default_rng(int(abs(q[0, 0]) * 7 + abs(q[0, 1]) * 13 + sd * 5 + T * 3))
            while s < T - 6:
                mid = q[0] + u * (s + 6) + n * sd * (off + 12); ds = geo.district(t, *mid)
                if t == 'joplin' and not (e.get('main') or e['name'] in ('Main Cross', 'Fourth Street')): ds = 'joplin_side'
                (w0, w1), (d0, d1), gap, (f0, f1), zone, kinds = PLAN[ds]; core = t in CORE and e.get('main') and np.hypot(*(q[0] + u * (s + 6) - middle[t])) < CORE[t][0]
                if core: (w0, w1), (d0, d1), zone, gap = (7.6, 12.4), (18, 25), 'commercial', (0. if rng.random() < .72 else float(rng.uniform(2.4, 3.4)))
                w = round(float(rng.uniform(w0, w1)), 1); d = round(float(rng.uniform(d0, d1)), 1); back = 0. if core or ds in PARTY or ds in ('railyards', 'market', 'kilgore', 'boise_city') else float(rng.uniform(3, 6)); ok = False
                for ww in (w, w * .8, w0 * .85):
                    for dd in (d, d * .8, d0 * .85, d0 * .65):
                        if core: al = (q - q[0]) @ u; m = (al > s - 5) & (al < s + ww + 5); back = float(((q[m] - q[0]) @ (n * sd)).max()) + (.05 if e['walk'] else 2.6) if m.any() else 0.      # the street bends a little: the fronts go with it
                        c = q[0] + u * (s + ww / 2) + n * sd * (off + back + dd / 2)
                        if s + ww <= T + 1 and not L.blocked(c, a, ww, dd): ok = True; break
                    if ok: break
                if not ok: s += 1.5; continue
                if rng.random() < (.05 if core else dict(west_dallas=.12, gibsland=.25, boise_city=.2, stringtown=.4, grapevine=.2, railyards=.12).get(ds, .035)): s += ww + gap; continue      # an empty lot, on purpose
                y, _ = surf(e, c); key = '%s_%s' % (t, e['name'].lower().replace(' ', '_')); cnt[key] = cnt.get(key, 0) + 1; ks = kinds.split(); z = zone
                kind = deal(t) if core else ks[int(rng.integers(len(ks)))]; z = 'residential' if any(h in kind for h in ('house', 'cottage')) and zone == 'commercial' and 'pack' not in kind else z
                L.put('%s_%03d' % (key, cnt[key]), c, a, ww, dd, y + (.12 if e['walk'] else .2), e, town=t, district=geo.district(t, *c), zone=z, kind=kind, floors=1 + int(rng.random() < .35) if core else int(rng.integers(f0, f1 + 1)), corner=False); s += ww + gap + (float(rng.uniform(0, 3)) if gap and not core else 0)

def roadside(L, net, log):
    """Something worth a look every couple of hundred metres."""
    big = [np.array([l['x'], l['z']]) for l in L.lots]; n = 0
    for e in net.edges:
        if e.get('town'): continue
        q = e['pts']; s = num.arclen(q); nn = num.normals(q); rng = np.random.default_rng(int(abs(q[0, 0]) * 3 + abs(q[-1, 1]) * 17)); at = rng.uniform(50, 120)
        while at < s[-1] - 30:
            k = int(np.searchsorted(s, at)); x, z = q[k, :2]; ks = RURAL[geo.region(x, z)].split(); kind = ks[int(rng.integers(len(ks)))]; w, d, f = RSIZE.get(kind, (22, 20, 1)); sd = rng.choice([-1., 1.]); at += rng.uniform(90, 170)
            if max(abs(x), abs(z)) > geo.PLAY - 20: continue
            for side in (sd, -sd):
                v = nn[k] * side; c = q[k, :2] + v * (e['half'] + d / 2 + (5.5 if min(w, d) < 11 else rng.uniform(9, 26))); a = np.arctan2(-v[1], -v[0])
                if min(np.hypot(*(b - c)) for b in big) < (45 if min(w, d) < 11 else 85) or L.blocked(c, a, w, d, 3): continue
                g = num.sample(L.H, c[0] + np.array([-.5, .5, .5, -.5, 0]) * w, c[1] + np.array([-.5, -.5, .5, .5, 0]) * d, geo.HALF)
                if np.ptp(g) > .24 * max(w, d) + .5: continue
                n += 1; L.put('country_%s_%03d' % (kind, n), c, a, w, d, float(np.median(g)), e, town='country', district=geo.region(x, z), zone='farm' if 'farm' in kind or 'barn' in kind else 'site', kind=kind, floors=f, corner=False); big.append(c); break
    log('%d roadside sites' % n)

def marks(L):
    """Party walls and corners. Left and right as seen from the street."""
    N = L.lots; C = np.array([[l['x'], l['z']] for l in N])
    for i, l in enumerate(N):
        f = np.array([np.cos(l['a']), np.sin(l['a'])]); r = np.array([f[1], -f[0]])                          # facing the front from the street, this is to the right
        for key, v in (('partyR', r), ('partyL', -r)):
            p = np.array([l['x'], l['z']]) + v * (l['w'] / 2 + .6) + f * (l['d'] / 2 - 4); near = np.nonzero(np.hypot(*(C - p).T) < 60)[0]; l[key] = any(j != i and inside(N[j], p) for j in near) and l['zone'] in ('commercial', 'warehouse', 'civic')
            q = np.array([l['x'], l['z']]) + v * (l['w'] / 2 + 3); D = np.hypot(*(L.P - q).T) - L.R; l['corner'] = bool(l['corner'] or (l['town'] != 'country' and D.min() < 3 and l['edge'] is not None and np.hypot(*(l['edge']['pts'][:, :2] - q).T).min() > l['edge']['half'] + l['edge']['walk'] + 4))
def inside(l, p):
    f = np.array([np.cos(l['a']), np.sin(l['a'])]); v = p - np.array([l['x'], l['z']]); return abs(v @ f) <= l['d'] / 2 and abs(v @ np.array([-f[1], f[0]])) <= l['w'] / 2

def pads(H, L, log):
    """Level the ground of every lot, with a sloped apron round it."""
    n = geo.N; best = np.full((n, n), 1e9, np.float32); tgt = np.zeros((n, n), np.float32); apron = np.zeros((n, n), np.float32); idx = np.zeros((n, n), np.int16)
    for q, l in enumerate(L.lots):
        ap = 3.5 if l['town'] != 'country' else (4 if l['w'] < 40 else 14); hole = l['kind'] in ('quarry', 'cave', 'lake', 'camp', 'docks') and l['town'] == 'country'; r = np.hypot(l['w'], l['d']) / 2 + ap + 1; i0, i1 = max(0, int(l['z'] - r + geo.HALF)), min(n, int(l['z'] + r + geo.HALF) + 2); j0, j1 = max(0, int(l['x'] - r + geo.HALF)), min(n, int(l['x'] + r + geo.HALF) + 2)
        z, x = np.mgrid[i0:i1, j0:j1].astype(np.float32) - geo.HALF; f = np.cos(l['a']), np.sin(l['a']); u = np.abs((x - l['x']) * f[0] + (z - l['z']) * f[1]) - l['d'] / 2; v = np.abs(-(x - l['x']) * f[1] + (z - l['z']) * f[0]) - l['w'] / 2; d = np.hypot(np.maximum(u, 0), np.maximum(v, 0)); m = d < best[i0:i1, j0:j1]; m &= d < ap
        best[i0:i1, j0:j1][m] = d[m]; tgt[i0:i1, j0:j1][m] = l['y'] - .03; apron[i0:i1, j0:j1][m] = ap; idx[i0:i1, j0:j1][m] = q + 1
        if hole: g = H[i0:i1, j0:j1]; tgt[i0:i1, j0:j1][m] = .45 * l['y'] + .55 * g[m]
    k = np.nonzero(best < 1e8); t = ss(apron[k], .6, best[k]); H[k] = H[k] + (tgt[k] - H[k]) * t; return best, idx

def level(H, net, rail, L, log):
    """Cutting the streets into the land bends the levelled ground of the lots again: a side street that climbs lifts the soil inside the corner
    house, a ditch takes the ground from under a doorstep. Last word for the lots: inside, their own height (a slope is allowed towards their edge);
    under the walls of town buildings no soil higher than the floor, also not in the neighbour's or below the pavement. Carriageways and tracks stay."""
    A, B, W = [], [], []
    for e in net.edges: A.append(e['pts'][:-1, :2]); B.append(e['pts'][1:, :2]); W.append(np.full(len(e['pts']) - 1, e['half'] + .25))
    for r in rail.values(): A.append(r['pts'][:-1, :2]); B.append(r['pts'][1:, :2]); W.append(np.full(len(r['pts']) - 1, 2.6))
    A, B, W = np.vstack(A), np.vstack(B), np.concatenate(W); mid = cKDTree((A + B) / 2); low = []; far = []
    def free(x, z, c, r):
        k = mid.query_ball_point(c, r + 14); out = np.ones(len(x), bool)
        for i in k: v = B[i] - A[i]; t = np.clip(((x - A[i, 0]) * v[0] + (z - A[i, 1]) * v[1]) / max(1e-6, v @ v), 0, 1); out &= np.hypot(x - A[i, 0] - v[0] * t, z - A[i, 1] - v[1] * t) > W[i]
        return out
    for l in L.lots:
        if l['kind'] in ('cave', 'lake'): continue
        rough = l['kind'] in ('quarry', 'camp', 'docks') and l['town'] == 'country'      # keeps its hollows and its shore, but no soil above the floors
        edge = 1. if l['town'] != 'country' else min(10., min(l['w'], l['d']) * .12)      # a wider bank where the houses stand far from the edge
        r = np.hypot(l['w'], l['d']) / 2 + 3; i0, i1 = max(0, int(l['z'] - r + geo.HALF)), min(geo.N, int(l['z'] + r + geo.HALF) + 2); j0, j1 = max(0, int(l['x'] - r + geo.HALF)), min(geo.N, int(l['x'] + r + geo.HALF) + 2)
        z, x = np.mgrid[i0:i1, j0:j1].astype(float) - geo.HALF; f = np.cos(l['a']), np.sin(l['a']); out = np.maximum(np.abs((x - l['x']) * f[0] + (z - l['z']) * f[1]) - l['d'] / 2, np.abs(-(x - l['x']) * f[1] + (z - l['z']) * f[0]) - l['w'] / 2)
        ring = bool(l.get('location')) or l['town'] != 'country' and (l['zone'] in ('commercial', 'warehouse', 'civic')); m = np.nonzero(out < (1.43 if ring else 0)); ok = free(x[m], z[m], (l['x'], l['z']), r); q = m[0][ok] + i0, m[1][ok] + j0; o = out[m][ok]; y = l['y'] - .03; own = o < 0; k = q[0][own], q[1][own]
        g = np.clip(H[k], y - (3. if rough else 0.) - .6 * np.clip(edge + o[own], 0, edge), y).astype(H.dtype); by = float(np.abs(g - H[k]).max(initial=0)); far += [(round(by, 1), l['id'])] if by > 1.5 else []; H[k] = g; low.append((q[0], q[1], y))
    for i, j, y in low: H[i, j] = np.minimum(H[i, j], np.float32(y))
    log('lots levelled again, most: %s' % sorted(far, reverse=True)[:12])

def around(nodes, edges):
    """Edges by node, for junctions."""
    by = {}
    for e in edges: [by.setdefault(k, []).append(e) for k in {e['a'], e['b']}]
    return {k: v for k, v in by.items() if len(v) > 1 or v[0]['a'] == v[0]['b']}

def surface(H, net, rail, rv, levees, L, log):
    """One piece of ground for a whole town. Every lot used to be a terrace of its own with banks a metre high between the yards, and beside the walks ran a ditch.
    Known heights: the lots, a strip under the walks just below their slabs, the bed of the carriageways. Between them, and out to 30 m around, the ground
    is stretched like a skin (Laplace), so that yards meet walls and walks and run out into the land."""
    from scipy import sparse
    from scipy.sparse.linalg import spsolve
    from scipy.ndimage import distance_transform_edt
    water = cKDTree(np.vstack([r['line'][:, :2] for r in rv])); wide = np.concatenate([r['line'][:, 3] for r in rv]); keep = cKDTree(np.vstack([r['pts'][:, :2] for r in rail.values()] + [v['pts'][:, :2] for v in levees])); worst = 0.
    for town in sorted({l['town'] for l in L.lots} - {'country'}):
        E = [e for e in net.edges if e.get('town') == town]; lots = [l for l in L.lots if l['town'] == town]; P = np.vstack([e['pts'][:, :2] for e in E] + [np.array([[l['x'], l['z']]]) for l in lots]); x0, z0 = np.floor(P.min(0) - 62).astype(int); x1, z1 = np.ceil(P.max(0) + 62).astype(int)
        i0, j0 = z0 + geo.HALF, x0 + geo.HALF; h, w = z1 - z0, x1 - x0; cut = np.s_[i0:i0 + h, j0:j0 + w]; X, Z = np.meshgrid(np.arange(x0, x1, dtype=float), np.arange(z0, z1, dtype=float)); old = H[cut].astype(float); new = old.copy(); known = np.zeros((h, w), bool)
        # Streets: height of the crown, distance past the edge of the carriageway; at junctions weighted as the junction meshes are (BCRoadBuilder).
        past = np.full((h, w), 1e9); level_ = np.zeros((h, w)); walk = np.zeros((h, w)); num_, den = np.zeros((h, w)), np.zeros((h, w))
        for e in E:
            p = e['pts']; d = np.full((h, w), 1e9); y = np.zeros((h, w))
            for a, b in zip(p[:-1], p[1:]):
                R = 26; u0, v0 = int(min(a[0], b[0]) - x0 - R), int(min(a[1], b[1]) - z0 - R); u1, v1 = int(max(a[0], b[0]) - x0 + R) + 1, int(max(a[1], b[1]) - z0 + R) + 1; q = np.s_[max(0, v0):max(0, v1), max(0, u0):max(0, u1)]; v = b[:2] - a[:2]; t = np.clip(((X[q] - a[0]) * v[0] + (Z[q] - a[1]) * v[1]) / max(1e-9, v @ v), 0, 1)
                g = np.hypot(X[q] - a[0] - v[0] * t, Z[q] - a[1] - v[1] * t); m = g < d[q]; d[q] = np.where(m, g, d[q]); y[q] = np.where(m, a[2] + (b[2] - a[2]) * t, y[q])
            o = d - e['half']; f = d < 26; k = np.where(f, 1 / (.12 + np.maximum(o, 0)) ** 2, 0); num_ += k * y; den += k; m = o < past; past = np.where(m, o, past); walk = np.where(m, e['walk'], walk)
        # Where the street goes on as a country road, that road has its ground already.
        C = [np.column_stack([num.resample(np.column_stack([e['pts'][:, :2], np.zeros(len(e['pts']))]), 1.)[:, :2], np.full(max(2, int(round(num.arclen(e['pts'])[-1])) + 1), e['half'])]) for e in net.edges if not e.get('town')]; C = np.vstack(C); flat = np.stack([X.ravel(), Z.ravel()], 1); cd, ck = cKDTree(C[:, :2]).query(flat); land = (cd - C[ck, 2]).reshape(h, w)
        past = np.where(land < past, 1e9, past)
        level_ = num_ / np.maximum(den, 1e-12); road = past < 1.2; new = np.where(road, level_ - .2, new); known |= road; side = (walk > 1) & (past >= 1.2) & (past < walk + .6); new = np.where(side, level_ + .08, new); known |= side
        for l in lots:
            f = np.cos(l['a']), np.sin(l['a']); o = np.maximum(np.abs((X - l['x']) * f[0] + (Z - l['z']) * f[1]) - l['d'] / 2, np.abs(-(X - l['x']) * f[1] + (Z - l['z']) * f[0]) - l['w'] / 2); m = (o < -.01) & ~road & ~side; new[m] = l['y'] - .03; known |= m
        # What must stay as it is: water and its banks, tracks, levees, and country roads that leave the town.
        dw, k = water.query(flat); fixed = (dw - wide[k] < 9).reshape(h, w) | (keep.query(flat)[0] < 13).reshape(h, w); fixed |= land < 5
        for l in geo.LAKES: fixed |= np.hypot(X - l['x'], Z - l['z']) < max(l['rx'], l['rz']) * 1.2
        fixed &= ~known; new = np.where(fixed, old, new); free = ~known & ~fixed & (distance_transform_edt(~known) < 30); free[[0, -1]] = False; free[:, [0, -1]] = False
        n = int(free.sum()); idx = np.full((h, w), -1); idx[free] = np.arange(n); i, j = np.nonzero(free); rhs = np.zeros(n); rows, cols = [], []
        for di, dj in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            q = idx[i + di, j + dj]; inner = q >= 0; rows.append(np.nonzero(inner)[0]); cols.append(q[inner]); np.add.at(rhs, np.nonzero(~inner)[0], new[i + di, j + dj][~inner])
        A = sparse.csr_matrix((np.full(sum(map(len, rows)), -1.), (np.concatenate(rows), np.concatenate(cols))), (n, n)) + sparse.eye(n) * 4; new[free] = spsolve(A.tocsc(), rhs)
        worst = max(worst, float(np.abs(new - old).max())); H[cut] = new.astype(H.dtype)
    log('ground of the towns in one piece, moved by up to %.1f m' % worst)
