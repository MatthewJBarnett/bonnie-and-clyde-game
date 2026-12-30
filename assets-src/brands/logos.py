"""A drawn mark for every brand: python3 assets-src/brands/logos.py [--sheet out.jpg [ids ...]] [--size 512]
Writes SourceArt/brands/logos/: T_logos_<n>_BC.png (clean colour, transparent), T_logos_<n>_mono.png (one ink, white = ink), T_logos_enamel_<n>_BC.png and
T_logos_worn_<n>_BC.png (aged), logos.json (cell, uv, inks, ratio). Pictures: logos_marks_*.py. Letters: logos_type.py. Nothing here reads a font."""
import sys, os, math, json, re, zlib
import numpy as np
from PIL import Image
import logos_draw as D
from logos_draw import Board, A
import logos_pics, logos_marks_a, logos_marks_b, logos_marks_c
S = 512
D.PICS.update(logos_pics.PICS); MARKS = {}
for m in (logos_marks_a, logos_marks_b, logos_marks_c):
    for l in m.MARKS.strip().split('\n'):
        i, lay, names, pic = [x.strip() for x in l.split(' | ', 3)]
        D.PICS[i] = pic
        if lay != 'none': MARKS[i] = (lay, [x.strip() for x in names.split(' / ')], pic)
SECOND = dict(gothic='condensed', condensed='latin', egyptian='gothic', tuscan='condensed', roman='thin', script='gothic', spencerian='roman', deco='thin', blackletter='latin', stencil='stencil', showcard='gothic', typewriter='typewriter', rope='egyptian', chalk='chalk', hand='hand', latin='gothic', block='condensed')
CASED = ('script', 'spencerian', 'blackletter')
def cased(t, st):
    """Script and blackletter need small letters; other styles set capitals."""
    if st in CASED and t.upper() == t and len(t) > 2: return ' '.join(w if w in ('&',) or (len(w) < 3 and '.' in w) else w[:1] + w[1:].lower() for w in t.split())
    return t if st in CASED else t.upper()
def ell(cx, cy, rx, ry, n=96, a0=0, a1=360): t = np.radians(np.linspace(a0, a1, n)); return np.c_[cx + rx * np.cos(t), cy + ry * np.sin(t)]
def rr(x, y, w, h, r=0):
    if not r: return A([[x, y], [x + w, y], [x + w, y + h], [x, y + h], [x, y]], float)
    return np.concatenate([ell(cx, cy, r, r, 10, a, a + 90) for cx, cy, a in ((x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180), (x + w - r, y + r, 270))] + [A([[x + w, y + h - r]])])
