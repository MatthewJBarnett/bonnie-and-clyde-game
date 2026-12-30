"""Large lineside and country structures: windmill, water towers, derrick, pump jack, headframe, elevator, bridges, biplane, hangar, prison."""
from parts import *
from line import *
import line
define('oldwood', tex.timber, wood=(.36, .315, .26), dust=.3, seed=301, S=1.4, strength=1.3)
define('oilwood', tex.timber, wood=(.21, .165, .12), dust=.35, seed=303, S=1.4, strength=1.3)
define('galv', tex.steel, color=(.55, .56, .55), rust=.10, dust=.35, rough=.42, metal=.7, seed=305, S=1.6)
define('corr', tex.corrugated, k=16, S=1.216, seed=307, rust=.32)
define('corr_flat', tex.steel, color=(.50, .51, .50), rust=.22, dust=.4, rough=.5, metal=.5, seed=309)
define('steelgrey', tex.steel, color=(.36, .37, .36), rust=.24, dust=.45, rough=.6, seed=311, S=2.)
define('bridgepaint', tex.steel, color=(.24, .27, .24), rust=.26, dust=.45, rough=.62, seed=313, S=2.)
define('tanksilver', tex.steel, color=(.62, .62, .59), rust=.16, dust=.4, rough=.5, seed=315, S=2.4)
define('stave', tex.boards, k=8, S=1.2, wood=(.34, .285, .22), dust=.35, seed=317, gap=.004)
define('fabric_y', tex.cloth, color=(.78, .56, .16), seed=319, S=1.2, weave=160, rough=.55)
define('fabric_b', tex.cloth, color=(.13, .20, .30), seed=321, S=1.2, weave=160, rough=.55)
define('rubber', tex.steel, color=(.10, .10, .10), rust=0, dust=.7, rough=.85, seed=323)
define('leather', tex.steel, color=(.30, .18, .10), rust=0, dust=.3, rough=.6, seed=141)
define('brick', tex.concrete, tone=(.45, .25, .18), lines=0.0001, seed=325)
T = lambda b, p, q, w, h=None, m='oldwood', **k: b.mat(m).beam(p, q, w, h, **k)
def corr_wall(b, o, u, L, H, t=.02, holes=(), pitch=.076, amp=.009, mat_='corr_flat', inner=True):
    """Real corrugated sheet, ridges vertical, skipping holes (u0,z0,u1,z1); outer face looks along u x Z."""
    u = V(u).normalized(); n = u.cross(Z); o = V(o); b.mat(mat_); E = sorted({0, L} | {h[0] for h in holes} | {h[2] for h in holes})
    for a, c in zip(E, E[1:]):
        if c - a < .01: continue
        cuts = sorted((h[1], h[3]) for h in holes if h[0] < (a + c) / 2 < h[2]); z = 0; seg = []
        for z0, z1 in cuts: seg.append((z, z0)); z = z1
        seg.append((z, H)); sheets = max(1, round((c - a) / .66))
        for z0, z1 in seg:
            if z1 - z0 < .02: continue
            for s in range(sheets):
                x0, x1 = a + (c - a) * s / sheets, a + (c - a) * (s + 1) / sheets + (.03 if s < sheets - 1 else 0); off = b.r.uniform(0, .006) + (.003 if s % 2 else 0); rows = max(1, round((z1 - z0) / 2.4)); nu = max(4, int((x1 - x0) / pitch * 6))
                for r in range(rows):
                    za, zb = z0 + (z1 - z0) * r / rows, z0 + (z1 - z0) * (r + 1) / rows + (.05 if r < rows - 1 else 0); d = off + .004 * (r % 2 == 0); tl = b.r.uniform(-.004, .004); fn = lambda p, q: o + u * (x0 + (x1 - x0) * p) + Z * (za + (zb - za) * q + tl * (p - .5)) + n * (d + amp * math.cos((x0 + (x1 - x0) * p) / pitch * 2 * pi) + (.004 * (1 - q)))
                    b.grid(fn, nu, 1, wu=x1 - x0, wv=zb - za, two=inner)
                    for zz in (za + .04, zb - .06): [b.rivet(o + u * (x0 + pitch * k) + Z * zz + n * (d + amp + .001), n, .009) for k in range(1, int((x1 - x0) / pitch), 3)]
def corr_roof(b, p, eave, up, L, W, **k):
    """Sheets on a slope: p corner, eave direction, up-slope direction."""
    e, w = V(eave).normalized(), V(up).normalized(); n = e.cross(w); p = V(p); sh = max(1, round(L / .66)); rows = max(1, round(W / 2.4)); b.mat(k.get('m', 'corr_flat'))
    for s in range(sh):
        for r in range(rows):
            x0, x1 = L * s / sh, L * (s + 1) / sh + (.03 if s < sh - 1 else 0); y0, y1 = W * r / rows, W * (r + 1) / rows + (.06 if r < rows - 1 else 0); d = b.r.uniform(0, .006) + (.003 if s % 2 else 0); nu = int((x1 - x0) / .076 * 6)
            b.grid(lambda a, c: p + e * (x0 + (x1 - x0) * a) + w * (y0 + (y1 - y0) * c) + n * (d + .009 * math.cos((x0 + (x1 - x0) * a) / .076 * 2 * pi) + .005 * (1 - c)), nu, 1, wu=x1 - x0, wv=y1 - y0, two=True)
            for q in (y0 + .05, y1 - .08): [b.rivet(p + e * (x0 + .076 * i) + w * q + n * (d + .01), n, .009) for i in range(1, int((x1 - x0) / .076), 3)]
