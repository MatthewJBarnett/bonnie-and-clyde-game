"""Drawing kit of the printed matter: curves, airbrush shading, lettering, engraving, and the wear of sun, rain, rust and birdshot.
Everything is drawn in units (a poster is 100 wide), so any picture can be a billboard, a tin or a newspaper cut. Colours are hex."""
import re, skia, numpy as np, os, math, functools, zlib
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.abspath(HERE + '/../..')
OUT = ROOT + '/unreal/BonnieClyde/SourceArt/brands'
INK = dict(oxblood='#7a1f1c', vermilion='#c8371f', brick='#a4442c', rust='#8c4a24', salmon='#d98b6b', rose='#c7768a', plum='#4f2440', orange='#d9701f', mustard='#c99a2e', ochre='#b47a2c', lemon='#e5c94b', gilt='#b8923f', cream='#f0e4c3', bone='#e6dcc4', white='#f7f2e6', tin='#a9adab', slate='#4c5458', soot='#1d1a18', chocolate='#4a2c1d', tobacco='#8a5a2b', bottle='#1f4a36', sage='#7d8f6a', teal='#2c6e6b', sky='#8fb3c4', cobalt='#24508f', navy='#1c2c4a',
           skin='#e2ae85', skin2='#a9663f', skinl='#f6d3ae', brown='#9a6844', brown2='#5d3a26', brownl='#c08a60', night='#10182c', sand='#cfae74', dust='#b9925c', steel='#6f7a80')
def hx(c, a=1.):
    if isinstance(c, tuple): c, a = c
    c = INK.get(c, c); return skia.Color(int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16), int(255 * a))
def mix(a, b, t):
    a, b = INK.get(a, a), INK.get(b, b); return '#' + ''.join('%02x' % round(int(a[i:i + 2], 16) * (1 - t) + int(b[i:i + 2], 16) * t) for i in (1, 3, 5))
def dk(c, t=.35): return mix(c, '#1a1020', t)
def lt(c, t=.35): return mix(c, '#fff4d6', t)
def seed(s): return zlib.crc32(str(s).encode())
FONTS = dict(gothic='league-gothic', block='anton', condensed='BigShoulders-Bold', tall='six-caps', egyptian='alfa-slab-one', slab='bevan', wood='bowlby-one', tuscan='rye', circus='sancreek', roman='holtwood-one-sc', fat='abril-fatface', ultra='ultra', cinzel='cinzel', script='yesteryear', brush='kaushan-script', oleo='oleo-script', spencerian='pinyon-script', deco='limelight', thin='PoiretOne-Regular', federo='federo', blackletter='unifrakturcook', black2='unifrakturmaguntia', stencil='stardos-stencil', showcard='leckerli-one', card='lilita-one', chango='chango', erica='EricaOne-Regular', typewriter='special-elite', chalk='cabin-sketch', chalk2='fredericka-the-great', hand='caveat-brush', hand2='covered-by-your-grace', pencil='reenie-beanie', scrawl='rock-salt', ink='homemade-apple', note='NothingYouCouldDo-Regular', old='im-fell-english', old2='im-fell-double-pica', oldsc='im-fell-great-primer-sc', book='old-standard-tt', goudy='goudy-bookletter-1911', mill='sorts-mill-goudy', gravitas='gravitas-one', crimson='CrimsonPro-Regular', crimsoni='CrimsonPro-Italic', crimsonb='CrimsonPro-Bold')
FONTS['rope'] = 'rye'
@functools.lru_cache(None)
def face(n): return skia.Typeface.MakeFromFile(f'{HERE}/print_fonts/{FONTS[n]}.ttf')
@functools.lru_cache(4096)
def _tp(t, font, track):
    """Text as one path, cap height 1, baseline at 0, left edge at 0; and its width."""
    t = re.sub(r'(\d)c\b', '\\1¢', t); F = skia.Font(face(font), 200); g = F.textToGlyphs(t); W = F.getWidths(g); p = skia.Path(); x = 0
    for i, (a, w) in enumerate(zip(g, W)):
        q = F.getPath(a)
        if q: p.addPath(q, x, 0)
        x += w + track * 200
    H = F.getPath(F.textToGlyphs('H')[0]).getBounds(); h = max(20, H.height()); p.transform(skia.Matrix.Scale(1 / h, 1 / h)); b = p.getBounds(); p.offset(-b.left(), 0); return p, max(.01, b.width())
