"""What covers the ground: farm fields, fences, landscape paint, cover classes, and every tree, bush and rock."""
import numpy as np
from scipy.ndimage import gaussian_filter
import geo, num
from num import ss

LAYERS = ['Grass_Lush', 'Grass_Dry', 'Soil_Red', 'Soil_Brown', 'Mud', 'Sand', 'Gravel', 'Rock', 'Leaf_Litter', 'Pine_Needles', 'Field', 'Packed']
COVER = ['bare', 'road', 'water', 'town', 'prairie', 'dust', 'meadow', 'cotton', 'corn', 'wheat', 'hay', 'oak_wood', 'pine_wood', 'swamp', 'riverbank', 'scrub', 'dune', 'rock', 'yard', 'ploughed', 'verge', 'blown_field', 'pasture', 'orchard', 'bed_shallow']
CV = {n: i for i, n in enumerate(COVER)}; ROWS_EW = 64                    # added to a crop class when its rows run east-west
SPECIES = ['live_oak', 'post_oak', 'cottonwood', 'pecan', 'loblolly', 'cypress', 'mesquite', 'orchard', 'dead', 'sapling', 'hardwood_bush', 'sage', 'palmetto', 'bramble', 'tumbleweed', 'yucca', 'boulder', 'ledge_rock', 'log', 'stump', 'cedar']
SP = {n: i for i, n in enumerate(SPECIES)}
CROPS = dict(texas=('cotton cotton corn pasture pasture hay ploughed'), oklahoma=('wheat wheat blown_field blown_field blown_field ploughed pasture'), missouri=('corn hay pasture pasture'), arkansas=('corn hay pasture orchard'), louisiana=('cotton cotton corn pasture pasture'))

def fields(H, slope, taken, m, log):
    rng = np.random.default_rng(1932); out = []; E = geo.HALF - 60; x = -E; box = lambda a, x0, z0, x1, z1: a[int(z0 + geo.HALF):int(z1 + geo.HALF), int(x0 + geo.HALF):int(x1 + geo.HALF)][::4, ::4]
    while x < E - 60:
        w = rng.uniform(85, 165); z = -E + rng.uniform(0, 40)
        while z < E - 60:
            h = rng.uniform(80, 190); x1, z1 = min(x + w, E), min(z + h, E); r = geo.region((x + x1) / 2, (z + z1) / 2); a = box(slope, x, z, x1, z1); t = box(taken, x, z, x1, z1); oz = box(m['ozark'], x, z, x1, z1).mean(); p = dict(texas=.62, oklahoma=.7, missouri=.4, arkansas=.3, louisiana=.36)[r] * (1 - .55 * oz)
            if box(m['west'], x, z, x1, z1).mean() > .5: p *= .35
            if rng.random() < p and a.size and np.percentile(a, 85) < .13 and t.mean() < .3: ks = CROPS[r].split(); out.append(dict(id='field_%03d' % len(out), crop=ks[int(rng.integers(len(ks)))], x0=x + 2.5, z0=z + 2.5, x1=x1 - 2.5, z1=z1 - 2.5, ew=bool(rng.random() < .5), region=r))
            else: rng.random(2)
            z = z1
        x += w
    log('%d fields' % len(out)); return out

