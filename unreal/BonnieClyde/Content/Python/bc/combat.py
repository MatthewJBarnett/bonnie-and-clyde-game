"""Materials for gun smoke, fire, holes and broken things, and the asset that ties weapon models to their ids.

Everything is drawn from numbers in small HLSL snippets, so no textures are needed and nothing is copied from anywhere.
Safe to run again: it rebuilds /Game/Generated/Combat. Runs after import_art, which brings in the weapon models.
"""
import unreal

from bc import compiled, emptying, fire

ROOT = '/Game/Generated/Combat'
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty

WEAPONS = ['knife', 'bat', 'revolver', 'colt45', 'sawed_off', 'shotgun', 'rifle', 'bar', 'thompson', 'dynamite', 'molotov', 'tear_gas', 'lever_rifle']
CASINGS = {'pistol': ('casing_pistol', 'casing_45'), 'rifle': ('casing_rifle', 'casing_3006'), 'shotgun': ('casing_shotgun', 'shell_12')}

# Luminance in candela per square metre, as the exposure of the project expects.
NITS = {'flame': 9000.0, 'flash': 220000.0, 'spark': 90000.0, 'tracer': 45000.0, 'arc': 600.0}

NOISE = '''
struct N {
  float h(float2 p) { p = frac(p * float2(123.34, 345.45)); p += dot(p, p + 34.345); return frac(p.x * p.y); }
  float v(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f);
    return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + float2(1, 1)), f.x), f.y); }
  float f(float2 p) { float s = 0, a = .5; for (int k = 0; k < 5; k++) { s += a * v(p); p = p * 2.03 + 17.1; a *= .5; } return s; }
} n;
'''

# Instance data: life 0..1, seed, opacity, age in seconds, red, green, blue. See BCCombatFXSubsystem.cpp.
PUFF = NOISE + '''
float2 p = UV * 2 - 1; float r = length(p); float s = Data.y * 91.7;
float swirl = n.f(p * 1.7 + s + Data.w * .11);
float body = n.f(p * 2.6 + swirl * 1.4 + s * 1.3 - Data.w * .07);
float edge = saturate(1 - r - (body - .5) * .95);
float a = smoothstep(.02, .5, edge) * lerp(.55, 1, body);
float fade = saturate(Data.x * 14) * pow(saturate(1 - Data.x), 1.35);
return saturate(a * fade * Data.z);
'''
PUFF_SHADE = NOISE + '''
float2 p = UV * 2 - 1; float s = Data.y * 91.7;
float body = n.f(p * 2.6 + s * 1.3 - Data.w * .07);
return Tint * lerp(.62, 1.18, body);
'''
MIST = NOISE + '''
float2 p = UV * 2 - 1; float s = Data.y * 71.3;
float drops = n.f(p * 7 + s); float a = saturate(1 - length(p) * 1.05 - (drops - .45) * 1.7);
return saturate(a * 1.6 * Data.z * pow(saturate(1 - Data.x), .8));
'''
# The long side of the sprite, U, points up.
FLAME = NOISE + '''
float2 p = float2(UV.y * 2 - 1, UV.x); float s = Data.y * 53.1; float t = Data.w * 2.4;
float bend = (n.f(float2(p.x * 1.2, p.y * 1.6 - t) + s) - .5) * 1.1 * p.y;
float tongue = n.f(float2((p.x + bend) * 2.6, p.y * 2.2 - t * 1.7) + s * 2);
float width = lerp(.85, .08, pow(saturate(p.y), .8));
float shape = saturate(1 - abs(p.x + bend) / width) * smoothstep(0, .16, p.y) * smoothstep(1, .55, p.y + (tongue - .5) * .5);
float heat = saturate(shape * (.35 + tongue * 1.35)) * saturate(Data.x * 9) * saturate((1 - Data.x) * 2.2) * Data.z;
float3 deep = Tint * float3(1, .42, .18), core = float3(1, .78, .42);
return lerp(deep * .35, core, smoothstep(.25, .95, heat)) * heat * heat * Nits;
'''
FLASH = NOISE + '''
float2 p = UV * 2 - 1; float r = length(p), a = atan2(p.y, p.x), s = Data.y * 40;
float rays = pow(saturate(n.v(float2(a * 2.4 + s, s)) * 1.25), 2.2);
float glow = exp(-r * r * lerp(16, 3.2, rays)) * saturate(1 - r);
return Tint * glow * Nits * saturate(1 - Data.x);
'''
STREAK = '''
float across = 1 - abs(UV.y * 2 - 1); float along = smoothstep(0, .75, UV.x) * smoothstep(1, .93, UV.x);
return Tint * pow(saturate(across), 1.6) * along * saturate(1 - Data.x * Data.x) * Data.z * Nits;
'''
DOT = 'return Tint * Nits;'