def warp(p, f, step=.15):
    """Bend a path: every point goes through f(x, y)."""
    o = skia.Path(); m = skia.PathMeasure(p, False, 60); o.setFillType(p.getFillType())
    while True:
        L = m.getLength(); n = max(6, int(L / step))
        for i in range(n):
            q = m.getPosTan(L * i / n)[0]; q = f(q.x(), q.y()); (o.moveTo if i == 0 else o.lineTo)(*q)
        o.close()
        if not m.nextContour(): break
    return o
def sp(s, closed=True, t=.5):
    """A smooth curve through points 'x,y x,y'; '!' after a point makes a corner."""
    if isinstance(s, skia.Path): return s
    if isinstance(s, str): P = [(*map(float, a.rstrip('!').split(',')), a.endswith('!')) for a in s.split()]
    else: P = [(*a[:2], len(a) > 2 and a[2]) for a in s]
    n = len(P); p = skia.Path(); p.moveTo(*P[0][:2])
    def tan(i):
        if P[i % n][2] or (not closed and i in (0, n - 1)): return None
        a, b = P[(i - 1) % n], P[(i + 1) % n]; return (b[0] - a[0], b[1] - a[1])
    for i in range(n if closed else n - 1):
        a, b = P[i], P[(i + 1) % n]; d = math.hypot(b[0] - a[0], b[1] - a[1]); r = []
        for q, T, s_ in ((a, tan(i), 1), (b, tan((i + 1) % n), -1)):
            if T is None: r.append((q[0] + s_ * (b[0] - a[0]) / 3, q[1] + s_ * (b[1] - a[1]) / 3))
            else: l = math.hypot(*T) or 1; k = d * t * .72 / l * s_; r.append((q[0] + T[0] * k, q[1] + T[1] * k))
        p.cubicTo(*r[0], *r[1], b[0], b[1])
    if closed: p.close()
    return p
def limb(pts, w):
    """A tapering stroke with round ends: arms, legs, fingers, tails. pts as for sp (open), w = widths along it."""
    m = skia.PathMeasure(sp(pts, False), False, 20); L = m.getLength() or 1; n = 26; A = []; B = []; w = w if isinstance(w, (list, tuple)) else [w, w]
    for i in range(n + 1):
        q, t = m.getPosTan(L * i / n); u = i / n * (len(w) - 1); j = min(int(u), len(w) - 2); r = (w[j] * (1 - u + j) + w[j + 1] * (u - j)) / 2; A.append((q.x() - t.y() * r, q.y() + t.x() * r)); B.append((q.x() + t.y() * r, q.y() - t.x() * r))
    p = skia.Path(); p.addPoly([skia.Point(*q) for q in A + B[::-1]], True)
    for q, r in ((m.getPosTan(0)[0], w[0] / 2), (m.getPosTan(L)[0], w[-1] / 2)): c = skia.Path(); c.addCircle(q.x(), q.y(), r); p = skia.Op(p, c, skia.kUnion_PathOp) or p
    return p
def ell(x, y, a, b=None, r=0): p = skia.Path(); b = a if b is None else b; p.addOval(skia.Rect.MakeLTRB(x - a, y - b, x + a, y + b)); r and p.transform(skia.Matrix.RotateDeg(r, skia.Point(x, y))); return p
def box(x, y, w, h, r=0): p = skia.Path(); p.addRoundRect(skia.Rect.MakeXYWH(x, y, w, h), r, r); return p
def poly(s): return sp(' '.join(a.rstrip('!') + '!' for a in s.split())) if isinstance(s, str) else sp([(*a[:2], True) for a in s])
def uni(*p):
    o = p[0]
    for q in p[1:]: o = skia.Op(o, q, skia.kUnion_PathOp) or o
    return o
def cut(a, b): return skia.Op(a, b, skia.kDifference_PathOp) or a
def meet(a, b): return skia.Op(a, b, skia.kIntersect_PathOp) or a
def star(x, y, a, b, n, r=0): return poly([(x + (a, b)[i % 2] * math.sin(math.pi * i / n + r), y - (a, b)[i % 2] * math.cos(math.pi * i / n + r)) for i in range(2 * n)])
def noise(h, w, l, s=0):
    r = np.random.default_rng(s); a = np.zeros((h, w), np.float32); k = 1.
    while l >= 2: g = r.standard_normal((int(h / l) + 3, int(w / l) + 3)).astype(np.float32); a += k * np.asarray(Image.fromarray(g).resize((w, h), Image.BICUBIC)); k *= .55; l /= 2
    return (a - a.mean()) / (a.std() + 1e-6)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
