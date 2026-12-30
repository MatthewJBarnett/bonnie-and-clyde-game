"""Texture atlases for the cars, painted in numpy: material swatches plus unique patches with occlusion, dust, splashes and wear."""
import numpy as np, math, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from cars_mesh import sstep, unit, lerp
A = np.asarray
FD = '/usr/share/fonts/truetype/'
def font(n, s): return ImageFont.truetype(FD + {'serif': 'liberation/LiberationSerif-Bold.ttf', 'sans': 'liberation/LiberationSans-Bold.ttf', 'narrow': 'liberation/LiberationSansNarrow-Bold.ttf', 'ital': 'liberation/LiberationSerif-BoldItalic.ttf'}[n], int(s))

# ---- noise ----
def _h(ix, iy, iz, s): n = (ix * 374761393 + iy * 668265263 + iz * 2147483647 + s * 1274126177) & 0xffffffff; n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; return ((n ^ (n >> 16)) & 0xffff) / 65535.
def noise(p, s=0):
    p = A(p, float); i = np.floor(p).astype(np.int64); f = p - i; f = f * f * (3 - 2 * f); r = 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1): r = r + _h(i[..., 0] + dx, i[..., 1] + dy, i[..., 2] + dz, s) * (f[..., 0] if dx else 1 - f[..., 0]) * (f[..., 1] if dy else 1 - f[..., 1]) * (f[..., 2] if dz else 1 - f[..., 2])
    return r
def fbm(p, o=4, s=0): return sum(noise(A(p) * 2 ** k, s + k) * .5 ** k for k in range(o)) / sum(.5 ** k for k in range(o))
def uvgrid(w, h): U, V = np.meshgrid((np.arange(w) + .5) / w, (np.arange(h) + .5) / h); return U, V  # V up
def n2(U, V, f, o=4, s=0): return fbm(np.stack([U * f, V * f, U * 0 + s * 7.3], 2), o, s)
def rgb(hexv): return A([(hexv >> 16 & 255) / 255, (hexv >> 8 & 255) / 255, (hexv & 255) / 255])
def lin(c): c = A(c, float); return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)
def flat(U, c): return np.ones(U.shape + (3,)) * A(c, float)
DUST = A([.60, .50, .39])

# ---- swatches: fn(U, V, spec) -> rgb, rough, metal, height ----
def _metal(c, r0, r1, spot=0, m=1.): 
    def f(U, V, sp):
        n = n2(U, V, 5, 4, 1); p = sstep(.66, .8, n2(U, V, 22, 3, 2)); C = flat(U, c) * (.93 + .12 * n[..., None]); C = C * (1 - spot * p[..., None] * A([.35, .5, .65])); return C, r0 + (r1 - r0) * n + spot * .4 * p, m * (1 - spot * .7 * p), n * 0
    return f
def _enamel(key, c=None, r=.34, wear=.5):
    def f(U, V, sp):
        cc = A(c if c is not None else rgb(sp[key])); n = n2(U, V, 6, 4, 3); d = sstep(.45, .8, n2(U, V, 3, 5, 4)) * wear; C = flat(U, cc) * (.88 + .2 * n[..., None]); return lerp(C, DUST, .30 * d[..., None]), r + .35 * d, U * 0, n * 0
    return f
def _rubber(U, V, sp): n = n2(U, V, 8, 4, 5); d = sstep(.4, .8, n2(U, V, 4, 4, 6)); return lerp(flat(U, [.105, .10, .097]) * (.8 + .4 * n[..., None]), DUST, .28 * d[..., None]), .82 + .1 * n, U * 0, n * .2
def _leather(c, pleat):
    def f(U, V, sp):
        cc = rgb(sp.get(c, 0x3a2418)) if isinstance(c, str) else A(c); g = n2(U, V, 60, 2, 7); w = n2(U, V, 5, 4, 8); C = flat(U, cc) * (.72 + .45 * w[..., None]) * (.9 + .2 * g[..., None]); h = g * .12 
        if pleat: x = (U * pleat) % 1; prof = np.sqrt(np.clip(1 - (2 * x - 1) ** 2, 0, 1)); h = h + prof * 1.4; C = C * (.5 + .5 * np.clip(prof * 1.5, 0, 1))[..., None]
        return C, .48 + .25 * w, U * 0, h
    return f
