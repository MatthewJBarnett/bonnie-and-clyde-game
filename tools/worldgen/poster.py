"""One labelled picture of the whole map, from the finished data: python3 tools/worldgen/poster.py [out.jpg]"""
import json, os, struct, sys, zlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); D = R + '/unreal/BonnieClyde/Content/Data/'; W = D + 'World/'
HALF, N = 2200, 4400

def grid(name):
    b = open(W + name + '.bcz', 'rb').read(); w, h, s, f, raw, n = struct.unpack('<6i', b[4:28])
    a = np.frombuffer(zlib.decompress(b[28:28 + n]), {1: np.uint8, 2: np.uint16}[s]).reshape(h, w)
    if f == 1: a = np.cumsum(a, 1, dtype=np.uint64).astype(a.dtype)
    o = 2520 - HALF; return a[o:o + N, o:o + N].T[::-1]          # rows run north to south, columns west to east

COLOR = dict(Field=(196, 170, 96), Grass_Dry=(176, 160, 100), Grass_Lush=(104, 130, 70), Gravel=(150, 142, 128), Leaf_Litter=(112, 108, 66), Mud=(110, 88, 64), Packed=(186, 166, 132), Pine_Needles=(84, 98, 58), Rock=(142, 136, 124), Sand=(214, 192, 142), Soil_Brown=(140, 112, 80), Soil_Red=(170, 104, 74))
P = lambda p: (p[1] / 100 + HALF, HALF - p[0] / 100)

