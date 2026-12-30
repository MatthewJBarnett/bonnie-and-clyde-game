"""Decals: colour with alpha, normal, occlusion-roughness-metal. Not repeating; every one fades out before its border. size_m = width, height."""
import numpy as np, os, json
from PIL import Image, ImageDraw, ImageFont
import mtl
from mtl import *
from masonry import _craze, _crack_lines
from metal import _rust
import metal
D = 2048
def _b(name, size, n=D): begin(name, size, res=n); x, y = xy(); return np.broadcast_arrays(x - size / 2, y - size / 2)
def _edge(X, Y, soft=.12, w=None, h=None):
    """1 inside, 0 at the border."""
    a = 1 - np.abs(X) * 2 / (w or mtl.W); b = 1 - np.abs(Y) * 2 / (h or mtl.W); return sm(0, soft, np.minimum(a, b))
def _save(c, al, rough, metal_=0., h=None, crop=None, tags=(), notes='', phys=''):
    """crop: (w, h) in metres around the middle."""
    d = os.path.join(OUT, 'decals', _nm()); os.makedirs(d, exist_ok=True); f = os.path.join(d, _nm()); n = mtl.N; w, hh = crop or (mtl.W, mtl.W); a, b = int(round(w / mtl.W * n / 8)) * 4, int(round(hh / mtl.W * n / 8)) * 4; sl = np.s_[n // 2 - b:n // 2 + b, n // 2 - a:n // 2 + a]
    h = np.zeros((n, n), 'f4') if h is None else h; sx, sy = slope(h); q = 1 / np.sqrt(1 + sx * sx + sy * sy); nn = np.stack([-sx * q, sy * q, q], -1); ao = occlusion(h, .01) if n <= 2048 else np.ones((n, n), 'f4'); full = lambda v: np.broadcast_to(np.asarray(v, 'f4'), (n, n)); c = np.clip(np.broadcast_to(c, (n, n, 3)), .004, .9); s = np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055); t = lambda v: np.clip(v * 255 + .5, 0, 255).astype('u1')
    al = np.clip(full(al), 0, 1); k = sm(0, .02, blur(al, mtl.W / 300))[..., None]; s = s * k + (1 - k) * ((s * al[..., None]).sum((0, 1)) / max(float(al.sum()), 1e-6)); al = np.where(al < .004, 0, al); Image.fromarray(t(np.dstack([s, al]))[sl]).save(f + '_basecolor.png', compress_level=8); Image.fromarray(t(nn * .5 + .5)[sl]).save(f + '_normal.jpg', quality=90, subsampling=0); Image.fromarray(t(np.stack([ao, np.clip(full(rough), .03, 1), full(metal_)], -1))[sl]).save(f + '_orm.jpg', quality=88, subsampling=0)
    fs = sorted(k for k in os.listdir(d) if not k.endswith('.json')); mb = sum(os.path.getsize(os.path.join(d, k)) for k in fs) / 1e6; json.dump(dict(name=_nm(), kind='decal', size_m=[round(w, 4), round(hh, 4)], res=[a * 2, b * 2], cover=round(float(al[sl].mean()), 4), phys=phys, tags=['decal', *tags], notes=notes, mb=round(mb, 1), maps={k[len(_nm()) + 1:].split('.')[0]: f'decals/{_nm()}/{k}' for k in fs}), open(f + '.json', 'w'), indent=1); print('DECAL', _nm(), a * 2, b * 2, f'{mb:.1f} MB cover {al[sl].mean():.2f}', flush=True)
def _nm(): return mtl.NAME

# ---------- cracks
def _walk(seed, start, ang, length, step=.004, turn=.35, fork=.05, wid=1., depth=0, out=None):
    r = np.random.default_rng(seed); out = [] if out is None else out; p = np.array(start, 'f8'); a = ang; pts = [p.copy()]; n = int(length / step)
    for i in range(n):
        a += r.normal(0, turn) - .25 * (a - ang); p = p + step * np.array([np.cos(a), np.sin(a)]); pts.append(p.copy())
        if r.random() < fork and depth < 3: _walk(int(r.integers(1 << 30)), p, a + r.choice([-1, 1]) * r.uniform(.5, 1.2), length * (1 - i / n) * r.uniform(.25, .7), step, turn, fork, wid * .6, depth + 1, out)
    out.append((np.array(pts), wid * np.linspace(1, .1, len(pts)))); return out
def _lines(paths, X, Y, unit):
    """Distance based drawing of tapering lines: returns 0..1 coverage. unit = width in metres for wid 1."""
    n = mtl.N; ss = 2; im = Image.new('L', (n * ss, n * ss)); dr = ImageDraw.Draw(im); k = n * ss / mtl.W
    for p, w in paths:
        q = np.stack([(p[:, 0] + mtl.W / 2) * k, (mtl.W / 2 - p[:, 1]) * k], -1)
        for i in range(len(q) - 1): ww = w[i] * unit * k; dr.line([tuple(q[i]), tuple(q[i + 1])], 255, max(1, int(round(ww)))); 
    return np.asarray(im.resize((n, n), Image.BOX), 'f4') / 255
