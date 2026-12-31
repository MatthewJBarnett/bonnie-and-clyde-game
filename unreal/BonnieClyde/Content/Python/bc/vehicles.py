"""Vehicles: effect materials (smoke, flame, sparks, tyre tracks, bullet holes), DA_VehicleEffects, and dents in the materials of every car.

Runs after import_art and materials. The cars themselves are C++ (BCVehicles): this script only gives them surfaces. Without it they drive, but
nothing smokes and nothing bends. Custom primitive data 0 to 9 is shared with bc/materials.py (CPD); 10 to 33 are six dents of four numbers, 34 is the kind of mud.
The mud of a place comes from SourceArt/vehicles/<car>_dirt.png, read with the second UV set. A car without that picture looks as before."""
import glob
import os

import unreal

from bc import emptying, fire, materials

ROOT = '/Game/Generated/Vehicles'
ART = '/Game/Generated/Art/vehicles'
DENTS = 6
FIRST_DENT = 10
DIRT_PLACE = 34
# Masters whose surfaces bend with the body. Glass breaks instead.
BENDS = ('M_BC_CarPaint', 'M_BC_Surface', 'M_BC_SurfaceMasked')

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

# ================================================================ shader code. Each is the body of a Custom node.
NOISE = '''
struct FBCNoise
{
	float Hash(float2 p) { float3 q = frac(float3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }
	float Value(float2 p)
	{
		float2 i = floor(p), f = frac(p);
		f = f * f * (3 - 2 * f);
		return lerp(lerp(Hash(i), Hash(i + float2(1, 0)), f.x), lerp(Hash(i + float2(0, 1)), Hash(i + float2(1, 1)), f.x), f.y);
	}
	float Fbm(float2 p)
	{
		float s = 0, a = 0.5;
		for (int i = 0; i < 4; i++) { s += a * Value(p); p = p * 2.03 + 17.1; a *= 0.5; }
		return s;
	}
};
FBCNoise T;
'''

# Density of one puff. Eats in from the edge with age, so a cloud tears instead of fading like a disc.
SMOKE = NOISE + '''
float2 c = UV * 2 - 1;
float r = length(c);
float n = T.Fbm(UV * 3.1 + Seed * 91.7 + float2(0, -Age * 0.9));
float fine = T.Fbm(UV * 9.3 + Seed * 37.1 + n * 1.7);
float body = saturate(1.05 - r - (1 - n) * (0.55 + 0.7 * Age));
return saturate(body * (1.1 + fine * 1.5)) * Opacity;
'''

# Colour of a flame in nits, hottest inside. OutAlpha is its cover.
FLAME = NOISE + '''
float2 c = UV * 2 - 1;
float n = T.Fbm(UV * 3.6 + Seed * 53.3 + float2(0, Age * 1.9));
float heat = saturate(1.15 - length(c) - (1 - n) * (0.75 + 0.9 * Age));
heat = pow(heat, 1.25) * Opacity;
OutAlpha = saturate(heat * 2.4);
float3 deep = float3(1.0, 0.13, 0.012), hot = float3(1.0, 0.62, 0.22);
return lerp(deep, hot, saturate(heat * 1.6)) * heat * 5200;
'''

# A tyre mark along U. Rubber is two dark bars with a clear middle, mud is a rut with tread blocks.
TRACK = NOISE + '''
float v = abs(UV.y * 2 - 1);
float2 w = World.xy * 0.02;
float grit = T.Fbm(w * 3.7 + Seed * 3);
float rubber = smoothstep(0.98, 0.72, v) * (0.45 + 0.55 * smoothstep(0.12, 0.45, v)) * saturate(grit * 1.7);
float tread = step(0.5, frac(dot(World.xy, Along.xy) * 0.14 + (UV.y > 0.5 ? 0.5 : 0)));
float mud = smoothstep(1.0, 0.8, v) * (0.55 + 0.45 * tread) * saturate(0.45 + grit);
OutColor = lerp(float3(0.012, 0.011, 0.011), float3(0.045, 0.029, 0.018) * (0.7 + 0.6 * grit), Mud);
OutRough = lerp(0.62, 0.42, Mud);
return lerp(rubber * 0.8, mud * 0.85, Mud) * Strength;
'''

