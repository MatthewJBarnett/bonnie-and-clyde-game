import sys, time; t = time.time(); from headmesh import *; import quick
H = dict(P0); [H.update({k: float(v)}) for k, v in (a.split('=') for a in sys.argv[2:] if '=' in a)]
M = nostrils(build(H)); print('verts', len(M['P']), 'build', time.time() - t, 'nan', np.isnan(M['P']).sum())
L = quick.Look(); c = L.mat((.55, .42, .34), .48, .6); l = np.clip(M['lip'], 0, 1)[:, None]; C = 1 - l * A(.25, .5, .5); L.add(M['P'], M['F'], c, col=C) if '-f' not in sys.argv else L.add(M['P'][M['F'].ravel()], np.arange(M['F'].size).reshape(-1, 4), c, N=normals(M['P'], M['F'])[M['F'].ravel()], col=np.repeat(np.random.rand(len(M['F']), 1) * .8 + .4, 4, 0) * A([[1, 1, 1]])); e = L.mat((.75, .72, .68), .12, 0); i = L.mat((.05, .04, .03), .1)
B, F = quick.ball(H['eye_r'])
for s in (1, -1): L.add(B + A(H['eye_x'] * s, H['eye_f'], 0), F, e, col=np.where((B[:, 1] > 1.2 * math.cos(math.asin(.59 / 1.2)))[:, None], (.12, .08, .05), (1, 1, 1)))
V = [(0, 0), (40, 0), (90, 0)]
if '-e' in sys.argv: V = [(0, 0, (0, 8, 0), 5.5), (30, 5, (3, 8, 0), 3), (0, -20, (0, 9, -6), 5)]
if '-m' in sys.argv: V = [(0, 0, (0, 9, -6.5), 4), (90, 0, (0, 9.5, -5), 5), (35, -15, (0, 10, -5.5), 4)]
if '-b' in sys.argv: V = [(125, 5, (7, 0, -1.3), 4.5), (85, 0, (7, 0, -1.3), 4.5), (15, -35, (0, 10, -5), 4)]
L.shoot(sys.argv[1], V, (0, 0, -3.5), 17.5); print(time.time() - t)
