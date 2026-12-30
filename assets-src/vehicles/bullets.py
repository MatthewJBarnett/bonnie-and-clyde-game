"""Bullet holes as small meshes with one shared atlas. tools/blender.sh assets-src/vehicles/bullets.py   (needs only numpy and Pillow)
Writes SourceArt/vehicles/bullet_holes.glb, one node per hole: origin on the surface, z outwards (Blender axes), true size. Kinds: metal entry, exit, graze, pellet; glass; wood; tyre."""
import os, sys, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import glbio as G
from glbio import A, unit
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'vehicles'); TMP = os.path.join(ROOT, '.tmp', 'cars')
N = 512; GRID = 4  # cells of 512 pixels, four by four
def ss(x, a, b): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def vnoise(x, y, seed):
    """Smooth value noise, x and y in cells."""
    i, j = np.floor(x).astype(int), np.floor(y).astype(int); u, v = x - i, y - j; u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    def h(a, b): n = (a * 374761393 + b * 668265263 + seed * 69069) & 0xffffffff; n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; return ((n ^ (n >> 16)) & 0xffff) / 65535.
    return (h(i, j) * (1 - u) + h(i + 1, j) * u) * (1 - v) + (h(i, j + 1) * (1 - u) + h(i + 1, j + 1) * u) * v
def fbm(x, y, seed, n=4): return sum(vnoise(x * 2 ** k, y * 2 ** k, seed + k * 17) * .5 ** k for k in range(n)) / sum(.5 ** k for k in range(n))
def ring(a, seed, amps): r = np.random.default_rng(seed); return sum(m * np.sin(k * a + r.uniform(0, 6.283)) * r.uniform(.6, 1.2) for k, m in amps)

