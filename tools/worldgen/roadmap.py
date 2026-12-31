"""The ground of the map screen: the whole world as a sheet of a printed road map of the 1930s, without names and without roads, which the game draws over it.
.venv/bin/python tools/worldgen/roadmap.py [preview.jpg]      after every change of the map; about 15 seconds
Writes Content/Data/World/place_doors.json and Content/Data/UI/roadmap.png, 4096 x 4096 for the 5040 m of the height grid: north is up, the middle of the picture is the middle of the world.
BCUI (SBCMap.cpp) relies on exactly that; bc/ui.py imports it."""
import json, os, struct, sys, zlib
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); D = R + '/unreal/BonnieClyde/Content/Data/'; W = D + 'World/'
OUT, BIG, HALF = 4096, 8192, 2520.0
K = BIG / (2 * HALF)
PAPER, STRAW, WOOD, TREE, HILL, WATER, SHORE, HOUSE, WALL, SAND, OPEN = (236, 224, 192), (229, 208, 150), (203, 208, 160), (110, 128, 84), (150, 104, 64), (164, 190, 190), (62, 96, 106), (206, 150, 122), (112, 62, 46), (226, 200, 150), (222, 212, 168)
P = lambda p: ((p[1] / 100 + HALF) * K, (HALF - p[0] / 100) * K)


def grid(name):
    b = open(W + name + '.bcz', 'rb').read(); w, h, s, f, raw, n = struct.unpack('<6i', b[4:28])
    a = np.frombuffer(zlib.decompress(b[28:28 + n]), {1: np.uint8, 2: np.uint16}[s]).reshape(h, w)
    if f == 1: a = np.cumsum(a, 1, dtype=np.uint64).astype(a.dtype)
    return a.T[::-1]          # rows run north to south, columns west to east


def fit(a):
    return np.asarray(Image.fromarray(a.astype(np.float32)).resize((OUT, OUT), Image.BILINEAR))


def ink(c, colour, amount):
    """Prints one ink over the sheet. amount 0 to 1, a picture of the final size."""
    for i in range(3): c[..., i] += (colour[i] - c[..., i]) * amount


def plate(draw):
    """One plate, drawn at twice the size: a mask 0 to 1."""
    im = Image.new('L', (BIG, BIG)); draw(ImageDraw.Draw(im))
    return np.asarray(im.resize((OUT, OUT), Image.BOX), np.float32) / 255


