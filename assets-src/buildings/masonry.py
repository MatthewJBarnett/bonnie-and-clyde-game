"""Brick, stone and rubble walls made of single stones, with openings."""
import numpy as np, math
from bk import Piece, rng, A, M
C_, U_ = 1 / 15, 2.5 / 12          # brick course and module
def _front(nu, nv):
    """Topology of one stone: front grid, a rounded arris ring, sides going back."""
    i = np.arange(nu * nv).reshape(nv, nu); F = [[i[a, b], i[a, b + 1], i[a + 1, b + 1], i[a + 1, b]] for a in range(nv - 1) for b in range(nu - 1)]
    per = [i[0, b] for b in range(nu)] + [i[a, nu - 1] for a in range(1, nv)] + [i[nv - 1, b] for b in range(nu - 2, -1, -1)] + [i[a, 0] for a in range(nv - 2, 0, -1)]; n = len(per); o = nu * nv
    for k in range(n): j = (k + 1) % n; F.append([o + k, o + j, per[j], per[k]]); F.append([o + n + k, o + n + j, o + j, o + k])
    return A(F), A(per), n
def stones(p, rects, mat, depth=.02, out=0., nu=4, nv=3, arris=.004, rough=.0012, tilt=.004, chip=.35, z0=0, back=None, grime=None, ids=None, pillow=0., cav=1., M_=None, proud=None):
    """rects (k,4) x0,x1,z0,z1 -> stones whose faces lie near y = -out. M_ optional (k,3,4) maps x,y,z of each stone to the wall (arches)."""
    r = A(rects, float).reshape(-1, 4); k = len(r)
    if not k: return
    q = p.r; F, per, n = _front(nu, nv); w = r[:, 1] - r[:, 0]; h = r[:, 3] - r[:, 2]; ar = np.minimum(arris * (.7 + .9 * q.random(k)), np.minimum(w, h) * .3)
    tu = np.linspace(0, 1, nu); tv = np.linspace(0, 1, nv); gx = r[:, :1] + ar[:, None] + tu[None] * (w - 2 * ar)[:, None]; gz = r[:, 2:3] + ar[:, None] + tv[None] * (h - 2 * ar)[:, None]
    X = np.repeat(gx[:, None, :], nv, 1).reshape(k, -1); Z = np.repeat(gz[:, :, None], nu, 2).reshape(k, -1); u = X - (r[:, 0] + w / 2)[:, None]; v = Z - (r[:, 2] + h / 2)[:, None]
    pr = q.normal(0, tilt, k) * .5 if proud is None else proud; Y = -out - pr[:, None] + u * (q.normal(0, tilt, k) / np.maximum(w, .05))[:, None] + v * (q.normal(0, tilt, k) / np.maximum(h, .05))[:, None] + q.normal(0, rough, (k, nu * nv)); Y = np.minimum(Y, -out + .0035)
    if pillow: Y -= pillow * ((1 - (2 * u / w[:, None]) ** 2) * (1 - (2 * v / h[:, None]) ** 2)) * (.6 + .8 * q.random((k, 1)))
    inner = np.setdiff1d(np.arange(nu * nv), per); jx = q.normal(0, rough * 1.3, (k, n)); jz = q.normal(0, rough * 1.3, (k, n)); X[:, per] += jx * .6; Z[:, per] += jz * .6
    ch = (q.random((k, n)) < .10 * chip) * q.uniform(.3, 1.6, (k, n)) * ar[:, None] * 2.2                 # knocked-off arrises
    cx, cz = r[:, :1] + w[:, None] / 2, r[:, 2:3] + h[:, None] / 2; dx = np.sign(X[:, per] - cx) * (np.abs(X[:, per] - cx) > (w / 2 - ar * 1.6)[:, None]); dz = np.sign(Z[:, per] - cz) * (np.abs(Z[:, per] - cz) > (h / 2 - ar * 1.6)[:, None])
    X[:, per] -= dx * ch * .8; Z[:, per] -= dz * ch * .8; Y[:, per] += ch * .5; Ax = X[:, per] + dx * ar[:, None]; Az = Z[:, per] + dz * ar[:, None]; Ay = Y[:, per] + ar[:, None] * .8 + ch * .6
    P1 = np.stack([X, Y, Z], -1); P2 = np.stack([Ax, Ay, Az], -1); P3 = P2.copy(); P3[..., 1] = -out + depth; P = np.concatenate([P1, P2, P3], 1); nn = P.shape[1]
    T = M[mat]['tile']; off = q.random((k, 2)); fl = np.where(q.random(k) < .5, -1, 1); loc = P - A([1, 0, 1.]) * np.stack([r[:, 0], 0 * w, r[:, 2]], 1)[:, None]; UVv = np.stack([(loc[..., 0] + .9 * loc[..., 1]) * fl[:, None], loc[..., 2] + .9 * loc[..., 1]], -1) / T + off[:, None]
    col = np.empty((k, nn, 4)); col[..., 0] = (q.random(k) if ids is None else ids)[:, None]; col[..., 1] = cav; col[:, -n:, 1] = .12; col[..., 2] = 0 if grime is None else np.clip(grime(P[..., 0], P[..., 2]), 0, 1); col[..., 3] = 0; col[:, nu * nv:nu * nv + n, 3] = np.clip(ch / (ar[:, None] * 2), 0, 1) * .5
    if M_ is not None: P = np.einsum('kij,kvj->kvi', M_[:, :, :3], P) + M_[:, None, :, 3]
    FF = (F[None] + np.arange(k)[:, None, None] * nn).reshape(-1, 4); p.add(P.reshape(-1, 3), FF, UVv.reshape(-1, 2)[FF], mat, col.reshape(-1, 4))