def fences(F, H, block):
    out = []; rng = np.random.default_rng(77)
    for f in F:
        for side, (a, b) in enumerate((((f['x0'], f['z0']), (f['x1'], f['z0'])), ((f['x1'], f['z0']), (f['x1'], f['z1'])), ((f['x1'], f['z1']), (f['x0'], f['z1'])), ((f['x0'], f['z1']), (f['x0'], f['z0'])))):
            if rng.random() > dict(pasture=.95, wheat=.45, blown_field=.5, cotton=.3, corn=.3, hay=.45, ploughed=.25, orchard=.6).get(f['crop'], .4): continue
            a, b = np.array(a), np.array(b); n = int(np.hypot(*(b - a)) / 3.6); p = a + (b - a) * np.linspace(0, 1, n + 1)[:, None]; p += np.stack([np.sin(np.arange(n + 1) * .31 + side), np.cos(np.arange(n + 1) * .27)], 1) * .18; bad = num.sample(block, p[:, 0], p[:, 1], geo.HALF) > .05; i = 0
            kind = 'half_buried' if f['region'] == 'oklahoma' and f['crop'] in ('blown_field', 'wheat', 'ploughed') and f['x0'] < -500 else 'split_rail' if f['region'] in ('missouri', 'arkansas') else 'barbed_wire'
            while i <= n:
                if not bad[i]:
                    j = i
                    while j + 1 <= n and not bad[j + 1]: j += 1
                    if j - i >= 4: q = p[i:j + 1]; out.append(dict(id='fence_%04d' % len(out), kind=kind, pts=np.column_stack([q, num.sample(H, q[:, 0], q[:, 1], geo.HALF)])))
                    i = j + 1
                else: i += 1
    return out

