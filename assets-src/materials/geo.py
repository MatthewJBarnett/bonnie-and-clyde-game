"""Models one tile of a surface as real geometry and records it from straight above: /opt/blender/bin/python assets-src/materials/geo.py <res> <name>...
Each builder in geo_build.py fills the tile [0,W]x[0,W] metres (seen from +Z, image up = +Y); anything that crosses an edge is repeated on the other side.
Result: .tmp/matgeo/<name>_<res>.npz with z, normal, loc (position inside its own piece, metres), rid (random per piece), part (what it is), obj.
The recorder is a small depth-buffer renderer (raster.cpp), so this needs no turn in the Blender queue. To look at a tile in Blender:
tools/blender.sh assets-src/materials/geo.py --blend <name>   writes .tmp/matgeo/<name>.blend"""
import numpy as np, os, sys, time, zlib, ctypes, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
OUT = os.path.join(ROOT, '.tmp', 'matgeo'); os.makedirs(OUT, exist_ok=True)
SCENE = []      # [mesh, matrices (count, 12), tones (count,)]

def rng(s): return np.random.default_rng(zlib.crc32(str(s).encode()))
ONE = np.array([[1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0]], 'f4')
def mesh(name, v, f, loc=None, ids=None, link=True, smooth=True):
    """v (n,3), f (m,3|4) numpy arrays; loc (n,3), ids (n,2): piece random, part number."""
    v = np.ascontiguousarray(v, 'f4'); f = np.asarray(f, 'i4'); f = np.ascontiguousarray(f if f.shape[1] == 3 else np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]])); a = np.zeros((len(v), 4), 'f4'); a[:, :2] = (v if loc is None else np.asarray(loc))[:, :2]
    if ids is not None: a[:, 2:] = ids
    m = dict(name=name, v=v, f=f, a=a, r=float(np.linalg.norm(v, axis=1).max()))
    if link: SCENE.append([m, ONE, np.ones(1, 'f4')])
    return m

def grid_faces(nu, nv):
    i = np.arange((nu - 1) * (nv - 1)).reshape(nv - 1, nu - 1); a = i + np.arange(nv - 1)[:, None]; return np.stack([a, a + 1, a + nu + 1, a + nu], -1).reshape(-1, 4)

def noise2(s, n=1024, beta=1.8, lo=1, hi=None, ax=1., ay=1.):
    """Periodic noise picture, std 1."""
    hi = hi or n // 2; k = np.fft.fftfreq(n) * n; r = np.hypot(k[None] / ax, k[:, None] / ay); f = np.fft.fft2(rng(s).standard_normal((n, n)))
    a = np.where((r >= lo) & (r <= hi), np.maximum(r, 1) ** -beta, 0); o = np.fft.ifft2(f * a).real; return (o / o.std()).astype('f4')

def samp(img, u, v):
    """Reads a periodic picture at u, v in tiles (1 = whole picture), smooth."""
    n = img.shape[0]; x = np.mod(u, 1) * n; y = np.mod(v, 1) * n; i = np.floor(x).astype('i4'); j = np.floor(y).astype('i4'); fx = x - i; fy = y - j; i1 = (i + 1) % n; j1 = (j + 1) % n; i %= n; j %= n
    return (img[j, i] * (1 - fx) + img[j, i1] * fx) * (1 - fy) + (img[j1, i] * (1 - fx) + img[j1, i1] * fx) * fy

def ground(W, n, fn, part=0, name='ground', margin=.06):
    """Displaced sheet that covers the tile. fn(u,v) -> height in metres, u v in tiles."""
    t = np.linspace(-margin, 1 + margin, n); u, v = np.meshgrid(t, t); z = fn(u, v); P = np.stack([u * W, v * W, z], -1).reshape(-1, 3)
    return mesh(name, P, grid_faces(n, n), ids=np.array([[0, part]]))