class Hole:
    """Opening in a wall. arch: None, 'seg' (segmental) or 'round'. x centre, w width, z0 sill, h height to the springing."""
    def __init__(s, x, w, z0, h, arch=None, rise=None): s.x, s.w, s.z0, s.h, s.arch = x, w, z0, h, arch; s.x0, s.x1 = x - w / 2, x + w / 2; s.z1 = z0 + h; s.rise = rise or (w / 2 if arch == 'round' else w * .13 if arch else 0); s.R = (s.w ** 2 / 4 + s.rise ** 2) / (2 * s.rise) if s.rise else 0; s.cz = s.z1 + s.rise - s.R; s.top = s.z1 + s.rise
    def soffit(s, x, extra=0.):
        """Height of the opening's top at x."""
        if not s.rise: return np.full(np.shape(x), s.z1 + extra)
        R = s.R + extra; return s.cz + np.sqrt(np.maximum(R * R - (A(x) - s.x) ** 2, 0))
def _cut(rects, x0, x1, fz0, fz1, minw=.03):
    """Removes a hole from rects. fz0, fz1 give bottom and top of the hole for the rect's inner edge."""
    out = []
    for a, b, c, d in rects:
        lo, hi = fz0, fz1((max(a, x0) + min(b, x1)) / 2) if callable(fz1) else fz1
        if b <= x0 + 1e-6 or a >= x1 - 1e-6 or d <= lo + 1e-6 or c >= hi - 1e-6: out.append((a, b, c, d)); continue
        if d - lo > 1e-6 and c < lo - 1e-6: out.append((a, b, c, lo - 0.0)); continue
        if x0 - a > minw: out.append((a, x0, c, d))
        if b - x1 > minw: out.append((x1, b, c, d))
    return out
def _arch_cut(rects, h, ring):
    """Cuts bricks along the extrados of an arch, one course at a time."""
    out = []
    for a, b, c, d in rects:
        zm = c; R = h.R + ring
        if d <= h.z1 + 1e-6 and (b <= h.x0 or a >= h.x1): out.append((a, b, c, d)); continue
        if d <= h.z1 + 1e-6 and not (b <= h.x0 or a >= h.x1): 
            if d <= h.z0 + 1e-6: out.append((a, b, c, d)); continue
            if h.x0 - a > .03: out.append((a, h.x0, c, d))
            if b - h.x1 > .03: out.append((h.x1, b, c, d))
            continue
        if c >= h.cz + R or d <= h.z0: out.append((a, b, c, d)); continue
        q = R * R - (zm - h.cz) ** 2; half = math.sqrt(q) if q > 0 else 0; half = min(half, h.w / 2 + ring) if h.arch == 'round' or zm < h.z1 - 1e-6 else min(half, h.w / 2 + (min((c + d) / 2, h.cz + (h.R + ring) * math.cos(math.asin(min(1, h.w / 2 / h.R)))) - h.z1) * math.tan(math.asin(min(1, h.w / 2 / h.R))) + .008)
        xl, xr = h.x - half, h.x + half
        if b <= xl or a >= xr or half == 0: out.append((a, b, c, d)); continue
        if xl - a > .025: out.append((a, xl, c, d))
        if b - xr > .025: out.append((xr, b, c, d))
    return out
