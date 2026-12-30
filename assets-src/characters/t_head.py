import sys, os; sys.path.insert(0, os.path.dirname(__file__))
import bpy, kit, time; from geo import *; import head as h
which = sys.argv[1:] or ['m']
kit.reset(); t = time.time(); X = 0
def grid_mesh(name, f, nu, nv, off, col, flip=False):
    v, u = np.meshgrid(np.linspace(0, 1, nv + 1), np.linspace(0, 1, nu + 1), indexing='ij'); P = f(u.ravel(), v.ravel()); P = P + A([off, 0, 0]); w = nu + 1
    F = [(j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i) for j in range(nv) for i in range(nu)]; F = [q[::-1] for q in F] if flip else F
    return kit.mesh(name, to_blender(P).tolist(), F, kit.material(name + str(col), col, .5))
for w in which:
    fem = 1. if w[0] == 'f' else 0.; H = h.params(fem); k = w[2:]
    if k: H = h.morph_params(H, (h.FACES_F if fem else h.FACES_M)[k])
    hi = 6; grid_mesh('h', h.head_f(H), h.NU * hi, h.NV * hi, X, (.62, .40, .29))
    for s in (1, -1):
        e = h.eye_f(H['eye']); grid_mesh('e', lambda u, v: e(u, v) * A([s, 1, 1]), 24, 12, X, (.8, .8, .78), s < 0); g = h.ear_patch(0); grid_mesh('ear', lambda u, v: g(u, v) * A([s, 1, 1]), 40, 24, X, (.62, .38, .28), s < 0)
    X += .2
print('built', time.time() - t)
kit.preview('head_' + '_'.join(which)[:40], size=(1100, 620), views=((0, -1, .02), (-.75, -.7, .05), (-1, 0, 0)), samples=16)
