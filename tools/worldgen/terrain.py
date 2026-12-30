"""Ground before people: relief, drainage network, erosion by water, landslip and wind, rivers and lakes."""
import numpy as np
from scipy.interpolate import RBFInterpolator
from scipy.ndimage import gaussian_filter, map_coordinates
import geo, num
from num import ss

def upsample(a, n):
    k = (a.shape[0] - 1) / (n - 1); out = np.empty((n, n), np.float32); g = np.arange(n) * k
    for s in range(0, n, 512):                                           # in strips, to stay small in memory
        i, j = np.meshgrid(g[s:s + 512], g, indexing='ij'); out[s:s + 512] = map_coordinates(a, [i, j], order=3, mode='nearest', prefilter=True) if n < 3000 else map_coordinates(a, [i, j], order=1, mode='nearest')
    return out
def grid(n, cell): g = (-geo.HALF + np.arange(n) * cell).astype(np.float32); return np.meshgrid(g, g)

def rivers():
    """Smooth centre lines: x, z, level, half width, every 4 m; small creeks wander."""
    out = []
    for r in geo.RIVERS:
        c = num.catmull(r['pts'], 4); s = num.arclen(c); rng = np.random.default_rng(len(r['id']) * 71); nn = num.normals(c); hw = c[:, 3]
        amp = np.minimum(hw * 1.1 + 5, 22) * np.minimum(1, np.minimum(s, s[-1] - s) / 90); f = sum(np.sin(s / w + rng.uniform(0, 6.3)) * a for w, a in ((hw.mean() * 2.4 + 8, .6), (hw.mean() * 1.1 + 5, .3), (31, .25)))
        c[:, :2] += nn * (f * amp)[:, None]; c = num.resample(c, 4); c[:, 2] = gaussian_filter(np.minimum.accumulate(c[:, 2]), 6, mode='nearest'); out.append(dict(r, line=c))
    ends = {r['id']: r for r in out}
    for r in out:                                                         # a tributary meets its river at the river's own level
        m = ends.get(r.get('mouth'))
        if m is None: continue
        c = r['line']; k = np.argmin(np.hypot(*(m['line'][:, :2] - c[-1, :2]).T)); L = m['line'][k, 2]; e = c[-1, 2] - L; s = num.arclen(c); c[:, 2] -= e * ss(s[-1] - 400, s[-1], s); c[:, 2] = np.minimum.accumulate(c[:, 2])
    return out

def ellipse(l, X, Z):
    c, s = np.cos(l['rot']), np.sin(l['rot']); dx, dz = X - l['x'], Z - l['z']; a = np.arctan2(dz, dx); wob = 1 + .1 * np.sin(3 * a + l['x']) + .06 * np.sin(5 * a + l['z']) + .035 * np.sin(9 * a)
    return np.hypot((dx * c + dz * s) / l['rx'], (-dx * s + dz * c) / l['rz']) / wob     # 1 on the shore

def masks(X, Z):
    m = {}
    m['ozark'] = ss(250, 900, X - .25 * np.minimum(Z + 400, 0)) * ss(150, -350, Z - .12 * (X - 1000)); m['plains'] = ss(100, -500, X) * ss(-250, -650, Z + .12 * X)
    m['dust'] = ss(-950, -1350, X) * ss(-560, -800, Z); m['west'] = ss(-1100, -1600, X) * ss(-250, 0, Z); m['east'] = ss(1050, 1350, X) * ss(350, 650, Z); return {k: v.astype(np.float16) for k, v in m.items()} if X.shape[0] > 3000 else m

