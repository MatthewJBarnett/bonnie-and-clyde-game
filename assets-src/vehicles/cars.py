"""The cars. tools/blender.sh assets-src/vehicles/cars.py <name|all> [draft|final|view] [shot,shot...]
draft: procedural materials, quick pictures. final: bake, export SourceArt/vehicles/<name>.glb, textures, catalog. Pictures go to shots/blender/car_<name>_<shot>.png."""
import sys, os, time, json, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, kit, cars_mat as MT
from cars_parts import *
from cars_specs import CARS
from cars_img import images

def material(sp, ims, axles):
    L = MT.lin; p = sp['colors']; S = lambda n, k, **q: MT.surface(n, k, axles, dirty=q.pop('dirty', sp.get('dirty', 1.)), **q)
    body, fst, acc, wh = L(p['body']), L(p.get('fender', 0x0b0b0c)), L(p['accent']), L(p['wheel']); tr = L(p.get('trim', 0x5a4a38)); T = {
        'paint': lambda: S('paint', 'paint', col=body, fade=p.get('fade', .5)), 'paint_in': lambda: S('paint_in', 'paint', col=body, dirty=.7, fade=.2, rough=.12), 'fender': lambda: S('fender', 'paint', col=fst, fade=.35), 'accent': lambda: S('accent', 'paint', col=acc, fade=.3, dirty=.6), 'wheelpaint': lambda: S('wheelpaint', 'paint', col=wh, fade=.3, dirty=1.15),
        'paint_door': lambda: S('paint_door', 'paint', col=body, fade=p.get('fade', .5), img=ims.get('door')), 'paint_white': lambda: S('paint_white', 'paint', col=(.62, .58, .48), fade=.3), 'white': lambda: S('white', 'paint', col=(.74, .72, .66), fade=.1, rough=.1), 'enamel': lambda: S('enamel', 'paint', col=(.012, .012, .013), fade=.3, wear=.7, rough=.12), 'firewall': lambda: S('firewall', 'paint', col=tuple(v * .8 for v in fst), fade=.2, rough=.15), 'garnish': lambda: S('garnish', 'paint', col=L(p.get('garnish', 0x3a2a1c)), indoor=True, fade=.2, rough=.05), 'floor': lambda: S('floor', 'chassis'),
        'chrome': lambda: S('chrome', 'chrome'), 'nickel': lambda: S('nickel', 'nickel'), 'steel': lambda: S('steel', 'steel'), 'alu': lambda: S('alu', 'alu', dirt='engine'), 'brass': lambda: S('brass', 'brass'), 'reflector': lambda: S('reflector', 'chrome', dirty=0.), 'grillepaint': lambda: S('grillepaint', 'paint', col=L(p.get('grille', 0x8d8c86)), fade=.2, rough=.1),
        'chassis': lambda: S('chassis', 'chassis'), 'spring': lambda: S('spring', 'chassis', grease=True), 'iron': lambda: S('iron', 'iron'), 'engine': lambda: S('engine', 'engine', col=L(p.get('engine', 0x2c4a34))), 'exhaust': lambda: S('exhaust', 'exhaust', dirt='chassis'),
        'tyre': lambda: S('tyre', 'rubber', img=ims['tyre']), 'rubber': lambda: S('rubber', 'rubber'), 'mat': lambda: S('mat', 'mat', indoor=True), 'core': lambda: S('core', 'core'), 'knob': lambda: S('knob', 'paint', col=(.02, .018, .017), indoor=True, fade=0, wear=0), 'wheelrim': lambda: S('wheelrim', 'paint', col=(.016, .014, .013), indoor=True, fade=0, rough=.12),
        'leather': lambda: S('leather', 'leather', col=tr, indoor=True), 'cloth': lambda: S('cloth', 'cloth', col=tr, indoor=True), 'liner': lambda: S('liner', 'cloth', col=L(p.get('liner', 0x8a7a62)), indoor=True), 'canvas': lambda: S('canvas', 'canvas', col=L(p.get('canvas', 0x8f7d5d))), 'canvasin': lambda: S('canvasin', 'canvas', col=L(p.get('canvas', 0x8f7d5d)), indoor=True), 'canvasblk': lambda: S('canvasblk', 'canvas', col=(.02, .019, .018)), 'topcloth': lambda: S('topcloth', 'leather', col=(.022, .021, .021), dirt='canvas'),
        'woodspoke': lambda: S('woodspoke', 'wood', col=L(p['wheel'])), 'wood': lambda: S('wood', 'wood', col=(.22, .11, .045), indoor=True),
        'dash': lambda: S('dash', 'image', img=ims['dash'], indoor=True, rough=.35, metal=.0), 'badge': lambda: S('badge', 'image', img=ims.get('badge'), rough=.2, metal=.5, dk=.4), 'emblem': lambda: S('emblem', 'image', img=ims.get('emblem'), rough=.2, metal=.4, dk=.4), 'capbadge': lambda: S('capbadge', 'image', img=ims.get('capbadge'), rough=.2, metal=.8, dk=.5), 'tempgauge': lambda: S('tempgauge', 'image', img=ims.get('tempgauge'), rough=.2, dk=.4),
        'glass': lambda: MT.plain('glass', (.92, .95, .93), .03, 0., Transmission_Weight=1., IOR=1.12, Alpha=1.), 'light_head': lambda: MT.plain('light_head', (.93, .95, .94), .06, 0., Transmission_Weight=1., IOR=1.35), 'light_tail': lambda: MT.plain('light_tail', (.42, .010, .006), .14, 0., Transmission_Weight=.35, IOR=1.4)}
    def f(st):
        if st in ('plate', 'plate_f'):
            if 'plate' in bpy.data.materials: return bpy.data.materials['plate']
            m = MT.plain('plate', (1, 1, 1), .5); t = m.node_tree; n = t.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(ims['plate']); t.links.new(n.outputs[0], kit.principled(m).inputs['Base Color']); return m
        try: return T[st]()
        except Exception: import traceback; print('MATERIAL FAILED', st, traceback.format_exc()[-700:], flush=True); return MT.plain('failed_' + st, (.8, 0, .6), .5)
    return f