def _crack(name, size, starts, unit, notes, tags, **kw):
    X, Y = _b(name, size); P = []; [P.extend(_walk(100 + i, s, a, L, **kw)) for i, (s, a, L) in enumerate(starts)]; m = _lines(P, X, Y, unit); m = warp(m, .0016 * fb('w', 1.3, .05, .001), .0016 * fb('w2', 1.3, .05, .001)); near = np.clip(blur(m, unit * 1.6) * 3.2, 0, 1); chip = sm(.45, .55, near + .28 * fb('ch', 1.3, .03, .001) - .25) * near; core = np.clip(np.maximum(m, chip * .7), 0, 1); dust = near * .35 * u(fb('d', 1.2, .05)); c = mix(tone(lin('5b4f40')[None, None], 1 + .1 * fb('s', .6, .004)), '0f0c09', sm(.3, .9, m)); e = _edge(X, Y); _save(c, np.clip(core + dust, 0, 1) * e, .95, h=-(m * .0035 + chip * .0014) * e, tags=tags, notes=notes)
def decal_crack_long(): _crack('decal_crack_long', 1.6, [((-.76, -.10), .15, 1.5)], .0032, 'Long settlement crack for plaster, stucco, concrete', ['crack', 'wall'], fork=.035)
def decal_crack_corner(): _crack('decal_crack_corner', 1.0, [((-.47, -.47), .8, 1.0), ((-.47, -.44), 1.15, .55), ((-.43, -.47), .4, .5)], .0030, 'Crack fan rising from an opening corner at the bottom left', ['crack', 'wall'], fork=.05)
def decal_crack_star(): _crack('decal_crack_star', 1.0, [((0, 0), i * 6.283 / 7 + .3 * np.sin(i * 5), .34 + .12 * np.cos(i * 3)) for i in range(7)], .0036, 'Impact star in concrete or plaster', ['crack', 'wall', 'floor'], fork=.05)
def decal_crack_stair():
    """Follows brick joints: 218 x 66.7 mm steps, as in brick_red."""
    X, Y = _b('decal_crack_stair', 1.6); bw, bh = 2.4 / 11, 2.4 / 36; p = [(-.72, -.10)]; r = rng('p')
    while p[-1][0] < .70: x, y = p[-1]; p += [(x + (bw / 2 if r.random() < .8 else bw), y), None]; x = p[-2][0]; p[-1] = (x, y + (bh if r.random() < .78 else -bh))
    p = np.array(p); q = np.concatenate([np.linspace(p[i], p[i + 1], 12, endpoint=False) for i in range(len(p) - 1)]); q = q + r.normal(0, .0011, q.shape); m = _lines([(q, .5 + 1.0 * np.sin(np.linspace(0, np.pi, len(q))))], X, Y, .0060); m = warp(m, .0016 * fb('w', 1.3, .05, .001), .0016 * fb('w2', 1.3, .05, .001)); near = np.clip(blur(m, .006) * 2, 0, 1); e = _edge(X, Y); _save(mix('6d6252', '0c0a08', sm(.3, .9, m)), np.clip(m + near * .4 * u(fb('d', 1.2, .05)), 0, 1) * e, .95, h=-m * .006 * e, tags=['crack', 'wall', 'brick'], notes='Stepped crack along brick joints of the 2.4 m brick tiles')

# ---------- stains and leaks
def _blot(name, size, col, dark, amt, rough, notes, tags, ring=.5, drops=0, squash=1., gloss=None, wob=.30):
    X, Y = _b(name, size); r = np.hypot(X, Y * squash) / (size * .5); q = r + wob * .5 * fb('a', 1.7, size, size / 300) * .55; k = sm(.72, .60, q); tide = np.exp(-((q - .66) / .022) ** 2) * ring + np.exp(-((q - .50) / .03) ** 2) * ring * .4; a = k * amt * (.88 + .07 * fb('b', 1.4, size / 3, size / 400)) + tide * amt
    if drops: d, _ = dots('dr', size / 11, size / 260, size / 40, .55, .15); a = np.maximum(a, d * amt * sm(1., .75, r) * sm(.45, .7, r))
    c = ramp(np.clip(q * .9 + .1 * fb('c', 1.2, size / 5), 0, 1), (0, dark), (1, col)); _save(c, a * _edge(X, Y, .06), rough if gloss is None else _mix(rough, gloss, k), tags=['stain', *tags], notes=notes)