# ---- decals. Out of one height function come colour, normal and opacity, so that they always agree.
HOLES = {  # hole radius, rim radius, raggedness, colour of the hole, colour of the fresh rim
    'wood': (.16, .46, 1.0, (.012, .008, .005), (.46, .31, .17)),
    'metal': (.20, .40, .25, (.006, .006, .006), (.42, .42, .42)),
    'glass': (.07, .95, 1.6, (.01, .012, .012), (.72, .80, .80)),
    'stone': (.10, .62, 1.1, (.10, .095, .085), (.52, .49, .44)),
    'brick': (.12, .66, 1.2, (.09, .035, .022), (.50, .20, .12)),
    'plaster': (.13, .72, 1.3, (.05, .045, .04), (.74, .71, .65)),
    'asphalt': (.10, .55, 1.0, (.02, .02, .02), (.16, .16, .16)),
    'dirt': (.20, .80, 1.2, (.04, .024, .014), (.17, .105, .06)),
    'sand': (.22, .80, .9, (.16, .11, .06), (.40, .29, .17)),
    'grass': (.20, .70, 1.2, (.03, .02, .012), (.12, .085, .045)),
    'rubber': (.12, .25, .5, (.004, .004, .004), (.03, .03, .03)),
    'cloth': (.14, .30, 1.0, (.01, .009, .008), (.16, .14, .12)),
    'paper': (.14, .30, .8, (.01, .01, .01), (.6, .57, .5)),
}
HOLE_COMMON = NOISE + '''
struct H { N m;
  float jag(float2 p, float g) { float a = atan2(p.y, p.x); return (m.f(float2(a * 1.6, 3.1) + p * 2.2) - .5) * g * .55; }
  float z(float2 p, float4 k) { float r = length(p) + jag(p, k.z) * saturate(length(p) * 2.2);
    return -smoothstep(k.x * 1.5, k.x * .6, r) * 1.0 - smoothstep(k.y, k.x, r) * .32 * (.6 + .8 * m.f(p * 9)); }
} o; float2 p = UV * 2 - 1; float4 k = Shape;
'''
HOLE_ALPHA = HOLE_COMMON + '''
float r = length(p) + o.jag(p, k.z) * saturate(length(p) * 2.2);
float rim = smoothstep(k.y, k.y * .72, r); float cracks = 0;
if (k.w > .5) { float a = atan2(p.y, p.x); float w = abs(frac(a * 1.75 + n.f(p * 3) * .55) - .5); cracks = smoothstep(.055, .0, w * (length(p) + .12)) * smoothstep(1, .55, length(p)); rim = smoothstep(.22, .10, r); }
return saturate(max(rim, cracks));
'''
HOLE_COLOR = HOLE_COMMON + '''
float r = length(p) + o.jag(p, k.z) * saturate(length(p) * 2.2);
float hole = smoothstep(k.x * 1.25, k.x * .8, r);
return lerp(Rim * (.65 + .7 * n.f(p * 8 + 5)), Hole, hole);
'''
HOLE_NORMAL = HOLE_COMMON + '''
float e = .02; float a = o.z(p, k), b = o.z(p + float2(e, 0), k), c = o.z(p + float2(0, e), k);
return normalize(float3((a - b) / e * .22, (a - c) / e * .22, 1));
'''
SCORCH_ALPHA = NOISE + '''
float2 p = UV * 2 - 1; float a = atan2(p.y, p.x); float r = length(p) + (n.f(float2(a * 2.6, 1.7)) - .5) * .5 + (n.f(p * 5) - .5) * .3;
return saturate(smoothstep(1, .18, r) * .93);
'''
SCORCH_COLOR = NOISE + 'float2 p = UV * 2 - 1; return lerp(float3(.006,.0055,.005), float3(.05,.043,.036), saturate(length(p) + n.f(p * 9) * .5 - .3));'
BLOOD_ALPHA = NOISE + '''
float2 p = UV * 2 - 1; float a = atan2(p.y, p.x); float core = smoothstep(.62, .5, length(p) + (n.f(float2(a * 1.9, 4)) - .5) * .75);
float2 c = floor(p * 9), f = frac(p * 9) - .5; float q = n.h(c + 3); float drop = smoothstep(.32 * q, .24 * q, length(f + (q - .5) * .4)) * step(.62, q) * smoothstep(1, .55, length(p));
return saturate(max(core, drop) * .94);
'''