def base(rv, log):
    n, cell = 1261, 4.; X, Z = grid(n, cell); cp = [(x, z, h) for x, z, h in geo.ANCHORS]
    for r in rv: cp += [(p[0], p[1], p[2] + 3 + p[3] * .06) for p in r['line'][::60]]
    cp = np.array(cp); k = np.unique(np.round(cp[:, :2] / 40), axis=0, return_index=True)[1]; cp = cp[k]; g = 158; gx = np.linspace(-geo.HALF, geo.HALF, g); q = np.stack(np.meshgrid(gx, gx), -1).reshape(-1, 2)
    h = upsample(RBFInterpolator(cp[:, :2], cp[:, 2], kernel='linear', smoothing=6, neighbors=40)(q).reshape(g, g).astype(np.float32), n); h = gaussian_filter(h, 12); m = masks(X, Z); f = lambda w, s, **k: num.fbm(n, cell, geo.HALF, w, s, **k)
    calm = np.ones((n, n), np.float32)
    for l in geo.LOC.values():
        d = np.hypot(X - l['x'], Z - l['z']); R = l.get('radius', 0) * .95 if l['id'] not in ('west_dallas', 'joplin') else l['radius'] * .8; R = R or (150 if l['type'] in ('airfield', 'racetrack') else 60); calm = np.minimum(calm, .12 + .88 * ss(R * .8, R * .8 + 170, d))
    hills = f(520, 11, octaves=5, ridged=True, gain=.48) - .45; roll = f(640, 23, octaves=4, gain=.42); small = f(170, 31, octaves=4)
    amp = 5.5 + 46 * m['ozark'] + 3 * m['west'] + 2.5 * m['east'] - 1.5 * m['plains']
    h = h + (hills * amp * (m['ozark'] * .75 + .25) + roll * (9 + 12 * m['ozark'] + 5 * m['west'] + 2 * m['east']) + small * (3.2 + 3 * m['ozark'] + m['west'])) * calm
    for x, z, r, H in geo.MESAS: d = np.hypot(X - x, Z - z) / r + .28 * f(75, 41 + int(r), octaves=4); h = np.maximum(h, h + H * (ss(1.15, .86, d) * .8 + ss(1.9, 1.0, d) * .2))
    fixed = np.zeros((n, n), np.uint8); fixed[[0, -1]] = 1; fixed[:, [0, -1]] = 1; D, T = valley(rv, n, cell); lev, hw, val = T; wet = D < np.maximum(hw, 3); dd = D - hw; edge = lev + 1.6 + .035 * np.maximum(dd, 0) + .00025 * np.maximum(dd, 0) ** 2
    near = D < 1e8; h = np.where(near, np.where(h > edge, edge + (h - edge) * ss(3, val * 1.25, dd), h + (np.maximum(edge - 1, h) - h) * ss(val, 3, dd)), h); h = np.where(wet, lev, h); fixed[wet] = 1
    h = h + num.fbm(n, cell, geo.HALF, 28, 37, octaves=2) * .9 * ~wet; log('drainage'); K = (.42 + 2.9 * m['ozark'] + 1.8 * m['west'] + .5 * m['east'] - .1 * m['plains']) * (.15 + .85 * calm); up = np.zeros((n, n)); h = h.astype(np.float64)
    area = num.stream_power(h, fixed, up, K.astype(np.float64) * .0042, cell, 14, 1.); return h.astype(np.float32), m, calm, area

def valley(rv, n, cell, R=None):
    D = np.full((n, n), 1e9, np.float32); T = np.zeros((3, n, n), np.float32)
    for r in rv: c = r['line']; v = np.stack([c[:, 2], c[:, 3], np.full(len(c), r['valley'])], 1).astype(np.float32); num.stamp(D, T, c[:, :2].astype(np.float32), v, geo.HALF, cell, R or r['valley'] * 1.3)
    return D, T

def shape_channels(H, rv, X, Z, log):
    """Exact beds, banks and bars at 1 m."""
    n = geo.N; wn = num.fbm(n, 1., geo.HALF, 34, 77, octaves=3); fine = num.fbm(n, 1., geo.HALF, 9, 78, octaves=3)
    for r, open_ in [(r, False) for r in reversed(rv)] + [(r, True) for r in rv]:      # main rivers last; then every channel is opened again where another river's bank closed its mouth
        c = r['line']; R = float(c[:, 3].max() + 34); D = np.full((n, n), 1e9, np.float32); T = np.zeros((4, n, n), np.float32); d2 = np.gradient(np.unwrap(np.arctan2(*np.gradient(c[:, :2], axis=0).T[::-1])));  bend = gaussian_filter(np.clip(d2 * 14, -1, 1), 8)
        num.stamp(D, T, c[:, :2].astype(np.float32), np.stack([c[:, 2], c[:, 3], bend, num.arclen(c)], 1).astype(np.float32), geo.HALF, 1., R); k = np.nonzero(D < R); d = D[k]; lev, hw, bd, s = (t[k] for t in T)
        j = np.clip((s / 4).astype(int), 0, len(c) - 1); nn = num.normals(c); side = np.sign((X[k] - c[j, 0]) * nn[j, 0] + (Z[k] - c[j, 1]) * nn[j, 1]); hw = hw * (1 + .16 * wn[k]) + .5 * fine[k]; u = np.clip(d / hw, 0, 1.6)
        bed = lev - r['depth'] * (1 - np.clip(u, 0, 1) ** 2.4) * (1 + .75 * bd * side * u) + .25 * fine[k]
        if r.get('sand'):                                                  # long tongues of sand along the stream, low and smooth, most of them on the inside of bends
            along = num.perlins((s / 85.).astype(np.float64), (side * u * 1.5 + 7.3).astype(np.float64), 79) + .45 * num.perlins((s / 31.).astype(np.float64), (side * u * 3.1).astype(np.float64), 80)
            bar = ss(.16, .62, along + .6 * -bd * side * u - .12) * ss(.1, .4, u) * ss(1.25, .8, u); bed = np.where(u < 1, bed + (lev + .38 + .12 * fine[k] - bed) * bar, bed)
        if r.get('dry'): bed = np.maximum(bed, lev - r['depth'] + .25 * fine[k])
        out = d - hw
        if open_: H[k] = np.where(out < -.4, np.minimum(H[k], bed), H[k]); continue
        cut = 1.1 + .7 * np.clip(bd * side, -.6, 1) + .35 * wn[k]; h = H[k]
        bank = lev + (cut + .3 * fine[k]) * ss(-.4, 2.4 + 2 * np.clip(-bd * side, 0, 1) * 4, out) + .02 * np.maximum(out, 0); blend = ss(6, 32, out); land = np.where(h > bank, bank + (h - bank) * blend, np.maximum(h, bank - .6 * blend)); H[k] = np.where(out < -.4, np.minimum(bed, lev + .9), land)
    return H

