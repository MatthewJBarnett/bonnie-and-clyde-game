import sys; from headmesh import *; from people import *; import quick
names = list(HEADS) if len(sys.argv) < 3 else sys.argv[2:]; n = len(names); cols = 9 if n > 9 else n
for part in range(0, n, 9):
    L = quick.Look(); c = L.mat((.5, .37, .29), .5, .6); e = L.mat((.6, .57, .52), .12, 0); B, F = quick.ball(1.2)
    for i, nm in enumerate(names[part:part + 9]):
        H = params(nm); M = nostrils(build(H, 1, 12)); C = 1 - np.clip(M['lip'], 0, 1)[:, None] * A(.15, .4, .4); P = uneven(M['P'], H.get('seed', i + 1))
        for j, ya in enumerate((0, .75)): R = A([[math.cos(ya), math.sin(ya), 0], [-math.sin(ya), math.cos(ya), 0], [0, 0, 1]]); o = A(i * 21 - (min(9, n) - 1) * 10.5, 0, -30 * j); L.add(P @ R + o, M['F'], c, col=C); [L.add((B + A(H['eye_x'] * s, H['eye_f'], 0)) @ R + o, F, e, col=np.where((B[:, 1] > 1.04)[:, None], (.12, .08, .05), (1, 1, 1))) for s in (1, -1)]
    L.shoot(sys.argv[1] + str(part // 9), [(0, 0)], (0, 0, -19), 28, size=(1900, 620), spp=6, lens=135, key=.6)