def _cloth(c, f1=90, rib=0):
    def f(U, V, sp):
        cc = rgb(sp[c]) if isinstance(c, str) else A(c); w = n2(U, V, 4, 4, 9); t = (np.sin(U * f1 * 2 * math.pi) * np.sin(V * f1 * 2 * math.pi)) * .5 + .5; C = flat(U, cc) * (.78 + .34 * w[..., None]) * (.88 + .14 * t[..., None]); h = t * .35 + w * .4
        if rib: x = (U * rib) % 1; pr = np.sqrt(np.clip(1 - (2 * x - 1) ** 2, 0, 1)); h = h + pr * 1.2; C = C * (.6 + .4 * np.clip(pr * 1.6, 0, 1))[..., None]
        return C, .93 + 0 * U, U * 0, h
    return f
def _wood(c):
    def f(U, V, sp): g = n2(U * 1, V * 14, 3, 5, 10); s = n2(U * 2, V * 60, 3, 2, 11); C = flat(U, c) * (.62 + .55 * g[..., None]) * (.88 + .2 * s[..., None]); return C, .5 + .3 * s, U * 0, g * .5
    return f
def _iron(c, m=.35, r=.62, rust=.4):
    def f(U, V, sp):
        cc = rgb(sp[c]) if isinstance(c, str) else A(c); n = n2(U, V, 9, 5, 12); k = sstep(.52, .75, n2(U, V, 5, 5, 13)) * rust; o = sstep(.5, .7, n2(U, V, 4, 4, 14)) * .5; C = flat(U, cc) * (.75 + .4 * n[..., None]); C = lerp(C, A([.36, .22, .13]) * (.7 + .5 * n[..., None]), k[..., None]); return C * (1 - .55 * o[..., None]), r + .2 * n - .25 * o, m * (1 - k), n * 1.0
    return f
def _core(U, V, sp): x = (U * 26) % 1; y = (V * 40) % 1; a = (x < .28) | (y < .3); return np.where(a[..., None], A([.30, .27, .22]), A([.03, .03, .03])), .6 + 0 * U, a * .5, a * 1.
def _ribs(U, V, sp): x = (V * 14) % 1; h = sstep(.0, .2, x) * (1 - sstep(.55, .75, x)); n = n2(U, V, 5, 5, 15); C = lerp(flat(U, [.09, .088, .085]) * (.7 + .5 * h[..., None]), DUST, (.62 * sstep(.35, .75, n + (1 - h) * .25))[..., None]); return C, .88 + 0 * U, U * 0, h * 1.6
def _turned(U, V, sp): x, y = (U * 14) % 1 - .5, (V * 6) % 1 - .5; r = np.hypot(x, y); a = np.arctan2(y, x); s = .5 + .5 * np.sin(a * 2 + r * 6); return flat(U, [.70, .68, .63]) * (.72 + .35 * s[..., None]), .28 + .2 * s, U * 0 + 1, s * .3
def _draw(fn, rough=.45, metal=0., spec=None):
    def f(U, V, sp):
        h, w = U.shape; k = 4; im = Image.new('RGB', (w * k, h * k)); fn(ImageDraw.Draw(im), w * k, h * k, sp); im = im.resize((w, h), Image.LANCZOS); C = np.asarray(im, float)[::-1] / 255; return C, np.full(U.shape, rough), np.full(U.shape, metal), C.mean(2) * .3
    return f
def _dial(d, cx, cy, r, sp, n, top, f, face=(222, 210, 178)):
    d.ellipse((cx - r * 1.13, cy - r * 1.13, cx + r * 1.13, cy + r * 1.13), fill=(168, 164, 154)); d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=face)
    for i in range(n + 1):
        a = math.radians(225 - 270 * i / n); c, s = math.cos(a), -math.sin(a); d.line((cx + c * r * .80, cy + s * r * .80, cx + c * r * .95, cy + s * r * .95), fill=(30, 26, 22), width=max(2, int(r * .035)))
        if i % 2 == 0 and r > 20: t = str(int(top * i / n)); d.text((cx + c * r * .60, cy + s * r * .60), t, font=font('narrow', r * .24), fill=(30, 26, 22), anchor='mm')
    a = math.radians(225 - 12); d.line((cx, cy, cx + math.cos(a) * r * .8, cy - math.sin(a) * r * .8), fill=(140, 30, 20), width=max(2, int(r * .05))); d.ellipse((cx - r * .09, cy - r * .09, cx + r * .09, cy + r * .09), fill=(40, 36, 30))