# A bullet hole: torn black middle, bright bare metal, chipped paint. In glass: a white star of cracks. Returns the mask.
HOLE = NOISE + '''
float2 c = UV * 2 - 1;
float r = length(c), a = atan2(c.y, c.x);
float ragged = T.Value(float2(a * 2.5 + Seed * 60, Seed * 11)) * 0.5 + T.Value(float2(a * 7 + Seed * 31, 3)) * 0.25;
float hole = 0.27 + ragged * 0.09;
float bare = 0.42 + ragged * 0.34;
float steelMask = step(r, bare + 0.10);
float inHole = step(r, hole);
float inBare = step(r, bare) * (1 - inHole);
float3 metalColor = lerp(float3(0.42, 0.40, 0.37), float3(0.20, 0.13, 0.09), T.Value(c * 9 + Seed * 7) * 0.5);
float3 steel = inHole > 0 ? float3(0.002, 0.002, 0.002) : inBare > 0 ? metalColor : float3(0.12, 0.09, 0.07);
// Pressed inwards round the hole.
float slope = (1 - inHole) * smoothstep(bare, hole, r) * 0.9;
float3 steelN = normalize(float3(c / max(r, 0.001) * -slope, 1));

float cell = (a / 6.2831853 + 0.5) * 11 + Seed * 11;
float ray = abs(frac(cell) - 0.5);
float bend = (T.Value(float2(floor(cell) * 3.1, r * 6 + Seed * 9)) - 0.5) * 0.35;
float reach = 0.45 + 0.55 * T.Hash(float2(floor(cell), Seed * 50));
float line_ = step(abs(ray + bend) * r, 0.012 + 0.01 * (1 - r)) * step(r, reach);
float ring = step(abs(r - (0.22 + 0.05 * ragged)), 0.010) + step(abs(r - (0.38 + 0.08 * ragged)), 0.007) * step(0.35, T.Value(float2(a * 3, Seed * 9)));
float crushed = step(r, 0.085 + 0.03 * ragged);
float glassMask = saturate(line_ + ring + crushed) * step(0.03, r);

OutColor = lerp(steel, float3(0.72, 0.76, 0.75), Glass);
OutMetal = lerp(inBare, 0, Glass);
OutRough = lerp(inBare > 0 ? 0.34 : 0.85, 0.35, Glass);
OutN = lerp(steelN, float3(0, 0, 1), Glass);
return lerp(steelMask, glassMask, Glass);
'''

_DENT_INPUTS = ', '.join('D%d' % i for i in range(DENTS))
_DENT_LOOP = '''
float4 dents[%d] = { %s };
''' % (DENTS, _DENT_INPUTS)

# Pushes the metal in, all of it the same way: along its own normal the lining of a panel came out as far as the paint went in, and the two tore each other to stripes.
# Each dent: centre in the space of the part in whole centimetres, behind the point where to (0.01 to 0.99 for -1 to 1); then radius in whole centimetres and depth / 50 behind the point.
DENT_OFFSET = _DENT_LOOP + '''
float3 push = 0;
for (int i = 0; i < %d; i++)
{
	float radius = floor(dents[i].w);
	if (radius < 1) continue;
	float3 q = P - floor(dents[i].xyz);
	float3 way = normalize(frac(dents[i].xyz) * 2 - 1);
	float s = saturate(1 - dot(q, q) / (radius * radius));
	// Sheet steel folds; it does not make bowls.
	float fold = 0.72 + 0.28 * sin(dot(q, float3(0.31, 0.23, 0.27)) + floor(dents[i].x)) * sin(dot(q, float3(-0.17, 0.29, 0.21)));
	push += way * (frac(dents[i].w) * 50 * s * s * fold);
}
float whole = length(push);
return whole > 42 ? push * (42 / whole) : push;
''' % DENTS

# The same shape as a change of normal, in the space of the part.
DENT_NORMAL = _DENT_LOOP + '''
float3 slope = 0;
for (int i = 0; i < %d; i++)
{
	float radius = floor(dents[i].w);
	if (radius < 1) continue;
	float3 q = P - floor(dents[i].xyz);
	float3 way = normalize(frac(dents[i].xyz) * 2 - 1);
	float s = saturate(1 - dot(q, q) / (radius * radius));
	float depth = frac(dents[i].w) * 50;
	float3 a = float3(0.31, 0.23, 0.27), b = float3(-0.17, 0.29, 0.21);
	float sa = sin(dot(q, a) + floor(dents[i].x)), sb = sin(dot(q, b));
	float fold = 0.72 + 0.28 * sa * sb;
	float3 dFold = 0.28 * (a * cos(dot(q, a) + floor(dents[i].x)) * sb + b * cos(dot(q, b)) * sa);
	// What faces the blow goes away from it, the lining behind it comes along: the same bend, seen from the other side. What the metal slides past does not turn.
	slope -= dot(way, N) * depth * (2 * s * (-2 * q / (radius * radius)) * fold + s * s * dFold);
}
slope -= N * dot(slope, N);
return clamp(slope, -1.6, 1.6);
''' % DENTS