PAINT = ('paint', 'paint_door', 'paint_white', 'fender', 'accent')
CABIN = ('leather', 'cloth', 'liner', 'garnish', 'mat', 'dash', 'knob', 'wheelrim', 'wood', 'canvasin', 'paint_in', 'firewall')
SHOTS = {'tip': ((-.2, -3.4, .35), (.65, -1.9, .45), 60), 'step': ((2.0, -1.5, 1.4), (.60, -.55, .50), 60), 'fq': ((-3.6, -5.3, 1.55), (0, -.10, .78), 50), 'rq': ((3.9, 5.0, 1.75), (0, .1, .80), 50), 'side': ((8.4, 0, 1.05), (0, 0, .84), 62), 'front': ((0, -7.6, 1.15), (0, 0, .85), 70), 'nose': ((1.35, -2.9, 1.25), (.15, -1.35, .82), 50), 'wheel': ((1.75, -2.05, .62), (.70, -1.34, .42), 50), 'cabin': ((1.65, .95, 1.55), (.05, .10, 1.02), 30), 'dash': ((.02, .50, 1.40), (.05, -.10, 1.10), 22), 'engine': ((1.35, -1.75, 1.75), (0, -.85, .85), 38), 'under': ((1.0, -2.2, -2.6), (0, 0, .4), 32), 'rear': ((-1.3, 3.6, 1.2), (0, 1.6, .85), 45), 'top': ((-2.6, -3.2, 3.6), (0, .1, .9), 45), 'low': ((-2.9, -3.5, .62), (0, -.35, .78), 38)}

def build(name):
    sp = CARS[name]; kit.reset(); MT.DUST = sp.get('dustcol', (.33, .235, .15)); bpy.context.scene.render.threads = 4; B = Build(); B.spec = {k: v for k, v in sp.items() if k not in ('doorsign', 'notes', 'tags', 'palette')}; c = Parts(sp, B); c.build(sp.get('extras', ())); at = {s: 'paint' for s in PAINT}; at.update({s: 'cabin' for s in CABIN}); hero = sp.get('hero')
    for ch in B.chunks: # texture density by importance
        n, s = ch.node, ch.st; ch.dens *= {'chassis': .45, 'floor': .3, 'exhaust': .55, 'spring': .5, 'rubber': .7, 'core': .7, 'canvasin': .5, 'liner': .5, 'paint_in': .45, 'mat': .8, 'reflector': .3, 'leather': 1.1, 'cloth': 1., 'garnish': 1.1, 'wheelpaint': 1.2, 'tyre': .9, 'chrome': 1., 'nickel': 1., 'steel': .8, 'firewall': .5, 'canvas': .8, 'topcloth': .6}.get(s, 1.)
    sizes = sp.get('sizes', {'paint': 4096, 'trim': 4096, 'cabin': 2048 if not hero else 4096}); print(f'{name}: {B.tris():,} tris, {len(B.chunks)} surfaces', flush=True); ims = images(name, sp, c); MT.TMPIMS = ims; spec = {'material': material(sp, ims, (c.yf, c.yr))}; objs, mats = MT.objects(B, spec, at, sizes); return sp, c, B, objs, mats, at, sizes, ims
def openup(objs, sp, shot):
    """Poses parts for a picture."""
    import math; undo = []
    def turn(n, ax, a):
        if n in objs: undo.append((objs[n], objs[n].rotation_euler.copy())); objs[n].rotation_euler[ax] = a
    if shot in ('cabin', 'open'): [turn(n, 2, 1.15 if d.get('suicide') else -1.15) for n, d in zip(('door_fl', 'door_rl'), sp['body']['doors'])]
    if shot in ('engine', 'open'): turn('hood_l', 1, -1.35)
    return undo
