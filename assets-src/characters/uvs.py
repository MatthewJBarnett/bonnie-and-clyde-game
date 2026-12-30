"""UV layouts, made by us: polar islands for round parts and an as-rigid-as-possible flattening for the rest; plus texture baking."""
from core import *
import scipy.sparse.linalg as sl, ctypes as ct
from scipy.ndimage import distance_transform_edt
def tri(F): F = np.asarray(F); return np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
def arap(P, F, uv0, it=40, w=None):
    """P (n,3), quads F, start uv0 in cm; returns nearly undistorted uv"""
    T = np.concatenate([tri(F), np.asarray(F)[:, [0, 1, 3]], np.asarray(F)[:, [1, 2, 3]]]); n = len(P); a, b, c = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]; e1 = np.linalg.norm(b - a, axis=1); X = np.zeros((len(T), 3, 2)); d = nrm(b - a); X[:, 1, 0] = e1; X[:, 2, 0] = ((c - a) * d).sum(1); X[:, 2, 1] = np.linalg.norm(c - a - X[:, 2, 0:1] * d, axis=1)
    ar = np.maximum(X[:, 1, 0] * X[:, 2, 1], 1e-6); rows, cols, vals = [], [], []; cot = np.zeros((len(T), 3))
    for k in range(3): i, j, o = (k + 1) % 3, (k + 2) % 3, k; u, v = X[:, i] - X[:, o], X[:, j] - X[:, o]; cot[:, k] = np.clip((u * v).sum(1) / np.maximum(np.abs(u[:, 0] * v[:, 1] - u[:, 1] * v[:, 0]), 1e-7), .02, 12)
    for k in range(3): i, j = T[:, (k + 1) % 3], T[:, (k + 2) % 3]; rows += [i, j, i, j]; cols += [j, i, i, j]; vals += [-cot[:, k], -cot[:, k], cot[:, k], cot[:, k]]
    K = sp.coo_matrix((np.concatenate(vals), (np.concatenate(rows), np.concatenate(cols))), (n, n)).tocsc(); K = K + sp.identity(n) * 1e-8; lu = sl.splu(K); U = uv0.copy(); sg = np.sign(np.median((U[T[:, 1], 0] - U[T[:, 0], 0]) * (U[T[:, 2], 1] - U[T[:, 0], 1]) - (U[T[:, 2], 0] - U[T[:, 0], 0]) * (U[T[:, 1], 1] - U[T[:, 0], 1]))); X[:, :, 1] *= sg
    for _ in range(it):
        S = np.zeros((len(T), 2, 2))
        for k in range(3): i, j = (k + 1) % 3, (k + 2) % 3; S += cot[:, k, None, None] * np.einsum('ni,nj->nij', U[T[:, i]] - U[T[:, j]], X[:, i] - X[:, j])
        a_, b_ = S[:, 0, 0] + S[:, 1, 1], S[:, 1, 0] - S[:, 0, 1]; r = np.hypot(a_, b_) + 1e-12; co, si = a_ / r, b_ / r; R = np.stack([np.stack([co, -si], 1), np.stack([si, co], 1)], 1); B = np.zeros((n, 2))
        for k in range(3): i, j = (k + 1) % 3, (k + 2) % 3; f = cot[:, k, None] * np.einsum('nij,nj->ni', R, X[:, i] - X[:, j]); np.add.at(B, T[:, i], f); np.add.at(B, T[:, j], -f)
        U = np.stack([lu.solve(B[:, 0]), lu.solve(B[:, 1])], 1)
    return U
