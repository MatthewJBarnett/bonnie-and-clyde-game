"""Core of the building kit: a numpy geometry builder, the material table, GLB writer and Cycles scenes.
Axes: metres, Z up, x along the wall, y INTO the building (outside face y = 0, seen from -Y).
Vertex colour: R random per part, G cavity (1 open), B grime, A edge wear."""
import bpy, numpy as np, json, os, struct, math, zlib, sys
import kit
HERE = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(kit.ROOT, 'unreal/BonnieClyde/SourceArt/buildings'); TEX = ART + '/textures'
SHOTS = os.path.join(kit.ROOT, 'shots/blender/buildings')
def rng(s): return np.random.default_rng(zlib.crc32(str(s).encode()))
def lin(h): c = np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255; return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
A = np.asarray

# ---------------------------------------------------------------- materials
# tex, metres per tile, and options: palette (list of tint colours, picked per part), tint (colour where the paint mask is), var (lightness spread per part), rough (multiplier), grain
M = {}
def mat(name, tex=None, tile=1., **k): M[name] = dict(tex=tex, tile=tile, **k)
BR = dict(rows=1)
mat('brick_red', 'brick', .8, palette=['a0644e', '945947', 'a46c54', '8a5243', 'aa755d', '985c49', '7d4a3f', 'a2634c', '9c614d', '905745'], group='brick')
mat('brick_brown', 'brick', .8, palette=['8a6652', '785345', '946f59', '6a4c42', '9d7c61', '815b4a', '5e473e', '8c634f'], group='brick')
mat('brick_buff', 'brick', .8, palette=['cdb48c', 'bfa47c', 'd6c29c', 'b2956c', 'c8ad86', 'dac9a6', 'a38760', 'c3aa82'], group='brick')
mat('brick_white', 'paintmetal', .8, tint='ded8c9', var=.05, rough=1.5, group='brick', chip='8a5140')
mat('mortar', 'mortar', .8, var=0., tint_all='d2c4ae'); mat('stone', 'limestone', 1.6, var=.16, tint_all='eadfca'); mat('stone_dark', 'limestone', 1.6, tint_all='7d6a54', var=.1)
mat('fieldstone', 'fieldstone', 1.2, palette=['d9d1c2', 'bdb8ad', 'e0d0b2', 'c6ad8e', 'b0aba3', 'd8ccb6', 'cdbfa6', 'b9a48c'])
mat('terracotta', 'terracotta', 1.2, var=.08); mat('concrete', 'concrete', 2., var=.1)
mat('trim', 'paintwood_new', 1.2, tint='e4dcc8', var=.05, group='paint'); mat('siding', 'paintwood', 1.2, tint='e6e1d2', var=.08, group='paint'); mat('door_paint', 'paintwood_new', 1.2, tint='3d4a3a', var=.05, group='paint')
mat('rawwood', 'rawwood', 1.6, var=.42); mat('darkwood', 'oakfloor', 1.6, tint_all='8a6a55', var=.15, rough=.8); mat('oakfloor', 'oakfloor', 1.6, var=.4)
mat('metal_trim', 'paintmetal', 1.2, tint='b9ae94', var=.04, group='paint'); mat('iron', 'paintmetal', 1.2, tint='23241f', var=.05); mat('galv', 'galv', 1.5, var=.12); mat('rusttin', 'rusttin', 1.5, var=.2)
mat('copper', 'copper', 1.5, var=.08); mat('brass', None, 1., color='9c8452', metal=1., rough=.4); mat('bronze', 'bronze', 1.5, var=.05)
mat('tar', 'tar', 2.5, var=0.); mat('asphalt', 'asphalt', 1., palette=['7d5146', '6e4a42', '8a5e50', '664740', '7a5a4e'], group='shingle'); mat('asphalt_green', 'asphalt', 1., palette=['5f6d5c', '55614f', '6c7a66', '4e594b'], group='shingle')
mat('cedar', 'cedar', 1.2, var=.45); mat('claytile', 'claytile', 1.2, var=.35)
mat('plaster', 'plaster', 2.5, tint='d8ceb4', var=0., group='paint'); mat('stucco', 'stucco', 2.5, tint='dccdaa', var=0., group='paint'); mat('tin_ceiling', 'tinceiling', 1.2, tint='e0d9c6', var=0., group='paint')
mat('wallpaper', 'wallpaper', 1.25, var=0.); mat('marble', 'marble', 2.5, var=.06); mat('wainscot', 'beadboard', 1.28, var=.08); mat('marblefloor', 'marblefloor', 2.4, var=.03); mat('hextile', 'hextile', 1.25, var=0.); mat('lino', 'lino', 1.25, var=0.)
mat('canvas', 'canvas', .8, tint='5b6b4a', var=0., group='paint'); mat('canvas_b', 'canvas', .8, tint='e0d6bd', var=0.); mat('curtain', 'curtain', .6, tint='cbbd9c', var=.1, group='paint', sheen=1)
mat('shade', 'curtain', .6, tint='a98f5f', var=.1, night=.8); mat('window_lit', 'curtain', .6, tint='e8c88c', var=.1, night=4.)
mat('glass', None, 1., color='dfe6e0', rough=.03, glass=1); mat('glass_prism', None, 1., color='cfe0d6', rough=.12, glass=1); mat('mirror_black', None, 1., color='0a0a0a', rough=.08); mat('glass_amber', None, 1., color='d8a24a', rough=.2, glass=1)
mat('porcelain', None, 1., color='e8e4da', rough=.15); mat('rubber', None, 1., color='16150f', rough=.7); mat('rope', None, 1., color='7a6548', rough=.95); mat('dark', None, 1., color='14120f', rough=.95)
mat('bulb', None, 1., color='ffe3b0', rough=.25, night=12., emit='ffb765'); mat('neon_red', None, 1., color='ff6a4a', rough=.2, night=18., emit='ff2a12'); mat('neon_blue', None, 1., color='8ec5ff', rough=.2, night=18., emit='2f7dff'); mat('neon_green', None, 1., color='9affb5', rough=.2, night=16., emit='25ff66'); mat('neon_gold', None, 1., color='ffd08a', rough=.2, night=18., emit='ff9b28')
mat('gilt', None, 1., color='c9a24a', metal=1., rough=.35)
mat('signs', 'signs', 1., atlas=1, var=0., rough=.55); mat('signs2', 'signs2', 1., atlas=1, var=0., rough=.55); mat('wallpaint', 'wallpaint', 1., atlas=1, var=0., decal=1, rough=.9); mat('wallpaint2', 'wallpaint2', 1., atlas=1, var=0., decal=1, rough=.9); mat('decals', 'decals', 1., atlas=1, var=0., decal=1); mat('stained', 'stained', 1., atlas=1, var=0., glass=0, night=1.5)

