"""Takes out what lies well under a coat or a skirt, so that it cannot come through when somebody runs or sits.
  python3 assets-src/people/cover.py <in body.glb> <out body.glb>      also as a function: trim(in, out) -> {piece: share taken out}
A triangle goes when the cloth above it goes on for MARGIN on all sides: hems, open fronts, cuffs and collars keep what is under them. Only lists of triangles get shorter; points, weights and shapes stay."""
import os, sys, json, struct, numpy as np
from scipy.spatial import cKDTree
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import check_clips as c, through as t
MARGIN, DEEP = .05, .10

def trim(src, dst):
    W = t.Whole(src); raw = bytearray(open(src, 'rb').read()); n = struct.unpack('<I', raw[12:16])[0]; j = json.loads(raw[20:20 + n]); base = 28 + n; b = bytes(raw[base:]); told = {}
    outer = [(m, V, N, cKDTree(V)) for m, (V, N, _, _) in ((m, q) for m, q in W.full)]; used = {}
    for m in j['meshes']:
        for p in m['primitives']: used[p.get('indices')] = used.get(p.get('indices'), 0) + 1
    for m in j['meshes']:
        for p in m['primitives']:
            mat = (j['materials'][p['material']]['name'] if 'material' in p else '').lower()
            if 'JOINTS_0' not in p['attributes'] or not any(w in mat for w in t.UNDER) or used[p['indices']] > 1: continue
            v, nr = c.read(j, b, p['attributes']['POSITION']), c.read(j, b, p['attributes']['NORMAL']); gone = np.zeros(len(v), bool)
            for mo, V, N, tree in outer:
                if mo == mat: continue
                d, i = tree.query(v, distance_upper_bound=DEEP); g = np.flatnonzero(np.isfinite(d)); g = g[((V[i[g]] - v[g]) * N[i[g]]).sum(1) > .001]
                if not len(g): continue
                u = N[i[g]]; a = np.cross(u, [0, 1, 0]); a /= np.maximum(np.linalg.norm(a, axis=1, keepdims=True), 1e-6); e = np.cross(u, a); ok = np.ones(len(g), bool)
                for k in range(8): w = np.pi / 4 * k; q = V[i[g]] + (a * np.cos(w) + e * np.sin(w)) * MARGIN; dd, ii = tree.query(q); ok &= (dd < .022) & ((N[ii] * u).sum(1) > -.2)
                gone[g[ok]] = True
            x = c.read(j, b, p['indices']).astype(int).reshape(-1, 3); keep = x[~gone[x].all(1)]; told[mat] = told.get(mat, 0) + 1 - len(keep) / len(x)
            if len(keep) < len(x) and len(keep): A = j['accessors'][p['indices']]; o = base + j['bufferViews'][A['bufferView']].get('byteOffset', 0) + A.get('byteOffset', 0); z = keep.reshape(-1).astype({5121: '<u1', 5123: '<u2', 5125: '<u4'}[A['componentType']]).tobytes(); raw[o:o + len(z)] = z; A['count'] = keep.size; A.pop('min', None); A.pop('max', None)
    h = json.dumps(j, separators=(',', ':')).encode(); h += b' ' * (-len(h) % 4); body = bytes(raw[base - 8:]); out = b'glTF' + struct.pack('<II', 2, 20 + len(h) + len(body)) + struct.pack('<I', len(h)) + b'JSON' + h + body; os.makedirs(os.path.dirname(os.path.abspath(dst)), exist_ok=True); open(dst, 'wb').write(out); return told
if __name__ == '__main__': print({k: '%d %%' % round(100 * v) for k, v in trim(sys.argv[1], sys.argv[2]).items()})
