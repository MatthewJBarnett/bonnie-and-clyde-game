"""Python side of quick.c: Look() collects meshes in the author frame and renders them in seconds."""
import ctypes as ct, os, subprocess, math, numpy as np
from core import clib
def normals(P, F):
    F = np.asarray(F); n = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]]); N = np.zeros_like(P, 'f8')
    for i in range(4): np.add.at(N, F[:, i], n)
    return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
D = os.path.dirname(os.path.abspath(__file__)); TMP = os.path.join(D, '..', '..', '.tmp'); os.makedirs(TMP, exist_ok=True); OUT = os.path.join(D, '..', '..', 'shots', 'blender', 'characters'); os.makedirs(OUT, exist_ok=True)
L_ = clib('quick'); FP = ct.POINTER(ct.c_float)
class Mat(ct.Structure): _fields_ = [('w', ct.c_int), ('h', ct.c_int), ('rgb', FP), ('nrm', FP), ('orm', FP), ('a', FP), ('col', ct.c_float * 3), ('rough', ct.c_float), ('sss', ct.c_float), ('spec', ct.c_float), ('sheen', ct.c_float), ('nstr', ct.c_float), ('two', ct.c_int)]
f4 = lambda a: np.ascontiguousarray(a, 'f4')
def ptr(a): return a.ctypes.data_as(FP)
def lin(a): a = np.asarray(a, 'f4'); return np.where(a < .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)
def srgb(a): a = np.clip(a, 0, None); return np.where(a < .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055)
class Look:
    def __init__(s): s.V, s.N, s.U, s.C, s.T, s.M, s.m, s.k, s.n = [], [], [], [], [], [], [], [], 0
    def mat(s, col=(.55, .47, .4), rough=.5, sss=0., spec=1., sheen=0., rgb=None, nrm=None, orm=None, a=None, nstr=1.):
        """textures: float arrays, rgb linear, nrm -1..1 with green up, orm = (roughness, ao)"""
        t = next((x for x in (rgb, nrm, orm, a) if x is not None), None); h, w = t.shape[:2] if t is not None else (0, 0); big = lambda x: x if x is None or x.shape[0] == h else np.repeat(np.repeat(x, h // x.shape[0], 0), w // x.shape[1], 1); arr = [None if x is None else f4(big(np.asarray(x))) for x in (rgb, nrm, orm, a)]; s.k.append(arr); s.m.append(Mat(w, h, *[FP() if x is None else ptr(x) for x in arr], (ct.c_float * 3)(*col), rough, sss, spec, sheen, nstr, 1)); return len(s.m) - 1
    def add(s, P, F, m, uv=None, col=None, N=None):
        """uv: per vertex (n,2), or per corner (faces,k,2)"""
        P = np.asarray(P); F = np.asarray(F); N = normals(P, F if F.shape[1] == 4 else np.c_[F, F[:, 2]]) if N is None else N
        if uv is not None and np.ndim(uv) == 3: k = F.shape[1]; i = F.ravel(); P = P[i]; N = N[i]; col = None if col is None else np.asarray(col)[i]; uv = np.reshape(uv, (-1, 2)); F = np.arange(len(P)).reshape(-1, k)
        T = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]) if F.shape[1] == 4 else F
        s.V.append(P); s.N.append(N); s.U.append(np.zeros((len(P), 2)) if uv is None else uv); s.C.append(np.ones((len(P), 3)) if col is None else np.broadcast_to(col, (len(P), 3))); s.T.append(T + s.n); s.M.append(np.full(len(T), m)); s.n += len(P)
    def shoot(s, name, views, c, r, size=(560, 700), spp=6, lens=85, key=1., sky=.42, thr=3, bg=(.22, .23, .25), exp=1., keydir=(-1.6, 2.6, 1.9)):
        """views [(yaw, pitch[, centre, radius])]. yaw 0 = from the front, positive = towards the person's left"""
        from PIL import Image
        V = f4(np.concatenate(s.V)); N = f4(np.concatenate(s.N)); U = f4(np.concatenate(s.U)); C = f4(np.concatenate(s.C)); T = np.ascontiguousarray(np.concatenate(s.T), 'i4'); Mt = np.ascontiguousarray(np.concatenate(s.M), 'i4'); ms = (Mat * len(s.m))(*s.m); W, H = size; ims = []
        for v in views:
            cc = np.array(v[2] if len(v) > 2 else c, 'f8'); rr = v[3] if len(v) > 3 else r; k = rr * rr * key
            y, p = math.radians(v[0]), math.radians(v[1]); d = np.array([math.sin(y) * math.cos(p), math.cos(y) * math.cos(p), math.sin(p)]); fov = math.atan(12 / lens * 1.0); o = cc + d * rr / math.tan(fov); f = -d; ri = np.array([math.cos(y), -math.sin(y), 0]); u = np.cross(ri, f); u = u if u[2] > 0 or abs(p) > 1.5 else -u
            la = []
            for q, col, rad in ((np.array(keydir), (13.5, 12.6, 11.4), .55), (np.array((2.8, 1.8, .3)), (2.6, 2.9, 3.4), 1.1), (np.array((1.3, -2.6, 2.2)), (8, 8.2, 8.6), .5)):
                q = np.array([q[0] * math.cos(y * .6) + q[1] * math.sin(y * .6), -q[0] * math.sin(y * .6) + q[1] * math.cos(y * .6), q[2]]); la += [*(cc + q * rr), *(np.array(col) * k), rad * rr]
            env = f4([sky * .9, sky * .98, sky * 1.1, sky * .35, sky * .3, sky * .26, *bg]); cam = f4([*o, *ri, *u, *f, math.tan(fov)]); la = f4(la); out = np.zeros((H, W, 3), 'f4')
            L_.render(len(V), ptr(V), ptr(N), ptr(U), ptr(C), len(T), T.ctypes.data_as(ct.POINTER(ct.c_int)), Mt.ctypes.data_as(ct.POINTER(ct.c_int)), ms, 3, ptr(la), ptr(env), ptr(cam), W, H, spp, thr, ptr(out))
            x = out * exp; x = x * (1 + x / 9) / (1 + x * .55) * 1.18; ims.append((np.clip(srgb(x), 0, 1) * 255).astype('u1'))
        f = os.path.join(OUT, name + '.png'); Image.fromarray(np.concatenate(ims, 1)).save(f); print('SHOT', f)
def ball(R=1.2, n=48, m=24):
    a = np.linspace(0, 2 * np.pi, n + 1)[:-1]; b = np.linspace(1e-3, np.pi - 1e-3, m + 1); P = np.array([[math.sin(x) * math.cos(y) * R, math.cos(x) * R, math.sin(x) * math.sin(y) * R] for x in b for y in a]); return P, np.array([(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m) for j in range(n)])
