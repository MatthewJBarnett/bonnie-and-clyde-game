"""Draws the game's typefaces from strokes and writes TrueType files: python3 assets-src/ui/fonts.py
BCText and BCTextBold: a sturdy slab serif, as in newspapers and mail-order catalogues. BCHead: a narrow wood-type gothic for headlines and posters.
Needs nothing but Python. Overlapping strokes are fine: the renderer fills by the non-zero rule."""
import math, os, struct

OUT = os.path.join(os.path.dirname(__file__), '../../unreal/BonnieClyde/Content/Data/UI')
CAP, XH, ASC, DESC = 700, 490, 740, -215


class Face:
    def __init__(s, name, sub, sv, sh, slab, slab_t, ws, n, xh=XH, side=46):
        s.name, s.sub, s.sv, s.sh, s.slab, s.st, s.ws, s.n, s.xh, s.side = name, sub, sv, sh, slab, slab_t, ws, n, xh, side
        s.glyphs = {}


class G:
    """One glyph. x runs from 0 to the drawn width; side bearings are added at the end."""
    def __init__(s, f, w):
        s.f, s.c, s.w = f, [], w * f.ws
        s.k = f.ws

    def poly(s, pts):
        area = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(pts, pts[1:] + pts[:1]))
        if abs(area) > 1:
            s.c.append(pts if area < 0 else pts[::-1])
        return s

    def box(s, x0, y0, x1, y1):
        return s.poly([(x0, y0), (x0, y1), (x1, y1), (x1, y0)])

    def foot(s, x, y, up, left=1, right=1, half=None):
        """Slab across the end of a stem at height y; up=1 for a foot, -1 for a head."""
        f = s.f
        if not f.slab:
            return s
        h = f.sv / 2 if half is None else half
        l, r, b = f.slab * left, f.slab * right, f.st * .55
        t = f.st * up
        pts = [(x - h - l, y), (x + h + r, y), (x + h + r, y + t)]
        pts += [(x + h, y + t + (b * up if right else 0)), (x - h, y + t + (b * up if left else 0)), (x - h - l, y + t)]
        return s.poly(pts)

    def V(s, x, y0, y1, bot=(1, 1), top=(1, 1), w=None):
        h = (w or s.f.sv) / 2
        s.box(x - h, y0, x + h, y1)
        if bot:
            s.foot(x, y0, 1, *bot, half=h)
        if top:
            s.foot(x, y1, -1, *top, half=h)
        return s

    def H(s, x0, x1, y, w=None):
        h = (w or s.f.sh) / 2
        return s.box(x0, y - h, x1, y + h)

    def D(s, x0, y0, x1, y1, w):
        """Diagonal with level ends, w measured along the level."""
        return s.poly([(x0 - w / 2, y0), (x0 + w / 2, y0), (x1 + w / 2, y1), (x1 - w / 2, y1)])

    def pt(s, cx, cy, rx, ry, a):
        c, q, e = math.cos(a), math.sin(a), 2 / s.f.n
        return (cx + rx * math.copysign(abs(c) ** e, c), cy + ry * math.copysign(abs(q) ** e, q))

    def A(s, x0, y0, x1, y1, a0=0, a1=360, w=None, h=None, taper=0):
        """Band inside the box, from angle a0 to a1 (degrees, anticlockwise from the right). taper thins the a1 end (negative: the a0 end)."""
        w, h = w or s.f.sv, h or s.f.sh
        cx, cy, rx, ry = (x0 + x1) / 2, (y0 + y1) / 2, abs(x1 - x0) / 2, abs(y1 - y0) / 2
        N = max(6, int(abs(a1 - a0) / 7.5))
        if abs(a1 - a0) >= 360:
            out = [s.pt(cx, cy, rx, ry, 2 * math.pi * i / N) for i in range(N)]
            inn = [s.pt(cx, cy, max(4, rx - w), max(4, ry - h), 2 * math.pi * i / N) for i in range(N)]
            s.c.append(out[::-1])
            s.c.append(inn)
            return s
        out, inn = [], []
        for i in range(N + 1):
            t = i / N
            a = math.radians(a0 + (a1 - a0) * t)
            k = 1 - abs(taper) * max(0, ((t if taper > 0 else 1 - t) - .45) / .55) if taper else 1
            out.append(s.pt(cx, cy, rx, ry, a))
            inn.append(s.pt(cx, cy, max(4, rx - w * k), max(4, ry - h * k), a))
        return s.poly(out + inn[::-1])

    def dot(s, cx, cy, r):
        N = 20
        if s.f.slab:
            return s.poly([(cx + r * math.cos(2 * math.pi * i / N), cy + r * math.sin(2 * math.pi * i / N)) for i in range(N)])
        return s.box(cx - r, cy - r, cx + r, cy + r)

    def add(s, other, dx=0, dy=0, k=1):
        s.c += [[(x * k + dx, y * k + dy) for x, y in c] for c in other.c]
        return s

    def flip(s, w=None, h=None):
        s.c = [[((w - x) if w is not None else x, (h - y) if h is not None else y) for x, y in c] for c in s.c]
        if (w is None) != (h is None):
            s.c = [c[::-1] for c in s.c]
        return s


