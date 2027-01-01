"""Where the hinge, the handle and the free edge of every car door are, measured in the models: writes BCVehicleDoors.inl. Run it again when a model is new or changed.
  python3 assets-src/people/doors.py [--check]     models from BC_ART_ROOT or this checkout; --check only says whether the table is right
The origin of a door is its hinge. The handle is the outermost small piece of metal near the other edge; the doors on the right are the mirror image."""
import sys, os, re, glob, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import check_clips as c
U = os.path.join('unreal', 'BonnieClyde'); ROOT = os.path.join(HERE, '..', '..'); CARS = os.path.join(os.environ.get('BC_ART_ROOT', ROOT), U, 'SourceArt', 'vehicles'); OUT = os.path.join(ROOT, U, 'Source', 'BCVehicles', 'Private', 'BCVehicleDoors.inl')
def pieces(v, f):
    """the points of every piece that hangs together"""
    u, ix = np.unique(np.round(v, 4), axis=0, return_inverse=True); e = ix.reshape(-1)[f]; g = np.arange(len(u))
    while True: # the smallest number of a neighbour, until nothing changes
        m = g.copy(); low = g[e].min(1)
        for k in range(3): np.minimum.at(m, e[:, k], low)
        m = m[m]
        if (m == g).all(): break
        g = m
    o = np.argsort(g, kind='stable'); return np.split(u[o], np.flatnonzero(np.diff(g[o])) + 1)
def doors(path):
    """{'f' or 'r': hinge x y, handle x y z, free edge x}: centimetres, x ahead, y from the middle of the car outwards"""
    j, d = c.load(path); R = {}
    for n in j['nodes']:
        m = re.fullmatch(r'door_([fr])l', n['name'])
        if not m or 'mesh' not in n: continue
        o = np.array(n.get('translation', [0, 0, 0]), float); P = [(c.read(j, d, p['attributes']['POSITION']) + o, c.read(j, d, p['indices']).reshape(-1, 3).astype(int)) for p in j['meshes'][n['mesh']]['primitives']]; z = np.concatenate([v[:, 2] for v, _ in P]); edge = z.min() if abs(z.min() - o[2]) > abs(z.max() - o[2]) else z.max(); Q = []
        for v, f in P:
            near = (np.abs(v[:, 2] - edge) < .30) & (v[:, 1] > .8); Q += [q for q in (pieces(v, f[near[f].all(1)]) if near[f].all(1).any() else []) if len(q) >= 8 and np.ptp(q, axis=0).max() < .22 and np.abs(q[:, 2].mean() - edge) < .24]
        Q = [q for q in Q if np.abs(q[:, 0]).max() > abs(o[0]) - .12] # not one on the inner side
        if not Q: print('no handle:', os.path.basename(path), n['name']); continue
        q = max(Q, key=lambda q: np.abs(q[:, 0]).max()); h = (q.min(0) + q.max(0)) / 2; R[m[1]] = [round(float(x) * 100, 1) for x in (o[2], abs(o[0]), h[2], abs(h[0]), h[1], edge)]
    return R
if __name__ == '__main__':
    T = ['// Doors as they are in the models. Written by assets-src/people/doors.py, not by hand. Included in BCVehicleSpecs.cpp above Build.', '// Centimetres in the space of the vehicle: X ahead, Y from the middle outwards, Z up. The doors on the right are the mirror image.', 'struct FMeasuredDoor', '{', '\tconst TCHAR* Id;', '\tbool bBack;', '\tfloat HingeX, HingeY, HandleX, HandleY, HandleZ, EdgeX;', '};', '', 'const FMeasuredDoor MeasuredDoors[] = {']; f = lambda x: '%.1ff' % x
    for p in sorted(glob.glob(os.path.join(CARS, '*.glb'))):
        n = os.path.basename(p)[:-4]
        if re.search(r'_(burnt|damage|lite|far\d)$', n): continue
        for k, r in sorted(doors(p).items()): T.append('\t{ TEXT("%s"), %s, %s },' % (n, 'true' if k == 'r' else 'false', ', '.join(map(f, r))))
    T = '\n'.join(T + ['};', ''])
    if '--check' in sys.argv: same = os.path.exists(OUT) and open(OUT).read() == T; print('doors: the table', 'is right' if same else 'is NOT what the models say'); sys.exit(not same)
    open(OUT, 'w').write(T); print(T)
