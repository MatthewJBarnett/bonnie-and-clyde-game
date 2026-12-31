"""Second set of trees: the open, crooked forms of the Cross Timbers and the prairie, for places where trees.py gave round crowns on bare stems.
Run: tools/blender.sh assets-src/nature/trees2.py <name|all>     Writes nature/tree_*.glb and its own list, nature/catalog_trees_2.json."""
import trees, uelib
from trees import *

NEW = 'catalog_trees_2.json'


def limbs(rng, base, n, out, rise, reach, first=0., k=13, wob=.10, droop=0.):
    """Crooked limbs from the last node of a trunk: they leave low, change their mind on the way and end at different heights."""
    L = []
    for i in range(n):
        a = first + i / n * 6.283 + rng.normal(0, .45); d = np.array([math.cos(a), math.sin(a), 0]); t = np.linspace(0, 1, k)[1:, None]; r = reach * rng.uniform(.6, 1.1); h = rise * rng.uniform(.45, 1.15); s = np.array([-d[1], d[0], 0])
        c = base + d * r * t ** out + Z * (h * t ** 1.1 - droop * t ** 3) + s * r * .22 * np.sin(t * rng.uniform(3.5, 6.5) + rng.random() * 3) * rng.choice([-1, 1]); L.append(c + np.cumsum(rng.normal(0, wob * reach / k, c.shape), 0))
    return L


def masses(rng, ends, n, size, flat=.6, extra=0, spread=0.):
    """Foliage in separate clouds round the ends of the limbs, with sky between them. That is what an open crown is."""
    P = []
    for e in ends:
        for j in range(1 + extra): c = e + rng.normal(0, 1, 3) * [spread, spread, spread * .5] * (j > 0); s = size * rng.uniform(.65, 1.3); m = int(n * rng.uniform(.6, 1.4)); P.append(c + rng.normal(0, 1, (m, 3)) * [s, s, s * flat] * .55)
    return np.concatenate(P)


def oak(rng, v):
    """Post oak. crooked: leaning, forked low, one side heavier. spreading: alone in a field, wide and low. thin: starved, among others."""
    H, R, fork, n, reach, lean, count = dict(crooked=(9., .27, 2.1, 5, 3.9, 1.0, 2000), spreading=(9.5, .40, 2.0, 6, 5.2, .35, 3000), thin=(8.8, .17, 2.6, 5, 2.3, .8, 1150))[v]
    a = rng.random() * 6.28; top = np.array([math.cos(a) * lean, math.sin(a) * lean, fork]); tr = [(trunkline(rng, (0, 0, -.3), top, 9, .16), -1)]
    lead = trunkline(rng, top, top * [1.6, 1.6, 0] + [rng.normal(0, .5), rng.normal(0, .5), H * .82], 20, .5)[1:]; tr.append((lead, 8)); L = limbs(rng, top, n, .85, H * (.5 if v != 'thin' else .62), reach, a); tr += [(c, 8 - (i % 3)) for i, c in enumerate(L)]
    if v == 'thin':
        # Two poor limbs low on the trunk, one each way: without them it is a ball on a stick.
        for k, q in ((3, 1.5), (5, 1.1)): c = limbs(rng, tr[0][0][k], 1, .8, 1.1, 1.9 * q, a + 2.6 * k, 10, .1, .5)[0]; L.append(c); tr.append((c, k))
    ends = [c[-1] for c in L] + [c[7] + Z * .5 for c in L] + [lead[-1], lead[-7] + rng.normal(0, .5, 3), lead[-12] + rng.normal(0, .8, 3)]; A = masses(rng, ends, 70, dict(crooked=.85, spreading=1., thin=.62)[v], .6, 1, 1.35 if v != 'thin' else .9); A = A[A[:, 2] > (1.7 if v != 'thin' else 1.1)]
    pos, par = tree(rng, tr, A, .28, 2.6, .42, (0, 0, -.02), .55); S = finish(pos, par, .006, R, 2.1, 1, .34, .9, rng, .55); hb = height('bark_post_oak'); w = skin(S, .024, .8, hb, .03, rootflare(.4, .35, 5), .03)
    LV = [leafmesh(SH['post_oak'], (.32, .42, .60, .76, .88), True, .12, rng.uniform(0, .2), cell=c, W=.78) for c in range(4)]; L2 = [fan(SH['post_oak'], .78, c, .12, .12, (.42, .64)) for c in range(4)]; T = [spray(rng, LV + L2 * 2, .30, 13, (.10, .17), (30, 85), .15, .45, 2, r=.0032, cluster=2.4) for _ in range(12)]
    D = [dia(.72, c, .62, .1, .12) for c in range(4)] + L2; far = [spray(rng, D, .32, 17, (.12, .19), (30, 85), .15, .45, 2, r=.0032, cluster=2., lite=True) for _ in range(14)]
    f, q = foliate(rng, S, T_(T), .0115, count, (.85, 1.25), .5, .1, far=T_(far), znear=4.); return join([w, f, roots(rng, R * 1.35, 5, 1.2, 0, .8, hb)]), ['bark_post_oak', 'young_grey', 'leaf_post_oak'], S, 'broadleaf dry upland crooked'