class At:
    def __init__(s, c, *a): s.c, s.a = c, a
    def __enter__(s):
        x, y, k, r, fx = s.a; s.c.c.save(); s.c.c.translate(x, y); s.c.c.rotate(r); s.c.c.scale(-k if fx else k, k); return s.c
    def __exit__(s, *e): s.c.c.restore()
class C:
    """A sheet w x h units, px pixels wide."""
    def __init__(s, w, h, px, bg=None):
        s.w, s.h, s.k = w, h, px / w; s.pw, s.ph = int(px), int(round(px * h / w)); s.s = skia.Surface(s.pw, s.ph); s.c = s.s.getCanvas(); s.c.clear(hx(bg) if bg else 0); s.c.scale(s.k, s.k)
    def at(s, x=0, y=0, k=1, r=0, fx=False): return At(s, x, y, k, r, fx)
    def fill(s, p, c, a=1., sh=None): p = sp(p); q = skia.Paint(AntiAlias=True, Color=hx(c, a)); sh and q.setShader(sh); s.c.drawPath(p, q); return p
    def line(s, p, c, w=.5, closed=False, a=1., dash=None, cap=True):
        q = skia.Paint(AntiAlias=True, Color=hx(c, a), Style=skia.Paint.kStroke_Style, StrokeWidth=w, StrokeCap=skia.Paint.kRound_Cap if cap else skia.Paint.kButt_Cap, StrokeJoin=skia.Paint.kRound_Join)
        if dash: q.setPathEffect(skia.DashPathEffect.Make(dash, 0))
        p = p if isinstance(p, skia.Path) else sp(p, closed); s.c.drawPath(p, q); return p
    def clip(s, p): s.c.save(); s.c.clipPath(sp(p), skia.ClipOp.kIntersect, True)
    def un(s): s.c.restore()
    def shape(s, p, c, sh=None, hi=None, d=(-3, -2), b=1.2, ln=None, lw=.5):
        """The poster artist's solid: flat colour, a shadow on the side away from the light, a lit rim. d = towards the light, b = softness of the airbrush."""
        p = s.fill(p, c); B = p.getBounds(); R = skia.Path(); R.addRect(B.makeOutset(30, 30))
        for col, dx, dy in ((sh, d[0], d[1]), (hi, -d[0] * .5, -d[1] * .5)):
            if not col: continue
            s.clip(p); q = skia.Path(p); q.offset(dx, dy); t = cut(R, q); P = skia.Paint(AntiAlias=True, Color=hx(col)); b and P.setMaskFilter(skia.MaskFilter.MakeBlur(skia.kNormal_BlurStyle, b)); s.c.drawPath(t, P); s.un()
        if ln: s.line(p, ln, lw)
        return p
    def soft(s, p, c, b=2, a=1., within=None):
        within and s.clip(within); s.c.drawPath(sp(p), skia.Paint(AntiAlias=True, Color=hx(c, a), MaskFilter=skia.MaskFilter.MakeBlur(skia.kNormal_BlurStyle, b))); within and s.un()
    def grad(s, p, cs, y0=None, y1=None, x=False, rad=None):
        p = sp(p) if p is not None else box(0, 0, s.w, s.h); B = p.getBounds(); a = [hx(c) for c in cs]
        if rad: sh = skia.GradientShader.MakeRadial(skia.Point(*rad[:2]), rad[2], a)
        else: u0, u1 = (B.left(), B.right()) if x else (B.top(), B.bottom()); u0 = u0 if y0 is None else y0; u1 = u1 if y1 is None else y1; sh = skia.GradientShader.MakeLinear([skia.Point(u0, 0) if x else skia.Point(0, u0), skia.Point(u1, 0) if x else skia.Point(0, u1)], a)
        s.c.drawPath(p, skia.Paint(AntiAlias=True, Shader=sh)); return p
    def rays(s, x, y, n, r, c, r0=0, a=1., f=.5, off=0, within=None):
        within and s.clip(within)
        for i in range(n):
            t, u = 2 * math.pi * (i + off) / n, 2 * math.pi * (i + off + f) / n; s.fill(poly([(x + r0 * math.sin(t), y - r0 * math.cos(t)), (x + r * math.sin(t), y - r * math.cos(t)), (x + r * math.sin(u), y - r * math.cos(u)), (x + r0 * math.sin(u), y - r0 * math.cos(u))]), c, a)
        within and s.un()
    def txt(s, t, x, y, w, h, font='gothic', c='soot', out=None, ow=.09, shade=None, sd=(.10, .12), inl=None, arch=0, track=0, align='c', squash=.55, stretch=1.35, rise=0, bulge=0, a=1., rope=False):
        """One line of lettering, cap height h, centred on x, its middle at y; narrowed or widened by hand to fill w. arch lifts the middle (units)."""
        if not t.strip(): return None
        p, W = _tp(t, font, track); p = skia.Path(p); k = min(h * stretch, max(h * squash, w / W)) if w else h; H = h
        if w and W * k > w: H = h * w / (W * k); k = w / W
        ww = W * k; p.transform(skia.Matrix.Scale(k, H)); x0 = x - (ww / 2 if align == 'c' else 0 if align == 'l' else ww); y0 = y + H / 2
        if arch or rise or bulge:
            p = warp(p, lambda u, v: (u, (v + H / 2) * (1 + bulge * (1 - (2 * u / ww - 1) ** 2)) - H / 2 - arch * (1 - (2 * u / ww - 1) ** 2) - rise * (u / ww - .5)), max(.08, H * .05))
        p.offset(x0, y0)
        if shade:
            n = 8
            for i in range(n, 0, -1): q = skia.Path(p); q.offset(sd[0] * H * i / n, sd[1] * H * i / n); (s.line(q, shade, 2 * ow * H) if out else None); s.fill(q, shade)
        if out: s.line(p, out, 2 * ow * H)
        s.fill(p, c, a)
        if rope: s.clip(p); [s.line(skia.Path.Line(skia.Point(x0 + i * H * .07, y0 + H * .3), skia.Point(x0 + i * H * .07 + H * .55, y0 - H * 1.3)), rope, H * .018) for i in range(-8, int(ww / H / .07) + 8)]; s.un(); s.line(p, rope, H * .02)
        if inl: s.clip(p); q = skia.Path(p); q.offset(-.035 * H, -.035 * H); s.line(q, inl, .035 * H); s.un()
        return p
    def block(s, t, x, y, w, h, font='gothic', c='soot', lead=.22, lines=None, maxh=None, align='c', **k):
        """A headline broken into the lines that give the largest letters in the box (centre x, top y)."""
        W = t.split(); best = None
        for n in ([lines] if lines else range(1, min(len(W), 7) + 1)):
            if n == len(W): br = [[a] for a in W]
            else:
                lo, hi = max(len(a) for a in W), len(t) + 1; br = None
                while lo <= hi:
                    m = (lo + hi) // 2; L = [[]]; 
                    for a in W:
                        if L[-1] and len(' '.join(L[-1] + [a])) > m: L.append([])
                        L[-1].append(a)
                    if len(L) <= n: br = L; hi = m - 1
                    else: lo = m + 1
            L = [' '.join(b) for b in br]; wid = max(_tp(l, font, k.get('track', 0))[1] for l in L); q = min(h / (len(L) + lead * (len(L) - 1)), w / (wid * .8), maxh or 1e9)
            if best is None or q > best[0] * 1.02: best = (q, L)
        q, L = best; tot = q * (len(L) + lead * (len(L) - 1)); y += (h - tot) / 2
        k.setdefault('stretch', 1.); [s.txt(l, x if align == 'c' else x - w / 2, y + q / 2 + i * q * (1 + lead), w, q, font, c, align=align, squash=.8, **k) for i, l in enumerate(L)]
        return y + tot
    def para(s, t, x, y, w, h, font='old', c='soot', lead=.75, align='l', a=1., draw=True):
        """Running text of cap height h from the left edge x, first line's top at y. Returns the bottom."""
        for par in t.split('\n'):
            L = ['']
            for q in par.split():
                n = (L[-1] + ' ' + q).strip()
                if L[-1] and _tp(n, font, 0)[1] * h > w: L.append(q)
                else: L[-1] = n
            for i, l in enumerate(L):
                p, W = _tp(l or ' ', font, 0); p = skia.Path(p); full = align == 'j' and i < len(L) - 1 and W * h > w * .75; p.transform(skia.Matrix.Scale(h * (w / (W * h) if full else 1), h)); p.offset(x + (0 if align in 'lj' else (w - W * h) / (2 if align == 'c' else 1)), y + h); draw and s.fill(p, c, a); y += h * (1 + lead)
        return y
    def fitpara(s, t, x, y, w, h, font='old', c='soot', maxh=3., **k):
        q = maxh
        while q > .3 and s.para(t, x, 0, w, q, font, draw=False, **k) > h: q *= .94
        return s.para(t, x, y, w, q, font, c, **k)
    def rule(s, x0, y, x1, c='soot', w=.4, kind='line'):
        if kind == 'line': s.fill(box(x0, y - w / 2, x1 - x0, w), c)
        elif kind == 'double': s.rule(x0, y - w, x1, c, w * 1.2); s.rule(x0, y + w, x1, c, w * .5)
        elif kind == 'swell': m = (x0 + x1) / 2; s.fill(poly([(x0, y), (m - w * 3, y - w), (m, y - w * 2.4), (m + w * 3, y - w), (x1, y), (m + w * 3, y + w), (m, y + w * 2.4), (m - w * 3, y + w)]), c)
        elif kind == 'stars':
            n = int((x1 - x0) / (w * 9)); [s.fill(star(x0 + (i + .5) * (x1 - x0) / n, y, w * 3, w * 1.2, 5), c) for i in range(n)]
    def frame(s, m, c='soot', w=.6, r=0, kind='line'):
        B = lambda q: box(q, q, s.w - 2 * q, s.h - 2 * q, r)
        if kind == 'line': s.line(B(m), c, w)
        elif kind == 'double': s.line(B(m), c, w * 1.6); s.line(B(m + w * 2.4), c, w * .6)
        elif kind == 'deco':
            for i in range(3): s.line(poly([(m + i * 2 * w + 9 * w, m + i * 2 * w), (s.w - m - i * 2 * w - 9 * w, m + i * 2 * w), (s.w - m - i * 2 * w - 9 * w, m + 9 * w - i * 0), (s.w - m - i * 2 * w, m + 9 * w), (s.w - m - i * 2 * w, s.h - m - 9 * w), (s.w - m - 9 * w - i * 2 * w, s.h - m - 9 * w), (s.w - m - 9 * w - i * 2 * w, s.h - m - i * 2 * w), (m + 9 * w + i * 2 * w, s.h - m - i * 2 * w), (m + 9 * w + i * 2 * w, s.h - m - 9 * w), (m + i * 2 * w, s.h - m - 9 * w), (m + i * 2 * w, m + 9 * w), (m + 9 * w + i * 2 * w, m + 9 * w)]), c, w * (.9 if i else 1.4))
        elif kind == 'beads':
            s.line(B(m), c, w * .7); s.line(B(m + 5 * w), c, w * .7)
            for L, f in ((s.w, lambda u, v: (u, v)), (s.h, lambda u, v: (v, u))):
                n = int((L - 2 * m) / (5 * w)); o = s.h if L == s.w and f(1, 0) == (1, 0) else s.w
                for i in range(n):
                    for v in (m + 2.5 * w, o - m - 2.5 * w): s.fill(ell(*f(m + (i + .5) * (L - 2 * m) / n, v), 1.3 * w), c)
    def im(s): a = s.s.makeImageSnapshot().toarray(colorType=skia.kRGBA_8888_ColorType); return Image.fromarray(a.copy(), 'RGBA')
    def put(s, im, x, y, w, h=None, r=0, mul=False, a=1.):
        """Paste a picture (PIL) at x, y (top left), w units wide."""
        A = np.asarray(im.convert('RGBA')); g = skia.Image.fromarray(np.ascontiguousarray(A), skia.kRGBA_8888_ColorType); h = h or w * im.height / im.width; p = skia.Paint(AntiAlias=True, Alphaf=a); mul and p.setBlendMode(skia.BlendMode.kMultiply); s.c.save(); s.c.translate(x + w / 2, y + h / 2); s.c.rotate(r); s.c.drawImageRect(g, skia.Rect.MakeXYWH(-w / 2, -h / 2, w, h), skia.SamplingOptions(skia.FilterMode.kLinear, skia.MipmapMode.kLinear), p); s.c.restore()