def pieces(W, items, nu, nv, fn, part=1, name='pieces', skirt=.02):
    """Many rectangular pieces as one mesh. items: rows (cx, cy, w, h, angle). fn(a, b, w, h, i) gets coordinates in metres from the piece centre, arrays shaped
    (count, nv, nu), and returns (dx, dy, z). Points bunch towards the edges, where the shape matters. Repeats pieces over tile edges."""
    it = np.asarray(items, 'f8'); r = rng(name).random(len(it)); full = []
    R = np.hypot(it[:, 2], it[:, 3]) / 2 if np.any(it[:, 4]) else None
    for ox in (-1, 0, 1):
        for oy in (-1, 0, 1):
            cx = it[:, 0] + ox * W; cy = it[:, 1] + oy * W; rx = it[:, 2] / 2 if R is None else R; ry = it[:, 3] / 2 if R is None else R
            ok = np.nonzero((cx + rx > -.02) & (cx - rx < W + .02) & (cy + ry > -.02) & (cy - ry < W + .02))[0]
            full += [(k, ox * W, oy * W) for k in ok]
    k = np.array([f[0] for f in full]); off = np.array([[f[1], f[2]] for f in full])
    def spread(n): t = np.linspace(-1, 1, n - 2); t = np.sign(t) * (1 - (1 - np.abs(t)) ** 1.6); return np.r_[-1, t, 1]
    tu = spread(nu); tv = spread(nv); w = it[k, 2][:, None, None]; h = it[k, 3][:, None, None]; a = tu[None, None, :] * w / 2; b = tv[None, :, None] * h / 2
    a = np.broadcast_to(a, (len(k), nv, nu)).copy(); b = np.broadcast_to(b, (len(k), nv, nu)).copy(); dx, dy, z = fn(a, b, w, h, k); z = np.broadcast_to(z, a.shape).copy()
    z[:, 0, :] -= skirt; z[:, -1, :] -= skirt; z[:, :, 0] -= skirt; z[:, :, -1] -= skirt
    X = a + dx; Y = b + dy; an = it[k, 4][:, None, None]; c, s = np.cos(an), np.sin(an); PX = X * c - Y * s + (it[k, 0] + off[:, 0])[:, None, None]; PY = X * s + Y * c + (it[k, 1] + off[:, 1])[:, None, None]
    P = np.stack([PX, PY, z], -1).reshape(-1, 3); L = np.stack([a, b, np.broadcast_to(np.float64(0), a.shape)], -1).reshape(-1, 3)
    f = grid_faces(nu, nv); F = (f[None] + (np.arange(len(k)) * nu * nv)[:, None, None]).reshape(-1, 4)
    ids = np.stack([np.repeat(r[k], nu * nv), np.full(len(k) * nu * nv, part, 'f8')], -1); return mesh(name, P, F, L, ids)

def tubes(W, paths, rad, sides=8, part=2, name='tubes', flat=1., taper=None):
    """Swept round strands: paths (count, points, 3), rad scalar or (count,) or (count, points). loc = (along, around 0..1, 0)."""
    P = np.asarray(paths, 'f8'); n, m, _ = P.shape; T = np.gradient(P, axis=1); T /= np.linalg.norm(T, axis=-1, keepdims=True) + 1e-12
    up = np.zeros_like(T); up[..., 2] = 1; S = np.cross(T, up); S /= np.linalg.norm(S, axis=-1, keepdims=True) + 1e-9; U = np.cross(S, T)
    r = np.asarray(rad, 'f8'); r = r.reshape(r.shape + (1,) * (2 - r.ndim)) if r.ndim else r; r = np.broadcast_to(r, (n, m)).copy()
    if taper is not None: r = r * taper[None]
    th = np.linspace(0, 2 * np.pi, sides, endpoint=False); V = P[:, :, None] + S[:, :, None] * (r[..., None] * np.cos(th))[..., None] + U[:, :, None] * (r[..., None] * np.sin(th) * flat)[..., None]
    ln = np.concatenate([np.zeros((n, 1)), np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=-1), 1)], 1); L = np.zeros(V.shape); L[..., 0] = ln[..., None]; L[..., 1] = np.abs(((th / (2 * np.pi) + .25) % 1) * 2 - 1)[None, None]
    i = np.arange(m - 1)[:, None] * sides + np.arange(sides)[None]; j = np.arange(m - 1)[:, None] * sides + (np.arange(sides)[None] + 1) % sides; f = np.stack([i, j, j + sides, i + sides], -1).reshape(-1, 4)
    F = (f[None] + (np.arange(n) * m * sides)[:, None, None]).reshape(-1, 4); ids = np.stack([np.repeat(rng(name).random(n), m * sides), np.full(n * m * sides, part, 'f8')], -1); return mesh(name, V.reshape(-1, 3), F, L.reshape(-1, 3), ids)

