"""Shows surfaces in low sunlight without waiting for Blender: /opt/blender/bin/python assets-src/materials/look.py <res> [@sheet] <name>...
-> shots/blender/mat_<name>.png: left the tile repeated 3 x 3, right close up. Direct sun with shadows cast by the height map, sky light with occlusion, GGX gloss."""
import numpy as np, os, sys, json
from PIL import Image
Image.MAX_IMAGE_PIXELS = None
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
def nrm(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
SUN = nrm(np.array([-.75, .28, .62])); SUNC = np.array([1, .92, .80]) * 3.6; SKY = np.array([.50, .66, 1.]) * 1.0
def pyramid(a):
    o = [a.astype('f4')]
    while o[-1].shape[0] > 4: q = o[-1]; n = q.shape[0] // 2; o.append(q.reshape(n, 2, n, 2, -1).mean((1, 3)))
    return o
def read(p, uv, lv):
    out = np.zeros(uv.shape[:-1] + (p[0].shape[-1],), 'f4'); l = np.clip(np.floor(lv), 0, len(p) - 1).astype(int)
    for k in np.unique(l):
        m = l == k; q = p[k]; n = q.shape[0]; x = uv[m, 0] * n - .5; y = -uv[m, 1] * n - .5; i = np.floor(x).astype(int); j = np.floor(y).astype(int); fx = (x - i)[:, None]; fy = (y - j)[:, None]
        out[m] = (q[j % n, i % n] * (1 - fx) + q[j % n, (i + 1) % n] * fx) * (1 - fy) + (q[(j + 1) % n, i % n] * (1 - fx) + q[(j + 1) % n, (i + 1) % n] * fx) * fy
    return out
def shadow(h, W):
    n = h.shape[0]; px = n / W; d = SUN[:2] / np.linalg.norm(SUN[:2]); ta = SUN[2] / np.linalg.norm(SUN[:2]); s = np.full_like(h, -9.); span = float(h.max() - h.min()) / ta * px
    for q in np.unique(np.round(np.linspace(1, max(2, min(span, 260)), 48), 1)): s = np.maximum(s, np.roll(h, (int(round(d[1] * q)), -int(round(d[0] * q))), (0, 1)) - q / px * ta)
    return 1 - np.clip((s - h) * px / 1.2, 0, 1)
def env(d, rough): t = np.clip(d[..., 2:3] * .5 + .5, 0, 1); sky = np.array([.62, .74, .95]) * (1 - t) + SKY * t; g = np.array([.20, .17, .13]); k = 1 / (1 + np.exp(-(d[..., 2:3]) / (.04 + .5 * rough))); return g * (1 - k) + sky * k * 1.1
def shade(P, T, B, Nn, V, uv, lv, M):
    c = read(M['bc'], uv, lv); al = c[..., 3:4] if c.shape[-1] == 4 else None; c = c[..., :3]; n = read(M['n'], uv, lv) * 2 - 1; o = read(M['orm'], uv, lv); ao, r, m = o[..., 0:1], np.clip(o[..., 1:2], .05, 1), o[..., 2:3]; sh = read(M['sh'], uv, lv)
    if al is not None: c = c * al + (1 - al) * np.array([.23, .20, .165]); r = r * al + .85 * (1 - al); n = n * al + (1 - al) * np.array([0, 0, 1])
    N = nrm(T * n[..., 0:1] - B * n[..., 1:2] + Nn * n[..., 2:3]); L = SUN; H = nrm(L + V); d = lambda a, b: np.clip((a * b).sum(-1, keepdims=True), 0, 1); nl = d(N, L) * sh * (d(Nn, L) > 0); nv = np.maximum(d(N, V), .03); nh = d(N, H); vh = d(V, H); a = r * r; F0 = .04 * (1 - m) + c * m
    D = a * a / (np.pi * (nh * nh * (a * a - 1) + 1) ** 2); k = a / 2; G = 1 / ((d(N, L) * (1 - k) + k) * (nv * (1 - k) + k) * 4); F = F0 + (1 - F0) * (1 - vh) ** 5; Fv = F0 + (np.maximum(1 - r, F0) - F0) * (1 - nv) ** 5
    R = nrm(2 * (N * V).sum(-1, keepdims=True) * N - V); so = np.clip((nv + ao) ** (2 ** (-16 * r - 1)) - 1 + ao, 0, 1); up = N[..., 2:3] * .5 + .5; amb = np.array([.20, .17, .13]) * (1 - up) + SKY * up
    return c * (1 - m) * (SUNC * nl / np.pi * (1 - F) + amb * ao) + SUNC * nl * D * G * F + env(R, r) * Fv * so
def view(M, W, eye, tgt, fov, size, ball=True):
    w, h = size; w2, h2 = w * 2, h * 2; f = nrm(np.array(tgt, 'f8') - eye); r = nrm(np.cross(f, [0, 0, 1])); u = np.cross(r, f); t = np.tan(np.radians(fov / 2)); X, Y = np.meshgrid((np.arange(w2) + .5) / w2 * 2 - 1, 1 - (np.arange(h2) + .5) / h2 * 2); D = nrm(f + r * (X * t)[..., None] + u * (Y * t * h / w)[..., None]); E = np.array(eye, 'f8'); n = M['bc'][0].shape[0]
    tp = -E[2] / np.minimum(D[..., 2], -1e-3); P = E + D * tp[..., None]; px = tp * 2 * t / w2 / np.maximum(np.abs(D[..., 2]), .2) ** .6; one = np.ones(P.shape); I = shade(P, one * [1, 0, 0], one * [0, 1, 0], one * [0, 0, 1], -D, P[..., :2] / W, np.log2(np.maximum(px * n / W, 1)), M)
    C = np.array([.40 * W, .02 * W, .16 * W]); R = .16 * W; oc = E - C
    # contact shadow of the ball on the ground
    q = C - P; al = (q * SUN).sum(-1, keepdims=True); d2 = np.linalg.norm(q - SUN * al, axis=-1, keepdims=True)
    if ball:
        I = I * np.where(d2 < R, .32, 1); I = I * (1 - .55 * np.clip(1 - np.linalg.norm(P[..., :2] - C[:2], axis=-1, keepdims=True) / (1.3 * R), 0, 1)); b = (D * oc).sum(-1); q = b * b - ((oc ** 2).sum() - R * R); hit = q > 0; ts = -b - np.sqrt(np.maximum(q, 0)); S = E + D * ts[..., None]; Nn = nrm(S - C); T = nrm(np.stack([-Nn[..., 1], Nn[..., 0], 0 * Nn[..., 0]], -1)); B = np.cross(Nn, T); th = np.arctan2(Nn[..., 1], Nn[..., 0]); uv = np.stack([th * R / W, np.arcsin(np.clip(Nn[..., 2], -1, 1)) * R / W], -1); J = shade(S, T, B, Nn, -D, uv, np.log2(np.maximum(ts * 2 * t / w2 * n / W / .7, 1)), M); I = np.where(hit[..., None], J, I)
    I = I.reshape(h, 2, w, 2, 3).mean((1, 3)) * .62; I = (I * (2.51 * I + .03)) / (I * (2.43 * I + .59) + .14); I = np.clip(I, 0, 1); return Image.fromarray((np.where(I <= .0031308, I * 12.92, 1.055 * I ** (1 / 2.4) - .055) * 255 + .5).astype('u1'))
def load(name, res):
    D = os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt/materials') if res == 4096 else os.path.join(ROOT, '.tmp/matprev'); J = json.load(open(f'{D}/{name}/{name}.json')); g = lambda k: np.asarray(Image.open(f"{D}/{J['maps'][k]}"), 'f4'); c = g('basecolor') / 255; c[..., :3] = np.where(c[..., :3] <= .04045, c[..., :3] / 12.92, ((c[..., :3] + .055) / 1.055) ** 2.4)
    if 'opacity' in J['maps']: c = np.dstack([c, g('opacity') / 255])
    h = g('height') / 65535 * J['height_m']; return dict(bc=pyramid(c), n=pyramid(g('normal') / 255), orm=pyramid(g('orm') / 255), sh=pyramid(shadow(h, J['size_m'][0])[..., None])), J
def shot(name, res, size=(800, 600)):
    M, J = load(name, res); W = J['size_m'][0]; a = view(M, W, (0, -1.25 * W, .95 * W), (0, -.05 * W, 0), 50, size); b = view(M, W, (-.16 * W, -.36 * W, .24 * W), (-.12 * W, -.12 * W, 0), 42, size, False); o = Image.new('RGB', (size[0] * 2, size[1])); o.paste(a, (0, 0)); o.paste(b, (size[0], 0)); return o
if __name__ == '__main__':
    a = sys.argv[1:]; res = int(a[0]); d = os.path.join(ROOT, 'shots/blender'); os.makedirs(d, exist_ok=True)
    if a[1][0] == '@':
        ims = [(n, shot(n, res, (500, 380))) for n in a[2:]]; o = Image.new('RGB', (1000, 384 * len(ims)))
        for i, (n, m) in enumerate(ims): o.paste(m, (0, 384 * i))
        o.save(f'{d}/mat_{a[1][1:]}.png')
    else:
        for n in a[1:]: shot(n, res).save(f'{d}/mat_{n}.png')