def _dash(d, w, h, sp):
    d.rectangle((0, 0, w, h), fill=(26, 24, 22)); d.rounded_rectangle((w * .01, h * .03, w * .99, h * .97), h * .47, fill=(150, 146, 136)); d.rounded_rectangle((w * .025, h * .08, w * .975, h * .92), h * .42, fill=(118, 112, 100))
    for i in range(26):
        for j in range(7): x, y = w * (.06 + i * .035), h * (.13 + j * .125); d.arc((x - h * .07, y - h * .07, x + h * .07, y + h * .07), 20 + i * 40, 200 + i * 40, fill=(160, 154, 142), width=3)
    _dial(d, w * .5, h * .5, h * .36, sp, 10, sp.get('mph', 100), 0); _dial(d, w * .2, h * .52, h * .25, sp, 4, 4, 0); _dial(d, w * .8, h * .52, h * .25, sp, 6, 60, 0)
def _badge(d, w, h, sp):
    t = sp.get('badge', 'V8'); bg = sp.get('badge_bg', (28, 42, 96)); d.rectangle((0, 0, w, h), fill=(150, 148, 142)); d.ellipse((w * .02, h * .02, w * .98, h * .98), fill=(200, 196, 186)); d.ellipse((w * .10, h * .10, w * .90, h * .90), fill=bg); f = font('ital' if len(t) > 2 else 'sans', h * (.5 if len(t) <= 2 else 1.35 / len(t))); d.text((w / 2, h / 2), t, font=f, fill=(226, 220, 204), anchor='mm')
def _v8(d, w, h, sp): d.rectangle((0, 0, w, h), fill=(150, 148, 142)); d.text((w * .5, h * .5), sp.get('badge', 'V8')[:2], font=font('sans', h * .7), fill=(210, 206, 196), anchor='mm')
# name: (atlas, metres (w, h), pixels at 1024 (w, h), painter)
SW = {
 'paint': ('paint', (.5, .5), (96, 96), None),
 'chrome': ('trim', (.4, .4), (80, 80), _metal([.80, .79, .77], .10, .26, .35)), 'nickel': ('trim', (.4, .4), (64, 64), _metal([.74, .70, .63], .18, .36, .4)),
 'alu': ('trim', (.3, .3), (48, 48), _metal([.62, .62, .61], .38, .55, .5)), 'brass': ('trim', (.3, .3), (48, 48), _metal([.72, .54, .27], .25, .45, .6)),
 'black': ('trim', (.5, .5), (80, 80), _enamel('', [.045, .045, .048], .30, .7)), 'chassis': ('trim', (.6, .6), (80, 80), _iron([.075, .07, .066], .1, .72, .35)),
 'wheel': ('trim', (.4, .4), (80, 80), _enamel('wheel_color', None, .36, .9)), 'accent': ('trim', (.2, .2), (24, 24), _enamel('accent', None, .4, .3)),
 'rubber': ('trim', (.4, .4), (64, 64), _rubber), 'seat': ('trim', (.62, .62), (160, 160), _leather('seat_color', 9)), 'leather': ('trim', (.5, .5), (96, 96), _leather('seat_color', 0)),
 'cloth': ('trim', (.4, .4), (96, 96), _cloth('trim_color')), 'canvas': ('trim', (.35, .35), (112, 112), _cloth('top_color', 26)), 'wood': ('trim', (.5, .25), (96, 64), _wood([.42, .27, .15])), 'woodspoke': ('trim', (.4, .2), (80, 40), _wood([.45, .28, .14])),
 'engine': ('trim', (.5, .5), (112, 112), _iron('engine_color', .2, .55, .45)), 'iron': ('trim', (.5, .5), (80, 80), _iron([.25, .24, .235], .5, .58, .6)), 'exhaust': ('trim', (.4, .4), (64, 64), _iron([.33, .22, .16], .4, .75, .9)),
 'core': ('trim', (.35, .4), (96, 112), _core), 'mat': ('trim', (.5, .3), (112, 80), _ribs), 'turned': ('trim', (.3, .15), (80, 40), _turned), 'dash': ('trim', (.40, .165), (192, 80), _draw(_dash, .35, .35)),
 'badge': ('trim', (.08, .08), (64, 64), _draw(_badge, .25, .35)), 'v8': ('trim', (.10, .08), (48, 40), _draw(_v8, .22, .9)), 'white': ('trim', (.4, .4), (32, 32), _enamel('', [.80, .77, .70], .45, .6)), 'dark': ('trim', (.5, .5), (24, 24), _enamel('', [.022, .022, .024], .8, .2)),
}