def main(name, mode, shots):
    t = time.time(); sp, c, B, objs, mats, at, sizes, ims = build(name); print(f'built in {time.time() - t:.0f}s', flush=True); made = []
    for st in ('nickel', 'brass', 'cloth', 'canvasblk', 'topcloth', 'wood', 'woodspoke', 'paint_white') if mode == 'draft' else (): material(sp, ims, (0, 1))(st)
    if mode == 'final':
        out = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'vehicles', 'textures'); s = bpy.context.scene; fin = MT.bake(B, mats, at, sizes, name, out); MT.swap(objs, mats, fin, at); collide(B, objs, sp); f = export(name, sp, c, B, objs); print(f'exported in {time.time() - t:.0f}s', flush=True)
    MT.studio(); view(name, sp, objs, shots)
def view(name, sp, objs, shots):
    for sh in shots:
        u = openup(objs, sp, sh); k = sp.get('zoom', 1.); p, q, l = sp.get('shots', {}).get(sh, SHOTS.get(sh, SHOTS['fq'])); big = sh in ('fq', 'rq', 'side', 'front', 'top', 'open', 'low'); MT.shoot('car_' + name, {sh: (tuple(v * (k if big else 1) for v in p), q, l)}, ev=1.2 if sh == 'dash' else .5 if sh in ('cabin', 'engine') else 1. if sh == 'under' else 0.)
        for o, r in u: o.rotation_euler = r
def collide(B, objs, sp):
    P = np.vstack([c.P for c in B.chunks if c.node == 'body' or c.node.startswith('fender')]); b = sp['body']; X = float(P[:, 0].max()); y0 = b['y0']; r = max(z for _, z in b['crown']); yr = float(P[:, 1].max())
    for i, (lo, hi) in enumerate((((-X, P[:, 1].min(), .30), (X, yr, .82)), ((-.55, sp['hood']['front'] - .1, .80), (.55, y0 + .1, float(max(z for _, z in sp['hood']['crown'])))), ((-.70, y0, .80), (.70, min(yr, b['yr'][2][1]), b['belt'] if sp.get('open') else r)))): lo, hi = A(lo), A(hi); V = [[(lo, hi)[k >> j & 1][j] for j in range(3)] for k in range(8)]; o = kit.mesh(f'UCX_body_{i + 1:02d}', V, [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)], smooth=False); o.hide_render = True; objs[o.name] = o
def export(name, sp, c, B, objs):
    root = bpy.data.objects.new(name, None); bpy.context.collection.objects.link(root)
    for o in objs.values():
        if o.parent is None: o.parent = root
    root['paint_color'] = f"#{sp['colors']['body']:06x}"; f = kit.export('vehicles/' + name, [root] + list(objs.values())); P = np.vstack([c.P for c in B.chunks]); size = (P.max(0) - P.min(0)).round(3).tolist(); cat = os.path.join(os.path.dirname(f), 'catalog_cars.json'); d = json.load(open(cat)) if os.path.exists(cat) else []; d = [e for e in d if e['name'] != name]
    d.append({'name': name, 'file': f'SourceArt/vehicles/{name}.glb', 'size': size, 'tris': B.tris(), 'tags': sp['tags'], 'sockets': sorted(B.empties), 'nodes': sorted({c.node for c in B.chunks}), 'materials': ['paint', 'trim', 'cabin', 'glass', 'light_head', 'light_tail', 'plate'], 'paint_mask': f'SourceArt/vehicles/textures/T_{name}_paint_MASK.jpg', 'default_paint': f"#{sp['colors']['body']:06x}", 'colors': [f'#{v:06x}' for v in sp.get('palette', [])], 'wheelbase': sp['wb'], 'track': sp['track'], 'wheel_radius': sp['wr'], 'build': f'tools/blender.sh assets-src/vehicles/cars.py {name} final',
        'notes': sp['notes'] + ' Doors, hood_l/hood_r (children of hood), fenders, boards, lamps, bumpers, spare, engine and glass are separate nodes with their origin at the hinge or mount. Repaint: lerp(BaseColor, BaseColor / default_paint * new_paint, mask.r); mask.g is dust, mask.b is wear. Normal maps in the glb use the glTF convention.'}); json.dump(sorted(d, key=lambda e: e['name']), open(cat, 'w'), indent=1); return f
if __name__ == '__main__':
    a = sys.argv[1:]; mode = a[1] if len(a) > 1 else 'draft'; sh = a[2].split(',') if len(a) > 2 else ['fq', 'rq']
    for n in (CARS if a[0] == 'all' else a[0].split(',')):
        try: main(n, mode, sh)
        except Exception: import traceback; print('FAILED', n, traceback.format_exc(), flush=True)