def build(f):
    sv, sh, xh = f.sv, f.sh, f.xh
    sl = f.slab
    hs = sv / 2                     # half stem
    e = sl + hs                     # centre of an outer stem from the edge
    ov = 10 if f.n < 2.4 else 6     # overshoot of round shapes
    thin = sh * 1.05 if sl else sv * .92
    g = {}

    def new(ch, w):
        g[ch] = G(f, w)
        if sl:
            g[ch].w = g[ch].w
        return g[ch]

    # ---- capitals
    q = new('A', 660); w = q.w; tx = w / 2
    q.D(e * .8, 0, tx - (0 if sl else 6), CAP, thin * 1.05).D(w - e * .8, 0, tx + (0 if sl else 6), CAP, sv * 1.08); q.H(w * .24, w * .76, CAP * .27)
    if not sl: q.box(tx - sv * .62, CAP - 60, tx + sv * .62, CAP)
    q.foot(e * .8, 0, 1, .9, .9, thin / 2); q.foot(w - e * .8, 0, 1, .9, .9)
    q = new('B', 590); w = q.w; x = e
    q.V(x, 0, CAP, (1, 0), (1, 0)); m = CAP * .53
    q.H(x, w * .7, CAP - sh / 2).H(x, w * .7, m).H(x, w * .7, sh / 2)
    q.A(w * .28, m - sh / 2, w * .95, CAP, -90, 90).A(w * .24, 0, w, m + sh / 2, -90, 90)
    q = new('C', 610); w = q.w
    q.A(0, -ov, w * 1.02, CAP + ov, 42, 318, taper=0)
    if sl: q.box(w * .93 - sh * .55, CAP * .69, w * .93, CAP); q.box(w * .93 - sh * .55, 0 + CAP * .05, w * .93, CAP * .22)
    q = new('D', 660); w = q.w
    q.V(e, 0, CAP, (1, 0), (1, 0)).H(e, w * .58, CAP - sh / 2).H(e, w * .58, sh / 2).A(w * .02, 0, w, CAP, -90, 90)

    def arms(q, w, low=True, mid=True):
        q.V(e, 0, CAP, (1, 0 if low else 1), (1, 0)).H(e, w * .95, CAP - sh / 2)
        if sl: q.box(w * .95 - sh * .75, CAP - sl * 2.5, w * .95, CAP)
        if low:
            q.H(e, w, sh / 2)
            if sl: q.box(w - sh * .75, 0, w, sl * 2.8)
        if mid:
            q.H(e, w * .74, CAP * .53)
            if sl: q.box(w * .74 - sh * .7, CAP * .53 - sl * 1.4, w * .74, CAP * .53 + sl * 1.4)
        return q
    arms(new('E', 570), 570 * f.ws); arms(new('F', 545), 545 * f.ws, low=False)
    q = new('G', 660); w = q.w
    q.A(0, -ov, w * .98, CAP + ov, 42, 300); xg = w * .9 - hs
    q.box(xg - hs, 0 if not sl else sh * .3, xg + hs, CAP * .4)
    if sl: q.foot(xg, CAP * .4, -1, 1, .8); q.box(w * .9 - sh * .55, CAP * .7, w * .9, CAP)
    else: q.H(w * .5, w * .9, CAP * .4 - sh / 2)
    q = new('H', 700); w = q.w; q.V(e, 0, CAP).V(w - e, 0, CAP).H(e, w - e, CAP * .52)
    q = new('I', 2 * e / f.ws); q.V(q.w / 2, 0, CAP)
    q = new('J', 440); w = q.w; x = w - e; q.V(x, CAP * .24, CAP, None).A(0, -ov, x + hs, CAP * .52, 180, 360)
    if sl: q.dot(sv * .62, CAP * .235, sv * .62)
    q = new('K', 670); w = q.w; q.V(e, 0, CAP)
    q.D(e + hs * .4, CAP * .36, w - e * 1.15, CAP, thin * 1.15).D(w * .44, CAP * .44, w - e * .95, 0, sv * 1.12); q.foot(w - e * 1.15, CAP, -1, .8, .8, thin * .6).foot(w - e * .95, 0, 1, .6, .9)
    q = new('L', 545); w = q.w; q.V(e, 0, CAP, (1, 0)).H(e, w, sh / 2)
    if sl: q.box(w - sh * .75, 0, w, sl * 3.2)
    q = new('M', 830); w = q.w; q.V(e, 0, CAP, top=(1, 0), w=thin).V(w - e, 0, CAP, top=(0, 1)); q.D(e + hs * .2, CAP, w / 2, CAP * .12 if sl else 0, sv * .95).D(w - e - hs * .2, CAP, w / 2, CAP * .12 if sl else 0, thin * .95)
    q = new('N', 700); w = q.w; q.V(e, 0, CAP, top=(1, 0), w=thin).V(w - e, 0, CAP, bot=None, w=thin).D(e, CAP, w - e, 0, sv * 1.1)
    q = new('O', 680); w = q.w; q.A(0, -ov, w, CAP + ov)
    q = new('P', 580); w = q.w; q.V(e, 0, CAP, top=(1, 0)).H(e, w * .68, CAP - sh / 2).H(e, w * .68, CAP * .44).A(w * .22, CAP * .44 - sh / 2, w, CAP, -90, 90)
    q = new('Q', 680); w = q.w; q.A(0, -ov, w, CAP + ov).D(w * .52, CAP * .2, w * .92, -CAP * .13, sv * .95)
    q = new('R', 640); w = q.w; q.V(e, 0, CAP, top=(1, 0)).H(e, w * .62, CAP - sh / 2).H(e, w * .62, CAP * .47).A(w * .16, CAP * .47 - sh / 2, w * .92, CAP, -90, 90).D(w * .5, CAP * .47, w - e * .85, 0, sv * 1.08); q.foot(w - e * .85, 0, 1, .4, .8)

    def ess(q, w, H, o):
        m = H * .52
        q.A(w * .02, m - sh * .55, w * .96, H + o, 40, 270, h=sh * 1.02).A(0, -o, w, m + sh * .55, -140, 90, h=sh * 1.02)
        if sl: q.box(w * .9 - sh * .5, H * .72, w * .9, H); q.box(w * .06, 0, w * .06 + sh * .5, H * .27)
        return q
    ess(new('S', 540), 540 * f.ws, CAP, ov)
    q = new('T', 620); w = q.w; q.V(w / 2, 0, CAP, top=None).H(0, w, CAP - sh / 2)
    if sl: q.box(0, CAP - sl * 3, sh * .75, CAP).box(w - sh * .75, CAP - sl * 3, w, CAP)
    q = new('U', 680); w = q.w; q.V(e, CAP * .3, CAP, None).V(w - e, CAP * .3, CAP, None, w=thin).A(e - hs, -ov, w - e + thin / 2, CAP * .62, 180, 360, w=(sv + thin) / 2)
    q = new('V', 660); w = q.w; q.D(e * .8, CAP, w / 2, 0, sv * 1.08).D(w - e * .8, CAP, w / 2, 0, thin); q.foot(e * .8, CAP, -1, .9, .8).foot(w - e * .8, CAP, -1, .8, .9, thin / 2)
    q = new('W', 960); w = q.w
    for a, b, t in ((e * .8, .29, sv), (.5, .29, thin), (.5, .71, sv), (w - e * .8, .71, thin)):
        q.D(a if a > 1 else a * w, CAP, b * w, 0, t * 1.02)
    q.foot(e * .8, CAP, -1, .9, .8).foot(w - e * .8, CAP, -1, .8, .9, thin / 2).foot(w / 2, CAP, -1, .5, .5)
    q = new('X', 660); w = q.w; q.D(e * .8, CAP, w - e * .8, 0, sv * 1.1).D(w - e * .85, CAP, e * .85, 0, thin)
    for x_, y_, u in ((e * .8, CAP, -1), (w - e * .8, 0, 1), (w - e * .85, CAP, -1), (e * .85, 0, 1)): q.foot(x_, y_, u, .8, .8)
    q = new('Y', 640); w = q.w; q.D(e * .8, CAP, w / 2, CAP * .4, sv * 1.1).D(w - e * .8, CAP, w / 2, CAP * .4, thin).V(w / 2, 0, CAP * .44, top=None); q.foot(e * .8, CAP, -1, .9, .8).foot(w - e * .8, CAP, -1, .8, .9, thin / 2)
    q = new('Z', 590); w = q.w; q.H(w * .04, w * .97, CAP - sh / 2).H(0, w, sh / 2).D(w * .97 - sv * .62, CAP - sh * .4, sv * .62, sh * .4, sv * 1.15)
    if sl: q.box(w * .04, CAP - sl * 2.6, w * .04 + sh * .7, CAP).box(w - sh * .7, 0, w, sl * 2.8)

    # ---- small letters
    bw = 500                                           # bowl letters
    def bowl(q, x0, x1, a0=0, a1=360): return q.A(x0, -ov, x1, xh + ov, a0, a1)
    q = new('a', 480); w = q.w; x = w - e * .95
    q.V(x, 0, xh * .7, (0, 1), None).A(w * .05, xh * .3, x + hs, xh + ov, 0, 150).A(0, -ov, x + hs * .9, xh * .6, 70, 300, h=sh * .95)
    if sl: q.dot(w * .05 + sv * .55, xh * .74, sv * .55)
    q = new('b', 530); w = q.w; q.V(e, 0, ASC, None, (1, 0)); bowl(q, e - hs, w)
    q = new('c', 450); w = q.w; q.A(0, -ov, w * 1.04, xh + ov, 48, 312)
    if sl: q.dot(w * .86, xh * .76, sv * .56)
    q = new('d', 530); w = q.w; q.V(w - e, 0, ASC, (0, 1), (1, 0)); bowl(q, 0, w - e + hs)
    q = new('e', 480); w = q.w; q.A(0, -ov, w, xh + ov, 0, 322).H(sv * .5, w - sv * .1, xh * .52, sh * .92).box(w - sv, xh * .46, w, xh * .54)
    q = new('f', 330); w = q.w; x = w * .36; q.V(x, 0, ASC * .78, top=None).A(x - hs, ASC * .5, w * 1.12, ASC + ov, 60, 180).H(0, w * .86, xh - sh / 2)
    if sl: q.dot(w * 1.0, ASC * .905, sv * .5)
    q = new('g', 520); w = q.w; x = w - e * .8
    q.V(x, DESC * .35, xh, None, (0, .9)); bowl(q, 0, x + hs); q.A(w * .02, DESC - ov, x + hs, DESC * .05 + 60, 200, 360)
    if sl: q.dot(w * .08 + sv * .3, DESC * .42, sv * .5)
    q = new('h', 560); w = q.w; q.V(e, 0, ASC, top=(1, 0)).V(w - e, 0, xh * .62, top=None).A(e - hs, xh * .16, w - e + hs, xh + ov, 0, 150)
    q = new('i', 2 * e / f.ws); w = q.w; q.V(w / 2, 0, xh, top=(1, 0)).dot(w / 2 - (sl * .2), ASC - sv * .52, sv * .58)
    q = new('j', 285); w = q.w; x = w - hs - 4; q.V(x, DESC * .3, xh, None, (1, 0)).A(w * .02, DESC - ov, x + hs, 60, 215, 360).dot(x - sl * .1, ASC - sv * .52, sv * .58)
    q = new('k', 555); w = q.w; q.V(e, 0, ASC, top=(1, 0)).D(e + hs * .4, xh * .33, w - e * 1.2, xh, thin * 1.1).D(w * .45, xh * .5, w - e * .9, 0, sv * 1.1); q.foot(w - e * 1.2, xh, -1, .8, .8, thin / 2).foot(w - e * .9, 0, 1, .5, .8)
    q = new('l', 2 * e / f.ws); q.V(q.w / 2, 0, ASC, top=(1, 0))
    q = new('m', 830); w = q.w; q.V(e, 0, xh, top=(1, 0)).V(w / 2, 0, xh * .62, (.8, .8), None).V(w - e, 0, xh * .62, top=None); q.A(e - hs, xh * .16, w / 2 + hs, xh + ov, 0, 150).A(w / 2 - hs, xh * .16, w - e + hs, xh + ov, 0, 150)
    q = new('n', 560); w = q.w; q.V(e, 0, xh, top=(1, 0)).V(w - e, 0, xh * .62, top=None).A(e - hs, xh * .16, w - e + hs, xh + ov, 0, 150)
    q = new('o', bw); bowl(q, 0, q.w)
    q = new('p', 540); w = q.w; q.V(e, DESC, xh, top=(1, 0)); bowl(q, e - hs, w)
    q = new('q', 540); w = q.w; q.V(w - e, DESC, xh, top=None); bowl(q, 0, w - e + hs)
    q = new('r', 410); w = q.w; q.V(e, 0, xh, top=(1, 0)).A(e - hs, xh * .1, w * 1.08, xh + ov, 55, 150)
    if sl: q.dot(w * .93, xh * .84, sv * .56)
    ess(new('s', 420), 420 * f.ws, xh, ov)
    q = new('t', 350); w = q.w; x = w * .36; q.V(x, xh * .25, ASC * .88, None, None).A(x - hs, -ov, w * 1.08, xh * .55, 180, 310).H(0, w * .88, xh - sh / 2)
    q = new('u', 560); w = q.w; q.V(e, xh * .36, xh, None, (1, 0)).V(w - e, 0, xh, (0, 1), (1, 0)).A(e - hs, -ov, w - e + hs, xh * .84, 180, 335)
    q = new('v', 520); w = q.w; q.D(e * .8, xh, w / 2, 0, sv * 1.06).D(w - e * .8, xh, w / 2, 0, thin); q.foot(e * .8, xh, -1, .8, .7).foot(w - e * .8, xh, -1, .7, .8, thin / 2)
    q = new('w', 760); w = q.w
    for a, b, t in ((e * .8, .29, sv), (.5, .29, thin), (.5, .71, sv), (w - e * .8, .71, thin)):
        q.D(a if a > 1 else a * w, xh, b * w, 0, t)
    q.foot(e * .8, xh, -1, .8, .7).foot(w - e * .8, xh, -1, .7, .8, thin / 2)
    q = new('x', 530); w = q.w; q.D(e * .8, xh, w - e * .8, 0, sv * 1.08).D(w - e * .85, xh, e * .85, 0, thin)
    for x_, y_, u in ((e * .8, xh, -1), (w - e * .8, 0, 1), (w - e * .85, xh, -1), (e * .85, 0, 1)): q.foot(x_, y_, u, .7, .7)
    q = new('y', 530); w = q.w; b = w / 2 - (w / 2 - e * .8) * .42 * (-DESC / 200)
    q.D(e * .8, xh, w / 2 + 2, 0, sv * 1.06).D(w - e * .8, xh, w * .3, DESC + sh * .4, thin); q.foot(e * .8, xh, -1, .8, .7).foot(w - e * .8, xh, -1, .7, .8, thin / 2)
    if sl: q.dot(w * .2, DESC + sv * .5, sv * .52); q.H(w * .2, w * .33, DESC + sh * .5)
    else: q.H(w * .06, w * .34, DESC + sh * .5)
    q = new('z', 460); w = q.w; q.H(w * .04, w * .97, xh - sh / 2).H(0, w, sh / 2).D(w * .97 - sv * .6, xh - sh * .4, sv * .6, sh * .4, sv * 1.1)
    if sl: q.box(w * .04, xh - sl * 2.2, w * .04 + sh * .65, xh).box(w - sh * .65, 0, w, sl * 2.3)

    # ---- figures: all one width, so that money and clocks do not dance
    F, FW = CAP, 520
    q = new('0', FW); w = q.w; q.A(w * .02, -ov, w * .98, F + ov)
    q = new('1', FW); w = q.w; x = w * .52; q.V(x, 0, F, (1.6, 1.6), None).D(w * .14, F * .74, x - hs * .2, F, sh * 1.5)
    q = new('2', FW); w = q.w; q.A(w * .03, F * .42, w * .95, F + ov, -20, 165).D(w * .1 + sv * .35, sh * .6, w * .8 - sv * .06, F * .575, sv * 1.12).H(w * .03, w * .97, sh * .62, sh * 1.24)
    if sl: q.dot(w * .03 + sv * .6, F * .78, sv * .58); q.box(w * .97 - sh * .65, 0, w * .97, sl * 2.6)
    q = new('3', FW); w = q.w; q.A(w * .06, F * .49, w * .9, F + ov, -90, 155).A(w * .02, -ov, w * .97, F * .55, -155, 90).H(w * .32, w * .55, F * .52)
    if sl: q.dot(w * .06 + sv * .55, F * .8, sv * .55).dot(w * .02 + sv * .55, F * .18, sv * .55)
    q = new('4', FW); w = q.w; x = w * .68; q.V(x, 0, F, top=None).D(w * .04 + sh * .6, F * .28, x - hs * .1, F, sh * 1.5).H(w * .0, w, F * .25)
    q = new('5', FW); w = q.w; q.A(w * .02, -ov, w * .97, F * .64, -155, 140).box(w * .11, F * .42, w * .11 + sh * 1.1, F).H(w * .11, w * .88, F - sh * .62, sh * 1.24)
    if sl: q.dot(w * .02 + sv * .55, F * .18, sv * .55)
    q = new('6', FW); w = q.w; q.A(w * .02, -ov, w * .98, F * .63).A(w * .02, -ov, w * 1.12, F + ov, 62, 180)
    if sl: q.dot(w * .82, F * .84, sv * .55)
    q = new('7', FW); w = q.w; q.H(w * .03, w * .97, F - sh * .62, sh * 1.24).D(w * .97 - sv * .56, F - sh * .5, w * .4, 0, sv * 1.06)
    if sl: q.box(w * .03, F - sl * 3, w * .03 + sh * .7, F)
    q = new('8', FW); w = q.w; q.A(w * .07, F * .48, w * .93, F + ov).A(w * .01, -ov, w * .99, F * .54)
    q = new('9', FW); n6 = G(f, FW).add(g['6']).flip(w=g['6'].w, h=F); q.c = n6.c

    # ---- marks
    r = sv * .62
    q = new('.', 2 * r / f.ws); q.dot(r, r - 4, r)
    def comma(q, x, y): return q.dot(x, y, r).poly([(x + r, y), (x + r * .2, y - r * 2.3), (x - r * .55, y - r * 2.0), (x + r * .05, y - r * .3)])
    q = new(',', 2 * r / f.ws); comma(q, r, r - 4)
    q = new(':', 2 * r / f.ws); q.dot(r, r - 4, r).dot(r, xh - r, r)
    q = new(';', 2 * r / f.ws); comma(q, r, r - 4).dot(r, xh - r, r)
    q = new('!', 2 * r / f.ws); q.dot(r, r - 4, r).poly([(r - hs * .45, r * 2.8), (r + hs * .45, r * 2.8), (r + hs * 1.05, CAP), (r - hs * 1.05, CAP)])
    q = new('?', 440); w = q.w; q.A(0, CAP * .42, w, CAP + ov, -80, 165).box(w * .46 - hs * .9, r * 2.9, w * .46 + hs * .7, CAP * .5).dot(w * .46, r - 4, r)
    q = new("'", 1.3 * r / f.ws); q.poly([(r * .3, CAP * .64), (r * 1.0, CAP * .64), (r * 1.3, CAP), (0, CAP)])
    q = new('"', 3.2 * r / f.ws); [q.poly([(d + r * .3, CAP * .64), (d + r, CAP * .64), (d + r * 1.3, CAP), (d, CAP)]) for d in (0, r * 1.9)]
    q = new('\u2019', 2 * r / f.ws); comma(q, r, CAP - r)
    q = new('\u2018', 2 * r / f.ws); q.add(comma(G(f, 10), 0, 0)); q.c = [[(r - x, CAP - 2.1 * r - y) for x, y in c] for c in q.c]
    q = new('\u201d', 4.4 * r / f.ws); comma(q, r, CAP - r); comma(q, 3.4 * r, CAP - r)
    q = new('\u201c', 4.4 * r / f.ws); a = g['\u2018']; q.add(a).add(a, 2.4 * r)
    q = new('-', 300); q.H(0, q.w, xh * .52, sh * 1.3)
    q = new('\u2013', 500); q.H(0, q.w, xh * .52, sh * 1.1)
    q = new('\u2014', 860); q.H(0, q.w, xh * .52, sh * 1.1)
    q = new('_', 500); q.H(-f.side, q.w + f.side, -110, sh)
    q = new('\u00b7', 2 * r / f.ws); q.dot(r, xh * .52, r)
    q = new('\u2022', 3.4 * r / f.ws); q.dot(1.7 * r, xh * .52, r * 1.6)
    q = new('\u2026', 9 * r / f.ws); [q.dot(d * r, r - 4, r) for d in (1, 4.4, 7.8)]
    q = new('(', 260); q.A(0, DESC * .7, q.w * 2.2, ASC + 40, 110, 250, w=sv * .85, h=sh * .7)
    q = new(')', 260); q.A(-q.w * 1.2, DESC * .7, q.w, ASC + 40, -70, 70, w=sv * .85, h=sh * .7)
    q = new('[', 230); q.box(0, DESC * .7, sv * .7, ASC).H(0, q.w, ASC - sh / 2).H(0, q.w, DESC * .7 + sh / 2)
    q = new(']', 230); w = q.w; q.box(w - sv * .7, DESC * .7, w, ASC).H(0, w, ASC - sh / 2).H(0, w, DESC * .7 + sh / 2)
    q = new('/', 380); q.D(sh * .6, DESC * .5, q.w - sh * .6, ASC, sh * 1.3)
    q = new('\\', 380); q.D(q.w - sh * .6, DESC * .5, sh * .6, ASC, sh * 1.3)
    q = new('|', 1.4 * sh / f.ws); q.box(0, DESC, 1.2 * sh, ASC)
    q = new('+', 500); w = q.w; q.H(0, w, 300).box(w / 2 - sh / 2, 300 - w / 2, w / 2 + sh / 2, 300 + w / 2)
    q = new('=', 500); q.H(0, q.w, 380).H(0, q.w, 220)
    q = new('\u00d7', 440); w = q.w; q.D(sh * .7, 300 - w / 2, w - sh * .7, 300 + w / 2, sh * 1.45).D(w - sh * .7, 300 - w / 2, sh * .7, 300 + w / 2, sh * 1.45)
    q = new('<', 460); q.D(q.w - sh, 540, sh, 300, sh * 1.9).D(sh, 300, q.w - sh, 60, sh * 1.9)
    q = new('>', 460); q.D(sh, 540, q.w - sh, 300, sh * 1.9).D(q.w - sh, 300, sh, 60, sh * 1.9)
    q = new('*', 400); w = q.w
    for k in range(3):
        a = math.radians(90 + 60 * k); c_, s_ = math.cos(a) * w / 2, math.sin(a) * w / 2; nx, ny = -s_ / w * sh * 1.1, c_ / w * sh * 1.1
        q.poly([(w / 2 - c_ + nx, 540 - s_ + ny), (w / 2 + c_ + nx, 540 + s_ + ny), (w / 2 + c_ - nx, 540 + s_ - ny), (w / 2 - c_ - nx, 540 - s_ - ny)])
    q = new('#', 600); w = q.w; q.D(w * .2, 0, w * .36, CAP, sh * 1.3).D(w * .62, 0, w * .78, CAP, sh * 1.3).H(w * .04, w, CAP * .66).H(0, w * .96, CAP * .33)
    q = new('$', 520); w = q.w; ess(q, w, CAP, ov); t = sh * (.45 if sl else .3); q.box(w / 2 - t, -90, w / 2 + t, CAP + 90 if sl else sh * .5); sl or q.box(w / 2 - t, CAP - sh * .5, w / 2 + t, CAP + 90)
    q = new('\u00a2', 450); w = q.w; q.add(g['c']); q.box(w / 2 - sh * .45, -100, w / 2 + sh * .45, xh + 110)
    q = new('%', 820); w = q.w; ww = w * .43
    q.A(0, CAP * .47, ww, CAP + ov, w=sv * .7, h=sh * .85).A(w - ww, -ov, w, CAP * .53, w=sv * .7, h=sh * .85).D(w * .26, 0, w * .74, CAP, sh * 1.2)
    q = new('&', 720); w = q.w
    q.A(w * .13, CAP * .5, w * .62, CAP + ov, w=sv * .82).A(0, -ov, w * .7, CAP * .56, 75, 330).D(w * .2, CAP * .62, w - sv * .6, 0, sv * 1.1).D(w * .66, CAP * .1, w * .9, CAP * .42, sh * 1.3)
    if sl: q.H(w * .76, w * 1.0, CAP * .42 - sh * .4)
    q = new('@', 860); w = q.w; q.A(0, DESC * .5, w, CAP + ov, -300, 20, w=sv * .72, h=sh * .85).A(w * .25, CAP * .2, w * .68, CAP * .72, w=sv * .75, h=sh * .8).box(w * .68 - sv * .7, CAP * .2, w * .68, CAP * .72).A(w * .68 - sv * .7, CAP * .13, w, CAP * .55, 180, 360, w=sv * .72, h=sh * .85)
    q = new('\u00b0', 260); w = q.w; q.A(0, CAP - w, w, CAP, w=sh * .9, h=sh * .9)
    q = new('\u00bd', 860); w = q.w; q.add(g['1'], -20, CAP * .44, .56).add(g['2'], w * .6, 0, .56).D(w * .3, 0, w * .62, CAP, sh)
    q = new('\u00bc', 860); w = q.w; q.add(g['1'], -20, CAP * .44, .56).add(g['4'], w * .6, 0, .56).D(w * .3, 0, w * .62, CAP, sh)
    q = new('\u2192', 700); w = q.w; q.H(0, w * .8, 270, sh * 1.2).poly([(w * .62, 270 - 170), (w, 270), (w * .62, 270 + 170)])
    q = new('\u2190', 700); w = q.w; q.H(w * .2, w, 270, sh * 1.2).poly([(w * .38, 270 - 170), (0, 270), (w * .38, 270 + 170)])
    q = new('\u2191', 420); w = q.w; q.box(w / 2 - sh * .6, 0, w / 2 + sh * .6, 440).poly([(0, 330), (w, 330), (w / 2, 620)])
    q = new('\u2193', 420); w = q.w; q.box(w / 2 - sh * .6, 180, w / 2 + sh * .6, 620).poly([(0, 290), (w, 290), (w / 2, 0)])

    def star(q, cx, cy, R, k=.42):
        pts = []
        for i in range(10):
            a = math.pi / 2 + i * math.pi / 5; rr = R if i % 2 == 0 else R * k
            pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
        return q.poly(pts)
    q = new('\u2605', 640 / f.ws); star(q, 320, 340, 350)
    q = new('\u2713', 560); w = q.w; q.D(sh, 330, w * .36, 40, sv * 1.1).D(w * .36, 40, w - sh * .4, 640, sh * 1.6)
    q = new('\u261e', 1000 / f.ws)           # printer's fist
    q.box(0, 150, 170, 520).box(200, 180, 560, 500).box(540, 400, 980, 495).box(540, 300, 700, 385).box(540, 205, 670, 290).poly([(260, 480), (420, 480), (560, 620), (500, 660)])

    # ---- letters with accents
    def acc(ch, base, kind):
        b = g[base]; q = new(ch, b.w / f.ws); q.add(b if base != 'i' else G(f, 1).V(b.w / 2, 0, xh, top=(1, 0)))
        top = (CAP if base.isupper() else xh) + 60; c = b.w / 2
        if kind == 'acute': q.D(c - 20, top, c + 85, top + 150, sh * 1.4)
        if kind == 'grave': q.D(c + 20, top, c - 85, top + 150, sh * 1.4)
        if kind == 'circ': q.D(c - 95, top, c, top + 130, sh * 1.3).D(c + 95, top, c, top + 130, sh * 1.3)
        if kind == 'uml': q.dot(c - 105, top + 60, r * .85).dot(c + 105, top + 60, r * .85)
        if kind == 'tilde': q.A(c - 140, top - 20, c + 10, top + 110, 0, 180, w=sh, h=sh).A(c - 25, top - 10, c + 130, top + 120, 180, 360, w=sh, h=sh)
        if kind == 'ced': q.A(c - 60, DESC, c + 90, 20, -120, 90, w=sh, h=sh * .8)
    for t, base, kind in [(z[0], z[1], z[2:]) for z in ('áaacute', 'àagrave', 'âacirc', 'äauml', 'éeacute', 'èegrave', 'êecirc', 'ëeuml', 'íiacute', 'ïiuml', 'îicirc', 'óoacute', 'ôocirc', 'öouml', 'úuacute', 'üuuml', 'ñntilde', 'çcced', 'ÉEacute', 'ÑNtilde', 'ÁAacute', 'ÓOacute', 'ÖOuml', 'ÜUuml', 'ÇCced')]:
        acc(t, base, kind)
    f.glyphs = g
    return f


