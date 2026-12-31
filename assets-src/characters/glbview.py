"""Looks at finished files without Blender, reading them back from disk: python glbview.py <name> <id> [clip seconds] [morph]
Shows the full model and both lighter levels; bends them with the bones and weights in the file."""
import sys, io, json, struct; from people import *; from PIL import Image
CT = {5126: '<f4', 5125: '<u4', 5123: '<u2', 5121: 'u1'}; NC = dict(SCALAR=1, VEC2=2, VEC3=3, VEC4=4, MAT4=16); Ci = np.array([[1, 0, 0], [0, 0, -1], [0, 1, 0]], 'f8')
FOLDER = os.environ.get('BC_PEOPLE_OUT', 'characters')
def load(f):
    d = open(f, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; g = json.loads(d[20:20 + n]); b = d[28 + n:]
    def acc(i): a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; k = NC[a['type']]; x = np.frombuffer(b, CT[a['componentType']], a['count'] * k, v['byteOffset']); return x.reshape(-1, k) if k > 1 else x
    def img(i): v = g['bufferViews'][g['images'][g['textures'][i]['source']]['bufferView']]; return np.asarray(Image.open(io.BytesIO(b[v['byteOffset']:v['byteOffset'] + v['byteLength']]))).astype('f4') / 255
    return g, acc, img
def qm(q): x, y, z, w = q; return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
def parts(f, clip=None, t=0., morph=None, tex=None):
    g, acc, img = load(f); N = g['nodes']; par = {c: i for i, n in enumerate(N) for c in n.get('children', [])}; loc = {i: (qm(n.get('rotation', (0, 0, 0, 1))), np.array(n.get('translation', (0, 0, 0)), 'f8')) for i, n in enumerate(N)}
    if clip:
        cg, ca, _ = load(clip); an = cg['animations'][0]; by = {n.get('name'): i for i, n in enumerate(N)}
        for c in an['channels']:
            s = an['samplers'][c['sampler']]; T, V = ca(s['input']), ca(s['output']); k = min(np.searchsorted(T, t), len(T) - 1); i = by[cg['nodes'][c['target']['node']]['name']]; r, p = loc[i]; loc[i] = (qm(V[k]), p) if c['target']['path'] == 'rotation' else (r, V[k].astype('f8') * (p[1] / cg['nodes'][c['target']['node']]['translation'][1]) if c['target']['path'] == 'translation' else p) # the way of the hips is scaled to the person, as Unreal must do
    memo = {}
    def wm(i):
        if i not in memo: R, p = loc[i]; memo[i] = (R, p) if i not in par else (lambda a: (a[0] @ R, a[0] @ p + a[1]))(wm(par[i]))
        return memo[i]
    sk = g['skins'][0]; ib = acc(sk['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1); J = [np.block([[wm(j)[0], wm(j)[1][:, None]], [np.zeros((1, 3)), np.ones((1, 1))]]) @ ib[k] for k, j in enumerate(sk['joints'])]; J = np.array(J); out = []
    for m in g['meshes']:
        names = m.get('extras', {}).get('targetNames', [])
        for p in m['primitives']:
            a = p['attributes']; P = acc(a['POSITION']).astype('f8'); Nn = acc(a['NORMAL']).astype('f8')
            if morph in names: P = P + acc(p['targets'][names.index(morph)]['POSITION'])
            M = np.einsum('vk,vkij->vij', acc(a['WEIGHTS_0']).astype('f8'), J[acc(a['JOINTS_0']).astype(int)]); P = np.einsum('vij,vj->vi', M[:, :3, :3], P) + M[:, :3, 3]; Nn = np.einsum('vij,vj->vi', M[:, :3, :3], Nn); mt = g['materials'][p['material']]; pb = mt['pbrMetallicRoughness']; q = dict(name=mt['name'], col=tuple(pb['baseColorFactor'][:3]), r=pb.get('roughnessFactor', .5), alpha1=pb['baseColorFactor'][3] if mt.get('alphaMode') == 'BLEND' else 1.)
            if 'baseColorTexture' in pb: x = img(pb['baseColorTexture']['index']); q['rgb'] = np.where(x[..., :3] < .04045, x[..., :3] / 12.92, ((x[..., :3] + .055) / 1.055) ** 2.4).astype('f4'); q.update({'alpha': x[..., 3]} if x.shape[2] == 4 else {})
            if 'metallicRoughnessTexture' in pb: x = img(pb['metallicRoughnessTexture']['index']); q['rough'], q['ao'] = x[..., 1], x[..., 0]
            if 'normalTexture' in mt: q['nrm'] = img(mt['normalTexture']['index']) * 2 - 1
            if tex: q = tex.get(mt['name'], q)
            if q['name'].startswith('skin'): q['sss'] = .12
            u = acc(a['TEXCOORD_0']); out.append(part(m['name'], P @ Ci.T, acc(p['indices']).reshape(-1, 3).astype(int), q, np.stack([u[:, 0], 1 - u[:, 1]], 1), Nn @ Ci.T))
    return out
if __name__ == '__main__':
    name, who = sys.argv[1:3]; clip = sys.argv[3] if len(sys.argv) > 3 else None; t = float(sys.argv[4]) if len(sys.argv) > 4 else 0.; mo = sys.argv[5] if len(sys.argv) > 5 else None; S = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt'); ps = []; vs = []; tex = None
    for k, f in enumerate((os.path.join(S, FOLDER, who, 'body.glb'), os.path.join(S, FOLDER + '_lod', who, 'lod1.glb'), os.path.join(S, FOLDER + '_lod', who, 'lod2.glb'))):
        q = parts(f, clip and os.path.join(S, 'characters', 'anim', clip + '.glb'), t, mo, tex); tex = tex or {x['mat']['name']: x['mat'] for x in q}; h = max(x['P'][:, 2].max() for x in q); print(os.path.basename(f), sum(len(x['F']) for x in q), 'lowest', round(min(x['P'][:, 2].min() for x in q), 3))
        for x in q: x['P'] = x['P'] + A(k * 3., 0, 0)
        hd = np.concatenate([x['P'] for x in q if x['mat']['name'].startswith('eye_') and 'wet' not in x['mat']['name']]).mean(0); ps += q; vs += [(24, 3, A(k * 3., 0, .95), 1.02), (24, 2, hd + A(0, .05, -.01), .17)]
    glance(name, ps, vs, (0, 0, 0), 1, size=(330, 660), spp=8)