def main(preview=None):
    net, st, lots = json.load(open(W + 'network.json')), json.load(open(W + 'structures.json')), json.load(open(W + 'lots.json'))['lots']
    c = np.empty((OUT, OUT, 3), np.float32); c[:] = PAPER
    rng = np.random.default_rng(1932)

    # Fields, with the furrows the engraver ruled.
    field = np.clip(fit(gaussian_filter(grid('weight_Field').astype(np.float32), 2)) / 160, 0, 1)
    ink(c, STRAW, field * .8)
    y, x = np.mgrid[0:OUT, 0:OUT].astype(np.float32)
    ink(c, HILL, (field > .5) * (((x * .5 + y) % 9) < 1) * .16); del x, y

    # Woods: a flat green under single trees.
    b = open(W + 'trees.bin', 'rb').read(); count, _, side = struct.unpack('<3i', b[4:16])
    a = np.frombuffer(b, np.dtype([('x', '<f4'), ('y', '<f4'), ('z', '<u2'), ('k', 'u1'), ('r', 'V5')]), count, 16 + 4 * (side * side + 1))
    big = [i for i, p in enumerate(json.load(open(W + 'scatter.json'))['plants']) if any('tree_' in m for m in p['models'])]
    a = a[np.isin(a['k'], big)]; tx, ty = (a['y'] / 100 + HALF) * K, (HALF - a['x'] / 100) * K
    dense = np.histogram2d(ty, tx, bins=OUT // 8, range=((0, BIG), (0, BIG)))[0].astype(np.float32)
    ink(c, WOOD, np.clip(fit(gaussian_filter(dense, 2.2)) * .85 - .1, 0, .9))

    # Hills: light from the north-west, and a contour every five metres.
    h = fit(gaussian_filter(grid('height').astype(np.float32) / 256, 4))
    gy, gx = np.gradient(h, 2 * HALF / OUT)
    ink(c, HILL, np.clip((gx + gy) * -1.5, 0, .34)); ink(c, (255, 250, 234), np.clip((gx + gy) * 1.6, 0, .4))
    slope = np.hypot(gx, gy) * (2 * HALF / OUT); near = np.abs((h / 5 + .5) % 1 - .5) * 5
    ink(c, HILL, np.clip(1 - near / np.maximum(slope * .75, .012), 0, 1) * np.clip(slope * 14, 0, 1) * .42); del h, gx, gy, slope, near

    def trees(d):
        for px, py in zip(tx, ty): d.ellipse((px - 4, py - 4, px + 3, py + 3), fill=255)
    ink(c, TREE, plate(trees) * .75)

    # Water, with a darker line along the bank. Rivers run in their real width.
    def river(r, more):
        def draw(d):
            q = [P(p) for p in r['pts']]; w = [max(v / 100 * K, 2.5) + more for v in r['half']]
            for (p, u), (s, v) in zip(zip(q, w), zip(q[1:], w[1:])):
                n = np.array((p[1] - s[1], s[0] - p[0])); n = n / max(np.hypot(*n), 1e-6)
                d.polygon([tuple(p + n * u), tuple(s + n * v), tuple(s - n * v), tuple(p - n * u)], fill=255); d.ellipse((p[0] - u, p[1] - u, p[0] + u, p[1] + u), fill=255)
        return draw
    wet, dry = [r for r in net['rivers'] if not r.get('dry')], [r for r in net['rivers'] if r.get('dry')]
    for r in dry: ink(c, SAND, plate(river(r, 0)))

    def water(more):
        def draw(d):
            for l in st['lakes']:
                q = [P(p) for p in l['pts']]; d.polygon(q, fill=255)
                if more: d.line(q + q[:2], fill=255, width=int(more * 2), joint='curve')
            for r in wet: river(r, more)(d)
        return draw
    ink(c, SHORE, plate(water(3.0))); ink(c, WATER, plate(water(0)))

    # Houses: solid blocks. Airfields, camps and yards: open ground with an outline.
    def block(l, grow=0.):
        px, py = P(l['pos']); an = np.radians(l['yaw']); f = np.array((np.sin(an), -np.cos(an))); g = np.array((np.cos(an), np.sin(an))); hw, hd = l['w'] / 200 * K + grow, l['d'] / 200 * K + grow
        return [tuple(np.array((px, py)) + f * i * hd + g * j * hw) for i, j in ((1, 1), (1, -1), (-1, -1), (-1, 1))]
    wide = [l for l in lots if l['w'] * l['d'] > 3e7]
    ink(c, WALL, plate(lambda d: [d.polygon(block(l, 2), fill=255) for l in wide]) * .6); ink(c, OPEN, plate(lambda d: [d.polygon(block(l), fill=255) for l in wide]))
    houses = json.load(open(D + 'buildings.json')); shapes = [dict(pos=(b['x'], b['y']), yaw=b['yaw'], w=b['w'], d=b['d']) for b in houses]
    # Where the sign of a place belongs: at the door of its house. The place itself is a point somewhere on the lot.
    doors = {}
    for b in houses:
        door = next((q for q in b.get('doors', ()) if q.get('main')), None)
        if b.get('loc') and door and b['loc'] not in doors:
            an = np.radians(b['yaw']); doors[b['loc']] = [round(float(v) / 100, 1) for v in (b['x'] + np.cos(an) * door['x'] - np.sin(an) * door['y'], b['y'] + np.sin(an) * door['x'] + np.cos(an) * door['y'])]
    json.dump({'about': 'Made by tools/worldgen/roadmap.py: the main door of the house of each place, metres, Unreal axes.', 'doors': doors}, open(D + 'World/place_doors.json', 'w'), indent=0)
    ink(c, WALL, plate(lambda d: [d.polygon(block(l, 1.5), fill=255) for l in shapes]) * .9); ink(c, HOUSE, plate(lambda d: [d.polygon(block(l, -1.), fill=255) for l in shapes]))

    # Old paper: uneven, folded three times each way.
    old = gaussian_filter(rng.standard_normal((256, 256)).astype(np.float32), 9, mode='wrap'); old = fit(old / old.std())
    c *= (1 - .012 * old)[..., None]
    fold = np.zeros(OUT, np.float32); line = np.arange(OUT)
    for at in (OUT // 4, OUT // 2, OUT * 3 // 4): fold = np.maximum(fold, np.exp(-((line - at) / 2.2) ** 2) * .10 + np.exp(-((line - at) / 26.) ** 2) * .035)
    ink(c, HILL, np.maximum(fold[None], fold[:, None]))

    im = Image.fromarray(np.clip(c, 0, 255).astype(np.uint8)); del c
    if preview: im.save(preview, quality=88)
    file = D + 'UI/roadmap.png'
    # Houses cover too little of the sheet to be given a colour of their own, so the inks are set by hand.
    inks = [PAPER, STRAW, WATER, SHORE, HOUSE, WALL, SAND, OPEN, TREE] + [tuple((u + v) // 2 for u, v in zip(HOUSE, WALL)), tuple((u + v) // 2 for u, v in zip(HOUSE, PAPER)), tuple((u + v) // 2 for u, v in zip(WALL, PAPER))]
    few = im.resize((1024, 1024), Image.BOX).quantize(84, method=Image.Quantize.MEDIANCUT).getpalette()[:252]
    palette = Image.new('P', (1, 1)); palette.putpalette(few + [v for q in inks for v in q])
    im.quantize(palette=palette, dither=Image.Dither.NONE).save(file, optimize=True)
    print(file, os.path.getsize(file) // 1024, 'KB', len(shapes), 'houses', len(a), 'trees')


main(*sys.argv[1:2])