def bake(F, cuv, attr, size):
    """cuv (faces,4,2) uv; attr (faces,4,k) or per vertex (n,k). Returns (size,size,k), coverage"""
    from quick import L_, FP, f4, ptr
    F = np.asarray(F); at = attr[F] if attr.ndim == 2 else attr; ix = [0, 1, 2]; iy = [0, 2, 3]; q = f4(np.concatenate([cuv[:, ix], cuv[:, iy]]).reshape(-1)); a = f4(np.concatenate([at[:, ix], at[:, iy]]).reshape(-1)); k = at.shape[2]; o = np.zeros((size, size, k), 'f4'); c = np.zeros((size, size), 'u1'); L_.bake(len(F) * 2, ptr(q), ptr(a), k, size, size, ptr(o), c.ctypes.data_as(ct.POINTER(ct.c_ubyte))); return o, c > 0
def spread(img, cov):
    """fills the gaps between islands with the nearest colour"""
    i = distance_transform_edt(~cov, return_distances=False, return_indices=True); return img[i[0], i[1]]
def height_normal(h, cm_per_px, cov=None):
    """height in cm -> normal, green up"""
    gx = np.gradient(h, axis=1) / cm_per_px; gy = -np.gradient(h, axis=0) / cm_per_px
    if cov is not None: gx = np.where(cov, gx, 0); gy = np.where(cov, gy, 0)
    n = np.stack([-gx, -gy, np.ones_like(h)], -1); return n / np.linalg.norm(n, axis=-1, keepdims=True)
def polar(P, rings, c=(0, 0)):
    """rings (K,n) of vertex ids from outside in -> uv in cm for each, radius = mean length along the surface"""
    K, n = rings.shape; r = np.zeros(K); r[-1] = np.linalg.norm(P[rings[-1]] - P[rings[-1]].mean(0), axis=1).mean()
    for k in range(K - 2, -1, -1): r[k] = r[k + 1] + max(.02, np.linalg.norm(P[rings[k]] - P[rings[k + 1]], axis=1).mean())
    per = np.linalg.norm(P[rings[0]] - P[np.roll(rings[0], -1)], axis=1); a = np.r_[0, np.cumsum(per)][:-1] / per.sum() * 2 * np.pi; return np.stack([np.cos(a) * r[:, None], np.sin(a) * r[:, None]], -1) + A(c)

def tutte(P, F, fill=()):
    """injective start: the longest boundary on an ellipse, the rest averaged. fill = loops of holes to close with a middle vertex"""
    F = np.asarray(F); n = len(P); e = edges(F); key = {}
    for a, b in e.tolist(): key[(a, b)] = 1
    nx = {a: b for a, b in key if (b, a) not in key}; loops = []; left = set(nx)
    while left:
        s_ = left.pop(); l = [s_]; v = nx[s_]
        while v != s_ and v in left: left.discard(v); l.append(v); v = nx[v]
        loops.append(l)
    loops.sort(key=lambda l: -np.linalg.norm(P[l] - P[np.roll(l, -1)], axis=1).sum()); b = np.array(loops[0]); L = np.linalg.norm(P[b] - P[np.roll(b, -1)], axis=1); t = np.r_[0, np.cumsum(L)][:-1] / L.sum() * 2 * np.pi; m = n + len(loops) - 1; r_, c_ = [e[:, 0], e[:, 1]], [e[:, 1], e[:, 0]]
    for i, l in enumerate(loops[1:]): r_ += [np.full(len(l), n + i), np.array(l)]; c_ += [np.array(l), np.full(len(l), n + i)]
    W = sp.coo_matrix((np.ones(sum(map(len, r_))), (np.concatenate(r_), np.concatenate(c_))), (m, m)).tocsr(); W.data[:] = 1; K = sp.diags(np.asarray(W.sum(1)).ravel()) - W; fx = np.zeros(m, bool); fx[b] = True; U = np.zeros((m, 2)); R = L.sum() / 6.283; U[b] = np.stack([np.cos(t) * R, np.sin(t) * R], 1); fr = ~fx; A_ = K[fr][:, fr].tocsc(); B = -K[fr][:, fx] @ U[fx]; lu = sl.splu(A_); U[fr] = np.stack([lu.solve(B[:, 0]), lu.solve(B[:, 1])], 1); return U[:n]
