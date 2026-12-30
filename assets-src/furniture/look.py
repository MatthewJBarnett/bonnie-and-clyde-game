"""Contact pictures from the exported .glb files, without Blender:  python look.py out.png [--w=1500] [--h=760] [--view=x,y,z] [--zoom=1] [--at=x,y,z] [--cols=n] name ...  or 'name@door_main=70' to open a part."""
import json, struct, os, sys, ctypes, subprocess, math, functools
import numpy as np
from PIL import Image
H = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.join(H, '..', '..'); D = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'furniture'); so = os.path.join(ROOT, '.tmp', 'furn_ren.so')
if not os.path.exists(so) or os.path.getmtime(so) < max(os.path.getmtime(os.path.join(H, f)) for f in ('ren.cpp', 'ao.cpp')): subprocess.check_call(['c++', '-O3', '-ffast-math', '-march=native', '-shared', '-fPIC', '-pthread', '-std=c++17', '-o', so, os.path.join(H, 'ren.cpp')])
class Tex(ctypes.Structure): _fields_ = [('p', ctypes.c_void_p), ('w', ctypes.c_int), ('h', ctypes.c_int)]
class Mat(ctypes.Structure): _fields_ = [('bc', Tex), ('nm', Tex), ('orm', Tex), ('r', ctypes.c_float), ('m', ctypes.c_float), ('a', ctypes.c_float), ('e', ctypes.c_float * 3), ('c', ctypes.c_float * 3)]
keep = {}
def tex(uri, ch, half=True):
    if uri not in keep:
        im = Image.open(os.path.join(D, uri)).convert('RGBA' if ch == 4 else 'RGB'); im = im.resize((im.width // 2, im.height // 2), Image.BOX) if half and im.width > 2048 and 'print' not in uri else im; a = np.ascontiguousarray(np.asarray(im)); keep[uri] = (a, Tex(a.ctypes.data, im.width, im.height))
    return keep[uri][1]
def load(n):
    part = {}
    if '@' in n: n, q = n.split('@'); part = {k: float(v) for k, v in (x.split('=') for x in q.split(','))}
    b = open(os.path.join(D, n + '.glb'), 'rb').read(); jl = struct.unpack('<I', b[12:16])[0]; J = json.loads(b[20:20 + jl]); B = b[28 + jl:]
    def acc(i): a = J['accessors'][i]; v = J['bufferViews'][a['bufferView']]; t = {5126: np.float32, 5121: np.uint8, 5123: np.uint16, 5125: np.uint32}[a['componentType']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]; r = np.frombuffer(B, t, a['count'] * k, v['byteOffset']).reshape(-1, k); return r.astype(np.float32) / np.iinfo(t).max if a.get('normalized') else r
    out = []
    dad = {c: i for i, q in enumerate(J['nodes']) for c in q.get('children', [])}
    def move(q, V, N):
        if q['name'] in part:
            a = part[q['name']]; ax = q['name']
            if ax.startswith('drawer'): V = V + [0, a, 0]
            else: a = math.radians(a); c, s = math.cos(a), math.sin(a); R = np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]]) if ax not in ('door_oven', 'lid', 'fallboard') else np.array([[1, 0, 0], [0, c, -s], [0, s, c]]); V, N = V @ R.T, N @ R.T
        t = q.get('translation', [0, 0, 0]); return V + [t[0], -t[2], t[1]], N
    for ni, nd in enumerate(J['nodes']):
        if 'mesh' not in nd or nd['name'].startswith('UCX'): continue
        for p in J['meshes'][nd['mesh']]['primitives']:
            A = p['attributes']; V, N = acc(A['POSITION']), acc(A['NORMAL']); f = lambda q: np.stack([q[:, 0], -q[:, 2], q[:, 1]], 1); V, N = f(V), f(N)
            i = ni
            while i is not None: V, N = move(J['nodes'][i], V, N); i = dad.get(i)
            uv = acc(A['TEXCOORD_0']).copy(); uv[:, 1] = 1 - uv[:, 1]; out.append((J['materials'][p['material']], J, V, N, uv, acc(A['COLOR_0'])[:, :3], acc(p['indices']).reshape(-1, 3)))
    return out
