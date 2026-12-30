import sys, time; t = time.time(); from headmesh import *; import look
H = dict(P0); [H.update({k: float(v)}) for k, v in (a.split('=') for a in sys.argv[2:])]
M = nostrils(build(H)); print('verts', len(M['P']), 'build', time.time() - t, 'nan', np.isnan(M['P']).sum())
look.scene((640, 800), 16); o = look.obj('h', M['P'], M['F'], look.mat('clay', (.6, .5, .43), .5)); 
R = 1.2; a = np.linspace(0, 2 * np.pi, 33)[:-1]; b = np.linspace(0, np.pi, 17)
E = A([[math.sin(x) * math.cos(y) * R, math.cos(x) * R, math.sin(x) * math.sin(y) * R] for x in b for y in a]); EF = [(i * 32 + j, i * 32 + (j + 1) % 32, (i + 1) * 32 + (j + 1) % 32, (i + 1) * 32 + j) for i in range(16) for j in range(32)]
for s in (1, -1): look.obj('e', E + A(H['eye_x'] * s, H['eye_f'], 0), EF, look.mat('eye', (.8, .8, .78), .15))
look.studio((0, 0, -.03), .17); V = [(0, 0), (38, 0), (90, 0)]
if '-w' in sys.argv[1]: pass
look.shoot(sys.argv[1], V, (0, -.01, -.035), .175)
