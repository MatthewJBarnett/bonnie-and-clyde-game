"""Writes people and clips straight to .glb (glTF 2.0): skin, expressions, clips, pictures. No Blender needed, so a town of people takes minutes."""
import json, struct, io, os, numpy as np
from rig import *
C = np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], 'f8') # Blender -> glTF
def quat(R):
    m = R; t = np.trace(m)
    if t > 0: s = math.sqrt(t + 1) * 2; q = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, s / 4]
    else: i = int(np.argmax(np.diag(m))); j, k = (i + 1) % 3, (i + 2) % 3; s = math.sqrt(max(1 + m[i, i] - m[j, j] - m[k, k], 1e-12)) * 2; q = [0] * 4; q[i] = s / 4; q[3] = (m[k, j] - m[j, k]) / s; q[j] = (m[j, i] + m[i, j]) / s; q[k] = (m[k, i] + m[i, k]) / s
    return nrm(np.array(q))
class Glb:
    """plain = materials by name only, without pictures"""
    def __init__(s, plain=False): s.plain = plain; s.b = bytearray(); s.g = dict(asset=dict(version='2.0', generator='Bonnie and Clyde assets-src/characters/glb.py'), scene=0, scenes=[dict(nodes=[])], nodes=[], meshes=[], accessors=[], bufferViews=[], materials=[], textures=[], images=[], samplers=[dict(magFilter=9729, minFilter=9987)], skins=[], animations=[]); s.mats = {}
    def view(s, raw, target=None):
        s.b += b'\0' * (-len(s.b) % 4); v = dict(buffer=0, byteOffset=len(s.b), byteLength=len(raw)); s.b += raw
        if target: v['target'] = target
        s.g['bufferViews'].append(v); return len(s.g['bufferViews']) - 1
    def acc(s, a, typ, ct, target=None, mm=False):
        a = np.ascontiguousarray(a, {5126: '<f4', 5125: '<u4', 5123: '<u2', 5121: 'u1'}[ct]); d = dict(bufferView=s.view(a.tobytes(), target), componentType=ct, count=len(a), type=typ)
        if mm: d['min'] = np.atleast_1d(a.min(0)).tolist(); d['max'] = np.atleast_1d(a.max(0)).tolist()
        s.g['accessors'].append(d); return len(s.g['accessors']) - 1
    def node(s, parent=None, **k):
        s.g['nodes'].append(k); i = len(s.g['nodes']) - 1; (s.g['scenes'][0]['nodes'] if parent is None else s.g['nodes'][parent].setdefault('children', [])).append(i); return i
    def picture(s, name, a, jpeg=True, color=True):
        from PIL import Image
        a = np.clip(a, 0, 1)
        if color: c = a[..., :3]; c = np.where(c < .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055); a = np.dstack([c, a[..., 3:]]) if a.shape[2] == 4 else c
        im = Image.fromarray((a * 255 + .5).astype('u1')); f = io.BytesIO(); im.save(f, 'JPEG', quality=93, subsampling=0) if jpeg and a.shape[2] == 3 else im.save(f, 'PNG'); s.g['images'].append(dict(name=name, mimeType='image/jpeg' if jpeg and a.shape[2] == 3 else 'image/png', bufferView=s.view(f.getvalue()))); s.g['textures'].append(dict(sampler=0, source=len(s.g['images']) - 1)); return dict(index=len(s.g['textures']) - 1)
    def material(s, name, col=(1, 1, 1), r=.5, metal=0., rgb=None, nrm=None, rough=None, ao=None, alpha=None, alpha1=1., two=False, **_):
        if name in s.mats: return s.mats[name]
        if s.plain: rgb = rough = nrm = alpha = ao = None; metal = metal if np.isscalar(metal) else 0.
        p = dict(baseColorFactor=[*([1., 1., 1.] if rgb is not None else [float(c) for c in col[:3]]), float(alpha1)], roughnessFactor=1. if rough is not None else float(r), metallicFactor=1. if rough is not None and metal is not None and not np.isscalar(metal) else float(metal if np.isscalar(metal) else 0)); m = dict(name=name, pbrMetallicRoughness=p)
        if rgb is not None: p['baseColorTexture'] = s.picture(name + '_base', rgb if alpha is None else np.dstack([rgb, alpha]))
        if rough is not None: o = s.picture(name + '_orm', np.dstack([np.ones_like(rough) if ao is None else ao, rough, 0 * rough if np.isscalar(metal) else metal]), color=False); p['metallicRoughnessTexture'] = o; m['occlusionTexture'] = o
        if nrm is not None: m['normalTexture'] = s.picture(name + '_normal', nrm * .5 + .5, color=False)
        if alpha is not None: m['alphaMode'] = 'MASK'; m['alphaCutoff'] = .33; two = True
        elif alpha1 < 1: m['alphaMode'] = 'BLEND'
        if two: m['doubleSided'] = True
        s.g['materials'].append(m); s.mats[name] = len(s.g['materials']) - 1; return s.mats[name]
    def skeleton(s, pl):
        """bones at a person's joints; returns the skin"""
        X = axes(); s.arm = s.node(name='people'); s.bone = {}
        for n, q in table():
            R = X[n] if q is None else X[q].T @ X[n]; t = pl[n] if q is None else X[q].T @ (pl[n] - pl[q])
            if q is None: R = C @ R; t = C @ t
            s.bone[n] = s.node(s.bone[q] if q else s.arm, name=n, translation=[float(v) for v in t], rotation=[float(v) for v in quat(R)])
        inv = np.zeros((len(X), 4, 4)); 
        for k, n in enumerate(names()): R = C @ X[n]; t = C @ pl[n]; M = np.eye(4); M[:3, :3] = R.T; M[:3, 3] = -R.T @ t; inv[k] = M.T
        s.g['skins'].append(dict(name='people', skeleton=s.bone['hips'], joints=[s.bone[n] for n in names()], inverseBindMatrices=s.acc(inv.reshape(-1, 16), 'MAT4', 5126))); return len(s.g['skins']) - 1
    def mesh(s, name, prims, morphs=(), skin=None):
        """prims [(P, N, faces, uv per corner or None, material dict, W or None, {morph: offsets})] all in Blender axes"""
        out = []
        for P, N, Fa, uv, mat, W, mo in prims:
            Fa = np.asarray(Fa); k = Fa.shape[1]; ix = Fa.ravel(); u = np.zeros((len(ix), 2)) if uv is None else np.asarray(uv).reshape(-1, 2) if np.ndim(uv) == 3 else np.asarray(uv)[ix]
            key = np.concatenate([ix[:, None].astype('f8'), np.round(u, 6)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); v = ix[first]; q = inv.reshape(-1, k); T = q if k == 3 else np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); T = T[(T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])]
            Pv = P[v] @ C.T; Nv = nrm(N[v] @ C.T); at = dict(POSITION=s.acc(Pv, 'VEC3', 5126, 34962, True), NORMAL=s.acc(Nv, 'VEC3', 5126, 34962), TEXCOORD_0=s.acc(np.stack([u[first, 0], 1 - u[first, 1]], 1), 'VEC2', 5126, 34962))
            if W is not None: w = W[v]; j = np.argsort(-w, 1)[:, :4]; w4 = np.take_along_axis(w, j, 1); j = np.where(w4 > 0, j, 0); at['JOINTS_0'] = s.acc(j, 'VEC4', 5123, 34962); at['WEIGHTS_0'] = s.acc(w4 / np.maximum(w4.sum(1, keepdims=True), 1e-9), 'VEC4', 5126, 34962)
            p = dict(attributes=at, indices=s.acc(T.ravel(), 'SCALAR', 5125, 34963), material=s.material(**mat))
            if morphs: p['targets'] = [dict(POSITION=s.acc(mo.get(m, np.zeros_like(P))[v] @ C.T, 'VEC3', 5126, 34962, True)) for m in morphs]
            out.append(p)
        m = dict(name=name, primitives=out)
        if morphs: m['extras'] = dict(targetNames=list(morphs)); m['weights'] = [0.] * len(morphs)
        s.g['meshes'].append(m); d = dict(name=name, mesh=len(s.g['meshes']) - 1)
        if skin is not None: d['skin'] = skin
        s.node(None if skin is None else s.arm, **d)
        return sum(s.g['accessors'][p['indices']]['count'] // 3 for p in out)
    def clip(s, name, times, turns, hips):
        """turns {bone: (frames,4) glTF quaternions local to the parent}, hips (frames,3) places in glTF axes"""
        t = s.acc(np.asarray(times), 'SCALAR', 5126, mm=True); ch, sa = [], []
        def add(node, path, a, typ): sa.append(dict(input=t, interpolation='LINEAR', output=s.acc(a, typ, 5126))); ch.append(dict(sampler=len(sa) - 1, target=dict(node=node, path=path)))
        for n, q in turns.items(): add(s.bone[n], 'rotation', q, 'VEC4')
        add(s.bone['hips'], 'translation', hips, 'VEC3'); s.g['animations'].append(dict(name=name, channels=ch, samplers=sa))
    def save(s, f):
        g = {k: v for k, v in s.g.items() if v != []}; g['buffers'] = [dict(byteLength=len(s.b))]; j = json.dumps(g, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); s.b += b'\0' * (-len(s.b) % 4); os.makedirs(os.path.dirname(f), exist_ok=True)
        with open(f, 'wb') as h: h.write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(s.b))); h.write(struct.pack('<I4s', len(j), b'JSON') + j); h.write(struct.pack('<I4s', len(s.b), b'BIN\0')); h.write(s.b)
        return os.path.getsize(f)