# ---- the inside of broken things; texture coordinates are metres
WOOD_CORE = NOISE + '''
float grain = n.f(float2(UV.x * 46, UV.y * 2.2)); float fine = n.v(float2(UV.x * 420, UV.y * 9));
return lerp(float3(.33,.20,.10), float3(.62,.44,.26), saturate(grain * .8 + fine * .35)) * (.75 + .4 * n.f(UV * 7));
'''
STONE_CORE = NOISE + '''
float2 g = float2(UV.x / .215, UV.y / .075); g.x += .5 * step(1, fmod(abs(floor(g.y)), 2)); float2 c = abs(frac(g) - .5);
float joint = max(smoothstep(.44, .47, c.x), smoothstep(.40, .45, c.y)); float3 brick = lerp(float3(.30,.10,.06), float3(.50,.21,.13), n.h(floor(g)));
return lerp(brick, float3(.50,.47,.42), joint) * (.6 + .75 * n.f(UV * 60));
'''


def log(text):
    unreal.log('combat: ' + text)


def new_material(name, folder='Materials'):
    path = '%s/%s/%s' % (ROOT, folder, name)
    if EAL.does_asset_exist(path):
        material = EAL.load_asset(path)
        emptying.material(material)
        return material
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    return tools.create_asset(name, '%s/%s' % (ROOT, folder), unreal.Material, unreal.MaterialFactoryNew())


def node(material, kind, x, y, **props):
    made = MEL.create_material_expression(material, kind, x, y)
    for key, value in props.items():
        made.set_editor_property(key, value)
    return made


def constant(material, value, x, y):
    if isinstance(value, (tuple, list)):
        if len(value) == 4:
            return node(material, unreal.MaterialExpressionConstant4Vector, x, y, constant=unreal.LinearColor(*value))
        return node(material, unreal.MaterialExpressionConstant3Vector, x, y, constant=unreal.LinearColor(value[0], value[1], value[2], 1.0))
    return node(material, unreal.MaterialExpressionConstant, x, y, r=float(value))


def custom(material, code, output, inputs, x=-400, y=0):
    """A Custom node with named inputs {name: expression}."""
    made = MEL.create_material_expression(material, unreal.MaterialExpressionCustom, x, y)
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    made.set_editor_property('inputs', pins)
    made.set_editor_property('output_type', output)
    made.set_editor_property('code', code.strip())
    for name, source in inputs.items():
        MEL.connect_material_expressions(source, '', made, name)
    return made


def instance_data(material):
    """(life, seed, opacity, age) and the colour, carried from vertex to pixel."""
    def joined(first, count, x, y):
        parts = [node(material, unreal.MaterialExpressionPerInstanceCustomData, x - 500, y + 90 * i, data_index=first + i, const_default_value=0.5) for i in range(count)]
        total = parts[0]
        for i, part in enumerate(parts[1:]):
            append = node(material, unreal.MaterialExpressionAppendVector, x - 260 + 60 * i, y + 60 * i)
            MEL.connect_material_expressions(total, '', append, 'A')
            MEL.connect_material_expressions(part, '', append, 'B')
            total = append
        carried = node(material, unreal.MaterialExpressionVertexInterpolator, x, y)
        MEL.connect_material_expressions(total, '', carried, '')
        return carried
    return joined(0, 4, -900, 0), joined(4, 3, -900, 480)


FLOAT1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
FLOAT3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3


def finish(material):
    compiled.material(material)
    EAL.save_loaded_asset(material)
    return material


