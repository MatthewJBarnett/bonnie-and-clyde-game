"""How the cloth hangs on the bones, for finished bodies: skirts, dresses, aprons and long coats span the gap between the legs, and a raised arm no longer takes the side of the coat along.
  python3 assets-src/people/drape.py [--art <checkout with SourceArt>] [--folder characters] --out <folder> [id ..]     body.glb and the lighter levels, as copies
Needs numpy and scipy, no Blender and no Unreal."""
import os, sys, glob, json, struct, argparse, multiprocessing, numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from scipy import sparse
from scipy.spatial import cKDTree
import check_clips
AROUND, EVEN, SHIN = .15, 60, .85  # m round the armhole; rounds of evening out; how much of the shin the hem takes (theirs .55, and shins came through when these women sit)
CT = {5121: 'u1', 5123: 'u2', 5125: 'u4', 5126: 'f4'}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def view(j, b, i):
    a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; t = np.dtype(CT[a['componentType']]); n = NC[a['type']]
    return np.ndarray((a['count'], n), t, b, v.get('byteOffset', 0) + a.get('byteOffset', 0), (v.get('byteStride') or t.itemsize * n, t.itemsize))
def bones(j, b):
    """names of the bones, and where they are at rest"""
    q = j['skins'][0]; a = j['accessors'][q['inverseBindMatrices']]; v = j['bufferViews'][a['bufferView']]; M = np.frombuffer(b, 'f4', a['count'] * 16, v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, 4, 4).transpose(0, 2, 1); return [j['nodes'][i]['name'] for i in q['joints']], np.linalg.inv(M.astype(float))[:, :3, 3]
def pieces(j, b):
    for n in j['nodes']:
        if 'mesh' not in n or 'skin' not in n: continue
        for p in j['meshes'][n['mesh']]['primitives']:
            a = p['attributes']
            if 'JOINTS_0' in a: yield (j['materials'][p['material']]['name'].lower() if 'material' in p else '') + ' ' + n.get('name', ''), view(j, b, a['POSITION']), view(j, b, p['indices']).reshape(-1, 3).astype(int), view(j, b, a['JOINTS_0']), view(j, b, a['WEIGHTS_0'])
def full(q, w, n):
    s = np.iinfo(w.dtype).max if w.dtype.kind == 'u' else 1.; G = np.zeros((len(w), n)); np.add.at(G, (np.arange(len(w))[:, None], q.astype(int)), w / s); return G / np.maximum(G.sum(1, keepdims=True), 1e-9)
def store(G, q, w, k):
    """the four strongest bones back into the file"""
    o = np.argsort(-G[k], 1)[:, :4]; v = np.take_along_axis(G[k], o, 1); v[v < .004] = 0; v /= np.maximum(v.sum(1, keepdims=True), 1e-9); o[v == 0] = 0; q[k] = o
    if w.dtype.kind == 'f': w[k] = v
    else: m = np.iinfo(w.dtype).max; r = np.round(v * m).astype(int); r[:, 0] += m - r.sum(1); w[k] = r