# ---------------------------------------------------------------- builder
def _boxtpl():
    s = A([(x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)], float); V = []; F = []
    vi = lambda c, a: c * 3 + a; cid = lambda q: int((q[0] + 1) * 2 + (q[1] + 1) + (q[2] + 1) / 2)
    for c in range(8):
        for a in range(3): V.append((c, a))
    P = A([s[c] * [1. if k == a else .8 for k in range(3)] for c, a in V])
    for a in range(3):
        b, d = [(1, 2), (2, 0), (0, 1)][a]
        for sg in (-1, 1):
            q = []
            for u, w in ((-1, -1), (1, -1), (1, 1), (-1, 1)): k = [0, 0, 0]; k[a] = sg; k[b] = u; k[d] = w; q.append(vi(cid(k), a))
            F.append(q)
        for u in (-1, 1):
            for w in (-1, 1): k = [0, 0, 0]; k[b] = u; k[d] = w; k0 = k[:]; k0[a] = -1; k1 = k[:]; k1[a] = 1; F.append([vi(cid(k0), b), vi(cid(k1), b), vi(cid(k1), d), vi(cid(k0), d)])
    for c in range(8): F.append([vi(c, 0), vi(c, 1), vi(c, 2), vi(c, 2)])
    out = []
    for f in F:
        p = P[f]; n = np.cross(p[1] - p[0], p[2] - p[0])
        out.append(f if n @ p.mean(0) > 0 else ([f[0], f[3], f[2], f[1]] if f[2] != f[3] else [f[0], f[2], f[1], f[1]]))
    return s, A(V), A(out)