def particle(name, code, mode):
    """mode: soft (lit cloud), glow (light of its own)."""
    material = new_material('M_FX_' + name)
    material.set_editor_property('two_sided', True)
    material.set_editor_property('used_with_instanced_static_meshes', True)
    uv = node(material, unreal.MaterialExpressionTextureCoordinate, -1200, -200)
    data, tint = instance_data(material)
    if mode == 'glow':
        material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE)
        material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
        light = custom(material, code, FLOAT3, {'UV': uv, 'Data': data, 'Tint': tint, 'Nits': constant(material, NITS[name], -900, 900)})
        MEL.connect_material_property(light, '', MP.MP_EMISSIVE_COLOR)
        return finish(material)
    material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    alpha = custom(material, code, FLOAT1, {'UV': uv, 'Data': data})
    # Clouds melt into walls and ground instead of being cut off by them.
    soft = node(material, unreal.MaterialExpressionDepthFade, -150, 0, fade_distance_default=30.0 if name != 'gas' else 80.0)
    # An empty name is the first input, the opacity.
    MEL.connect_material_expressions(alpha, '', soft, '')
    shade = custom(material, PUFF_SHADE, FLOAT3, {'UV': uv, 'Data': data, 'Tint': tint}, -400, 300)
    MEL.connect_material_property(shade, '', MP.MP_BASE_COLOR)
    MEL.connect_material_property(soft, '', MP.MP_OPACITY)
    MEL.connect_material_property(constant(material, 1.0, -150, 500), '', MP.MP_ROUGHNESS)
    MEL.connect_material_property(constant(material, 0.0, -150, 580), '', MP.MP_SPECULAR)
    return finish(material)


def solid(name, metallic, roughness):
    material = new_material('M_FX_' + name)
    material.set_editor_property('used_with_instanced_static_meshes', True)
    _, tint = instance_data(material)
    MEL.connect_material_property(tint, '', MP.MP_BASE_COLOR)
    MEL.connect_material_property(constant(material, metallic, -200, 200), '', MP.MP_METALLIC)
    MEL.connect_material_property(constant(material, roughness, -200, 300), '', MP.MP_ROUGHNESS)
    return finish(material)


def decal(name, alpha, color, normal, roughness, inputs):
    material = new_material('M_Decal_' + name, 'Decals')
    material.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    pins = {'UV': node(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)}
    for key, value in inputs.items():
        pins[key] = constant(material, value, -900, 120 * len(pins))
    alpha_pins = {key: pins[key] for key in ('UV', 'Shape') if key in pins}
    MEL.connect_material_property(custom(material, alpha, FLOAT1, alpha_pins, -400, 0), '', MP.MP_OPACITY)
    if isinstance(color, str):
        MEL.connect_material_property(custom(material, color, FLOAT3, pins, -400, 250), '', MP.MP_BASE_COLOR)
    else:
        MEL.connect_material_property(constant(material, color, -400, 250), '', MP.MP_BASE_COLOR)
    if normal:
        MEL.connect_material_property(custom(material, normal, FLOAT3, alpha_pins, -400, 500), '', MP.MP_NORMAL)
    MEL.connect_material_property(constant(material, roughness, -400, 750), '', MP.MP_ROUGHNESS)
    return finish(material)