def kerning(f):
    """Pairs that need closing up, in units."""
    k = 1 if f.slab else .8
    out = {}
    for a, bs, v in (('A', 'VWY', -70), ('A', 'T', -60), ('VWY', 'A', -70), ('T', 'Aaeo', -60), ('L', 'TVY', -70), ('P', 'A.,', -80), ('VWY', 'aeo.,', -50), ('F', 'A.,', -60), ('r', '.,', -45), ('vwy', '.,', -45), ('T', '.,', -70)):
        for x in a:
            for y in bs: out[(x, y)] = int(v * k)
    return out


def write_ttf(f, path):
    chars = sorted(f.glyphs)
    order = [None] + [' '] + [c for c in chars]
    side = f.side
    glyf, loca, hmtx, mx = b'', [0], [], [0, 0, 0]
    box = [9999, 9999, -9999, -9999]
    space = int(230 * f.ws + 25)
    for ch in order:
        if ch is None: cs, adv = [[(60, 0), (60, 700), (440, 700), (440, 0)], [(110, 50), (390, 50), (390, 650), (110, 650)]], 500
        elif ch == ' ': cs, adv = [], space
        else:
            q = f.glyphs[ch]
            fig = ch in '0123456789'
            cs, adv = [[(x + side, y) for x, y in c] for c in q.c], int(round(q.w + 2 * side + (0 if not fig else 0)))
        cs = [[(int(round(x)), int(round(y))) for x, y in c] for c in cs]
        clean = []
        for c in cs:
            d = [p for i, p in enumerate(c) if p != c[i - 1]]
            if len(d) >= 3: clean.append(d)
        cs = clean
        data = b''
        lsb = 0
        if cs:
            xs = [x for c in cs for x, _ in c]; ys = [y for c in cs for _, y in c]
            bb = (min(xs), min(ys), max(xs), max(ys)); lsb = bb[0]
            box = [min(box[0], bb[0]), min(box[1], bb[1]), max(box[2], bb[2]), max(box[3], bb[3])]
            data = struct.pack('>hhhhh', len(cs), *bb)
            n = 0
            for c in cs:
                n += len(c); data += struct.pack('>H', n - 1)
            data += struct.pack('>H', 0)
            flags = b'\x01' + b'\x01' * (n - 1)
            # bit 6 on the first flag: contours overlap
            flags = b'\x41' + flags[1:]
            data += flags
            for axis in (0, 1):
                prev = 0
                for c in cs:
                    for p in c:
                        data += struct.pack('>h', p[axis] - prev); prev = p[axis]
            data += b'\0' * (-len(data) % 4)
            mx[0] = max(mx[0], n); mx[1] = max(mx[1], len(cs))
        glyf += data; loca.append(len(glyf)); hmtx.append((adv, lsb))
    ng = len(order)
    # cmap format 4, one segment per run
    codes = [(ord(c), i) for i, c in enumerate(order) if c]
    codes += [(0xA0, 1)]; codes.sort()
    segs = []
    for code, gi in codes:
        if segs and code == segs[-1][1] + 1 and gi - code == segs[-1][2]: segs[-1][1] = code
        else: segs.append([code, code, gi - code])
    segs.append([0xFFFF, 0xFFFF, 1])
    n = len(segs); sr = 2 ** int(math.log2(n)) * 2
    sub = struct.pack('>HHHH', n * 2, sr, int(math.log2(sr / 2)), n * 2 - sr) + b''.join(struct.pack('>H', s[1]) for s in segs) + b'\0\0' + b''.join(struct.pack('>H', s[0]) for s in segs) + b''.join(struct.pack('>H', s[2] & 0xFFFF) for s in segs) + b'\0\0' * n
    sub = struct.pack('>HHH', 4, len(sub) + 6, 0) + sub
    cmap = struct.pack('>HH', 0, 2) + struct.pack('>HHI', 0, 3, 20) + struct.pack('>HHI', 3, 1, 20) + sub
    asc, desc = 960, -260
    bold = 'Bold' in f.sub
    stamp = 2082844800 + 1767052800
    head = struct.pack('>IIIIHHQQhhhhHHhhh', 0x10000, 0x10000, 0, 0x5F0F3CF5, 0x000B, 1000, stamp, stamp, *box, 1 if bold else 0, 8, 2, 1, 0)
    hhea = struct.pack('>IhhhHhhhhhhhhhhhH', 0x10000, asc, desc, 0, max(a for a, _ in hmtx), min(l for _, l in hmtx), 0, box[2], 1, 0, 0, 0, 0, 0, 0, 0, ng)
    maxp = struct.pack('>IHHHHHHHHHHHHHH', 0x10000, ng, mx[0], mx[1], 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0)
    os2 = struct.pack('>HhHHHhhhhhhhhhhh', 4, 500, 700 if bold else 400, 5, 0, 650, 600, 0, 75, 650, 600, 0, 350, 50, 260, 0) + b'\0' * 10 + struct.pack('>IIII', 3, 0, 0, 0) + b'BNCL' + struct.pack('>HHHhhhHHIIhhHHH', 0x20 if bold else 0x40, 32, 0x2713, 760, -240, 200, asc, -desc, 1, 0, f.xh, CAP, 0, 32, 2)
    names = {0: 'Drawn in code for the game Bonnie and Clyde', 1: f.name, 2: f.sub, 3: f.name + ' ' + f.sub + ' 1.0', 4: f.name + ' ' + f.sub, 5: 'Version 1.0', 6: (f.name + '-' + f.sub).replace(' ', '')}
    recs, strs = b'', b''
    for i, t in names.items():
        b = t.encode('utf-16-be'); recs += struct.pack('>HHHHHH', 3, 1, 0x409, i, len(b), len(strs)); strs += b
    name = struct.pack('>HHH', 0, len(names), 6 + len(recs)) + recs + strs
    post = struct.pack('>IIhhIIIII', 0x30000, 0, -120, 50, 0, 0, 0, 0, 0)
    idx = {c: i for i, c in enumerate(order) if c}
    pairs = sorted((idx[a], idx[b], v) for (a, b), v in kerning(f).items() if a in idx and b in idx)
    np_ = len(pairs); ksr = 2 ** int(math.log2(np_)) * 6
    kern = struct.pack('>HH', 0, 1) + struct.pack('>HHH', 0, 14 + 6 * np_, 1) + struct.pack('>HHHH', np_, ksr, int(math.log2(np_)), np_ * 6 - ksr) + b''.join(struct.pack('>HHh', *p) for p in pairs)
    tables = {b'OS/2': os2, b'cmap': cmap, b'glyf': glyf, b'head': head, b'hhea': hhea, b'hmtx': b''.join(struct.pack('>Hh', *m) for m in hmtx), b'kern': kern, b'loca': b''.join(struct.pack('>I', o) for o in loca), b'maxp': maxp, b'name': name, b'post': post}
    n = len(tables); sr = 2 ** int(math.log2(n)) * 16
    def csum(b): b += b'\0' * (-len(b) % 4); return sum(struct.unpack('>%dI' % (len(b) // 4), b)) & 0xFFFFFFFF
    off = 12 + 16 * n; dirs, body, headoff = b'', b'', 0
    for t in sorted(tables):
        b = tables[t]
        if t == b'head': headoff = off + len(body)
        dirs += t + struct.pack('>III', csum(b), off + len(body), len(b)); body += b + b'\0' * (-len(b) % 4)
    font = struct.pack('>IHHHH', 0x10000, n, sr, int(math.log2(n)), n * 16 - sr) + dirs + body
    adj = (0xB1B0AFBA - csum(font)) & 0xFFFFFFFF
    font = font[:headoff + 8] + struct.pack('>I', adj) + font[headoff + 12:]
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'wb').write(font); print(os.path.basename(path), ng, 'glyphs', len(font) // 1024, 'KB')


if __name__ == '__main__':
    write_ttf(build(Face('BC Text', 'Regular', 94, 54, 48, 42, .93, 2.2, side=37)), os.path.join(OUT, 'BCText.ttf'))
    write_ttf(build(Face('BC Text', 'Bold', 132, 72, 46, 54, 1.0, 2.25, side=32)), os.path.join(OUT, 'BCTextBold.ttf'))
    write_ttf(build(Face('BC Head', 'Regular', 134, 112, 0, 0, .66, 3.6, xh=530, side=30)), os.path.join(OUT, 'BCHead.ttf'))
