"""Fast check without Blender: splats sampled surface points. quick.py out a,b,c [height_px] [zoom] ; meshes side by side at true relative scale."""
from surfaces import *
import small
def splat(x, mats, S, h_px, W, H, ox, elev=.12, az=.0):
    rng = np.random.default_rng(0); p = x.p @ rotz(az).T; n = x.n @ rotz(az).T; a, b, c = (p[x.f[:, i]] for i in range(3)); area = np.linalg.norm(np.cross(b - a, c - a), axis=1) / 2 * S * S; k = np.minimum(rng.poisson(area * 1.6 + .25), 40000); t = np.repeat(np.arange(len(k)), k); u = rng.random((len(t), 2)); s = np.sqrt(u[:, :1]); w = np.c_[1 - s, s * (1 - u[:, 1:]), s * u[:, 1:]]; f = x.f[t]; I3 = lambda v: (v[f] * w[..., None]).sum(1); P = I3(p); N = nz(I3(n)); U = I3(x.u); fl = N[:, 1] > .05; col = np.zeros((len(t), 3))
    for i, m in enumerate(mats):
        q = x.m[t] == i
        if not q.any(): continue
        im = np.asarray(Image.open(os.path.join(TEX, MATS[m]['tex'] + '_C.jpg')).resize((1024, 1024), 3)).astype(float) / 255; v = U[q].copy(); v[:, 1] -= .5 * (fl[q] & MATS[m]['leaf']); col[q] = im[((1 - v[:, 1]) % 1 * 1023).astype(int), (v[:, 0] % 1 * 1023).astype(int)] ** 2.2
    lf = np.array([MATS[m]['leaf'] for m in mats])[x.m[t]]; N = np.where((lf & fl)[:, None], -N, N); L = nz([-.5, -.55, .75]); d = N @ L; lam = np.clip(d, 0, 1) + np.where(lf, .35 * np.clip(-d, 0, 1), 0); col = col * (lam * 2.4 + .5 + .25 * N[:, 2])[:, None] * (I3(x.c)[:, 2] ** 1.0)[:, None]; X = (ox + P[:, 0] * S).astype(int); Y = (h_px - (P[:, 2] * math.cos(elev) + P[:, 1] * math.sin(elev)) * S).astype(int); D = P[:, 1] * math.cos(elev) - P[:, 2] * math.sin(elev); return X, Y, D, col
def sheet(out, names, hpx=700, S=None, elev=.12):
    I = [cached(n) for n in names]; hh = max(i[0].p[:, 2].max() + abs(i[0].p[:, 1]).max() * math.sin(elev) for i in I); S = S or (hpx - 40) / hh; X = 20; A = []; sk = max(abs(i[0].p[:, 1]).max() for i in I) * math.sin(elev) * S + 20
    for x, m in I: lo, hi = x.p[:, 0].min(), x.p[:, 0].max(); A.append(splat(x, m, S, hpx, 0, 0, X - lo * S, elev)); X += (hi - lo) * S + 15
    W = int(X); H = int(hpx + sk); im = np.zeros((H, W, 3)) + np.array([.5, .6, .72]); im[int(hpx - 20):] = [.33, .28, .2]
    x, y, d, c = (np.concatenate([a[i] for a in A]) for i in range(4)); g = (x >= 0) & (x < W) & (y >= 0) & (y < H); o = np.argsort(-d[g]); im[y[g][o], x[g][o]] = c[g][o]; Image.fromarray((np.clip(im, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).save(os.path.join(ROOT, 'shots', 'blender', f'nature_q_{out}.png')); print(W, H)
if __name__ == '__main__' and ':' not in sys.argv[2]: sheet(sys.argv[1], sys.argv[2].split(','), int(sys.argv[3]) if len(sys.argv) > 3 else 700, None, float(sys.argv[4]) if len(sys.argv) > 4 else .12)
def crop(out, items, px=640):
    """items: name:cx:cz:width. Orthographic close views from the front, one tile each."""
    T = []
    for it in items:
        n, cx, cz, w = it.split(':'); cx, cz, w = float(cx), float(cz), float(w); x, m = cached(n); c = x.p[x.f].mean(1); k = (abs(c[:, 0] - cx) < w * .6) & (abs(c[:, 2] - cz) < w * .6); y = M(*x.a[:4], x.f[k], x.m[k]); S = px / w; X, Y, D, C = splat(y, m, S, px / 2 + cz * S, 0, 0, px / 2 - cx * S, 0.); g = (X >= 0) & (X < px) & (Y >= 0) & (Y < px); im = np.zeros((px, px, 3)) + [.5, .6, .72]; o = np.argsort(-D[g]); im[Y[g][o], X[g][o]] = C[g][o]; T.append(im)
    Image.fromarray((np.clip(np.concatenate(T, 1), 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).save(os.path.join(ROOT, 'shots', 'blender', f'nature_q_{out}.png'))
if len(sys.argv) > 2 and ':' in sys.argv[2]: crop(sys.argv[1], sys.argv[2].split(','))