def ground_strip(A, m):
    """Paint layers, cover classes and plant densities of one strip of the map. A: full-size inputs cut to the strip, m: region masks."""
    half = lambda a: np.asarray(a).astype(np.float16); X, Z, base, crop, slope, road, ditch, rail_d, pad_d, on_lot, zid, water, wet, shore, colr, sw, town, pdist, n1, n2, n3, dune, wall = (A[k] for k in "X, Z, base, crop, slope, road, ditch, rail_d, pad_d, on_lot, zid, water, wet, shore, colr, sw, town, pdist, n1, n2, n3, dune, wall".split(', '))
    farm = base > 0; open_ = farm | on_lot | (road < 2.2) | (rail_d < 5) | water
    oak = m['ozark'] * ss(-.42, -.08, n3 + .3 * n1); pine = m['east'] * (1 - m['ozark']) * ss(-.38, -.02, n3 * .9 + .35 * n1); rip = ss(34, 6, shore) * (shore > -1) * (1 - .92 * m['dust']) * ss(-.45, .1, n1 + .25); grove = ss(.24, .42, n3 + .25 * n1) * (1 - m['ozark']) * (1 - m['east']) * (1 - m['dust']) * (1 - .6 * m['plains'])
    clear_of = half(~open_ * ss(1.5, 7, road) * ss(0, 5, pad_d) * np.where(town, np.float32(.12), np.float32(1))); oak, pine, rip, grove = (half(a * clear_of) for a in (oak, pine, rip, grove)); del clear_of, open_
    rocky = ss(.62, 1.0, slope + .18 * n2) * np.clip(m['ozark'] + m['west'] + .25, 0, 1); q = np.hypot((X - 1565) / 1.25, Z + 1612) < 84; rocky = half(np.where(q, np.float32(.92), rocky)); mesa = np.zeros(base.shape, np.float32)
    for x, z, r, h in geo.MESAS: mesa = np.maximum(mesa, ss(1.5, .9, np.hypot(X - x, Z - z) / r))
    W = np.zeros((len(LAYERS), *base.shape), np.uint16); LI = {k: i for i, k in enumerate(LAYERS)}
    def over(k, a): num.paint(W, LI[k], np.asarray(a, np.float32))
    lush = np.clip(m['ozark'] + m['east'] + .5 * ss(60, 10, shore) + .18 * n3 - .5 * m['dust'], 0, 1); W[0] = np.asarray(lush, np.float32) * 65535; W[1] = 65535 - W[0]; red = np.clip(ss(-700, -100, Z) * ss(420, -60, Z) + .8 * m['west'] + .3 * ss(1200, 300, Z) * (1 - m['east']), 0, 1)
    patch = ss(.12, .5, n2 + .55 * n1); over('Soil_Red', patch * red * .75); over('Soil_Brown', patch * (1 - red) * .5 * (1 - .6 * m['east'])); over('Soil_Brown', m['dust'] * .5); over('Sand', m['dust'] * ss(-.15, .4, n1 + .4 * n2) * .85); over('Sand', ss(.05, .5, dune))
    over('Leaf_Litter', np.maximum(oak * .9, np.maximum(rip * .55, grove * .5)) * ss(-.5, .1, n2 + .2)); over('Pine_Needles', pine * .92 * ss(-.55, 0, n2 + .15)); gul = ss(.28, .55, slope); over('Soil_Red', gul * red * .8); over('Soil_Brown', gul * (1 - red) * .45); over('Soil_Red', mesa * .7); over('Rock', rocky)
    for x, z, r, h in geo.CHAT_PILES: over('Gravel', ss(1.12, .92, np.hypot(X - x, Z - z) / r))
    for k, lay, a in (('cotton', 'Field', .95), ('corn', 'Field', .95), ('ploughed', 'Field', 1), ('blown_field', 'Field', .6), ('blown_field', 'Sand', .55), ('wheat', 'Soil_Brown', .6), ('hay', 'Grass_Dry', .7), ('orchard', 'Grass_Lush', .6)): over(lay, (base == CV[k]) * a * (.75 + .5 * ss(-.4, .4, n2)))
    over('Mud', sw * .75); bank = ss(4.5, .5, shore + 1.2 * n2); over('Mud', bank * (colr != 2) * .8 * (shore < 6)); over('Gravel', bank * (colr == 2) * .75 * (shore < 6)); bed = shore < .3
    over('Sand', bed * (colr == 0) * .95); over('Mud', bed * ((colr == 1) | (colr == 3)) * .97); over('Gravel', bed * (colr == 2) * .85); over('Rock', bed * (colr == 2) * ss(.1, .4, n2) * .6); over('Sand', (shore < 3) * (colr == 0) * ss(.0, .3, n2 + .2) * .8)
    rural = np.where(ditch > .1, 1., 0.); over('Soil_Brown', ss(1.6, .2, road) * .85); over('Gravel', ss(.9, -.2, road) * (ditch > .45) * .9); over('Grass_Dry', ss(1.2, 2.2, road) * ss(4.2, 3., road) * rural * .55 * (1 - m['dust'])); over('Packed', (road < .4) * (rural < .5))
    green = (town | (on_lot & (zid > 0))) & (road > .3) & (shore > 6); over('Grass_Lush', green * ss(-.45, .25, n1 + .3 * n2) * .6 * (1 - m['dust'])); over('Gravel', ss(5.2, 3.6, rail_d)); over('Packed', ss(.95, .3, pdist + .25 * n2) * .85); yard = town & (road > .3) & ~on_lot & (shore > 6);
    over('Packed', on_lot * np.select([zid == 0, zid == 1, zid == 2, zid == 3], [.9, .1 + .5 * ss(.05, .4, n2), .04, .45 + .4 * ss(-.1, .3, n2)], .35 + .4 * ss(-.05, .3, n2))); over('Packed', yard * ss(.05, .5, n2) * .6); over('Soil_Brown', ss(1.3, .35, wall + .5 * n2) * (wall < 3) * .8); over('Packed', ss(.95, .3, pdist + .2 * n2) * .9)
    C = np.full(base.shape, CV['prairie'], np.uint8); put = lambda k, c: np.place(C, c, CV[k]); put('meadow', lush > .55); put('dust', (m['dust'] > .45)); put('dune', W[5] > .72 * 65535); put('scrub', (m['west'] > .5) & (n1 > -.1)); put('oak_wood', np.maximum(oak, grove) > .35); put('pine_wood', pine > .4); put('riverbank', (rip > .3) | ((shore < 7) & (shore > 0))); put('rock', rocky > .6)
    C = np.where(crop > 0, crop, C); put('yard', yard | (on_lot & (zid > 0))); put('verge', (road < 4.4) & (rural > 0) & ~farm & (m['dust'] < .5)); put('swamp', (sw > .3) & ~water); put('town', on_lot & (zid == 0)); put('bare', (road < .8) & (road > -.1) | (rail_d < 4) | (pdist < .7) | (W[6] > .8 * 65535)); put('road', (road < 0) | (wall < .45)); put('water', water & (wet > .5)); put('bed_shallow', water & (wet <= .5)); put('swamp', water & (sw > .4) & (wet < .5))
    s = W.sum(0, dtype=np.float32); out = np.stack([np.floor(w * (255. / s)).astype(np.uint8) for w in W]); top = W.argmax(0); rest = 255 - out.sum(0, dtype=np.int32); np.put_along_axis(out, top[None], (np.take_along_axis(out, top[None], 0) + rest[None]).astype(np.uint8), 0)
    return out, C, dict(oak=oak, pine=pine, rip=rip, grove=grove, rocky=rocky, mesa=half(mesa), yard=half(yard))