def mesquite2(rng, v):
    """Mesquite: several stems from one root, leaning outwards, a flat and feathery crown that begins at the knee."""
    H, R, n, reach, count = dict(thicket=(3.6, .085, 6, 2.5, 900), leaning=(4.6, .13, 3, 3.0, 950))[v]; tr = []; a0 = rng.random() * 6.28; ends = []
    for i in range(n):
        a = a0 + (i / n * 6.283 if v == 'thicket' else i * .8) + rng.normal(0, .25); d = np.array([math.cos(a), math.sin(a), 0]); c = curve(d * R * (1. if i else 0) - Z * .2, d * rng.uniform(.35, .75) + Z, H * rng.uniform(.7, 1.), rng, 15, .15, d * .25 + Z * .25); tr.append((c, -1 if i == 0 else 0)); ends += [c[-1], c[9] + d * .5, c[-1] + d * reach * .3 - Z * .4]
    A = masses(rng, ends, 60, .85, .5, 1, .6); A = A[A[:, 2] > .55]; pos, par = tree(rng, tr, A, .2, 2.2, .3, (0, 0, -.02), .55); S = finish(pos, par, .0035, R, 2.2, 1, .2, 1.3, rng, .7); hb = height('bark_mesquite'); w = skin(S, .02, .6, hb, .016, rootflare(.3, .2, 4), .018, dr=.05)
    L = [rhomb(.30, c) for c in range(4)]; pin = [compound(rng, L, .13, 5, .050, 68, sc=lambda u: 1, term=False, lite=True) for _ in range(4)]; cm = [join([tube([(0, 0, 0), (.035, 0, .004)], [.0011, .0009], 3, (0, 0, 1, 0), 0, .12, cap=False)] + [xf(pin[rng.integers(4)], rotz(s * rng.uniform(.3, .5)), (.035, 0, .004)) for s in (-1, 1)]) for _ in range(5)]
    T = [on_twig(rng, cm, .30, 6, droop=.45, r=.0024) for _ in range(10)]; f, q = foliate(rng, S, T_(T), .0068, count, (1., 1.5), .4, -.1); return join([w, f]), ['bark_mesquite', 'young_red', 'leaf_mesquite'], S, 'thorny dry plains multistem'


def plume(rng, L=.19, n=9):
    """Cedar twig: scale leaves lie so close that a branchlet is one solid green finger. One folded blade of two triangles for each, not one triangle for each scale."""
    c = twigline(rng, L, .08, 4, .5); out = [sliver(c[0], c[-1], .0022)]; B = [dia(.30, k, .38, .30, .12) for k in range(3)]
    for i in range(n):
        q, d = at(c, .06 + .9 * i / n); ph = i * 2.4 + rng.normal(0, .35); s = np.array([0, math.cos(ph), .35 + math.sin(ph) * .8])
        for k in range(2):
            e = nz(d * rng.uniform(.7, 1.1) + s * rng.uniform(.5, .9) + rng.normal(0, .22, 3)); out.append(place(B[rng.integers(3)], q + e * .03 * k, e, nz(Z + rng.normal(0, .6, 3)), L * rng.uniform(.34, .62) * (1.1 - .4 * i / n)))
    out.append(place(B[0], c[-1] - (c[-1] - c[-2]) * .3, c[-1] - c[-2], Z, L * .4)); return join(out)


def cedar(rng, v):
    """Ashe juniper and red cedar: black-green, dense, green down to the grass, never quite a cone."""
    H, W, R, ns, count = dict(a=(5.6, 1.6, .13, 3, 5200), b=(3.4, 1.7, .10, 4, 4200))[v]; tr = []
    for i in range(ns): a = i / ns * 6.283 + rng.normal(0, .3); d = np.array([math.cos(a), math.sin(a), 0]); tr.append((trunkline(rng, d * R * .5 * (i > 0) - Z * .2, d * W * (.18 if v == 'a' else .4) + Z * H * (.93 if i == 0 else rng.uniform(.6, .85)), 16, .14), -1 if i == 0 else 0))
    n = 2600; t = rng.random(n) ** .8; a = rng.random(n) * 6.283; edge = 1 + .26 * np.sin(a * 2 + t * 6 + rng.random() * 6) + .20 * np.sin(a * 3 - t * 13) + .10 * np.sin(a * 7 + t * 21); r = W * np.clip((1 - t) ** (.52 if v == 'a' else .4), .06, 1) * np.minimum(1, .55 + t * 3) * edge * np.sqrt(rng.uniform(.35, 1, n)); A = np.c_[np.cos(a) * r, np.sin(a) * r, .25 + t * (H - .3)]
    pos, par = tree(rng, tr, A, .19, 2., .24, (0, 0, .10), .3); S = finish(pos, par, .0035, R, 2.2, 1, .1, 1., rng, .12); hb = height('bark_cypress'); w = skin(S, .02, .7, hb, .012, rootflare(.35, .25, 5), .02, dr=.05)
    T = [plume(rng) for _ in range(16)]; f, q = foliate(rng, S, T_(T), .0075, count, (.8, 1.3), .45, .35, uprand=.7, side=.7); return join([w, f]), ['bark_cypress', 'young_red', 'leaf_live_oak'], S, 'conifer evergreen dry upland'