_S, _BV, _BF = _boxtpl()
def rotz(a): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); return A([[c, -s, 0], [s, c, 0], [0, 0, 1.]])
def rotx(a): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); return A([[1., 0, 0], [0, c, -s], [0, s, c]])
def roty(a): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); return A([[c, 0, s], [0, 1., 0], [-s, 0, c]])

class Piece:
    def __init__(s, name, tags=(), notes=''):
        s.name, s.tags, s.notes = name, list(tags), notes; s.nodes = {}; s.origin = {}; s.sockets = {}; s.cols = []; s.cur = 'body'; s.r = rng(name); s.stack = [(np.eye(3), np.zeros(3))]
    # frames
    def at(s, x=0, y=0, z=0, rot=0, R=None): p = s; Rn = rotz(rot) if R is None else R; R0, t0 = s.stack[-1]; s.stack.append((R0 @ Rn, R0 @ A([x, y, z], float) + t0)); return s
    def __enter__(s): return s
    def __exit__(s, *a): s.stack.pop()
    def node(s, name, x=0, y=0, z=0):
        """Following geometry goes to this node, whose origin is x,y,z (current frame). node('body') goes back."""
        s.cur = name
        if name != 'body': s.origin[name] = s.stack[-1][0] @ A([x, y, z], float) + s.stack[-1][1]
    def socket(s, name, x=0, y=0, z=0, rot=0):
        R, t = s.stack[-1]; p = R @ A([x, y, z], float) + t; s.sockets[name] = [*np.round(p, 4).tolist(), round((rot + math.degrees(math.atan2(R[1, 0], R[0, 0]))) % 360, 2)]
    def ucx(s, x0, x1, y0, y1, z0, z1): R, t = s.stack[-1]; c = A([(x, y, z) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)], float) @ R.T + t; s.cols.append((c.min(0), c.max(0)))
    # raw
    def add(s, V, F, UV, mat, col=None, id=None):
        """V (n,3); F (m,4) ints, last two equal for a triangle; UV (m,4,2) metres/tile units; col (n,4)."""
        V = A(V, 'f8'); F = A(F, 'i8')
        if col is None: col = np.tile(A([.5, 1, 0, 0.]), (len(V), 1)); col[:, 0] = s.r.random() if id is None else id
        R, t = s.stack[-1]; s.nodes.setdefault(s.cur, []).append((V @ R.T + t, F, A(UV, 'f8'), mat, A(col, 'f8')))
    def autouv(s, V, F, mat, off=None, grain=None, R=None):
        """Box projection in metres / tile. grain: axis (0..2) that the texture's u follows."""
        T = M[mat]['tile']; P = A(V)[F]; n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0]); n2 = np.cross(P[:, 2] - P[:, 0], P[:, 3] - P[:, 0]); n = n + n2; a = np.abs(n).argmax(1); uv = np.empty((len(F), 4, 2))
        for ax in range(3):
            k = a == ax; others = [i for i in range(3) if i != ax]; u, v = others
            if ax == 1: u, v = 0, 2
            if ax == 0: u, v = 1, 2
            if ax == 2: u, v = 0, 1
            if grain is not None and v == grain: u, v = v, u
            uv[k, :, 0] = P[k][:, :, u]; uv[k, :, 1] = P[k][:, :, v]
        uv /= T
        if off is not None: uv += off
        return uv
    # boxes
    def boxes(s, c, size, mat, bev=.004, grain=None, ids=None, R=None, grime=0., wear=0., cav=1., jit=0.):
        """Many bevelled boxes. c, size (k,3) centre and full size; grain: 'long' or axis; R optional (k,3,3)."""
        if not len(c): return
        c = np.atleast_2d(A(c, float)); k = len(c); size = np.broadcast_to(np.atleast_2d(A(size, float)), (k, 3)); b = np.minimum(np.broadcast_to(bev, (k,)), size.min(1) * .45)[:, None, None]
        h = size[:, None, :] / 2; sg = _S[_BV[:, 0]][None]; on = (_BV[:, 1][:, None] == np.arange(3)[None])[None]; L = sg * (h - np.where(on, 0, b))      # (k,24,3) local
        if jit: L = L + s.r.normal(0, jit, (k, 24, 3))
        W = (L if R is None else np.einsum('kij,kvj->kvi', np.broadcast_to(R, (k, 3, 3)), L)) + c[:, None]
        F = (_BF[None] + np.arange(k)[:, None, None] * 24).reshape(-1, 4); uv = np.empty((k * len(_BF), 4, 2)); off = s.r.random((k, 2)); ga = size.argmax(1) if grain == 'long' else np.full(k, -1 if grain is None else grain)
        for g in np.unique(ga):
            q = np.nonzero(ga == g)[0]; f = (_BF[None] + np.arange(len(q))[:, None, None] * 24).reshape(-1, 4); u = s.autouv(L[q].reshape(-1, 3), f, mat, grain=None if g < 0 else g).reshape(len(q), -1, 4, 2) + off[q][:, None, None]; uv.reshape(k, -1, 4, 2)[q] = u
        ids = s.r.random(k) if ids is None else np.broadcast_to(ids, (k,)); col = np.empty((k, 24, 4)); col[..., 0] = ids[:, None]; col[..., 1] = np.broadcast_to(cav, (k,))[:, None]; col[..., 2] = np.broadcast_to(grime, (k,))[:, None]; col[..., 3] = np.broadcast_to(wear, (k,))[:, None]
        s.add(W.reshape(-1, 3), F, uv, mat, col.reshape(-1, 4))
    def box(s, x0, x1, y0, y1, z0, z1, mat, bev=.004, **k): s.boxes([[(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2]], [[abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)]], mat, bev, **k)
    def bar(s, p, q, w, d, mat, bev=.003, up=(0, 0, 1), **k):
        """Box of section w (sideways) x d (along up) from p to q."""
        p, q = A(p, float), A(q, float); x = q - p; L = np.linalg.norm(x); x = x / L; u = A(up, float)
        if abs(x @ u) > .99: u = A([0, 1., 0])
        y = np.cross(u, x); y /= np.linalg.norm(y); z = np.cross(x, y); s.boxes([(p + q) / 2], [[L, w, d]], mat, bev, grain=0, R=np.stack([x, y, z], 1)[None], **k)
    # surfaces
    def grid(s, P, mat, uv=None, col=None, flip=False, id=None, closed=False, grain=None, uvoff=None, back=False):
        """P (nu, nv, 3) smooth sheet. Normal is d/du x d/dv."""
        P = A(P, float); nu, nv = P.shape[:2]; i = np.arange(nu * nv).reshape(nu, nv); F = np.stack([i[:-1, :-1], i[1:, :-1], i[1:, 1:], i[:-1, 1:]], -1).reshape(-1, 4); V = P.reshape(-1, 3)
        if uv is None:
            T = M[mat]['tile']; du = np.zeros((nu, nv)); du[1:] = np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=2).mean(1))[:, None]; dv = np.zeros((nu, nv)); dv[:, 1:] = np.cumsum(np.linalg.norm(np.diff(P, axis=1), axis=2).mean(0))[None]; uv = np.stack([du, dv] if grain != 1 else [dv, du], -1) / T + (s.r.random(2) if uvoff is None else uvoff)
        U = A(uv).reshape(-1, 2)[F]
        if flip: F = F[:, ::-1]; U = U[:, ::-1]
        if col is not None: col = np.broadcast_to(col, (nu, nv, 4)).reshape(-1, 4)
        s.add(V, F, U, mat, col, id)
        if back: s.add(V, F[:, ::-1], U[:, ::-1], mat, col, id)
    def poly(s, pts, mat, uv=None, id=None, grain=None, col=None):
        """Flat polygon (convex or star from its centre), counter-clockwise seen from outside."""
        P = A(pts, float); n = len(P)
        if n == 4: F = [[0, 1, 2, 3]]
        elif n == 3: F = [[0, 1, 2, 2]]
        else: P = np.vstack([P, P.mean(0)]); F = [[i, (i + 1) % n, n, n] for i in range(n)]
        F = A(F); s.add(P, F, s.autouv(P, F, mat, grain=grain) if uv is None else A(uv)[F] if len(uv) == len(P) else uv, mat, col, id)
    @staticmethod
    def _split(prof, closed, ang=32):
        """Duplicates profile points at sharp corners. Returns points, segment index pairs."""
        p = A(prof, float); n = len(p); keep = []; segs = []; m = n if closed else n - 1; d = [(p[(i + 1) % n] - p[i]) for i in range(m)]; d = [q / (np.linalg.norm(q) + 1e-12) for q in d]; out = []; 
        idx_in, idx_out = {}, {}
        for i in range(n):
            a = d[i - 1] if (i > 0 or closed) else None; b = d[i] if i < m else None; sharp = a is not None and b is not None and a @ b < math.cos(math.radians(ang)); out.append(p[i]); idx_in[i] = idx_out[i] = len(out) - 1
            if sharp: out.append(p[i]); idx_out[i] = len(out) - 1
        return A(out), [(idx_out[i], idx_in[(i + 1) % n]) for i in range(m)]
    def sweep(s, path, prof, mat, closed=False, pclosed=True, caps=True, up=None, id=None, grime=0., wear=0., grain=0, cav=1., ang=32):
        """Moves a profile [(a,b)] along a path with mitred corners. a = sideways, b = along `up` (default z). Profile counter-clockwise seen looking back along the path."""
        if pclosed and _area(A(prof, float)) < 0: prof = list(prof)[::-1]
        P = A(path, float); n = len(P); q, segs = s._split(prof, pclosed, ang); U = A((0, 0, 1.) if up is None else up, float); T = np.empty_like(P)
        d = np.diff(np.vstack([P, P[:1]]) if closed else P, axis=0); d /= np.linalg.norm(d, axis=1)[:, None] + 1e-12; rings = []; dist = 0; L = [0.]
        for i in range(1, n + (1 if closed else 0)): L.append(L[-1] + np.linalg.norm(P[i % n] - P[i - 1]))
        for i in range(n + (1 if closed else 0)):
            j = i % n; a = d[(j - 1) % n] if (closed or j > 0) else d[0]; b = d[j] if (closed or j < n - 1) else d[-1]; sa = np.cross(U, a); sa /= np.linalg.norm(sa); sb = np.cross(U, b); sb /= np.linalg.norm(sb); m = sa + sb; m /= np.linalg.norm(m); m = m / max(.2, m @ sa); rings.append(P[j] + q[:, :1] * m + q[:, 1:] * U)
        G = A(rings); k = len(q); pl = np.zeros(k); acc = 0
        for a, b in segs: pl[a] = acc; acc += np.linalg.norm(q[a] - q[b]); pl[b] = acc if b > a else pl[b]
        # sharp path corners get their own vertices
        sharp = [i for i in range(1, len(G) - 1) if d[i - 1] @ d[i % len(d)] < math.cos(math.radians(ang))]; order = []; brk = []
        for i in range(len(G)):
            order.append(i)
            if i in sharp: brk.append(len(order) - 1); order.append(i)
        G2 = G[order]; Lo = A(L)[order]; F = []; Tl = M[mat]['tile']; uv = []; off = s.r.random(2)
        for i in range(len(order) - 1):
            if i in brk: continue
            for a, b in segs:
                F.append([i * k + a, i * k + b, (i + 1) * k + b, (i + 1) * k + a]); va, vb = pl[a], (pl[b] if b > a else acc); c = [(Lo[i], va), (Lo[i], vb), (Lo[i + 1], vb), (Lo[i + 1], va)]; uv.append(c if grain == 0 else [(y, x) for x, y in c])
        F = A(F); uv = A(uv) / Tl + off; V = G2.reshape(-1, 3); col = np.tile(A([s.r.random() if id is None else id, cav, grime, wear], float), (len(V), 1)); s.add(V, F, uv, mat, col)
        if caps and pclosed and not closed:
            pr = A(prof, float); area = np.sum(pr[:, 0] * np.roll(pr[:, 1], -1) - np.roll(pr[:, 0], -1) * pr[:, 1])
            for e, i in ((0, 0), (1, n - 1)):
                a = d[0] if e == 0 else d[-1]; sa = np.cross(U, a); sa /= np.linalg.norm(sa); pts = P[i] + pr[:, :1] * sa + pr[:, 1:] * U; s._cap(pts, -a if e == 0 else a, mat, col[0])
    def _cap(s, pts, nrm, mat, c):
        from mathutils.geometry import tessellate_polygon
        from mathutils import Vector
        t = A(tessellate_polygon([[Vector(p) for p in pts]]), 'i8')
        if not len(t): return
        n = np.cross(pts[t[:, 1]] - pts[t[:, 0]], pts[t[:, 2]] - pts[t[:, 0]]); fl = n @ nrm < 0; t[fl] = t[fl][:, ::-1]; F = np.c_[t, t[:, 2]]; s.add(pts, F, s.autouv(pts, F, mat), mat, np.tile(c, (len(pts), 1)))
    def mould(s, x0, x1, prof, mat, y=0., z=0., caps=True, **k):
        """Straight moulding along x. prof [(out, up)]: out = distance in FRONT of the wall plane y."""
        pr = A(prof, float); s.sweep([(x0, y, z), (x1, y, z)], np.c_[-pr[:, 0], pr[:, 1]][::(1 if _area(np.c_[-pr[:, 0], pr[:, 1]]) > 0 else -1)], mat, caps=caps, **k)
    def tube(s, path, r, mat, seg=10, caps=True, id=None, grime=0.):
        P = A(path, float); n = len(P); d = np.gradient(P, axis=0); d /= np.linalg.norm(d, axis=1)[:, None] + 1e-12; ref = A([0, 0, 1.]) if abs(d[0][2]) < .9 else A([1., 0, 0]); u = np.cross(ref, d[0]); u /= np.linalg.norm(u); rings = []; r = np.broadcast_to(r, (n,)); a = np.linspace(0, 2 * np.pi, seg + 1)
        for i in range(n): u = u - d[i] * (u @ d[i]); u /= np.linalg.norm(u); w = np.cross(d[i], u); rings.append(P[i] + r[i] * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * w))
        c = A([s.r.random() if id is None else id, 1, grime, 0.]); s.grid(np.stack(rings, 1), mat, col=c, grain=1)
        if caps:
            for i, e in ((0, -1), (n - 1, 1)): p = rings[i][:-1]; s.poly(p if e > 0 else p[::-1], mat, col=np.tile(c, (len(p) + 1, 1)))
    def lathe(s, prof, mat, x=0, y=0, z=0, seg=32, id=None, fn=None, arc=360, a0=0, grime=0.):
        """prof [(r, z)] from the bottom up. fn(angle, t) multiplies the radius (flutes)."""
        q, segs = s._split(prof, False); a = np.linspace(0, math.radians(arc), seg + 1) + math.radians(a0); c = A([s.r.random() if id is None else id, 1, grime, 0.]); runs = []; cur = [segs[0][0]]
        for u, w in segs:
            if u != cur[-1]: runs.append(cur); cur = [u]
            cur.append(w)
        runs.append(cur)
        for run in runs:
            p = q[run]; t = np.linspace(0, 1, len(p)); R = p[:, 0][None, :] * (np.ones((len(a), len(p))) if fn is None else fn(a[:, None], p[:, 1][None, :])); s.grid(np.stack([x + R * np.cos(a)[:, None], y + R * np.sin(a)[:, None], np.broadcast_to(z + p[:, 1][None], R.shape)], -1), mat, col=c, grain=None)
    def disc(s, x, y, z, r, mat, seg=32, ax=2, up=1): a = np.linspace(0, 2 * np.pi, seg, endpoint=False) * up; c, w = np.cos(a) * r, np.sin(a) * r; o = np.zeros(seg); P = {2: [x + c, y + w, z + o], 1: [x + c, y + o, z - w], 0: [x + o, y + c, z + w]}[ax]; s.poly(np.stack(P, 1), mat)
    def dome(s, x, y, z, r, mat, seg=12, h=None, ax=2, full=False): 
        t = np.linspace(-np.pi / 2 if full else 0, np.pi / 2, 7 if not full else 12); s.lathe([(max(r * math.cos(k), 1e-4), (h or r) * math.sin(k)) for k in t], mat, x, y, z, seg)
    def bolts(s, pts, mat='iron', r=.011, h=.007, out=(0, -1, 0)):
        """Small round heads on a wall."""
        o = A(out, float); u = np.cross(o, [0, 0, 1.]) if abs(o[2]) < .9 else A([1., 0, 0]); u /= np.linalg.norm(u); w = np.cross(o, u); a = np.linspace(0, 2 * np.pi, 9)
        if not len(pts): return
        for p in np.atleast_2d(A(pts, float)): s.grid(np.stack([p + (np.cos(a)[:, None] * u + np.sin(a)[:, None] * w) * r * k + o * h * q for k, q in ((1, 0), (.85, .6), (.45, .95), (.02, 1.))], 1), mat)
    # -------------------------------------------- output
    def mesh_arrays(s, node):
        """Per material: positions, normals, uvs, colours, triangles."""
        by = {}
        for V, F, UV, m, C in s.nodes.get(node, []): by.setdefault(m, []).append((V, F, UV, C))
        o = s.origin.get(node, np.zeros(3)); out = {}
        for m, L in by.items():
            Vs, Fs, Us, Cs, b = [], [], [], [], 0
            for V, F, UV, C in L: Vs.append(V); Fs.append(F + b); Us.append(UV); Cs.append(C); b += len(V)
            V, F, U, C = np.concatenate(Vs), np.concatenate(Fs), np.concatenate(Us), np.concatenate(Cs); n = np.cross(V[F[:, 2]] - V[F[:, 0]], V[F[:, 3]] - V[F[:, 1]]) / 2; tri = F[:, 2] == F[:, 3]; n[tri] = np.cross(V[F[tri, 1]] - V[F[tri, 0]], V[F[tri, 2]] - V[F[tri, 0]]) / 2
            N = np.zeros_like(V)
            for k in range(4): w = np.where(tri & (k == 3), 0, 1)[:, None]
            for ax in range(3):
                for k in range(4): N[:, ax] += np.bincount(F[:, k], n[:, ax] * (~tri | (k < 3)), len(V))
            N /= np.linalg.norm(N, axis=1)[:, None] + 1e-20
            vi = F.ravel(); key = np.empty(len(vi), [('v', 'i4'), ('a', 'f4'), ('b', 'f4')]); key['v'] = vi; key['a'] = U[..., 0].ravel(); key['b'] = U[..., 1].ravel(); _, first, inv = np.unique(key, return_index=True, return_inverse=True); inv = inv.reshape(-1, 4); T = np.concatenate([inv[:, :3], inv[~tri][:, [0, 2, 3]]])
            P = (V[vi] - o)[first]; ok = (T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2]); out[m] = (P, N[vi][first], U.reshape(-1, 2)[first], np.clip(C[vi][first], 0, 1), T[ok])
        return out
    def tris(s): return int(sum(np.where(F[:, 2] == F[:, 3], 1, 2).sum() for n in s.nodes.values() for _, F, _, _, _ in n))
    def bounds(s): P = np.concatenate([V for n in s.nodes.values() for V, *_ in n]); return P.min(0), P.max(0)