def _mix(a, b, t): return a + (b - a) * t
def decal_stain_water(): _blot('decal_stain_water', 1.2, '6b4e2c', '8a6b40', .38, .85, 'Brown damp ring for ceilings and wallpaper', ['wall', 'ceiling'], ring=1.1)
def decal_stain_oil(): _blot('decal_stain_oil', 1.4, '1b1511', '0c0a08', .90, .55, 'Crankcase oil under a parked car', ['floor', 'road'], ring=.1, drops=1, gloss=.22)
def decal_stain_spill(): _blot('decal_stain_spill', .8, '3a2415', '26170d', .55, .7, 'Coffee, whiskey or medicine soaked into boards', ['floor'], ring=.5, drops=1)
def decal_soot():
    X, Y = _b('decal_soot', 1.6); q = np.hypot(X * (1.5 - .5 * Y), np.where(Y > -.55, (Y + .55) * .72, (Y + .55) * 4)); a = np.exp(-(q / .52) ** 2) * (.95 + .22 * fb('a', 1.5, .6, .004)) + .0; a = np.clip(a - .06, 0, .94); _save(tone(lin('14110f')[None, None], 1 + .2 * fb('b', 1.2, .1)), a * _edge(X, Y, .1), .95, tags=['soot', 'fire', 'wall'], notes='Smoke above a fire, stove or burnt window; flame at the bottom middle')
def _leak(name, w, L, n, col, amt, notes, tags, rust=False, seedw=.5):
    X, Y = _b(name, L); r = rng('n'); top = np.zeros((mtl.N, mtl.N), 'f4'); xs = r.normal(0, w * .10, n) + r.uniform(-.28, .28, n) * w; out = np.zeros((mtl.N, mtl.N), 'f4'); wx = .006 * fb('wx', 2., .5, .02, ay=4) * np.clip((L / 2 - Y) / L * 2, 0, 1.4); T = (L * .455 - Y)
    for x0 in xs: ln = L * r.uniform(.25, .92); wd = r.uniform(.002, .011) * (1 + 1.2 * r.random() ** 4); g = np.exp(-((X + wx - x0 - .004 * np.sin(Y * r.uniform(5, 14) + r.uniform(0, 6))) / (wd * (1 + .8 * np.clip(T, 0, 9) / L))) ** 2); out = out + g * sm(0, .012, T) * np.clip(1 - T / ln, 0, 1) ** .8 * r.uniform(.35, 1)
    a = (1 - np.exp(-out * 1.5)) * (.80 + .25 * fb('s', 1., .05, .001, ay=8)); src = np.exp(-(X / (w * .30)) ** 2 - ((T - .004) / .018) ** 2 * (1 + 0 * T)) * (T > -.02) * u(fb('sr', 1.2, .04) * 2 + 1.); c = ramp(np.clip(.65 - T / L + .12 * fb('c', 1.3, .1), 0, 1), *col); al = np.clip(a * amt + src * amt * .8, 0, 1)
    if rust: rc, rh = _rust('ru', 0 * X, 0 * X); c = mix(c, rc, np.clip(src, 0, 1))
    _save(c, al * _edge(X, Y, .04, w=w), .88, crop=(w, L), tags=['leak', 'wall', *tags], notes=notes)
def decal_leak_grime(): _leak('decal_leak_grime', .7, 1.6, 34, ((0, '4a4033'), (1, '1f1a15')), .85, 'Black streaks under a sill, coping or gutter; hangs from its top edge', ['roof'])
def decal_leak_rust(): _leak('decal_leak_rust', .4, 1.2, 13, ((0, '9a5f34'), (1, '4d2a18')), .85, 'Rust run below a bolt, bracket or tank', ['metal'], rust=True)
def decal_leak_lime(): _leak('decal_leak_lime', .6, 1.4, 20, ((0, 'cbc5b7'), (1, 'e4dfd3')), .75, 'White lime bleeding from masonry', ['brick', 'concrete'])
def decal_leak_tar(): _leak('decal_leak_tar', .5, 1.0, 9, ((0, '15110f'), (1, '0a0807')), 1.4, 'Tar run over a roof edge', ['roof'])
def decal_moss():
    X, Y = _b('decal_moss', 1.0); q = np.hypot(X, Y * 1.4) / .5 + .20 * fb('a', 1.4, .5, .003); m = sm(.72, .55, q + .16 * fb('b', 1., .04, .001)); f = fb('f', .5, .008); c = ramp(.5 + .2 * f + .14 * fb('c', 1.4, .1), (0, '23260f'), (.5, '404521'), (1, '6f7044')); _save(c, m * _edge(X, Y, .06), .97, h=m * (.004 + .0012 * f), tags=['moss', 'wall', 'roof', 'ground'], notes='Moss cushion')
def decal_paint_peel():
    X, Y = _b('decal_paint_peel', 1.0); q = np.hypot(X, Y) / .5 + .22 * fb('a', 1.5, .5, .002); hole = sm(.605, .595, q); lip = np.exp(-np.maximum(q - .60, 0) / .035) * (q > .60); c = mix('b8ae98', tone(lin('83765f')[None, None], 1 + .12 * fb('g', .8, .05, None, ay=20)), hole); _save(c, np.maximum(hole, lip * .85) * _edge(X, Y, .05), .9, h=lip * .0016 - hole * .0004, tags=['paint', 'wall'], notes='Lost flake down to old wood or plaster, curled lip')