STEEL, STEEL2, PRIMER, RUST = A([.46, .45, .43]), A([.30, .285, .265]), A([.17, .085, .06]), A([.20, .075, .03])
class Cell:
    """Pictures of one hole: colour, height in metres, roughness, metal, alpha, light that reaches it."""
    def __init__(s, i, size):
        s.i, s.size = i, size; y, x = np.mgrid[0:N, 0:N]; s.x, s.y = ((x + .5) / N - .5) * size, (.5 - (y + .5) / N) * size; s.r, s.a = np.hypot(s.x, s.y), np.arctan2(s.y, s.x)
        s.col, s.h, s.rough, s.metal, s.alpha, s.ao = np.zeros((N, N, 3)), np.zeros((N, N)), np.full((N, N), .5), np.zeros((N, N)), np.zeros((N, N)), np.ones((N, N))
    def put(s, m, col=None, rough=None, metal=None):
        k = np.clip(m, 0, 1)
        if col is not None: s.col = s.col * (1 - k[..., None]) + np.asarray(col) * k[..., None]
        if rough is not None: s.rough = s.rough * (1 - k) + rough * k
        if metal is not None: s.metal = s.metal * (1 - k) + metal * k
    def uv(s, x, y): return np.stack([(s.i % GRID + x / s.size + .5) / GRID, (s.i // GRID + .5 - y / s.size) / GRID], -1)

def metal(i, seed, cal, exit=False, graze=0.):
    """Thin body steel. cal: width of the hole in metres."""
    size = cal * (9. if exit else 6.6) + graze; c = Cell(i, size); rng = np.random.default_rng(seed); a = c.a
    if graze: x = np.sign(c.x) * np.maximum(np.abs(c.x) - graze / 2, 0); c.r = np.hypot(x * .8, c.y * (1 + .5 * np.clip(-c.x / graze + .3, 0, 1))); a = np.arctan2(c.y, x + 1e-9)
    r = c.r / cal; n = fbm(c.x / cal * 2.2 + 50, c.y / cal * 2.2 + 50, seed); f = fbm(c.x / cal * 7 + 9, c.y / cal * 7 + 9, seed + 5); fine = fbm(c.x / .0006 + 99, c.y / .0006 + 77, seed + 9, 2)
    hole = .5 + ring(a, seed, [(2, .04), (3, .035), (5, .03), (9, .02)]) * (1.6 if exit else 1.) + (n - .5) * .12
    bare = hole + (.42 if exit else .24) + np.abs(ring(a, seed + 1, [(2, .12), (3, .13), (5, .12), (8, .08)])) * (1.7 if exit else 1.) + (f - .5) * .7; flake = bare + .16 + (f - .5) * .55 + np.maximum(ring(a, seed + 2, [(3, .14), (4, .14), (7, .10)]), -.1)
    if exit: # flakes of paint jump off along the stretched steel
        for _ in range(9): q = rng.uniform(-3.14, 3.14); d = rng.uniform(1.3, 2.5); w = rng.uniform(.10, .26); u = c.x / cal - math.cos(q) * d, c.y / cal - math.sin(q) * d; e = np.hypot(u[0] * 1.3, u[1]) - (f - .3) * .35; flake = np.where(e < w, 9., flake)
    c.alpha = (r < flake).astype(float); brush = fbm(c.a * 9 + 30, r * 2.2, seed + 3)
    c.put(np.ones_like(r), PRIMER * (.7 + .8 * n)[..., None], .72, 0.); m = ss(bare - r, -.02, .05); c.put(m, STEEL2 * (1 - brush)[..., None] + STEEL * brush[..., None], .30 + .22 * f, 1.)
    heat = ss(r, hole + .22, hole + .02); c.put(heat * .55, (.10, .095, .10), .38); lead = ss(r, hole + .09, hole + .03) * (not exit); c.put(lead * .8, (.20, .20, .205), .42, .8)  # grey wipe of lead and burnt oil
    slope = np.exp(-np.maximum(r - hole, 0) * (2.1 if exit else 3.6)); c.h = (.33 if exit else -.26) * cal * slope + (fine - .5) * .00003 + np.where(r < bare, 0, np.where(r < flake, .00005, .00012)) + (brush - .5) * .00006 * m
    c.h += ring(a, seed + 4, [(5, .05), (7, .05), (11, .04)]) * cal * slope * (.8 if exit else .45); c.ao = 1 - .75 * ss(r, hole + .25, hole)
    inside = r < hole - (.015 if not exit else 0); c.put(inside, (.0022, .002, .002), .95, 0.); c.h = np.where(inside, -cal * .5, c.h); c.hole, c.cal, c.graze = hole, cal, graze; return c

def wood(i, seed, cal):
    c = Cell(i, cal * 9); x, y = c.x / cal, c.y / cal; g = fbm(x * 3.4 + 40, y * .45 + 40, seed); g2 = fbm(x * 11 + 40, y * .8 + 40, seed + 3); a = c.a
    n = fbm(x * 1.4 + 7, y * .5 + 7, seed + 7); r = np.hypot(x, y); hole = .46 + (g2 - .5) * .35 + ring(a, seed, [(2, .03), (3, .05)]); torn = np.hypot(x * 1.25, y / (1.5 + 2.6 * g2 * g)) - (g2 - .5) * .7
    c.alpha = (torn < .98 + (n - .5) * .8).astype(float); c.put(np.ones_like(r), A([.27, .185, .11]) * (.45 + 1.1 * g2)[..., None], .85); c.put(ss(torn, .6, .95), A([.16, .10, .06]) * (.6 + .9 * g2)[..., None], .85)
    c.h = -.10 * cal * ss(torn, 1.1, .5) + (g2 - .5) * .16 * cal; c.ao = 1 - .8 * ss(r, hole + .5, hole); m = r < hole; c.put(m, (.006, .004, .003), .95); c.h = np.where(m, -cal * .5, c.h); c.hole, c.cal, c.graze = hole, cal, 0; return c
def tyre(i, seed, cal):
    c = Cell(i, cal * 6); x, y = c.x / cal, c.y / cal; r = np.hypot(x, y); a = c.a; n = fbm(x * 2 + 9, y * 2 + 9, seed); f = fbm(x * 8 + 9, y * 8 + 9, seed + 2); star = np.maximum.reduce([np.exp(-((np.angle(np.exp(1j * (a - q)))) * r * 9) ** 2) * ss(r, w, w * .35) for q, w in zip(np.random.default_rng(seed).uniform(-3.1, 3.1, 5), (1.5, 1.1, 1.3, .9, 1.2))])
    c.alpha = (r < 1.25 + (n - .5) * 1.4).astype(float); c.put(np.ones_like(r), A([.022, .021, .021]) * (.6 + 1. * f)[..., None], .88); cord = (np.sin(x * 34 + y * 20) > .2) & (r < .62) & (r > .30); c.put(cord * .8, (.21, .18, .13), .95)
    c.put(ss(star, .35, .7), (.004, .004, .004), .95); c.h = .12 * cal * np.exp(-(r - .62) ** 2 * 9) - .2 * cal * star + (f - .5) * .0002; m = r < .30 + (f - .5) * .22; c.put(m, (.003, .003, .003), .95); c.h = np.where(m, -cal * .5, c.h); c.hole, c.cal, c.graze = .3, cal, 0; return c
def glass(i, seed):
    """White broken glass for the edges of cracks: used as a tile by hole_glass and by cracked panes."""
    c = Cell(i, .05); n = fbm(c.x / .004 + 60, c.y / .004 + 60, seed, 5); v = fbm(c.x / .0009 + 60, c.y / .0009 + 60, seed + 4, 3); c.alpha[:] = 1; c.put(np.ones_like(n), A([.66, .72, .69]) * (.55 + .65 * n)[..., None], .22 + .4 * v); c.h = (v - .5) * .0007; c.hole = None; return c

def disc(name, c, rings=9, seg=44, petals=0, seed=0):
    """A round patch that follows the height picture where it stands above the surface, and petals of torn steel for exits."""
    P, U, T = [], [], []; R = c.size / 2 * .995; g = c.graze / 2; H = lambda x, y: c.h[np.clip(((.5 - y / c.size) * N).astype(int), 0, N - 1), np.clip(((x / c.size + .5) * N).astype(int), 0, N - 1)]
    rr = np.r_[0, np.linspace(.16, 1, rings) ** 1.35] * (R - g); a = np.arange(seg) / seg * 2 * math.pi; X = np.outer(rr, np.cos(a)) + np.where(np.cos(a) > 0, g, -g) * (rr[:, None] > 0); Y = np.outer(rr, np.sin(a)); r = rr[:, None] * np.ones(seg)
    Z = np.maximum(H(X, Y), 0) * G_fade(r, R - g) + .0003 * (1 - r / R); P = np.stack([X, Y, Z], -1).reshape(-1, 3); U = c.uv(X.ravel(), Y.ravel()); i, j = np.mgrid[0:len(rr) - 1, 0:seg]; q = i * seg + j; w = i * seg + (j + 1) % seg; T = np.concatenate([np.stack([q, q + seg, w + seg], -1).reshape(-1, 3), np.stack([q, w + seg, w], -1).reshape(-1, 3)])
    if petals: P, U, T = petal(c, P, U, T, petals, seed)
    p = P[T]; n = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]); ok = np.linalg.norm(n, axis=1) > 1e-13; T, n = T[ok], n[ok]; vn = np.zeros_like(P); [np.add.at(vn, T[:, k], n) for k in range(3)]; flat = np.arange(len(P)) < (len(rr) * seg); vn[flat] = (0, 0, 1); return G.Part(name, prims=[G.Prim('bullet', P, unit(vn), U, T)])
def G_fade(r, R): return 1 - ss(r, .55 * R, .95 * R)
def petal(c, P, U, T, n, seed):
    rng = np.random.default_rng(seed); r0 = c.cal * .5; cuts = np.sort((np.arange(n) + rng.uniform(-.28, .28, n)) / n * 2 * math.pi)
    for k in range(n):
        a0, a1 = cuts[k], cuts[(k + 1) % n] + (2 * math.pi if k == n - 1 else 0); L = c.cal * rng.uniform(.45, .95) * min(1.3, (a1 - a0) / (2 * math.pi / n)); curl = rng.uniform(1.0, 2.5); nu, nv = 7, 7; base = len(P); pts, uv, side = [], [], []; tw = rng.uniform(-.25, .25)
        for sd in (0, 1):
            for v in range(nv):
                t = v / (nv - 1); ang = (.45 + curl * t) ; s = np.linspace(0, 1, nu); w = (1 - t ** 1.5 * rng.uniform(.75, .95)); aa = (a0 + a1) / 2 + (s - .5) * (a1 - a0) * w * .96 + tw * t; rad = r0 * 1.02 + L * (np.sin(ang) - math.sin(.45)) / curl * 1.0; z = L * (math.cos(.45) - np.cos(ang)) / curl * 1.35 + .0008 + (rng.uniform(-1, 1, nu) * .0005 * t); rad = rad + rng.uniform(-1, 1, nu) * .0006 * t; th = sd * .0009
                pts.append(np.stack([np.cos(aa) * (rad + th), np.sin(aa) * (rad + th), z - th * .3 + 0 * aa], 1)); q = c.cal * (.68 + .22 * t); uv.append(c.uv(np.cos(aa) * q, np.sin(aa) * q))
        pts, uv = np.concatenate(pts), np.concatenate(uv); i, j = np.mgrid[0:nv - 1, 0:nu - 1]; q = (i * nu + j).ravel(); f = np.concatenate([np.stack([q, q + nu, q + nu + 1], 1), np.stack([q, q + nu + 1, q + 1], 1)]); m = nu * nv; T = np.concatenate([T, base + f[:, ::-1], base + m + f]); P = np.concatenate([P, pts]); U = np.concatenate([U, uv])
        e = [v * nu for v in range(nv)] + [(nv - 1) * nu + u for u in range(1, nu)] + [v * nu + nu - 1 for v in range(nv - 2, -1, -1)]; e = A(e); a, b = e[:-1], e[1:]; T = np.concatenate([T, base + np.stack([a, b, b + m], 1), base + np.stack([a, b + m, a + m], 1)])
    return P, U, T

def ribbon(pts, w, uvcell, z=.0004):
    """A crack: a thin strip along a broken line, on the face of the pane. w: width at every point."""
    pts = A(pts, float); d = np.gradient(pts, axis=0); d = d / np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9); s = np.stack([-d[:, 1], d[:, 0]], 1) * (A(w) * np.ones(len(pts)))[:, None] / 2; L, R = pts + s, pts - s; m = len(pts); P = np.concatenate([np.c_[L, np.full(m, z)], np.c_[R, np.full(m, z)]]); i = np.arange(m - 1)
    t = np.concatenate([np.stack([i, i + m, i + 1], 1), np.stack([i + 1, i + m, i + m + 1], 1)]); q = np.r_[0, np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))] % .04 - .02; U = np.concatenate([uvcell.uv(q, 0 * q + .002), uvcell.uv(q, 0 * q - .002)]); return P, U, t