class Atlas:
    def __init__(s, which, size, patches):
        """patches: {name: (lo, hi)} in metres."""
        s.size = size; s.rects = {}; s.px = {}; k = size / 1024; items = [(n, int(v[2][0] * k), int(v[2][1] * k)) for n, v in SW.items() if v[0] == which]; s.patch = patches
        def pack(d):
            its = items + [(n, max(8, int((hi - lo)[0] * d * s.w(n))) + 6, max(8, int((hi - lo)[1] * d * s.w(n))) + 6) for n, (lo, hi) in patches.items()]; its = [(n, a, b) for n, a, b in its]; its.sort(key=lambda t: -t[2]); free = [(0, 0, size, size)]; out = {}
            for n, w, h in its:  # guillotine, best short side
                best = None
                for i, (fx, fy, fw, fh) in enumerate(free):
                    if w <= fw and h <= fh: sc = min(fw - w, fh - h); best = min(best, (sc, i)) if best else (sc, i)
                if not best: return None
                fx, fy, fw, fh = free.pop(best[1]); out[n] = (fx, fy, w, h)
                if fw - w > fh - h: free += [(fx + w, fy, fw - w, fh), (fx, fy + h, w, fh - h)]
                else: free += [(fx + w, fy, fw - w, h), (fx, fy + h, fw, fh - h)]
            return out
        a, b = 10., 3000.
        for _ in range(26):
            m = (a + b) / 2
            if pack(m): a = m
            else: b = m
        s.rects = pack(a); s.density = a
    def w(s, n): return .45 if n.startswith('low_') else 1.
    def uv(s, name, UV, seed=0):
        x, y, w, h = s.rects[name]; inset = 2
        if name in SW:
            m = A(SW[name][1]); u = UV / m; lo = u.min(0); ex = np.maximum(np.ptp(u, axis=0), 1e-9); sc = np.minimum(1, 1 / ex); u = (u - lo) * sc; room = 1 - ex * sc; u = u + room * (0 if ex.min() > .98 else A([(seed * .618) % 1, (seed * .382) % 1]))
        else: lo, hi = s.patch[name]; u = np.clip((UV - lo) / np.maximum(hi - lo, 1e-9), 0, 1)
        return np.stack([(x + inset + u[:, 0] * (w - 2 * inset)) / s.size, (y + inset + u[:, 1] * (h - 2 * inset)) / s.size], 1)

def raster(size, items):
    """items: (uv, attr(n,k), tris). Returns attr image (V up) and mask."""
    k = items[0][1].shape[1]; img = np.zeros((size, size, k)); mask = np.zeros((size, size), bool)
    for uv, at, T in items:
        X = uv * size - .5
        for t in T:
            a, b, c = X[t]; x0, y0 = np.floor(np.minimum(np.minimum(a, b), c)).astype(int); x1, y1 = np.ceil(np.maximum(np.maximum(a, b), c)).astype(int); x0, y0 = max(x0, 0), max(y0, 0); x1, y1 = min(x1, size - 1), min(y1, size - 1)
            d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
            if x1 < x0 or y1 < y0 or abs(d) < 1e-9: continue
            gx = np.arange(x0, x1 + 1)[None, :]; gy = np.arange(y0, y1 + 1)[:, None]; w0 = ((b[1] - c[1]) * (gx - c[0]) + (c[0] - b[0]) * (gy - c[1])) / d; w1 = ((c[1] - a[1]) * (gx - c[0]) + (a[0] - c[0]) * (gy - c[1])) / d; w2 = 1 - w0 - w1; e = -.04; m = (w0 >= e) & (w1 >= e) & (w2 >= e)
            if m.any(): img[y0:y1 + 1, x0:x1 + 1][m] = (w0[..., None] * at[t[0]] + w1[..., None] * at[t[1]] + w2[..., None] * at[t[2]])[m]; mask[y0:y1 + 1, x0:x1 + 1] |= m
    return img, mask
def dilate(img, mask, n):
    img = img.copy(); m = mask.copy()
    for _ in range(n):
        acc = np.zeros_like(img); cnt = np.zeros(m.shape)
        for ax in (0, 1):
            for sh in (1, -1): mm = np.roll(m, sh, ax); acc += np.roll(img, sh, ax) * mm[..., None]; cnt += mm
        f = ~m & (cnt > 0); img[f] = acc[f] / cnt[f][:, None]; m |= f
    return img
