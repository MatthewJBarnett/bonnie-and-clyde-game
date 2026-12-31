"""Pictures in the shared studio of assets-src/cast/studio.py, in Cycles. First: python pose.py 2048 <ids>. Then
    tools/blender.sh assets-src/characters/portrait.py sheet <out.jpg> <id,id,..> [views] [WxH] [samples]     one row per view
views: any of studio.VIEWS (front three side eye bust chest full ..)"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pickle; from scene import *; import studio, time, math; from mathutils import Vector as V3
def one(i, views, size, samples):
    s = kit.reset(); studio.setup(s); s.cycles.max_bounces = 5; d = pickle.load(open(os.path.join(TMP, 'cast', i + '.pkl'), 'rb')); stage(d['parts']); fs = []; h = d['head']
    for v in views:
        z, dist, az, up, lens = studio.VIEWS[v]; k = d['height']; keep = studio.VIEWS[v]
        if dist < 2.4 and v not in ('legs', 'shoes', 'hand', 'chest'): studio.VIEWS[v] = ((h[2] + (z - .925) * 1.75 + (.0 if v != 'eye' else .003)) / k, dist, az, up, lens); f = studio.shoot('p_' + i, k, [v], size, samples, out=TMP, head=(h[0], h[1] + .0, 0)) if dist <= 1.61 else studio.shoot('p_' + i, k, [v], size, samples, out=TMP)
        else: studio.VIEWS[v] = (.92 / k, dist + .15, az, up, lens) if v[:4] == 'full' else keep; f = studio.shoot('p_' + i, k, [v], size, samples, out=TMP)
        studio.VIEWS[v] = keep; fs += f
    return fs
def daylight(s):
    """outdoors on a bright day: a low sun, a sky that is light at the horizon and dark ground, a white house front opposite, so that skin and eyes have something to mirror"""
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = .1; s.cycles.use_adaptive_sampling = True; s.cycles.max_bounces = 5; s.cycles.transparent_max_bounces = 16; s.world.use_nodes = True; t = s.world.node_tree; bg = next(n for n in t.nodes if n.type == 'BACKGROUND'); bg.inputs[1].default_value = 1.
    g = t.nodes.new('ShaderNodeNewGeometry'); x = t.nodes.new('ShaderNodeSeparateXYZ'); m = t.nodes.new('ShaderNodeMapRange'); m.inputs['From Min'].default_value = -1; r = t.nodes.new('ShaderNodeValToRGB'); e = r.color_ramp.elements; e[0].position = .0; e[0].color = (.16, .125, .09, 1); e[1].position = 1.; e[1].color = (.20, .32, .58, 1); [e.new(p) for p in (.485, .515, .66)]
    for k, c in zip((1, 2, 3), ((.19, .155, .12, 1), (.80, .84, .88, 1), (.40, .52, .74, 1))): e[k].color = c
    t.links.new(g.outputs['Incoming'], x.inputs[0]); n = t.nodes.new('ShaderNodeMath'); n.operation = 'MULTIPLY'; n.inputs[1].default_value = -1; t.links.new(x.outputs['Z'], n.inputs[0]); t.links.new(n.outputs[0], m.inputs['Value']); t.links.new(m.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], bg.inputs[0])
    d = bpy.data.lights.new('sun', 'SUN'); d.energy = 2.7; d.angle = .03; d.color = (1, .93, .82); o = bpy.data.objects.new('sun', d); s.collection.objects.link(o); o.rotation_euler = (math.radians(50), math.radians(-12), math.radians(-42)); w = bpy.data.lights.new('front', 'AREA'); w.energy = 26; w.shape = 'RECTANGLE'; w.size = 1.3; w.size_y = 1.9; w.color = (1, .97, .93); q = bpy.data.objects.new('front', w); s.collection.objects.link(q); q.location = (1.5, -2.6, 2.3); q.rotation_euler = (V3((0, 0, 1.55)) - V3(q.location)).to_track_quat('-Z', 'Y').to_euler()
    kit.mesh('wall', [(-4, 2.6, 0), (4, 2.6, 0), (4, 2.6, 4), (-4, 2.6, 4)], [(0, 1, 2, 3)], kit.material('wall', (.20, .19, .17), .95)); kit.mesh('ground', [(-6, -6, 0), (6, -6, 0), (6, 2.6, 0), (-6, 2.6, 0)], [(0, 1, 2, 3)], kit.material('ground', (.20, .165, .12), .95))
def serve(minutes):
    """takes orders from .tmp/people/orders/*.json for a while, because a place in the queue is hard to get: {who, views, size, samples, light, out}"""
    import json, glob; q = os.path.join(TMP, 'orders'); os.makedirs(q, exist_ok=True); t0 = last = time.time()
    while time.time() - t0 < minutes * 60 and time.time() - last < 75:
        fs = sorted(glob.glob(os.path.join(q, '*.json')))
        if not fs: time.sleep(2); continue
        o = json.load(open(fs[0])); os.remove(fs[0]); t = time.time()
        try:
            if 'script' in o: import runpy; sys.argv = o['script']; runpy.run_path(os.path.join(H_, o['script'][0]), run_name='__main__')
            else: shots(o['who'], o.get('views', ['three']), tuple(o.get('size', (480, 600))), o.get('samples', 48), o.get('light', 'day'), o['out'])
        except Exception as e: import traceback; traceback.print_exc()
        print('ORDER', o['out'], round(time.time() - t), 's', flush=True); last = time.time()
def shots(who, views, size, samples, light, out):
    from PIL import Image
    ims = []
    for i in who:
        s = kit.reset(); daylight(s) if light == 'day' else studio.setup(s); d = pickle.load(open(os.path.join(TMP, 'cast', i + '.pkl'), 'rb')); stage(d['parts']); h = V3(d['head']); cam = bpy.data.cameras.new('cam'); c = bpy.data.objects.new('cam', cam); s.collection.objects.link(c); s.camera = c; s.render.resolution_x, s.render.resolution_y = size; s.cycles.samples = samples
        for v in views: # degrees round, height of the frame in metres, centre above the eyes
            az, tall, up = {'three': (24, .36, -.03), 'front': (0, .36, -.03), 'side': (80, .36, -.03), 'close': (16, .17, -.035), 'eye': (12, .065, 0), 'mouth': (12, .08, -.07), 'bust': (20, .62, -.13), 'chest': (0, .74, -.24), 'whole': (12, 2.05, None), 'full': (20, 2.1, None)}[v]; t = V3((h[0], h[1] + .05, h[2] + up)) if up is not None else V3((0, 0, .93)); cam.lens = 85; cam.sensor_fit = 'VERTICAL'; cam.sensor_height = 24; r = tall / 24 * 85; a = math.radians(az); c.location = t + V3((math.sin(a) * r, -math.cos(a) * r, .02 * r)); c.rotation_euler = (t - c.location).to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(TMP, 'shot.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); ims.append(Image.open(f).convert('RGB').copy())
    n = len(views); S = Image.new('RGB', (size[0] * n, size[1] * len(who))); [S.paste(m, (k % n * size[0], k // n * size[1])) for k, m in enumerate(ims)]; S.save(os.path.join(ROOT, out), quality=93)
if __name__ == '__main__' and sys.argv[1] == 'serve': serve(float(sys.argv[2]))
elif __name__ == '__main__':
    out, who = sys.argv[2], sys.argv[3].split(','); vs = (sys.argv[4] if len(sys.argv) > 4 else 'bust,full').split(','); size = tuple(map(int, (sys.argv[5] if len(sys.argv) > 5 else '300x420').split('x'))); n = int(sys.argv[6]) if len(sys.argv) > 6 else 32; rows = [[] for _ in vs]; from PIL import Image
    for i in who:
        t = time.time()
        for k, v in enumerate(vs): rows[k] += one(i, [v], (size[0], int(size[1] * (1.75 if v[:4] == 'full' else 1))), n)
        print('RENDERED', i, round(time.time() - t), flush=True)
    im = [[Image.open(f).convert('RGB') for f in r] for r in rows]; W = size[0] * len(who); S = Image.new('RGB', (W, sum(r[0].height for r in im))); y = 0
    for r in im: [S.paste(m, (j * size[0], y)) for j, m in enumerate(r)]; y += r[0].height
    q = 92; f = out if os.path.isabs(out) else os.path.join(ROOT, out); S.save(f, quality=q)
    while os.path.getsize(f) > 490000 and q > 60: q -= 4; S.save(f, quality=q)
    print('SHEET', f, os.path.getsize(f) // 1024, 'KB')
