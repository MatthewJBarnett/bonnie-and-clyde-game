"""Reads and writes finished vehicle GLBs with numpy alone, so that damage, lighter versions and dirt can be made from any car, whoever built it.
Car space here is that of docs/BLENDER.md: metres, x left, y back, z up. Textures and materials are carried over byte for byte: the importer then finds the same assets again."""
import json, struct, os, copy
import numpy as np
A = np.asarray
TYPES = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
CT = {5120: 'i1', 5121: 'u1', 5122: 'i2', 5123: 'u2', 5125: 'u4', 5126: 'f4'}
def to_car(v): return np.stack([v[:, 0], -v[:, 2], v[:, 1]], 1)
def to_gltf(v): return np.stack([v[:, 0], v[:, 2], -v[:, 1]], 1)
def unit(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)

class Prim:
    """Triangles of one material: P positions, N normals, U first UV set, V second UV set or None, C vertex colours (four numbers) or None, T triangles."""
    __slots__ = ('mat', 'P', 'N', 'U', 'V', 'T', 'C')
    def __init__(s, mat, P, N, U, T, V=None, C=None): s.mat, s.P, s.N, s.U, s.T, s.V, s.C = mat, A(P, float), A(N, float), A(U, float), A(T, np.int64).reshape(-1, 3), V, C
    def copy(s): return Prim(s.mat, s.P.copy(), s.N.copy(), s.U.copy(), s.T.copy(), None if s.V is None else s.V.copy(), None if s.C is None else s.C.copy())
    def keep(s, tri):
        """Only the triangles of a mask, without unused points."""
        T = s.T[tri]; used = np.zeros(len(s.P), bool); used[T.ravel()] = True; new = np.cumsum(used) - 1
        return Prim(s.mat, s.P[used], s.N[used], s.U[used], new[T], None if s.V is None else s.V[used], None if s.C is None else s.C[used])
    def centres(s): return s.P[s.T].mean(1)

class Part:
    def __init__(s, name, at=(0, 0, 0), prims=(), parent=None): s.name, s.at, s.prims, s.parent = name, A(at, float), list(prims), parent
    @property
    def tris(s): return sum(len(p.T) for p in s.prims)
    def copy(s, name=None): return Part(name or s.name, s.at.copy(), [p.copy() for p in s.prims], s.parent)

class Car:
    """parts: name -> Part. Positions of points are in the space of the whole car (rest pose), `at` is the pivot. empties: name -> position."""
    def __init__(s): s.parts, s.empties, s.j, s.blob, s.name = {}, {}, None, b'', ''
    def tris(s): return sum(p.tris for p in s.parts.values() if not p.name.startswith('UCX'))
    def sub(s, parts):
        c = Car(); c.j, c.blob, c.name = s.j, s.blob, s.name; c.parts = {p.name: p for p in parts}; return c