# ---------------------------------------------------------------- printing processes
def lum(im, bg=255):
    a = np.asarray(im.convert('RGBA')).astype(np.float32); al = a[..., 3] / 255; return (a[..., 0] * .3 + a[..., 1] * .59 + a[..., 2] * .11) * al / 255 + (1 - al) * bg / 255
def ink(m, c='soot'): c = INK.get(c, c); o = np.zeros((*m.shape, 4), np.uint8); o[..., :3] = [int(c[i:i + 2], 16) for i in (1, 3, 5)]; o[..., 3] = np.clip(m * 255, 0, 255); return Image.fromarray(o)
def engrave(im, pitch=7, c='soot', ang=35, wob=.5, cross=True, gamma=1., s=3):
    """A picture as a wood or steel engraving: lines that swell with the dark, crossed in the deep shade, and the contours cut in."""
    L = lum(im) ** gamma; h, w = L.shape; v, u = np.mgrid[0:h, 0:w].astype(np.float32); n = noise(h, w, 60, s) * wob * pitch
    def lines(a, L): t = (u * math.sin(math.radians(a)) + v * math.cos(math.radians(a)) + n + (L - .5) * pitch * 1.5) / pitch; f = np.abs((t % 1) - .5) * 2; return ss(-.16, .16, (1 - L) - f)
    m = np.where(L > .96, 0, lines(ang, L)); m = np.maximum(m, ss(.12, .02, L))
    if cross: m = np.maximum(m, np.where(L < .42, lines(ang + 78, np.clip(L * 1.9, 0, 1)), 0))
    g = np.hypot(np.gradient(L, axis=0), np.gradient(L, axis=1)); m = np.maximum(m, ss(.05, .12, g)); return ink(m, c)
