"""Fast look without Blender: splats surface points of an assembly or pieces. quick.py <out> <assembly fn | sheet:name,name..> eye look lens"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bk import *; import allpieces, assemble
from PIL import Image
_T = {}
def tex(t):
    if t not in _T:
        im = Image.open(texfile(t, 'BC')); k = min(1., 2048 / im.width); im = im.resize((int(im.width * k), int(im.height * k)), Image.BOX) if k < 1 else im; a = np.asarray(im.convert('RGBA'), 'f4') / 255; a = a.copy(); a[..., :3] **= 2.2; _T[t] = a
    return _T[t]
def slotcol(m, U, C, tint, rnd):
    """The master material without its normal map."""
    d = M[m]; n = len(U); idv = (C[:, 0] + rnd) % 1; al = np.ones(n)
    if d['tex'] and texfile(d['tex'], 'BC'):
        a = tex(d['tex']); h, w = a.shape[:2]; c = a[((1 - U[:, 1]) % 1 * h).astype(int) % h, (U[:, 0] % 1 * w).astype(int) % w]; mask = c[:, 3:]; c = c[:, :3].copy(); al = mask[:, 0] if d.get('decal') else al; tn = tint if tint and d.get('tint') else d.get('tint')
        if tn: c *= 1 - mask + mask * lin(tn)
        if d.get('tint_all'): c *= lin(d['tint_all'])
        if d.get('palette'): p = A([lin(q) for q in d['palette']]); c *= p[(idv * len(p)).astype(int) % len(p)] * (.92 + .22 * (idv * 37.7 % 1))[:, None]
        else: c *= (1 - d.get('var', .1) * (.5 - idv))[:, None]
        c *= (1 - .55 * C[:, 2:3] * .8) * (.42 + .58 * C[:, 1:2])
    else: c = np.tile(lin(d.get('color', '9a8f7c')), (n, 1))
    if m == 'glass': c = np.tile(A([.05, .065, .075]), (n, 1))
    return c, al
def samples(p, dens):
    out = []
    for node in s_order(p):
        o = p.origin.get(node, np.zeros(3))
        for m, (V, Nn, U, Co, T) in p.mesh_arrays(node).items():
            a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]; cr = np.cross(b - a, c - a); L = np.linalg.norm(cr, axis=1); n = np.floor(L / 2 * dens + p.r.random(len(L))).astype(int); i = np.repeat(np.arange(len(T)), n)
            if not len(i): continue
            u, v = p.r.random((2, len(i))); f = u + v > 1; u[f], v[f] = 1 - u[f], 1 - v[f]; W3 = np.stack([1 - u - v, u, v], 1); g = lambda X: np.einsum('nkj,nk->nj', X[T[i]], W3); out.append((m, g(V) + o, cr[i] / (L[i][:, None] + 1e-12), g(U), g(Co)))
    return out
def render(rows, out, eye, look, lens, size=(1200, 800), dens=5000):
    eye, look = A(eye, float), A(look, float); f = look - eye; f /= np.linalg.norm(f); r = np.cross(f, [0, 0, 1.]); r /= np.linalg.norm(r); up = np.cross(r, f); W, H = size; k = W * lens / 36; sun = A([-.62, -.55, .72]); sun /= np.linalg.norm(sun); s1 = np.cross(sun, [0, 0, 1.]); s1 /= np.linalg.norm(s1); s2 = np.cross(s1, sun); cache = {}; acc = []; q0 = np.random.default_rng(1)
    for q in rows:
        if q['piece'] not in cache: cache[q['piece']] = samples(get(q['piece']), dens)
        R = rotz(q['rot']); rnd = q0.random()
        for m, P, N, U, C in cache[q['piece']]:
            m2 = q.get('swap', {}).get(M[m].get('group') or m, m); P = P @ R.T + (q['x'], q['y'], q['z']); N = N @ R.T; c, al = slotcol(m2 if m2 in M else m, U, C, q.get('tint', {}).get(m), rnd); ok = al > q0.random(len(al)); acc.append((P[ok].astype('f4'), N[ok].astype('f4'), c[ok].astype('f4')))
    P, N, C = (np.concatenate([a[i] for a in acc]) for i in range(3)); g = .035; a, b = P @ s1, P @ s2; e = P @ sun; ia = ((a - a.min()) / g).astype(int); ib = ((b - b.min()) / g).astype(int); n1 = ib.max() + 2; key = ia * n1 + ib; sm = np.full((ia.max() + 2) * n1, -1e9); np.maximum.at(sm, key, e); lit = e > sm[key] - .10
    d = P - eye; z = d @ f; ok = (z > .1) & ((N * -d).sum(1) > 0); d, z, N, C, lit = d[ok], z[ok], N[ok], C[ok], lit[ok]; x = (d @ r / z * k + W / 2).astype(int); y = (H / 2 - d @ up / z * k).astype(int); ok = (x >= 0) & (x < W - 1) & (y >= 0) & (y < H - 1); x, y, z, N, C, lit = x[ok], y[ok], z[ok], N[ok], C[ok], lit[ok]
    c = C * (A([.30, .36, .46]) * (.65 + .45 * N[:, 2:]) + A([1.95, 1.75, 1.45]) * (np.maximum(N @ sun, 0) * lit)[:, None]); Zb = np.full(W * H, 1e9); Im = np.zeros((W * H, 3)); Cn = np.zeros(W * H)
    for ox, oy in ((0, 0), (1, 0), (0, 1), (1, 1)): np.minimum.at(Zb, (y + oy) * W + x + ox, z)
    for ox, oy, w in ((0, 0, 1.), (1, 0, .25), (0, 1, .25), (1, 1, .1)): i = (y + oy) * W + x + ox; m = z < Zb[i] * 1.0025 + .01; np.add.at(Im, i[m], c[m] * w); np.add.at(Cn, i[m], w)
    Im = np.where(Cn[:, None] > 0, Im / np.maximum(Cn, 1e-6)[:, None], np.repeat(np.linspace(0, 1, H), W)[:, None] * A([.25, .2, .1]) + A([.38, .52, .72])); Im = Im * 1.25; Im = Im * (1 + Im / 4) / (1 + Im * .75); Image.fromarray((np.clip(Im, 0, 1).reshape(H, W, 3) ** (1 / 2.2) * 255).astype('uint8')).save(f'{SHOTS}/{out}.jpg', quality=90); print(out, len(P) // 1000, 'k points', flush=True)
if __name__ == '__main__':
    for l in open(sys.argv[1]):
        if not l.strip(): continue
        out, what, e, t, lens = l.split(); g = lambda s: [float(v) for v in s.split(',')]
        if what.startswith('sheet:'): n = what[6:].split(','); rows = [dict(piece=q, x=(i % 8 - 3.5) * float(lens.split(':')[1]), y=0, z=(1 - i // 8) * float(lens.split(':')[2]), rot=0) for i, q in enumerate(n)]; lens = lens.split(':')[0]
        else: rows = getattr(assemble, what)().rows
        render(rows, out, g(e), g(t), float(lens), dens=22000 if what.startswith("sheet") else 1100 if what.startswith('street') else 2600)