def up(img, size):
    if img.shape[0] == size: return img
    return np.stack([np.asarray(Image.fromarray(img[..., k].astype(np.float32), 'F').resize((size, size), Image.BICUBIC)) for k in range(img.shape[2])], 2)
def blur(a, r): return np.asarray(Image.fromarray(a.astype(np.float32), 'F').filter(ImageFilter.GaussianBlur(r))) if r else a

def tyre_paint(U, V, sp, h_px):
    """U: a quarter of the way round. V: 0 inner bead .. 1 outer bead across the tread."""
    h, w = U.shape; n = n2(U, V, 10, 5, 20); t = np.abs(V - .5); tread = t < .20; C = flat(U, [.10, .097, .093]) * (.8 + .4 * n[..., None]); H = n * .15; rough = .84 + .08 * n
    blocks = ((U * 22 + (np.floor(V * 40) % 2) * .5) % 1 > .30) & ((V * 25) % 1 > .22); H = np.where(tread, blocks * 2.2, H); C = np.where((tread & ~blocks)[..., None], C * .45, C)
    im = Image.new('L', (w * 3, h * 3)); d = ImageDraw.Draw(im); f = font('sans', h * 3 * .072)
    for yy in (.155,): d.text((w * 1.5, h * 3 * yy), sp.get('tyre', 'LONE STAR BALLOON  5.50-18'), font=f, fill=255, anchor='mm')
    L = np.asarray(im.resize((w, h), Image.LANCZOS), float) / 255; H = H + L * 1.1; C = C * (1 + .5 * L[..., None])
    for r in (.24, .30, .92): H = H + .8 * np.exp(-((np.abs(V - .5) * 2 - (1 - r)) / .012) ** 2)
    if sp.get('whitewall'): ww = sstep(.74, .75, V) * (1 - sstep(.90, .91, V)); C = lerp(C, A([.80, .77, .69]) * (.85 + .2 * n[..., None]), ww[..., None]); H = H * (1 - ww)
    d = np.clip(sstep(.3, .75, n2(U, V, 4, 5, 21)) * .55 + (~blocks & tread) * .35 + sstep(.16, .22, t) * (1 - sstep(.24, .34, t)) * .3, 0, .8); return lerp(C, DUST * .92, d[..., None] * .8), rough, U * 0, H