def scatter(W, protos, pts, name='sc'):
    """Instances prototype meshes. pts: rows (x, y, z, scale, rx, ry, rz, proto, tone 0..1). Repeats over tile edges."""
    q = np.asarray(pts, 'f8'); K = q[:, 7].astype(int); c, sn = np.cos(q[:, 4:7]), np.sin(q[:, 4:7]); o = np.zeros(len(q)); e = o + 1; m3 = lambda *r: np.stack(r, -1).reshape(-1, 3, 3)
    Rx = m3(e, o, o, o, c[:, 0], -sn[:, 0], o, sn[:, 0], c[:, 0]); Ry = m3(c[:, 1], o, sn[:, 1], o, e, o, -sn[:, 1], o, c[:, 1]); Rz = m3(c[:, 2], -sn[:, 2], o, sn[:, 2], c[:, 2], o, o, o, e); M = (Rz @ Ry @ Rx) * q[:, 3, None, None]; tot = 0
    for k, p in enumerate(protos):
        s = np.nonzero(K == k)[0]; R = p['r'] * q[s, 3]; A = []
        for ox in (-W, 0, W):
            for oy in (-W, 0, W): x, y = q[s, 0] + ox, q[s, 1] + oy; w = (x + R > 0) & (x - R < W) & (y + R > 0) & (y - R < W); A.append((s[w], x[w], y[w]))
        j = np.concatenate([a[0] for a in A]); X = np.concatenate([a[1] for a in A]); Y = np.concatenate([a[2] for a in A])
        if len(j): SCENE.append([p, np.concatenate([M[j].reshape(-1, 9), X[:, None], Y[:, None], q[j, 2:3]], 1).astype('f4'), q[j, 8].astype('f4')]); tot += len(j)
    print('  instances', tot, flush=True)

_ico = {}
def icosphere(sub):
    if sub not in _ico:
        g = (1 + 5 ** .5) / 2; v = [np.array(p, 'f8') / np.hypot(1, g) for p in ((-1, g, 0), (1, g, 0), (-1, -g, 0), (1, -g, 0), (0, -1, g), (0, 1, g), (0, -1, -g), (0, 1, -g), (g, 0, -1), (g, 0, 1), (-g, 0, -1), (-g, 0, 1))]
        f = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
        for _ in range(sub):
            mid = {}; n = []
            def half(a, b):
                k = (min(a, b), max(a, b))
                if k not in mid: p = v[a] + v[b]; v.append(p / np.linalg.norm(p)); mid[k] = len(v) - 1
                return mid[k]
            for a, b, c in f: x, y, z = half(a, b), half(b, c), half(c, a); n += [(a, x, z), (b, y, x), (c, z, y), (x, y, z)]
            f = n
        _ico[sub] = np.array(v), np.array(f)
    return _ico[sub]
def stone(name, s, sub=4, flat=.7, rough=.22, facets=9, part=1):
    """An angular broken stone: a ball cut by random planes, then roughened. Radius about 1."""
    r = rng(s); v, f = icosphere(sub)
    d = v / np.linalg.norm(v, axis=1, keepdims=True); R = np.ones(len(d)) * 1.0
    for _ in range(facets):
        n = r.standard_normal(3); n /= np.linalg.norm(n); h = r.uniform(.55, .92); c = d @ n; R = np.minimum(R, np.where(c > .05, h / np.maximum(c, .05), 9))
    K = r.standard_normal((14, 3)) * np.geomspace(2, 14, 14)[:, None]; ph = r.uniform(0, 6.28, 14); R = R * (1 + rough * sum(np.sin(d @ K[i] + ph[i]) / (i + 3) for i in range(14)))
    v = d * R[:, None] * np.array([1, r.uniform(.65, .95), flat]); return mesh(name, v, f, ids=np.array([[r.random(), part]]), link=False)

def lib():
    c = os.path.join(HERE, 'raster.cpp'); so = os.path.join(ROOT, '.tmp', 'raster.so')
    if not os.path.exists(so) or os.path.getmtime(so) < os.path.getmtime(c): subprocess.run([os.environ.get('CXX', 'c++'), '-O3', '-march=native', '-ffast-math', '-shared', '-fPIC', '-o', so, c], check=True)
    return ctypes.CDLL(so)