# ---------- marks on roads
def decal_skid():
    """Two tyre tracks of a car braking hard; 1.42 m apart, 4 m long, starts faint at the bottom."""
    X, Y = _b('decal_skid', 4.); a = 0 * X
    for sx in (-.71, .71): cx = sx + .025 * np.sin(Y * 1.3 + 1) ; d = X - cx; tyre = sm(.056, .048, np.abs(d)); rib = .55 + .45 * (np.abs(np.mod(d / .024, 1) - .5) < .34); a = np.maximum(a, tyre * rib * sm(-1.95, -.4, Y + .4 * (sx > 0)) * sm(1.99, 1.90, Y))
    a = a * np.clip(.72 + .22 * fb('g', .7, .1, .003) + .10 * fb('h', 1.4, 1., .05), 0, 1); _save(lin('100e0d'), a * _edge(X, Y, .02), .75, crop=(1.7, 4.), tags=['tyre', 'road'], notes=decal_skid.__doc__)
def decal_tyre_dirt():
    """One tyre track pressed into dirt or mud, 2 m long, chevron-block tread of a 4.75-19 tyre; the pattern can be repeated end to end."""
    X, Y = _b('decal_tyre_dirt', 2.); w = .062; d = X + .003 * fb('w', 1.8, 1., .1); ed = d / w; blk = (np.mod(Y / .05 + np.abs(ed) * .55, 1) < .62) & (np.abs(ed) < .92) & (np.abs(np.abs(ed) - .45) > .07) & (np.abs(ed) > .05); blk = blur(blk.astype('f4'), .0014); rut = sm(1.12, .88, np.abs(ed)); rim = np.exp(-((np.abs(ed) - 1.28) / .20) ** 2); br = .75 + .25 * fb('b', 1.3, .2, .002); h = (-.012 * rut - .006 * blk * br + .007 * rim * br + .0009 * fb('f', 1.2, .03) * (rut + rim)); a = np.clip(rut * .92 + rim * .55, 0, 1) * u(1.3 + fb('a', 1.3, .3, .003)); _save(ramp(np.clip(.55 + .3 * rim - .25 * blk + .08 * fb('c', 1., .02), 0, 1), (0, '4b3825'), (.5, '6e553a'), (1, '94775a')), a * _edge(X, Y, .10, w=.24, h=99), .93, h=h, crop=(.25, 2.), tags=['tyre', 'dirt', 'mud'], notes=decal_tyre_dirt.__doc__)
def decal_footprints():
    X, Y = _b('decal_footprints', 1.6); h = 0 * X; a = 0 * X
    for k, (cx, cy) in enumerate(((-.09, -.50), (.09, .20))):
        s = -1 if k == 0 else 1; x = (X - cx) * s; y = Y - cy; sole = sm(1.05, .95, np.hypot(x / .050, (y - .06) / .092) + .1 * np.sin(y * 20)); heel = sm(1.05, .95, np.maximum(np.abs(x) / .034, np.abs(y + .105) / .036)); arch = sm(1.05, .9, np.maximum(np.abs(x + .006) / .026, np.abs(y + .045) / .05)); f = np.maximum(np.maximum(sole, heel), arch * .35); rim = np.clip(blur(f, .012) * 2.2, 0, 1) * (1 - f); h = h - f * .009 + rim * .004; a = np.maximum(a, np.maximum(f * .8, rim * .45))
    _save(tone(lin('5b4631')[None, None], 1 + .1 * fb('c', 1., .02)), a * u(1.4 + fb('b', 1.3, .1)) * _edge(X, Y, .04), .93, h=h + .0004 * fb('f', 1.2, .03) * a, crop=(.5, 1.6), tags=['dirt', 'mud', 'track'], notes='A left and a right shoe print, one pace')

# ---------- bullet holes
def _hole(name, size, fn, notes, tags): X, Y = _b(name, size, 1024); r = np.hypot(X, Y); th = np.arctan2(Y, X); c, a, ro, me, h = fn(X, Y, r, th); _save(c, a * _edge(X, Y, .06), ro, me, h, tags=['bullet', *tags], notes=notes)
def _bh_masonry(core, face, rim, R):
    def f(X, Y, r, th): q = r / R * (1 + .09 * fb('a', 1.6, .05, .001) + .10 * np.sin(th * 3 + 1) + .06 * np.sin(th * 7)); cr = sm(1.02, .96, q); bowl = np.sqrt(np.clip(1 - q * q, 0, 1)); hole = sm(.0062, .0050, r + .0004 * fb('h', 1.5, .01)); n = fb('n', .9, .012); c = tone(mix(core, face, np.clip(q * .8, 0, 1)), 1 + .16 * n); c = mix(c, '0b0908', hole); dust = np.exp(-np.maximum(q - 1, 0) / .8) * .5 * u(fb('d', 1.2, .03)); a = np.maximum(cr, dust); c = np.where((cr > .5)[..., None], c, lin(rim)); return c, a, .96, 0, -cr * bowl * R * .42 + cr * .0009 * n - hole * .010
    return f