def main(out):
    H = grid('height').astype(np.float32) / 256; c = np.zeros((N, N, 3), np.float32); t = np.full((N, N), 1e-3, np.float32)
    for k, v in COLOR.items():
        w = grid('weight_' + k).astype(np.float32); t += w
        for i in range(3): c[..., i] += w * v[i]
    gy, gx = np.gradient(H); n = 1 / np.sqrt((gx * 2.4) ** 2 + (gy * 2.4) ** 2 + 1); s = np.clip((gx * 2.4 * .6 + gy * 2.4 * .6 + .62) * n, 0, 1.25)
    im = Image.fromarray(np.clip(c / t[..., None] * (.42 + .85 * s[..., None]), 0, 255).astype(np.uint8)); del c, t, H, gx, gy
    d = ImageDraw.Draw(im); net = json.load(open(W + 'network.json')); st = json.load(open(W + 'structures.json')); lots = json.load(open(W + 'lots.json'))['lots']
    b = open(W + 'trees.bin', 'rb').read(); cnt, size, side = struct.unpack('<3i', b[4:16]); a = np.frombuffer(b, np.dtype([('x', '<f4'), ('y', '<f4'), ('z', '<u2'), ('k', 'u1'), ('v', 'u1'), ('yaw', 'u1'), ('s', 'u1'), ('t', 'u1'), ('q', 'u1')]), cnt, 16 + 4 * (side * side + 1))
    big = {i for i, p in enumerate(json.load(open(W + 'scatter.json'))['plants']) if any('tree_' in m for m in p['models'])}
    for p in a[np.isin(a['k'], list(big))]:
        x, y = p['y'] / 100 + HALF, HALF - p['x'] / 100; d.ellipse((x - 3, y - 2, x + 5, y + 6), fill=(48, 54, 30)); d.ellipse((x - 4, y - 4, x + 3, y + 3), fill=(74 + p['q'] % 24, 92 + p['q'] % 20, 48))
    for r in net['rivers']: d.line([P(p) for p in r['pts']], fill=(150, 98, 74) if r.get('color') == 'red' else (84, 116, 122), width=18, joint='curve')
    for l in st['lakes']:
        q = l.get('pts') or l.get('outline') or l.get('ring')
        if q: d.polygon([P(p) for p in q], fill=(84, 118, 128))
        else: print('lake without outline', list(l))
    wide = lambda e: max(6, e['half'] / 50 + 3)
    for off, col in ((5, (70, 56, 42)), (0, None)):
        for e in net['edges']: d.line([P(p) for p in e['pts']], fill=col or ((206, 196, 178) if e['surface'] in ('concrete', 'asphalt', 'brick') else (222, 198, 150)), width=int(wide(e) + off), joint='curve')
    for r in net['rail']:
        q = [P(p) for p in r['pts']]; d.line(q, fill=(38, 34, 32), width=7)
        for u, v in list(zip(q, q[1:]))[::3]: d.line((u, v), fill=(226, 218, 200), width=3)
    for l in lots:
        x, y = P(l['pos']); an = np.radians(l['yaw']); f = np.array((np.sin(an), -np.cos(an))); g = np.array((np.cos(an), np.sin(an))); hw, hd = l['w'] / 200, l['d'] / 200; q = [tuple(np.array((x, y)) + f * i * hd + g * j * hw) for i, j in ((1, 1), (1, -1), (-1, -1), (-1, 1))]
        if l['w'] * l['d'] > 3e7: d.polygon(q, fill=(188, 170, 122), outline=(110, 92, 62)); continue  # airfields, fairground, prison yard: open ground
        d.polygon([(u + 3 * l.get('floors', 1), v + 3 * l.get('floors', 1)) for u, v in q], fill=(52, 42, 34)); d.polygon(q, fill={'dallas': (164, 92, 70), 'joplin': (150, 82, 64)}.get(l.get('town'), (178, 140, 104)), outline=(70, 50, 40))
    S = 2600; im = im.resize((S, S), Image.LANCZOS); k = S / N; d = ImageDraw.Draw(im)
    F = lambda n, z: ImageFont.truetype(D + f'UI/{n}.ttf', z); used = []
    def text(x, y, s, f, fill=(250, 240, 214), edge=(40, 28, 20), w=4, force=False):
        for dy in ((0,) if force else (-22, 22, -44, 44, 0)):
            q = d.textbbox((x, y + dy), s, font=f, anchor='mm', stroke_width=w)
            if q[0] < 8 or q[2] > S - 8 or q[1] < 8 or q[3] > S - 8: continue
            if force or not any(q[0] < u[2] and q[2] > u[0] and q[1] < u[3] and q[3] > u[1] for u in used): used.append(q); d.text((x, y + dy), s, font=f, anchor='mm', fill=fill, stroke_width=w, stroke_fill=edge); return
    L = json.load(open(D + 'locations.json')); xy = lambda l: ((l['x'] + HALF) * k, (l['z'] + HALF) * k); towns = [l for l in L if l.get('type') == 'town']
    for l in towns: x, y = xy(l); text(x, y, l['name'].upper(), F('BCHead', 92 if l['id'] == 'dallas' else 62), w=8, force=True)
    for s, x, z in (('GRAPEVINE', -690, 90), ('STRINGTOWN', 40, -400), ('KILGORE', 965, 850)): text((x + HALF) * k, (z + HALF) * k, s, F('BCHead', 40), w=6, force=True)
    for r in net['rivers']:
        q = P(r['pts'][len(r['pts']) // 2]); text(q[0] * k, q[1] * k, r['name'], F('BCText', 24), fill=(214, 236, 240), edge=(30, 56, 66), w=3)
    near = lambda l: any(np.hypot(l['x'] - t['x'], l['z'] - t['z']) < t.get('radius', 200) * .8 for t in towns)
    for l in L:
        if l in towns or near(l) or l['id'].startswith(('grapevine', 'kilgore', 'stringtown')): continue
        x, y = xy(l); d.ellipse((x - 6, y - 6, x + 6, y + 6), fill=(196, 44, 32), outline=(255, 246, 224), width=2); text(x, y, l['name'], F('BCTextBold', 23), w=3)
    m = 1000 * k; d.line((60, S - 60, 60 + m, S - 60), fill=(250, 240, 214), width=8); text(60 + m / 2, S - 88, '1 kilometer', F('BCTextBold', 28), force=True); text(S - 60, 84, 'N', F('BCHead', 60), force=True); d.polygon([(S - 60, 14), (S - 78, 46), (S - 42, 46)], fill=(250, 240, 214))
    im.save(out, quality=88); print(out, os.path.getsize(out) // 1000, 'KB')

main(sys.argv[1] if len(sys.argv) > 1 else R + '/docs/unreal/shots/world_map.jpg')