def course_rects(x0, x1, z0, z1, bond='common', pockets=(True, True), seed=0):
    r = []; n0, n1 = round(z0 / C_), round(z1 / C_)
    for j in range(n0, n1):
        hd = bond == 'common' and j % 6 == 5 or bond == 'flem' and False; odd = j % 2; z = (j * C_, (j + 1) * C_)
        if hd:
            n = round((x1 - x0) / (U_ / 2)); e = [x0 + (i + .5) * U_ / 2 for i in range(n)]          # headers straddle quarter points: pockets of a quarter
            e = [x0 + U_ / 2 * i for i in range(1, n)]; ed = [(x0 + U_ / 2, None)]
            xs = np.arange(1, n) * U_ / 2 + x0; r += [(xs[i], xs[i + 1], *z) for i in range(len(xs) - 1)]
            if not pockets[0]: r.append((x0, x0 + U_ / 2, *z))
            if not pockets[1]: r.append((x1 - U_ / 2, x1, *z))
            continue
        if bond == 'flem':
            t = x0; k = 0; per = [(.0, 1.), (1., 1.5)] if not odd else [(.25 - .0, .75)]; m = round((x1 - x0) / U_ / 1.5)
            for i in range(m): b = x0 + i * 1.5 * U_; r += ([(b + .5 * U_ * 0, b + U_, *z), (b + U_, b + 1.5 * U_, *z)] if not odd else [(b + .25 * U_, b + .75 * U_, *z), (b + .75 * U_, b + 1.75 * U_, *z)] if i < m - 1 else [(b + .25 * U_, b + .75 * U_, *z), (b + .75 * U_, b + 1.5 * U_, *z)])
            if odd: r.append((x0, x0 + .25 * U_, *z)) if not pockets[0] else None
            continue
        n = round((x1 - x0) / U_)
        if not odd: r += [(x0 + i * U_, x0 + (i + 1) * U_, *z) for i in range(n)]
        else:
            r += [(x0 + (i + .5) * U_, x0 + (i + 1.5) * U_, *z) for i in range(n - 1)]
            if not pockets[0]: r.append((x0, x0 + U_ / 2, *z))
            if not pockets[1]: r.append((x1 - U_ / 2, x1, *z))
    return r
BASE = [True]                                                 # False while an upper storey is built: no splash dirt at its foot
def grime_fn(holes=(), base=True, top=None, k=1.):
    base = base and BASE[0]
    def f(x, z):
        g = np.zeros(np.shape(x))
        if base: g = g + .75 * np.exp(-np.maximum(z, 0) / .35)
        for h in holes:
            for e in (h.x0 - .06, h.x1 + .06): g = g + .8 * np.exp(-((x - e) / .10) ** 2) * np.clip(1 - (h.z0 - z) / 1.5, 0, 1) * (z < h.z0)
            g = g + .35 * (np.abs(x - h.x) < h.w / 2) * np.clip(1 - (h.z0 - .1 - z) / 1.1, 0, 1) * (z < h.z0 - .1)
        if top is not None: g = g + .85 * np.clip(1 - (top - z) / .8, 0, 1)
        return np.clip(g * k, 0, 1)
    return f