def elm(rng, v):
    """Cedar elm: a crooked, narrow tree with small leaves on long twigs that hang."""
    H, R = 11., .24; tr = [(trunkline(rng, (0, 0, -.3), (rng.normal(0, .6), rng.normal(0, .6), H * .9), 30, .35), -1)]; L = []
    for i in range(9): k = 9 + 2 * i; b = tr[0][0][k]; c = limbs(rng, b, 1, .8, H * .16, 3.1 * (1 - .055 * i), i * 2.4, 11, .12, .5)[0]; L.append(c); tr.append((c, k))
    A = masses(rng, [c[-1] for c in L] + [c[5] for c in L] + [tr[0][0][-1], tr[0][0][-5]], 62, .95, .7, 1, .8); A = A[A[:, 2] > 2.3]; pos, par = tree(rng, tr, A, .27, 2.4, .42, (0, 0, -.06), .4); S = finish(pos, par, .0045, R, 2.15, 1, .22, .9, rng, .8); hb = height('bark_pecan'); w = skin(S, .024, .8, hb, .02, rootflare(.4, .35, 5), .03, dr=.08)
    LV = [fan(SH['live_oak'], .5, c, .12, .1) for c in range(4)]; T = [spray(rng, LV, .42, 24, (.045, .07), tilt=.45, sub=3, r=.0022, cluster=1.2, bend=-.5) for _ in range(12)]; D = [dia(.6, c, .45, .12, .1) for c in range(4)]; far = [spray(rng, D, .44, 26, (.06, .09), tilt=.45, sub=3, r=.0022, cluster=1.2, bend=-.5, lite=True) for _ in range(12)]
    f, q = foliate(rng, S, T_(T), .0085, 3300, (.9, 1.4), .4, -.15, far=T_(far), znear=4.); return join([w, f, roots(rng, R * 1.35, 5, 1.1, 0, .8, hb)]), ['bark_pecan', 'young_grey', 'leaf_pecan'], S, 'broadleaf creek upland'


SET = dict(tree_post_oak_crooked=(oak, 'crooked'), tree_post_oak_spreading=(oak, 'spreading'), tree_post_oak_thin=(oak, 'thin'), tree_mesquite_thicket=(mesquite2, 'thicket'), tree_mesquite_leaning=(mesquite2, 'leaning'), tree_cedar_a=(cedar, 'a'), tree_cedar_b=(cedar, 'b'), tree_elm_cedar=(elm, 'elm'))


def record2(name, x, tags, notes, mats, ucx, build):
    x = wind(x); cache(name, x, mats); write(name, x, mats, ucx, None); d = x.p.max(0) - x.p.min(0); c = os.path.join(OUT, NEW); L = {e['name']: e for e in (json.load(open(c)) if os.path.exists(c) else [])}
    L[name] = dict(name=name, file=f'nature/{name}.glb', size=[round(float(q), 2) for q in d], tris=x.tris, tags=tags.split(), sockets=[], materials=list(mats), translucency={m: f'nature/textures/{MATS[m]["tex"]}_T.jpg' for m in mats if os.path.exists(os.path.join(TEX, MATS[m]['tex'] + '_T.jpg'))}, notes=notes, build=build)
    open(c, 'w').write('[\n' + ',\n'.join(json.dumps(L[k]) for k in sorted(L)) + '\n]\n'); print('WROTE', name, x.tris, 'tris', [round(float(q), 1) for q in d], flush=True)


if __name__ == '__main__':
    pick = [a for a in sys.argv[1:] if a[0] != '-']
    for name, (fn, v) in SET.items():
        if pick and pick[0] != 'all' and name not in pick: continue
        x, mats, S, tags = fn(np.random.default_rng(sum(map(ord, name)) + 7), v)
        record2(name, x, f'tree nature {v} {tags}', name[5:].replace('_', ' '), mats, trunk_ucx(S, (-.2, 1.2, 3.2)), f'tools/blender.sh assets-src/nature/trees2.py {name}')
