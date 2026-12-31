"""Sky, clouds, weather and the wet-surface function for BCEnvironment. build() makes the assets, populate(ctx) puts the rig into the map.

Everything goes to /Game/Generated/Environment:
  MPC_Environment  the weather as numbers, for any material (names in docs/unreal/environment.md)
  MF_Weather       puts dust, water, puddles, ripples and snow on any surface: use it in every outdoor material
  RT_Shelter       heights around the camera, so that it does not rain indoors
  M_Sky M_Stars M_Clouds M_Front M_Drops M_Splashes M_Bolt M_HeatHaze  used by ABCEnvironmentRig, which finds them by name
"""
import importlib
import os
import unreal
from bc import emptying
from bc import environment_shaders as shaders

DIR = '/Game/Generated/Environment'
MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty

SCALARS = {'Seconds': 0, 'CloudBase': 1300, 'Wetness': 0, 'Puddles': 0, 'Rain': 0, 'Snowfall': 0, 'SnowCover': 0, 'SettledDust': 0, 'DustInAir': 0, 'CloudCover': .26, 'Storm': 0, 'Night': 0, 'SkyGain': 1}
VECTORS = {'Wind': (0, 1, 2.6, 0), 'Sun': (-.5, 0, .86, 80000), 'Moon': (0, 0, -1, 0), 'Sky': (0, .572, 3000, 0), 'CloudDrift': (0, 0, 0, 0), 'Shelter': (0, 0, 0, 0), 'Flash': (0, 0, 0, 0),
           'CloudFrontA': (0, 0, 1, 0), 'CloudFrontASize': (1, 1, 0, 0), 'CloudFrontB': (0, 0, 1, 0), 'CloudFrontBSize': (1, 1, 0, 0)}


def tools():
    return unreal.AssetToolsHelpers.get_asset_tools()


def asset(name, cls, factory):
    """The asset if it is there, a new one if not. References from elsewhere stay valid."""
    path = DIR + '/' + name
    if EAL.does_asset_exist(path):
        found = EAL.load_asset(path)
        if isinstance(found, cls):
            return found
        EAL.delete_asset(path)
    made = tools().create_asset(name, DIR, cls, factory)
    if not made:
        raise RuntimeError('could not create ' + path)
    return made


def put(target, **values):
    for key, value in values.items():
        target.set_editor_property(key, value)
    return target


def has(target, name):
    try:
        target.get_editor_property(name)
        return True
    except Exception:
        return False


# ---------------------------------------------------------------- textures

def source_dir():
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'SourceArt', 'environment')


def texture(name, srgb, compression):
    task = unreal.AssetImportTask()
    put(task, filename=os.path.join(source_dir(), name + '.png'), destination_path=DIR, destination_name=name, automated=True, replace_existing=True, save=False)
    tools().import_asset_tasks([task])
    tex = EAL.load_asset(DIR + '/' + name)
    if not tex:
        raise RuntimeError('could not import ' + name)
    put(tex, srgb=srgb, compression_settings=compression)
    return tex