def halftone(im, pitch=6, c='soot', ang=45, gamma=.9):
    L = np.clip(lum(im) ** gamma * .96 + .02, 0, 1); h, w = L.shape; v, u = np.mgrid[0:h, 0:w].astype(np.float32); a = math.radians(ang); x = (u * math.cos(a) + v * math.sin(a)) * math.pi / pitch; y = (v * math.cos(a) - u * math.sin(a)) * math.pi / pitch; t = (np.cos(x * 2) + np.cos(y * 2)) / 4 + .5; return ink(ss(-.12, .12, t - L), c)
def _paint(x, m, c, k=1.): c = INK.get(c, c); q = np.array([int(c[i:i + 2], 16) for i in (1, 3, 5)], np.float32); m = (m * k)[..., None]; x[..., :3] = x[..., :3] * (1 - m) + q * m
def litho(im, n=7, g=1., s=1):
    """Soft shading turned into the grain of a litho stone: few tones, broken by crayon texture."""
    a = np.asarray(im.convert('RGB')).astype(np.float32); h, w = a.shape[:2]; q = 255 / n; z = (np.random.default_rng(s).random((h, w)).astype(np.float32) + np.clip(noise(h, w, 4, s) * .28 + .5, 0, 1)) / 2; L = a @ np.array([.3, .59, .11], np.float32); t = (np.floor(L / q + (z - .5) * 1.5 * g + .5) * q - L) * .62; return Image.fromarray(np.clip(a + t[..., None], 0, 255).astype(np.uint8))
