"""Drawing board for the marks: flat inks on a canvas of ink numbers, so one drawing gives the colour print, the one-colour print and every aged version.
Inks: 0 ground, 1 lettering, 2 accent, 3 shade (darker ground), 4 tint (between 0 and 1), 9 nothing.
Pictures are short texts, 100 x 100, y down. One command per ';' or line: letter, ink, numbers. 'm' in front draws the mirror image as well.
 e1 x y rx ry [turn]      ellipse            r1 x y w h [radius]    box             p1 x,y x,y ..   polygon      b1 x,y x,y ..  soft closed shape
 s1 w x,y x,y ..          smooth line        l1 w x,y x,y ..        straight line   k1 w0 w1 x,y ..  tapering     a1 w x y r from to   arc, degrees clockwise from east
 y1 n x y r0 r1 w [from to]  rays           t1 style h x y WORDS   words, centred  *name x y size [turn] [f] [ab>cd]  another picture; f flips; 01>10 swaps inks"""
import math, os, json, subprocess, time
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter
import logos_type as T
A = np.array; HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); GAME = ROOT + '/unreal/BonnieClyde'; OUT = GAME + '/SourceArt/brands'
def data(name='brands'):
    p = f'{GAME}/Content/Data/{name}.json'
    for i in range(4):
        try: return json.load(open(p))
        except ValueError: time.sleep(3)
    raise SystemExit(f'{p} is not valid JSON: run node tools/export-data.mjs')
def hexc(h): h = h.lstrip('#'); return A([int(h[i:i + 2], 16) for i in (0, 2, 4)], float)
def lum(c): return float(c @ [.3, .59, .11])
def inks(colors):
    """Six inks from the two or three of the brand."""
    c = [hexc(x) for x in colors]; g, l = c[0], c[1]
    if lum(l) > lum(g) > 165: l = g * .36
    for _ in range(14):  # these two inks would not be readable together: darken one, lighten the other
        if abs(lum(g) - lum(l)) >= (60 if min(lum(g), lum(l)) < 42 else 86): break
        if lum(l) > lum(g): l = l + (255 - l) * .06; g = g * .91
        else: l = l * .88; g = g + (255 - g) * .06
    a = c[2] if len(c) > 2 else g * .42 + l * .58
    if len(c) > 2 and abs(lum(a) - lum(g)) < 34: a = a * .7 + l * .3
    return [g, l, a, g * .52, g * .55 + l * .45]
