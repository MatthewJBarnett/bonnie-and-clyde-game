"""Fewer triangles with the same silhouette: collapses edges onto one of their ends, so every remaining point keeps its exact place, normal and texture position.
Plain numpy, many independent collapses at a time. Seams of the texture and hard edges are followed on both sides at once."""
import numpy as np
from glbio import Prim, weld, unit, components
A = np.asarray

def _quadrics(n, idx, pl, w):
    """Sums w * plane * plane^T into the points idx. Stored as the ten numbers of a symmetric 4x4."""
    a, b, c, d = pl.T; q = np.stack([a * a, a * b, a * c, a * d, b * b, b * c, b * d, c * c, c * d, d * d], 1) * w[:, None]
    return np.stack([np.bincount(idx, q[:, i], n) for i in range(10)], 1)
def _err(Q, p):
    x, y, z = p.T; return Q[:, 0] * x * x + Q[:, 4] * y * y + Q[:, 7] * z * z + 2 * (Q[:, 1] * x * y + Q[:, 2] * x * z + Q[:, 5] * y * z + Q[:, 3] * x + Q[:, 6] * y + Q[:, 8] * z) + Q[:, 9]

def simplify(q, target, limit=1., shade=.15, weight=None, rounds=80, seam=1., loose=False):
    """q: Prim. target: triangles to reach. limit: largest error in metres. shade: how much a change of the normal counts. weight: value per triangle, more keeps it finer. seam: weight of seams and open edges.
    loose: for the last level. Seams of texture and hard edges no longer count; every triangle keeps one colour, that of its old middle."""
    P, N, U, T = q.P, q.N, q.U, q.T
    if len(T) <= target: return q.copy()
    _, inv, = weld(P, 1e-5 if not loose else 2e-3); n = inv.max() + 1; pos = np.zeros((n, 3)); pos[inv] = P; ids = np.nonzero((inv[T[:, 0]] != inv[T[:, 1]]) & (inv[T[:, 1]] != inv[T[:, 2]]) & (inv[T[:, 0]] != inv[T[:, 2]]))[0]; T = T[ids]
    if loose: P = pos.copy(); N = np.zeros((n, 3)); np.add.at(N, inv, q.N); N = unit(N); T = inv[T]; inv = np.arange(n)
    mid = pos.mean(0); pos = pos - mid
    def planes(T): a, b, c = (pos[inv[T[:, i]]] for i in range(3)); m = np.cross(b - a, c - a); L = np.linalg.norm(m, axis=1); m = m / np.maximum(L, 1e-15)[:, None]; return m, L / 2, a
    m, ar, a = planes(T); w = ar * (1 if weight is None else weight); pl = np.concatenate([m, -(m * a).sum(1)[:, None]], 1); t = inv[T]; Q = sum(_quadrics(n, t[:, i], pl, w) for i in range(3)); mass = sum(np.bincount(t[:, i], w, n) for i in range(3))
    first = True
    for r in range(rounds):
        nt = len(T)
        if nt <= target: break
        t = inv[T]; m, ar, _ = planes(T); v = len(P)
        # directed edges with the wedges used on them
        i0 = np.concatenate([T[:, 0], T[:, 1], T[:, 2]]); i1 = np.concatenate([T[:, 1], T[:, 2], T[:, 0]]); ft = np.tile(np.arange(nt), 3); g0, g1 = inv[i0], inv[i1]
        key = g0 * n + g1; rev = g1 * n + g0; o = np.argsort(key, kind='stable'); sk = key[o]; j = np.searchsorted(sk, rev); j = np.minimum(j, len(sk) - 1); has = sk[j] == rev; mate = np.where(has, o[j], -1); dup = np.zeros(len(key), bool); dup[o[1:]] = sk[1:] == sk[:-1]; dup[o[:-1]] |= sk[1:] == sk[:-1]
        border = ~has; seam_ = has & ((i0 != i1[mate]) | (i1 != i0[mate])); edgy = border | seam_ | dup
        if first: # planes standing on open edges and seams hold them in place
            e = np.nonzero(border | seam_)[0]; d = pos[g1[e]] - pos[g0[e]]; L = np.linalg.norm(d, axis=1); s = unit(np.cross(d, m[ft[e]])); pe = np.concatenate([s, -(s * pos[g0[e]]).sum(1)[:, None]], 1); we = L * L * np.where(border[e], 2., .6) * seam; Q = Q + _quadrics(n, g0[e], pe, we) + _quadrics(n, g1[e], pe, we); first = False
        sharp = np.zeros(n, bool); sharp[g0[edgy]] = True; sharp[g1[edgy]] = True; bad = np.zeros(n, bool); bad[g0[dup]] = True; bad[g1[dup]] = True
        # candidates: every directed edge a -> b, both ways for open edges
        ca, cb = np.concatenate([i0, i1]), np.concatenate([i1, i0]); ga, gb = inv[ca], inv[cb]; ce = np.concatenate([edgy, edgy]); own = np.tile(np.arange(len(i0)), 2)
        ok = ~bad[ga] & (~sharp[ga] | ce); ca, cb, ga, gb = ca[ok], cb[ok], ga[ok], gb[ok]
        k = ca * v + gb; o = np.argsort(k, kind='stable'); ks = k[o]; f = np.r_[True, ks[1:] != ks[:-1]]; ix = np.nonzero(f)[0]; tgt = cb[o]; same = np.minimum.reduceat(tgt, ix) == np.maximum.reduceat(tgt, ix); wa, wb = ca[o][ix], tgt[ix]; WK, sm = ks[ix], same # one line per wedge of a and point b
        pk = inv[wa] * n + inv[wb]; o = np.argsort(pk, kind='stable'); ps = pk[o]; ix = np.nonzero(np.r_[True, ps[1:] != ps[:-1]])[0]; cnt = np.diff(np.r_[ix, len(ps)]); good = np.logical_and.reduceat(sm[o], ix); a, b = ps[ix] // n, ps[ix] % n
        usedw = np.unique(T.ravel()); wedges = np.bincount(inv[usedw], minlength=n); good &= cnt == wedges[a]
        dn = np.maximum.reduceat(1 - (N[wa] * N[wb]).sum(1)[o], ix); a, b, dn = a[good], b[good], dn[good]
        if not len(a): break
        el = np.linalg.norm(pos[a] - pos[b], axis=1); c = np.maximum(_err(Q[a] + Q[b], pos[b]), 0) / np.maximum(mass[a] + mass[b], 1e-14); c = np.sqrt(c); c = (c * np.sqrt((mass[a] + mass[b]) / 2e-3) if loose else c) + shade * dn * el * .5 + el * 1e-4
        o = np.lexsort((c, a)); a, b, c = a[o], b[o], c[o]; f = np.r_[True, a[1:] != a[:-1]]; rankin = np.arange(len(a)) - np.maximum.accumulate(np.where(f, np.arange(len(a)), 0)); done = np.zeros(n, bool); A_, B_, C_ = [], [], []
        ek = np.unique(np.concatenate([key, rev])); tv = t
        # triangles around each point
        fo = np.argsort(t.T.ravel(), kind='stable'); fp = t.T.ravel()[fo]; ftri = np.tile(np.arange(nt), 3)[fo]; st = np.searchsorted(fp, np.arange(n + 1)); no = np.argsort(np.concatenate([g0, g1]), kind='stable')
        for h in range(3): # the best edge of a point, else its second, else its third
            s = (rankin == h) & ~done[a] & (c < limit)
            aa, bb, cc = a[s], b[s], c[s]
            if not len(aa): continue
            k = st[aa + 1] - st[aa]; who = np.repeat(np.arange(len(aa)), k); tr = ftri[np.repeat(st[aa], k) + np.arange(k.sum()) - np.repeat(np.cumsum(k) - k, k)]; tt = tv[tr]; hb = (tt == bb[who][:, None]).any(1)
            p3 = pos[tt]; p3 = np.where((tt == aa[who][:, None])[..., None], pos[bb[who]][:, None], p3); nn = np.cross(p3[:, 1] - p3[:, 0], p3[:, 2] - p3[:, 0]); L = np.linalg.norm(nn, axis=1); flip = ~hb & (((nn * m[tr]).sum(1) < .35 * L) | (L < 1e-12))
            badc = np.bincount(who, flip, len(aa)) > 0; shared = np.bincount(who, hb, len(aa))
            # points next to both ends must be those of the shared triangles, or the surface would fold onto itself
            oth = np.concatenate([tt[:, 0], tt[:, 1], tt[:, 2]]); wh = np.tile(who, 3); u = np.unique(wh * n + oth); wh, oth = u // n, u % n; z = (oth != aa[wh]) & (oth != bb[wh]); wh, oth = wh[z], oth[z]; kk = oth * n + bb[wh]; l = np.minimum(np.searchsorted(ek, kk), len(ek) - 1); common = np.bincount(wh, ek[l] == kk, len(aa))
            g = ~badc & (common == shared); done[aa[g]] = True; A_.append(aa[g]); B_.append(bb[g]); C_.append(cc[g])
        if not A_: break
        a, b, c = np.concatenate(A_), np.concatenate(B_), np.concatenate(C_)
        if not len(a): break
        need = (nt - target) / 2; cut = np.partition(c, min(len(c) - 1, int(max(need * 1.6, len(c) * .30))))[min(len(c) - 1, int(max(need * 1.6, len(c) * .30)))]; s = c <= cut; a, b, c = a[s], b[s], c[s]
        o = np.argsort(c); rank = np.full(n, n, np.int64); rank[a[o]] = np.arange(len(a)); low = rank[tv].min(1); near = np.full(n, n, np.int64)
        for i in range(3): np.minimum.at(near, tv[:, i], low)
        s = near[a] >= rank[a]; a, b, c = a[s], b[s], c[s]; o = np.argsort(c)[:max(1, int(need) + 1)]; a, b = a[o], b[o]
        to = np.full(n, -1, np.int64); to[a] = b; wm = np.arange(v); s = to[inv[wa]] == inv[wb]; wm[wa[s]] = wb[s]
        Q[b] = Q[b]; np.add.at(Q, b, Q[a]); np.add.at(mass, b, mass[a]); T = wm[T]; t = inv[T]; k = (t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2]); T, ids = T[k], ids[k]
        if len(T) > nt - max(2, nt // 2000) and r > 5: break
    if loose: uv = np.repeat(U[q.T[ids]].mean(1), 3, 0); i = T.ravel(); return Prim(q.mat, P[i], soft(P, T, N), uv, np.arange(len(i)).reshape(-1, 3))
    return Prim(q.mat, q.P, q.N, q.U, T, q.V, q.C).keep(np.ones(len(T), bool))

def soft(P, T, old, cos=.72):
    """A normal for every corner: the faces round the point that look nearly the same way."""
    a, b, c = (P[T[:, i]] for i in range(3)); n = np.cross(b - a, c - a); u = unit(n); i = T.ravel(); f = np.repeat(np.arange(len(T)), 3); o = np.argsort(i, kind='stable'); s = i[o]; st = np.searchsorted(s, i); k = np.searchsorted(s, i, 'right') - st; who = np.repeat(np.arange(len(i)), k); oth = f[o[np.repeat(st, k) + np.arange(k.sum()) - np.repeat(np.cumsum(k) - k, k)]]; ok = (u[f[who]] * u[oth]).sum(1) > cos; out = np.zeros((len(i), 3))
    for d in range(3): out[:, d] = np.bincount(who[ok], n[oth[ok], d], len(i))
    return unit(np.where(np.linalg.norm(out, axis=1)[:, None] > 1e-12, out, old[i]))

def drop_small(q, size, thin=0.):
    """Without the separate pieces smaller than `size` metres, and without rods and bars thinner than `thin`."""
    if not len(q.T): return q
    c = components(q.P, q.T); n = c.max() + 1; lo, hi = np.full((n, 3), 1e9), np.full((n, 3), -1e9)
    for i in range(3): np.minimum.at(lo, c, q.P[q.T[:, i]]); np.maximum.at(hi, c, q.P[q.T[:, i]])
    d = np.sort(hi - lo, 1); return q.keep(((np.linalg.norm(hi - lo, axis=1) >= size) & ((d[:, 1] >= thin) | (d[:, 2] > 1.2)))[c])

def sample(q, cell, seed=1):
    """Points strewn over all triangles about `cell` metres apart, and the triangle of each. Slivers get a row, not a square."""
    a, b, c = (q.P[q.T[:, i]] for i in range(3)); ar = np.linalg.norm(np.cross(b - a, c - a), axis=1) / 2; big = np.maximum(np.linalg.norm(b - a, axis=1), np.maximum(np.linalg.norm(c - b, axis=1), np.linalg.norm(a - c, axis=1))); n = np.minimum(1 + 2.2 * ar / cell ** 2 + big / cell, 60000).astype(int); t = np.repeat(np.arange(len(n)), n); r = np.random.default_rng(seed); u, v = r.random(len(t), 'f4'), r.random(len(t), 'f4'); k = u + v > 1; u[k], v[k] = 1 - u[k], 1 - v[k]; return (a[t] + (b - a)[t] * u[:, None] + (c - a)[t] * v[:, None]).astype('f4'), t
def seen(prims, dirs=None, cell=.006, eps=.02):
    """Which triangles can be seen from outside: a depth picture from many sides, filled with points of all triangles. Returns one mask per Prim."""
    if dirs is None: dirs = [unit(A(d, float)) for d in [(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (1, 0, .35), (-1, 0, .35), (0, 1, .35), (0, -1, .35), (1, 1, .3), (-1, 1, .3), (1, -1, .3), (-1, -1, .3), (1, 1, 1), (-1, 1, 1), (1, -1, 1), (-1, -1, 1), (1, .4, 0), (-1, .4, 0), (1, -.4, 0), (-1, -.4, 0)]]
    pts, owner, nor = [], [], []; base = 0
    for q in prims: p, t = sample(q, cell); pts.append(p); owner.append(t + base); nor.append(q.N[q.T].mean(1)[t].astype('f4')); base += len(q.T)
    X = np.concatenate(pts); O = np.concatenate(owner); F = np.concatenate(nor); vis = np.zeros(base, bool)
    for d in dirs:
        up = A([0, 0, 1.]) if abs(d[2]) < .9 else A([0, 1., 0]); r = unit(np.cross(up, d)); s = np.cross(d, r); x, y, z = X @ r.astype('f4'), X @ s.astype('f4'), X @ d.astype('f4'); i = ((x - x.min()) / cell).astype(int); j = ((y - y.min()) / cell).astype(int); w = i.max() + 1; k = j * w + i; dep = np.full((j.max() + 1) * w, -1e9, 'f4'); np.maximum.at(dep, k, z); vis[O[(z > dep[k] - eps) & (F @ d.astype('f4') > .04)]] = True
    return np.split(vis, np.cumsum([len(q.T) for q in prims])[:-1])