def compose(which, at, size, raster_items, ao_fn, sp, axles):
    """Paints one atlas. Returns base (sRGB), orm, normal arrays."""
    k = size // 1024; base = np.full((size, size, 3), .5); rough = np.full((size, size), .6); metal = np.zeros((size, size)); height = np.zeros((size, size)); ao = np.ones((size, size)); has_h = np.zeros((size, size), bool)
    if raster_items:
        rs = 512; img, mask = raster(rs, raster_items); idx = np.argwhere(mask); a = np.ones((rs, rs)); sub = 2; low = mask[::sub, ::sub]; ii = np.argwhere(low); P, N = img[::sub, ::sub, :3][low], unit(img[::sub, ::sub, 3:6][low]); av = ao_fn(P, N, 28); al = np.ones(low.shape); al[low] = av; al3 = dilate(al[..., None], low, 6)
        a = up(al3, rs)[..., 0]; g = up(dilate(np.dstack([img, a]), mask, 8), size); pos, nor, a = g[..., :3], unit(g[..., 3:6]), np.clip(blur(g[..., 6], 1.0 * k), 0, 1); mk = up(mask[..., None].astype(float), size)[..., 0] > .5; mk = dilate(mk[..., None].astype(float), mk, 6)[..., 0] > .5
        x, y, z = pos[..., 0], pos[..., 1], pos[..., 2]; w = pos + A([3.1, 1.7, 5.3]); n1, n2_, n3 = fbm(w * 2.3, 5, 1), fbm(w * 14, 4, 2), fbm(w * A([60, 60, 6]), 3, 3); nf = fbm(w * 90, 2, 4)
        lowd = 1 - sstep(.22, .80, z + (n1 - .5) * .45); spl = 0
        for (ay, r) in axles: d = np.hypot(y - ay, z - r); back = sstep(-.1, .9, y - ay) * (1 - sstep(.7, 1.5, y - ay)); spl = np.maximum(spl, back * (1 - sstep(.35, .95, z)))
        speck = sstep(.60, .68, fbm(w * 45, 3, 6)) * spl; upd = sstep(.3, 1, nor[..., 2]) * (.35 + .5 * n1)
        dust = np.clip(lowd * (.35 + .75 * n2_) + spl * .35 * n2_ + upd * .22 + speck * .5 + (1 - a) * .22, 0, 1) * sp.get('dirt', 1.); streak = sstep(.52, .75, n3) * sstep(.5, 0, np.abs(nor[..., 2])) * .5
        scr = sstep(.735, .75, fbm(w * A([25, 160, 160]), 2, 8)) * .6; chip = sstep(.74, .76, fbm(w * 38, 3, 9)) * sstep(.45, .75, n1 + lowd * .3); shade = .55 + .45 * a
        r = .27 + .10 * n1 + .05 * nf + .50 * dust + .10 * streak + .06 * scr
        if which == 'paint': v = .86 * (.93 + .10 * n1) * (1 - .06 * streak); c = v[..., None] * np.ones(3); c = lerp(c, A([1., .93, .82]) * (.92 + .1 * nf[..., None]), np.clip(dust * .8, 0, .8)[..., None]); c = lerp(c, A([.42, .36, .32]), (chip * .8)[..., None]); c = c * (1 - .1 * scr[..., None])
        else: c = lerp(flat(x, [.058, .057, .060]) * (.9 + .25 * n1[..., None]), DUST * (.85 + .25 * nf[..., None]), np.clip(dust * .78 + streak * .05, 0, .85)[..., None]); c = lerp(c, A([.34, .22, .15]), (chip * .7)[..., None])
        c = c * shade[..., None]; base = np.where(mk[..., None], c, base); rough = np.where(mk, r + .2 * chip, rough); ao = np.where(mk, a, ao)
    for n, (rx, ry, w, h) in at.rects.items():
        U, V = uvgrid(w, h); sl = (slice(ry, ry + h), slice(rx, rx + w))
        if n in SW:
            if n == 'paint': base[sl] = .86 * (.95 + .08 * n2(U, V, 5, 4, 3)[..., None]); rough[sl] = .30 + .15 * n2(U, V, 6, 4, 4); ao[sl] = 1; continue
            c, r, m, hh = SW[n][3](U, V, sp)
        elif n == 'tyre': c, r, m, hh = tyre_paint(U, V, sp, h)
        else: continue
        base[sl], rough[sl], metal[sl], height[sl] = np.clip(c, 0, 1), r, m, hh; ao[sl] = 1
    # normals inside each rectangle only
    g = np.zeros((size, size, 3)); g[..., 2] = 1
    for n, (rx, ry, w, h) in at.rects.items():
        sl = (slice(ry, ry + h), slice(rx, rx + w)); H = height[sl]
        if np.ptp(H) > 1e-6: gy, gx = np.gradient(H * k); g[sl] = unit(np.stack([-gx * .55, -gy * .55, np.ones_like(H)], 2))
    return np.clip(base, 0, 1), np.stack([ao, np.clip(rough, .06, 1), np.clip(metal, 0, 1)], 2), g * .5 + .5
def save(arr, f): os.makedirs(os.path.dirname(f), exist_ok=True); Image.fromarray((np.clip(arr[::-1], 0, 1) * 255 + .5).astype(np.uint8)).save(f); return f
def plate_img(f, text, top, bg, fg):
    im = Image.new('RGB', (512, 256), bg); d = ImageDraw.Draw(im); d.rounded_rectangle((8, 8, 504, 248), 18, outline=fg, width=7); d.text((256, 146), text, font=font('narrow', 132), fill=fg, anchor='mm'); d.text((256, 44), top, font=font('narrow', 46), fill=fg, anchor='mm')
    for x in (60, 452): d.ellipse((x - 9, 32, x + 9, 50), fill=(30, 28, 26))
    a = np.asarray(im.resize((256, 128), Image.LANCZOS), float)[::-1] / 255; U, V = uvgrid(256, 128); n = n2(U * 2, V, 5, 5, 30); d = sstep(.45, .8, n) * .5; a = lerp(a, DUST, d[..., None]); rust = sstep(.70, .74, n2(U * 2, V, 11, 4, 31)); a = lerp(a, A([.32, .18, .11]), rust[..., None] * .8); return save(a, f)
def lens_img(f):
    U, V = uvgrid(128, 128); r = np.hypot(U - .5, V - .5) * 2; fl = .5 + .5 * np.sin(U * 2 * math.pi * 11); c = .62 + .22 * fl + .25 * np.exp(-(r / .25) ** 2); c = c * (1 - .35 * sstep(.8, 1, r)); return save(np.dstack([c, c * .985, c * .94]), f)
