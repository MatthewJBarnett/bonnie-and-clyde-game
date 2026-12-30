"""Pictures of damaged cars. tools/blender.sh assets-src/vehicles/damage_view.py holes | <car> <state,state...> [shot,shot...]      Pictures go to shots/blender/dmg_*.png.
A state picks exchange parts for a car, as the game does; see STATES in damage.py."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, numpy as np, kit, cars_mat as MT
import glbio as G, bullets as BL
VEH = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'vehicles'); TMP = os.path.join(kit.ROOT, '.tmp', 'cars')
SHOTS = {'fq': ((-3.6, -5.3, 1.55), (0, -.10, .78), 50), 'fl': ((3.6, -5.3, 1.55), (0, -.10, .78), 50), 'rq': ((3.9, 5.0, 1.75), (0, .1, .80), 50), 'side': ((8.4, 0, 1.05), (0, 0, .84), 62), 'nose': ((1.9, -3.7, 1.35), (.25, -1.35, .72), 50), 'door': ((2.9, -.75, 1.25), (.6, .35, .95), 50), 'wheel': ((2.3, -2.3, .62), (.68, -1.34, .40), 60),
         'screen': ((.75, -2.5, 1.75), (.05, -.1, 1.38), 60), 'front': ((0, -7.6, 1.15), (0, 0, .85), 70), 'low': ((2.6, -3.9, .5), (.3, -.7, .7), 45), 'far': ((10.5, -15.5, 2.6), (0, 0, .8), 60), 'top': ((3.2, -4.2, 3.6), (0, -.2, .7), 45), 'cab': ((2.6, -.9, 1.9), (0, .6, 1.0), 40), 'board': ((2.8, -.9, 1.0), (.75, 0, .4), 50)}

def patch(place=None, strength=.8, dirt=None, wear=True):
    """What the car master material does with the vertex colour (torn paint) and with the dirt picture of a place, for the imported materials."""
    for m in bpy.data.materials:
        if not m.node_tree: continue
        t = m.node_tree; p = next((n for n in t.nodes if n.type == 'BSDF_PRINCIPLED'), None)
        if not p or m.name.split('.')[0].startswith(('glass', 'light', 'floor', 'trees', 'ground', 'bullet', 'decal', 'burnt', 'ash')): continue
        bc, ro, me = p.inputs['Base Color'], p.inputs['Roughness'], p.inputs['Metallic']; g = MT.G.__new__(MT.G); g.m, g.t = m, t
        geo = g.new('ShaderNodeNewGeometry'); g.pos = MT.S(g, geo.outputs['Position'])
        def src(i): return MT.S(g, i.links[0].from_socket) if i.links else (tuple(i.default_value[:3]) if hasattr(i.default_value, '__len__') else i.default_value)
        c, r, k = src(bc), src(ro), src(me)
        if wear:
            a = g.new('ShaderNodeVertexColor'); a.layer_name = 'Color'; w = (1 - MT.S(g, a.outputs[1])) * g.sep(MT.S(g, a.outputs[0]))[0]; n = g.noise(95, 6); f = g.noise(420, 3); e = (w * 1.25 - n * .55 - f * .28 - .16).ss(0, .10) if m.name.startswith('paint') else (w * 1.0 - n * .55 - .25).ss(0, .12)
            pr = (w * 1.25 - n * .55 - f * .28 - .06).ss(0, .06); c = g.mix(pr, c, (.10, .055, .04)) if m.name.startswith('paint') else c; c = g.mix(e, c, g.mix(f, (.40, .385, .36), (.24, .20, .17))); r = g.mixf(e, r, .42); k = g.mixf(e, k, .9)
        if dirt and place is not None and not m.name.startswith('cabin'):
            col = {'red_mud': ((.235, .072, .030), (.33, .125, .062)), 'white_dust': ((.40, .335, .25), (.55, .475, .37)), 'bayou_mud': ((.040, .034, .024), (.115, .098, .070)), 'winter_dirt': ((.12, .108, .092), (.31, .29, .26))}[place]; i = list(PLACES).index(place)
            im = g.new('ShaderNodeTexImage'); im.image = bpy.data.images.load(dirt[0], check_existing=True); im.image.colorspace_settings.name = 'Non-Color'; im.image.alpha_mode = 'CHANNEL_PACKED'; u = g.new('ShaderNodeUVMap'); u.uv_map = 'UVMap.001'; t.links.new(u.outputs[0], im.inputs[0])
            s = g.sep(MT.S(g, im.outputs[0]))[i] if i < 3 else MT.S(g, im.outputs[1]); wet = place in ('red_mud', 'bayou_mud'); fine = g.noise(230, 4); amt = (s * (.30 + strength * .95) - .10 + (fine - .5) * .22).ss(0., .42 if wet else .85)
            tone = g.noise(7, 4) * .5 + s * .5; c = g.mix(amt * (.95 if wet else .80), c, g.mix(tone, col[0], col[1])); r = g.mixf(amt, r, .78 if place == 'bayou_mud' else .93); k = g.mixf(amt, k, 0.)
            if wet:
                b = g.new('ShaderNodeBump'); b.inputs['Distance'].default_value = .004; g.put(b.inputs['Height'], amt * (.6 + fine * .5)); nn = p.inputs['Normal']
                if nn.links: t.links.new(nn.links[0].from_socket, b.inputs['Normal'])
                t.links.new(b.outputs[0], nn)
        g.put(bc, c); g.put(ro, r); g.put(me, k)
PLACES = ('red_mud', 'white_dust', 'bayou_mud', 'winter_dirt')

def show(name, glbs, views, size=(900, 600), samples=20, ev=0., place=None, dirt=None, strength=.8, ground=True):
    kit.reset(); bpy.context.scene.render.threads = int(os.environ.get('BC_THREADS', 4)) or 4
    for f, at in glbs:
        old = set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=f)
        for o in set(bpy.data.objects) - old:
            if o.name.startswith('UCX'): bpy.data.objects.remove(o)
            elif o.parent is None: o.location.x += at[0]; o.location.y += at[1]
    patch(place, strength, dirt); MT.studio(); MT.shoot('dmg_' + name, views, size, samples, ev)

def holes():
    """All holes on a bent painted sheet, a pane, a plank and a tread."""
    P = {p.name: p for p in BL.meshes(BL.build())}; f = BL.atlas(BL.CELLS); parts = []; y0 = 0
    rows = [(['entry_a', 'entry_b', 'entry_c', 'entry_d', 'pellet_a', 'pellet_b', 'graze_a', 'graze_b'], 'sheet'), (['exit_a', 'exit_b', 'exit_c', 'wood_a', 'wood_b', 'tyre_a', 'tyre_b'], 'mixed'), (['glass_a', 'glass_b', 'glass_c'], 'pane')]
    def place(n, x, z, y): q = P['hole_' + n].copy(f'{n}'); [setattr(r, 'P', np.stack([r.P[:, 0] + x, -r.P[:, 2] + y, r.P[:, 1] + z], 1)) or setattr(r, 'N', np.stack([r.N[:, 0], -r.N[:, 2], r.N[:, 1]], 1)) for r in q.prims]; q.at[:] = 0; parts.append(q)
    def slab(n, x0, x1, z0, z1, mat): parts.append(G.Part(n, prims=[G.Prim(mat, [[x0, 0, z0], [x1, 0, z0], [x1, 0, z1], [x0, 0, z1]], [[0, -1, 0]] * 4, [[0, 0], [1, 0], [1, 1], [0, 1]], [[0, 1, 2], [0, 2, 3]])]))
    for r, (ns, k) in enumerate(rows): [place(n, (i - (len(ns) - 1) / 2) * (.115 if r < 2 else .30), 1.36 - r * .17 - (.09 if r == 2 else 0), -.0004) for i, n in enumerate(ns)]
    slab('paint', -.5, .5, 1.27, 1.45, 'sheet'); slab('p2', -.5, -.06, 1.10, 1.262, 'sheet'); slab('w', -.055, .17, 1.10, 1.262, 'plank'); slab('t', .175, .5, 1.10, 1.262, 'tread'); slab('g', -.5, .5, .74, 1.09, 'pane')
    M = dict(BL.mats(f), sheet=dict(color=(.012, .022, .06), rough=.16), plank=dict(color=(.16, .085, .04), rough=.6), tread=dict(color=(.03, .029, .028), rough=.85), pane=dict(color=(.02, .025, .024), rough=.05)); q = os.path.join(TMP, 'holes_board.glb'); G.write(q, parts, mats=M)
    show('holes', [(q, (0, 0))], {'board': ((.25, -1.75, 1.32), (0, 0, 1.10), 62), 'close': ((-.10, -.42, 1.42), (-.17, 0, 1.27), 50)}, (1100, 800), 32)

def main():
    a = sys.argv[1:]
    if a[0] == 'holes': return holes()
    import damage as D
    for car in a[0].split(','):
        for st in a[1].split(','):
            f, extra = D.state_glb(car, st); sh = a[2].split(',') if len(a) > 2 else ['fl', 'side']; show(f'{car}_{st}', [(f, (0, 0))], {s: SHOTS[s] for s in sh}, **extra)
if __name__ == '__main__': main()
