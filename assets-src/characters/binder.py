"""Fastens points to the neutral head once, so that hair, brows and hats made there follow every face, and take its weights and expressions."""
from anat import *
from geom import Tree
@once
def tree():
    M = head(); P = M.S @ M.P0; F = M.F2[(M.part2 == 0)]; T = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]); return P, T, Tree(P, T)
def smooth_normals(P):
    """normals of the head without its small forms, for things that stand off it"""
    M = head(); n = len(P); e = adj(M.F2, n); W = sp.coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr(); W = sp.diags(1 / np.maximum(np.asarray(W.sum(1)).ravel(), 1)) @ W; N = vnormals(P, M.F2)
    for _ in range(12): N = nrm(W @ N * .7 + N * .3)
    return N
def surface(points):
    """nearest points on the neutral head: (triangle, barycentric, distance along the smooth normal, sideways rest)"""
    P, T, t = tree(); q = np.asarray(points, 'f8'); f, w, c, _ = t.near(q); return dict(tri=T[f], bary=w.astype('f8'), off=q - c)
def frame_of(P, b):
    """a turning frame of the head under each point"""
    a, q, d = P[b['tri'][:, 0]], P[b['tri'][:, 1]], P[b['tri'][:, 2]]; x = nrm(q - a); n = nrm(np.cross(q - a, d - a)); return np.stack([x, n, np.cross(x, n)], 2)
def follow(b, P):
    """the same points on another head P (refined vertices)"""
    P0 = tree()[0]; w = b['bary'][..., None]; at = (P[b['tri']] * w).sum(1); s = P[:, 0].std() / P0[:, 0].std(); return at + b['off'] * s
def carry(b, X):
    """any per-vertex values of the refined head (n,k) at the fastened points"""
    return (X[b['tri']] * b['bary'][..., None]).sum(1)
def front(x, z):
    """points on the front of the neutral head at x, z in cm from between the eyes"""
    c = head().eyec; O = np.stack([np.ravel(x) / 100, np.full(np.size(x), -.4), c[2] + np.ravel(z) / 100], 1); t, f, _ = tree()[2].ray(O, A(0, 1, 0)); return O + A(0, 1, 0) * np.where(f < 0, .3, t)[:, None]