def print_wear(im, s=0, paper='#efe4c8', fade=.12, grain=.05, stain=.3, folds=0, miss=1.5, crease=.4, edge=.5, dirt=.2):
    """Ink on paper that has hung up a while: plates out of register, thin ink, yellowed edges, folds, water marks."""
    s = seed(s); r = np.random.default_rng(s); im = im.convert('RGBA'); bg = Image.new('RGBA', im.size, paper); bg.alpha_composite(im); x = np.asarray(bg).astype(np.float32); h, w = x.shape[:2]; P = x[..., :3]; pp = np.array([int(paper[i:i + 2], 16) for i in (1, 3, 5)], np.float32)
    m = int(round(miss * w / 1000))
    if m: P[..., 0] = np.roll(P[..., 0], m, 1); P[..., 2] = np.roll(P[..., 2], -m, 0)
    f = noise(h, w, 3, s); n = noise(h, w, w / 3, s + 1); g = noise(h, w, 24, s + 2); P *= (1 + grain * .7 * f)[..., None]
    t = np.clip(fade * (1 + .8 * n) + grain * 2.2 * ss(1.2, 2.4, f + .5 * g), 0, .9)[..., None]; P[:] = P * (1 - t) + pp * t
    v, u = np.mgrid[0:h, 0:w].astype(np.float32); e = np.minimum(np.minimum(u, w - u), np.minimum(v, h - v)) / min(w, h); tone = np.array([.80, .64, .42], np.float32); q = np.clip(edge * ss(.10, 0, e + .02 * g) + stain * .5 * ss(.6, 2., n) + stain * .8 * (np.exp(-((n - .9) / .035) ** 2)), 0, 1)[..., None]; P *= 1 - q * (1 - tone); P *= (1 - dirt * ss(.4, 2.6, g + .6 * n) * .5)[..., None]
    for i in range(folds):
        for c0, L, ax in ((h * (i + 1) / (folds + 1), v, 0), (w * (i + 1) / (folds + 1), u, 1)):
            if ax and i >= max(1, folds - 1): continue
            d = L - c0 - noise(h, w, 80, s + i)[:, :] * 1.2; k = w / 900; a = np.exp(-(d / (1.3 * k)) ** 2) * (.55 + .3 * f); P[:] = P * (1 - np.clip(a, 0, 1)[..., None] * .55) + pp * 1.04 * np.clip(a, 0, 1)[..., None] * .55; P *= (1 - .10 * np.exp(-((d - 5 * k) / (6 * k)) ** 2))[..., None]
    if crease:
        c = np.abs(noise(h, w, w / 4, s + 9)); a = ss(.022, .0, c) * ss(.2, 1.4, noise(h, w, w / 3, s + 11)) * crease; P[:] = P * (1 - a[..., None] * .5) + pp * a[..., None] * .5
    x[..., 3] = 255; return Image.fromarray(np.clip(x, 0, 255).astype(np.uint8))
