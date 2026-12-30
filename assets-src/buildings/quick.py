"""Fast look without Blender: splats surface points of an assembly or pieces. quick.py <out> <assembly fn | sheet:name,name..> eye look lens"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bk import *; import allpieces, assemble
def samples(p, dens):
    P, N, C = [], [], []
    for node in s_order(p):
        o = p.origin.get(node, np.zeros(3))
        for m, (V, Nn, U, Co, T) in p.mesh_arrays(node).items():
            a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]; ar = np.linalg.norm(np.cross(b - a, c - a), axis=1) / 2; n = np.floor(ar * dens + p.r.random(len(ar))).astype(int); i = np.repeat(np.arange(len(T)), n)
            if not len(i): continue
            u, v = p.r.random((2, len(i))); f = u + v > 1; u[f], v[f] = 1 - u[f], 1 - v[f]; P.append(a[i] + (b - a)[i] * u[:, None] + (c - a)[i] * v[:, None] + o); fn = np.cross(b - a, c - a); fn /= np.linalg.norm(fn, axis=1)[:, None] + 1e-12; N.append(fn[i]); C.append(np.broadcast_to(A(avg_color(m)), (len(i), 3)) * (.35 + .65 * Co[T[i, 0], 1:2]) if m != 'glass' else np.broadcast_to(A([.10, .13, .15]), (len(i), 3)))
    return np.concatenate(P), np.concatenate(N), np.concatenate(C)
def render(rows, out, eye, look, lens, size=(1200, 800), dens=5000):
    eye, look = A(eye, float), A(look, float); f = look - eye; f /= np.linalg.norm(f); r = np.cross(f, [0, 0, 1.]); r /= np.linalg.norm(r); u = np.cross(r, f); W, H = size; k = W * lens / 36; Zb = np.full(W * H, 1e9); Im = np.zeros((W * H, 3)); Im[:] = (.55, .66, .8); sun = A([-.55, -.6, .65]); sun /= np.linalg.norm(sun); cache = {}
    for q in rows:
        if q['piece'] not in cache: cache[q['piece']] = samples(get(q['piece']), dens)
        P, N, C = cache[q['piece']]; R = rotz(q['rot']); P = P @ R.T + (q['x'], q['y'], q['z']); N = N @ R.T; b = q.get('swap', {}).get('brick'); C = C * (A(avg_color(b)) / A(avg_color('brick_red')) if b and q['piece'].startswith('brick') else 1); d = P - eye; z = d @ f; ok = (z > .1) & ((N * -d).sum(1) > 0); d, z, N, C = d[ok], z[ok], N[ok], C[ok]; x = (d @ r / z * k + W / 2).astype(int); y = (H / 2 - d @ u / z * k).astype(int); ok = (x >= 0) & (x < W - 1) & (y >= 0) & (y < H - 1); x, y, z, N, C = x[ok], y[ok], z[ok], N[ok], C[ok]; c = C * (.28 + .12 * N[:, 2:] + .85 * np.maximum(N @ sun, 0)[:, None])
        for ox, oy in ((0, 0), (1, 0), (0, 1), (1, 1)): i = (y + oy) * W + x + ox; o = np.argsort(-z); i2, z2, c2 = i[o], z[o], c[o]; m = z2 < Zb[i2] + 0; i2, z2, c2 = i2[m], z2[m], c2[m]; Zb[i2] = np.minimum(z2, Zb[i2]); Im[i2] = c2
    from PIL import Image
    Image.fromarray((np.clip(Im, 0, 1).reshape(H, W, 3) ** (1 / 2.2) * 255).astype('uint8')).save(f'{SHOTS}/{out}.jpg', quality=88); print(out)
if __name__ == '__main__':
    for l in open(sys.argv[1]):
        if not l.strip(): continue
        out, what, e, t, lens = l.split(); g = lambda s: [float(v) for v in s.split(',')]
        if what.startswith('sheet:'): n = what[6:].split(','); rows = [dict(piece=q, x=(i % 8 - 3.5) * float(lens.split(':')[1]), y=0, z=(1 - i // 8) * float(lens.split(':')[2]), rot=0) for i, q in enumerate(n)]; lens = lens.split(':')[0]
        else: rows = getattr(assemble, what)().rows
        render(rows, out, g(e), g(t), float(lens), dens=9000 if what.startswith('sheet') else 2600)