def near_walls(walls):
    """Metres from the nearest house, 0 inside; 9 where there is none."""
    n = geo.N; W = np.full((n, n), 9., np.float16)
    for x, z, yaw, w, d in walls:
        r = np.hypot(w, d) / 2 + 3; i0, i1, j0, j1 = (int(np.clip(v, 0, n)) for v in (z - r + geo.HALF, z + r + geo.HALF + 1, x - r + geo.HALF, x + r + geo.HALF + 1)); Z, X = np.mgrid[i0:i1, j0:j1].astype(float) - geo.HALF; a = np.radians(yaw); north, east = -(Z - z), X - x
        u = np.abs(north * np.cos(a) + east * np.sin(a)) - d / 2; v = np.abs(-north * np.sin(a) + east * np.cos(a)) - w / 2; W[i0:i1, j0:j1] = np.minimum(W[i0:i1, j0:j1], np.hypot(np.maximum(u, 0), np.maximum(v, 0)))
    return W

def make(H, net, rail, rv, L, walls, feet, pad_d, pad_i, road, ditch, rail_d, paths, bridges, m, extra, log):
    """road: metres outside the carriageway and pavement. ditch: depth of the ditch of the nearest road."""
    n = geo.N; half = lambda a: np.minimum(a, 6e4).astype(np.float16)                                       # half precision: 25 million samples times forty masks
    one = lambda w, s, **k: half(num.fbm(n, 1., geo.HALF, w, s, **k)); gz, gx = np.gradient(H); slope = np.hypot(gx, gz).astype(np.float32); del gx, gz; soft = half(gaussian_filter(slope, 3)); slope = half(slope); road, ditch, rail_d, pad_d = map(half, (road, ditch, rail_d, pad_d))
    g = (-geo.HALF + np.arange(n)).astype(np.float32); X, Z = np.broadcast_to(g[None], (n, n)), np.broadcast_to(g[:, None], (n, n))
    RD = np.full((n, n), 1e9, np.float32); RT = np.zeros((3, n, n), np.float32); kinds = {'red': 0, 'brown': 1, 'green': 2, 'bayou': 3}
    for r in rv: c = r['line']; num.stamp(RD, RT, c[:, :2].astype(np.float32), np.stack([c[:, 2], c[:, 3], np.full(len(c), kinds[r['color']])], 1).astype(np.float32), geo.HALF, 1., 75)
    lev = np.where(RD < RT[1] + 6, RT[0], -99.); sw = np.zeros((n, n), np.float32); colr = np.round(RT[2]).astype(np.int8); lk = np.full((n, n), 1e3, np.float32)
    import terrain
    for l in geo.LAKES:
        R = int(max(l['rx'], l['rz']) * 1.35 + 40); i, j = int(l['z'] + geo.HALF), int(l['x'] + geo.HALF); s = np.s_[max(0, i - R):i + R, max(0, j - R):j + R]; e = (terrain.ellipse(l, X[s], Z[s]) - 1) * (l['rx'] + l['rz']) / 2; q = e < (30 if l.get('swamp') else 3); lev[s] = np.where(q, np.maximum(lev[s], l['level']), lev[s]); lk[s] = np.minimum(lk[s], e); colr[s] = np.where(e < 25, kinds[l['color']], colr[s])
        if l.get('swamp'): sw[s] = np.maximum(sw[s], ss(38, 0, e))
    shore = np.minimum(np.maximum(RD - RT[1], -20) + (RD > 1e8) * 1e3, lk); shore = half(shore); wet = half(np.maximum(lev - H, -99)); lev = half(lev); del lk; water = (wet > .02) & (shore < 6 + 30 * (sw > 0)); 
    td = np.full((n, n), 1e9, np.float32); [num.stamp(td, np.zeros((0, n, n), np.float32), e['pts'][:, :2].astype(np.float32), np.zeros((len(e['pts']), 0), np.float32), geo.HALF, 1., 75) for e in net.edges if e.get('town')]; town = td < 47 + 26 * one(48, 208, octaves=4); del td
    pdist = np.full((n, n), 1e9, np.float32); [num.stamp(pdist, np.zeros((0, n, n), np.float32), p['pts'][:, :2].astype(np.float32), np.zeros((len(p['pts']), 0), np.float32), geo.HALF, 1., 5) for p in paths + [dict(pts=q) for q in feet]]; wall = near_walls(walls)
    on_lot = pad_d < .5; taken = (road < 5) | (rail_d < 7) | (shore < 9) | (pad_d < 6) | town | (np.hypot(X - 1565, Z + 1612) < 95) 
    for x, z, r, h in geo.CHAT_PILES + geo.MESAS: taken |= np.hypot(X - x, Z - z) < r * 1.4
    F = fields(H, soft, taken, m, log); crop = np.zeros((n, n), np.uint8); Fence = fences(F, H, ((road < 3.2) | (rail_d < 6) | (shore < 4) | (pad_d < 1.5) | town | (soft > .4)).astype(np.float32))
    for f in F: s = np.s_[int(f['z0'] + geo.HALF) + 1:int(f['z1'] + geo.HALF), int(f['x0'] + geo.HALF) + 1:int(f['x1'] + geo.HALF)]; crop[s] = CV[f['crop']] + (ROWS_EW if f['ew'] else 0)
    crop[(road < 4.5) | (rail_d < 7) | (shore < 7) | (pad_d < 4) | (soft > .22)] = 0; base = crop & 63; log('paint')
    n1, n2, n3 = one(90, 201, octaves=5), one(26, 202, octaves=4), one(230, 203, octaves=4)
    del RD, RT, taken; dune = half(terrain.upsample(extra['dune'], n)); lz = np.array([0] + [dict(residential=1, mansion=2, shack=3, farm=4).get(l['zone'], 0) for l in L.lots], np.uint8); zone = np.where(on_lot, lz[pad_i], 0).astype(np.uint8)
    out = np.empty((len(LAYERS), n, n), np.uint8); C = np.empty((n, n), np.uint8); plants = {k: np.empty((n, n), np.float16) for k in ('oak', 'pine', 'rip', 'grove', 'rocky', 'mesa', 'yard')}; full = dict(wall=wall, X=X, Z=Z, base=base, crop=crop, slope=slope, road=road, ditch=ditch, rail_d=rail_d, pad_d=pad_d, on_lot=on_lot, zid=zone, water=water, wet=wet, shore=shore, colr=colr, sw=sw, town=town, pdist=pdist, n1=n1, n2=n2, n3=n3, dune=dune)
    for r0 in range(0, n, 400):                                           # in strips, or the masks alone would fill 5 GB
        t = np.s_[r0:min(n, r0 + 400)]; w, k, p = ground_strip({q: v[t] for q, v in full.items()}, {q: v[t] for q, v in m.items()}); out[:, t] = w; C[t] = k
        for q in plants: plants[q][t] = p[q]
    log('plants')
    trees = plant(H, slope, C, dict(plants, sw=sw, dust=m['dust'], west=m['west'], ozark=m['ozark'], east=m['east'], wet=wet, road=road, pdist=pdist, town=town * 1., lot=on_lot * 1., rail=rail_d, pad=pad_d, n2=n2, shore=shore), F, net, bridges); log('%d plants and rocks' % len(trees['x']))
    return dict(weights=out, cover=C, fields=F, fences=Fence, trees=trees, water=water, level=lev, slope=slope)

