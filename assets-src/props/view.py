"""Cycles check of finished GLBs with their real surfaces: tools/blender.sh assets-src/props/view.py props/crate rail/locomotive:1,2 [--samples=20]
Views come from the build tables; :n picks views. Writes shots/blender/final_<name>_<i>.png."""
import sys, os, json, bpy
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.join(H, '..', 'rail')]
import kit, rk, stage
from mathutils import Vector as V
def view(path, samples=20):
    path, _, v = path.partition(':'); area, name = path.split('/'); kit.reset(); D = os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt'); cat = {e['name']: e for e in json.load(open(f'{D}/{area}/catalog.json'))}[name]; sf = cat['surfaces']; mt = json.load(open(f'{D}/{sf}')); sd = os.path.dirname(f'{D}/{sf}')
    bpy.ops.import_scene.gltf(filepath=f'{D}/{area}/{name}.glb'); ms = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    for o in list(ms):
        if o.name.startswith('UCX_'): bpy.data.objects.remove(o); ms.remove(o)
    for m in {m for o in ms for m in o.data.materials if m}:
        e = mt.get(m.name.split('.')[0])
        if e and e.get('kind') != 'flat': t = e['tint']; rk.graph(m, [f'{sd}/{e[k]}' for k in ('base_color', 'orm', 'normal')], t if t != [1, 1, 1] else None, e['chip'], e['grime'], ms[0].data.color_attributes[0].name)
        elif e and e.get('base_color'): x = m.node_tree.nodes.new('ShaderNodeTexImage'); x.image = bpy.data.images.load(f"{sd}/{e['base_color']}"); m.node_tree.links.new(x.outputs[0], kit.principled(m).inputs['Base Color'])
    vs = None; g = None
    if cat['build'].startswith('python3 assets-src/rail'): import build; kw = build.ITEMS[name][1]; vs = kw.get('views'); g = kw.get('ground', 0.)
    vs = [vs[int(i)] for i in v.split(',')] if v and vs else vs; stage.shoot('final_' + name, ms, vs, samples=samples, z0=g)
if __name__ == '__main__' or sys.argv[0] == 'view.py':
    sm = int(next((a[10:] for a in sys.argv if a.startswith('--samples=')), 20))
    for a in sys.argv[1:]:
        if not a.startswith('--'): view(a, sm)