def read(path):
    f = open(path, 'rb').read(); n = struct.unpack('<I', f[12:16])[0]; j = json.loads(f[20:20 + n]); b = f[28 + n:]; c = Car(); c.j, c.blob, c.name = j, b, os.path.splitext(os.path.basename(path))[0]
    def acc(i):
        a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; k = TYPES[a['type']]; dt = CT[a['componentType']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride')
        if st and st != k * np.dtype(dt).itemsize: raw = np.frombuffer(b, 'u1', st * a['count'], o).reshape(-1, st)[:, :k * np.dtype(dt).itemsize].copy().view(dt)
        else: raw = np.frombuffer(b, dt, a['count'] * k, o)
        return raw.reshape(-1, k) if k > 1 else raw.ravel()
    mats = [m.get('name', f'm{i}') for i, m in enumerate(j.get('materials', []))]
    def local(nd):
        if 'matrix' in nd: return A(nd['matrix'], float).reshape(4, 4).T
        x, y, z, w = nd.get('rotation', (0, 0, 0, 1)); R = A([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
        M = np.eye(4); M[:3, :3] = R * A(nd.get('scale', (1, 1, 1))); M[:3, 3] = nd.get('translation', (0, 0, 0)); return M
    nodes = j['nodes']
    def visit(i, M, parent, owner):
        nd = nodes[i]; M = M @ local(nd); nm = nd.get('name', f'n{i}'); at = to_car(M[:3, 3][None])[0]; me = owner
        if 'mesh' in nd:
            pr = []; R = M[:3, :3]; NR = np.linalg.inv(R).T
            for p in j['meshes'][nd['mesh']]['primitives']:
                a = p['attributes']; P = acc(a['POSITION']).astype(float) @ R.T + M[:3, 3]; N = unit(acc(a['NORMAL']).astype(float) @ NR.T); T = acc(p['indices']).reshape(-1, 3).astype(np.int64)
                if np.linalg.det(R) < 0: T = T[:, ::-1]
                pr.append(Prim(mats[p['material']] if 'material' in p else 'UCX', to_car(P), to_car(N), acc(a['TEXCOORD_0']).astype(float).copy() if 'TEXCOORD_0' in a else np.zeros((len(P), 2)), T.copy(), acc(a['TEXCOORD_1']).astype(float).copy() if 'TEXCOORD_1' in a else None, acc(a['COLOR_0']).astype(float).copy() if 'COLOR_0' in a else None))
            if nm.endswith('_mesh') and owner and owner.name == nm[:-5]: owner.prims += pr
            else: me = Part(nm, at, pr, owner.name if owner else None); c.parts[nm] = me
        elif nd.get('children') and parent is not None: me = Part(nm, at, [], owner.name if owner else None); c.parts[nm] = me
        elif parent is not None: c.empties[nm] = at
        for k in nd.get('children', []): visit(k, M, i, me)
    roots = j['scenes'][j.get('scene', 0)]['nodes']
    for r in roots: visit(r, np.eye(4), None if 'mesh' not in nodes[r] and nodes[r].get('children') else -1, None)
    return c

def write(path, parts, src=None, empties=None, mats=None, root=None, shrink=0):
    """parts: iterable of Part. src: car whose materials and pictures are carried over. mats: name -> dict(bc=file, n=file, orm=file, color, rough, metal, alpha, double) for new ones. shrink: largest side of carried pictures."""
    parts = list(parts); names = []
    for p in parts:
        for q in p.prims:
            if q.mat not in names and q.mat != 'UCX': names.append(q.mat)
    mats = mats or {}; blob = bytearray(); views, accs, images, textures, materials, samplers = [], [], [], [], [], [{'magFilter': 9729, 'minFilter': 9987}]
    def view(data, target=None):
        while len(blob) % 4: blob.append(0)
        v = {'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(data)}
        if target: v['target'] = target
        blob.extend(data); views.append(v); return len(views) - 1
    seen = {}
    def picture(name, data, mime):
        if name not in seen: images.append({'name': name, 'mimeType': mime, 'bufferView': view(data)}); textures.append({'sampler': 0, 'source': len(images) - 1}); seen[name] = len(textures) - 1
        return seen[name]
    def file(f): d = open(f, 'rb').read(); return picture(os.path.splitext(os.path.basename(f))[0], d, 'image/png' if d[:4] == b'\x89PNG' else 'image/jpeg')
    def small(name, d):
        if name in seen or name + '_small' in seen: return d
        import io; from PIL import Image; im = Image.open(io.BytesIO(d)); clear = im.mode in ('RGBA', 'LA', 'P'); im = im.convert('RGBA' if clear else 'RGB'); im.thumbnail((shrink, shrink), Image.LANCZOS); b = io.BytesIO(); im.save(b, **(dict(format='PNG') if clear else dict(format='JPEG', quality=90, subsampling=0))); return b.getvalue()
    def fix(o):
        if isinstance(o, dict):
            if 'index' in o and isinstance(o['index'], int):
                im = src.j['images'][src.j['textures'][o['index']]['source']]; v = src.j['bufferViews'][im['bufferView']]; d = src.blob[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']]; o['index'] = picture(im['name'], d, im['mimeType']) if not shrink else picture(im['name'] + '_small', (e := small(im['name'], d)), 'image/png' if e[:4] == b'\x89PNG' else 'image/jpeg')
            for x in o.values(): fix(x)
        elif isinstance(o, list): [fix(x) for x in o]
    ext = set()
    for n in names:
        if n in mats:
            m = mats[n]; p = {'baseColorFactor': [*m.get('color', (1, 1, 1)), 1.], 'roughnessFactor': m.get('rough', 1.), 'metallicFactor': m.get('metal', 1. if 'orm' in m else 0.)}; o = {'name': n, 'pbrMetallicRoughness': p}
            if 'bc' in m: p['baseColorTexture'] = {'index': file(m['bc'])}
            if 'orm' in m: t = file(m['orm']); p['metallicRoughnessTexture'] = {'index': t}; o['occlusionTexture'] = {'index': t}
            if 'n' in m: o['normalTexture'] = {'index': file(m['n'])}
            if m.get('alpha'): o['alphaMode'] = m['alpha']; o.update({'alphaCutoff': .5} if m['alpha'] == 'MASK' else {})
            if m.get('double'): o['doubleSided'] = True
        else: o = copy.deepcopy(next(x for x in src.j['materials'] if x.get('name') == n)); fix(o)
        ext |= set(o.get('extensions', {})); materials.append(o)
    def acc(a, typ, target, mm=False):
        ct = 5126 if a.dtype == np.float32 else 5125; d = {'bufferView': view(a.tobytes(), target), 'componentType': ct, 'count': len(a) if typ != 'SCALAR' else a.size, 'type': typ}
        if mm: d['min'], d['max'] = a.min(0).tolist(), a.max(0).tolist()
        accs.append(d); return len(accs) - 1
    nodes = [{'name': root or os.path.splitext(os.path.basename(path))[0], 'children': []}]; meshes = []; ix = {}; at = {p.name: p.at for p in parts}
    for p in parts:
        base = p.at - (at[p.parent] if p.parent in at else 0); nd = {'name': p.name, 'translation': [float(v) for v in to_gltf(base[None])[0]]}; pr = []
        for q in p.prims:
            if not len(q.T): continue
            a = {'POSITION': acc(to_gltf(q.P - p.at).astype('f4'), 'VEC3', 34962, True), 'NORMAL': acc(to_gltf(unit(q.N)).astype('f4'), 'VEC3', 34962), 'TEXCOORD_0': acc(q.U.astype('f4'), 'VEC2', 34962)}
            if q.V is not None: a['TEXCOORD_1'] = acc(q.V.astype('f4'), 'VEC2', 34962)
            if q.C is not None: a['COLOR_0'] = acc(q.C.astype('f4'), 'VEC4', 34962)
            d = {'attributes': a, 'indices': acc(q.T.astype('u4').ravel(), 'SCALAR', 34963)}
            if q.mat != 'UCX': d['material'] = names.index(q.mat)
            pr.append(d)
        if pr: meshes.append({'name': p.name, 'primitives': pr}); nd['mesh'] = len(meshes) - 1
        nodes.append(nd); ix[p.name] = len(nodes) - 1
    for p in parts: nodes[ix[p.parent] if p.parent in ix else 0].setdefault('children', []).append(ix[p.name])
    for n, v in (empties or {}).items(): nodes.append({'name': n, 'translation': [float(x) for x in to_gltf(A(v, float)[None])[0]]}); nodes[0]['children'].append(len(nodes) - 1)
    while len(blob) % 4: blob.append(0)
    j = {'asset': {'version': '2.0', 'generator': 'bonnie-and-clyde glbio'}, 'scene': 0, 'scenes': [{'nodes': [0]}], 'nodes': nodes, 'meshes': meshes, 'accessors': accs, 'bufferViews': views, 'buffers': [{'byteLength': len(blob)}], 'materials': materials, 'samplers': samplers}
    if images: j['images'] = images; j['textures'] = textures
    if ext: j['extensionsUsed'] = sorted(ext)
    s = json.dumps(j, separators=(',', ':')).encode(); s += b' ' * (-len(s) % 4); os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + '.part', 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 28 + len(s) + len(blob)) + struct.pack('<II', len(s), 0x4E4F534A) + s + struct.pack('<II', len(blob), 0x004E4942) + bytes(blob))
    os.replace(path + '.part', path); return path

# ---- small mesh tools ----
def weld(P, eps=1e-5):
    """Index of the first point at the same place."""
    q = np.round(P / eps).astype(np.int64); _, first, inv = np.unique(q, axis=0, return_index=True, return_inverse=True); return first[inv.ravel()], inv.ravel()
def components(P, T):
    """Number of the connected piece of every triangle, joined where points touch."""
    _, inv = weld(P); t = inv[T]; n = inv.max() + 1; lab = np.arange(n)
    e = np.concatenate([t[:, :2], t[:, 1:]])
    while True:
        m = np.minimum(lab[e[:, 0]], lab[e[:, 1]]); new = lab.copy(); np.minimum.at(new, e[:, 0], m); np.minimum.at(new, e[:, 1], m); new = new[new]
        if (new == lab).all(): break
        lab = new
    return np.unique(lab[t[:, 0]], return_inverse=True)[1]
def refine(q, limit, where=None, rounds=6):
    """Splits edges longer than `limit` metres (a number, or a function of points) without opening cracks: both sides of a seam split alike."""
    q = q.copy()
    for _ in range(rounds):
        T = q.T; e = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]); L = np.linalg.norm(q.P[e[:, 0]] - q.P[e[:, 1]], axis=1); lim = limit(.5 * (q.P[e[:, 0]] + q.P[e[:, 1]])) if callable(limit) else limit; m = L > lim
        if not m.any(): break
        es = np.sort(e, 1); key = es[:, 0] * len(q.P) + es[:, 1]; uk, inv = np.unique(key, return_inverse=True); mk = np.zeros(len(uk), bool); mk[inv[m]] = True; new = np.full(len(uk), -1, np.int64); new[mk] = len(q.P) + np.arange(mk.sum()); a, b = uk[mk] // len(q.P), uk[mk] % len(q.P)
        q.P = np.vstack([q.P, (q.P[a] + q.P[b]) / 2]); q.N = np.vstack([q.N, unit(q.N[a] + q.N[b])]); q.U = np.vstack([q.U, (q.U[a] + q.U[b]) / 2])
        if q.V is not None: q.V = np.vstack([q.V, (q.V[a] + q.V[b]) / 2])
        if q.C is not None: q.C = np.vstack([q.C, (q.C[a] + q.C[b]) / 2])
        n = len(T); M = new[inv].reshape(3, n).T; c = (M >= 0); k = c.sum(1); out = [T[k == 0]]
        i = np.nonzero(k == 3)[0]; t, x = T[i], M[i]; out += [np.stack([t[:, 0], x[:, 0], x[:, 2]], 1), np.stack([t[:, 1], x[:, 1], x[:, 0]], 1), np.stack([t[:, 2], x[:, 2], x[:, 1]], 1), x]
        for r in range(3):
            i = np.nonzero((k == 1) & c[:, r])[0]; t, x = np.roll(T[i], -r, 1), M[i, r]; out += [np.stack([t[:, 0], x, t[:, 2]], 1), np.stack([x, t[:, 1], t[:, 2]], 1)]
            i = np.nonzero((k == 2) & ~c[:, r])[0]; t, x = np.roll(T[i], -r, 1), np.roll(M[i], -r, 1); d1 = np.linalg.norm(q.P[t[:, 0]] - q.P[x[:, 1]], axis=1); d2 = np.linalg.norm(q.P[t[:, 1]] - q.P[x[:, 2]], axis=1); s = d1 <= d2
            out += [np.stack([x[:, 2], x[:, 1], t[:, 2]], 1), np.where(s[:, None], np.stack([t[:, 0], t[:, 1], x[:, 1]], 1), np.stack([t[:, 0], t[:, 1], x[:, 2]], 1)), np.where(s[:, None], np.stack([t[:, 0], x[:, 1], x[:, 2]], 1), np.stack([t[:, 1], x[:, 1], x[:, 2]], 1))]
        q.T = np.concatenate(out)
    return q