JT = .0085                                                    # joint
def brick_field(p, x0, x1, z0, z1, holes=(), bond='common', pockets=(True, True), out=0., fine=True, slot='brick_red', top=None, base=True, soldier=(), joint=JT, back=True, reveal=.105, mort=.0095, wall=.29, sail=()):
    """soldier: list of z where a band of standing bricks (3 courses high) runs. sail: (z0,z1,out) courses stepped forward."""
    R = course_rects(x0, x1, z0, z1, bond, pockets); g = grime_fn(holes, base and z0 == 0, top)
    for s in soldier: R = [a for a in R if not (a[2] >= s - 1e-6 and a[3] <= s + 3 * C_ + 1e-6)]; w = U_ / 3; n = round((x1 - x0) / w); R += [(x0 + i * w, x0 + (i + 1) * w, s, s + 3 * C_) for i in range(n)]
    for h in holes: R = _arch_cut(R, h, .205) if h.arch else _cut(R, h.x0, h.x1, h.z0, h.z1)
    R = A(R); j = joint / 2; Q = np.c_[R[:, 0] + j, R[:, 1] - j, R[:, 2] + j, R[:, 3] - j]; Q = Q[(Q[:, 1] - Q[:, 0]) > .012]; ou = np.zeros(len(Q))
    for a, b, o in sail: ou[(Q[:, 2] > a - .001) & (Q[:, 3] < b + .001)] = o
    kw = dict(nu=5, nv=3, rough=.0007, tilt=.0042, arris=.0038) if fine else dict(nu=2, nv=2, rough=.0005, tilt=.0045, arris=.004, chip=.2)
    for o in np.unique(ou): stones(p, Q[ou == o], slot, out=out + o, depth=.02 + o + .0, grime=g, **kw)
    for h in holes:
        if h.arch: arch_ring(p, h, out, slot, g)
    mortar(p, x0, x1, z0, z1, holes, out - mort, g, back=back, reveal=reveal, slot=slot, wall=wall)
def arch_ring(p, h, out=0., slot='brick_red', g=None, rings=2, joint=JT, depth=.02, proud=0.):
    """Rowlock rings around an arched head; jamb bricks below the springing are the wall's own."""
    a0 = math.asin(min(1, h.w / 2 / h.R)); 
    for q in range(rings):
        r0 = h.R + q * .1025; r1 = r0 + .1025; n = max(5, round(2 * a0 * (r0 + .03) / .0667)) | 1; da = 2 * a0 / n; Rr = []; Mm = []
        for i in range(n):
            a = -a0 + (i + .5) * da; w = da * r0; c, s = math.cos(a), math.sin(a); Rr.append((-w / 2 + joint / 2, w / 2 - joint / 2, joint / 2, r1 - r0 - joint / 2)); Mm.append([[c, 0, s, h.x + r0 * s], [0, 1, 0, 0], [-s, 0, c, h.cz + r0 * c]])
        stones(p, Rr, slot, out=out + proud, depth=depth + proud, nu=2, nv=4, rough=.0008, M_=A(Mm), grime=None)