def star(seed, cell, cal=.011, reach=.10, rays=13, rings=3):
    """Broken plate glass round a bullet: crushed white crater, rays, a few broken rings between them. Returns arrays P, U, T and the end of every ray."""
    rng = np.random.default_rng(seed); parts = []; base = np.sort((np.arange(rays) + rng.uniform(-.38, .38, rays)) / rays * 2 * math.pi); paths = []
    for a in base:
        L = reach * rng.choice([.28, .45, .7, 1.], p=[.25, .3, .25, .2]) * rng.uniform(.8, 1.15); n = max(4, int(L / .008)); t = np.linspace(0, 1, n); bend = rng.uniform(-.22, .22); wob = np.cumsum(rng.normal(0, .035, n)) * .5; r = cal * .55 + (L - cal * .55) * t; aa = a + bend * t ** 1.5 + wob * .35; pt = np.stack([r * np.cos(aa), r * np.sin(aa)], 1); paths.append((pt, r, aa)); parts.append(ribbon(pt, .0011 * (1 - .8 * t) * rng.uniform(.6, 1.3) + .00012, cell))
    for k in range(rings):
        rr = cal * (1.25 + 1.25 * k + rng.uniform(-.2, .2)) * (1 + .25 * k)
        for i in range(rays):
            j = (i + 1) % rays
            if paths[i][1][-1] < rr or paths[j][1][-1] < rr or rng.random() < .18 + .22 * k: continue
            at = lambda p, q: A([np.interp(q, p[1], p[0][:, 0]), np.interp(q, p[1], p[0][:, 1])]); r2 = rr * rng.uniform(.88, 1.12); a, b = at(paths[i], rr * rng.uniform(.9, 1.1)), at(paths[j], r2)
            if np.linalg.norm(a - b) < 3.0 * rr: m = (a + b) / 2 * rng.uniform(1.0, 1.07); parts.append(ribbon([a, (a + m) / 2 * 1.004, m, (b + m) / 2 * 1.004, b], rng.uniform(.0004, .0010), cell))
    # crater: a ring of crushed glass with a clear opening in it
    n = 40; a = np.arange(n) / n * 2 * math.pi; r0 = cal * (.40 + ring(a, seed, [(2, .03), (5, .04), (9, .04)])); r1 = cal * (.78 + ring(a, seed + 1, [(3, .08), (5, .08), (8, .08), (13, .06)])); P = np.concatenate([np.stack([q * np.cos(a), q * np.sin(a), 0 * a + z], 1) for q, z in ((r0, .0010), ((r0 + r1) / 2, .0017), (r1, .0003))]); i = np.arange(n); j = (i + 1) % n
    T = np.concatenate([np.concatenate([np.stack([i + k * n, i + k * n + n, j + k * n + n], 1), np.stack([i + k * n, j + k * n + n, j + k * n], 1)]) for k in (0, 1)]); parts.append((P, cell.uv(P[:, 0], P[:, 1]), T)); P, U, T, o = [], [], [], 0
    for p, u, t in parts: P.append(p); U.append(u); T.append(t + o); o += len(p)
    return np.concatenate(P), np.concatenate(U), np.concatenate(T), paths