def scal(P, k, c=None): c = P.mean(0) if c is None else A(c); return c + (P - c) * k
def smooth(pts): return D.T.spline(pts, True, 12)
class Mark:
    def __init__(s, bid, look, size=512):
        s.lay, s.names, s.src = MARKS[bid]; s.inv = s.lay[0] == '~'; s.lay = s.lay.lstrip('~'); s.look = look; s.st = look['lettering']; s.b = Board(512, 512, max(2, round(3 * size / 512))); s.sw = {0: 1, 1: 0} if s.inv else {}; q = D.inks(look['colors']); s.pale = (D.lum(q[0]) > D.lum(q[1])) != s.inv; s.b.pale = s.pale; s.names = [cased(n, s.st if i == 0 else SECOND[s.st]) for i, n in enumerate(s.names)]; getattr(s, 'L_' + s.lay)()
    def i(s, k): return s.sw.get(k, k)
    def P(s, P, k): s.b.poly(P, s.i(k))
    def R(s, P, w, k): s.b.stroke(np.r_[P, P[:1]] if not np.allclose(P[0], P[-1]) else P, w, s.i(k), closed=True)
    def pic(s, x, y, sz, swap=None, src=None): z = sz / 100; sw = dict(s.sw); sw.update({a: s.i(b) for a, b in (swap or {}).items()}); s.b.pic(src or s.src, A([[z, 0, x - sz / 2], [0, z, y - sz / 2.]]), sw)
    def t(s, n, x, y, w, h, k=1, st=None, **kw):
        if n >= len(s.names): return
        st = st or (s.st if n == 0 else SECOND[s.st]); sh = kw.pop('shade', None); sh = None if s.pale and sh == 3 else sh; s.b.line(cased(s.names[n], st), st, x, y, w, h, s.i(k), shade=None if sh is None else s.i(sh), **kw)
    def stack(s, x, y, w, h, k=1, shade=None, k2=None, main=.62):
        """All lines in one box, the first the largest."""
        n = len(s.names)
        if n == 1:
            q = s.names[0].split()
            if len(s.names[0]) > 13 and w / h < 3.2 and len(q) > 1:  # two lines read better than one squeezed line
                c = min(range(1, len(q)), key=lambda c: abs(len(' '.join(q[:c])) - len(' '.join(q[c:])))); keep = s.names; s.names = [' '.join(q[:c])]; s.t(0, x, y, w, h * .46, k, shade=shade); s.names = [' '.join(q[c:])]; s.t(0, x, y + h * .54, w, h * .46, k, shade=shade); s.names = keep; return
            return s.t(0, x, y + h * .06, w, h * .88, k, shade=shade)
        a = h * main; g = h * .11; s.t(0, x, y, w, a, k, shade=shade); r = (h - a) / (n - 1); [s.t(i, x + w * .06, y + a + g + (i - 1) * r, w * .88, r - g, k2 if k2 is not None else k) for i in range(1, n)]
    # ---- layouts, 512 x 512
    def L_none(s): pass
    def L_plate(s): P = rr(20, 50, 472, 412, 26); s.P(P, 0); s.R(rr(32, 62, 448, 388, 17), 6, 1); s.pic(256, 194, 256); s.stack(56, 332, 400, 100)
    def L_sign(s): s.P(rr(8, 88, 496, 336), 0); s.R(rr(18, 98, 476, 316), 5, 2); s.R(rr(18, 98, 476, 316), 0, 2); s.pic(256, 210, 196); s.stack(44, 318, 424, 80)
    def L_shingle(s): s.P(A([[60, 80], [452, 80], [452, 400], [256, 480], [60, 400]]), 0); s.R(A([[76, 96], [436, 96], [436, 390], [256, 463], [76, 390]]), 6, 1); s.pic(256, 184, 146); s.stack(94, 276, 324, 108); [s.P(ell(x, 94, 7, 7), 9) for x in (110, 402)]
    def L_oval(s): s.P(ell(256, 256, 250, 200), 0); s.R(ell(256, 256, 238, 188), 7, 1); s.R(ell(256, 256, 226, 176), 2.5, 2); s.pic(256, 182, 214); s.stack(84, 296, 344, 100) if len(s.names) > 1 else s.t(0, 88, 300, 336, 88)
    def L_cameo(s): s.P(ell(256, 256, 206, 250), 0); s.R(ell(256, 256, 194, 238), 5, 1); s.R(ell(256, 256, 183, 227), 9, 2); s.pic(256, 194, 252); s.stack(112, 332, 288, 88)
    def ring(s, r, w): s.P(ell(256, 256, r, r), 1); s.P(ell(256, 256, r - w, r - w), 0)
    def L_roundel(s):
        s.ring(250, 72); s.R(ell(256, 256, 240, 240), 3, 0); s.R(ell(256, 256, 182, 182), 3, 0); s.pic(256, 256, 262); a, b = s.names[0], s.names[1] if len(s.names) > 1 else None; f = lambda t: min(168, 22 + 9.4 * len(t))
        s.b.arc(a, s.st if s.st not in CASED else 'latin', 256, 256, 193, 36, -90, f(a), s.i(0)); b and s.b.arc(b, SECOND[s.st], 256, 256, 196, 29, 90, f(b), s.i(0), inside=True); [s.P(ell(256 + q * 212, 256, 7, 7), 0) for q in (-1, 1)]
    def L_circlet(s): s.P(ell(256, 256, 250, 250), 0); s.R(ell(256, 256, 238, 238), 9, 1); s.pic(256, 202, 270); t = len(s.names) > 1; s.b.line(s.names[0], s.st, 84, 344, 344, 54 if t else 66, s.i(1), curve=-16 if s.st not in CASED else None); t and s.b.line(s.names[1], SECOND[s.st], 160, 422, 192, 26, s.i(1))
    def L_disc(s): s.P(ell(256, 256, 250, 250), 1); s.P(ell(256, 256, 238, 238), 0); s.pic(256, 172, 250); s.stack(70, 298, 372, 106); s.R(ell(256, 256, 226, 226), 2.5, 2)
    def L_globe(s): s.P(ell(256, 256, 250, 250), 1); s.P(ell(256, 256, 234, 234), 0); s.b.arc(s.names[0], s.st, 256, 256, 170, 48, -90, 150, s.i(1)); s.pic(256, 262, 226); s.P(ell(256, 256, 234, 234, 60, 38, 142), 1); s.b.line(s.names[1], SECOND[s.st], 130, 412, 252, 36, s.i(0))
    def L_cap(s): t = np.linspace(0, 2 * np.pi, 241); r = 240 + 11 * np.cos(t * 21); s.P(np.c_[256 + r * np.cos(t), 256 + r * np.sin(t)], 1); s.P(ell(256, 256, 212, 212), 0); s.R(ell(256, 256, 200, 200), 3, 2); s.pic(256, 182, 228); s.stack(94, 306, 324, 96)
    def L_burst(s): t = np.linspace(0, 2 * np.pi, 73); r = np.where(np.arange(73) % 2, 252, 214); s.P(np.c_[256 + r * np.cos(t), 256 + r * np.sin(t)], 2); s.P(ell(256, 256, 212, 212), 0); s.R(ell(256, 256, 203, 203), 4, 1); s.pic(256, 182, 220); (s.t(0, 88, 298, 336, 60), s.t(1, 124, 366, 264, 32))
    def L_sunburst(s): t = np.linspace(0, 2 * np.pi, 97); r = np.where(np.arange(97) % 4 < 2, 252, 206); s.P(np.c_[256 + r * np.cos(t), 256 + r * np.sin(t)], 2); s.P(ell(256, 256, 206, 206), 0); s.pic(256, 196, 250); s.P(rr(18, 344, 476, 92), 1); s.stack(36, 354, 440, 72, 0)
    def L_shield(s): P = smooth([[40, 40], [150, 62], [256, 30], [362, 62], [472, 40], [462, 190], [446, 330], [356, 432], [256, 496], [156, 432], [66, 330], [50, 190]]); s.P(P, 1); Q = scal(P, .945, [256, 250]); s.P(Q, 0); s.R(scal(P, .90, [256, 250]), 3, 2); s.pic(256, 172, 226); s.t(0, 98, 292, 316, 60); s.t(1, 142, 366, 228, 32)
    def L_crest(s): P = A([[56, 24], [456, 24], [456, 300], [400, 380], [256, 440], [112, 380], [56, 300]]); s.P(P, 1); s.P(scal(P, .955, [256, 220]), 0); s.pic(256, 182, 256); s.b.poly(A([[4, 350], [508, 350], [480, 396], [508, 442], [4, 442], [32, 396]]), s.i(2)); s.P(rr(44, 330, 424, 96), 1); s.stack(60, 340, 392, 76, 0)
    def L_medal(s): s.P(ell(256, 210, 206, 206), 1); s.P(ell(256, 210, 194, 194), 0); s.R(ell(256, 210, 184, 184), 3, 2); s.pic(256, 192, 256); s.P(A([[6, 372], [90, 372], [90, 470], [6, 470], [34, 421]]), 2); s.P(A([[506, 372], [422, 372], [422, 470], [506, 470], [478, 421]]), 2); s.P(rr(48, 346, 416, 108), 1); s.stack(66, 358, 380, 84, 0)
    def L_label(s):
        P = rr(14, 40, 484, 432); s.P(P, 0); s.R(rr(24, 50, 464, 412), 7, 1); s.R(rr(38, 64, 436, 384), 2.5, 2); s.pic(256, 190, 244)
        for cx, cy in ((56, 82), (456, 82), (56, 430), (456, 430)): s.R(ell(cx, cy, 13, 13), 4, 2); s.P(ell(cx, cy, 5, 5), 1); dx, dy = np.sign(256 - cx), np.sign(256 - cy); [s.b.stroke(D.T.spline(q), A(np.linspace(5, 1.5, len(D.T.spline(q)))), s.i(2)) for q in ([[cx + 14 * dx, cy], [cx + 36 * dx, cy - 8 * dy], [cx + 52 * dx, cy + 4 * dy], [cx + 42 * dx, cy + 9 * dy]], [[cx, cy + 14 * dy], [cx - 8 * dx, cy + 36 * dy], [cx + 4 * dx, cy + 52 * dy], [cx + 9 * dx, cy + 42 * dy]])]
        s.stack(78, 320, 356, 106, shade=3)
    def L_bill(s): s.P(rr(66, 8, 380, 496), 0); s.R(rr(76, 18, 360, 476), 8, 1); s.R(rr(88, 30, 336, 452), 2.5, 2); s.t(0, 102, 48, 308, 66, shade=3); s.P(rr(102, 128, 308, 5), 2); s.pic(256, 266, 230); s.P(rr(88, 398, 336, 76), 1); s.t(1, 104, 414, 304, 44, 0)
    def L_poster(s): s.P(rr(70, 8, 372, 496), 0); s.R(rr(80, 18, 352, 476), 4, 1); s.stack(96, 38, 320, 104); s.pic(256, 312, 310)
    def L_strip(s): s.P(rr(16, 56, 480, 400), 1); s.P(rr(26, 160, 460, 286), 0); s.t(0, 40, 72, 432, 72, 0); s.pic(256, 276, 220); s.t(1, 60, 398, 392, 38)
    def L_banner(s): s.P(ell(256, 200, 200, 190), 0); s.R(ell(256, 200, 189, 179), 5, 1); s.pic(256, 178, 250); s.b.poly(A([[2, 330], [90, 330], [90, 450], [2, 450], [34, 390]]), s.i(3)); s.b.poly(A([[510, 330], [422, 330], [422, 450], [510, 450], [478, 390]]), s.i(3)); s.P(rr(44, 300, 424, 124), 1); s.R(rr(52, 308, 408, 108), 3, 0); s.stack(66, 318, 380, 88, 0)
    def L_arch(s): P = np.r_[ell(256, 230, 226, 206, 60, 180, 360), [[482, 480], [30, 480], [30, 230]]]; s.P(P, 0); s.R(scal(P, .955, [256, 262]), 7, 1); s.b.arc(s.names[0], s.st, 256, 238, 152, 50, -90, 148, s.i(1), ry=138) if len(s.names[0]) < 22 and s.st not in CASED else s.t(0, 90, 88, 332, 50); s.pic(256, 268, 236); s.P(rr(52, 396, 408, 58), 1); s.t(1, 70, 408, 372, 34, 0)
    def L_deco(s): P = A([[96, 20], [416, 20], [416, 48], [452, 48], [452, 84], [484, 84], [484, 492], [28, 492], [28, 84], [60, 84], [60, 48], [96, 48]]); s.P(P, 0); s.R(scal(P, .955, [256, 256]), 6, 1); s.pic(256, 196, 248); [s.P(rr(52, y, 408, 4), 2) for y in (332, 340)]; s.stack(62, 358, 388, 96)
    def L_hex(s): P = ell(256, 256, 252, 252, 7, 0, 360); s.P(P, 1); s.P(scal(P[:-1], .945), 0); s.pic(256, 190, 214); s.t(0, 84, 308, 344, 66); s.t(1, 130, 388, 252, 34)
    def L_octagon(s): P = ell(256, 256, 262, 262, 9, 22.5, 382.5); s.P(P, 0); s.R(scal(P[:-1], .93), 10, 1); s.pic(256, 184, 216); s.stack(74, 306, 364, 100)
    def L_diamond(s): P = A([[256, 4], [508, 256], [256, 508], [4, 256.]]); s.P(P, 1); s.P(scal(P, .945), 0); s.pic(256, 160, 176); s.P(rr(20, 262, 472, 98), 1); s.stack(48, 274, 416, 74, 0)
    def L_triangle(s): P = A([[256, 6], [508, 430], [4, 430.]]); s.P(P, 1); s.P(scal(P, .93), 0); s.pic(256, 214, 190); s.stack(72, 326, 368, 78)
    def L_star5(s): t = np.radians(-90 + np.arange(11) * 36); r = np.where(np.arange(11) % 2, 150, 262); s.P(np.c_[256 + r * np.cos(t), 268 + r * np.sin(t)], 2); s.P(ell(256, 236, 150, 150), 0); s.pic(256, 230, 216); s.P(rr(20, 360, 472, 100), 1); s.stack(38, 371, 436, 78, 0)
    def L_star6(s): t = np.radians(-90 + np.arange(13) * 30); r = np.where(np.arange(13) % 2, 176, 254); s.P(np.c_[256 + r * np.cos(t), 250 + r * np.sin(t)], 1); s.P(ell(256, 236, 166, 166), 0); s.pic(256, 222, 220); s.P(rr(14, 366, 484, 92), 2); s.stack(34, 378, 444, 68, 0)
    def L_badge(s): t = np.linspace(0, 2 * np.pi, 13)[:-1] - np.pi / 2; s.P(smooth(np.c_[256 + np.where(np.arange(12) % 2, 212, 250) * np.cos(t), 256 + np.where(np.arange(12) % 2, 212, 250) * np.sin(t)]), 1); s.P(ell(256, 256, 206, 206), 0); s.pic(256, 192, 222); s.stack(88, 310, 336, 88)
    def L_sash(s): s.P(rr(26, 26, 460, 460, 60), 0); s.R(rr(38, 38, 436, 436, 50), 7, 1); s.pic(256, 176, 226); s.b.poly(A([[4, 356], [508, 296], [508, 396], [4, 456]]), s.i(1)); s.b.line(cased(s.names[0], s.st), s.st, 40, 346, 432, 58, s.i(0), warp=lambda u: (60 * u - 30, 1)); s.t(1, 90, 440, 332, 24, 2)
    def L_swoosh(s): s.P(rr(6, 66, 500, 380, 70), 0); s.pic(256, 178, 208); s.t(0, 34, 268, 444, 100, shade=3); Q = D.T.spline([[70, 404], [200, 386], [340, 390], [470, 366], [440, 402], [330, 416], [190, 414]], True); s.P(Q, 2); w = D.inks(s.look['colors']); s.t(1, 150, 388, 240, 25, 1 if abs(D.lum(w[1]) - D.lum(w[2])) > 70 else 0) if len(s.names) > 1 else None
    def L_lens(s): P = np.r_[ell(256, 420, 330, 330, 50, 221, 319), ell(256, 92, 330, 330, 50, 41, 139)]; s.P(P, 0); s.R(scal(P, .95, [256, 256]), 6, 1); s.pic(256, 196, 190); s.stack(104, 292, 304, 76 if len(s.names) > 1 else 74, shade=2 if len(s.names) < 2 else None)
    def L_drop(s):
        P = smooth([[256, 2], [300, 90], [400, 210], [440, 330], [380, 450], [256, 502], [132, 450], [72, 330], [112, 210], [212, 90]]); s.P(P, 1); s.P(scal(P, .945, [256, 290]), 0)
        if len(s.names) == 4: [s.b.line(c, 'gothic', 256 - w / 2, y, w, h, s.i(1), warp=(lambda u: (6 * np.sin(u * 5), 1))) for c, y, w, h in zip(s.names, (112, 196, 288, 392), (120, 150, 140, 110), (74, 82, 92, 74))]
        else: s.pic(256, 230, 210); s.stack(112, 336, 288, 92)
    def L_barrel(s): P = np.r_[D.T.spline([[86, 14], [40, 130], [26, 256], [40, 382], [86, 498]]), D.T.spline([[426, 498], [472, 382], [486, 256], [472, 130], [426, 14]])]; s.P(P, 0); s.R(scal(P, .96, [256, 256]), 6, 1); [s.b.stroke(D.T.spline([[x0, y], [256, y + 14], [512 - x0, y]]), 9, s.i(2)) for x0, y in ((66, 66), (66, 436))]; s.pic(256, 190, 200); s.stack(74, 318, 364, 92)
    def L_crate(s): s.P(rr(10, 60, 492, 392), 0); [s.P(rr(10, y, 492, 3), 3) for y in (188, 322)]; [s.P(ell(x, y, 5, 5), 3) for x in (28, 484) for y in (78, 172, 204, 306, 338, 434)]; s.pic(256, 190, 236); s.stack(50, 332, 412, 104)
    def L_jug(s): P = smooth([[210, 20], [302, 20], [300, 86], [420, 170], [452, 320], [430, 480], [256, 492], [82, 480], [60, 320], [92, 170], [212, 86]]); s.b.stroke(ell(372, 96, 62, 52, 40, -150, 100), 22, s.i(1)); s.P(P, 1); s.P(scal(P, .945, [256, 270]), 0); s.pic(256, 214, 200); s.stack(94, 324, 324, 104)
    def L_matchbox(s): s.P(rr(8, 96, 496, 320, 6), 0); s.R(rr(20, 108, 472, 296), 5, 1); s.P(rr(8, 392, 496, 24), 2); s.pic(140, 250, 206); s.stack(270, 160, 212, 170)
    def L_matchbook(s): s.P(rr(96, 6, 320, 500, 8), 0); s.P(rr(96, 430, 320, 76), 1); s.P(rr(96, 452, 320, 10), 2); s.pic(256, 178, 250); s.stack(116, 326, 280, 88); s.P(ell(256, 484, 5, 5), 0)
    def L_split(s): s.P(rr(20, 40, 472, 432, 10), 0); s.P(rr(20, 316, 472, 146), 1); s.P(rr(20, 306, 472, 6), 2); s.pic(256, 174, 232); s.stack(44, 338, 424, 106, 0)
    def L_stone(s): s.P(rr(20, 40, 472, 440), 0); s.pic(256, 176, 250); s.stack(44, 344, 424, 100, shade=3)
    def L_fish(s): P = D.T.spline([[8, 250], [90, 130], [240, 70], [380, 110], [440, 200], [500, 120], [494, 256], [500, 392], [440, 312], [380, 402], [240, 442], [90, 382]], True); s.P(P, 1); s.P(scal(P, .945, [256, 256]), 0); s.pic(236, 190, 180); s.stack(84, 294, 320, 82)
    def L_ticket(s): s.P(rr(8, 100, 496, 312), 0); [s.P(ell(x, 256, 26, 26), 9) for x in (8, 504)]; s.R(rr(42, 112, 428, 288), 4, 1); s.pic(140, 256, 210); s.stack(222, 184, 232, 144)
    def L_halfsun(s): P = np.r_[ell(256, 300, 246, 270, 60, 180, 360), [[502, 480], [10, 480]]]; s.P(P, 0); s.R(scal(P, .955, [256, 280]), 6, 1); s.pic(256, 206, 270); s.stack(52, 356, 408, 100)
    def L_tag(s): P = A([[120, 12], [392, 12], [452, 96], [452, 500], [60, 500], [60, 96]]); s.P(P, 0); s.R(scal(P, .945, [256, 262]), 6, 1); s.P(ell(256, 44, 13, 13), 9); s.R(ell(256, 44, 17, 17), 5, 2); s.pic(256, 214, 270); s.stack(92, 368, 328, 96)
    def L_wings(s):
        for q in (-1, 1): [s.b.stroke(D.T.spline([[256 + q * 90, 150 + 22 * i], [256 + q * (175 - 6 * i), 120 + 26 * i], [256 + q * (250 - 26 * i), 104 + 32 * i]]), A(np.linspace(20, 9, 19)), s.i(1 if i % 2 else 2)) for i in range(5)]
        s.P(ell(256, 200, 152, 152), 1); s.P(ell(256, 200, 141, 141), 0); s.pic(256, 200, 208); s.P(rr(18, 356, 476, 112, 14), 1); s.stack(40, 372, 432, 80, 0)
    def L_rings(s): s.P(rr(10, 60, 492, 392, 190), 0); s.R(rr(22, 72, 468, 368, 180), 7, 1); s.pic(256, 196, 236); s.stack(94, 330, 324, 76)
    def L_bus(s): s.P(rr(6, 100, 500, 312, 40), 0); s.R(rr(18, 112, 476, 288, 32), 7, 1); s.pic(256, 196, 270); s.stack(50, 296, 412, 86)
    def L_comet(s): s.P(ell(256, 256, 250, 190), 0); s.R(ell(256, 256, 238, 178), 5, 1); s.pic(256, 184, 226); s.stack(76, 294, 360, 92)
    def L_hook(s): s.P(rr(30, 20, 452, 472, 100), 0); s.R(rr(43, 33, 426, 446, 88), 8, 2); s.pic(256, 190, 250); s.stack(72, 340, 368, 96)
    def L_frame(s):
        s.P(rr(20, 40, 472, 432), 0); s.R(rr(34, 54, 444, 404), 9, 1); s.R(rr(50, 70, 412, 372), 3, 2)
        if s.names[0] != '.': s.pic(256, 200, 220); s.stack(74, 346, 364, 76)
    def L_pennant(s): P = A([[6, 70], [506, 256], [6, 442.]]); s.P(P, 0); s.P(A([[6, 70], [40, 83], [40, 429], [6, 442]]), 1); s.pic(120, 256, 140); s.b.line(s.names[0], s.st, 186, 204 if len(s.names) < 2 else 186, 262, 104 if len(s.names) < 2 else 78, s.i(1), warp=lambda u: (-u * 22 * 0 - 0, 1.12 - .5 * u)) ; s.t(1, 186, 284, 150, 34)
    def L_heart(s): P = smooth([[256, 100], [330, 26], [440, 34], [498, 130], [470, 260], [370, 390], [256, 500], [142, 390], [42, 260], [14, 130], [72, 34], [182, 26]]); s.P(P, 1); s.P(scal(P, .94, [256, 230]), 0); s.pic(256, 184, 220); s.t(0, 116, 276, 280, 88); s.t(1, 176, 376, 160, 24)
    def L_eye(s): P = np.r_[ell(256, 470, 340, 370, 50, 222, 318), ell(256, 42, 340, 370, 50, 42, 138)]; s.P(P, 0); s.R(scal(P, .955, [256, 256]), 7, 1); s.pic(256, 190, 200); s.t(0, 96, 298, 320, 46); s.t(1, 146, 350, 220, 24)
    def L_curtain(s):
        s.P(rr(20, 30, 472, 452), 1); s.P(rr(96, 78, 320, 270), 0); s.pic(256, 214, 262); s.P(rr(20, 352, 472, 130), 1)
        for q in (-1, 1): s.P(A([[256 + q * 236, 30], [256 + q * 150, 30], [256 + q * 164, 180], [256 + q * 205, 260], [256 + q * 190, 352], [256 + q * 236, 352]]), 2); [s.b.stroke(A([[256 + q * x, 30], [256 + q * (x + 8), 180], [256 + q * 222, 260], [256 + q * (x + 14), 350]]), 3, s.i(0)) for x in (176, 202)]
        s.stack(50, 372, 412, 92, 0)
    def L_awning(s):
        s.P(rr(26, 96, 460, 386), 0); s.R(rr(36, 106, 440, 366), 4, 1)
        for i in range(8): x = 14 + i * 60.5; s.P(np.r_[[[x + 10, 24], [x + 70.5 - 10 if i == 7 else x + 60.5, 24], [x + 60.5, 100]], ell(x + 30, 100, 30.2, 26, 20, 0, 180), [[x, 100]]], 1 if i % 2 else 2)
        s.pic(256, 236, 210); s.stack(56, 358, 400, 92)
    def L_tail(s): s.P(rr(10, 80, 492, 352, 40), 0); s.R(rr(22, 92, 468, 328, 32), 6, 1); s.pic(256, 210, 230); s.stack(60, 334, 392, 62)