def lakes(H, X, Z):
    fine = num.fbm(geo.N, 1., geo.HALF, 14, 91, octaves=3)
    for l in geo.LAKES:
        e = ellipse(l, X, Z); r = (l['rx'] + l['rz']) / 2; d = (e - 1) * r                                   # metres outside the shore
        if l.get('swamp'):
            m = d < 45; bed = l['level'] - l['depth'] * ss(6, -22, d[m]) * (1 + .3 * fine[m]) + ss(.18, .5, fine[m]) * 1.35; H[m] = bed + (H[m] - bed) * ss(4, 45, d[m]); continue
        m = d < 40; bed = l['level'] - .15 - l['depth'] * (1 - np.clip(1 + d[m] / r, 0, 1) ** 3); rim = l['level'] + .15 + .16 * np.maximum(d[m], 0); H[m] = np.where(d[m] < 0, np.where(d[m] > -5, bed, bed + .2 * fine[m]), rim + (H[m] - rim) * ss(3, 40, d[m]))
    return H

def quarry(H, X, Z):
    """Reddings Mill: benches 6 m high round a flooded floor."""
    x, z = 1565, -1612; d = np.hypot((X - x) / 1.25, Z - z); k = np.nonzero(d < 92); w = 6 * num.fbm(geo.N, 1., geo.HALF, 40, 97, octaves=4)[k]; r = d[k] + w; depth = np.where(r < 34, 1e3, np.maximum(0, np.ceil((78 - r) / 10)) * 6 - 5 * ss(0, 3, (78 - r) % 10 * -1 + 3)); floor = 113.6
    H[k] = np.where(r > 80, H[k], np.maximum(floor + .3 * w * .1, H[k] - np.minimum(depth, 60))); return H

def make(log):
    rv = rivers(); h, m, calm, area = base(rv, log); log('rain')
    n, cell = 2521, 2.; h = upsample(h, n); X, Z = grid(n, cell); m = masks(X, Z); f = lambda w, s, **k: num.fbm(n, cell, geo.HALF, w, s, **k); C = upsample(calm, n)
    h += f(46, 51, octaves=4) * (.35 + 1.5 * m['ozark'] + .8 * m['west']) * C + f(90, 52, octaves=4, ridged=True) * 2.2 * m['ozark'] * C
    strength = np.clip((.55 + .75 * m['ozark'] + .8 * m['west'] - .25 * m['plains'] + .5 * ss(-.1, .5, f(330, 53, octaves=3))) * (.1 + .9 * C), 0, 1.4).astype(np.float64); d = h.astype(np.float64); num.droplets(d, strength, 1500000, 5, cell); num.thermal(d, (.62 + .5 * m['ozark'] + .75 * m['west']).astype(np.float64), 30, cell)
    log('wind'); dust = m['dust']; dn = f(60, 61, octaves=3, sx=2.6, sz=.8, rot=.6); dune = np.maximum(0, dn - .12) * 6.5 * dust * ss(.02, .4, f(420, 62, octaves=3)) * C; scour = -.7 * np.maximum(0, f(150, 63, octaves=3, sx=3, rot=2.17)) * dust; d += dune + scour
    H = upsample(d.astype(np.float32), geo.N); extra = dict(dune=dune.astype(np.float32), area=area.astype(np.float32), sediment=(d.astype(np.float32) - h)); del d, h
    X, Z = grid(geo.N, 1.); m = masks(X, Z); f1 = lambda w, s, **k: num.fbm(geo.N, 1., geo.HALF, w, s, **k); C = upsample(calm, geo.N)
    H += f1(11, 71, octaves=3) * (.09 + .22 * m['ozark'] + .1 * m['west']); H += f1(6, 72, octaves=2, sx=3., sz=.5, rot=.6) * .13 * m['dust']; rock = f1(38, 73, octaves=4, ridged=True)
    slope = np.hypot(*np.gradient(H)[::-1]); t = 5.5; q = (H + rock * 2.5) / t; terr = (np.floor(q) + ss(.55, 1, q - np.floor(q))) * t - rock * 2.5; H += (terr - H) * .55 * ss(.42, .75, slope) * np.clip(m['ozark'] + m['west'], 0, 1)      # limestone ledges
    for x, z, r, hh in geo.CHAT_PILES: dd = np.hypot(X - x, Z - z); H = np.maximum(H, H + hh * np.clip(1 - dd / r, 0, 1) ** 1.08 - .5 * ss(.6, 1, rock) * (dd < r * .9))
    log('channels'); H = quarry(H, X, Z); H = shape_channels(H, rv, X, Z, log); H = lakes(H, X, Z); log('ground %.1f to %.1f m' % (H.min(), H.max())); return H, rv, m, extra, C