def P(a): return a.ctypes.data_as(ctypes.c_void_p)
def record(name, W, N):
    L = lib(); t = time.time(); I = ctypes.c_int; F = ctypes.c_float; K = N * N; nt = 0; first = 0; todo = []
    for m, M, tone in SCENE:
        if 'n' not in m: m['n'] = np.empty_like(m['v']); L.normals(P(m['v']), I(len(m['v'])), P(m['f']), I(len(m['f'])), P(m['n']))
        todo.append((m, np.ascontiguousarray(M), tone, first)); first += len(M); nt += len(M) * len(m['f'])
    z, own, tri, bu, bv = np.empty(K, 'f4'), np.empty(K, 'i4'), np.empty(K, 'i4'), np.empty(K, 'f4'), np.empty(K, 'f4'); Z = np.zeros(K, 'f4'); Nn = np.zeros((K, 3), 'f4'); A = np.zeros((K, 4), 'f4')
    for k, (ox, oy) in enumerate(((.5, .5), (.375, .125), (.875, .375), (.125, .625), (.625, .875))):      # the middle decides what a pixel is; four others smooth height and normal
        z[:] = -1e9; own[:] = -1
        for m, M, tone, f0 in todo: L.draw(P(m['v']), I(len(m['v'])), P(m['f']), I(len(m['f'])), P(M), I(len(M)), I(f0), F(W), I(N), F(ox), F(oy), P(z), P(own), P(tri), P(bu), P(bv))
        assert (own >= 0).mean() > .9999, f'{(own < 0).sum()} open pixels'; z[own < 0] = 0
        for m, M, tone, f0 in todo:
            a = (P(m['f']), P(M), I(len(M)), I(f0), ctypes.c_size_t(K), P(own), P(tri), P(bu), P(bv))
            if k: L.fetch(P(m['n']), I(3), *a, I(1), P(Nn), I(1))
            else: L.fetch(P(m['a']), I(4), *a, I(0), P(A), I(0))
        if k: Z += z * .25
        else: obj = np.concatenate([q[2] for q in todo])[np.maximum(own, 0)]
    Nn /= np.linalg.norm(Nn, axis=1, keepdims=True) + 1e-9; q = lambda a, t='f4': a.reshape(N, N).astype(t)
    np.savez(os.path.join(OUT, f'{name}_{N}.npz'), W=W, z=q(Z), nx=q(Nn[:, 0], 'f2'), ny=q(Nn[:, 1], 'f2'), nz=q(Nn[:, 2], 'f2'), lx=q(A[:, 0]), ly=q(A[:, 1]), rid=q(A[:, 2], 'f2'), part=q(A[:, 3], 'f2'), obj=q(obj, 'f2')); print('GEO', name, N, f'{nt:,} tris {time.time() - t:.0f}s', flush=True)
def blend(name):
    import bpy; sys.path.insert(0, os.path.join(HERE, '..', 'lib')); import kit; from mathutils import Matrix; kit.reset()
    for m, M, tone in SCENE:
        me = bpy.data.meshes.new(m['name']); me.vertices.add(len(m['v'])); me.vertices.foreach_set('co', m['v'].ravel()); me.loops.add(m['f'].size); me.loops.foreach_set('vertex_index', m['f'].ravel()); me.polygons.add(len(m['f'])); me.polygons.foreach_set('loop_start', np.arange(len(m['f']), dtype='i4') * 3); me.update(calc_edges=True); me.shade_smooth()
        for q in M: o = bpy.data.objects.new(m['name'], me); r = q[:9].reshape(3, 3); o.matrix_world = Matrix([(*r[0], q[9]), (*r[1], q[10]), (*r[2], q[11]), (0, 0, 0, 1)]); bpy.context.scene.collection.objects.link(o)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, name + '.blend'))

if __name__ == '__main__':
    import geo_build, geo; a = sys.argv[1:]
    for n in a[1:]:
        if a[0] != '--blend' and os.path.exists(os.path.join(OUT, f'{n}_{a[0]}.npz')): continue
        try: geo.SCENE.clear(); W = getattr(geo_build, n)(); geo.blend(n) if a[0] == '--blend' else geo.record(n, W, int(a[0]))
        except Exception: import traceback; print('FAILED', n); traceback.print_exc()
