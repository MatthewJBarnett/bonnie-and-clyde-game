"""Films of people who move, without Blender and without the game: from the player's camera behind, and from the side. A still picture does not show how somebody walks.
  python3 assets-src/people/film.py walks <out.mp4> [seconds]        four kinds of walk, two friends side by side
Other films give make() their people as functions of the time. Needs numpy, pillow, a C compiler (cc) and ffmpeg; bodies and clips from BC_ART_ROOT or this checkout."""
import os, sys, io, ctypes, subprocess, tempfile, numpy as np
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import check_clips as c
ART = os.path.join(os.environ.get('BC_ART_ROOT', os.path.join(HERE, '..', '..')), 'unreal', 'BonnieClyde', 'SourceArt'); W, H, FPS, TEX = 640, 480, 30, 512
def _lib():
    p = os.path.join(tempfile.gettempdir(), 'bc_film_%d.so' % os.getuid()); src = os.path.join(HERE, 'film.c')
    if not os.path.exists(p) or os.path.getmtime(p) < os.path.getmtime(src): subprocess.check_call(['cc', '-O3', '-ffast-math', '-shared', '-fPIC', src, '-o', p, '-lm'])
    return ctypes.CDLL(p)
LIB = _lib(); ptr = lambda a: a.ctypes.data_as(ctypes.c_void_p)
class Person:
    def __init__(s, path):
        s.b = c.Body(path); j, d = c.load(path); s.parts = []
        for n in j['nodes']:
            if 'mesh' not in n or 'skin' not in n: continue
            for p in j['meshes'][n['mesh']]['primitives']:
                a = p['attributes']; m = j['materials'][p['material']]; g = m.get('pbrMetallicRoughness', {}); t = g.get('baseColorTexture'); img = None
                if any(w in m['name'].lower() for w in ('wet', 'lash')): continue
                if t: v = j['bufferViews'][j['images'][j['textures'][t['index']]['source']]['bufferView']]; o = v.get('byteOffset', 0); img = np.ascontiguousarray(Image.open(io.BytesIO(d[o:o + v['byteLength']])).convert('RGBA').resize((TEX, TEX)))
                P = c.read(j, d, a['POSITION']); f = c.read(j, d, p['indices']).astype('i4').reshape(-1, 3)
                if 'hair' in m['name']: f = f[::max(1, len(f) // 9000)]
                s.parts.append((np.ascontiguousarray(P, 'f4'), np.ascontiguousarray(c.read(j, d, a['JOINTS_0']), 'i4'), np.ascontiguousarray((lambda w: w / np.maximum(w.sum(1, keepdims=True), 1e-6))(c.read(j, d, a['WEIGHTS_0'])), 'f4'), np.ascontiguousarray(c.read(j, d, a['TEXCOORD_0']) if 'TEXCOORD_0' in a else np.zeros((len(P), 2)), 'f4'), np.ascontiguousarray(f), img, np.array(g.get('baseColorFactor', [1, 1, 1, 1])[:3], 'f4')))
        s.clips = {}
    def clip(s, name):
        """places and turns of the bones for every frame of a clip, and its length"""
        if name not in s.clips: s.clips[name] = c.clip(next(q for q in (os.path.join(ART, x, 'anim', name + '.glb') for x in ('characters', 'people', 'cast')) if os.path.exists(q)), s.b)
        return s.clips[name]
    def at(s, name, t):
        """the pose at a second, between two frames"""
        P, M, T = s.clip(name); n = len(P) - 1; f = (t / T * n) % n; i = int(f); u = f - i; R = M[i] * (1 - u) + M[i + 1] * u; q, _, w = np.linalg.svd(R); return P[i] * (1 - u) + P[i + 1] * u, q @ w
def mix(a, b, u):
    q, _, w = np.linalg.svd(a[1] * (1 - u) + b[1] * u); return a[0] * (1 - u) + b[0] * u, q @ w
class View:
    def __init__(s, eye, at, lens=1.5): f = np.array(at, float) - eye; f /= np.linalg.norm(f); r = np.cross(f, [0, 1, 0]); r /= np.linalg.norm(r); s.eye = np.array(eye, float); s.R = np.stack([r, np.cross(r, f), f]); s.k = lens * H / 2
    def __call__(s, x): q = (x - s.eye) @ s.R.T; z = q[..., 2]; w = np.where(z > .05, 1 / np.maximum(z, .05), -1); return np.stack([W / 2 + q[..., 0] * w * s.k, H / 2 - q[..., 1] * w * s.k, w], -1).astype('f4')
SUN = np.array([.45, .75, .48], 'f4'); SUN /= np.linalg.norm(SUN)
def ground(view):
    """a pavement with joints every metre, so that one sees whether feet slide"""
    y, x = np.mgrid[0:H, 0:W]; d = np.stack([(x - W / 2) / view.k, -(y - H / 2) / view.k, np.ones_like(x, float)], -1) @ view.R; t = np.where(d[..., 1] < -1e-3, -view.eye[1] / np.minimum(d[..., 1], -1e-3), 0); g = view.eye + d * t[..., None]; C = np.empty((H, W, 3)); C[:] = (150, 172, 196); on = t > 0; j = np.minimum(np.abs((g[..., 0] + .5) % 1 - .5), np.abs((g[..., 2] + .5) % 1 - .5)); w = np.clip(t / view.k * 1.2, .008, .5); lum = 150 - 45 * np.clip(1.4 - j / w, 0, 1) * np.clip(12 / np.maximum(t, 1), 0, 1); far = np.clip(t / 45, 0, 1); C[on] = (lum[..., None] * np.array([1, .96, .88]) * (1 - far[..., None]) + np.array([150, 172, 196]) * far[..., None])[on]; return C
def shot(view, people, things=()):
    """people: (Person, (places, turns), (x, z), yaw); things: (points, triangles, colour 0 to 1), such as a door"""
    C = ground(view); Z = np.zeros((H, W), 'f4'); D = np.zeros((H, W), 'f4'); todo = []
    for who, (P, M), at, yaw in people:
        y = np.radians(yaw); Y = np.array([[np.cos(y), 0, np.sin(y)], [0, 1, 0], [-np.sin(y), 0, np.cos(y)]]); R = Y @ M @ np.transpose(who.b.restM, (0, 2, 1)); o = P @ Y.T - np.einsum('kij,kj->ki', R, who.b.rest) + [at[0], 0, at[1]]; T = np.ascontiguousarray(np.concatenate([R, o[..., None]], 2).reshape(-1, 12), 'f4')
        for v, q, w, uv, F, img, fac in who.parts: x = np.empty_like(v); LIB.skin(len(v), ptr(v), ptr(q), ptr(w), ptr(T), ptr(x)); todo.append((x, uv, F, img, fac))
    todo += [(np.ascontiguousarray(v, 'f4'), np.zeros((len(v), 2), 'f4'), np.ascontiguousarray(q, 'i4'), None, np.array(k, 'f4')) for v, q, k in things]
    dark = np.zeros((H, W, 3), 'u1'); one = np.zeros(3, 'f4')
    for x, uv, F, _, _ in todo: s = x - SUN * (x[:, 1:2] / SUN[1]); s[:, 1] = .002; p = view(s); LIB.fill(W, H, ptr(D), ptr(dark), len(F), ptr(F), ptr(p), ptr(np.ascontiguousarray(s, 'f4')), ptr(uv), None, TEX, ptr(one), ptr(SUN))
    C[D > 0] *= .55; C = np.ascontiguousarray(np.clip(C, 0, 255).astype('u1'))
    for x, uv, F, img, fac in todo: p = view(x); LIB.fill(W, H, ptr(Z), ptr(C), len(F), ptr(F), ptr(p), ptr(x), ptr(uv), ptr(img) if img is not None else None, TEX, ptr(fac), ptr(SUN))
    return C
def make(out, seconds, frame, columns=2):
    """frame(t) gives the pictures of one moment: (title, View, people) or (title, View, people, things)"""
    q = None
    for i in range(int(seconds * FPS)):
        L = frame(i / FPS); n = len(L); rows = (n + columns - 1) // columns; S = Image.new('RGB', (W * columns, H * rows)); d = ImageDraw.Draw(S)
        for k, (title, view, *what) in enumerate(L): S.paste(Image.fromarray(shot(view, *what)), (W * (k % columns), H * (k // columns))); d.text((W * (k % columns) + 8, H * (k // columns) + 6), title, (20, 20, 20))
        if q is None: q = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '%dx%d' % S.size, '-r', str(FPS), '-i', '-', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '21', out], stdin=subprocess.PIPE)
        q.stdin.write(S.tobytes())
    q.stdin.close(); q.wait()
