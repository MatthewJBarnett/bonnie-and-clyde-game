"""tools/blender.sh assets-src/animals/look.py bay,grey,mule views name : painted animals in daylight -> shots/blender/<name>.jpg. SIZE= picture size, W= height of a view"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, numpy as np, kit, clay, coat, rig, shape, hair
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
def animal(name, size=2048, tris=22000):
    L, F, uv, W = coat.low(tris); px = coat.kept_picture(name, size, tris); L0 = L
    if name == 'mule': L, J = rig.reshape(L, W)
    o = clay.show(name, L, F, material(name, px)); lay(o, uv); hp = hair.strands(coat.COATS[name]['hair']); m = material(name + '_hair', hp)
    for part, (P, N, Fa, u) in (hair.mule() if name == 'mule' else hair.horse(sock=name == 'bay')).items():
        if name == 'mule': P = rig.reshape(np.r_[L0, P], np.r_[W, hair.hang(part, P)])[0][len(L0):]
        h = clay.show(part, P, Fa, m); lay(h, u)
    P, N, Fa, u = hair.eyes(); w = np.zeros((len(P), len(rig.NAMES))); w[:, rig.NAMES.index('head')] = 1
    if name == 'mule': P = rig.reshape(np.r_[L0, P], np.r_[W, w])[0][len(L0):]
    e = clay.show('eyes', P, Fa, material('eye', hair.eye_picture())); lay(e, u); return o
if __name__ == '__main__':
    names, views, out = sys.argv[1].split(','), sys.argv[2].split(','), sys.argv[3]; size = int(os.environ.get('SIZE', 2048)); got = []
    from PIL import Image
    coat.low(22000) # may reset the scene, so before the lights
    for n in names:
        clay.scene(day=True); animal(n, size); p = os.path.join(kit.ROOT, 'shots', 'blender', f'{out}_{n}' if len(names) > 1 else out); os.makedirs(os.path.dirname(p), exist_ok=True); clay.shoot(views, p, int(os.environ.get('W', 520)), 24); got.append(p + '.jpg')
    if len(got) > 1: im = [Image.open(g) for g in got]; S = Image.new('RGB', (max(i.width for i in im), sum(i.height for i in im))); y = 0; [(S.paste(i, (0, sum(j.height for j in im[:k])))) for k, i in enumerate(im)]; S.save(os.path.join(kit.ROOT, 'shots', 'blender', out + '.jpg'), quality=90)