def board_wear(im, s=0, seams=(5, 2), peel=.3, sun=.25, rust=.2, holes=0, under='#a08c68', dust=.2, wet=.25, planks=False, holes_at=()):
    """A roadside board: pasted sheets that lift at the seams, sun, running rust from the nails, dust along the bottom, birdshot."""
    s = seed(s); r = np.random.default_rng(s); x = np.asarray(im.convert('RGB')).astype(np.float32); h, w = x.shape[:2]; v, u = np.mgrid[0:h, 0:w].astype(np.float32); f = noise(h, w, 3, s); g = noise(h, w, 30, s + 1); n = noise(h, w, w / 4, s + 2)
    grey = x.mean(2, keepdims=True); k = np.clip(sun * (.7 + .5 * n), 0, .8)[..., None]; x = x * (1 - k) + (grey * .45 + x * .55) * .8 * k + np.array([235, 222, 190]) * .2 * k * 1.25; x *= (1 + .035 * f + .02 * g)[..., None]
    if planks:
        for i in range(1, planks): d = v - h * i / planks; x *= (1 - .55 * np.exp(-(d / 1.6) ** 2) - .08 * np.exp(-((d - 6) / 8) ** 2))[..., None]
        gr = np.asarray(Image.fromarray(noise(h, 24, 3, s + 4)).resize((w, h), Image.BICUBIC)); x *= (1 + .05 * gr)[..., None]
    a = np.zeros((h, w), np.float32); lines = [] if planks else [(u, w * i / seams[0]) for i in range(1, seams[0])] + [(v, h * i / seams[1]) for i in range(1, seams[1])]
    for L, c0 in lines: d = L - c0 - 2; x *= (1 - .16 * np.exp(-(d / 2.2) ** 2))[..., None]; x += (14 * np.exp(-((d + 3) / 2.) ** 2))[..., None]; a = np.maximum(a, np.exp(-np.abs(d) / 26))
    if peel:
        z = noise(h, w, 90, s + 5) + .35 * noise(h, w, 12, s + 6) + 1.1 * a + .5 * ss(.75, 1, v / h); th = 3.6 - 2.1 * peel; m = ss(th, th + .05, z); lip = ss(th - .16, th, z) * (1 - m); U = np.array([int(under[i:i + 2], 16) for i in (1, 3, 5)], np.float32); w2 = (1 + .10 * np.sin(v / 9 + g) + .06 * f)[..., None]; x = x * (1 - m[..., None]) + U * w2 * m[..., None]; x = x * (1 - .5 * lip[..., None]) + 240 * .5 * lip[..., None]; sh = np.roll(np.roll(m, 4, 0), 3, 1) * (1 - m) * 0; x *= (1 - .35 * sh)[..., None]
    if wet:
        st = np.asarray(Image.fromarray(noise(12, w, 40, s + 7)).resize((w, h), Image.BICUBIC)); x *= (1 - wet * .35 * ss(.5, 2.2, st) * ss(1.1, .1, v / h))[..., None]
    if rust:
        for i in range(int(6 + rust * 20)):
            X, Y = r.uniform(0, w), r.choice([0, h * .5, h * .02, h * .98]) + r.uniform(-4, 4); l = r.uniform(.05, .35) * h; q = r.uniform(3, 9) * w / 2048; d = np.exp(-((u - X - g * 2) / q) ** 2) * ss(0, 6, v - Y) * ss(l, 0, v - Y) * rust; _paint(x, np.clip(d, 0, 1), '#7a4522')
    if dust: _paint(x, np.clip(dust * (ss(.55, 1.05, v / h + .06 * n) * .9 + .15 * ss(0, 2, n)), 0, .8), '#b59868')
    pts = [(r.normal(.5, .16) * w, r.normal(.5, .2) * h) for i in range(holes)] + [(a * w, b * h) for a, b in holes_at]
    for X, Y in pts:
        q = w / 2048 * r.uniform(7, 11); d = np.hypot(u - X, v - Y) + g * .8; x *= (1 - .75 * ss(q * 2.4, q * 1.2, d) * ss(q * .9, q * 1.3, d))[..., None]; x += (60 * np.exp(-((d - q * 1.25) / (q * .25)) ** 2) * (np.arctan2(v - Y, u - X) > .5))[..., None]; m = ss(q, q * .8, d); _paint(x, m, '#120d0a'); _paint(x, np.exp(-((u - X) / (q * .7)) ** 2) * ss(0, q, v - Y) * ss(q * 11, q, v - Y) * .45, '#6b3818')
    return Image.fromarray(np.clip(x, 0, 255).astype(np.uint8))
