"""tools/blender.sh assets-src/animals/look.py bay,grey,mule views name : painted animals in daylight -> shots/blender/<name>.jpg. W= height of a view, HARNESS=0 bare, LEVEL=1 or 2 the lighter versions"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, numpy as np, kit, clay, coat, rig, shape, hair, harness
def picture(name, a, color=True, folder=None):
    from PIL import Image
    a = np.clip(a, 0, 1)
    if color: a = np.concatenate([np.where(a[..., :3] < .0031308, a[..., :3] * 12.92, 1.055 * a[..., :3] ** (1 / 2.4) - .055), a[..., 3:]], -1)
    f = os.path.join(folder or coat.TMP, name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); Image.fromarray((a * 255 + .5).astype('u1')).save(f, compress_level=1); return f
def material(name, px, two=False):
    m = kit.material(name); n, l = m.node_tree.nodes, m.node_tree.links; b = kit.principled(m)
    def tex(k, a, color): i = n.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(picture(f'{name}_{k}', a, color), check_existing=False); i.image.colorspace_settings.name = 'sRGB' if color else 'Non-Color'; return i
    c = tex('base', px['rgb'] if 'alpha' not in px else np.dstack([px['rgb'], px['alpha']]), True); l.new(c.outputs[0], b.inputs['Base Color'])
    if 'alpha' in px: l.new(c.outputs[1], b.inputs['Alpha'])
    l.new(tex('rough', np.repeat(px['rough'][..., None], 3, 2), False).outputs[0], b.inputs['Roughness'])
    if 'metal' in px: l.new(tex('metal', np.repeat(px['metal'][..., None], 3, 2), False).outputs[0], b.inputs['Metallic'])
    if 'nrm' in px: q = n.new('ShaderNodeNormalMap'); l.new(tex('nrm', px['nrm'] * .5 + .5, False).outputs[0], q.inputs['Color']); l.new(q.outputs[0], b.inputs['Normal'])
    return m
def lay(o, uv): u = o.data.uv_layers.new(name='UVMap'); u.data.foreach_set('uv', uv.reshape(-1).astype('f4'))
def animal(name, level=0, wear=True):
    """all parts as the export puts them together"""
    import build
    px = build.pictures(name, level); mats = {}
    for n, P, N, F, uv, W, m in build.assemble(name, level, wear):
        if m not in mats: mats[m] = material(f'{name}_{m}', px[m])
        lay(clay.show(n, P, F, mats[m]), uv)
if __name__ == '__main__':
    names, views, out = sys.argv[1].split(','), sys.argv[2].split(','), sys.argv[3]; got = []
    from PIL import Image
    [coat.low(t) for t in (22000, 6600, 1700)] # may reset the scene, so before the lights
    for n in names:
        clay.scene(day=True); animal(n, int(os.environ.get('LEVEL', 0)), os.environ.get('HARNESS', '1') != '0'); p = os.path.join(kit.ROOT, 'shots', 'blender', f'{out}_{n}' if len(names) > 1 else out); os.makedirs(os.path.dirname(p), exist_ok=True); clay.shoot(views, p, int(os.environ.get('W', 520)), 24); got.append(p + '.jpg')
    if len(got) > 1: im = [Image.open(g) for g in got]; S = Image.new('RGB', (max(i.width for i in im), sum(i.height for i in im))); y = 0; [(S.paste(i, (0, sum(j.height for j in im[:k])))) for k, i in enumerate(im)]; S.save(os.path.join(kit.ROOT, 'shots', 'blender', out + '.jpg'), quality=90)