def lace(b, p, q, side, w, pitch=.3, m='bridgepaint', t=.008):
    """Two channels p-q spaced w along side, with lattice bars and batten plates: a built-up riveted member."""
    p, q, s = V(p), V(q), V(side).normalized(); L = (q - p).length; d = (q - p) / L; n = d.cross(s); b.mat(m); f = .22
    for k in (-1, 1): b.beam(p + s * k * w / 2, q + s * k * w / 2, .075, f, 'C', up=n) if k < 0 else b.beam(q + s * k * w / 2, p + s * k * w / 2, .075, f, 'C', up=n)
    N = max(2, round((L - .8) / pitch))
    for g in (-1, 1):
        o = n * g * (f / 2 + .004)
        for e in (.2, L - .2): b.beam(p + d * (e - .2) + o, p + d * (e + .2) + o, w + .06, t, up=n); [b.rivet(p + d * (e + a) + s * k * w * .42 + o * 1.03, n * g, .013) for a in (-.14, 0, .14) for k in (-1, 1)]
        for i in range(N): a, c = p + d * (.4 + (L - .8) * i / N), p + d * (.4 + (L - .8) * (i + 1) / N); k = 1 if i % 2 else -1; b.beam(a + s * k * w * .46 + o, c - s * k * w * .46 + o, .05, t, up=n); b.rivet(a + s * k * w * .45 + o * 1.03, n * g, .012)

def windmill(b):
    H = 10.2; B, Tq = 1.35, .20; leg = lambda sx, sy, z: V((sx * lerp(B, Tq, z / H), sy * lerp(B, Tq, z / H), z)); zs = [0, 1.9, 3.7, 5.4, 6.9, 8.2, 9.3, H]
    for sx in (-1, 1):
        for sy in (-1, 1): b.mat('galv').beam(leg(sx, sy, -.3), leg(sx, sy, H), .065, .065, 'L', up=(-sx, 0, 0), t=.007); b.mat('concrete').box(leg(sx, sy, 0) - Z * .1, (.4, .4, .3), ch=.04)
    c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; b.mat('galv')
    for i, z in enumerate(zs):
        for k in range(4):
            p, q = leg(*c[k], z), leg(*c[(k + 1) % 4], z)
            if i: b.beam(p, q, .045, .045, 'L', t=.005); [b.bolt(v, (v - V((0, 0, z))).normalized(), .012, .012) for v in (p,)]
            if i < len(zs) - 1: b.cyl(p, leg(*c[(k + 1) % 4], zs[i + 1]), .0055, seg=6); b.cyl(q, leg(*c[k], zs[i + 1]), .0055, seg=6)
    for i in range(29): z = .5 + i * .31; p, q = leg(-1, -1, z), leg(-1, 1, z); d = (q - p).normalized(); b.tube([p - X * .02 + d * .0, p - X * .02 + d * .01, p - X * .02 + d * min(.34, (q - p).length)], .008)
    zp = 8.75; [b.mat('oldwood').box((x, 0, zp), (.13, 1.25, .028), ch=.004) for x in [-.6 + i * .15 for i in range(9)] if abs(x) > .2] ; [b.mat('oldwood').box((0, y, zp), (.4, .13, .028), ch=.004) for y in (-.55, -.4, .4, .55)]
    b.mat('galv').cyl((0, 0, 0), (0, 0, H + .1), .012, seg=8); b.tube([(0, 0, .1), (0, 0, .9)], .035); b.mat('grey_iron').lathe([(.09, 0), (.09, .5), (.06, .55), (.06, .62), (.03, .66)], (0, 0, 0), Z, seg=16); b.tube([(0, 0, .42), (-.5, 0, .44), (-1.6, 0, .60), (-1.75, 0, .52)], .024)
    b.node('head', (0, 0, H)).mat('galv').lathe([(.10, -.02), (.10, .12), (.14, .14), (.14, .2), (.05, .22)], (0, 0, H), Z, seg=18); b.mat('grey_iron').box((0, -.05, H + .42), (.34, .62, .42), ch=.09); b.lathe([(.18, 0), (.20, .05), (.12, .14), (0, .16)], (0, -.05, H + .6), Z, seg=18)
    b.mat('galv'); b.beam((0, .2, H + .32), (.0, 1.9, H + .32), .05, .05); b.beam((0, .1, H + .1), (0, 1.5, H + .3), .03, .03); vt = [(1.25, -.10), (2.75, -.42), (2.95, .48), (1.25, .30)]; b.prism(vt, (.02, 0, H + .32), Y, Z, .004); [b.beam((.027, y, H + .32 - e), (.027, y, H + .32 + e * .9), .02, .008, up=X) for y, e in ((1.5, .16), (2.7, .42))]
    for s in (-1, 1): b.text('PRAIRIE KING', (.02 + s * .003, 2.07, H + .37), Y * s, Z, .13, key='redp', wide=.8); b.text('DALLAS', (.02 + s * .003, 2.1, H + .17), Y * s, Z, .10, key='redp')
    yc = -.62; zc = H + .42; b.node('wheel', (0, yc, zc)); R = 1.52; b.mat('grey_iron').lathe([(0, -.16), (.06, -.15), (.10, -.1), (.10, .22), (.05, .3), (0, .3)], (0, yc, zc), Y, seg=18); b.mat('galv')
    for i in range(18):
        t = 2 * pi * i / 18; d = V((math.cos(t), 0, math.sin(t))); u = V((-math.sin(t), 0, math.cos(t))); r0, r1 = .60, R; O = V((0, yc, zc))
        def f(p, q, d=d, u=u): r = lerp(r0, r1, q); w = lerp(.10, .235, q); a = lerp(-.62, -.42, q); x = (p - .5) * w * 1.6; c = .035 * (1 - (2 * p - 1) ** 2); return O + d * r + u * (x * math.cos(a)) + Y * (x * math.sin(a) - c)
        b.grid(f, 8, 6, wu=.35, wv=.9, two=True)
    for r, y in ((.80, yc + .05), (1.30, yc + .07)): b.lathe([(r - .003, -.014), (r + .003, -.014), (r + .003, .014), (r - .003, .014), (r - .003, -.014)], (0, y, zc), Y, seg=60)
    for i in range(6): t = 2 * pi * (i + .5) / 6; d = V((math.cos(t), 0, math.sin(t))); [b.beam(V((0, yc + y0, zc)) + d * .08, V((0, yc + .06, zc)) + d * 1.31, .022, .022) for y0 in (-.10, .2)]
    b.node('body'); [b.col((sx * .72, sy * .72, 3), (.3, .3, 6)) for sx in (-1, 1) for sy in (-1, 1)]; b.col((0, 0, zp), (1.3, 1.3, .06)); b.empty('water', (-1.75, 0, .5))
