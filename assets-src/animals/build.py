"""tools/blender.sh assets-src/animals/build.py [horse_bay,horse_grey,mule_brown] : SourceArt/animals/<name>.glb, <name>_far1.glb, <name>_far2.glb and catalog.json. FAST=1: small pictures, near only."""
import sys, os, json, struct, io, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from field import *
import rig, coat, hair, harness, clips
ANIMALS = dict(horse_bay='bay', horse_grey='grey', mule_brown='mule')
LEVELS = [dict(tag='', tris=22000, size=2048, light=0, hair=1.0, thin=False, eye=20), dict(tag='_far1', tris=6600, size=1024, light=1, hair=.45, thin=True, eye=12), dict(tag='_far2', tris=1700, size=512, light=2, hair=.12, thin=True, eye=8)]
def joints(kind):
    if kind == 'mule': P, F, W = coat.high(); J = coat.kept('mulehigh', lambda: rig.reshape(P, W))[1]
    else: J = rig.JOINT
    return clips.people(J)[0]
def assemble(kind, level=0, wear=True):
    """[(name, P, N, F, uv, W, material)]; all parts together, reshaped for the mule"""
    v = LEVELS[level]; L, F, uv, W = coat.low(v['tris']); parts = [('body', L, normals(L, F), F, uv, W, 'hide')]; hp = hair.mule(density=v['hair'], thin=v['thin']) if kind == 'mule' else hair.horse(density=v['hair'], thin=v['thin'], sock=kind == 'bay')
    if level:
        hp.pop('feather', None); wide = {1: 1.45, 2: 2.6}[level] # fewer, wider locks
        for k, (P, N, Fa, u) in hp.items():
            n = 4 if k == 'mane' and kind == 'mule' else None; f = Fa.reshape(-1, 6)[:, [0, 1, 2, 5]]; prs = np.unique(np.concatenate([np.stack([Fa[::2, 0], Fa[1::2, 2]], 1), np.stack([Fa[::2, 1], Fa[::2, 2]], 1)]), axis=0); Q = P.copy(); m = (P[prs[:, 0]] + P[prs[:, 1]]) / 2; Q[prs[:, 0]] = m + (P[prs[:, 0]] - m) * wide; Q[prs[:, 1]] = m + (P[prs[:, 1]] - m) * wide; hp[k] = (Q, N, Fa, u)
    for k, (P, N, Fa, u) in hp.items(): parts.append((k, P, N, Fa, u, hair.hang(k, P), 'hair'))
    P, N, Fa, u = hair.eyes(v['eye']); w = np.zeros((len(P), len(rig.NAMES))); w[:, rig.NAMES.index('head')] = 1; parts.append(('eyes', P, N, Fa, u, w, 'eye'))
    if wear: P, N, Fa, u, w, shape_w = harness.harness(v['light']); parts.append(('harness', P, N, Fa, u, w, 'harness'))
    if kind == 'mule':
        HP, HF, HW = coat.high(); c = np.cumsum([0] + [len(p[1]) for p in parts]); R = rig.reshape(np.concatenate([p[1] for p in parts] + [HP]), np.concatenate([shape_w if p[0] == 'harness' else p[5] for p in parts] + [HW]), quiet=True)[0]; out = []
        for (n, P, N, Fa, u, w, m), i, j in zip(parts, c, c[1:]): out.append((n, R[i:j], normals(R[i:j], Fa) if n in ('body', 'harness') else N, Fa, u, w, m))
        parts = out
    return parts
