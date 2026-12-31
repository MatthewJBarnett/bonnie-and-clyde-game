"""The last fitting. Clothes are cut round a body whose arms stand away from it, but people are seen with their arms down. So the garment is bent into that stance, corrected there, and bent back:
a nearly straight padded shoulder with a clear corner, a sleeve that hangs from it no wider than it was cut, a waist. All in Clyde's size (wardrobe.py)."""
import numpy as np
from figure import ss, nrm
A = np.array
def rot_to(a, b):
    a, b = nrm(a), nrm(b); v = np.cross(a, b); c = a @ b; K = A([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + K + K @ K / (1 + c)
def about(R, p): M = np.eye(4); M[:3, :3] = R; M[:3, 3] = p - R @ p; return M
def hang(B, drop=11.):
    """moves of the arm bones when the arms hang, and the places of the joints then"""
    T, J = {}, {}
    for s, sg in (('l', 1), ('r', -1)):
        a = np.radians(sg * drop); R = A([[np.cos(a), 0, np.sin(a)], [0, 1, 0], [-np.sin(a), 0, np.cos(a)]]); S = about(R, B['shoulder_' + s][1]); m = lambda M, p: M[:3, :3] @ p + M[:3, 3]; u, e, h = (m(S, B[b + s][1]) for b in ('upper_arm_', 'lower_arm_', 'hand_'))
        U = about(rot_to(e - u, A([sg * .13, .02, -1.])), u) @ S; e2, h2 = m(U, B['lower_arm_' + s][1]), m(U, B['hand_' + s][1]); L = about(rot_to(h2 - e2, A([sg * .03, -.22, -1.])), e2) @ U; T['shoulder_' + s], T['upper_arm_' + s], T['lower_arm_' + s] = S, U, L; J[s] = (u, e2, m(L, B['hand_' + s][1]))
        for n in B:
            if n.endswith('_' + s) and n[:4] in ('hand', 'fing', 'thum'): T[n] = L
    return T, J
def blend(W, T, n):
    M = np.zeros((n, 4, 4)); tot = np.zeros(n)
    for b, w in W.items(): M += np.asarray(w)[:, None, None] * T.get(b, np.eye(4))[None]; tot += w
    return M / np.maximum(tot, 1e-6)[:, None, None]

def fit(w, V, W, coat=True, corner=.030, pad=.056, sleeve=(.064, .056, .051, .047), slope=.012, waist=.0):
    """V: vertices of the garment, W: its bone weights. corner: how far the shoulder reaches beyond the joint; pad: its height over the joint; sleeve: radius at the head, under the arm, elbow, cuff; waist: taken in, as a part of the radius"""
    T, J = hang(w.B); M = blend(W, T, len(V)); H = np.c_[V, np.ones(len(V))]; P = np.einsum('nij,nj->ni', M, H)[:, :3]; arm = sum(v for n, v in W.items() if n[:9] in ('upper_arm', 'lower_arm') or n[:4] in ('hand', 'fing', 'thum')); arm = np.zeros(len(V)) + arm; nk = w.B['neck'][1]
    if waist: z = P[:, 2]; cy = w.form.hull.cyat(np.maximum(z, .72)); k = 1 - waist * np.exp(-((z - 1.065) / .075) ** 2) * (1 - ss(.1, .4, arm)); P[:, 0] *= k; P[:, 1] = cy + (P[:, 1] - cy) * k
    for s, sg in (('l', 1), ('r', -1)):
        u, e, h = J[s]; X = P[:, 0] * sg; mine = X > .05; la, lb = np.linalg.norm(e - u), np.linalg.norm(h - e); da, db = nrm(e - u), nrm(h - e); low = (P - e) @ db > 0; t = np.where(low, la + (P - e) @ db, (P - u) @ da); c = np.where(low[:, None], e + db * np.clip((P - e) @ db, 0, lb + .03)[:, None], u + da * np.clip((P - u) @ da, 0, la)[:, None]); d = P - c; r = np.linalg.norm(d, axis=1); R = np.interp(t, [0, .10, la, la + lb], sleeve)
        k = ss(.35, .75, arm) * mine * ss(-.01, .05, t); a = .72 * R; r2 = np.where(r > a, a + (R - a) * np.tanh((r - a) / np.maximum(R - a, 1e-4)), r); P += d * (r2 / np.maximum(r, 1e-6) - 1)[:, None] * k[:, None]; X = P[:, 0] * sg
        if not coat: continue
        xs = u[0] * sg + corner; zs = u[2] + pad; bins = np.linspace(.075, xs + .02, 26); top = A([P[(np.abs(X - b) < .010) & (P[:, 2] > u[2] - .06)][:, 2].max() if ((np.abs(X - b) < .010) & (P[:, 2] > u[2] - .06)).any() else np.nan for b in bins]); ok = ~np.isnan(top); top = np.interp(bins, bins[ok], top[ok]); zn = top[0]; line = zn + (max(min(zs, zn - slope), zn - .024) - zn) * (bins - bins[0]) / (xs - bins[0]); dz = np.interp(X, bins, line - top); on = ss(.070, .10, X) * ss(xs + .022, xs + .002, X) * ss(-.085, -.010, P[:, 2] - np.interp(X, bins, top)); P[:, 2] += dz * on
        X = P[:, 0] * sg; over = np.maximum(X - xs, 0); near = ss(u[2] - .20, u[2] - .05, P[:, 2]); P[:, 0] -= sg * over * .80 * near  # nothing bulges beyond the corner
        edge = np.exp(-((P[:, 0] * sg - xs) / .011) ** 2) * ss(.02, .05, P[:, 2] - u[2]); P[:, 2] += .0065 * edge
    Q = np.linalg.solve(M, np.c_[P, np.ones(len(P))][:, :, None])[:, :, 0]; return Q[:, :3] / Q[:, 3:4]
