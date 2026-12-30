"""Many faces quickly, without clothes: python facegrid.py <name> <id,id,..> [size] [yaw]"""
import sys; from build import *
if __name__ == '__main__':
    who = sys.argv[2].split(','); size = int(sys.argv[3]) if len(sys.argv) > 3 else 512; yaw = float(sys.argv[4]) if len(sys.argv) > 4 else 24; parts = []; vs = []
    for k, i in enumerate(who):
        D = describe(i); D['look'] = {**L0, **D['look']}; ps = face(D, size); R = D['R']; H = [hair.grow(D, R, h, name='hair' if h[0] != 'beard' else 'beard') for h in D['hair']]
        if D.get('hat'):
            f, a, c = D['hat'][:3]; J = getattr(hats, f)(**a); JP = hats.fit(J, R); H = hats.tuck(D, R, H, J); N = vnormals(JP, J.F); lk = fabric.look(J, c, 512, JP - JP.mean(0)); lk['name'] = 'h'; ps.append(part('hat', JP, J.F, lk, J.uvn, N))
        if D.get('extras'): import extras; D['extras'] = [x for x in D['extras'] if (x if isinstance(x, str) else x[0]) not in ('badge', 'chain', 'pearls')]; ps += extras.make(D, R, D['person'])
        e = eye_place(D['person'], 1)[0] * A(0, 0, 1)
        for q in ps + H: q['P'] = q['P'] + A(k * 2., 0, 0); parts.append(q)
        vs.append((yaw, 2, A(k * 2., -.06, e[2] - .012), .155)); print(i, D['age'], D['origin'], flush=True)
    if '-d' in sys.argv: glance(sys.argv[1], parts, [(v[0], 1, v[2], .150) for v in vs], (0, 0, 0), 1, size=(560, 700), spp=16, lens=85, sky=.62, key=.80, bg=(.34, .36, .37), keydir=(-1.1, 1.5, 2.2)); sys.exit()
    glance(sys.argv[1], parts, vs, (0, 0, 0), 1, size=(300, 380), spp=8)