def decal_bullet_brick(): _hole('decal_bullet_brick', .16, _bh_masonry('7a4030', '94583f', 'ab8a78', .026), 'Crater in brick, fresh orange core and dust', ['brick'])
def decal_bullet_concrete(): _hole('decal_bullet_concrete', .20, _bh_masonry('a39c8e', 'b9b2a3', 'c5bfb2', .034), 'Crater in concrete or stone', ['concrete', 'stone'])
def decal_bullet_plaster(): _hole('decal_bullet_plaster', .20, _bh_masonry('93866e', 'cfc6b2', 'dcd5c6', .028), 'Hole in plaster with the brown coat showing', ['plaster'])
def decal_bullet_wood():
    """Entry hole in boards; grain runs along x."""
    def f(X, Y, r, th): q = np.hypot(X * .85, Y); hole = sm(.0053, .0045, q + .0004 * fb('h', 1.5, .012)); sp = np.exp(-np.abs(Y + .0008 * fb('w', 1.4, .03, ax=5)) / (.0050 + .0 * X)) * np.exp(-np.abs(X) / .030); fibre = u(fb('f', .6, .008, None, ax=18) * 2.2); tear = sm(.32, .5, sp * (.55 + .7 * fibre)); c = tone(mix('b08a5c', 'd0ac7c', fibre), 1 + .1 * fb('s', .7, .01)); c = mix(c, '080605', hole); return c, np.maximum(hole, tear * .95), .88, 0, -hole * .012 - tear * .0012 * (1 - fibre) + np.exp(-((q - .0068) / .0014) ** 2) * .0007
    _hole('decal_bullet_wood', .12, f, decal_bullet_wood.__doc__, ['wood'])
def decal_bullet_metal():
    """Hole in painted sheet steel: dished in, paint flaked in a ring, bare bright rim."""
    def f(X, Y, r, th): w = 1 + .05 * fb('a', 1.3, .03, .001); hole = sm(.0060, .0054, r * w); fl = sm(1.05, .97, r / (.0145 + .0035 * np.sin(th * 5 + 1) + .0022 * np.sin(th * 11)) * w); br = tone(lin('a9a59d')[None, None], 1 + .1 * fb('b', .8, .01)); rs = u(fb('r', 1.2, .01) * 1.5 - .6) * sm(.006, .014, r); c = mix(br, '6b3b22', rs * .8); c = mix(c, '060505', hole); dent = np.exp(-(r / .014) ** 2); return c, np.maximum(hole, fl), .38 + .4 * rs, (1 - hole) * (1 - rs) * fl, -dent * .0055 - hole * .004
    _hole('decal_bullet_metal', .10, f, decal_bullet_metal.__doc__, ['metal', 'vehicle'])
def decal_bullet_glass():
    """Clean hole with radial and ring cracks in plate glass."""
    X, Y = _b('decal_bullet_glass', .5); r = np.hypot(X, Y); g = rng('g'); P = []; n = 19; an = np.sort(g.uniform(0, 6.283, n)); ln = g.uniform(.07, .235, n); rays = [np.array([[np.cos(a + .10 * np.sin(t * 30 + i) * t) * t, np.sin(a + .10 * np.sin(t * 30 + i) * t) * t] for t in np.linspace(.004, L, 40)]) for i, (a, L) in enumerate(zip(an, ln))]; P += [(q, np.linspace(1.3, .35, 40)) for q in rays]
    for rr in (.016, .030, .052, .086, .13):
        for i in range(n):
            j = (i + 1) % n
            if min(ln[i], ln[j]) > rr * 1.05 and g.random() < .9 - rr * 3.5: a0, a1 = an[i], an[j] + (6.283 if j == 0 else 0); t = np.linspace(0, 1, 12); R = rr * (1 + g.normal(0, .06)) * (1 - .10 * np.sin(t * np.pi)); a = a0 + (a1 - a0) * t; P.append((np.stack([np.cos(a) * R, np.sin(a) * R], -1), np.full(12, .6)))
    m = _lines(P, X, Y, .0011); hole = sm(.0056, .0048, r + .0008 * fb('h', 1.2, .01)); fr = np.exp(-((r - .008) / .005) ** 2) * u(fb('f', .8, .006) * 2.5); a = np.clip(np.maximum(m * .8, fr * .85), 0, 1); c = mix(lin('c6cfcd')[None, None], '050505', hole); _save(c, np.maximum(a, hole) * _edge(X, Y, .03), np.where(hole > .5, .9, .22), h=m * .0004 - hole * .001, tags=['bullet', 'glass'], notes=decal_bullet_glass.__doc__)