def plant(H, slope, C, M, F, net, bridges):
    rng = np.random.default_rng(1934); acc = {k: [] for k in ('x', 'z', 'sp', 'scale')}; R = lambda a, x, z: a[np.clip(np.round(z + geo.HALF).astype(int), 0, geo.N - 1), np.clip(np.round(x + geo.HALF).astype(int), 0, geo.N - 1)]
    def layer(step, edge=geo.HALF - 4):
        k = int(2 * edge / step); i, j = np.mgrid[0:k, 0:k]; x = -edge + (j + rng.random((k, k))) * step; z = -edge + (i + rng.random((k, k))) * step; return x.ravel(), z.ravel()
    def add(x, z, p, mix, lo, hi):
        ok = rng.random(len(x)) < p; x, z = x[ok], z[ok]; names = list(mix); w = np.array([mix[q] if np.ndim(mix[q]) == 0 else mix[q][ok] for q in names], dtype=object); w = np.stack([np.broadcast_to(np.asarray(v, float), len(x)) for v in w]) if len(x) else np.zeros((len(names), 0)); c = np.cumsum(w, 0); r = rng.random(len(x)) * np.maximum(c[-1], 1e-9); sp = (r[None] > c).sum(0); acc['x'].append(x); acc['z'].append(z); acc['sp'].append(np.array([SP[q] for q in names], np.uint8)[np.minimum(sp, len(names) - 1)]); acc['scale'].append(lo + (hi - lo) * rng.beta(2, 2, len(x)))
    free = lambda x, z, r=2.5: (R(M['road'], x, z) > r) & (R(M['rail'], x, z) > 5.5) & (R(M['pad'], x, z) > .8) & (R(M['pdist'], x, z) > 1.1) & (R(M['lot'], x, z) == 0)
    x, z = layer(5.2); f = free(x, z, 3.2); g = {k: R(M[k], x, z) for k in ('oak', 'pine', 'rip', 'grove', 'sw', 'dust', 'west', 'ozark', 'wet', 'yard', 'rocky', 'n2')}; dry = g['wet'] < .05; farm = np.isin(R(C, x, z) & 63, [CV[k] for k in ('cotton', 'corn', 'wheat', 'hay', 'ploughed', 'blown_field', 'pasture', 'orchard')]); ok = f & dry & ~farm
    dens = g['oak'] * .74; add(x, z, dens * ok * (g['rocky'] < .7), dict(post_oak=.5, live_oak=.05, pecan=.12, cedar=.2, sapling=.14, dead=.03), .7, 1.25)
    add(x, z, g['pine'] * .78 * ok * (g['sw'] < .4), dict(loblolly=.8, post_oak=.08, sapling=.09, dead=.02, live_oak=.03), .75, 1.25); add(x, z, g['rip'] * .4 * ok * (g['oak'] < .4), dict(cottonwood=.42, pecan=.26, live_oak=.1, sapling=.2, dead=.04), .7, 1.3); add(x, z, g['grove'] * .34 * ok, dict(live_oak=.38, post_oak=.34, pecan=.12, mesquite=.12, dead=.04), .75, 1.25)
    add(x, z, g['sw'] * .4 * f * (g['wet'] < 1.1), dict(cypress=.9, dead=.1), .7, 1.3); add(x, z, .045 * ok * g['west'] * (g['n2'] > -.1), dict(mesquite=.82, cedar=.12, dead=.06), .7, 1.2); lone = .0045 * ok * (1 - g['dust']) * (g['oak'] + g['pine'] + g['grove'] < .1); add(x, z, lone, dict(live_oak=.4, post_oak=.25, mesquite=.25, cottonwood=.1), .8, 1.35); add(x, z, .0022 * ok * g['dust'], dict(dead=1.), .6, 1.1); add(x, z, g['yard'] * .1 * ok, dict(pecan=.4, live_oak=.3, orchard=.2, post_oak=.1), .6, 1.05)
    x, z = layer(3.1); f = free(x, z, 1.8); g = {k: R(M[k], x, z) for k in ('oak', 'pine', 'rip', 'grove', 'sw', 'dust', 'west', 'wet', 'rocky', 'n2', 'yard', 'east')}; farm = np.isin(R(C, x, z) & 63, [CV[k] for k in ('cotton', 'corn', 'wheat', 'hay', 'ploughed', 'blown_field', 'orchard')]); ok = f & (g['wet'] < -.1) & ~farm; clump = ss(-.1, .4, g['n2'])
    add(x, z, (g['oak'] * .2 + g['rip'] * .34 + g['grove'] * .18) * clump * ok, dict(hardwood_bush=.6, bramble=.28, log=.07, stump=.05), .6, 1.3); add(x, z, g['pine'] * .2 * clump * ok, dict(palmetto=.35 * np.ones(len(x)), hardwood_bush=.3, bramble=.22, log=.08, stump=.05), .6, 1.3); add(x, z, g['west'] * .055 * ok, dict(sage=.62, yucca=.28, boulder=.1), .6, 1.3); add(x, z, g['dust'] * .011 * ok, dict(tumbleweed=.6, sage=.3, yucca=.1), .6, 1.2); add(x, z, .004 * ok * (1 - g['dust']) + g['yard'] * .03 * ok, dict(hardwood_bush=.7, bramble=.3), .6, 1.2)
    add(x, z, np.clip(g['rocky'] * .1 + g['oak'] * .012, 0, 1) * (R(M['road'], x, z) > 2.5) * (R(M['pad'], x, z) > 2), dict(boulder=.55, ledge_rock=.45), .4, 1.5)
    for f_ in F:                                                          # hedgerows along some field edges, and orchard rows
        if num.hash01(int(f_['x0']), int(f_['z0']), 9) < .33 and f_['region'] != 'oklahoma':
            k = int(f_['x1'] - f_['x0']) // 4; hx = np.linspace(f_['x0'], f_['x1'], k) + rng.normal(0, .5, k); hz = np.full(k, f_['z0'] - 2.) + rng.normal(0, .6, k); add(hx, hz, .75 * (free(hx, hz) & (R(M['wet'], hx, hz) < -.2)), dict(hardwood_bush=.5, bramble=.25, post_oak=.12, sapling=.13), .7, 1.2)
        if f_['crop'] == 'orchard': a, b = np.mgrid[f_['z0'] + 4:f_['z1'] - 3:6.5, f_['x0'] + 4:f_['x1'] - 3:6.5]; hx, hz = b.ravel(), a.ravel(); hx = hx + rng.normal(0, .15, len(hx)); add(hx, hz, .94 * (free(hx, hz, 4) & (R(M['wet'], hx, hz) < -.2)), dict(orchard=1.), .8, 1.1)
    t = {k: np.concatenate(v) for k, v in acc.items()}; big = t['sp'] < 9; d = np.zeros(len(t['x']), bool)                                          # no two trunks closer than 2.2 m
    o = np.argsort(~big, kind='stable'); cell = {}
    for i in o:
        k = (int(t['x'][i] // 2.2), int(t['z'][i] // 2.2)); hit = False
        for a in (-1, 0, 1):
            for b in (-1, 0, 1):
                for q in cell.get((k[0] + a, k[1] + b), ()): hit |= (t['x'][q] - t['x'][i]) ** 2 + (t['z'][q] - t['z'][i]) ** 2 < (4.8 if big[i] and big[q] else 1.4)
        if hit: d[i] = True
        else: cell.setdefault(k, []).append(i)
    for v in t: t[v] = t[v][~d]
    t['y'] = num.sample(H, t['x'], t['z'], geo.HALF); return t