def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]; o = dict(x[2:].split('=', 1) for x in sys.argv[1:] if x.startswith('--')); W, Hh = int(o.get('w', 1500)), int(o.get('h', 760)); view = np.array([float(x) for x in o.get('view', '-.35,-1.6,.5').split(',')]); names = a[1:]; cols = int(o.get('cols', len(names))); L = [load(n) for n in names]; P, NN, UV, C, T, M, mats, mi = [], [], [], [], [], [], [], {}; y = 0; off = 0; lo, hi = [], []
    for r in range(0, len(L), cols):
        row = L[r:r + cols]; bb = [(np.min([q[2].min(0) for q in p], 0), np.max([q[2].max(0) for q in p], 0)) for p in row]; g = .12 * max(.2, max((h - l)[0] for l, h in bb)); x = -(sum((h - l)[0] for l, h in bb) + g * (len(row) - 1)) / 2
        for p, (l, h) in zip(row, bb):
            d = np.array([x - l[0], y - h[1], -min(l[2], 0) if len(L) > 1 else 0]); x += (h - l)[0] + g; lo.append(l + d); hi.append(h + d)
            for m, J, V, N, uv, c, t in p:
                k = m['name']
                if k not in mi:
                    im = lambda q: J['images'][J['textures'][q['index']]['source']]['uri']; pb = m['pbrMetallicRoughness']; q = Mat(); f = pb.get('baseColorFactor', [1, 1, 1, 1]); q.c[:] = f[:3]; q.a = 2 if m.get('alphaMode') == 'MASK' else f[3]; q.r = pb.get('roughnessFactor', 1); q.m = pb.get('metallicFactor', 1); q.e[:] = [6 * z if 'lit' in k or 'glow' in k else z for z in m.get('emissiveFactor', [0, 0, 0])]
                    if 'baseColorTexture' in pb: q.bc = tex(im(pb['baseColorTexture']), 4 if q.a == 2 else 3)
                    if 'normalTexture' in m: q.nm = tex(im(m['normalTexture']), 3); q.orm = tex(im(m['occlusionTexture']), 3)
                    mi[k] = len(mats); mats.append(q)
                P.append(V + d); NN.append(N); UV.append(uv); C.append(c); T.append(t.astype(np.int64) + off); M.append(np.full(len(t), mi[k])); off += len(V)
        y -= max((h - l)[1] for l, h in bb) + g + max((h - l)[2] for l, h in bb) * .55
    f32 = lambda x: np.ascontiguousarray(np.concatenate(x).astype(np.float32)); P, NN, UV, C = map(f32, (P, NN, UV, C)); T = np.ascontiguousarray(np.concatenate(T).astype(np.int32)); M = np.ascontiguousarray(np.concatenate(M).astype(np.int32)); los, his = lo, hi; lo, hi = np.min(lo, 0), np.max(hi, 0); mid = (lo + hi) / 2; dv = view / np.linalg.norm(view); f = -dv; rr = np.cross(f, [0, 0, 1]); rr /= np.linalg.norm(rr); uu = np.cross(rr, f); K = np.array([[(lo, hi)[i][0], (lo, hi)[j][1], (lo, hi)[k][2]] for i in (0, 1) for j in (0, 1) for k in (0, 1)]) - mid; k = .22; fit = np.array(L_ := [c for l, h in zip(los, his) for c in [[(l, h)[i][0], (l, h)[j][1], (l, h)[m][2]] for i in (0, 1) for j in (0, 1) for m in (0, 1)]])
    dist = 5 * np.linalg.norm(hi - lo)
    for _ in range(12): K = fit - mid; z = dist + K @ f; px, py = K @ rr / z / k, K @ uu / z / (k * Hh / W); mid = mid + rr * (px.max() + px.min()) / 2 * dist * k + uu * (py.max() + py.min()) / 2 * dist * k * Hh / W; dist *= max(np.ptp(px), np.ptp(py)) / 2 * 1.04
    at = np.array([float(x) for x in o['at'].split(',')]) if 'at' in o else mid; dist /= float(o.get('zoom', 1)); cam = np.array([*(at + dv * dist), *at, k], np.float32); S = ctypes.CDLL(so); S.render.argtypes = [ctypes.c_void_p] * 4 + [ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_float, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_void_p, ctypes.c_int]; out = np.empty((Hh, W, 3), np.float32); ma = (Mat * len(mats))(*mats)
    hung = lo[2] < -.05; S.render(P.ctypes.data, NN.ctypes.data, UV.ctypes.data, C.ctypes.data, len(P), T.ctypes.data, M.ctypes.data, len(T), ma, cam.ctypes.data, -1e3 if hung else 0., W, Hh, int(o.get('spp', 3)), out.ctypes.data, 2); x = out * float(o.get('ex', 1.0)); x = x * (2.51 * x * .6 + .03) / (x * .6 * (2.43 * x * .6 + .59) + .14) * .6 if 0 else (lambda q: (q * (2.51 * q + .03)) / (q * (2.43 * q + .59) + .14))(x * .75); Image.fromarray((np.clip(x, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).save(a[0])
main()