# Mud and dust where the picture of the car says they gather. Place: 0 red Texas mud, 1 white dust, 2 bayou, 3 winter road. Use is 0 for a car without a picture.
PLACE_DIRT = NOISE + '''
OutRough = RoughIn;
OutCover = 0;
if (Use < 0.5) return Base;
int place = (int)clamp(floor(Place + 0.5), 0, 3);
float map = place == 0 ? Tex.r : place == 1 ? Tex.g : place == 2 ? Tex.b : Tex.a;
float fine = T.Fbm(UV * 90) - 0.47;
float a = smoothstep(0, place == 1 ? 0.85 : 0.42, map * (0.3 + 0.95 * Dirt) - 0.1 + fine * 0.12) * smoothstep(0, 0.12, Dirt);
float3 dark = place == 0 ? float3(.235, .072, .030) : place == 1 ? float3(.40, .335, .25) : place == 2 ? float3(.040, .034, .024) : float3(.12, .108, .092);
float3 pale = place == 0 ? float3(.33, .125, .062) : place == 1 ? float3(.55, .475, .37) : place == 2 ? float3(.115, .098, .070) : float3(.31, .29, .26);
OutCover = a;
OutRough = lerp(RoughIn, 0.92, a);
return lerp(Base, lerp(dark, pale, saturate(T.Fbm(UV * 34 + 7) * 1.5 - 0.2)), a);
'''

KIND = dict(
    PlaceDirt=dict(code=PLACE_DIRT, result='float3', inputs=['Base', 'RoughIn', 'Tex', 'UV', 'Place', 'Dirt', 'Use'], outputs=dict(OutRough='float', OutCover='float')),
    Smoke=dict(code=SMOKE, result='float', inputs=['UV', 'Seed', 'Age', 'Opacity'], outputs={}),
    Flame=dict(code=FLAME, result='float3', inputs=['UV', 'Seed', 'Age', 'Opacity'], outputs=dict(OutAlpha='float')),
    Track=dict(code=TRACK, result='float', inputs=['UV', 'World', 'Along', 'Seed', 'Mud', 'Strength'], outputs=dict(OutColor='float3', OutRough='float')),
    Hole=dict(code=HOLE, result='float', inputs=['UV', 'Seed', 'Glass'], outputs=dict(OutColor='float3', OutMetal='float', OutRough='float', OutN='float3')),
    DentOffset=dict(code=DENT_OFFSET, result='float3', inputs=['P', 'N'] + ['D%d' % i for i in range(DENTS)], outputs={}),
    DentNormal=dict(code=DENT_NORMAL, result='float3', inputs=['P', 'N'] + ['D%d' % i for i in range(DENTS)], outputs={}),
)