def skirt(path): return any(w in m['name'].lower() for m in check_clips.load(path)[0]['materials'] for w in ('dress', 'skirt', 'housecoat', 'apron', 'robe', 'cassock', 'habit'))
def drape(path, out, spread=.10, follow=.90, add=.026, back=.033, long=.090):
    """leg_weights, room and off_arm of assets-src/cast/wardrobe.py (contributor 2), by place alone, for a body that is finished. Theirs is .06 from the middle; the coarser cloth here needs .10, or single rows of points are drawn out"""
    raw = bytearray(open(path, 'rb').read()); n = struct.unpack('<I', raw[12:16])[0]; j = json.loads(raw[20:20 + n]); b = memoryview(raw)[28 + n:]
    if j['asset'].get('extras', {}).get('drape'): raise SystemExit(path + ' has been through this already')
    j['asset'].setdefault('extras', {})['drape'] = 1
    names, R = bones(j, b); ix = {n: k for k, n in enumerate(names)}; K = len(names); hip, knee = R[ix['upper_leg_l'], 1], R[ix['lower_leg_l'], 1]; size = hip / .871
    ul, ur, ll, lr = (ix[k] for k in ('upper_leg_l', 'upper_leg_r', 'lower_leg_l', 'lower_leg_r')); legs = [ul, ur, ll, lr] + [ix[k + e] for k in ('foot', 'toe') for e in ('_l', '_r') if k + e in ix]; arms = [i for i, s in enumerate(names) if s.startswith(('hand', 'lower_arm', 'upper_arm', 'finger', 'thumb'))]; core = [ix[k] for k in ('chest', 'spine', 'hips')]
    P = list(pieces(j, b)); S = []; cloth = lambda m: not (m.startswith(('skin', 'hair', 'eye', 'leather', 'teeth')) or 'shoes' in m); below = lambda m: any(w in m for w in ('skin_body', 'stocking', 'trousers', 'overalls', 'pants')); done = [0, 0]
    for m, v, f, q, w in P:
        if not cloth(m) or below(m): continue
        t = v[f]; cross = ((t[:, :, 0].min(1) < -.002) & (t[:, :, 0].max(1) > -.0005) | (t[:, :, 0].min(1) < .0005) & (t[:, :, 0].max(1) > .002)) & (t[:, :, 1].max(1) < knee + .10 * size)
        if cross.sum() > 3: S.append(v[v[:, 1] < hip].copy())
    hem = np.percentile(np.concatenate(S)[:, 1], 1) if S else 0
    for m, v, f, q, w in P:
        skin = below(m)
        if not cloth(m) and not skin: continue
        x = np.asarray(v, float); G = full(q, w, K); y = x[:, 1]; o = G.copy(); arm = G[:, arms].sum(1) > .3
        if S:
            # what is hidden moves with what hides it: legs above the hem go with the cloth, so that they cannot come through
            z = ss(hip + .08 * size, hip + .03 * size, y) * ~arm * (ss(hem + .02, hem + .10, y) if skin else 1.); leg = follow * ss(hip + .05, hip - .22 * size, y); side = ss(-spread * size, spread * size, x[:, 0]); low = leg * SHIN * ss(knee + .11, knee - .18, y)
            N = G.copy(); N[:, legs + arms] = 0; r = N.sum(1); N[r < .02, ix['hips']] = 1; N *= ((1 - leg) / np.maximum(N.sum(1), 1e-6))[:, None]
            N[:, ul], N[:, ur], N[:, ll], N[:, lr] = (leg - low) * side, (leg - low) * (1 - side), low * side, low * (1 - side); G = G * (1 - z[:, None]) + N * z[:, None]
        # the skin of the arm as well, or it comes out under the sleeve
        top = R[ix['upper_arm_l'], 1]; h = np.zeros(len(x))
        for e, sg in (('_l', 1), ('_r', -1)):
            u, a, c = (R[ix[k + e]] for k in ('upper_arm', 'lower_arm', 'hand')); ax = (a - u) / np.linalg.norm(a - u); a2 = (c - a) / np.linalg.norm(c - a); al = (x - u) @ ax; rad = np.linalg.norm(x - u - np.maximum(al, 0)[:, None] * ax, axis=1); d2 = (x - a) @ a2; rad = np.where(d2 > 0, np.minimum(rad, np.linalg.norm(x - a - d2[:, None] * a2, axis=1)), rad)
            k = x[:, 0] * sg > 0; h[k] = (ss(0, long * size, rad - (.070 + .12 * np.maximum(al, 0)) * size) * ss(top + .02, top - .06, y))[k]
        took = G[:, arms].sum(1) * h; G[:, arms] *= (1 - h)[:, None]; r = G[:, core].sum(1); to = took * np.where(r > .02, .70, 0); G[:, core] += (to / np.maximum(r, 1e-6))[:, None] * G[:, core]
        for e, k in (('_l', x[:, 0] > 0), ('_r', x[:, 0] <= 0)): G[:, ix['shoulder' + e]] += (took - to) * k
        # round the armhole neighbours had very different shares and were torn apart by a raised arm: evened out along the cloth, seams welded
        near = np.zeros(len(x))
        for e, sg in (('_l', 1), ('_r', -1)): # only the underside: on top of the arm the sleeve stays with the arm
            u = R[ix['upper_arm' + e]]; ax = R[ix['lower_arm' + e]] - u; over = np.array([-ax[1] * sg, ax[0] * sg, 0]); over /= np.linalg.norm(over); near = np.maximum(near, ss(AROUND * size, AROUND * .5 * size, np.linalg.norm(x - u - np.array([.02 * sg, -.10, 0]) * size, axis=1)) * ss(-.02 * size, -.07 * size, (x - u) @ over))
        if near.max() > 0:
            _, at = np.unique((x / .0005).round().astype(int), axis=0, return_inverse=True); at = at.ravel(); c = at.max() + 1; e = at[np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]])]; A = sparse.coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (c, c)).tocsr(); A = sparse.diags(1 / np.maximum(np.asarray(A.sum(1)).ravel(), 1)) @ A; I = sparse.csr_matrix((np.ones(len(at)), (at, np.arange(len(at)))), (c, len(at))); I = sparse.diags(1 / np.asarray(I.sum(1)).ravel()) @ I; Q = I @ G; m_ = (I @ near)[:, None]
            for _ in range(EVEN): Q += (A @ Q - Q) * m_ * .8
            G = np.where(near[:, None] > 0, Q[at], G)
        k = np.flatnonzero(np.abs(G - o).max(1) > .004)
        if len(k): store(G, q, w, k); done[skin] += len(k)
        if S and not skin: # room below the knee to stride and to sit
            c = R[ix['lower_leg_l'], 2]; g = ss(knee + .17 * size, knee - .07 * size, y) * ~arm; d = np.stack([x[:, 0], x[:, 2] - c], 1); u = d / np.maximum(np.hypot(*d.T), 1e-6)[:, None]; v[:, 0] = x[:, 0] + u[:, 0] * add * size * g; v[:, 2] = x[:, 2] + u[:, 1] * add * size * g - back * size * g * ss(-.02, .06, -d[:, 1])
    # an apron lies on the dress; it stood off it like a board as soon as a thigh came forward
    D = [v for m, v, f, q, w in P if 'dress' in m or 'skirt' in m]
    if D:
        D = np.concatenate([np.asarray(v, float) for v in D]); c = R[ix['upper_leg_l'], 2]; D = D[D[:, 2] > c]; tree = cKDTree(D[:, :2])
        for m, v, f, q, w in P:
            if 'apron' not in m: continue
            x = np.asarray(v, float); d, i = tree.query(x[:, :2], 6); on = D[i, 2].max(1) + .008; k = (x[:, 2] > c) & (x[:, 1] < hip + .10 * size) & (d[:, 0] < .03) & (x[:, 2] > on); g = ss(hip + .10 * size, hip, x[:, 1]); v[k, 2] = (x[:, 2] - (x[:, 2] - on) * .85 * g)[k]
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if S: # the box of each piece that has moved
        for q in {p['attributes']['POSITION'] for m in j['meshes'] for p in m['primitives']}: v = view(j, b, q); j['accessors'][q].update(min=[float(t) for t in v.min(0)], max=[float(t) for t in v.max(0)])
    text = json.dumps(j, separators=(',', ':')).encode(); text += b' ' * (-len(text) % 4); rest = bytes(raw[20 + n:]); raw = raw[:8] + struct.pack('<III', 20 + len(text) + len(rest), len(text), 0x4E4F534A) + text + rest
    open(out + '.tmp', 'wb').write(raw); os.replace(out + '.tmp', out); return done
if __name__ == '__main__':
    o = argparse.ArgumentParser(); o.add_argument('--art', default=os.environ.get('BC_ART_ROOT', os.path.join(HERE, '..', '..'))); o.add_argument('--folder', default='characters'); o.add_argument('--out', required=True); o.add_argument('--women', action='store_true', help='only those who wear a skirt or a dress'); o.add_argument('ids', nargs='*'); o = o.parse_args(); root = os.path.join(o.art, 'unreal', 'BonnieClyde', 'SourceArt')
    L = [p for p in sorted(glob.glob(os.path.join(root, o.folder, '*', 'body.glb')) + glob.glob(os.path.join(root, o.folder + '_lod', '*', '*.glb'))) if (not o.ids or os.path.basename(os.path.dirname(p)) in o.ids) and not (o.women and not skirt(p))]
    with multiprocessing.Pool(int(os.environ.get('BC_THREADS', 2))) as pool: made = pool.starmap(drape, [(p, os.path.join(o.out, os.path.relpath(p, root))) for p in L], 1)
    for p, n in zip(L, made): print(os.path.basename(os.path.dirname(p)), os.path.basename(p), n, 'points of cloth and skin')
