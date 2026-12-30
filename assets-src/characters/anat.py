"""Anatomy of the shared base head: which vertices are lips, lids, ears; our own UV layout; what every texel lies on. Cached in .tmp/people.
Shapes come from assets-src/cast/base.py. Positions here are Blender axes in metres unless a name ends in _cm (x left, y forward, z up, centimetres from the point between the eyes)."""
import os, sys, math
H_ = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H_, os.path.join(H_, '..', 'cast'), os.path.join(H_, '..', 'lib')]
import numpy as np, scipy.sparse as sp, scipy.sparse.linalg as sl
from scipy.sparse.csgraph import connected_components, dijkstra
import base
from core import A, ss, mix, ga, nrm, noise3, fbm, worley, catmull, edges
ROOT = os.path.abspath(os.path.join(H_, '..', '..')); TMP = os.path.join(ROOT, '.tmp', 'people'); os.makedirs(TMP, exist_ok=True)
NEUTRAL = dict(sex='male', age=30)
_c = {}
def once(f):
    def g(*a, **kw):
        k = (f.__name__, *a, *sorted(kw.items()))
        if k not in _c: _c[k] = f(*a, **kw)
        return _c[k]
    return g
@once
def islands():
    """base quads and their UV island: 0 head, 1 inside of the mouth, 2 body, 3 and 6 eye sockets (right, left), 4 7 hands, 5 8 feet"""
    V, T, G = base.base(); f = np.array(G['body'][0]); u = np.array(G['body'][1]); e = edges(u); n = len(T); l = connected_components(sp.coo_matrix((np.ones(len(e)), (e[:, 0], e[:, 1])), (n, n)))[1][u[:, 0]]; _, l = np.unique(l, return_inverse=True); order = {}; k = []
    return f, u, l
def _rings(a, b, n):
    f, _, l = islands(); h = f[l == a]; r = {v: 0 for v in set(h.ravel()) & set(f[l == b].ravel())}
    for k in range(1, n + 1):
        for v in np.unique(h[np.isin(h, list(r)).any(1)]): r.setdefault(v, k)
    return r
class Head: pass
@once
def head():
    """the head cut out of the base: quads F over ids (into the base vertices), refined once: F2, S (new = S @ old)"""
    f, u, l = islands(); M = Head(); use = np.isin(l, (0, 1, 3, 6)); F = f[use]; M.part = l[use]; M.ids = np.unique(F); mp = np.full(len(base.base()[0]), -1); mp[M.ids] = np.arange(len(M.ids)); M.map = mp; M.F = mp[F]; n = len(M.ids); M.n = n
    M.F2, S = catmull(M.F, n); S = S.tolil(); e = np.sort(edges(M.F), 1); ue, c = np.unique(e, axis=0, return_counts=True); b = np.unique(ue[c == 1])
    for v in b: S[v] = 0; S[v, v] = 1 # the rim at the neck stays where the body ends
    M.S = S.tocsr(); M.part2 = np.tile(M.part, 4); M.rim = b
    M.mouth = {mp[k]: v for k, v in _rings(0, 1, 12).items()}; M.eye = {1: {mp[k]: v for k, v in _rings(0, 6, 12).items()}, -1: {mp[k]: v for k, v in _rings(0, 3, 12).items()}}
    M.inmouth = np.unique(M.F[M.part == 1]); M.insock = np.unique(M.F[M.part > 1])
    p = base.person(dict(NEUTRAL), {}, 1.75); M.P0 = p.co[M.ids]; q = p.co[np.unique(p.G['helper-l-eye'][0])]; M.eyec = (q.min(0) + q.max(0)) / 2; M.k = p.k
    return M