CELLS = {}
def build():
    c = CELLS; k = iter(range(16))
    for i, cal in enumerate((.0105, .0118, .0125, .0095)): c[f'entry_{"abcd"[i]}'] = metal(next(k), 11 + i, cal)
    for i, cal in enumerate((.017, .021, .025)): c[f'exit_{"abc"[i]}'] = metal(next(k), 31 + i, cal, exit=True)
    c['graze_a'] = metal(next(k), 41, .0105, graze=.045); c['graze_b'] = metal(next(k), 47, .012, graze=.028); c['pellet_a'] = metal(next(k), 51, .0085); c['pellet_b'] = metal(next(k), 53, .008)
    c['wood_a'] = wood(next(k), 61, .010); c['wood_b'] = wood(next(k), 64, .012); c['tyre_a'] = tyre(next(k), 71, .011); c['tyre_b'] = tyre(next(k), 75, .010); c['glass'] = glass(15, 81)
    return c
def atlas(cells):
    S = N * GRID; bc, nm, orm = np.zeros((S, S, 4)), np.zeros((S, S, 3)), np.zeros((S, S, 3))
    for c in cells.values():
        y, x = c.i // GRID * N, c.i % GRID * N; s = np.s_[y:y + N, x:x + N]; col = np.clip(c.col, 0, 1); bc[s][..., :3] = np.where(col <= .0031308, col * 12.92, 1.055 * col ** (1 / 2.4) - .055); bc[s][..., 3] = c.alpha; h = np.maximum(c.h, -.004); h = (h + np.roll(h, 1, 0) + np.roll(h, -1, 0) + np.roll(h, 1, 1) + np.roll(h, -1, 1)) / 5
        px = c.size / N; gy, gx = np.gradient(h, px); n = unit(np.stack([-gx, gy, np.ones_like(gx)], -1)); nm[s] = n * .5 + .5; orm[s] = np.stack([c.ao, c.rough, c.metal], -1)
    os.makedirs(TMP, exist_ok=True); f = {}
    for t, a in (('BC', bc), ('N', nm), ('ORM', orm)): f[t] = os.path.join(TMP, f'T_bullet_{t}.png'); Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('u1')).save(f[t])
    return f