def broken(name):
    material = new_material('M_Break_' + name)
    uv = node(material, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    if name == 'glass':
        # Old window glass, faintly green at the edge.
        material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        material.set_editor_property('two_sided', True)
        MEL.connect_material_property(constant(material, (.55, .68, .62), -400, 0), '', MP.MP_BASE_COLOR)
        MEL.connect_material_property(constant(material, .22, -400, 150), '', MP.MP_OPACITY)
        MEL.connect_material_property(constant(material, .04, -400, 300), '', MP.MP_ROUGHNESS)
        return finish(material)
    code = WOOD_CORE if name == 'wood' else STONE_CORE
    MEL.connect_material_property(custom(material, code, FLOAT3, {'UV': uv}), '', MP.MP_BASE_COLOR)
    MEL.connect_material_property(constant(material, .85 if name == 'wood' else .95, -400, 300), '', MP.MP_ROUGHNESS)
    return finish(material)


def find_meshes():
    """Static meshes made by import_art, by lower-case name without a prefix such as SM_."""
    found = {}
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    for data in registry.get_assets_by_path('/Game/Generated', recursive=True):
        if str(data.asset_class_path.asset_name) != 'StaticMesh':
            continue
        name = str(data.asset_name).lower()
        for prefix in ('sm_', 's_'):
            if name.startswith(prefix):
                name = name[len(prefix):]
        weapon_folder = 'weapon' in str(data.package_path).lower()
        if name not in found or weapon_folder:
            found[name] = data
    return found


def find_models():
    """Model assets with moving pieces, DA_<name> in a folder with "weapon" in its path, by lower-case name."""
    found = {}
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    for data in registry.get_assets_by_path('/Game/Generated', recursive=True):
        name = str(data.asset_name).lower()
        if str(data.asset_class_path.asset_name) == 'BCModelAsset' and name.startswith('da_') and 'weapon' in str(data.package_path).lower():
            found[name[3:]] = data
    return found


def fill_visuals(particles, decals, breaks):
    path = ROOT + '/DA_CombatVisuals'
    cls = unreal.load_class(None, '/Script/BCCombat.BCCombatVisuals')
    if EAL.does_asset_exist(path):
        visuals = EAL.load_asset(path)
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property('data_asset_class', cls)
        visuals = unreal.AssetToolsHelpers.get_asset_tools().create_asset('DA_CombatVisuals', ROOT, cls, factory)

    meshes = find_meshes()
    weapons, missing = {}, []
    for name in WEAPONS:
        data = meshes.get(name)
        if data:
            weapons[name] = data.get_asset()
        else:
            missing.append(name)
    casings = {}
    for kind, names in CASINGS.items():
        data = next((meshes[n] for n in names if n in meshes), None)
        if data:
            casings[kind] = data.get_asset()

    # Hand-made Niagara systems are used on top when somebody puts them there: NS_muzzle, NS_impact_wood, NS_explosion...
    systems = {}
    if EAL.does_directory_exist('/Game/Combat/FX'):
        for asset_path in EAL.list_assets('/Game/Combat/FX', recursive=True, include_folder=False):
            asset = EAL.load_asset(asset_path)
            if isinstance(asset, unreal.NiagaraSystem) and asset.get_name().startswith('NS_'):
                systems[asset.get_name()[3:]] = asset

    visuals.set_editor_property('weapon_meshes', weapons)
    models = find_models()
    visuals.set_editor_property('weapon_models', {name: models[name].get_asset() for name in WEAPONS if name in models})
    visuals.set_editor_property('casing_meshes', casings)
    visuals.set_editor_property('particle_materials', particles)
    visuals.set_editor_property('decals', decals)
    visuals.set_editor_property('break_materials', breaks)
    visuals.set_editor_property('niagara_systems', systems)
    EAL.save_loaded_asset(visuals)
    if missing:
        unreal.log_warning('combat: no model yet for ' + ', '.join(missing) + ' (import_art imports SourceArt/weapons)')
    log('%d weapon models, %d Niagara systems' % (len(weapons), len(systems)))


def build():
    particles = {
        'smoke': particle('smoke', PUFF, 'soft'),
        'dust': particle('dust', PUFF, 'soft'),
        'gas': particle('gas', PUFF, 'soft'),
        'blood': particle('blood', MIST, 'soft'),
        'flame': fire.flame(ROOT + '/Materials/M_FX_flame', seed=1, life=0, opacity=2, seconds=3) or particle('flame', FLAME, 'glow'),
        'flash': particle('flash', FLASH, 'glow'),
        'spark': particle('spark', STREAK, 'glow'),
        'tracer': particle('tracer', STREAK, 'glow'),
        'arc': particle('arc', DOT, 'glow'),
        'chip': solid('chip', 0.0, 0.9),
        'glass': solid('glass', 0.0, 0.06),
        'casing': solid('casing', 1.0, 0.32),
    }
    decals = {}
    for name, (hole, rim, rag, dark, fresh) in HOLES.items():
        shape = (hole, rim, rag, 1.0 if name == 'glass' else 0.0)
        decals[name] = decal(name, HOLE_ALPHA, HOLE_COLOR, HOLE_NORMAL, .35 if name in ('metal', 'glass') else .9, {'Shape': shape, 'Hole': dark, 'Rim': fresh})
    decals['scorch'] = decal('scorch', SCORCH_ALPHA, SCORCH_COLOR, None, .97, {})
    decals['blood'] = decal('blood', BLOOD_ALPHA, (.085, .004, .003), None, .22, {})
    breaks = {name: broken(name) for name in ('glass', 'wood', 'stone')}
    fill_visuals(particles, decals, breaks)