def stock_tank(b):
    R = 1.35; b.mat('galv').lathe([(R - .02, .0), (R, .01), (R, .15), (R + .012, .165), (R + .012, .18), (R, .195), (R, .40), (R + .012, .415), (R + .012, .43), (R, .445), (R, .60), (R + .018, .605), (R + .024, .615), (R + .018, .625), (R, .625), (R - .006, .60), (R - .006, .06), (0, .05)], (0, 0, 0), Z, seg=44); [b.rivets((R * math.cos(t) * 1.001, R * math.sin(t) * 1.001, .03), (R * math.cos(t) * 1.001, R * math.sin(t) * 1.001, .58), .04, V((math.cos(t), math.sin(t), 0)), .006) for t in (.4, 2.5, 4.6)]; b.mat('water').cyl((0, 0, .06), (0, 0, .50), R - .01, seg=44); b.col((0, 0, .3), (2.5, 2.5, .6))
define('water', 'const', color=(.05, .075, .06), rough=.03, alpha=.85)
def water_tower(b):
    """Riveted municipal tank on four laced legs, 27 m."""
    zt, R, Hc = 17.8, 3.35, 5.2; Bs = 4.0; Tp = R * .7071 + .05; leg = lambda i, z: V((((i % 2) * 2 - 1) * lerp(Bs, Tp, z / zt), ((i // 2) * 2 - 1) * lerp(Bs, Tp, z / zt), z)); m = 'tanksilver'; ord_ = (0, 1, 3, 2)
    for i in range(4): p = leg(i, 0); b.mat('concrete').lathe([(.75, -.5), (.65, .42), (.6, .46), (0, .46)], (p.x, p.y, 0), Z, seg=8); lace(b, leg(i, .46), leg(i, zt + .4), V((-p.y, p.x, 0)) if 0 else X, .30, .34, m); b.mat(m).box(p + Z * .48, (.6, .6, .04))
    for z in (6.2, 12.0): [lace(b, leg(ord_[k], z), leg(ord_[(k + 1) % 4], z), Z, .2, .4, m) for k in range(4)]
    for z0, z1 in ((.6, 6.0), (6.4, 11.8), (12.2, 17.4)):
        for k in range(4): p, q = ord_[k], ord_[(k + 1) % 4]; b.mat(m); [b.cyl(leg(a, z0), leg(c, z1), .017, seg=8) for a, c in ((p, q), (q, p))]; c = (leg(p, z0) + leg(q, z1)) / 2; b.lathe([(.14, -.012), (.16, -.012), (.16, .012), (.14, .012), (.14, -.012)], (leg(p, z0) + leg(q, z0) + leg(p, z1) + leg(q, z1)) / 4, (leg(p, z0) + leg(q, z0)) * .5 * V((1, 1, 0)) if 0 else (X if abs((leg(p, 0) - leg(q, 0)).y) > 1 else Y), seg=18)
    b.mat(m).lathe([(.45, -2.62)] + [(R * math.cos(t), zt - R * .78 * math.sin(t) - zt + 0) for t in [pi / 2 * .915 * (1 - k / 14) for k in range(15)]] + [(R, Hc * k / 4) for k in range(1, 5)] + [(R + .06, Hc + .01), (R + .06, Hc + .05)], (0, 0, zt), Z, seg=64); b.lathe([(R + .30, Hc - .08), (R + .28, Hc - .02), (R * .5, Hc + 1.05), (.35, Hc + 1.62), (.3, Hc + 1.66), (0, Hc + 1.68)], (0, 0, zt), Z, seg=64); b.lathe([(.12, 0), (.14, .1), (.22, .2), (.12, .34), (.05, .42), (.03, 1.1), (0, 1.12)], (0, 0, zt + Hc + 1.66), Z, seg=20)
    for z in (0.02, .1, 1.73, 1.81, 3.46, 3.54, 5.12): b.ring((0, 0, zt + z), Z, R, 190, r=.014)
    for z0, o in ((0, 0), (1.77, .3), (3.5, .1)): [b.rivets((R * math.cos(t), R * math.sin(t), zt + z0 + .1), (R * math.cos(t), R * math.sin(t), zt + z0 + 1.65), .11, V((math.cos(t), math.sin(t), 0)), .014) for t in [o + 2 * pi * k / 8 for k in range(8)]]
    zb = zt - .1; Ro = R + .95; b.lathe([(R - .02, zb - .02), (Ro, zb - .02), (Ro, zb), (R - .02, zb)], (0, 0, 0), Z, seg=64); b.lathe([(Ro - .01, zb - .14), (Ro, zb - .14), (Ro, zb + .06), (Ro - .01, zb + .06)], (0, 0, 0), Z, seg=64); k = 24
    for i in range(k): t = 2 * pi * i / k; d = V((math.cos(t), math.sin(t), 0)); b.beam(d * (Ro - .04) + Z * zb, d * (Ro - .04) + Z * (zb + 1.05), .045, .045, 'L'); b.beam(d * (R - .2) + Z * (zb - .75), d * (Ro - .06) + Z * (zb - .06), .06, .06, 'L')
    for z in (.4, .75, 1.05): b.lathe([(Ro - .045, z - .02), (Ro - .035, z - .02), (Ro - .035, z + .02), (Ro - .045, z + .02), (Ro - .045, z - .02)], (0, 0, zb), Z, seg=64)
    b.lathe([(.46, 0), (.46, zt - 2.5)], (0, 0, 0), Z, seg=26); [b.lathe([(.462, z), (.52, z), (.52, z + .05), (.462, z + .05)], (0, 0, 0), Z, seg=26) for z in (1, 4, 7, 10, 13)]; b.mat('concrete').lathe([(1.0, -.3), (.95, .3), (0, .32)], (0, 0, 0), Z, seg=26); b.mat(m)
    p, q = leg(1, .6), leg(1, zt - .1); d = (q - p).normalized(); [b.beam(p + X * (.32) + Y * s * .2, q + X * .32 + Y * s * .2, .04, .012, up=X) for s in (-1, 1)]; [b.cyl(p + d * (i * .31) + X * .32 - Y * .2, p + d * (i * .31) + X * .32 + Y * .2, .009, seg=6) for i in range(int((q - p).length / .31))]
    [b.beam((R * math.cos(.5 + s * .03 * 2), R * math.sin(.5 + s * .06), zt), (R * math.cos(.5 + s * .06), R * math.sin(.5 + s * .06), zt + Hc), .03, .06) for s in (-1, 1)]; b.empty('anchor_sign', (0, -R - .02, zt + 2.6)); b.empty('anchor_balcony', (0, -R - .5, zb)); [b.col((leg(i, 6).x, leg(i, 6).y, 9), (.9, .9, 18)) for i in range(4)]; b.col((0, 0, zt + 2.6), (6.4, 6.4, 5.6)); b.col((0, 0, 7), (1, 1, 14)); b.col((0, 0, zb), (2 * Ro, 2 * Ro, .06))
def rail_tank(b):
    """Wood stave locomotive water tank on a timber frame."""
    Zf, R, H = 5.2, 2.75, 4.3; ps = [(x, y) for x in (-2, 0, 2) for y in (-2, 0, 2)]
    for x, y in ps: b.mat('concrete').box((x, y, .1), (.6, .6, .5), ch=.04); T(b, (x, y, .3), (x, y, Zf - .65), .30, .30, 'tie')
    for y in (-2, 0, 2): T(b, (-2.9, y, Zf - .5), (2.9, y, Zf - .5), .28, .32, 'tie'); [T(b, (s * 2, y + .17, .7), (0, y + .17, Zf - 1.0), .08, .22, 'tie') for s in (-1, 1)]
    for x in (-2, 2): [T(b, (x + .17 * (x > 0) * 2 - .17, s * 2, .7), (x + .17 * (x > 0) * 2 - .17, 0, Zf - 1.0), .08, .22, 'tie') for s in (-1, 1)]
    for i in range(12): x = -2.6 + i * 5.2 / 11; h = math.sqrt(max(.1, 3.0 ** 2 - x * x)); T(b, (x, -h, Zf - .22), (x, h, Zf - .22), .10, .24, 'tie')
    n = 26; [b.mat('floorwood').box((0, -2.95 + (i + .5) * 5.9 / n, Zf - .07), (2 * math.sqrt(max(.1, 3.0 ** 2 - (-2.95 + (i + .5) * 5.9 / n) ** 2)), 5.9 / n - .008, .05), ch=.005) for i in range(n)]
    ns = 64
    for i in range(ns): t = 2 * pi * (i + .5) / ns; w = 2 * math.tan(pi / ns) * R; b.mat('stave').push(Matrix.Rotation(t, 4, 'Z')); b.box((R + b.r.uniform(-.004, .004), 0, Zf + H / 2 + b.r.uniform(-.01, .01)), (.06, w - .002, H), ch=.006, grain=2); b.pop()
    b.mat('grey_iron')
    for k in range(13): z = Zf + .12 + H * (k / 13) ** 1.25; b.lathe([(R + .031, z - .02), (R + .042, z - .012), (R + .042, z + .012), (R + .031, z + .02)], (0, 0, 0), Z, seg=64); t = k * 2.1; d = V((math.cos(t), math.sin(t), 0)); b.box(d * (R + .055) + Z * z, (.05, .16, .07), rot=t, ch=.01)
    rp = Zf + H; n = 16
    for i in range(n):
        t0, t1 = 2 * pi * i / n, 2 * pi * (i + 1) / n; a, c = V((math.cos(t0), math.sin(t0), 0)) * (R + .35) + Z * (rp - .05), V((math.cos(t1), math.sin(t1), 0)) * (R + .35) + Z * (rp - .05); ap = V((0, 0, rp + 1.35)); m = 9
        for j in range(m): p0, p1 = a.lerp(ap, j / m), c.lerp(ap, j / m); q0, q1 = a.lerp(ap, (j + 1.25) / m if j < m - 1 else .999), c.lerp(ap, (j + 1.25) / m if j < m - 1 else .999); nn = (c - a).cross(ap - a).normalized(); o = nn * .022; b.mat('stave').add([p0 + o, p1 + o, q1, q0, p0, p1], [(0, 1, 2, 3), (4, 5, 1, 0)], [[(0, 0), ((p1 - p0).length, 0), ((p1 - p0).length, .3), (0, .3)], [(0, 0), (.5, 0), (.5, .03), (0, .03)]], True)
    b.mat('grey_iron').lathe([(.12, 0), (.14, .06), (.05, .16), (.08, .3), (0, .4)], (0, 0, rp + 1.3), Z, seg=16)
    b.node('spout', (0, -R - .05, Zf + .45)); y = -R; b.lathe([(.14, 0), (.14, .3)], (0, y + .05, Zf + .45), -Y, seg=20); b.lathe([(.16, 0), (.17, .1), (.15, .12), (.135, 1.9), (.17, 2.1), (.165, 2.1), (.13, 1.9), (.14, .12)], (0, y - .25, Zf + .45), (0, -.55, .83), seg=20); b.node('body'); b.cyl((0, y - .02, Zf + .45), (0, y - .3, Zf + .45), .15, seg=20)
    for s in (-1, 1): T(b, (s * .7, y - .1, Zf + 3.4), (s * .7, y - 1.0, Zf + 3.4), .1, .12, 'tie'); b.mat('grey_iron').lathe([(.10, -.03), (.12, -.03), (.09, 0), (.12, .03), (.10, .03)], (s * .7, y - .9, Zf + 3.3), X, seg=18); b.cyl((s * .7, y - 1.0, Zf + 3.3), (s * .2, y - 1.3, Zf + 2.0), .006, seg=6)
    ladder(b, (R + .06, 0, 0.3), Z, Y, X, Zf + H - .4, W=.42, step=.33); [b.beam((R + .13, s * .21, .2), (R + .13, s * .21, Zf + H), .04, .012, up=X) for s in (-1, 1)]; b.col((0, 0, Zf + 2.5), (5, 5, 5)); [b.col((x, y, 2.5), (.35, .35, 5)) for x, y in ps]; b.empty('water', (0, y - 1.5, Zf - .5))
def derrick(b):
    """72 ft cable-tool wooden derrick with walking beam, bull wheel, band wheel."""
    H = 22.; B, Tq = 3.05, .85; leg = lambda sx, sy, z: V((sx * lerp(B, Tq, z / H), sy * lerp(B, Tq, z / H), z + .5)); c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; m = 'oilwood'; zs = [0, 2.5, 4.9, 7.2, 9.4, 11.5, 13.5, 15.4, 17.2, 18.9, 20.5, H]
    for x in (-3, 0, 3): T(b, (x, -3.6, .15), (x, 6.6, .15), .38, .38, 'tie')
    for y in (-3, -1, 1, 3): T(b, (-3.5, y, .38), (3.5, y, .38), .25, .16, 'tie')
    for i in range(30): y = -3.3 + i * 6.6 / 29; b.mat('floorwood').box((b.r.uniform(-.06, .06), y, .49), (6.7, .215, .05), ch=.006) if not abs(y) < .2 else [b.box((s * 1.85, y, .49), (3.0, .215, .05), ch=.006) for s in (-1, 1)]
    for sx, sy in c:   # legs of doubled 2x planks
        for k in range(5): z0, z1 = H * k / 5 - (0 if not k else .5), H * (k + 1) / 5; T(b, leg(sx, sy, z0), leg(sx, sy, z1), .055, .27, m, up=X); T(b, leg(sx, sy, z0) + V((-sx * .13, sy * .045, 0)), leg(sx, sy, z1) + V((-sx * .13, sy * .045, 0)), .27, .055, m, up=X)
    for i, z in enumerate(zs):
        for k in range(4):
            p, q = leg(*c[k], z), leg(*c[(k + 1) % 4], z); out = ((p + q) / 2 * V((1, 1, 0))).normalized() * .06
            if i: T(b, p + out, q + out, .045, .23, m, up=Z); [b.mat('railside').rivet(v + out * 1.4, out, .012) for v in (p.lerp(q, .02), q.lerp(p, .02))]
            if i < len(zs) - 1 and not (k == 0 and i == 0): z2 = zs[i + 1]; T(b, p + out * 1.6, leg(*c[(k + 1) % 4], z2) + out * 1.6, .03, .17, m, up=Z); T(b, q + out * 2.1, leg(*c[k], z2) + out * 2.1, .03, .17, m, up=Z)
    p, q = leg(1, 1, 0), leg(1, 1, H); d = (q - p).normalized(); [T(b, p + d * i * .36 + V((-.05, .10, 0)), p + d * i * .36 + V((-.60, .10, 0)), .035, .07, m) for i in range(1, 60)]; T(b, p + V((-.62, .1, 0)), q + V((-.62 + 0, .1, 0)), .04, .09, m)
    zc = H + .5; [T(b, (s * .45, -1.1, zc + .12), (s * .45, 1.1, zc + .12), .16, .28, m) for s in (-1, 1)]; [T(b, (-1.2, y, zc + .02), (1.2, y, zc + .02), .2, .14, m) for y in (-.85, .85)]; [b.mat('floorwood').box((s * 1.2, 0, zc - .02), (.6, 2.8, .04)) for s in (-1, 1)]
    b.node('crown_sheave', (0, 0, zc + .42)).mat('grey_iron').lathe([(.06, -.06), (.09, -.06), (.09, -.02), (.42, -.03), (.50, -.05), (.46, 0), (.50, .05), (.42, .03), (.09, .02), (.09, .06), (.06, .06)], (0, 0, zc + .42), X, seg=36); b.cyl((-.5, 0, zc + .42), (.5, 0, zc + .42), .05, seg=10); b.node('body'); b.mat('railside').cyl((0, -.46, zc + .42), (0, -.05, .9), .011, seg=8); b.mat('grey_iron').lathe([(.06, 0), (.09, .1), (.09, 1.6), (.05, 1.8), (.06, 3.4), (.03, 3.5), (0, 3.55)], (0, -.05, .62), Z, seg=16); b.lathe([(.22, -.3), (.22, .15), (.26, .16), (.26, .22), (.18, .22)], (0, -.05, .5), Z, seg=22)
    # bull wheel (right side axis Y?), walking beam on the samson post behind
    b.node('bull_wheel', (-2.0, -1.0, 1.55)); o = V((-2.0, -1.0, 1.55)); b.mat('oilwood').cyl(o + X * -.1, o + X * 3.7, .19, seg=18)
    for x in (.1, 3.5):
        q = o + X * x; b.mat('oilwood').lathe([(.80, -.10), (1.08, -.10), (1.08, .10), (.80, .10), (.80, -.10)], q, X, seg=44); [b.beam(q + V((0, math.cos(t), math.sin(t))) * .82, q - V((0, math.cos(t), math.sin(t))) * .82, .09, .16, up=X) for t in (0, pi / 4, pi / 2, 3 * pi / 4)]; b.mat('railside').lathe([(1.081, -.08), (1.09, -.08), (1.09, .08), (1.081, .08)], q, X, seg=44)
    b.mat('railside'); [b.lathe([(.198, -.012), (.212, 0), (.198, .012)], o + X * (1.0 + k * .024), X, seg=20) for k in range(48)]; b.node('body'); [T(b, o + X * x + Z * -1.2, o + X * x + Z * .1, .25, .3, m) for x in (-.12, 3.72)]
    T(b, (0, 3.9, .3), (0, 3.9, 4.1), .42, .42, m); [T(b, (0, 3.9 + s * 1.5, .4), (0, 3.9 + s * .2, 3.2), .2, .24, m) for s in (-1, 1)]; [T(b, (s * 1.2, 3.9, .4), (s * .2, 3.9, 3.0), .2, .2, m) for s in (-1, 1)]; b.mat('grey_iron').box((0, 3.9, 4.16), (.36, .4, .14), ch=.03); b.cyl((-.3, 3.9, 4.26), (.3, 3.9, 4.26), .06, seg=12)
    b.node('walking_beam', (0, 3.9, 4.26)).mat(m).prism([(-3.95, -.18), (-1, -.36), (1, -.36), (3.6, -.18), (3.6, .18), (1, .36), (-1, .36), (-3.95, .18)], (0, 3.9, 4.56), Y, Z, .34); b.mat('grey_iron').box((0, 3.9, 4.26), (.4, .5, .1), ch=.02); b.cyl((0, .0, 4.38), (0, .0, 3.0), .022, seg=8); b.box((0, 7.35, 4.32), (.2, .3, .12), ch=.02)
    b.node('band_wheel', (1.0, 7.4, 1.6)); b.mat(m).lathe([(1.2, -.14), (1.42, -.14), (1.42, .14), (1.2, .14), (1.2, -.14)], (1.0, 7.4, 1.6), X, seg=48); [b.beam(V((1., 7.4, 1.6)) + V((0, math.cos(t), math.sin(t))) * 1.22, V((1., 7.4, 1.6)) - V((0, math.cos(t), math.sin(t))) * 1.22, .1, .2, up=X) for t in (0, pi / 3, 2 * pi / 3)]; b.mat('grey_iron').cyl((-.2, 7.4, 1.6), (2.2, 7.4, 1.6), .07, seg=14); b.beam((-.12, 7.4, 1.6), (-.12, 7.4, 2.25), .14, .08, up=X); b.node('pitman', (-.0, 7.4, 2.25)); T(b, (.02, 7.4, 2.25), (.02, 7.35, 4.3), .13, .16, m); b.node('body'); [T(b, (x, 7.4, .2), (x, 7.4, 1.55), .3, .34, m) for x in (.45, 1.9)]; [T(b, (x, 6.4, .2), (x, 8.6, .2), .3, .3, 'tie') for x in (.45, 1.9)]
    [b.col((*leg(sx, sy, 3).xy, 3.5) if hasattr(V((0, 0, 0)), 'xy') else (sx * 2.8, sy * 2.8, 3.5), (.8, .8, 7)) for sx, sy in c]; b.col((0, 1.5, .25), (7, 10, .5)); b.col((-.1, -1, 1.5), (4, 2.2, 2.2)); b.col((0, 3.9, 2.2), (1, 1.2, 4)); b.col((1, 7.4, 1.6), (1.4, 2.9, 2.9)); b.empty('crown', (0, 0, zc + .5)); b.empty('gusher', (0, 0, .7))
def pumpjack(b):
    m = 'oilwood'; [T(b, (s * .42, -1.6, .14), (s * .42, 3.0, .14), .28, .28, 'tie') for s in (-1, 1)]; [T(b, (-.8, y, .36), (.8, y, .36), .26, .16, 'tie') for y in (-.5, .7, 2.0, 2.8)]; b.mat('grey_iron')
    for s in (-1, 1): [b.beam((s * .42, y0, .44), (s * .14, .1, 2.75), .09, .09, 'L') for y0 in (-.6, .8)]; b.beam((s * .32, -.32, 1.2), (s * .32, .52, 1.2), .05, .05); b.beam((s * .22, -.12, 2.0), (s * .22, .32, 2.0), .05, .05)
    b.box((0, .1, 2.78), (.42, .3, .06)); b.cyl((-.24, .1, 2.86), (.24, .1, 2.86), .05, seg=12); b.node('walking_beam', (0, .1, 2.86)).beam((0, -2.05, 3.05), (0, 2.35, 3.05), .20, .36, 'I'); b.box((0, .1, 2.88), (.3, .4, .07)); hh = [(math.cos(t) * 2.35, math.sin(t) * 2.35) for t in [pi - .38 + .76 * k / 14 for k in range(15)]]; b.prism([(x + .1, z + .18) for x, z in hh] + [(-1.95, -.25), (-1.95, .45)], (0, .1, 2.86), Y, Z, .13); b.lathe([(.12, -.05), (.16, -.05), (.16, .05), (.12, .05), (.12, -.05)], (0, 2.35, 2.95), X, seg=16)
    b.node('crank', (0, 2.35, 1.1)); [b.prism([(-.14, -.2), (.14, -.2), (.14, .55), (.34, .62), (.38, 1.0), (.2, 1.12), (-.2, 1.12), (-.38, 1.0), (-.34, .62), (-.14, .55)], (s * .52, 2.35, 1.1), Y, -Z, .12) for s in (-1, 1)]; b.cyl((-.6, 2.35, 1.1), (.6, 2.35, 1.1), .06, seg=12); b.node('body'); b.box((0, 2.35, .85), (.75, .8, .85), ch=.08); b.cyl((-.62, 1.65, .9), (-.5, 1.65, .9), .42, seg=30, ch=.02)
    b.node('pitman', (0, 2.35, .72)); [b.beam((s * .64, 2.35, .72), (s * .64, 2.35, 2.95), .07, .05, up=X) for s in (-1, 1)]; b.cyl((-.68, 2.35, 2.95), (.68, 2.35, 2.95), .04, seg=10); b.node('polished_rod', (0, -2.27, 1.0)); b.mat('rod2').cyl((0, -2.27, .9), (0, -2.27, 2.0), .017, seg=10); b.mat('grey_iron').box((0, -2.27, 2.0), (.36, .08, .07)); [b.cyl((s * .14, -2.27, 2.0), (s * .07, -2.22, 3.0), .010, seg=8) for s in (-1, 1)]
    b.node('body'); b.lathe([(.16, 0), (.16, .3), (.24, .31), (.24, .37), (.12, .38), (.11, .8), (.15, .82), (.15, .9), (.06, .93), (.05, 1.0)], (0, -2.27, 0), Z, seg=20); b.tube([(0, -2.27, .62), (.4, -2.27, .62), (1.1, -2.27, .55), (1.3, -2.27, .1)], .035); b.lathe([(.09, -.012), (.105, 0), (.09, .012), (.08, 0), (.09, -.012)], (.35, -2.27, .82), Z, seg=18); b.mat('floorwood').box((-1.05, 1.9, .3), (.9, 1.2, .08)); b.mat('redp').box((-1.05, 1.9, .75), (.42, .8, .6), ch=.06); b.mat('grey_iron').cyl((-.78, 1.65, .9), (-.7, 1.65, .9), .2, seg=20); b.cyl((-1.05, 2.1, 1.05), (-1.05, 2.1, 1.7), .035, seg=10); b.col((0, .8, 1.4), (1.2, 4.4, 2.8)); b.col((-1.05, 1.9, .6), (.9, 1.2, 1.))
define('rod2', tex.bare, seed=341)
def headframe(b):
    """Mine headframe, timber, 17 m, two sheaves, ore bin with chute."""
    H = 15.; m = 'oldwood'; leg = lambda sx, sy, z: V((sx * lerp(2.1, 1.35, z / H), sy * lerp(2.1, 1.2, z / H) + 0, z)); c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; zs = [.2, 3.2, 6.2, 9.2, 12.2, H]
    for sx, sy in c: b.mat('concrete').box(leg(sx, sy, 0) + Z * 0, (.8, .8, .5), ch=.04); T(b, leg(sx, sy, .2), leg(sx, sy, H), .32, .32, m)
    for i, z in enumerate(zs):
        for k in range(4):
            p, q = leg(*c[k], z), leg(*c[(k + 1) % 4], z)
            if i: T(b, p, q, .24, .26, m); n = ((p + q) / 2 * V((1, 1, 0))).normalized(); [b.mat('railside').box(v + n * .17, (.32, .02, .30) if abs(n.y) > .5 else (.02, .32, .30), ch=.004) or [b.bolt(v + n * .18 + Z * dz, n, .022, .025) for dz in (-.09, .09)] for v in (p, q)]
            if i < len(zs) - 1 and not (k == 0 and i == 0): p2, q2 = leg(*c[k], zs[i + 1]), leg(*c[(k + 1) % 4], zs[i + 1]); T(b, p + Z * .15, q2 - Z * .15, .10, .22, m); T(b, q + Z * .15 , p2 - Z * .15, .10, .22, m, up=X)
    for s in (-1, 1): T(b, leg(s, 1, H - .2), (s * 2.6, 9.6, .3), .34, .36, m); b.mat('concrete').box((s * 2.6, 9.7, .1), (1., 1.2, .7), ch=.04); [T(b, leg(s, 1, z), (s * lerp(1.35, 2.6, (H - z) / H), 1.2 + (9.6 - 1.2) * (H - z) / H, z), .2, .22, m) for z in (6.2, 9.2, 12.2)]
    for z in (6.2, 9.2, 12.2): w = lerp(1.35, 2.6, (H - z) / H); y = 1.2 + 8.4 * (H - z) / H; T(b, (-w, y, z), (w, y, z), .22, .24, m)
    [T(b, (-2.6 + .0, 9.3, .8), (1.9, 4.6, 8.6), .1, .22, m), T(b, (2.6, 9.3, .8), (-1.9, 4.6, 8.6), .1, .22, m)]
    for i in range(20): b.mat('floorwood').box((-1.9 + i * .2, 0, H + .16), (.19, 3.6, .05), ch=.005) if abs(-1.9 + i * .2 + .0) > .85 or 1 else None
    for s in (-1, 1): [T(b, (s * 1.95, y, H + .15), (s * 1.95, y, H + 1.2), .09, .09, m) for y in (-1.75, 0, 1.75)]; [T(b, (s * 1.95, -1.75, H + z), (s * 1.95, 1.75, H + z), .05, .12, m) for z in (.65, 1.18)]; T(b, (-1.95, s * 1.75, H + 1.18), (1.95, s * 1.75, H + 1.18), .05, .12, m)
    for i, s in enumerate((-1, 1)):
        o = V((s * .62, .2, H + 1.35)); [T(b, o + X * q * .26 + V((0, -1.0, -1.15)), o + X * q * .26 + V((0, 1.0, -1.15)), .14, .22, m) for q in (-1, 1)]; [T(b, o + X * q * .26 + V((0, 0, -1.05)), o + X * q * .26, .16, .3, m) for q in (-1, 1)]
        b.node(f'sheave_{i}', o); b.mat('grey_iron').lathe([(.92, -.05), (1.0, -.075), (1.03, -.07), (.97, 0), (1.03, .07), (1.0, .075), (.92, .05), (.92, -.05)], o, X, seg=56); b.lathe([(0, -.13), (.13, -.12), (.15, -.05), (.15, .05), (.13, .12), (0, .13)], o, X, seg=20); [b.cyl(o + V((0, math.cos(t), math.sin(t))) * .1, o + V((0, math.cos(t), math.sin(t))) * .94, .024, seg=8) for t in [2 * pi * k / 10 for k in range(10)]]; b.cyl(o - X * .36, o + X * .36, .05, seg=12); b.node('body'); b.mat('railside').cyl(o + V((0, -.99, 0)), (o.x, -.79, 3.2 if i else 1.0), .012, seg=8); a = o + V((0, .72, .68)); b.cyl(a, (o.x * .8, 26., 2.0), .012, seg=8)
    for s in (-1, 1): T(b, (s * 1.25, -.8, .1), (s * 1.2, -.8, H), .14, .16, m); T(b, (0, -1.7, .1), (0, -1.6, H), .16, .14, m) if s > 0 else None
    b.node('cage', (.62, -.8, 1.0)).mat('steelgrey'); [b.beam((.62 + sx * .45, -.8 + sy * .55, .15), (.62 + sx * .45, -.8 + sy * .55, 2.45), .06, .06, 'L') for sx in (-1, 1) for sy in (-1, 1)]; [b.box((.62, -.8, z), (.98, 1.18, .05)) for z in (.14, 2.45)]; [b.beam((.62 + sx * .45, -1.35, z), (.62 + sx * .45, -.25, z), .02, .08) for sx in (-1, 1) for z in (.7, 1.2, 1.7)]; b.cyl((.62, -.8, 2.45), (.62, -.8, 3.2), .03, seg=8); b.node('body')
    # ore bin at the left
    x0, x1 = -5.4, -2.3; [T(b, (x, y, 0), (x, y, 6.4), .28, .28, m) for x in (x0, x1) for y in (-1.6, 1.6)]
    for i in range(17): z = 3.0 + i * .205; w = .2; [b.mat('inwoodold').box((0 + (x0 + x1) / 2, y, z), (x1 - x0 + .2, .06, w - .008), ch=.004) for y in (-1.72, 1.72)]; [b.box((x, 0, z), (.06, 3.38, w - .008), ch=.004) for x in (x0 - .16, x1 + .16)]
    b.mat('stone'); [stone(b, (b.r.uniform(x0 + .1, x1 - .1), b.r.uniform(-1.5, 1.5), 6.1 + b.r.uniform(-.1, .25)), b.r.uniform(.07, .16)) for _ in range(420)]; b.mat('floorwood').box(((x0 + x1) / 2, 0, 6.02), (x1 - x0, 3.3, .1))
    b.mat('steelgrey').prism([(0, 0), (1.6, -1.0), (1.6, -.95), (0, .05)], (x0 - .1, 0, 3.0), -X, Z, .9); [b.prism([(0, 0), (1.6, -1.0), (1.6, -.6), (0, .45)], (x0 - .1, s * .46, 3.0), -X, Z, .02) for s in (-1, 1)]; [T(b, (-2.3, y, 7.2), (-1.4, y, 9.0), .14, .2, m) for y in (-.7, .7)]
    ladder(b.mat('railside'), (1.75, 1.55, .5), V((-.05, -.0, 1)).normalized(), X, Y, H, W=.42, step=.33); [b.col((*c_, 7.5), (.5, .5, 15)) for c_ in [(sx * 1.75, sy * 1.7) for sx, sy in c]]; b.col((0, 0, H + .1), (4, 3.6, .15)); b.col(((x0 + x1) / 2, 0, 3.2), (3.5, 3.6, 6.4)); b.empty('shaft', (0, -.8, 0)); b.empty('lamp', (0, -1.9, 9.4))
define('inwoodold', tex.boards, k=6, S=1.2, wood=(.36, .31, .25), dust=.4, seed=343, gap=0)