# ---------- paper
F = {'serif': 'dejavu/DejaVuSerif-Bold.ttf', 'sans': 'freefont/FreeSansBold.ttf', 'text': 'liberation/LiberationSerif-Regular.ttf', 'textb': 'liberation/LiberationSerif-Bold.ttf', 'mono': 'liberation/LiberationMono-Bold.ttf'}
class _Sheet:
    """Letterpress sheet: ink masks per colour, text squeezed or stretched to the line like wood type."""
    def __init__(s, w, h, px=2000): s.k = px / h; s.w, s.h = int(w * s.k), px; s.ink = {}
    def layer(s, c):
        if c not in s.ink: s.ink[c] = Image.new('L', (s.w, s.h)); 
        return s.ink[c]
    def text(s, t, y, h, font='serif', c='1d1915', fill=.86, x=.5, stretch=True, maxs=1.6):
        f = ImageFont.truetype('/usr/share/fonts/truetype/' + F[font], 200); b = f.getbbox(t); im = Image.new('L', (b[2] - b[0] + 8, b[3] - b[1] + 8)); ImageDraw.Draw(im).text((4 - b[0], 4 - b[1]), t, 255, font=f); H = int(h * s.h); W_ = im.width * H / im.height; tgt = fill * s.w
        if stretch: W_ = min(tgt, W_ * maxs)
        else: W_ = min(tgt, W_)
        im = im.resize((max(1, int(W_)), H), Image.LANCZOS); L = s.layer(c); X = int(x * s.w - W_ / 2); L.paste(255, (X, int(y * s.h)), im)
    def rule(s, y, th=.003, c='1d1915', m=.07): ImageDraw.Draw(s.layer(c)).rectangle([m * s.w, y * s.h, (1 - m) * s.w, (y + th) * s.h], 255)
    def border(s, c='1d1915', m=.035, th=.006, gap=.010):
        d = ImageDraw.Draw(s.layer(c)); a = m * s.w; t = max(2, int(th * s.w)); d.rectangle([a, a, s.w - a, s.h - a], outline=255, width=t); g = a + gap * s.w + t; d.rectangle([g, g, s.w - g, s.h - g], outline=255, width=max(1, t // 3))
    def para(s, t, y, h, c='1d1915', n=52, font='text'):
        import textwrap
        for i, q in enumerate(textwrap.wrap(t, n)): s.text(q, y + i * h * 1.35, h * (1.0 if any(ch in q for ch in 'gpqyj,') else .85), font, c, .84, stretch=False)
def _poster(name, w, h, draw, paper=('b59a68', 'cdb685', 'dccba0'), notes='', tear=.18):
    S = _Sheet(w, h); draw(S); L = max(w, h) * 1.04; _b(name, L); n = mtl.N; x, y = xy(); X, Y = np.broadcast_arrays(x - L / 2, y - L / 2); m = fb('m', 1.6, .3, .003); s = fb('s', .6, .003); fib = np.clip(strokes('f', 26000, .003, .00012, spread=9, bend=1.), 0, 1.5); c = ramp(.5 + .16 * m + .04 * s, (0, paper[0]), (.5, paper[1]), (1, paper[2])); c = tone(c, 1 - .04 * fib)
    wr = fb('wr', 1.8, .25, .006); u_ = np.clip((X / w + .5) + .0012 * m, 0, 1) * (S.w - 1); v_ = np.clip((.5 - Y / h) + .0010 * wr, 0, 1) * (S.h - 1); drop = 1 - .55 * sm(.6, 2., fb('dry', .7, .006, .0008) + .5 * m)
    for col, im in S.ink.items(): a = np.asarray(im, 'f4') / 255; i, j = u_.astype(int), v_.astype(int); fx, fy = u_ - i, v_ - j; i1, j1 = np.minimum(i + 1, S.w - 1), np.minimum(j + 1, S.h - 1); q = (a[j, i] * (1 - fx) + a[j, i1] * fx) * (1 - fy) + (a[j1, i] * (1 - fx) + a[j1, i1] * fx) * fy; c = mix(c, tone(lin(col)[None, None], 1 + .1 * s), q * drop * .92)
    ed = np.minimum(w / 2 - np.abs(X), h / 2 - np.abs(Y)); co = np.hypot(w / 2 - np.abs(X), h / 2 - np.abs(Y)); q = ed + .0010 * s + np.minimum(0, .006 * fb('te', 1.4, .12, .001) + .007) * np.exp(-np.maximum(ed, 0) / .03) - tear * .055 * np.exp(-co / .05) * np.clip(fb('co', 1.7, .3, .02) + .6, 0, 2); al = sm(-.0002, .0010, q); fray = np.exp(-np.maximum(q, 0) / .0025) * al
    fold = np.maximum(np.exp(-np.abs(X + .0008 * wr) / .0009), np.maximum(np.exp(-np.abs(Y - h / 6) / .0009), np.exp(-np.abs(Y + h / 6) / .0009))); st = run(np.maximum(0, fb('d', 1.3, .2, .004, ay=.3) - 1.), .25); c = mix(c, 'd8ccb0', fold * .45 + fray * .5); c = mix(c, '6b5130', np.clip(st * .6 + .10 * u(m * 2), 0, .6)); tk = 0 * X
    for sx in (-1, 1): r = np.hypot(X - sx * (w / 2 - .014), Y - (h / 2 - .014)); tk = np.maximum(tk, sm(.0048, .0042, r)); c = mix(c, '6a3d20', np.exp(-(r / .010) ** 2) * .5)
    c = mix(c, '3e332b', tk); _save(c, np.maximum(al, tk), np.where(tk > .5, .5, .86), tk * .7, h=al * (.0004 + .0009 * np.maximum(wr, -1) * np.exp(-np.maximum(q, 0) / .05) + .00022 * wr) - fold * .0002 + tk * .0008, crop=(w * 1.03, h * 1.02), tags=['poster', 'paper', 'wall'], notes=notes)
def poster_wanted():
    def d(S):
        S.border(); S.text('WANTED', .045, .125, 'serif'); S.text('FOR BANK ROBBERY', .185, .042, 'sans'); S.rule(.238); im = Image.new('L', (700, 820)); q = ImageDraw.Draw(im); q.rectangle([0, 0, 699, 819], fill=70); q.ellipse([215, 190, 485, 560], fill=150); q.rectangle([285, 500, 415, 640], fill=150); q.polygon([(60, 820), (110, 660), (290, 600), (350, 660), (410, 600), (590, 660), (640, 820)], fill=215); q.polygon([(290, 600), (350, 760), (410, 600)], fill=60); q.ellipse([120, 215, 580, 305], fill=235); q.polygon([(215, 260), (245, 95), (350, 118), (455, 95), (485, 260)], fill=235); q.rectangle([222, 215, 478, 245], fill=250); q.polygon([(215, 285), (485, 285), (470, 370), (230, 370)], fill=205); a = np.asarray(im.resize((700, 820)), 'f4') / 255
        from PIL import ImageFilter; a = np.asarray(im.filter(ImageFilter.GaussianBlur(9)), 'f4') / 255; yy, xx = np.mgrid[0:820, 0:700]; p = 8.; sc = .5 + .25 * (np.cos((xx + yy) * 2 * np.pi / p / 1.414) + np.cos((xx - yy) * 2 * np.pi / p / 1.414)); ht = Image.fromarray(((sc < a * 1.05 - .02) * 255).astype('u1')); W_ = int(S.w * .46); ht = ht.resize((W_, int(W_ * 820 / 700)), Image.LANCZOS); S.layer('1d1915').paste(ht, (int(S.w * .27), int(S.h * .255)))
        S.text('UNKNOWN MAN', .640, .030, 'sans', fill=.5); S.text('Age about 25. 5 feet 9. Slight build. Limps.', .682, .021, 'text', fill=.8); S.rule(.714, .002); S.text('$500 REWARD', .728, .078, 'serif', fill=.88); S.para('For information leading to arrest. This man is ARMED AND DANGEROUS. Do not approach. Wire or telephone the nearest sheriff, collect.', .822, .020, n=58); S.text('Issued by order of the County Sheriff, 1933', .925, .020, 'textb', fill=.8, stretch=False)
    _poster('poster_wanted', .30, .42, d, notes='Generic wanted sheet with a halftone silhouette; no real person')
def poster_dance():
    def d(S): S.border('7a2a20'); S.text('DANCE', .05, .17, 'sans', '7a2a20'); S.text('EVERY SATURDAY NIGHT', .245, .045, 'serif'); S.rule(.305); S.text('TEN PIECE ORCHESTRA', .325, .040, 'sans'); S.text('SLIM & HIS', .395, .060, 'serif', fill=.6); S.text('RED RIVER RAMBLERS', .470, .075, 'sans', '7a2a20'); S.text('Fiddle  -  Horns  -  Hot Piano', .565, .034, 'textb', stretch=False); S.rule(.620); S.text('GENTS 35c', .645, .060, 'serif', fill=.55); S.text('LADIES FREE', .725, .060, 'serif', fill=.62, c='7a2a20'); S.text('Barbecue and Cold Drinks on the Grounds', .815, .028, 'text', stretch=False); S.text('NO FIREARMS ON THE FLOOR', .880, .032, 'sans', fill=.7)
    _poster('poster_dance', .36, .56, d, notes='Two-colour dance bill')
def poster_boxing():
    def d(S): S.border(); S.text('BOXING', .05, .14, 'sans'); S.text('FRIDAY NIGHT  8:15 SHARP', .215, .036, 'textb'); S.rule(.270); S.text('KID MORALES', .29, .075, 'serif', '7a2a20'); S.text('- versus -', .378, .030, 'textb', stretch=False); S.text('DUTCH HALLORAN', .420, .075, 'serif', '7a2a20'); S.text('10 ROUNDS', .515, .060, 'sans', fill=.6); S.rule(.595); S.text('THREE FAST PRELIMINARIES', .615, .032, 'sans'); S.text('Battling Joe Tibbs  v.  Red Kessler', .665, .028, 'text', stretch=False); S.text('Sailor Finn  v.  Young Pruitt', .710, .028, 'text', stretch=False); S.rule(.760); S.text('DEEP ELLUM ATHLETIC CLUB', .780, .045, 'serif'); S.text('RINGSIDE $1.10      GALLERY 40c', .850, .036, 'sans')
    _poster('poster_boxing', .36, .56, d, paper=('b0a07c', 'c9bb97', 'dacfaf'), notes='Fight card')
def poster_auction():
    def d(S): S.border(); S.text('FARM AUCTION', .045, .105, 'serif'); S.text('BY ORDER OF THE BANK', .165, .034, 'sans', fill=.7); S.rule(.215); S.para('Being unable to meet the mortgage, the undersigned will sell at public outcry on the premises, 4 miles north of town, the following:', .235, .022, n=60); S.text('12 MULES & HORSES', .375, .045, 'sans'); S.text('7 MILCH COWS', .432, .045, 'sans', fill=.6); S.text('WAGONS, PLOWS, HARNESS', .489, .045, 'sans'); S.text('ALL HOUSEHOLD GOODS', .546, .045, 'sans'); S.rule(.610); S.text('160 ACRES', .628, .090, 'serif', fill=.75); S.text('more or less, with dwelling and well', .735, .026, 'text', stretch=False); S.rule(.780); S.text('TERMS: CASH', .800, .055, 'serif', fill=.7); S.text('Lunch served by the Ladies Aid', .880, .026, 'textb', stretch=False)
    _poster('poster_auction', .34, .50, d, notes='Foreclosure sale bill for the dust country')
def poster_revival():
    def d(S): S.border('27364f'); S.text('OLD-TIME', .05, .055, 'sans', '27364f', .55); S.text('REVIVAL', .12, .15, 'serif', '27364f'); S.text('IN THE BIG TENT', .295, .045, 'sans'); S.rule(.36); S.text('BRO. JOSIAH PIKE', .38, .070, 'serif'); S.text('"IS THE DUST A JUDGMENT?"', .475, .045, 'textb', '7a2a20'); S.rule(.545); S.text('SINGING  -  PRAYER  -  HEALING', .565, .034, 'sans'); S.text('NIGHTLY AT 7', .625, .060, 'serif', fill=.7); S.text('ALL WELCOME', .715, .070, 'sans', '27364f', .7); S.text('Bring a wet cloth if the wind is up', .820, .028, 'text', stretch=False); S.text('Free will offering', .870, .028, 'textb', stretch=False)
    _poster('poster_revival', .36, .54, d, notes='Tabernacle revival bill, Boise City')
def poster_tonic():
    def d(S): S.border('4b5a2c'); S.text("DR. AMBLE'S", .06, .070, 'serif', '7a2a20', .7); S.text('IRON TONIC', .145, .130, 'sans', '4b5a2c'); S.rule(.30, .004, '7a2a20'); S.text('For Tired Blood, Weak Nerves,', .325, .036, 'textb', stretch=False); S.text('Dust Cough and Low Spirits', .375, .036, 'textb', stretch=False); q = ImageDraw.Draw(S.layer('4b5a2c')); w, h = S.w, S.h; q.rounded_rectangle([.38 * w, .52 * h, .62 * w, .82 * h], 30, outline=255, width=9); q.rectangle([.45 * w, .445 * h, .55 * w, .52 * h], outline=255, width=9); q.rectangle([.44 * w, .43 * h, .56 * w, .452 * h], fill=255); q.rectangle([.38 * w, .60 * h, .62 * w, .74 * h], fill=255); S.text('75c', .57, .06, 'serif', '7a2a20', .2, x=.20); S.text('75c', .57, .06, 'serif', '7a2a20', .2, x=.80); S.text('A SPOONFUL AND YOU ARE UP', .85, .034, 'sans'); S.text('AT ALL GOOD DRUGGISTS', .90, .034, 'sans', fill=.7)
    _poster('poster_tonic', .40, .56, d, paper=('b39a62', 'cdb47a', 'dcc896'), notes='Invented patent medicine')
def poster_union():
    def d(S): S.text('MINERS!', .05, .16, 'sans', '7a2a20', .92); S.text('MASS MEETING', .245, .085, 'serif', fill=.92); S.rule(.35, .008); S.text('SUNDAY 2 P.M.', .375, .070, 'sans'); S.text('UNION HALL, JOPLIN', .465, .060, 'serif', fill=.92); S.para('Wages cut twice since Christmas. The dust is killing us. The company says there is no money. Come and hear what the books say.', .56, .028, n=46); S.rule(.755, .004); S.text('STAND TOGETHER', .775, .085, 'sans', '7a2a20', .92); S.text('Bring your brother.', .89, .036, 'textb', stretch=False)
    _poster('poster_union', .36, .54, d, paper=('b7ab8d', 'd0c5a8', 'dfd7be'), notes="Miners' union handbill, Joplin")