PICS = {}
class Board:
    def __init__(s, w, h, ss=3, ink=9): s.w, s.h, s.ss = w, h, ss; s.pale = False; s.im = Image.new('L', (w * ss, h * ss), ink); s.d = ImageDraw.Draw(s.im)
    def poly(s, P, ink): s.d.polygon([(float(x) * s.ss, float(y) * s.ss) for x, y in P], fill=ink)
    def stroke(s, Q, W, ink, closed=False, round_=True):
        Q = A(Q, float); W = np.full(len(Q), W) if np.isscalar(W) else W
        for q in T.ribbon(Q, W, closed, round_): s.poly(q, ink)
    def text(s, ln, fn, ink, grow=0):
        """fn maps glyph points to canvas units. Cut-outs in the letters show what is underneath."""
        P = [fn(p) for g in ln.g for p in g[0]]
        if not P: return
        C = np.concatenate(P); x0, y0 = np.floor(C.min(0) * s.ss).astype(int) - 2 - grow; x1, y1 = np.ceil(C.max(0) * s.ss).astype(int) + 3 + grow; m = Image.new('L', (max(1, x1 - x0), max(1, y1 - y0))); T.paint(m, ln, lambda p: fn(p) * s.ss - [x0, y0])
        if grow: m0, r = m, grow / 2; [m := ImageChops.lighter(m, ImageChops.offset(m0, round(q * r * math.cos(t)), round(q * r * math.sin(t)))) for q in (1, .55) for t in np.linspace(0, 2 * math.pi, 16, endpoint=False)]
        s.im.paste(ink, (int(x0), int(y0)), m)
    def line(s, txt, style, x, y, w, h, ink=1, align=0, shade=None, off=None, squeeze=(.72, 1.3), outline=None, warp=None, track=0., curve=None, stretch=True, **kw):
        """A line fitted into the box x y w h (capital height h). warp(u): (lift, height factor) along the line. curve: rise at the middle."""
        ln = T.line(txt, style, track, **kw); lo, hi = min(0, ln.lo), max(1, ln.hi)
        if style in ('script', 'spencerian', 'blackletter'): hc = h / max(1.0, (hi - min(lo, -.12)) * .92); base = y + h - hc * max(.04, -lo * .75)
        else: hc, base = h, y + h
        kx = hc * (min(squeeze[1], w / (ln.w * hc)) if stretch and w / (ln.w * hc) < 1 or w / (ln.w * hc) < squeeze[1] and stretch else 1)
        if kx < hc * squeeze[0]: k = kx / (hc * squeeze[0]); base -= (h - h * k) / 2; hc *= k; kx = hc * squeeze[0]
        W = ln.w * kx; X = x + (w - W) * (.5 if align == 0 else 0 if align < 0 else 1)
        def f(P, dx=0, dy=0):
            px = X + P[:, 0] * kx; py = P[:, 1] * hc
            if warp or curve:
                u = np.clip((px - x) / w, 0, 1); l, k = warp(u) if warp else (curve * 4 * u * (1 - u), 1); return np.c_[px + dx, base - l - py * k + dy]
            return np.c_[px + dx, base - py + dy]
        off = off or h * .07
        if shade is not None: [s.text(ln, lambda P, i=i: f(P, off * i / 3, off * i / 3), shade) for i in (3, 2, 1)]
        if outline is not None: s.text(ln, f, outline, int(max(3, h * .07 * s.ss)))
        s.text(ln, f, ink); return X, W, hc
    def arc(s, txt, style, cx, cy, r, h, mid=-90, span=150, ink=1, inside=False, track=.05, ry=None, **kw):
        """Words round a circle (or an ellipse with ry). mid: middle angle, -90 = top. inside: read along the bottom."""
        ln = T.line(txt, style, track, **kw); R = r + (h if inside else 0); ry_ = (ry or r) + (h if inside else 0); k = h; L = ln.w * k; el = (R + ry_) / 2; mx = math.radians(span) * el
        kx = k * min(1.35, mx / L) if L > mx * .72 else k * 1.0
        if kx < k * .66: h2 = kx / .66; k = h2
        for pos, neg in ln.g:
            C = np.concatenate(pos); c = (C[:, 0].min() + C[:, 0].max()) / 2; a = (c - ln.w / 2) * kx / el; a = math.radians(mid) + (-a if inside else a); ca, sa = math.cos(a), math.sin(a)
            def f(P, c=c, ca=ca, sa=sa):
                x = (P[:, 0] - c) * kx; y = P[:, 1] * k + (h - k) / 2
                if inside: return np.c_[cx + R * ca - y * ca + x * sa, cy + ry_ * sa - y * sa - x * ca]
                return np.c_[cx + R * ca + y * ca - x * sa, cy + ry_ * sa + y * sa + x * ca]
            g = T.Line([(pos, neg)], 1); s.text(g, f, ink)
    def pic(s, src, M=None, sw=None):
        M = A([[1, 0, 0], [0, 1, 0.]]) if M is None else M; k = math.sqrt(abs(np.linalg.det(M[:, :2]))); sw = sw or {}
        for raw in src.replace('\n', ';').split(';'):
            c = raw.strip()
            if not c: continue
            if c[0] == 'm' and c[1] in 'erpbslkaty*': s._op(c[1:], M, k, sw); s._op(c[1:], M @ A([[-1, 0, 100], [0, 1, 0], [0, 0, 1.]]), k, sw)
            else: s._op(c, M, k, sw)
    def _op(s, c, M, k, sw):
        if c[0] == '*':
            q = c[1:].split(); name = q[0]; x, y, sz = [float(v) for v in q[1:4]]; rest = q[4:]; rot = 0; fl = 1; sw2 = dict(sw)
            for r in rest:
                if r == 'f': fl = -1
                elif '>' in r: a, b = r.split('>'); sw2.update({int(i): sw.get(int(j), int(j)) for i, j in zip(a, b)})
                else: rot = math.radians(float(r))
            z = sz / 100; ca, sa = math.cos(rot) * z, math.sin(rot) * z; L = A([[ca * fl, -sa, 0], [sa * fl, ca, 0], [0, 0, 1.]]); L[:2, 2] = A([x, y]) - L[:2, :2] @ [50, 50]
            if s.pale and name + '_l' in PICS: name += '_l'
            if name not in PICS: raise KeyError('picture ' + name)
            return s.pic(PICS[name], M @ L, sw2)
        o, ink = c[0], int(c[1]); ink = sw.get(ink, ink); q = c[2:].split(); tr = lambda P: A(P, float) @ M[:, :2].T + M[:, 2]; pts = lambda v: [[float(z) for z in p.split(',')] for p in v]
        if o == 't':
            st, h, x, y = q[0], float(q[1]), float(q[2]), float(q[3]); ln = T.line(' '.join(q[4:]), st); s.text(ln, lambda P: tr(np.c_[x + (P[:, 0] - ln.w / 2) * h, y + h / 2 - P[:, 1] * h]), ink); return
        if o in 'pbslk' : 
            n = 2 if o == 'k' else 1 if o in 'sl' else 0; w = [float(v) * k for v in q[:n]]; P = pts(q[n:])
            if o in 'sk' or o == 'b': P = T.spline(P, o == 'b')
            P = tr(P)
            if o in 'pb': s.poly(P, ink)
            else: s.stroke(P, np.linspace(w[0], w[1], len(P)) if o == 'k' else w[0], ink)
            return
        v = [float(z) for z in q]
        if o == 'e': t = np.linspace(0, 2 * np.pi, 48, endpoint=False); a = math.radians(v[4]) if len(v) > 4 else 0; x, y = v[2] * np.cos(t), v[3] * np.sin(t); s.poly(tr(np.c_[v[0] + x * math.cos(a) - y * math.sin(a), v[1] + x * math.sin(a) + y * math.cos(a)]), ink)
        elif o == 'r':
            x, y, w, h = v[:4]; r = min(v[4], w / 2, h / 2) if len(v) > 4 else 0
            if r: t = np.linspace(0, np.pi / 2, 7); P = np.concatenate([np.c_[cx + r * np.cos(t + a), cy + r * np.sin(t + a)] for cx, cy, a in ((x + w - r, y + h - r, 0), (x + r, y + h - r, np.pi / 2), (x + r, y + r, np.pi), (x + w - r, y + r, 1.5 * np.pi))])
            else: P = [[x, y], [x + w, y], [x + w, y + h], [x, y + h]]
            s.poly(tr(P), ink)
        elif o == 'a': w, x, y, r, a0, a1 = v; t = np.radians(np.linspace(a0, a1, 40)); s.stroke(tr(np.c_[x + r * np.cos(t), y + r * np.sin(t)]), w * k, ink, round_=False)
        elif o == 'y':
            n, x, y, r0, r1, w = v[:6]; a0, a1 = v[6:8] if len(v) > 7 else (0, 360 * (1 - 1 / n))
            for a in np.radians(np.linspace(a0, a1, int(n))): d = A([math.cos(a), math.sin(a)]); m = A([-d[1], d[0]]); c0 = A([x, y]); s.poly(tr([c0 + d * r0 - m * w * .3, c0 + d * r1 - m * w * .5, c0 + d * r1 + m * w * .5, c0 + d * r0 + m * w * .3]), ink)
        else: raise ValueError(c)
    # ---- printing
    def ids(s): return np.asarray(s.im)
    def color(s, pal, alpha=True):
        lut = np.zeros((256, 4), 'f4'); lut[9] = 0
        for i, c in enumerate(pal): lut[i, :3] = c; lut[i, 3] = 255
        a = lut[s.ids()]; n = s.ss; a[..., :3] *= a[..., 3:] / 255; a = a.reshape(s.h, n, s.w, n, 4).mean((1, 3)); al = a[..., 3:]; a[..., :3] = np.where(al > 1, a[..., :3] * 255 / np.maximum(al, 1), 0); return Image.fromarray(np.clip(a + .5, 0, 255).astype('uint8'), 'RGBA')
    def mono(s, reverse=False):
        """reverse: the ground is the darker ink, so the badge prints solid and the picture stays paper. One ink: accent becomes an engraver's line tint, shade and ground stay paper. Badges print solid with the lettering left out when the ground is the darker ink."""
        i = s.ids(); Y, X = np.mgrid[0:i.shape[0], 0:i.shape[1]]; p = 2.6 * s.ss; hat = ((X + Y) % (2 * p)) < p; hat2 = ((X - Y) % (2 * p)) < p * 1.25; m = np.where(i == (0 if reverse else 1), 1., np.where(i == 3, float(reverse), np.where(i == 2, hat, np.where(i == 4, hat2 & hat, 0)))); e = np.zeros_like(m); g = i != 9; k = 2 * s.ss; gi = Image.fromarray((g * 255).astype('uint8')); er = np.asarray(gi.resize((s.w, s.h), Image.BOX).filter(ImageFilter.MinFilter(7)).resize(gi.size, Image.BILINEAR)) > 128; m = np.where(g & ~er, 1., m); n = s.ss; return Image.fromarray((m.reshape(s.h, n, s.w, n).mean((1, 3)) * 255).astype('uint8'))