@once
def light():
    """the head the game gets: the face refined, the rest as the base has it. Returns quads over the refined points, which refined quads they stand for, and seams to straighten"""
    M = head(); m = len(M.F); c = to_cm(M.P0)[M.F].mean(1); fine = (M.part == 0) & (c[:, 1] > 5.5) & (c[:, 2] > -12.) & (c[:, 2] < 7.5); fine = np.where(M.part > 0, False, fine); F2 = M.F2.reshape(4, m, 4).transpose(1, 0, 2); uv = layout().reshape(4, m, 4, 2).transpose(1, 0, 2, 3); a = F2[fine].reshape(-1, 4); ua = uv[fine].reshape(-1, 4, 2); b = M.F[~fine]; ub = np.stack([uv[~fine][:, i, 0] for i in range(4)], 1)
    ea = {}; 
    for q in F2[fine]:
        for i in range(4): ea[int(q[i, 1])] = (int(q[i, 0]), int(q[(i + 1) % 4, 0])) # middle of each edge -> its ends
    eb = {tuple(sorted(e)) for e in edges(b).tolist()}; fix = np.array([(k, *v) for k, v in ea.items() if tuple(sorted(v)) in eb]); return np.concatenate([a, b]), np.concatenate([ua, ub]), fix
def to_cm(P): c = head().eyec; P = np.asarray(P, 'f8'); return np.stack([P[..., 0], -P[..., 1], P[..., 2] - c[2]], -1) * 100
WX, WY, CY = 1.15, 1.35, -.40
def adj(F, n): e = np.sort(edges(F), 1); e = np.unique(e, axis=0); return e
@once
def layout():
    """UVs per corner of the refined head (faces,4,2): one island, cut at the back, that never folds; lips, lids and nose get the most room"""
    f = os.path.join(TMP, 'head_uv.npz')
    if os.path.exists(f): return np.load(f)['uv']
    M = head(); base_uv = base.base()[1]; _, u, l = islands(); use = np.isin(l, (0, 1, 3, 6)); U0 = base_uv[u[use]]; F = M.F; n = M.n; P = to_cm(M.P0)
    # cut the head where the base layout is cut on the outside of the head: at the back, in the middle
    main = M.part == 0; two = {}
    for q, w in zip(F[main], U0[main]):
        for v, t in zip(q, w): two.setdefault(v, set()).add((round(float(t[0]), 5), round(float(t[1]), 5)))
    seam = [v for v, s in two.items() if len(s) > 1 and abs(P[v, 0]) < .3 and P[v, 1] < 6]; top = max(seam, key=lambda v: P[v, 2] * .5 + P[v, 1]); F1 = F.copy(); new = {v: n + i for i, v in enumerate([s for s in seam if s != top])}; cx = P[F].mean(1)[:, 0]
    for i in np.where(cx < 0)[0]:
        for j in range(4): F1[i, j] = new.get(F1[i, j], F1[i, j])
    P1 = np.concatenate([P, P[list(new)]]); m = len(P1); src = np.r_[np.arange(n), np.array(list(new), int)]; e = edges(F1); d = {(a, b) for a, b in e.tolist()}; nx = {a: b for a, b in d if (b, a) not in d}; s0 = next(iter(nx)); b = [s0]
    while nx[b[-1]] != s0: b.append(nx[b[-1]])
    b = np.array(b); assert len(b) == len(nx), 'the cut head is not one sheet'
    # wanted scale of every vertex
    c = P1; w = np.full(m, .62); fr = ss(1., 6., c[:, 1]) * ss(-14, -11, c[:, 2]) * ss(10, 6.5, c[:, 2]); w = mix(w, 1.0, fr); r = lambda a, s: ga(np.sqrt((((np.abs(c[:, 0]) - a[0]) / s) ** 2 + ((c[:, 2] - a[2]) / s) ** 2 + ((c[:, 1] - a[1]) / (2 * s)) ** 2)), 1)
    w += 1.0 * r((3.0, 14.5, 0), 2.2) + .8 * r((0, 16, -7), 2.6) + .45 * r((0, 17, -4), 1.6); isin = np.zeros(n, bool); isin[M.inmouth] = True; isin[M.insock] = True; isin[[v for v, k in M.mouth.items() if k == 0]] = False; w = np.where(isin[src], .22, w); w = np.where((c[:, 1] < 3) & (np.abs(c[:, 0]) > 7.6), .8, w)
    T = np.concatenate([F1[:, [0, 1, 2]], F1[:, [0, 2, 3]], F1[:, [0, 1, 3]], F1[:, [1, 2, 3]]]); q = P1[T] ; sc = w[T].mean(1); a3 = np.linalg.norm(np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]), axis=1) / 2 * sc ** 2 + 1e-6
    # the rim: a rounded square, with room by length
    L = np.linalg.norm(P1[b] - P1[np.roll(b, -1)], axis=1); t = np.r_[0, np.cumsum(L)] / L.sum(); mid = t[:-1][np.argmin(np.where(np.abs(P1[b, 0]) < .2, -P1[b, 1], 99))]; an = (t[:-1] - mid) * 2 * np.pi - np.pi / 2; B = np.stack([np.cos(an), np.sin(an)], 1); B /= (np.abs(B) ** 4).sum(1, keepdims=True) ** .25
    fx = np.zeros(m, bool); fx[b] = True; ii = np.concatenate([e[:, 0], e[:, 1]]); jj = np.concatenate([e[:, 1], e[:, 0]]); W = np.ones(len(ii)); U = np.zeros((m, 2)); U[b] = B; best = None
    for it in range(60):
        K = sp.coo_matrix((W, (ii, jj)), (m, m)).tocsr(); K = sp.diags(np.asarray(K.sum(1)).ravel()) - K; fr = ~fx; lu = sl.splu(K[fr][:, fr].tocsc()); rhs = -K[fr][:, fx] @ U[fx]; U[fr] = np.stack([lu.solve(rhs[:, 0]), lu.solve(rhs[:, 1])], 1)
        t2 = U[T]; e1, e2 = t2[:, 1] - t2[:, 0], t2[:, 2] - t2[:, 0]; ar = np.abs(e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0]) / 2 + 1e-12; g1, g2 = (q[:, 1] - q[:, 0]) * sc[:, None], (q[:, 2] - q[:, 0]) * sc[:, None]; Ss = (g1 * e2[:, 1:2] - g2 * e1[:, 1:2]) / (2 * ar)[:, None]; St = (g2 * e1[:, 0:1] - g1 * e2[:, 0:1]) / (2 * ar)[:, None]; st2 = ((Ss ** 2).sum(1) + (St ** 2).sum(1)) / 2
        ok = w[T].min(1) > .4; E = math.sqrt(np.minimum(st2 * ar.sum() / a3.sum(), 60)[ok] @ a3[ok] / a3[ok].sum())
        if best is None or E < best[0]: best = (E, U.copy())
        num = np.zeros(m); den = np.zeros(m)
        for k in range(3): np.add.at(num, T[:, k], st2 * a3); np.add.at(den, T[:, k], a3)
        sig = np.sqrt(num / den); sig = np.clip(sig / np.median(sig), .05, 20); W = np.clip(W / sig[jj] ** .5, 1e-7, 1e7); W /= W.mean()
    E, U = best; t2 = U[np.concatenate([F1[:, [0, 1, 2]], F1[:, [0, 2, 3]]])]; sg = np.sign((t2[:, 1, 0] - t2[:, 0, 0]) * (t2[:, 2, 1] - t2[:, 0, 1]) - (t2[:, 1, 1] - t2[:, 0, 1]) * (t2[:, 2, 0] - t2[:, 0, 0])); print('uv: stretch', round(E, 3), 'after', it, 'folded', int((sg != np.sign(sg.sum())).sum()))
    if U[np.argmax(P1[:, 0] * (P1[:, 1] > 0)), 0] < 0: U[:, 0] *= -1
    def widen(x, c, h, g): # a smooth stretch of one axis: g times more room within h of c
        t = np.linspace(-1, 1, 2001); d = 1 + (g - 1) * ga(t - c, h); y = np.r_[0, np.cumsum((d[1:] + d[:-1]) / 2)]; y = y / y[-1] * 2 - 1; return np.interp(x, t, y)
    U = np.stack([widen(U[:, 0], 0, .42, WX), widen(U[:, 1], CY, .30, WY)], 1); U = U * .497 + .5; uv = U[F1]; ed = (uv + np.roll(uv, -1, 1)) / 2; ce = uv.mean(1); uv2 = np.concatenate([np.stack([uv[:, i], ed[:, i], ce, ed[:, i - 1]], 1) for i in range(4)]); np.savez(f, uv=uv2); return uv2