def mats(f=None): f = f or {t: os.path.join(TMP, f'T_bullet_{t}.png') for t in ('BC', 'N', 'ORM')}; return {'bullet': dict(bc=f['BC'], n=f['N'], orm=f['ORM'], alpha='MASK', double=True)}
def meshes(cells):
    out = []
    for n, c in cells.items():
        if n != 'glass': out.append(disc('hole_' + n, c, petals={'exit_a': 5, 'exit_b': 6, 'exit_c': 7}.get(n, 0), seed=c.i + 100))
    for i, (reach, rays, rings) in enumerate(((.075, 11, 2), (.12, 14, 3), (.17, 17, 4))): P, U, T, _ = star(91 + i, cells['glass'], reach=reach, rays=rays, rings=rings, cal=(.010, .0115, .014)[i]); out.append(G.Part(f'hole_glass_{"abc"[i]}', prims=[G.Prim('bullet', P, np.tile([0, 0, 1.], (len(P), 1)), U, T)]))
    return out
def main():
    c = build(); f = atlas(c); m = meshes(c); G.write(os.path.join(OUT, 'bullet_holes.glb'), m, mats=mats(f)); cat = os.path.join(OUT, 'catalog_damage.json'); d = [r for r in (json.load(open(cat)) if os.path.exists(cat) else []) if r['name'] != 'bullet_holes']
    d.append(dict(name='bullet_holes', file='vehicles/bullet_holes.glb', tris=sum(p.tris for p in m), nodes=[p.name for p in m], tags=['damage', 'bullet_holes'], collision='none', build='tools/blender.sh assets-src/vehicles/bullets.py', notes='One node per hole: origin on the surface, outwards is +Z, true size. Same material `bullet` for all.')); json.dump(sorted(d, key=lambda r: r['name']), open(cat, 'w'), indent=1); print('bullet_holes', {p.name: p.tris for p in m}); return m
if __name__ == '__main__': main()
