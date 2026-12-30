"""Looks at people without Blender. python look.py <name> <id,id,..> [size] [full|bust|face|legs|hand|torso|..] [yaw,yaw,..] -> shots/blender/characters/<name>.png"""
import sys; from build import *
def region(p, k):
    h = p.height; j = p.bones; q = {'full': (A(0, 0, h * .5), .97), 'bust': (A(0, -.02, h * .885), .22), 'face': (A(0, -.05, h * .925), .125), 'legs': (A(0, 0, .30), .36), 'feet': (A(0, -.02, .10), .20), 'torso': (A(0, 0, h * .70), .42), 'hand': (np.array(j['hand_l'][1]) + A(.05, 0, -.05), .13), 'eye': (A(.03, -.08, h * .932), .045)}; return q[k]
if __name__ == '__main__':
    a = sys.argv[1:]; n, who = a[0], a[1].split(','); size = int(a[2]) if len(a) > 2 else 512; rg = (a[3] if len(a) > 3 else 'full').split(','); yaw = [float(v) for v in (a[4] if len(a) > 4 else '25').split(',')]; parts, vs = [], []
    for k, i in enumerate(who):
        D = describe(i); ps = outfit(D, size); p = D['person']
        for q in ps: q['P'] = q['P'] + A(k * 3., 0, 0)
        parts += ps; print(i, D['preset'], D['origin'], D['age'], [w[0] + str(w[1]) for w in D['wear']], flush=True)
        for g in rg:
            for y in yaw: c, r = region(p, g); vs.append((y, 3, c + A(k * 3., 0, 0), r))
    w = 420 if rg == ['full'] else 520; glance(n, parts, vs, (0, 0, 0), 1, size=(w, 800 if rg == ['full'] else 560), spp=int(os.environ.get('SPP', 10)))