def mark(bid, brand, size=512): return Mark(bid, brand['look'], size)
def brands(): return {b['id']: b for b in D.data() if b['record'] == 'brand'}
def pal(brand): return D.inks(brand['look']['colors'])
def main():
    a = sys.argv[1:]; B = brands(); size = int(a[a.index('--size') + 1]) if '--size' in a else 512
    miss = [i for i in B if i not in MARKS]; extra = [i for i in MARKS if i not in B]
    if miss or extra: print('without a mark:', miss, 'unknown:', extra)
    if '--sheet' in a:
        k = a.index('--sheet'); ids = [x for x in a[k + 2:] if x in MARKS] or list(MARKS)
        if len(a) > k + 2 and '-' in a[k + 2]: p, q = a[k + 2].split('-'); ids = list(MARKS)[int(p):int(q)]
        cell = 300 if len(ids) <= 48 else 150; cols = 8 if len(ids) <= 48 else 18; D.sheet([mark(i, B[i]).b.color(pal(B[i])) for i in ids], cols, (cell, cell)).save(a[k + 1], quality=88); return
    out = D.OUT + '/logos'; os.makedirs(out, exist_ok=True); per = 8; N = per * per; ids = [i for i in MARKS if i in B]; idx = {}; pages = (len(ids) + N - 1) // N
    for p in range(pages):
        C, E, W = [Image.new('RGBA', (per * size, per * size)) for _ in range(3)]; M = Image.new('L', (per * size, per * size))
        for j, i in enumerate(ids[p * N:(p + 1) * N]):
            m = mark(i, B[i], size); im = m.b.color(pal(B[i])).resize((size, size), Image.LANCZOS); x, y = j % per * size, j // per * size; C.paste(im, (x, y)); M.paste(m.b.mono(D.lum(pal(B[i])[0]) < D.lum(pal(B[i])[1])).resize((size, size), Image.LANCZOS), (x, y)); a_ = np.asarray(im); sd = zlib.crc32(i.encode()) % 99991; al = a_[..., 3]
            e, iron, hole = D.chips(a_[..., :3], al, sd, .25 + sd % 7 / 9, 3 if sd % 5 == 0 else 0); E.paste(Image.fromarray(np.dstack([e, np.where(hole, 0, al)]).astype('uint8')), (x, y)); f, ch = D.fade(a_[..., :3], sd, .4 + sd % 5 / 9); W.paste(Image.fromarray(np.dstack([f, al * (1 - .55 * ch)]).astype('uint8')), (x, y))
            idx[i] = dict(page=p, uv=[j % per / per, j // per / per, 1 / per, 1 / per], layout=m.lay, colors=['#%02x%02x%02x' % tuple(int(v) for v in c) for c in pal(B[i])])
        C.save(f'{out}/T_logos_{p}_BC.png', compress_level=6); M.save(f'{out}/T_logos_{p}_mono.png'); E.save(f'{out}/T_logos_enamel_{p}_BC.png', compress_level=6); W.save(f'{out}/T_logos_worn_{p}_BC.png', compress_level=6); print('page', p, flush=True)
    json.dump(dict(note='uv = left, top, width, height, from the top left. Pages: T_logos_<page>_BC clean, _mono one ink, T_logos_enamel_<page>_BC chipped iron, T_logos_worn_<page>_BC sun and flaking', cell=size, logos=idx), open(out + '/logos.json', 'w'), indent=0)
if __name__ == '__main__': main()