# ---- age
def _noise(n, beta, lo, hi, seed, sx=1., sy=1.):
    r = np.random.default_rng(seed); f = np.fft.rfft2(r.normal(size=(n, n))); fy = np.fft.fftfreq(n)[:, None] * n * sy; fx = np.fft.rfftfreq(n)[None] * n * sx; k = np.hypot(fx, fy); f = f * np.where((k > lo) & (k < hi), 1 / np.maximum(k, 1) ** beta, 0); a = np.fft.irfft2(f, (n, n)).astype('f4'); return (a - a.mean()) / a.std()
_N = {}
def noise(kind, h, w, seed=0):
    if not _N: _N.update(lo=_noise(2048, 1.7, 1, 40, 1), mid=_noise(2048, 1.2, 8, 300, 2), fine=_noise(2048, .5, 60, 1000, 3), flake=_noise(2048, 1.1, 10, 800, 4), run=_noise(2048, 1.3, 3, 700, 5, 1, 14), grain=_noise(2048, 1.0, 6, 900, 6, 18, 1))
    a = _N[kind]; q = np.random.default_rng(seed + len(kind) * 101); y, x = q.integers(0, 2048, 2)
    if h <= 2048 and w <= 2048: y, x = y % (2049 - h), x % (2049 - w); return a[y:y + h, x:x + w]
    return np.tile(a, (h // 2048 + 1, w // 2048 + 1))[:h, :w]
def sm(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (A(b, 'f4') - a) * (t[..., None] if np.ndim(t) == 2 else t)
def fade(rgb, seed, amt=.5, under='#8a7a66', dust='#b9a680'):
    """Sun, dust, runs and flaking paint on a board. Returns colour and bare spots."""
    h, w = rgb.shape[:2]; a = rgb.astype('f4'); g = a.mean(2, keepdims=True); a = a + (g * .9 + 24 - a) * .22 * amt; a = a * (1 + (.05 * noise('lo', h, w, seed) + .03 * noise('fine', h, w, seed))[..., None]); a = mix(a, hexc(dust), np.clip(.10 + .11 * noise('mid', h, w, seed), 0, .5) * amt); a = mix(a, hexc('#3e352a'), sm(.7, 2.4, noise('run', h, w, seed)) * .4 * amt); f = noise('flake', h, w, seed) + .25 * noise('fine', h, w, seed); t = 2.7 - 1.35 * amt; ch = sm(t, t + .1, f); a = mix(a, hexc(under) * (1 + .1 * noise('grain', h, w, seed))[..., None] if False else hexc(under), ch); return np.clip(a, 0, 255), ch
def chips(rgb, alpha, seed, amt=.5, holes=0):
    """Enamelled iron: chips to black iron with a rust halo, most at the rim and the screw holes; bullet holes."""
    h, w = rgb.shape[:2]; Y, X = np.mgrid[0:h, 0:w].astype('f4'); q = np.random.default_rng(seed); am = Image.fromarray((alpha > 128).astype('uint8') * 255); s = 4; d = np.zeros((h, w), 'f4')
    for r in (3, 9, 21): d += (np.asarray(am.resize((w // s, h // s)).filter(ImageFilter.MinFilter(max(3, (r * 2 // s) | 1))).resize((w, h), 2), 'f4') / 255 < .5) * .34
    f = noise('mid', h, w, seed) * .9 + .3 * noise('fine', h, w, seed); base = f + d * 1.5; pts = [(q.uniform(.15, .85) * w, q.uniform(.15, .85) * h, q.uniform(.007, .024) * min(w, h)) for _ in range(int(1 + 5 * amt))]; hole = np.zeros((h, w), bool)
    wob = noise('mid', h, w, seed + 5)
    for i, (x, y, r) in enumerate(pts): rr = np.hypot(X - x, Y - y) * (1 + .22 * np.roll(wob, 41 * i, 1)); base = np.maximum(base, 6 - rr / r * 2.6)
    for i in range(holes): x, y = q.uniform(.12, .88) * w, q.uniform(.12, .88) * h; r = .011 * max(h, 256); rr = np.hypot(X - x, Y - y); hole |= rr < r; base = np.maximum(base, 7 - rr / r * 1.5 * (1 + .12 * np.roll(wob, 97 * i, 1)))
    t = 3.3 - 1.1 * amt; iron = sm(t, t + .12, base); halo = sm(t - .9, t + .1, base); a = rgb.astype('f4') * (1 + .03 * noise('lo', h, w, seed))[..., None]; run = np.clip(noise('run', h, w, seed), 0, 3) / 3; src = np.zeros((h, w), 'f4'); acc = np.zeros(w, 'f4')
    for y in range(h): acc = np.maximum(acc * .985, iron[y]); src[y] = acc
    a = mix(a, hexc('#8a4a1e'), np.clip(src * (.15 + .75 * run) + halo * .75, 0, .92)); a = mix(a, hexc('#33211a') * (1 + .25 * noise('fine', h, w, seed))[..., None] * .9, iron * .94); return np.clip(a, 0, 255), iron, hole
def ghost(alpha, seed, amt=.6, brick=True):
    """Paint left on a wall: thin where the sun hits, gone on the mortar, flaked in patches."""
    h, w = alpha.shape; a = alpha.astype('f4') / 255 * np.clip(1.05 - .55 * amt - .13 * noise('mid', h, w, seed) * amt - .25 * noise('lo', h, w, seed) * amt, 0, 1); a *= 1 - sm(2.5 - 1.5 * amt, 2.75 - 1.5 * amt, noise('flake', h, w, seed)) * .9; a *= 1 - .4 * amt * sm(.2, 1.6, noise('run', h, w, seed)); return np.clip(a * 255, 0, 255)
def sheet(ims, cols, cell, bg='#6f675b', pad=8, labels=None):
    n = len(ims); cw, ch = cell; W = cols * (cw + pad) + pad; H = (n + cols - 1) // cols * (ch + pad) + pad; S = Image.new('RGB', (W, H), bg)
    for i, im in enumerate(ims): im = im.copy(); im.thumbnail(cell, Image.LANCZOS); x, y = pad + i % cols * (cw + pad) + (cw - im.width) // 2, pad + i // cols * (ch + pad) + (ch - im.height) // 2; S.paste(im.convert('RGB'), (x, y), im if im.mode == 'RGBA' else None)
    return S