def _bg(p, V, F, slot, g, cav=.75): V = A(V, float); p.add(V, F, p.autouv(V, A(F), slot), slot, np.c_[np.full(len(V), .5), np.full(len(V), cav), np.clip(g(V[:, 0], V[:, 2]), 0, 1) if g else np.zeros(len(V)), np.zeros(len(V))])
def mortar(p, x0, x1, z0, z1, holes, out, g, back=True, reveal=.105, slot='brick_red', wall=.29, mslot='mortar', inner='plaster', rslot=None):
    """Mortar bed behind the bricks, brick or stone reveals of the openings, the inner face and the wall's thickness (so light does not leak)."""
    xs = sorted({x0, x1, *[v for h in holes for v in ([h.x0, h.x1] + ([h.x0 + h.w * i / 12 for i in range(1, 12)] if h.arch else []))]}); xs = [a for a in xs if x0 - 1e-6 <= a <= x1 + 1e-6]
    fine = [];
    for a, b in zip(xs, xs[1:]): n = max(1, int(np.ceil((b - a) / .25))); fine += [a + (b - a) * i / n for i in range(n)]
    xs = fine + [xs[-1]]; V, F, V2, F2 = [], [], [], []; nz = max(2, int((z1 - z0) / .3))
    for a, b in zip(xs, xs[1:]):
        m = (a + b) / 2; h = next((h for h in holes if h.x0 < m < h.x1), None); seg = [(z0, z1, z0, z1)] if h is None else [(z0, h.z0, z0, h.z0), (float(h.soffit(a)), z1, float(h.soffit(b)), z1)]
        for za0, za1, zb0, zb1 in seg:
            if za1 - za0 < 1e-5: continue
            n = max(1, int((za1 - za0) / .3))
            for i in range(n):
                t0, t1 = i / n, (i + 1) / n; k = len(V); V += [(a, -out, za0 + (za1 - za0) * t0), (b, -out, zb0 + (zb1 - zb0) * t0), (b, -out, zb0 + (zb1 - zb0) * t1), (a, -out, za0 + (za1 - za0) * t1)]; F.append([k, k + 1, k + 2, k + 3])
            k = len(V2); V2 += [(b, wall, zb0), (a, wall, za0), (a, wall, za1), (b, wall, zb1)]; F2.append([k, k + 1, k + 2, k + 3])
    if mslot:
        V = A(V); lo, hi = V[:, 0] == x0, V[:, 0] == x1; V[lo, 0] += .009; V[hi, 0] -= .009
        if not rslot:
            for h in holes:
                m = (V[:, 2] > h.z0 - .001) & (V[:, 2] < h.z1 + .001); V[m & (np.abs(V[:, 0] - h.x0) < 1e-6), 0] -= .007; V[m & (np.abs(V[:, 0] - h.x1) < 1e-6), 0] += .007
        _bg(p, V, F, mslot, g)
    if back:
        _bg(p, V2, F2, inner, None, 1.); k = [(x0, -out, z1), (x1, -out, z1), (x1, wall, z1), (x0, wall, z1)]; _bg(p, k, [[0, 1, 2, 3]], mslot or inner, None); k = [(x0, -out, z0), (x0, wall, z0), (x1, wall, z0), (x1, -out, z0)]; _bg(p, k, [[0, 1, 2, 3]], mslot or inner, None)
        for x, s in ((x0, 1), (x1, -1)): x = x + s * .014; k = [(x, -out, z0), (x, wall, z0), (x, wall, z1), (x, -out, z1)][::-s]; _bg(p, k, [[0, 1, 2, 3]], mslot or inner, None)
    for h in holes: 
        if rslot: _reveal_plain(p, h, out, reveal, wall, rslot, inner)
        else: _reveal(p, h, out, reveal, wall, slot, inner)
def _reveal(p, h, out, reveal, wall, slot, inner):
    """Brick jambs: courses returned into the opening, then plaster up to the inner face."""
    n = round(h.h / C_); r = [(-out + .0045, reveal, h.z0 + i * C_ + JT / 2, h.z0 + (i + 1) * C_ - JT / 2) for i in range(n)]
    for x, s in ((h.x0, 1), (h.x1, -1)):                                  # local x -> +-y, local y(out) -> normal towards the opening
        R = A([[0, -s, 0], [s, 0, 0], [0, 0, 1.]]) if s > 0 else A([[0, 1., 0], [-1., 0, 0], [0, 0, 1.]])
        rr = [((a, b, c, d) if s > 0 else (-b, -a, c, d)) for a, b, c, d in r]; Mm = np.tile(np.c_[R, [x, 0, 0]], (n, 1, 1)); stones(p, rr, slot, out=0., depth=.02, nu=2, nv=2, M_=Mm, tilt=.003)
        xx = x - s * .007; y_ = -out + .012; q = [(xx, y_, h.z0), (xx, wall, h.z0), (xx, wall, h.z1), (xx, y_, h.z1)]; _bg(p, q if s < 0 else q[::-1], [[0, 1, 2, 3]], 'mortar', None)
    _soffit(p, h, out, wall, 'mortar' if h.arch else 'stone')
def _soffit(p, h, out, wall, slot, inner='plaster'):
    xs = np.linspace(h.x0, h.x1, 25 if h.arch else 2); z = h.soffit(xs); z[0] = z[-1] = h.z1; V = []; F = []
    for i in range(len(xs) - 1): k = len(V); V += [(xs[i], -out, z[i]), (xs[i], wall, z[i]), (xs[i + 1], wall, z[i + 1]), (xs[i + 1], -out, z[i + 1])]; F.append([k + 0, k + 1, k + 2, k + 3])
    _bg(p, V, F, slot, None); _bg(p, [(h.x0, -out, h.z0), (h.x1, -out, h.z0), (h.x1, wall, h.z0), (h.x0, wall, h.z0)], [[0, 1, 2, 3]], slot, None)
