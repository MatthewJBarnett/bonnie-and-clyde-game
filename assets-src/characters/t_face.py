import sys, time; t = time.time(); from skin import *; from eyes import *; import quick
def assemble(Lk, M, H, tex, look, iris='brown', off=(0, 0, 0), wig=None):
    off = A(off); U = layout(); m = Lk.mat((1, 1, 1), .5, .75, .85, 0, tex['rgb'], tex['nrm'], np.dstack([tex['rough'], tex['rough'] * 0 + 1])); Lk.add(M['P'] + off, M['F'], m, uv=U['uv'])
    P, F, uv, Pc, Fc = eyeball(H['eye_r']); e = Lk.mat((1, 1, 1), .25, .35, .3, rgb=iris_tex(iris, look.get('seed', 1), 768, look.get('age', .3))); hc = A(look.get('hair', L0['hair'])); g = Lk.mat(tuple(hc * .55), .5, 0, .6); w = Lk.mat((.5, .42, .38), .05, 0, 2); hm = Lk.mat(tuple(mix(hc, A(.4, .39, .37), look.get('grey', 0) * .8)), .45, 0, .8)
    for s in (1, -1): Lk.add(P * A(s, 1, 1) + A(H['eye_x'] * s, H['eye_f'], 0) + off, F if s == 1 else F[:, ::-1], e, uv=uv)
    ls, _ = lashes(M, 1, 1 + .15 * H['fem']); tp, tf, _ = tearline(M); b = browhairs(M, H, None, 3, look.get('brow', 1))
    for s in (1, -1):
        for p, f, _ in ls: Lk.add(p * A(s, 1, 1) + off, f, g)
        Lk.add(tp * A(s, 1, 1) + off, tf, w); Lk.add(b[0] * A(s, 1, 1) + off, b[1], hm)
    return hm
if __name__ == '__main__':
    H = dict(P0); look = dict(seed=3); iris = 'blue'
    for a in sys.argv[2:]:
        if '=' in a:
            k, v = a.split('=')
            if k == 'iris': iris = v
            elif k in H and k != 'age': H[k] = float(v)
            else: look[k] = v if k == 'tone' else float(v)
    M = nostrils(build(H)); print('mesh', time.time() - t); tex = paint(H, look, int(__import__('os').environ.get('TEX', 2048))); print('skin', time.time() - t); L = quick.Look(); assemble(L, M, H, tex, look, iris)
    V = [(0, 0), (40, 0)] if '-c' not in sys.argv else [(0, 0, (0, 8, -.2), 6), (35, 5, (3.1, 8, 0), 2.6), (20, 0, (0, 9, -6), 4.5)]
    L.shoot(sys.argv[1], V, (0, 0, -2.5), 15, size=(760, 950) if '-c' not in sys.argv else (640, 640), spp=16); print(time.time() - t)