_RC = r"""
#include <math.h>
#include <string.h>
#define MN(a,b) ((a)<(b)?(a):(b))
#define MX(a,b) ((a)>(b)?(a):(b))
void bake(long nt,const float*uv,const float*at,int k,int W,int H,float*o,unsigned char*cv){for(long t=0;t<nt;t++){const float*u=uv+t*6;double x0=u[0]*W-.5,y0=(1-u[1])*H-.5,x1=u[2]*W-.5,y1=(1-u[3])*H-.5,x2=u[4]*W-.5,y2=(1-u[5])*H-.5,D=(x1-x0)*(y2-y0)-(x2-x0)*(y1-y0);if(fabs(D)<1e-12)continue;
 int a=MX(0,(int)floor(MN(x0,MN(x1,x2)))),b=MIN2(W-1,(int)ceil(MX(x0,MX(x1,x2)))),c=MX(0,(int)floor(MN(y0,MN(y1,y2)))),d=MIN2(H-1,(int)ceil(MX(y0,MX(y1,y2))));double e=.6/sqrt(fabs(D));
 for(int y=c;y<=d;y++)for(int x=a;x<=b;x++){double B=((x-x0)*(y2-y0)-(x2-x0)*(y-y0))/D,C=((x1-x0)*(y-y0)-(x-x0)*(y1-y0))/D,A=1-B-C;int in=A>=-1e-6&&B>=-1e-6&&C>=-1e-6;if(!in&&(A<-e||B<-e||C<-e))continue;long i=(long)y*W+x;if(!in&&cv[i])continue;if(in||!cv[i]){for(int j=0;j<k;j++)o[i*k+j]=A*at[t*3*k+j]+B*at[(t*3+1)*k+j]+C*at[(t*3+2)*k+j];cv[i]=in?1:2;}}}}
""".replace('MIN2', 'MN')
@once
def _bakelib():
    import ctypes, subprocess
    c = os.path.join(TMP, 'texbake.c'); so = os.path.join(TMP, 'texbake.so')
    if not os.path.exists(so) or open(c).read() != _RC: open(c, 'w').write(_RC); subprocess.check_call(['cc', '-O3', '-shared', '-fPIC', c, '-o', so, '-lm'])
    return ctypes.CDLL(so)
