"""Renders review pictures of cached meshes (.tmp/nature). tools/blender.sh assets-src/nature/review.py full|trunk|leaf:<name> ...  or  row:<name>:a,b,c:<spacing>"""
from surfaces import *
import small
def full(n, mode):
    x, mats = cached(n); P = x.p; h = P[:, 2].max(); w = np.abs(P[:, :2]).max()
    if mode == 'full': D = max(h * 1.6, w * 2.7) + 1.5; shot(n, [(x, mats)], (0, -D, 1.7), (0, 0, h * .48), 40, (760, 760), 20, man=(w * .4 + .6, -w * .3 - 1))
    if mode == 'trunk': r = np.hypot(*P[(P[:, 2] > 1.2) & (P[:, 2] < 1.4) & (np.hypot(P[:, 0], P[:, 1]) < 1.6)][:, :2].T).mean() if h > 4 else .1; shot(n + '_trunk', [(x, mats)], (r * 2 + 1.0, -2.6 - r * 2, 1.5), (0, 0, 1.15), 32, (800, 640), 24, man=False)
    if mode == 'leaf': L = P[np.unique(x.f[x.m >= 2])]; k = L[np.argmin(L[:, 1] + np.abs(L[:, 2] - h * .45) * .5 + np.abs(L[:, 0]) * .4)]; shot(n + '_leaf', [(x, mats)], tuple(k + np.array([.35, -1.3, -.15])), tuple(k), 45, (800, 640), 32, man=False)
for a in sys.argv[1:]:
    q = a.split(':')
    if q[0] == 'row':
        its = [cached(n) for n in q[2].split(',')]; X = 0; L = []; sp = float(q[3]) if len(q) > 3 else 1.1
        for x, m in its: lo, hi = x.p[:, 0].min(), x.p[:, 0].max(); L.append((x, m, (X - lo, 0, 0))); X += (hi - lo) * sp
        h = max(i[0].p[:, 2].max() for i in its); D = max(X * 1.25, h * 1.9) * 1.05; shot(q[1], L, (X / 2, -D, max(D * float(q[4] if len(q) > 4 else .35), h * .6)), (X / 2, 0, h * .42), 45, (1000, 560), 28, man=False, ground=q[5] if len(q) > 5 else 'soil')
    else: full(q[1], q[0])