class Graph(materials.Graph):
    """The graph builder of bc/materials.py, for materials that live in this module's folder."""

    def __init__(self, name, fresh=True, asset=None, **settings):
        self.name = name
        self.path = ROOT + '/Materials/' + name
        self.m = asset or materials.create(self.path, unreal.Material, unreal.MaterialFactoryNew())
        self.count = 0
        self.params = {}
        self.person = False
        if fresh:
            emptying.material(self.m)
            self.set(self.m, **dict(dict(two_sided=False, blend_mode=unreal.BlendMode.BLEND_OPAQUE, material_domain=unreal.MaterialDomain.MD_SURFACE), **settings))

    def shader(self, kind, **sources):
        k = KIND[kind]
        n = self.node('Custom')
        inputs, outputs = [], []
        for name in k['inputs']:
            i = unreal.CustomInput()
            i.set_editor_property('input_name', name)
            inputs.append(i)
        for name, type_ in k['outputs'].items():
            o = unreal.CustomOutput()
            o.set_editor_property('output_name', name)
            o.set_editor_property('output_type', getattr(unreal.CustomMaterialOutputType, self.TYPES[type_]))
            outputs.append(o)
        self.set(n, description='BC ' + kind, output_type=getattr(unreal.CustomMaterialOutputType, self.TYPES[k['result']]), inputs=inputs, additional_outputs=outputs, code=k['code'])
        for name in k['inputs']:
            self.link(sources[name], n, name)
        return n

    def instance(self, index, default=0.):
        """A number of one instance of an instanced mesh."""
        key = 'instance %d' % index
        if key not in self.params:
            self.params[key] = self.node('PerInstanceCustomData', data_index=index, const_default_value=float(default))
        return self.params[key]

    def instance_color(self):
        return self.append(self.append(self.instance(0, 1.), self.instance(1, 1.)), self.instance(2, 1.))

    def done(self, pins, usage=('INSTANCED_STATIC_MESHES',)):
        # As properties, before anything is connected: set_material_usage does not last, and the app, unlike the editor, then draws the grey default material.
        for u in usage:
            self.use(u)
        for prop, source in pins.items():
            self.result(prop, source)
        errors = MEL.recompile_material(self.m)
        if errors:
            raise RuntimeError(self.name + ' does not compile: ' + '; '.join(str(e) for e in list(errors)[:4]))
        EAL.save_loaded_asset(self.m, False)
        return self.m


# ================================================================ effect materials
def soft(g, alpha, distance):
    """Fades where the card cuts into the ground, and close to the eye."""
    near = g.one('Saturate', g.math('Divide', g.math('Subtract', g.node('PixelDepth'), 25.), 120.))
    faded = g.math('Multiply', alpha, near)
    d = g.node('DepthFade')
    if g.has_pin(d, 'Opacity'):
        g.link(faded, d, 'Opacity')
        d.set_editor_property('fade_distance_default', distance)
        return d
    return faded


def smoke():
    made = fire.smoke(ROOT + '/Materials/M_BC_VehicleSmoke')
    if made:
        return made
    g = Graph('M_BC_VehicleSmoke', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, two_sided=True, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_PER_VERTEX_NON_DIRECTIONAL)
    k = g.shader('Smoke', UV=g.node('TextureCoordinate'), Seed=g.instance(4), Age=g.instance(5), Opacity=g.instance(3))
    return g.done(dict(MP_BASE_COLOR=g.instance_color(), MP_ROUGHNESS=g.constant(1.), MP_OPACITY=soft(g, k, 60.)))


def flame():
    made = fire.flame(ROOT + '/Materials/M_BC_VehicleFlame', seed=4, life=5, opacity=3, seconds=6)
    if made:
        return made
    g = Graph('M_BC_VehicleFlame', blend_mode=unreal.BlendMode.BLEND_ADDITIVE, two_sided=True)
    g.set(g.m, shading_model=unreal.MaterialShadingModel.MSM_UNLIT)
    k = g.shader('Flame', UV=g.node('TextureCoordinate'), Seed=g.instance(4), Age=g.instance(5), Opacity=g.instance(3))
    return g.done(dict(MP_EMISSIVE_COLOR=k, MP_OPACITY=soft(g, (k, 'OutAlpha'), 25.)))


def bits():
    g = Graph('M_BC_VehicleBits')
    tint = g.instance_color()
    glow = g.math('Multiply', tint, g.math('Multiply', g.instance(3), 400.))
    return g.done(dict(MP_BASE_COLOR=tint, MP_ROUGHNESS=g.constant(.45), MP_EMISSIVE_COLOR=glow), usage=('INSTANCED_STATIC_MESHES', 'NANITE'))


