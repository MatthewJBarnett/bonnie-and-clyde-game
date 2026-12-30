"""Fastens points to the neutral head once, so that hair, brows and hats made there follow every face, and take its weights and expressions."""
from anat import *
from mathutils.bvhtree import BVHTree
from mathutils import Vector
@once
def tree():
    M = head(); P = M.S @ M.P0; F = M.F2[(M.part2 == 0)]; T = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]); return P, T, BVHTree.FromPolygons(P.tolist(), T.tolist())
def smooth_normals(P):
    """normals of the head without its small forms, for things that stand off it"""
    M = head(); n = len(P); e = adj(M.F2, n); W = sp.coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr(); W = sp.diags(1 / np.maximum(np.asarray(W.sum(1)).ravel(), 1)) @ W; N = vnormals(P, M.F2)
    for _ in range(12): N = nrm(W @ N * .7 + N * .3)
    return N
def surface(points):
    """nearest points on the neutral head: (triangle, barycentric, distance along the smooth normal, sideways rest)"""
    P, T, t = tree(); N = smooth_normals(P); ti, ba, of = [], [], []
    for q in np.asarray(points):
        c, _, i, _ = t.find_nearest(Vector(q)); a, b, d = P[T[i]]; v0, v1, v2 = b - a, d - a, np.array(c) - a; d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1; D = d00 * d11 - d01 * d01 + 1e-20; v = (d11 * d20 - d01 * d21) / D; w = (d00 * d21 - d01 * d20) / D; ti.append(i); ba.append((1 - v - w, v, w)); of.append(q - np.array(c))
    ti, ba, of = np.array(ti), np.array(ba), np.array(of); return dict(tri=T[ti], bary=ba, off=of)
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
    P, T, t = tree(); c = head().eyec; o = []
    for a, b in zip(np.ravel(x), np.ravel(z)): h = t.ray_cast(Vector((a / 100, -.4, c[2] + b / 100)), Vector((0, 1, 0)))[0]; o.append(h if h else (a / 100, -.1, c[2] + b / 100))
    return np.array([tuple(q) for q in o])