def pictures(kind, level):
    v = LEVELS[level]; size = v['size'] // (2 if os.environ.get('FAST') else 1); small = lambda d, n: {k: a[::n, ::n] for k, a in d.items()}
    return dict(hide=coat.kept_picture(kind, size, v['tris']), hair=hair.strands(coat.COATS[kind]['hair'], max(256, size // 2)), eye=hair.eye_picture(256 if level == 0 else 64), harness=harness.picture(max(256, size // 2)))
C = A([[0, 1, 0], [0, 0, 1], [1, 0, 0]], 'f8') # own axes -> glTF
def quats(R):
    """(..., 3, 3) -> xyzw, neighbours in time never flip"""
    m = R.reshape(-1, 3, 3); t = np.stack([1 + m[:, 0, 0] - m[:, 1, 1] - m[:, 2, 2], 1 - m[:, 0, 0] + m[:, 1, 1] - m[:, 2, 2], 1 - m[:, 0, 0] - m[:, 1, 1] + m[:, 2, 2], 1 + m[:, 0, 0] + m[:, 1, 1] + m[:, 2, 2]], 1); b = t.argmax(1); a = np.stack([m[:, 2, 1] - m[:, 1, 2], m[:, 0, 2] - m[:, 2, 0], m[:, 1, 0] - m[:, 0, 1]], 1); q = np.zeros((len(m), 4)); s = np.sqrt(np.maximum(t.max(1), 1e-12)) * 2
    for i in range(3): j, k = (i + 1) % 3, (i + 2) % 3; e = b == i; q[e, i] = s[e] / 4; q[e, j] = (m[e, j, i] + m[e, i, j]) / s[e]; q[e, k] = (m[e, k, i] + m[e, i, k]) / s[e]; q[e, 3] = a[e, i] / s[e]
    e = b == 3; q[e, 3] = s[e] / 4; q[e, :3] = a[e] / s[e][:, None]; q = q.reshape(R.shape[:-2] + (4,))
    for f in range(1, len(q)): d = (q[f] * q[f - 1]).sum(-1) < 0; q[f][d] *= -1
    return q / np.linalg.norm(q, axis=-1, keepdims=True)
class Glb:
    def __init__(s): s.b = bytearray(); s.g = dict(asset=dict(version='2.0', generator='Bonnie and Clyde assets-src/animals/build.py'), scene=0, scenes=[dict(nodes=[0])], nodes=[], meshes=[], accessors=[], bufferViews=[], materials=[], textures=[], images=[], samplers=[dict(magFilter=9729, minFilter=9987)], skins=[], animations=[]); s.tris = 0
    def view(s, raw, target=None):
        s.b += b'\0' * (-len(s.b) % 4); v = dict(buffer=0, byteOffset=len(s.b), byteLength=len(raw)); s.b += raw
        if target: v['target'] = target
        s.g['bufferViews'].append(v); return len(s.g['bufferViews']) - 1
    def acc(s, a, typ, ct, target=None, mm=False):
        a = np.ascontiguousarray(a, {5126: '<f4', 5125: '<u4', 5123: '<u2'}[ct]); d = dict(bufferView=s.view(a.tobytes(), target), componentType=ct, count=len(a), type=typ)
        if mm: d['min'] = np.atleast_1d(a.min(0)).tolist(); d['max'] = np.atleast_1d(a.max(0)).tolist()
        s.g['accessors'].append(d); return len(s.g['accessors']) - 1
    def picture(s, name, a, color):
        from PIL import Image
        a = np.clip(a, 0, 1)
        if color: a = np.concatenate([np.where(a[..., :3] < .0031308, a[..., :3] * 12.92, 1.055 * a[..., :3] ** (1 / 2.4) - .055), a[..., 3:]], -1)
        f = io.BytesIO(); im = Image.fromarray((a * 255 + .5).astype('u1')); jpg = a.shape[2] == 3; im.save(f, 'JPEG', quality=93, subsampling=0) if jpg else im.save(f, 'PNG'); s.g['images'].append(dict(name=name, mimeType='image/jpeg' if jpg else 'image/png', bufferView=s.view(f.getvalue()))); s.g['textures'].append(dict(sampler=0, source=len(s.g['images']) - 1)); return dict(index=len(s.g['textures']) - 1)
    def material(s, name, px):
        al = px.get('alpha'); me = px.get('metal'); ao = px.get('ao'); r = px['rough']; o = s.picture(name + '_orm', np.dstack([np.ones_like(r) if ao is None else ao, r, 0 * r if me is None else me]), False); m = dict(name=name, pbrMetallicRoughness=dict(baseColorTexture=s.picture(name + '_base', px['rgb'] if al is None else np.dstack([px['rgb'], al]), True), metallicRoughnessTexture=o, metallicFactor=0. if me is None else 1., roughnessFactor=1.))
        if ao is not None: m['occlusionTexture'] = o
        if 'nrm' in px: m['normalTexture'] = s.picture(name + '_normal', px['nrm'] * .5 + .5, False)
        if al is not None: m.update(alphaMode='MASK', alphaCutoff=.33, doubleSided=True)
        s.g['materials'].append(m); return len(s.g['materials']) - 1
    def prim(s, P, N, F, uv, W, mat):
        t = np.cross(P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]); turn = (t * N[F].mean(1)).sum(1) < 0; F = F.copy(); uv = np.array(uv); F[turn] = F[turn][:, ::-1]; uv[turn] = uv[turn][:, ::-1] # a face must look the way its normals do, or two-sided hair is lit from behind
        ix = F.ravel(); u = np.asarray(uv).reshape(-1, 2); key = np.concatenate([ix[:, None].astype('f8'), np.round(u, 6)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); v = ix[first]; T = inv.reshape(-1, 3); T = T[(T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])]; w = W[v]; j = np.argsort(-w, 1)[:, :4]; w4 = np.take_along_axis(w, j, 1); j = np.where(w4 > 0, j, 0); n = N[v]; n = n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); s.tris += len(T)
        return dict(attributes=dict(POSITION=s.acc(P[v] @ C.T, 'VEC3', 5126, 34962, True), NORMAL=s.acc(n @ C.T, 'VEC3', 5126, 34962), TEXCOORD_0=s.acc(np.stack([u[first, 0], 1 - u[first, 1]], 1), 'VEC2', 5126, 34962), JOINTS_0=s.acc(j, 'VEC4', 5123, 34962), WEIGHTS_0=s.acc(w4 / w4.sum(1, keepdims=True), 'VEC4', 5126, 34962)), indices=s.acc(T.ravel(), 'SCALAR', 5125, 34963), material=mat)
    def skeleton(s, name, J):
        s.g['nodes'].append(dict(name=name, children=[1, 1 + len(rig.NAMES)]))
        for n in rig.NAMES: q = rig.PARENT[n]; s.g['nodes'].append(dict(name=n, translation=[float(x) for x in C @ (J[n] - (J[q] if q else 0))]))
        for i, n in enumerate(rig.NAMES):
            if rig.PARENT[n]: s.g['nodes'][1 + rig.NAMES.index(rig.PARENT[n])].setdefault('children', []).append(1 + i)
        M = np.tile(np.eye(4), (len(rig.NAMES), 1, 1)); M[:, 3, :3] = [-(C @ J[n]) for n in rig.NAMES]; s.g['skins'].append(dict(name=name, skeleton=1, joints=list(range(1, 1 + len(rig.NAMES))), inverseBindMatrices=s.acc(M.reshape(-1, 16), 'MAT4', 5126)))
    def clip(s, name, R, T):
        t = s.acc(np.arange(len(R)) / clips.FPS, 'SCALAR', 5126, mm=True); q = quats(C @ R @ C.T); ch, sa = [], []
        def put(i, path, a, typ): sa.append(dict(input=t, interpolation='LINEAR', output=s.acc(a, typ, 5126))); ch.append(dict(sampler=len(sa) - 1, target=dict(node=1 + i, path=path)))
        for i, n in enumerate(rig.NAMES):
            put(i, 'rotation', q[:, i], 'VEC4')
            if np.ptp(T[:, i], axis=0).max() > 1e-6 or n in ('pelvis', 'belly'): put(i, 'translation', T[:, i] @ C.T, 'VEC3')
        s.g['animations'].append(dict(name=name, channels=ch, samplers=sa))
    def save(s, f):
        g = {k: v for k, v in s.g.items() if v != []}; s.b += b'\0' * (-len(s.b) % 4); g['buffers'] = [dict(byteLength=len(s.b))]; j = json.dumps(g, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); os.makedirs(os.path.dirname(f), exist_ok=True)
        with open(f, 'wb') as h: h.write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(s.b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(s.b), b'BIN\0')); h.write(s.b)