def _area(p): return float(np.sum(p[:, 0] * np.roll(p[:, 1], -1) - np.roll(p[:, 0], -1) * p[:, 1]))

AVG = {}
def avg_color(m):
    d = M[m]
    if d['tex'] is None or not texfile(d['tex'], 'BC'): return lin(d.get('color', '9a8f7c')).tolist()
    if m not in AVG:
        from PIL import Image
        f = texfile(d['tex'], 'BC'); c = (np.asarray(Image.open(f).convert('RGB').resize((64, 64)), float) / 255) ** 2.2; c = c.mean((0, 1)); t = d.get('tint') or d.get('tint_all'); c = c * (lin(t) if t else 1) * (np.mean([lin(p) for p in d['palette']], 0) if 'palette' in d else 1); AVG[m] = np.round(c, 4).tolist()
    return AVG[m]
def texfile(t, suf): return next((f'{TEX}/T_{t}_{suf}{e}' for e in ('.png', '.jpg') if os.path.exists(f'{TEX}/T_{t}_{suf}{e}')), None)
def write_glb(p, path):
    """GLB without images: material names are the slots of materials.json."""
    buf = bytearray(); acc = []; views = []; meshes = []; nodes = []; mats = []; idx = {}
    def put(a, comp, typ, target, mm=False, norm=False):
        while len(buf) % 4: buf.append(0)
        b = a.tobytes(); views.append(dict(buffer=0, byteOffset=len(buf), byteLength=len(b), target=target)); buf.extend(b); d = dict(bufferView=len(views) - 1, componentType=comp, count=len(a), type=typ)
        if mm: d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
        if norm: d['normalized'] = True
        acc.append(d); return len(acc) - 1
    Y = lambda v: np.stack([v[..., 0], v[..., 2], -v[..., 1]], -1).astype('<f4')
    for node in s_order(p):
        prims = []
        for m, (V, N, U, C, T) in p.mesh_arrays(node).items():
            if m not in idx: idx[m] = len(mats); mats.append(m)
            u = np.stack([U[:, 0], 1 - U[:, 1]], -1).astype('<f4'); prims.append(dict(attributes=dict(POSITION=put(Y(V), 5126, 'VEC3', 34962, True), NORMAL=put(Y(N), 5126, 'VEC3', 34962), TEXCOORD_0=put(u, 5126, 'VEC2', 34962), COLOR_0=put((C * 255 + .5).astype('u1'), 5121, 'VEC4', 34962, norm=True)), indices=put(T.astype('<u4').ravel(), 5125, 'SCALAR', 34963), material=idx[m]))
        if prims: nm = p.name if node == 'body' else node; meshes.append(dict(name=nm, primitives=prims)); d = dict(name=nm, mesh=len(meshes) - 1); o = p.origin.get(node); nodes.append(d if o is None else {**d, 'translation': Y(o).tolist()})
    for k, (lo, hi) in enumerate(p.cols):
        V = A([(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]); T = A([[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1], [2, 3, 7], [2, 7, 6], [0, 2, 6], [0, 6, 4], [1, 5, 7], [1, 7, 3]]); nm = f'UCX_{p.name}_{k + 1:02d}'; meshes.append(dict(name=nm, primitives=[dict(attributes=dict(POSITION=put(Y(V), 5126, 'VEC3', 34962, True)), indices=put(T.astype('<u4').ravel(), 5125, 'SCALAR', 34963))])); nodes.append(dict(name=nm, mesh=len(meshes) - 1))
    for n, (x, y, z, r) in p.sockets.items(): a = math.radians(r) / 2; nodes.append(dict(name='SOCKET_' + n, translation=[x, z, -y], rotation=[0, math.sin(a), 0, math.cos(a)]))
    def md(m): d = M[m]; o = dict(name=m, pbrMetallicRoughness=dict(baseColorFactor=[*avg_color(m), 1 if not d.get('glass') else .35], metallicFactor=d.get('metal', 0.), roughnessFactor=min(1, d.get('rough', .8)))); return {**o, 'alphaMode': 'BLEND'} if d.get('glass') or d.get('decal') else o
    js = dict(asset=dict(version='2.0', generator='bonnie-clyde building kit'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=meshes, materials=[md(m) for m in mats], accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(buf))]); j = json.dumps(js, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); buf += b'\0' * (-len(buf) % 4)
    os.makedirs(os.path.dirname(path), exist_ok=True); open(path, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(j) + len(buf)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(buf), 0x004E4942) + bytes(buf))
def s_order(p): return ['body'] + [n for n in p.nodes if n != 'body']

# ---------------------------------------------------------------- registry
REG = {}; META = {}
def piece(name, *tags, notes='', meta=None, **kw):
    """Registers a builder. Several names with arguments: piece('a', ...)(f) or loops."""
    def d(f): REG[name] = (f, list(tags), notes, kw); META[name] = meta or {}; return f
    return d
_C = {}
def get(name):
    if name not in _C: f, tags, notes, kw = REG[name]; p = Piece(name, tags, notes); f(p, **kw); _C[name] = p
    return _C[name]