def _reveal_plain(p, h, out, reveal, wall, slot, inner):
    for x, s in ((h.x0, 1), (h.x1, -1)): q = [(x, -out, h.z0), (x, wall, h.z0), (x, wall, h.z1), (x, -out, h.z1)]; _bg(p, q if s < 0 else q[::-1], [[0, 1, 2, 3]], slot, None)
    _soffit(p, h, out, wall, slot)
def filler(p, kind, z0, z1, bond='common', slot='brick_red', out=0., top=None):
    """Seam, end or corner column of brick for the pockets left by brick_field."""
    j = JT / 2; g = grime_fn((), z0 == 0 and z1 > 2 and abs(z1 - 3.6) > .01, top); F = []; S = []
    for c in range(round(z0 / C_), round(z1 / C_)):
        hd = bond == 'common' and c % 6 == 5
        if not (hd or c % 2): continue
        z = (c * C_ + j, (c + 1) * C_ - j); q = U_ / 2
        if kind == 'seam': F += [(-q + j, -j, *z), (j, q - j, *z)] if hd else [(-q + j, q - j, *z)]
        elif kind in ('end', 'corner'): F.append((j if kind == 'corner' else 0., q - j, *z)); S.append((-q + j, -j, *z))
        elif kind == 'end_r': F.append((-q + j, 0., *z))
    kw = dict(nu=3, nv=3, rough=.0007, tilt=.004, grime=g, arris=.0038); stones(p, F, slot, out=out, depth=.02, **kw)
    y = -out + .0095; e = .012; _bg(p, [(-e if kind != 'corner' else .009, y, z0), (e, y, z0), (e, y, z1), (-e if kind != 'corner' else .009, y, z1)], [[0, 1, 2, 3]], 'mortar', g)
    if kind == 'corner':
        x = .0095 - out; _bg(p, [(x, e, z0), (x, .009, z0), (x, .009, z1), (x, e, z1)], [[0, 1, 2, 3]], 'mortar', g)
        R = A([[0, 1., 0], [-1., 0, 0], [0, 0, 1.]]); stones(p, S, slot, out=out, depth=.02, M_=np.tile(np.c_[R, [0, 0, 0]], (len(S), 1, 1)), **{**kw, 'grime': None})
def rubble(p, x0, x1, z0, z1, holes=(), size=.36, slot='fieldstone', mslot='mortar', out=.0, seed='rub', joint=.016, periodic=True, wall=.29, top=None):
    """Fieldstone: relaxed random cells, periodic in x so bays interlock. Stones reach over the bay edge."""
    from scipy.spatial import Voronoi
    q = rng(seed); W = x1 - x0; H = z1 - z0; n = int(W * H / (size * size * .62)); P = np.c_[q.random(n) * W + x0, q.random(n) * H + z0]
    def full(P): 
        L = [P + (k * W, 0) for k in (-1, 0, 1)] if periodic else [P, P * (-1, 1) + (2 * x0, 0), P * (-1, 1) + (2 * x1, 0)]
        P3 = np.concatenate(L); return np.concatenate([P3, P3 * (1, -1) + (0, 2 * z0), P3 * (1, -1) + (0, 2 * z1)])
    s = A([1., 1.75])                                                  # stones lie flat
    for it in range(7):
        vo = Voronoi(full(P) * s); 
        for i in range(n) if not periodic else range(n):
            k = i + (n if periodic else 0); rg = vo.regions[vo.point_region[k]]
            if -1 in rg or not rg: continue
            c = vo.vertices[rg].mean(0) / s; P[i] += (c - P[i]) * .55
        if periodic: P[:, 0] = (P[:, 0] - x0) % W + x0
    vo = Voronoi(full(P) * s); g = grime_fn(holes, z0 == 0, top)
    for i in range(n):
        rg = vo.regions[vo.point_region[i + (n if periodic else 0)]]
        if -1 in rg or not rg: continue
        poly = vo.vertices[rg] / s; a = np.arctan2(*(poly - poly.mean(0)).T[::-1]); poly = poly[np.argsort(a)]; polys = [poly]
        for h in holes: polys = [b for a in polys for b in _clip_out(a, h)]
        for pl in polys: _stone(p, pl, q, joint, slot, out, g)
    mortar(p, x0, x1, z0, z1, holes, out - .002, g, slot=slot, wall=wall, mslot=mslot, rslot='stone')