def write(name, level, out):
    kind = ANIMALS[name]; v = LEVELS[level]; parts = assemble(kind, level); J = joints(kind); px = pictures(kind, level); g = Glb(); g.skeleton('horse', J); mats = {m: g.material({'hide': f'hide_{kind}', 'hair': f'hair_{kind}', 'eye': 'eye_animal', 'harness': 'harness_leather'}[m], p) for m, p in px.items()}; prims = {}
    for m in px: # one primitive for each material, one mesh
        sel = [p for p in parts if p[6] == m]; k = np.cumsum([0] + [len(p[1]) for p in sel]); prims[m] = g.prim(np.concatenate([p[1] for p in sel]), np.concatenate([p[2] for p in sel]), np.concatenate([p[3] + o for p, o in zip(sel, k)]), np.concatenate([p[4] for p in sel]), np.concatenate([p[5] for p in sel]), mats[m])
    g.g['meshes'].append(dict(name=name + v['tag'], primitives=list(prims.values()))); g.g['nodes'].append(dict(name=name + v['tag'], mesh=0, skin=0)); rows = {}
    if level == 0:
        for n, (R, T, sp, loop) in clips.bake(J)[0].items(): g.clip(n, R, T); rows[n] = dict(seconds=round((len(R) - 1) / clips.FPS, 4), speed=sp, loop=loop)
    f = os.path.join(out, name + v['tag'] + '.glb'); g.save(f); print('WROTE', name + v['tag'], g.tris, 'triangles', os.path.getsize(f) // 1024, 'KB', flush=True); return g.tris, rows, J
def write_yoke(out):
    P, N, F, uv = harness.neck_yoke(); g = Glb(); g.g['nodes'].append(dict(name='neck_yoke', mesh=0)); pr = g.prim(P, N, F, uv, np.ones((len(P), 4)) / 4, g.material('harness_leather', harness.picture())); [pr['attributes'].pop(k) for k in ('JOINTS_0', 'WEIGHTS_0')]; g.g['meshes'].append(dict(name='neck_yoke', primitives=[pr])); g.save(os.path.join(out, 'neck_yoke.glb')); print('WROTE neck_yoke', g.tris, 'triangles')
    return dict(name='neck_yoke', file='neck_yoke.glb', tags=['harness', 'wagon'], triangles=g.tris, materials=['harness_leather'], note='static; hangs on the node tongue of the wagon at its end')
if __name__ == '__main__':
    root = os.path.abspath(os.path.join(coat.HERE, '..', '..')); out = os.path.join(root, 'unreal', 'BonnieClyde', 'SourceArt', 'animals'); names = [n for n in sys.argv[1].split(',') if n in ANIMALS] if len(sys.argv) > 1 else list(ANIMALS); cat = os.path.join(out, 'catalog.json'); old = json.load(open(cat)) if os.path.exists(cat) else []; old = [r for r in old if r['name'].split('_far')[0] not in names and r['name'] != 'neck_yoke']
    for n in names:
        for lv in range(1 if os.environ.get('FAST') else 3):
            tris, rows, J = write(n, lv, out); r = dict(name=n + LEVELS[lv]['tag'], file=n + LEVELS[lv]['tag'] + '.glb', skeleton='horse', tags=['animal', 'mule' if 'mule' in n else 'horse', 'draught', 'harness'], triangles=tris, height=1.52 if 'mule' in n else 1.60, materials=[f'hide_{ANIMALS[n]}', f'hair_{ANIMALS[n]}', 'eye_animal', 'harness_leather'])
            if lv == 0: r.update(clips=rows, fps=clips.FPS, lods=[n + v['tag'] for v in LEVELS[1:]], sockets=dict(reins=['rein_hand_l', 'rein_hand_r'], traces=['trace_l', 'trace_r'], yoke='yoke', bridle='bridle', person_holds='stand_hold', person_strokes='stand_pet', rail='rail'), hitch=dict(forward=1.22, note='origin of the animal this far in front of hitch_l or hitch_r, on the ground, facing along the tongue'))
            else: r.update(lod_of=n, lod=lv)
            old.append(r); json.dump(old, open(cat, 'w'), indent=1) # after every model, so that a list never tells of older files
    old.append(write_yoke(out)); json.dump(old, open(cat, 'w'), indent=1); print('catalog', len(old), 'rows')
