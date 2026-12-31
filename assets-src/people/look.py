"""A quick look at people in a clip, without Blender: textures, one light, no shadows. For cloth, seams and hands.
  python3 assets-src/people/look.py <out.jpg> <clip:second:angle,..> <body.glb> [<body.glb> ..]     one row for each body; clips from BC_ART_ROOT (or this checkout). Needs numpy, scipy, pillow
  two people: arrest+arrested:1.0:90 <body.glb>+<body.glb>"""
import os, sys, io, json, numpy as np
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import check_clips as c
ART = os.path.join(os.environ.get('BC_ART_ROOT', os.path.join(HERE, '..', '..')), 'unreal', 'BonnieClyde', 'SourceArt'); W, H, UP = 420, 620, 2
def thin(F, name): return F[::max(1, len(F) // 12000)] if 'hair' in name else F  # strands: enough to see the head
def body(path):
    B = c.Body(path); j, d = c.load(path); out = []
    for n in j['nodes']:
        if 'mesh' not in n or 'skin' not in n: continue
        for p in j['meshes'][n['mesh']]['primitives']:
            a = p['attributes']; m = j['materials'][p['material']]; t = m.get('pbrMetallicRoughness', {}).get('baseColorTexture'); f = np.array(m.get('pbrMetallicRoughness', {}).get('baseColorFactor', [1, 1, 1, 1])[:3])
            if any(w in m['name'].lower() for w in ('wet', 'lash')): continue
            img = None
            if t: v = j['bufferViews'][j['images'][j['textures'][t['index']]['source']]['bufferView']]; o = v.get('byteOffset', 0); img = np.asarray(Image.open(io.BytesIO(d[o:o + v['byteLength']])).convert('RGBA').resize((512, 512))) / 255.
            uv = c.read(j, d, a['TEXCOORD_0']) if 'TEXCOORD_0' in a else np.zeros((j['accessors'][a['POSITION']]['count'], 2)); out.append((c.read(j, d, a['POSITION']), c.read(j, d, a['JOINTS_0']).astype(int), c.read(j, d, a['WEIGHTS_0']), uv, thin(c.read(j, d, p['indices']).astype(int).reshape(-1, 3), m['name']), img, f))
    return B, out
APART = float(os.environ.get('APART', .75))
def draw(people, clips, t, yaw):
    """one person, or two who face each other APART m from each other: the first to the front, the second towards the first"""
    todo = []
    for who, ((B, parts), clip) in enumerate(zip(people, clips)):
        p = next(q for q in (os.path.join(ART, x, 'anim', clip + '.glb') for x in ('characters', 'people', 'cast')) if os.path.exists(q)); P, M, T = c.clip(p, B); f = min(len(P) - 1, int(round(t / T * (len(P) - 1)))); R = M[f] @ np.transpose(B.restM, (0, 2, 1)); o = P[f] - np.einsum('kij,kj->ki', R, B.rest); S = np.diag([-1., 1, -1]) if who else np.eye(3); todo.append((parts, R, o, S, np.array([0, 0, 0 if len(people) < 2 else APART * (.5 if who else -.5)])))
    w, h = W * UP, H * UP; Z = np.full((h, w), 1e9); C = np.full((h, w, 3), (.17, .18, .19)); y = np.radians(yaw); V = np.array([[np.cos(y), 0, -np.sin(y)], [0, 1, 0], [np.sin(y), 0, np.cos(y)]]); k = h / 2.0; L = np.array([.45, .55, .70])
    for (v, q, we, uv, F, img, fac), R, o, S, off in [(q, R, o, S, off) for parts, R, o, S, off in todo for q in parts]:
        x = np.einsum('vk,vkij,vj->vi', we, R[q], v) + np.einsum('vk,vki->vi', we, o[q]); x = (x @ S.T + off) @ V.T; s = np.stack([w / 2 + x[:, 0] * k, h * .955 - x[:, 1] * k, -x[:, 2]], 1); A = s[F]; n = np.cross(x[F[:, 1]] - x[F[:, 0]], x[F[:, 2]] - x[F[:, 0]]); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9); n *= np.sign(n[:, 2:] + 1e-9); sh = .30 + .75 * np.clip(n @ (L / np.linalg.norm(L)), 0, 1)
        lo = np.maximum(np.floor(A[:, :, :2].min(1)).astype(int), 0); hi = np.minimum(np.ceil(A[:, :, :2].max(1)).astype(int), (w - 1, h - 1)); U = uv[F]
        for i in np.flatnonzero((hi > lo - 1).all(1)):
            (ax, ay, az), (bx, by, bz), (cx, cy, cz) = A[i]; D = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
            if abs(D) < 1e-9: continue
            X, Y = np.meshgrid(np.arange(lo[i, 0], hi[i, 0] + 1), np.arange(lo[i, 1], hi[i, 1] + 1)); a = ((by - cy) * (X - cx) + (cx - bx) * (Y - cy)) / D; b = ((cy - ay) * (X - cx) + (ax - cx) * (Y - cy)) / D; g = 1 - a - b; z = a * az + b * bz + g * cz; ok = (a >= -1e-6) & (b >= -1e-6) & (g >= -1e-6) & (z < Z[Y, X])
            if not ok.any(): continue
            Xo, Yo = X[ok], Y[ok]
            if img is None: col = np.ones((len(Xo), 4))
            else: q_ = (a[ok][:, None] * U[i, 0] + b[ok][:, None] * U[i, 1] + g[ok][:, None] * U[i, 2]) % 1; col = img[(q_[:, 1] * 511).astype(int), (q_[:, 0] * 511).astype(int)]
            m = col[:, 3] > .4; Z[Yo[m], Xo[m]] = z[ok][m]; C[Yo[m], Xo[m]] = col[m, :3] * fac * sh[i]
    return Image.fromarray((np.clip(C, 0, 1) ** .9 * 255).astype('u1')).resize((W, H), Image.LANCZOS)
if __name__ == '__main__':
    out, shots, files = sys.argv[1], [s.split(':') for s in sys.argv[2].split(',')], sys.argv[3:]; S = Image.new('RGB', (W * len(shots), H * len(files)))
    for r, p in enumerate(files):
        people = [body(q) for q in p.split('+')]
        for i, (n, t, a) in enumerate(shots): S.paste(draw(people, n.split('+'), float(t), float(a)), (W * i, H * r)); print(p.split('/')[-2], n, t, flush=True)
    S.save(out, quality=88)