# ---------------------------------------------------------------- sheets
def pack(items, name, size=4096, pad=6, alpha=False, q=88):
    """items: [(id, PIL, extra)] packed on shelves into sheets of size x size; returns {id: {sheet, rect 0..1 from the top left, px, ...}}."""
    os.makedirs(os.path.dirname(f'{OUT}/{name}'), exist_ok=True); D = {}; sheets = []; mode = 'RGBA' if alpha else 'RGB'
    for i, im, ex in sorted(items, key=lambda t: (-t[1].height, -t[1].width)):
        w, h = im.width + pad * 2, im.height + pad * 2
        for n, S in enumerate(sheets):
            t = next((l for l in S['l'] if l[2] >= h and l[1] + w <= size), None)
            if t is None and S['y'] + h <= size: t = [S['y'], 0, h]; S['l'].append(t); S['y'] += h
            if t: break
        else: n = len(sheets); t = [0, 0, h]; sheets.append(dict(l=[t], y=h, im=Image.new(mode, (size, size), (0, 0, 0, 0) if alpha else (120, 104, 78)))); S = sheets[-1]
        x, y = t[1] + pad, t[0] + pad; t[1] += w; big = im.convert(mode); S['im'].paste(big, (x, y))
        if not alpha: # bleed, so that mip levels do not pick up the neighbour
            for bx, by, bw, bh, src in ((x - pad, y, pad, im.height, (0, 0, 1, im.height)), (x + im.width, y, pad, im.height, (im.width - 1, 0, im.width, im.height)), (x, y - pad, im.width, pad, (0, 0, im.width, 1)), (x, y + im.height, im.width, pad, (0, im.height - 1, im.width, im.height))): S['im'].paste(big.crop(src).resize((bw, bh)), (bx, by))
        D[i] = dict(sheet=f'{name}_{n + 1:02d}.' + ('png' if alpha else 'jpg'), rect=[round(v / size, 6) for v in (x, y, x + im.width, y + im.height)], px=[im.width, im.height], **ex)
    for n, S in enumerate(sheets):
        im = S['im']; H = S['y']; Hp = size
        while Hp // 2 >= H: Hp //= 2
        if Hp < size:
            im = im.crop((0, 0, size, Hp))
            for d in D.values():
                if d['sheet'].startswith(f'{name}_{n + 1:02d}.'): d['rect'][1] = round(d['rect'][1] * size / Hp, 6); d['rect'][3] = round(d['rect'][3] * size / Hp, 6)
        f = f'{OUT}/{name}_{n + 1:02d}'; im.save(f + '.png', optimize=True) if alpha else im.save(f + '.jpg', quality=q, subsampling=0 if q > 90 else 2, optimize=True)
    return D
def contact(ims, cols, w, path, bg='#2b2622', gap=8, kb=480):
    rows = []; ims = [i.convert('RGBA') for i in ims]
    for i in range(0, len(ims), cols): R = ims[i:i + cols]; asp = sum(a.width / a.height for a in R); full = len(R) == cols; h = (w - gap * (len(R) + 1)) / (asp if full else max(asp, 1.6 * cols * .5)); rows.append((R, h))
    o = Image.new('RGB', (w, int(sum(h + gap for _, h in rows) + gap)), bg); y = gap
    for R, h in rows:
        x = gap
        for a in R: b = a.resize((max(1, int(a.width / a.height * h)), int(h)), Image.LANCZOS); o.paste(b, (int(x), int(y)), b); x += b.width + gap
        y += h + gap
    q = 88; os.makedirs(os.path.dirname(path), exist_ok=True); o.save(path, quality=q, optimize=True)
    while os.path.getsize(path) > kb * 1000 and q > 20: q -= 6; o.save(path, quality=q, optimize=True)
