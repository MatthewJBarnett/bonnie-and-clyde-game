"""Draws the written files as a painted map and as close-ups. python tools/worldgen/shots.py DIR"""
import json, os, sys
import numpy as np
from PIL import Image, ImageDraw
import geo, export, cover, render
COL = dict(Grass_Lush=(74, 92, 44), Grass_Dry=(158, 142, 88), Soil_Red=(138, 78, 52), Soil_Brown=(112, 90, 66), Mud=(74, 60, 46), Sand=(196, 172, 130), Gravel=(142, 134, 122), Rock=(150, 146, 136), Leaf_Litter=(92, 70, 44), Pine_Needles=(112, 72, 44), Field=(94, 70, 52), Packed=(150, 130, 104))
TREE = dict(live_oak=(48, 62, 30), post_oak=(62, 76, 36), cottonwood=(84, 98, 44), pecan=(66, 80, 40), loblolly=(38, 56, 36), cypress=(70, 84, 50), mesquite=(92, 98, 60), orchard=(80, 104, 50), dead=(130, 120, 106), sapling=(84, 100, 50), cedar=(40, 58, 42))
ROAD = dict(asphalt=(74, 72, 70), brick=(120, 78, 62), concrete=(150, 146, 138), gravel=(160, 146, 122), dirt=(150, 118, 86))
def draw(out, log=print):
    os.makedirs(out, exist_ok=True); inv = lambda a: a.T[::-1]; H = inv(export.readz('height')).astype(np.float32) / 256; img = np.zeros((*H.shape, 3), np.float32)
    for k in cover.LAYERS: img += inv(export.readz('weight_' + k)).astype(np.float32)[..., None] / 255 * np.array(COL[k], np.float32)
    J = lambda n: json.load(open(os.path.join(geo.OUT, n + '.json'))); N, S, L = J('network'), J('structures'), J('lots')['lots']; C = inv(export.readz('cover')) & 63
    for k, c in dict(cotton=(120, 116, 84), corn=(104, 112, 50), wheat=(188, 164, 96), swamp=(60, 70, 44)).items(): m = C == cover.CV[k]; img[m] = img[m] * .35 + np.array(c) * .65
    sh = render.shade(H, ex=2.6)[..., None]; img *= .45 + .85 * sh; I = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(I); T = lambda P: [(p[1] / 100 + 2520, 2520 - p[0] / 100) for p in P]
    W = dict(red=(150, 96, 70), brown=(104, 92, 66), green=(62, 88, 80), bayou=(52, 60, 40)); w = np.array(I); lev = np.full(H.shape, -99., np.float32)
    for r in N['rivers']:
        if r['dry']: continue
        q = T(r['pts']); im = Image.new('F', I.size, -99.); e = ImageDraw.Draw(im)
        for a, b, z, h in zip(q, q[1:], r['pts'], r['half']): e.line([a, b], fill=z[2] / 100, width=int(h / 100 * 2.4) + 2); e.ellipse([a[0] - h / 84, a[1] - h / 84, a[0] + h / 84, a[1] + h / 84], fill=z[2] / 100)
        m = np.array(im) - H; m = m > 0; w[m] = np.array(W[r['color']])
    for l in S['lakes']: im = Image.new('L', I.size, 0); ImageDraw.Draw(im).polygon(T(l['pts']), fill=255); m = (np.array(im) > 0) & (l['level'] / 100 > H); w[m] = W[l['color']]
    I = Image.fromarray(w); d = ImageDraw.Draw(I)
    for p in N['paths']: d.line(T(p['pts']), fill=(170, 146, 112), width=max(1, int(p['half'] / 50)))
    for f in N['fences']: d.line(T(f['pts']), fill=(70, 60, 50), width=1)
    for e in sorted(N['edges'], key=lambda e: e['half']): d.line(T(e['pts']), fill=(168, 162, 150) if e['walk'] else ROAD[e['surface']], width=int((e['half'] + e['walk']) / 50), joint='curve')
    for e in N['edges']: d.line(T(e['pts']), fill=ROAD[e['surface']], width=int(e['half'] / 50), joint='curve')
    for r in N['rail']: d.line(T(r['pts']), fill=(90, 82, 74), width=4); d.line(T(r['pts']), fill=(40, 34, 30), width=2)
    for b in S['bridges'] + S['culverts']: d.line(T(b['pts']), fill=(196, 188, 172), width=max(3, int(b['half'] / 50)))
    for l in L:
        a = np.radians(l['yaw']); f = np.array([np.cos(a), np.sin(a)]); t = np.array([-f[1], f[0]]); c = np.array(l['pos'][:2]); w_, d_ = l['w'] / 2 - 60, l['d'] / 2 - 100; q = [c + f * d_ * u + t * w_ * v for u, v in ((1, 1), (1, -1), (-1, -1), (-1, 1))]; b = dict(commercial=(142, 96, 78), civic=(186, 172, 146), warehouse=(116, 92, 80), residential=(176, 164, 146), mansion=(196, 190, 176), shack=(128, 114, 98)).get(l['zone'], (156, 138, 112)); d.polygon(T(q), fill=b if l['zone'] not in ('site', 'farm') else None, outline=(60, 50, 44))
    for u in S['tunnels']: d.line(T(u['pts']), fill=(230, 60, 200), width=2)
    data = open(os.path.join(geo.OUT, 'trees.bin'), 'rb').read(); n, _, nt = np.frombuffer(data[4:16], '<i4'); rec = np.frombuffer(data[16 + 4 * (nt * nt + 1):], dtype=[('x', '<f4'), ('y', '<f4'), ('z', '<u2'), ('sp', 'u1'), ('v', 'u1'), ('yaw', 'u1'), ('s', 'u1'), ('t', 'u1'), ('d', 'u1')]); R = dict(live_oak=5, post_oak=3.4, cottonwood=4.6, pecan=4.4, loblolly=2.6, cypress=2.8, mesquite=2.6, orchard=2.2, dead=1.2, sapling=1.2, cedar=1.6)
    for x, y, z, sp, v, yw, s, *_ in rec.tolist():
        k = cover.SPECIES[sp]; px, py = y / 100 + 2520, 2520 - x / 100
        if k in R: r = R[k] * s / 100; c = np.array(TREE[k]) * (.85 + .3 * v / 255); d.ellipse([px + r * .3, py + r * .35, px + r * 2.1, py + r * 2.1], fill=(44, 46, 30)) if r > 9 else None; d.ellipse([px - r, py - r, px + r, py + r], fill=tuple(int(q) for q in c)); d.ellipse([px - r * .7, py - r * .8, px + r * .35, py + r * .25], fill=tuple(int(q * 1.22) for q in c))
        else: d.ellipse([px - .8, py - .8, px + .8, py + .8], fill=(150, 146, 134) if 'rock' in k or k == 'boulder' else (86, 92, 52))
    I.resize((1700, 1700), Image.LANCZOS).save(os.path.join(out, 'map.png'))
    for nme, x, z, r in (('dallas', 60, 700, 520), ('west_dallas', -720, 680, 340), ('joplin', 1200, -1290, 360), ('gibsland', 1640, 1440, 340), ('boise', -1560, -1020, 340), ('kilgore', 1030, 880, 300), ('stringtown', 60, -380, 340), ('ozark', 1800, -900, 380), ('bayou', 2040, 1300, 320), ('eastham', 220, 1700, 380), ('mine', 860, -1040, 220)): I.crop((x - r + 2520, z - r + 2520, x + r + 2520, z + r + 2520)).resize((1200, 1200), Image.LANCZOS).save(os.path.join(out, nme + '.png'))
    log('drawn')
if __name__ == '__main__': draw(sys.argv[1])