def _clip(poly, a, b, c):
    """Keeps a*x + b*z <= c."""
    o = []; d = poly @ (a, b) - c
    for i in range(len(poly)):
        j = (i + 1) % len(poly)
        if d[i] <= 0: o.append(poly[i])
        if (d[i] < 0) != (d[j] < 0) and d[i] != d[j]: o.append(poly[i] + (poly[j] - poly[i]) * d[i] / (d[i] - d[j]))
    return A(o) if len(o) > 2 else None
def _clip_out(poly, h, m=.0):
    x0, x1 = poly[:, 0].min(), poly[:, 0].max(); z0, z1 = poly[:, 1].min(), poly[:, 1].max(); r = []; tz = h.top + (.0 if not h.arch else .2)
    if x1 <= h.x0 - .17 or x0 >= h.x1 + .17 or z1 <= h.z0 - .12 or z0 >= tz + .22: return [poly]          # leaves room for dressed jambs, sill and lintel
    L, R, B, T = h.x0 - .17, h.x1 + .17, h.z0 - .12, tz + .22; c = poly.mean(0); d = [L - c[0], c[0] - R, B - c[1], c[1] - T]
    k = int(np.argmax(d)); q = [_clip(poly, 1, 0, L), _clip(poly, -1, 0, -R), _clip(poly, 0, 1, B), _clip(poly, 0, -1, -T)]
    out = []
    for i in (0, 1):
        if q[i] is not None: out.append(q[i])
    for i in (2, 3):
        if q[i] is not None: m_ = _clip(q[i], 1, 0, R); m_ = _clip(m_, -1, 0, -L) if m_ is not None else None; out += [m_] if m_ is not None else []
    return [o for o in out if o is not None and abs(_ar(o)) > .002]
def _ar(p): return .5 * np.sum(p[:, 0] * np.roll(p[:, 1], -1) - np.roll(p[:, 0], -1) * p[:, 1])
def _stone(p, poly, q, joint, slot, out, g):
    c = poly.mean(0); n = 28; a = np.linspace(0, 2 * np.pi, n, endpoint=False); d = np.stack([np.cos(a), np.sin(a)], 1); e = np.roll(poly, -1, 0) - poly; nr = np.stack([e[:, 1], -e[:, 0]], 1); ln = np.linalg.norm(nr, axis=1); ok = ln > 1e-5; nr = nr[ok] / ln[ok][:, None]; w = np.sum(nr * (poly[ok] - c), 1) - joint / 2
    if (w <= .012).any(): w = np.maximum(w, .012)
    dn = d @ nr.T; t = np.where(dn > 1e-4, w[None] / np.maximum(dn, 1e-4), 9e9); s = -np.log(np.exp(-t / t.min(1)[:, None] * 26).sum(1)) / 26 * t.min(1); s = s * (1 + .02 * np.sin(3 * a + q.random() * 6) + q.normal(0, .010, n)); s = np.maximum(s, .01)
    pr = q.uniform(.004, .022); tl = q.normal(0, .06, 2); f = lambda k: (q.normal(0, .0028, n)); rings = [(1., .03, 0.), (1., -.004, .3), (.955, .012, 1), (.80, .017, 1), (.45, .019, 1.), (.02, .020, 1.)]; V = []; C = []; i0 = q.random()
    for k, y, o in rings:
        xz = c + d * (s * k)[:, None]; yy = -out - (y if y < .03 else 0) * 1. - pr * o - ((xz - c) @ tl) * o + f(k) * o; yy = yy if y < .03 else np.full(n, .03); V.append(np.stack([xz[:, 0], yy, xz[:, 1]], 1)); C.append(np.stack([np.full(n, i0), np.full(n, .15 if o < .2 else 1.), g(xz[:, 0], xz[:, 1]), np.zeros(n)], 1))
    V = A(V); V = np.concatenate([V, V[:, :1]], 1); C = A(C); C = np.concatenate([C, C[:, :1]], 1); T = M[slot]['tile']; uv = V[..., [0, 2]] / T; uv[..., 0] += V[..., 1] / T; p.grid(V.transpose(1, 0, 2), slot, uv=(uv + q.random(2)).transpose(1, 0, 2), col=C.transpose(1, 0, 2), flip=False)