def texels(F, cuv, at, size):
    """draws per-vertex (n,k) or per-corner (faces,4,k) values into a (size,size,k) picture; returns it and the coverage"""
    import ctypes as ct
    F = np.asarray(F); at = np.asarray(at); at = at[F] if at.ndim == 2 else at; k = at.shape[2]; q = np.concatenate([cuv[:, [0, 1, 2]], cuv[:, [0, 2, 3]]]).astype('f4').copy(); a = np.concatenate([at[:, [0, 1, 2]], at[:, [0, 2, 3]]]).astype('f4').copy(); o = np.zeros((size, size, k), 'f4'); c = np.zeros((size, size), 'u1'); fp = ct.POINTER(ct.c_float)
    _bakelib().bake(ct.c_long(len(q)), q.ctypes.data_as(fp), a.ctypes.data_as(fp), k, size, size, o.ctypes.data_as(fp), c.ctypes.data_as(ct.POINTER(ct.c_ubyte))); return o, c > 0
def vnormals(P, F):
    F = np.asarray(F); n = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]]); N = np.zeros_like(P)
    for i in range(4): np.add.at(N, F[:, i], n)
    return nrm(N)
if __name__ == '__main__':
    from PIL import Image, ImageDraw
    if os.path.exists(os.path.join(TMP, 'head_uv.npz')): os.remove(os.path.join(TMP, 'head_uv.npz'))
    uv = layout(); im = Image.new('RGB', (1400, 1400), 'white'); d = ImageDraw.Draw(im); M = head()
    for q, p in zip(uv, M.part2): d.polygon([(a * 1400, 1400 - b * 1400) for a, b in q], outline={0: 'black', 1: 'red'}.get(int(p), 'blue'))
    im.save(sys.argv[1])