def cloud_noise():
    sheet = texture('T_CloudNoise', False, unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
    put(sheet, mip_gen_settings=unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    volume = asset('VT_CloudNoise', unreal.VolumeTexture, unreal.VolumeTextureFactory())
    # The volume reads 64 slices of 128 x 128 out of the 8 x 8 sheet.
    put(volume, srgb=False, compression_settings=unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
    first = next((n for n in ('source2d_', 'source_2d_', 'source2_d_') if has(volume, n + 'texture')), None)
    if not first:
        raise RuntimeError('unreal.VolumeTexture has no property for its source texture under a known name')
    put(volume, **{first + 'tile_size_x': 128, first + 'tile_size_y': 128})
    put(volume, **{first + 'texture': sheet})
    EAL.save_loaded_asset(volume)
    return volume


# ---------------------------------------------------------------- a thin layer over the material editor

class Graph:
    def __init__(self, target):
        self.target = target
        self.function = isinstance(target, unreal.MaterialFunction)
        self.count, self.errors = 0, []
        if self.function:
            emptying.function(target)
        else:
            emptying.material(target)

    def node(self, name, **values):
        cls = getattr(unreal, 'MaterialExpression' + name)
        x, y = -400 - 300 * (self.count // 12), 120 * (self.count % 12)
        self.count += 1
        made = MEL.create_material_expression_in_function(self.target, cls, x, y) if self.function else MEL.create_material_expression(self.target, cls, x, y)
        if not made:
            raise RuntimeError('no material node ' + name)
        return put(made, **values)

    def link(self, source, target, pin=''):
        node, out = source if isinstance(source, tuple) else (source, '')
        if not MEL.connect_material_expressions(node, out, target, pin):
            unreal.log_warning('environment: could not connect to ' + pin + ' in ' + self.target.get_name())

    def out(self, source, prop):
        node, out = source if isinstance(source, tuple) else (source, '')
        if not MEL.connect_material_property(node, out, prop):
            unreal.log_warning('environment: could not connect ' + str(prop) + ' in ' + self.target.get_name())

    def shared(self, name):
        """A value of MPC_Environment."""
        return self.node('CollectionParameter', collection=EAL.load_asset(DIR + '/MPC_Environment'), parameter_name=name)

    def vector(self, name, value=(0, 0, 0, 0)):
        node = self.node('VectorParameter', parameter_name=name, default_value=unreal.LinearColor(*value))
        # The first pin of a colour has no alpha: put it back.
        both = self.node('AppendVector')
        self.link(node, both, 'A')
        self.link((node, 'A'), both, 'B')
        return both

    def scalar(self, name, value=0.0):
        return self.node('ScalarParameter', parameter_name=name, default_value=value)

    def position(self, before_offsets=False):
        """World position in cm as ordinary numbers. The map is 5 km wide: plain floats are good to a millimetre."""
        node = self.node('WorldPosition')
        if before_offsets:
            put(node, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        plain = self.node('TruncateLWC')
        self.link(node, plain)
        return plain

    def camera(self):
        plain = self.node('TruncateLWC')
        self.link(self.node('CameraPositionWS'), plain)
        return plain

    def texture(self, tex, linear=True):
        kind = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if linear else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
        return self.node('TextureObject', texture=tex, sampler_type=kind)

    def uv(self, index):
        return self.node('TextureCoordinate', coordinate_index=index)

    def code(self, name, sources, extra=()):
        """A Custom node with one of the snippets of environment_shaders.py."""
        inputs, size, text = getattr(shaders, name)
        kinds = {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 2: unreal.CustomMaterialOutputType.CMOT_FLOAT2, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3, 4: unreal.CustomMaterialOutputType.CMOT_FLOAT4}
        pins = []
        for pin, _ in inputs:
            entry = unreal.CustomInput()
            entry.set_editor_property('input_name', pin)
            pins.append(entry)
        outs = []
        for pin, width in extra:
            entry = unreal.CustomOutput()
            entry.set_editor_property('output_name', pin)
            entry.set_editor_property('output_type', kinds[width])
            outs.append(entry)
        node = self.node('Custom', description=name, output_type=kinds[size], inputs=pins)
        if outs:
            put(node, additional_outputs=outs)
        put(node, code=text)
        missing = [pin for pin, _ in inputs if pin not in sources]
        if missing:
            raise RuntimeError(name + ' needs ' + ', '.join(missing))
        for pin, _ in inputs:
            self.link(sources[pin], node, pin)
        return node

    def mask(self, source, channels):
        node = self.node('ComponentMask', r='r' in channels, g='g' in channels, b='b' in channels, a='a' in channels)
        self.link(source, node)
        return node

    def finish(self):
        if self.function:
            MEL.update_material_function(self.target, None)
        else:
            MEL.layout_material_expressions(self.target)
            self.errors = [str(e) for e in MEL.recompile_material(self.target) or ()]
            for error in self.errors:
                unreal.log_warning('environment: ' + self.target.get_name() + ' does not compile: ' + error)
        EAL.save_loaded_asset(self.target)
        return self.target


def material(name, domain=None, blend=None, model=None, **values):
    made = asset(name, unreal.Material, unreal.MaterialFactoryNew())
    if domain:
        put(made, material_domain=domain)
    if blend:
        put(made, blend_mode=blend)
    if model:
        put(made, shading_model=model)
    put(made, **values)
    return Graph(made)


UNLIT = unreal.MaterialShadingModel.MSM_UNLIT

# ---------------------------------------------------------------- shared values

def collection():
    made = asset('MPC_Environment', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    # Keep the parameters that are there: their hidden ids are what materials refer to.
    scalars = {str(p.get_editor_property('parameter_name')): p for p in made.get_editor_property('scalar_parameters')}
    vectors = {str(p.get_editor_property('parameter_name')): p for p in made.get_editor_property('vector_parameters')}
    if set(scalars) != set(SCALARS):
        for name, value in SCALARS.items():
            if name not in scalars:
                entry = unreal.CollectionScalarParameter()
                put(entry, parameter_name=name, default_value=float(value))
                scalars[name] = entry
        made.set_editor_property('scalar_parameters', [scalars[name] for name in SCALARS])
    if set(vectors) != set(VECTORS):
        for name, value in VECTORS.items():
            if name not in vectors:
                entry = unreal.CollectionVectorParameter()
                put(entry, parameter_name=name, default_value=unreal.LinearColor(*value))
                vectors[name] = entry
        made.set_editor_property('vector_parameters', [vectors[name] for name in VECTORS])
    EAL.save_loaded_asset(made)
    return made


def shelter_map():
    made = asset('RT_Shelter', unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
    put(made, render_target_format=unreal.TextureRenderTargetFormat.RTF_R32F, size_x=512, size_y=512, clear_color=unreal.LinearColor(1000000, 0, 0, 0),
        address_x=unreal.TextureAddress.TA_CLAMP, address_y=unreal.TextureAddress.TA_CLAMP)
    EAL.save_loaded_asset(made)
    return made


# ---------------------------------------------------------------- materials

def sky(moon, milky, noise):
    g = material('M_Sky', blend=unreal.BlendMode.BLEND_OPAQUE, model=UNLIT, two_sided=True, is_sky=True)
    own = g.code('MOON_AND_STARLIGHT', {'CamVec': g.node('CameraVectorWS'), 'Moon': g.shared('Moon'), 'Sun': g.shared('Sun'), 'Sky': g.shared('Sky'), 'MoonTex': g.texture(moon, False), 'MilkyTex': g.texture(milky, False)})
    air = g.node('Add')
    # Dust dims the sun that lights the engine's sky; the gain gives the sky its own share back.
    lifted = g.node('Multiply')
    g.link(g.node('SkyAtmosphereViewLuminance'), lifted, 'A')
    g.link(g.shared('SkyGain'), lifted, 'B')
    high = g.code('CIRRUS', {'CamVec': g.node('CameraVectorWS'), 'Air': lifted, 'Cover': g.shared('CloudCover'), 'Storm': g.shared('Storm'), 'Noise': g.texture(noise)})
    g.link(high, air, 'A')
    g.link(g.node('SkyAtmosphereLightDiskLuminance'), air, 'B')
    total = g.node('Add')
    g.link(air, total, 'A')
    g.link(own, total, 'B')
    g.out(total, MP.MP_EMISSIVE_COLOR)
    g.finish()


def stars(moon, milky):
    g = material('M_Stars', blend=unreal.BlendMode.BLEND_MASKED, model=UNLIT, two_sided=True, is_sky=True, opacity_mask_clip_value=.5)
    star = g.code('STAR', {'CamVec': g.node('CameraVectorWS'), 'Corner': g.uv(0), 'A': g.uv(1), 'B': g.uv(2), 'PixelAngle': g.scalar('PixelAngle', .0007), 'Haze': g.scalar('Haze', .1), 'Seconds': g.shared('Seconds')})
    # The card of a star covers the dome, so it has to carry the same glow of the night, or every star stands in a dark ring.
    behind = g.code('MOON_AND_STARLIGHT', {'CamVec': g.node('CameraVectorWS'), 'Moon': g.shared('Moon'), 'Sun': g.shared('Sun'), 'Sky': g.shared('Sky'), 'MoonTex': g.texture(moon, False), 'MilkyTex': g.texture(milky, False)})
    glow = g.node('Add')
    g.link(g.node('SkyAtmosphereViewLuminance'), glow, 'A')
    g.link(behind, glow, 'B')
    total = g.node('Add')
    g.link(g.mask(star, 'rgb'), total, 'A')
    g.link(glow, total, 'B')
    g.out(total, MP.MP_EMISSIVE_COLOR)
    g.out(g.mask(star, 'a'), MP.MP_OPACITY_MASK)
    g.finish()


def clouds(noise):
    """Four ways to say the same. First the old pins with rich light, the form that has been seen in the engine; the others are for the day it refuses that one.
    The first that compiles stays, and every error line is in the log."""
    first = []
    for rich in (True, False):
        for layered in (False, True):
            way = ('a Substrate volume' if layered else 'the old pins') + (', light from several bounces' if rich else ', simple light')
            try:
                errors = cloud_material(noise, layered, rich)
            except Exception as error:
                errors = [str(error)]
            if not errors:
                unreal.log('environment: M_Clouds compiles as ' + way)
                return
            first.append(way + ': ' + ' / '.join(errors[:3]))
            unreal.log_warning('environment: M_Clouds fails as ' + first[-1])
    raise RuntimeError('M_Clouds does not compile in any form. ' + ' | '.join(first))


def cloud_material(noise, layered, rich):
    g = material('M_Clouds', domain=unreal.MaterialDomain.MD_VOLUME, blend=unreal.BlendMode.BLEND_ADDITIVE, used_with_volumetric_cloud=True)
    cloud = g.code('CLOUD', {'Pcm': g.position(), 'Cover': g.shared('CloudCover'), 'Storm': g.shared('Storm'), 'Base': g.shared('CloudBase'), 'Drift': g.shared('CloudDrift'), 'FA': g.shared('CloudFrontA'), 'FAS': g.shared('CloudFrontASize'),
                             'FB': g.shared('CloudFrontB'), 'FBS': g.shared('CloudFrontBSize'), 'Flash': g.shared('Flash'), 'Noise': g.texture(noise)})
    # Each number as a colour of its own: these pins want three channels.
    three = {}
    for channel in 'rba':
        three[channel] = g.node('Multiply')
        g.link(g.mask(cloud, channel), three[channel], 'A')
        g.link(g.node('Constant3Vector', constant=unreal.LinearColor(*((.78, .86, 1) if channel == 'b' else (1, 1, 1)), 1)), three[channel], 'B')
    white = g.node('Constant3Vector', constant=unreal.LinearColor(.985, .985, .985, 1))
    if layered:
        volume = g.node('SubstrateVolumetricFogCloudBSDF')
        names = [str(n) for n in MEL.get_material_expression_input_names(volume)]
        plain = lambda text: ''.join(c for c in text.lower() if c.isalnum())
        for wanted, source in (('albedo', white), ('extinction', three['r']), ('emissive', three['b']), ('ambientocclusion', g.mask(cloud, 'a'))):
            pin = next((n for n in names if plain(n).startswith(wanted)), None)
            if pin is None:
                raise RuntimeError(f'the volume node has no pin {wanted}; it has {names}')
            g.link(source, volume, pin)
        g.out(volume, MP.MP_FRONT_MATERIAL)
    else:
        g.out(white, MP.MP_BASE_COLOR)
        # In a volume this pin is the extinction.
        g.out(three['r'], MP.MP_SUBSURFACE_COLOR)
        g.out(three['b'], MP.MP_EMISSIVE_COLOR)
        g.out(g.mask(cloud, 'a'), MP.MP_AMBIENT_OCCLUSION)
    if rich:
        # Silver linings forward, a weak lobe back; two extra bounces inside; light from the ground; the thin edges found with little work.
        more = g.node('VolumetricAdvancedMaterialOutput', const_phase_g=.75, const_phase_g2=-.18, const_phase_blend=.32, multi_scattering_approximation_octave_count=2, const_multi_scattering_contribution=.72, const_multi_scattering_occlusion=.26, const_multi_scattering_eccentricity=.45, ground_contribution=True, ray_march_volume_shadow=True)
        g.link(g.mask(cloud, 'g'), more, 'Conservative Density')
    g.finish()
    return g.errors


def front(noise):
    g = material('M_Front', blend=unreal.BlendMode.BLEND_ALPHA_COMPOSITE, model=UNLIT, two_sided=True, disable_depth_test=True, use_translucency_vertex_fog=False)
    volume = g.code('FRONT', {'Pcm': g.position(), 'Ccm': g.camera(), 'SceneZ': g.node('SceneDepth'), 'PixelZ': g.node('PixelDepth'), 'Side': g.node('TwoSidedSign'), 'Edge': g.vector('Edge', (0, 0, 1, 0)), 'Size': g.vector('Size', (1700, 2200, 700, 0)),
                              'Look': g.vector('Look', (0, 1, 32, 1)), 'SunColour': g.vector('SunColour', (90000, 80000, 70000, 0)), 'SkyColour': g.vector('SkyColour', (3000, 3300, 4000, 0)), 'Sun': g.shared('Sun'), 'Flash': g.shared('Flash'), 'Seconds': g.shared('Seconds'), 'Noise': g.texture(noise)})
    g.out(g.mask(volume, 'rgb'), MP.MP_EMISSIVE_COLOR)
    g.out(g.mask(volume, 'a'), MP.MP_OPACITY)
    g.finish()


def drops(roofs):
    lit = dict(blend=unreal.BlendMode.BLEND_TRANSLUCENT, model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    g = material('M_Drops', **lit)
    drop = g.vector('Drop', (0, 1, 1000, 0))
    move = g.code('DROPS', {'Local': g.node('PreSkinnedPosition'), 'Corner': g.uv(0), 'A': g.uv(1), 'B': g.uv(2), 'Camera': g.vector('Camera'), 'Travel': g.vector('Travel'), 'Velocity': g.vector('Velocity', (0, 0, -7, 0)), 'Drop': drop, 'SH': g.shared('Shelter'), 'Roofs': g.texture(roofs)})
    g.out(move, MP.MP_WORLD_POSITION_OFFSET)
    # Water and snow take the colour of the light, soil its own.
    soil = g.node('LinearInterpolate')
    g.link(g.node('Constant3Vector', constant=unreal.LinearColor(.92, .95, 1, 1)), soil, 'A')
    g.link(g.node('Constant3Vector', constant=unreal.LinearColor(.42, .29, .18, 1)), soil, 'B')
    is_soil = g.node('Saturate')
    less = g.node('Subtract', const_b=1.0)
    g.link(g.mask(drop, 'r'), less, 'A')
    g.link(less, is_soil)
    g.link(is_soil, soil, 'Alpha')
    g.out(soil, MP.MP_BASE_COLOR)
    g.out(g.node('Constant', r=1.0), MP.MP_ROUGHNESS)
    g.out(g.code('DROP_OPACITY', {'Corner': g.uv(0), 'B': g.uv(2), 'PixelZ': g.node('PixelDepth'), 'Drop': drop}), MP.MP_OPACITY)
    g.finish()

    g = material('M_Splashes', **lit)
    move = g.code('SPLASHES', {'Local': g.node('PreSkinnedPosition'), 'Corner': g.uv(0), 'A': g.uv(1), 'B': g.uv(2), 'Camera': g.vector('Camera'), 'Drop': g.vector('Drop', (0, 1, 1000, 0)), 'SH': g.shared('Shelter'), 'Seconds': g.shared('Seconds'), 'Roofs': g.texture(roofs)})
    g.out(move, MP.MP_WORLD_POSITION_OFFSET)
    g.out(g.node('Constant3Vector', constant=unreal.LinearColor(.92, .95, 1, 1)), MP.MP_BASE_COLOR)
    g.out(g.node('Constant', r=1.0), MP.MP_ROUGHNESS)
    g.out(g.code('SPLASH_OPACITY', {'Corner': g.uv(0), 'B': g.uv(2), 'PixelZ': g.node('PixelDepth'), 'Seconds': g.shared('Seconds')}), MP.MP_OPACITY)
    g.finish()


def bolt():
    g = material('M_Bolt', blend=unreal.BlendMode.BLEND_OPAQUE, model=UNLIT, used_with_instanced_static_meshes=True)
    glow = g.node('Multiply')
    # The channel itself is far brighter; this is what is left after the eye has spread it over a hand's breadth.
    g.link(g.node('Constant3Vector', constant=unreal.LinearColor(300000, 340000, 420000, 1)), glow, 'A')
    g.link(g.scalar('Light'), glow, 'B')
    g.out(glow, MP.MP_EMISSIVE_COLOR)
    g.finish()


def heat_haze():
    g = material('M_HeatHaze', domain=unreal.MaterialDomain.MD_POST_PROCESS)
    where = unreal.BlendableLocation
    put(g.target, blendable_location=getattr(where, 'BL_SCENE_COLOR_BEFORE_DOF', None) or getattr(where, 'BL_BEFORE_TONEMAPPING'))
    here = g.node('ScreenPosition')
    moved = g.code('HEAT', {'UV': (here, 'ViewportUV'), 'SceneZ': g.node('SceneDepth'), 'CamVec': g.node('CameraVectorWS'), 'Seconds': g.shared('Seconds')})
    picture = g.node('SceneTexture', scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    g.link(moved, picture, 'UVs')
    g.out(g.mask((picture, 'Color'), 'rgb'), MP.MP_EMISSIVE_COLOR)
    g.finish()


def four(value):
    """Python in 5.8 makes an empty Vector4f only; the numbers are set one by one."""
    if not hasattr(unreal, 'Vector4f'):
        return unreal.Vector4(*value)
    made = unreal.Vector4f()
    for name, number in zip('xyzw', value):
        made.set_editor_property(name, number)
    return made


def surface(noise, roofs):
    """MF_Weather. Put it between the texture work and the material's outputs."""
    fn = asset('MF_Weather', unreal.MaterialFunction, unreal.MaterialFunctionFactoryNew())
    put(fn, description='Dust, water, puddles, ripples and snow from BCEnvironment', expose_to_library=True)
    g = Graph(fn)
    vec, one = unreal.FunctionInputType.FUNCTION_INPUT_VECTOR3, unreal.FunctionInputType.FUNCTION_INPUT_SCALAR

    def pin(name, kind, value, order, text):
        return g.node('FunctionInput', input_name=name, input_type=kind, preview_value=four(value), use_preview_value_as_default=True, sort_priority=order, description=text)

    values = {'Colour': pin('BaseColor', vec, (.5, .5, .5, 0), 0, 'Linear base colour of the dry surface'),
              'Rough': pin('Roughness', one, (.7, 0, 0, 0), 1, 'Dry roughness'),
              'N': pin('Normal', vec, (0, 0, 1, 0), 2, 'Normal in tangent space'),
              'Porosity': pin('Porosity', one, (.6, 0, 0, 0), 3, '0 glass and paint, 0.3 varnished wood, 0.6 brick, 0.9 bare earth'),
              'Height': pin('Height', one, (.5, 0, 0, 0), 4, '0 joints and hollows, 1 tops: water and snow start low'),
              'Pcm': g.position(True), 'Nw': g.node('VertexNormalWS'), 'SH': g.shared('Shelter'), 'Noise': g.texture(noise), 'Roofs': g.texture(roofs)}
    for name in ('Wetness', 'Puddles', 'Rain', 'SnowCover', 'SettledDust', 'Wind', 'Seconds'):
        values[name] = g.shared(name)
    wet = g.code('SURFACE', values, shaders.SURFACE_OUTPUTS)
    for order, (name, out) in enumerate((('BaseColor', 'return'), ('Roughness', 'OutRough'), ('Normal', 'OutNormal'), ('Wet', 'OutWet'), ('Snow', 'OutSnow'))):
        end = g.node('FunctionOutput', output_name=name, sort_priority=order)
        g.link((wet, out), end)
    g.finish()


def build():
    importlib.reload(shaders)
    if not EAL.does_directory_exist(DIR):
        EAL.make_directory(DIR)
    color = unreal.TextureCompressionSettings.TC_DEFAULT
    collection()
    roofs = shelter_map()
    noise = cloud_noise()
    moon, milky = texture('T_Moon', True, color), texture('T_MilkyWay', True, color)
    failed = []
    for step in (lambda: surface(noise, roofs), lambda: sky(moon, milky, noise), lambda: stars(moon, milky), lambda: clouds(noise), lambda: front(noise), lambda: drops(roofs), bolt, heat_haze):
        try:
            step()
        except Exception as error:  # one broken node must not cost the whole sky
            failed.append(str(error))
            unreal.log_error('environment: ' + str(error))
    EAL.save_directory(DIR, only_if_is_dirty=True, recursive=True)
    if failed:
        raise RuntimeError('environment: ' + '; '.join(failed))


def populate(ctx):
    """Called by bc/world.py with the open map."""
    actors = ctx.actors
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.BCEnvironmentRig):
            actors.destroy_actor(actor)
    rig = actors.spawn_actor_from_class(unreal.BCEnvironmentRig, unreal.Vector(0, 0, 0))
    if not rig:
        raise RuntimeError('could not place BCEnvironmentRig')
    rig.set_actor_label('Environment')
    rig.tags = ['BCGenerated:environment']