def track():
    g = Graph('M_BC_TyreTrack', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    along = g.one('Transform', g.constant((1, 0, 0)), transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    world = g.one('TruncateLWC', g.node('WorldPosition'))
    k = g.shader('Track', UV=g.node('TextureCoordinate'), World=world, Along=along, Seed=g.instance(2), Mud=g.instance(1), Strength=g.instance(0))
    return g.done(dict(MP_BASE_COLOR=(k, 'OutColor'), MP_ROUGHNESS=(k, 'OutRough'), MP_OPACITY=k))


def hole():
    g = Graph('M_BC_VehicleHole', blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, opacity_mask_clip_value=.5)
    k = g.shader('Hole', UV=g.node('TextureCoordinate'), Seed=g.instance(1), Glass=g.instance(0))
    return g.done(dict(MP_BASE_COLOR=(k, 'OutColor'), MP_METALLIC=(k, 'OutMetal'), MP_ROUGHNESS=(k, 'OutRough'), MP_NORMAL=(k, 'OutN'), MP_OPACITY_MASK=k))


def stand_in():
    g = Graph('M_BC_VehicleStandIn')
    paint = g.append(g.append(g.data('PaintR'), g.data('PaintG')), g.data('PaintB'))
    lamp = g.math('Multiply', g.constant((1., .75, .45)), g.math('Multiply', g.data('Light'), 900.))
    return g.done(dict(MP_BASE_COLOR=paint, MP_ROUGHNESS=g.constant(.32), MP_EMISSIVE_COLOR=lamp), usage=('NANITE',))


def effects():
    made = dict(Smoke=smoke(), Flame=flame(), Bits=bits(), Track=track(), BulletHole=hole(), StandIn=stand_in())
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', unreal.BCVehicleEffectsAsset)
    asset = materials.create(ROOT + '/DA_VehicleEffects', unreal.BCVehicleEffectsAsset, factory)
    names = dict(Smoke='smoke', Flame='flame', Bits='bits', Track='track', BulletHole='bullet_hole', StandIn='stand_in')
    for key, material in made.items():
        asset.set_editor_property(names[key], material)
    EAL.save_loaded_asset(asset, False)


# ================================================================ dents
def normal_source(g, front):
    """What feeds the normal of the surface, as (node, output name), or None."""
    pins = [materials._norm(n) for n in MEL.get_material_expression_input_names(front)]
    feeding = list(MEL.get_inputs_for_material_expression(g.m, front))
    if 'normal' not in pins or pins.index('normal') >= len(feeding):
        return None
    node = feeding[pins.index('normal')]
    if not node:
        return None
    # The engine tells only the first wire between two nodes, and that is the colour. The shader code of bc/materials.py calls its normal OutN.
    if isinstance(node, unreal.MaterialExpressionCustom) and any(str(o.get_editor_property('output_name')) == 'OutN' for o in node.get_editor_property('additional_outputs')):
        return node, 'OutN'
    return node, MEL.get_input_node_output_name_for_material_expression(front, node) or ''


def feeding(g, front, pin):
    """The node on one input of the surface, or None."""
    pins = [materials._norm(n) for n in MEL.get_material_expression_input_names(front)]
    nodes = list(MEL.get_inputs_for_material_expression(g.m, front))
    return nodes[pins.index(pin)] if pin in pins and pins.index(pin) < len(nodes) else None


def place_dirt(g, front):
    """Lays the mud of a place between the finished surface and the light. Only in this copy: the master in bc/materials.py knows nothing of it."""
    finished = feeding(g, front, 'diffusealbedo')
    if not isinstance(finished, unreal.MaterialExpressionCustom) or not any(str(o.get_editor_property('output_name')) == 'OutRough' for o in finished.get_editor_property('additional_outputs')):
        unreal.log_warning('vehicles: %s is not built as expected, no mud of the place on it' % g.name)
        return
    gloss = feeding(g, front, 'secondroughnessweight')
    uv = g.node('TextureCoordinate', coordinate_index=1)
    picture = g.sample('PlaceDirt', 'WhiteMask', 'masks', uv)
    names = [materials._norm(n) for n in MEL.get_material_expression_output_names(picture)]
    four = (picture, 'RGBA') if 'rgba' in names else g.append(picture, (picture, 'A'))
    number = lambda name, slot: g.node('ScalarParameter', parameter_name=name, default_value=0., group='Per object', use_custom_primitive_data=True, primitive_data_index=slot)
    k = g.shader('PlaceDirt', Base=finished, RoughIn=(finished, 'OutRough'), Tex=four, UV=uv, Place=number('DirtPlace', DIRT_PLACE), Dirt=number('Dirt', materials.CPD['Dirt']), Use=g.scalar('PlaceDirtUse', 0., 'Age'))
    g.link(k, front, 'DiffuseAlbedo')
    g.link((k, 'OutRough'), front, 'Roughness')
    if gloss:
        g.link(g.math('Multiply', gloss, g.one('OneMinus', (k, 'OutCover'))), front, 'SecondRoughnessWeight')


def bent_master(master):
    """A copy of a master material whose surface gives way where the car was hit. Same parameters, so instances only change their parent."""
    name = master.get_name()
    path = ROOT + '/Materials/' + name + '_Bent'
    key = 'vehicles/' + name
    source = __file__
    if EAL.does_asset_exist(path) and not materials.stamp_changed(key, source) and not _master_newer(master, path):
        return materials.load(path)
    if EAL.does_asset_exist(path):
        # Keep the asset that instances point at; build the new one beside it and move them over.
        users = [materials.load(str(a.package_name)) for a in MEL.get_child_instances(materials.load(path))]
        for user in users:
            MEL.set_material_instance_parent(user, master)
        EAL.delete_asset(path)
    copy = EAL.duplicate_asset(master.get_path_name().split('.')[0], path)
    if not copy:
        raise RuntimeError('could not copy ' + name)

    g = Graph(name + '_Bent', fresh=False, asset=copy)
    local = g.node('LocalPosition', included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS, local_origin=unreal.LocalPositionOrigin.INSTANCE)
    turned = g.one('Transform', g.node('VertexNormalWS'), transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    dents = {}
    for i in range(DENTS):
        v = g.node('VectorParameter', parameter_name='Dent%d' % i, default_value=unreal.LinearColor(0, 0, 0, 0), group='Per object', use_custom_primitive_data=True, primitive_data_index=FIRST_DENT + i * 4)
        dents['D%d' % i] = g.append(v, (v, 'A'))
    offset = g.shader('DentOffset', P=local, N=turned, **dents)
    world = g.one('Transform', offset, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    g.result('MP_WORLD_POSITION_OFFSET', world)

    front = MEL.get_material_property_input_node(copy, unreal.MaterialProperty.MP_FRONT_MATERIAL)
    if front and 'SlabBSDF' in front.get_class().get_name():
        bend = g.shader('DentNormal', P=local, N=turned, **dents)
        tangent = g.one('Transform', bend, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
        before = normal_source(g, front)
        g.link(g.math('Add', before, tangent) if before else g.math('Add', g.constant((0, 0, 1)), tangent), front, 'Normal')
        place_dirt(g, front)
    else:
        unreal.log_warning('vehicles: %s has no single slab, its dents have no shading' % name)
    copy.set_editor_property('max_world_position_offset_displacement', 45.)
    errors = MEL.recompile_material(copy)
    if errors:
        raise RuntimeError(name + '_Bent does not compile: ' + '; '.join(str(e) for e in list(errors)[:4]))
    EAL.save_loaded_asset(copy, False)
    materials.stamp_done(key, source)
    _remember(master, path)
    return copy


def _count(material):
    return MEL.get_num_material_expressions(material)


def _remember(master, path):
    materials.stamps()['vehicles/nodes/' + path] = _count(master)
    materials.save_stamps()


def _master_newer(master, path):
    """The core rebuilt its master since the copy was made. The number of nodes is a good enough sign; materials.py changing is another."""
    return materials.stamps().get('vehicles/nodes/' + path) != _count(master) or materials.stamp_changed('vehicles/core', materials.__file__)


def dirt_pictures():
    """Car name to the texture that says where mud and dust gather, longest name first: motorcycle_police before motorcycle."""
    found = {}
    for file in glob.glob(os.path.join(materials.SOURCE, 'vehicles', '*_dirt.png')):
        car = os.path.basename(file)[:-len('_dirt.png')]
        name, folder, key = 'T_%s_dirt' % car, ROOT + '/Textures', 'vehicles/dirt/' + car
        try:
            if materials.stamp_changed(key, file) or not materials.load(folder + '/' + name):
                materials.import_texture(file, folder, name, 'masks')
                materials.stamp_done(key, file)
            found[car] = materials.load(folder + '/' + name)
        except Exception as e:
            unreal.log_warning('vehicles: no mud on %s: %s' % (car, e))
    return dict(sorted(found.items(), key=lambda pair: -len(pair[0])))


def own_instance(material, bent, made, car='', dirt=None, torn=False):
    """This module's copy of an imported instance. Copies are kept between runs, because meshes refer to them; their values are brought up to date."""
    path = material.get_path_name().split('.')[0]
    # Two cars may share an imported instance, but not a picture of their mud.
    known = path + ' ' + car + (' torn' if torn else '')
    if known in made:
        return made[known]
    if path.startswith(ROOT + '/') and path.endswith('_torn') == torn:
        own = material
        MEL.set_material_instance_parent(own, bent)
    else:
        target = ROOT + '/Materials/Bent/' + material.get_name() + ('_' + car if car and not material.get_name().endswith('_' + car) else '') + ('_torn' if torn else '')
        own = materials.load(target)
        if own:
            MEL.set_material_instance_parent(own, bent)
            for names, read, write in ((MEL.get_scalar_parameter_names, MEL.get_material_instance_scalar_parameter_value, MEL.set_material_instance_scalar_parameter_value),
                                       (MEL.get_vector_parameter_names, MEL.get_material_instance_vector_parameter_value, MEL.set_material_instance_vector_parameter_value),
                                       (MEL.get_texture_parameter_names, MEL.get_material_instance_texture_parameter_value, MEL.set_material_instance_texture_parameter_value)):
                for name in names(material):
                    if MEL.is_material_instance_parameter_overridden(material, name):
                        write(own, name, read(material, name))
        else:
            own = EAL.duplicate_asset(path, target)
            if not own:
                raise RuntimeError('could not copy ' + path)
            MEL.set_material_instance_parent(own, bent)
    if dirt:
        MEL.set_material_instance_texture_parameter_value(own, 'PlaceDirt', dirt)
        MEL.set_material_instance_scalar_parameter_value(own, 'PlaceDirtUse', 1.)
    if torn:
        # Only parts that carry the mark: with a missing or empty vertex colour a whole car would turn to bare steel.
        MEL.set_material_instance_static_switch_parameter_value(own, 'TornPaint', True)
    MEL.update_material_instance(own)
    EAL.save_loaded_asset(own, False)
    made[known] = own
    return own


def bend_art():
    """Gives every part of every car its own material instances, below the bent masters."""
    if not EAL.does_directory_exist(ART):
        unreal.log_warning('vehicles: no car models imported yet; stand-ins are shown until assets-src/vehicles has been built and imported')
        return 0
    bent, made, done = {}, {}, 0
    pictures = dirt_pictures()
    problems = []
    for path in EAL.list_assets(ART, recursive=True, include_folder=False):
        mesh = EAL.load_asset(path)
        if not isinstance(mesh, unreal.StaticMesh):
            continue
        # Wheels are too stiff to bend: they lose their tyre instead.
        # Wrecks are bent as they are, and nobody sees a dent in the distance or in a bullet hole.
        if any(word in mesh.get_name() for word in ('_wheel_', '_burnt', '_far1', '_far2', '_far3', 'bullet_holes')):
            continue
        car = next((name for name in pictures if mesh.get_name().startswith('SM_' + name + '_') or mesh.get_name() == 'SM_' + name), '')
        # Only the lighter car and its broken parts have the second UV set.
        lit = car if car and mesh.get_name().startswith(('SM_%s_lite' % car, 'SM_%s_damage' % car)) else ''
        changed = False
        for slot, entry in enumerate(mesh.get_editor_property('static_materials')):
            material = entry.get_editor_property('material_interface')
            slot_name = str(entry.get_editor_property('material_slot_name')).lower()
            if not isinstance(material, unreal.MaterialInstanceConstant):
                continue
            parent = material.get_base_material()
            # Bent by an earlier run: go back to the master it was copied from, or changes to that never arrive here.
            if parent and parent.get_name().endswith('_Bent'):
                parent = materials.load(materials.ROOT + '/' + parent.get_name()[:-len('_Bent')])
            if not parent or parent.get_name() not in BENDS:
                continue
            try:
                if parent.get_name() not in bent:
                    bent[parent.get_name()] = bent_master(parent)
                mesh.set_material(slot, own_instance(material, bent[parent.get_name()], made, lit, pictures.get(lit),
                                                     '_damage' in mesh.get_name() and slot_name.startswith(('paint', 'trim', 'detail'))))
                changed = True
            except Exception as e:
                problems.append('%s slot %d: %s' % (mesh.get_name(), slot, e))
        if changed:
            EAL.save_loaded_asset(mesh, False)
            done += 1
    materials.stamp_done('vehicles/core', materials.__file__)
    for p in problems[:10]:
        unreal.log_error('vehicles: ' + p)
    if problems:
        raise RuntimeError('%d car surfaces could not be made to bend' % len(problems))
    return done


def build():
    effects()
    count = bend_art()
    unreal.log('vehicles: effect materials ready, %d car parts can bend' % count)


if __name__ == '__main__':
    build()
