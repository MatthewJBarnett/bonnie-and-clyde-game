"""Master materials, detail textures, the weather collection, physical materials and the instances listed in material_table.json.

Other scripts use:   from bc import materials
    materials.instance('/Game/Generated/Props/MI_Rope', 'Surface', scalars={'Grime': .8}, textures={'BaseColor': tex}, phys='Cloth')
Everything a master can do is a parameter; the list with defaults is printed by materials.describe('Surface') and written in docs/unreal/core.md.
Objects change single values without an instance through custom primitive data, see CPD."""
import hashlib
import importlib
import json
import os
import time

import unreal

import build_inputs
from bc import emptying
from bc import keep
from bc import material_hlsl as hlsl

ROOT = '/Game/Generated/Materials'
CORE = '/Game/Generated/Textures/Core'
SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'SourceArt')
VERSION = 1

MEL = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary

# Custom primitive data of a mesh component. Zero is always the ordinary state, because that is what a component starts with.
CPD = dict(Sheltered=0, Dirt=1, Damage=2, Light=3, PaintR=4, PaintG=5, PaintB=6, UsePaint=7, Soaked=8, Blood=9)

# The same for people, whose numbers UBCAppearanceComponent writes: three wounds of four numbers follow from 4 on.
PERSON = dict(Dirt=0, Blood=1, Soaked=2, Pallor=3)

# Same order as PhysicalSurfaces in DefaultEngine.ini. friction, bounce, density in g/cm3
PHYSICAL = [('Dirt', .75, .1, 1.5), ('Sand', .6, .05, 1.6), ('Grass', .6, .1, 1.2), ('Asphalt', .95, .2, 2.3), ('Stone', .8, .2, 2.5), ('Brick', .85, .2, 1.9),
            ('Plaster', .7, .1, 1.2), ('Wood', .6, .25, .65), ('Metal', .45, .2, 7.8), ('Glass', .35, .2, 2.5), ('Rubber', 1., .6, 1.1), ('Cloth', .7, .05, .4),
            ('Hay', .7, .05, .15), ('Foliage', .5, .05, .5), ('Paper', .5, .05, .7), ('Water', .1, 0., 1.), ('Flesh', .7, .05, 1.), ('Mud', .4, 0., 1.7),
            ('Gravel', .65, .05, 1.8), ('Leather', .65, .15, .9)]

WORLD_SCALARS = dict(Wetness=0., Puddles=0., Rain=0., Dust=.12, Wind=.25, WindGust=.2, Night=0., Season=1., SnowCover=0.,
                     # For comparing: BC.Look.Set <name> <value>. 1 is on, 0 as it was before.
                     Contact=1., WallAge=1., Pores=1., LeafHue=1., Panes=1., Blinds=1., RoomWear=.35, RoadSoil=1.)
WORLD_VECTORS = dict(WindDirection=(1., .3, 0., 0.), DustColor=(.33, .235, .15, 1.), Shelter=(0., 0., 0., 0.),
                     # What a place does to everything that stands there: soot, bleaching, moss, drifts, and the colour of its dirt. ABCEnvironmentRig blends them.
                     Place=(0., 0., 0., 0.), PlaceGrime=(1., 1., 1., 1.))
ROOFS = '/Game/Generated/Environment/RT_Shelter'

TEXTURES = dict(Masks1='masks', Masks2='masks', Weave='masks', WeaveN='normal', GrainN='normal', PeelN='normal', SkinN='normal', White='color', WhiteMask='masks', Black='color', FlatN='normal', DefaultORM='masks', UnitORM='masks')


# ================================================================ assets
def tools():
    return unreal.AssetToolsHelpers.get_asset_tools()


def load(path):
    return EAL.load_asset(path) if EAL.does_asset_exist(path) else None


def create(path, cls, factory):
    """Returns the asset at this path, making it if needed. Existing ones are kept, so that references stay whole."""
    found = load(path)
    if found and isinstance(found, cls):
        return found
    if found:
        EAL.delete_asset(path)
    folder, name = path.rsplit('/', 1)
    made = tools().create_asset(name, folder, cls, factory)
    if not made:
        raise RuntimeError('could not create ' + path)
    return made


def color(c):
    c = tuple(c) + (1.,) * (4 - len(c))
    return unreal.LinearColor(*c[:4])


def hex_color(text):
    """'a4604a' as light, not as sRGB."""
    v = [int(text[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in v)


def configure_texture(tex, use, flip_green=False, max_size=0, group=None):
    """use: color, normal, masks (three separate greys), grey (one 16-bit height)."""
    C, S = unreal.TextureCompressionSettings, tex.set_editor_property
    S('virtual_texture_streaming', False)
    S('srgb', use == 'color')
    S('compression_settings', {'color': C.TC_BC7, 'normal': C.TC_NORMALMAP, 'masks': C.TC_MASKS, 'grey': C.TC_GRAYSCALE}[use])
    if use == 'normal':
        S('flip_green_channel', flip_green)
    if group is None:
        group = 'WORLD_NORMAL_MAP' if use == 'normal' else 'WORLD_SPECULAR' if use == 'masks' else 'WORLD'
    S('lod_group', getattr(unreal.TextureGroup, 'TEXTUREGROUP_' + group, unreal.TextureGroup.TEXTUREGROUP_WORLD))
    if max_size:
        S('max_texture_size', max_size)


def import_texture(file, folder, name, use, flip_green=False, group=None, max_size=0):
    """Imports or updates one picture. The settings are right before the first compile, so nothing is compressed twice."""
    task = unreal.AssetImportTask()
    for k, v in dict(filename=file, destination_path=folder, destination_name=name, automated=True, replace_existing=True, replace_existing_settings=False, save=False).items():
        task.set_editor_property(k, v)
    tools().import_asset_tasks([task])
    tex = load(folder + '/' + name)
    if not isinstance(tex, unreal.Texture2D):
        raise RuntimeError('could not import ' + file)
    configure_texture(tex, use, flip_green, max_size, group)
    keep.later(tex)
    return tex


def core_textures():
    for name, use in TEXTURES.items():
        # The same white twice: as a colour, and linear for masks. A mask sampler refuses a colour texture.
        file = os.path.join(SOURCE, 'core', 'T_BC_' + {'WhiteMask': 'White'}.get(name, name) + '.png')
        if not os.path.exists(file):
            raise RuntimeError('missing ' + file + '. Run git lfs pull, or assets-src/core/detail_textures.py')
        if stamp_changed('core/' + name, file) or not load(CORE + '/T_BC_' + name):
            import_texture(file, CORE, 'T_BC_' + name, use)
            stamp_done('core/' + name, file)


def core(name):
    return load(CORE + '/T_BC_' + name)


# ---- what has been imported already: Saved/BCImport/stamps.json
_stamps = None
STAMPS = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport', 'stamps.json')


def stamps():
    global _stamps
    if _stamps is None:
        try:
            with open(STAMPS, encoding='utf-8') as f:
                _stamps = json.load(f)
        except (OSError, ValueError):
            _stamps = {}
    return _stamps


def _stamp(file):
    return f'{VERSION}:{keep.content(file)}'


def _dated(file):
    """What stood there before 31 December 2026. The same date and size still count, so that nothing is imported again because of the new way."""
    s = os.stat(file)
    return f'{VERSION}:{s.st_size}:{int(s.st_mtime)}'


def stamp_changed(key, file):
    now, new = stamps().get(key), _stamp(file)
    if now and now != new and now == _dated(file):
        now = stamps()[key] = new
    return now != new


def stamp_done(key, file):
    """Written down when the asset itself is on the disk."""
    note(key, _stamp(file))


def note(key, value):
    def write():
        stamps()[key] = value
        save_stamps(False)
    keep.after(write)


_saved = 0.


def save_stamps(now=True):
    """now=False: once in five seconds is enough, there are thousands. Whoever ends a step calls it without."""
    global _saved
    if not now and time.time() - _saved < 5:
        return
    keep.write_json(STAMPS, stamps())
    keep.remember_files()
    _saved = time.time()


# ================================================================ material graphs
def _norm(s):
    return ''.join(ch for ch in str(s).lower() if ch.isalnum())


# Everything a part of a person can be drawn as: on the body, in the crowd (bc/ai.py), and by itself, as a static mesh with Nanite.
PEOPLE = ('SKELETAL_MESH', 'MORPH_TARGETS', 'CLOTHING', 'NANITE', 'INSTANCED_STATIC_MESHES', 'INSTANCED_SKINNED_MESH')


class Graph:
    """Builds one material. Values are nodes or (node, 'output name')."""

    def __init__(self, name, **settings):
        self.name = 'M_BC_' + name
        self.path = ROOT + '/' + self.name
        self.m = create(self.path, unreal.Material, unreal.MaterialFactoryNew())
        emptying.material(self.m)
        self.count = 0
        self.params = {}
        self.person = False
        plain = dict(two_sided=False, blend_mode=unreal.BlendMode.BLEND_OPAQUE, material_domain=unreal.MaterialDomain.MD_SURFACE)
        self.set(self.m, **dict(plain, **settings))

    @staticmethod
    def set(target, **props):
        for k, v in props.items():
            target.set_editor_property(k, v)

    def node(self, cls, **props):
        cls = getattr(unreal, 'MaterialExpression' + cls)
        n = MEL.create_material_expression(self.m, cls, -2400 + 260 * (self.count // 14), -1200 + 170 * (self.count % 14))
        self.count += 1
        self.set(n, **props)
        return n

    def output_name(self, node, want):
        """Finds the engine's spelling of an output. An empty name is the first output."""
        if not want:
            return ''
        for name in MEL.get_material_expression_output_names(node):
            if _norm(name) == _norm(want):
                return str(name)
        return want

    def link(self, source, target, pin=''):
        node, out = source if isinstance(source, tuple) else (source, '')
        if isinstance(node, (int, float)):
            node = self.constant(node)
        names = [str(n) for n in MEL.get_material_expression_input_names(target)]
        index = 0
        if pin:
            index = next((i for i, n in enumerate(names) if _norm(n) == _norm(pin)), -1)
            if index < 0:
                raise RuntimeError(f'{self.name}: {target.get_class().get_name()} has no input {pin}; it has {names}')
        out = self.output_name(node, out)
        if MEL.connect_material_expressions(node, out, target, names[index] if names else ''):
            return
        outputs = [str(n) for n in MEL.get_material_expression_output_names(node)]
        if not unreal.BCEditorLibrary.connect_pins(node, outputs.index(out) if out in outputs else 0, target, index):
            raise RuntimeError(f'{self.name}: cannot join {node.get_class().get_name()}.{out} to {target.get_class().get_name()}.{pin}')

    def has_pin(self, target, pin):
        return any(_norm(n) == _norm(pin) for n in MEL.get_material_expression_input_names(target))

    # ---- values
    def constant(self, v):
        if isinstance(v, (tuple, list)):
            return self.node('Constant3Vector', constant=color(v))
        return self.node('Constant', r=float(v))

    def scalar(self, name, default=0., group='Surface', cpd=None):
        if name not in self.params:
            props = dict(parameter_name=name, default_value=float(default), group=group)
            if cpd is not None:
                props.update(use_custom_primitive_data=True, primitive_data_index=cpd)
            self.params[name] = self.node('ScalarParameter', **props)
        return self.params[name]

    def vector(self, name, default=(1, 1, 1), group='Surface'):
        if name not in self.params:
            self.params[name] = self.node('VectorParameter', parameter_name=name, default_value=color(default), group=group)
        return self.params[name]

    def data(self, name):
        """A number that each object sets for itself. People have an order of their own."""
        slots = PERSON if self.person else CPD
        return self.scalar(name, 0., 'Per object', slots[name]) if name in slots else self.constant(0.)

    def world(self, name):
        key = 'world ' + name
        if key not in self.params:
            n = self.node('CollectionParameter')
            n.set_editor_property('collection', load(ROOT + '/MPC_BC_World'))
            n.set_editor_property('parameter_name', name)
            # A collection gives vectors with all four numbers.
            self.params[key] = self.one('ComponentMask', n, r=True, g=True, b=True, a=False) if name in ('WindDirection', 'DustColor', 'PlaceGrime') else n
        return self.params[key]

    def switch(self, name, on, off, default=False, group='Features'):
        s = self.node('StaticSwitchParameter', parameter_name=name, default_value=default, group=group)
        self.link(on, s, 'True')
        self.link(off, s, 'False')
        return s

    def math(self, op, a, b):
        n = self.node(op)
        self.link(a, n, 'A')
        self.link(b, n, 'B')
        return n

    def append(self, a, b):
        return self.math('AppendVector', a, b)

    def one(self, cls, source, **props):
        n = self.node(cls, **props)
        self.link(source, n)
        return n

    # ---- textures
    SAMPLERS = dict(data='SAMPLERTYPE_LINEAR_COLOR', color='SAMPLERTYPE_COLOR', normal='SAMPLERTYPE_NORMAL', masks='SAMPLERTYPE_MASKS')

    def sample(self, name, default, use, uv=None, group='Textures'):
        n = self.node('TextureSampleParameter2D', parameter_name=name, group=group)
        n.set_editor_property('texture', core(default))
        n.set_editor_property('sampler_type', getattr(unreal.MaterialSamplerType, self.SAMPLERS[use]))
        n.set_editor_property('sampler_source', unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if uv is not None:
            self.link(uv, n)
        return n

    def texture(self, name, default, use, group='Textures'):
        """A texture that shader code reads by itself."""
        if name not in self.params:
            n = self.node('TextureObjectParameter', parameter_name=name, group=group)
            n.set_editor_property('texture', load(default) if default.startswith('/') else core(default))
            n.set_editor_property('sampler_type', getattr(unreal.MaterialSamplerType, self.SAMPLERS[use]))
            n.set_editor_property('sampler_source', unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
            self.params[name] = n
        return self.params[name]

    def uv(self, tiling='Tiling', channel=0):
        base = self.node('TextureCoordinate', coordinate_index=channel)
        return self.math('Multiply', base, self.scalar(tiling, 1., 'Textures')) if tiling else base

    # ---- shader code
    TYPES = dict(float='CMOT_FLOAT1', float2='CMOT_FLOAT2', float3='CMOT_FLOAT3', float4='CMOT_FLOAT4')

    def code(self, kind, **sources):
        k = hlsl.KIND[kind]
        missing = set(k['inputs']) - set(sources)
        extra = set(sources) - set(k['inputs'])
        if missing or extra:
            raise RuntimeError(f'{self.name}: {kind} misses {sorted(missing)}, does not know {sorted(extra)}')
        n = self.node('Custom')
        inputs = []
        for name in k['inputs']:
            i = unreal.CustomInput()
            i.set_editor_property('input_name', name)
            inputs.append(i)
        outputs = []
        for name, kind_ in k['outputs'].items():
            o = unreal.CustomOutput()
            o.set_editor_property('output_name', name)
            o.set_editor_property('output_type', getattr(unreal.CustomMaterialOutputType, self.TYPES[kind_]))
            outputs.append(o)
        self.set(n, description='BC ' + kind, output_type=getattr(unreal.CustomMaterialOutputType, self.TYPES[k['result']]), inputs=inputs, additional_outputs=outputs, code=k['code'])
        for name, source in sources.items():
            self.link(source, n, name)
        return n

    # ---- the end of the graph
    def substrate(self, cls, optional=(), props=None, **pins):
        n = self.node('Substrate' + cls, **(props or {}))
        for pin, source in pins.items():
            if source is None:
                continue
            if pin in optional and not self.has_pin(n, pin):
                unreal.log_warning(f'{self.name}: {cls} has no pin {pin} in this engine; it has {list(MEL.get_material_expression_input_names(n))}')
                continue
            self.link(source, n, pin)
        return n

    def result(self, prop, source):
        node, out = source if isinstance(source, tuple) else (source, '')
        if not MEL.connect_material_property(node, self.output_name(node, out), getattr(unreal.MaterialProperty, prop)):
            raise RuntimeError(f'{self.name}: cannot connect {prop}')

    # What the properties are called where it is not simply the name of the usage.
    FLAGS = dict(SPLINE_MESH='used_with_spline_meshes')

    def use(self, usage):
        flag = self.FLAGS.get(usage, 'used_with_' + usage.lower())
        # The engine is not consistent about the plural (seen with INSTANCED_SKINNED_MESH): one wrong name must not cost a whole material.
        for name in (flag, flag + 'es', flag + 's'):
            try:
                self.m.set_editor_property(name, True)
                return
            except Exception:
                pass
        for name in (usage, usage + 'ES', usage + 'S'):
            kind = getattr(unreal.MaterialUsage, 'MATUSAGE_' + name, None)
            if kind is not None:
                MEL.set_material_usage(self.m, kind)
                return
        unreal.log_warning(f'{self.name}: this engine knows no usage {usage}')

    def finish(self, front, ao=None, mask=None, offset=None, usage=('NANITE', 'INSTANCED_STATIC_MESHES')):
        # First of all what it is used for. SetMaterialUsage compiles at once, and with an offset already joined on it crashed the editor (Nanite, M_BC_Foliage, 5.8.2).
        # As plain properties, on a material without any connection, nothing has to be compiled yet.
        for u in usage:
            self.use(u)
        self.result('MP_FRONT_MATERIAL', front)
        if ao is not None:
            self.result('MP_AMBIENT_OCCLUSION', ao)
        if mask is not None:
            self.result('MP_OPACITY_MASK', mask)
        if offset is not None:
            self.result('MP_WORLD_POSITION_OFFSET', offset)
        errors = MEL.recompile_material(self.m)
        if errors:
            raise RuntimeError(f'{self.name} does not compile: ' + '; '.join(str(e) for e in list(errors)[:4]))
        keep.now(self.m)
        unreal.log(f'materials: {self.name}, {self.count} nodes')
        return self.m


# ================================================================ pieces that several masters share
def space(g, object_space=False, skinned=False, from_actor=False):
    """Position and normal used to lay textures over an object. World space for things that stand still, object space for things that move."""
    world = g.one('TruncateLWC', g.node('WorldPosition', world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS))
    local = g.node('LocalPosition', included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS,
                   local_origin=unreal.LocalPositionOrigin.INSTANCE) if not skinned else None
    if skinned:
        # The resting body is known per vertex only; an interpolator carries it to the pixels.
        local = g.one('VertexInterpolator', g.node('PreSkinnedPosition'))
    normal = g.node('VertexNormalWS')
    turned = g.one('Transform', normal, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    p = g.switch('ObjectSpace', local, world, object_space)
    n = g.switch('ObjectSpace', turned, normal, object_space)
    height = g.one('ComponentMask', local, r=False, g=False, b=True, a=False)
    if from_actor:
        # A door or a wing hangs far above its own origin. The origin of a car lies where its tyres touch the ground.
        above = g.one('ComponentMask', from_owner(g), r=False, g=False, b=True, a=False)
        height = g.math('Add', height, g.math('Multiply', g.math('Subtract', above, height), g.scalar('HeightFromActor', 0., 'Age')))
    return dict(P=p, DX=g.one('DDX', p), DY=g.one('DDY', p), ProjN=n, UpN=normal, LocalZ=height, WP=world)


def from_owner(g):
    """Centimetres from the origin of the actor that owns the part, along the axes of the world. Subtracted before the numbers are shortened."""
    at = g.node('WorldPosition', world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    return g.one('TruncateLWC', g.math('Subtract', at, g.node('ActorPositionWS')))


def corners(g):
    """Lowest and highest corner of the mesh in its own space."""
    box = g.node('ObjectLocalBounds')
    names = [str(n) for n in MEL.get_material_expression_output_names(box)]
    low, high = (next((n for n in names if word in n.lower()), None) for word in ('min', 'max'))
    if low is None or high is None:
        unreal.log_warning(f'{g.name}: bounds have the outputs {names}; panes go without dirty edges')
        return g.constant((0, 0, 0)), g.constant((0, 0, 0))
    return (box, low), (box, high)


def weather(g, s, base, rough, metal, ao, normal, spec=None, trodden=None, touch=0., rise=None, **defaults):
    """Age and weather on top of a finished surface. defaults: Macro Grime Streaks Dust Splash Porous Puddle.
    touch: centimetres in front of the surface where the next one is looked for, for dirt and shade in corners and at the ground; 0 costs nothing."""
    d = dict(dict(Macro=.5, Grime=.35, Streaks=.25, Dust=.1, Splash=0., Porous=.7, Puddle=0.), **defaults)
    pixel = g.one('Transform', normal, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    return g.code('Weather', Base=base, Rough=rough, Metal=metal, AO=ao, N=normal, Spec=spec if spec is not None else g.scalar('Specular', .5), PixelN=pixel, **s,
                  Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Masks2=g.texture('Masks2', 'Masks2', 'masks', 'Shared'),
                  ShelterMap=g.texture('RoofMap', ROOFS, 'data', 'Shared'), Shelter=g.world('Shelter'),
                  GrimeColor=g.vector('GrimeColor', (.055, .043, .032), 'Age'), DustColor=g.world('DustColor'),
                  **{k: g.scalar(k, v, 'Age') for k, v in d.items()},
                  Sheltered=g.data('Sheltered'), Dirt=g.data('Dirt'), Soaked=g.data('Soaked'),
                  Wetness=g.world('Wetness'), Puddles=g.world('Puddles'), Rain=g.world('Rain'), WorldDust=g.world('Dust'), Time=g.node('Time'), SnowCover=g.world('SnowCover'),
                  Trodden=trodden if trodden is not None else g.scalar('Trodden', 0., 'Age'),
                  Near=g.math('Multiply', nearest(g, s, touch), touch) if touch else g.constant(1000.), Reach=g.constant(touch), Contact=g.world('Contact'), WallAge=g.world('WallAge'), Place=g.world('Place'), PlaceGrime=g.world('PlaceGrime'), Rise=rise or g.append(0., 0.), RoomWear=g.world('RoomWear'))


def nearest(g, s, reach):
    """From the global distance field, which Lumen keeps anyway. Without that field the engine answers with a large number, and nothing happens."""
    ahead = g.math('Add', s['WP'], g.math('Multiply', s['UpN'], reach))
    return g.one('Saturate', g.math('Divide', g.one('DistanceToNearestSurface', ahead), reach)) if reach else None


def box_space(g):
    """For the unit box of the building scripts: the place inside of it, and its three axes in the world, as long as its scale."""
    if 'box space' not in g.params:
        source, target = unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE, unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD
        out = {axis: g.one('Transform', g.constant(unit), transform_source_type=source, transform_type=target) for axis, unit in (('AX', (1, 0, 0)), ('AY', (0, 1, 0)), ('AZ', (0, 0, 1)))}
        out['L'] = g.node('LocalPosition', included_offsets=unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS, local_origin=unreal.LocalPositionOrigin.INSTANCE)
        g.params['box space'] = out
    return g.params['box space']


def rise_in_box(g):
    """How high above the lower edge of its box a point lies, and how high the box is, in centimetres. A partition is one box from floor to ceiling."""
    k = box_space(g)
    return g.code('Rise', L=k['L'], AZ=k['AZ'], Boxed=g.switch('BoxEdges', 1., 0.))


def instance_number(g, index):
    key = f'number {index}'
    if key not in g.params:
        g.params[key] = g.node('PerInstanceCustomData', data_index=index, const_default_value=0.)
    return g.params[key]


def instance_tint(g):
    """A colour that every instance brings by itself. TintSlot says which of its first six numbers holds it; bc/world_buildings.py writes them."""
    if 'instance tint' not in g.params:
        slot, value = g.scalar('TintSlot', 0., 'Instance'), None
        for i in range(6):
            share = g.one('OneMinus', g.one('Saturate', g.one('Abs', g.math('Subtract', slot, float(i)))))
            part = g.math('Multiply', instance_number(g, i), share)
            value = part if value is None else g.math('Add', value, part)
        g.params['instance tint'] = g.code('Unpack', V=value)
    return g.params['instance tint']


def vertex_color(g):
    v = g.node('VertexColor')
    names = [str(n) for n in MEL.get_material_expression_output_names(v)]
    if 'RGBA' in names:
        return (v, 'RGBA')
    return g.append((v, names[0] if names and names[0] else ''), (v, 'A'))


def detail_normal(g, normal, uv, default=.35):
    """Fine grain that appears within three metres, so that nothing looks like plastic up close."""
    tile = g.math('Multiply', uv, g.scalar('GrainTiling', 9., 'Textures'))
    grain = g.sample('GrainNormal', 'GrainN', 'normal', tile, 'Shared')
    near = g.one('Saturate', g.math('Subtract', 1.4, g.math('Divide', g.node('PixelDepth'), 300.)))
    flat = g.one('ComponentMask', grain, r=True, g=True, b=False, a=False)
    bend = g.math('Multiply', flat, g.math('Multiply', near, g.scalar('Grain', default, 'Textures')))
    return g.math('Add', normal, g.append(bend, 0.))


def scaled_normal(g, sample):
    xy = g.math('Multiply', g.one('ComponentMask', sample, r=True, g=True, b=False, a=False), g.scalar('NormalStrength', 1., 'Textures'))
    return g.append(xy, g.one('ComponentMask', sample, r=False, g=False, b=True, a=False))


def glow(g, uv):
    """Lamps, neon and lit blinds, in nits. An object turns its lamp on with the Light value; street lamps follow the night."""
    tint = g.math('Multiply', g.sample('Emissive', 'White', 'color', uv), g.vector('EmissiveColor', (1, .72, .42), 'Light'))
    on = g.one('Saturate', g.math('Add', g.data('Light'), g.math('Add', g.math('Multiply', g.world('Night'), g.scalar('FollowNight', 0., 'Light')), g.scalar('AlwaysOn', 0., 'Light'))))
    return g.math('Multiply', tint, g.math('Multiply', on, g.scalar('Nits', 800., 'Light')))


# ================================================================ masters
def surface(name='Surface', masked=False, two_sided=False, skinned=False):
    """Anything with its own painted textures: props, furniture, weapons, cast metal, rubber."""
    settings = dict(two_sided=two_sided)
    if masked:
        settings.update(blend_mode=unreal.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.4, dither_opacity_mask=True)
    g = Graph(name, **settings)
    uv = g.uv()
    s = space(g, object_space=True, skinned=skinned, from_actor=not skinned)
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = detail_normal(g, scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv)), uv)
    base = g.math('Multiply', bc, g.vector('Tint', (1, 1, 1)))
    vc = vertex_color(g)
    painted = g.math('Multiply', base, g.one('ComponentMask', vc, r=True, g=True, b=True, a=False))
    base = g.switch('VertexTint', painted, base)
    rough = g.one('Saturate', g.math('Multiply', (orm, 'G'), g.scalar('RoughnessScale', 1.)))
    metal = g.one('Saturate', g.math('Multiply', (orm, 'B'), g.scalar('MetalScale', 1.)))
    # TornPaint: bent metal of cars (bc/vehicles.py switches it on). The alpha of the vertex colour is 1 where the paint is sound.
    t = g.code('Torn', Base=base, RoughIn=rough, MetalIn=metal, Sound=g.one('ComponentMask', vc, r=False, g=False, b=False, a=True), P=s['P'], DX=s['DX'], DY=s['DY'], ProjN=s['ProjN'],
               Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), PrimerColor=g.vector('PrimerColor', (.16, .11, .09), 'Paint'))
    base, rough, metal = g.switch('TornPaint', t, base), g.switch('TornPaint', (t, 'OutRough'), rough), g.switch('TornPaint', (t, 'OutMetal'), metal)
    w = weather(g, s, base, rough, metal, (orm, 'R'), n)
    off = g.constant((0, 0, 0))
    light = g.switch('Glows', glow(g, uv), off)
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'), EmissiveColor=light)
    g.finish(slab, ao=(w, 'OutAO'), mask=(bc, 'A') if masked else None, usage=PEOPLE if skinned else ('NANITE', 'INSTANCED_STATIC_MESHES', 'SKELETAL_MESH', 'SPLINE_MESH', 'GEOMETRY_COLLECTIONS'))


def kit():
    """Buildings and railway: shared tileable surfaces, with age and random numbers painted into the vertices."""
    g = Graph('Kit')
    uv = g.uv()
    s = space(g)
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = detail_normal(g, scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv)), uv, .25)
    names = [str(x) for x in MEL.get_material_expression_output_names(bc)]
    tex = (bc, 'RGBA') if 'RGBA' in names else g.append(bc, (bc, 'A'))
    white, own = g.constant((1, 1, 1)), instance_tint(g)
    k = g.code('Kit', Tex=tex, VC=vertex_color(g), AO=(orm, 'R'), RoughIn=(orm, 'G'), MetalIn=g.one('Saturate', g.math('Multiply', (orm, 'B'), g.scalar('MetalScale', 1.))),
               P=s['P'], DX=s['DX'], DY=s['DY'], ProjN=s['ProjN'], Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Masks2=g.texture('Masks2', 'Masks2', 'masks', 'Shared'),
               Tint=g.switch('InstanceTint', g.switch('InstanceTintAll', white, own), g.vector('Tint')), TintAll=g.switch('InstanceTint', g.switch('InstanceTintAll', own, white), g.vector('TintAll')), Chip=g.vector('Chip', (.36, .3, .23)), Vary=g.scalar('Vary', .1), Wear=g.scalar('Wear', .8), KitGrime=g.scalar('KitGrime', 1.),
               DustTint=g.vector('DustTint', (.33, .25, .165)), RoughScale=g.scalar('RoughnessScale', 1.), PaletteCount=g.scalar('PaletteCount', 0., 'Palette'), Rand=g.node('PerInstanceRandom'), RoadDust=g.scalar('RoadDust', 0.), Bleach=g.one('ComponentMask', g.world('Place'), r=False, g=True, b=False, a=False),
               **{f'C{i}': g.vector(f'Palette{i}', (1, 1, 1), 'Palette') for i in range(12)})
    w = weather(g, s, k, (k, 'OutRough'), (k, 'OutMetal'), (k, 'OutAO'), n, touch=60., Grime=.1, Streaks=.15, Dust=.04, Macro=.5, Puddle=.6)
    # RoomLamp: where the lamp hangs in the room, in the piece's own centimetres. On with the Light value of the component, like every lamp of a house.
    room = g.code('RoomLight', Albedo=k, L=box_space(g)['L'], Lamp=g.vector('RoomLamp', (-140, 0, 349), 'Room'), Color=g.vector('RoomColor', (1, .72, .44), 'Room'), Lux=g.scalar('RoomLux', 110., 'Room'), On=g.data('Light'))
    behind = g.code('Behind', P=s['P'], DX=s['DX'], DY=s['DY'], ProjN=s['ProjN'], Rand=g.node('PerInstanceRandom'), Uneven=g.math('Multiply', g.scalar('GlowUneven', 0., 'Light'), g.world('Blinds')))
    light = g.switch('Glows', g.math('Multiply', g.math('Multiply', glow(g, uv), k), behind), g.switch('RoomLit', room, g.constant((0, 0, 0))))
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'), EmissiveColor=light)
    g.finish(slab, ao=(w, 'OutAO'), usage=('NANITE', 'INSTANCED_STATIC_MESHES', 'GEOMETRY_COLLECTIONS'))


def layered(name, kind, weights, defaults, puddle):
    """Tileable surfaces projected on the world, height-broken edges, no visible repeat. weights(g, i) gives the share of layer i."""
    g = Graph(name, tangent_space_normal=False)
    s = space(g)
    pins = dict(P=s['P'], DX=s['DX'], DY=s['DY'], VN=s['ProjN'], Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Contrast=g.scalar('BlendContrast', 3., 'Layers'))
    share = [weights(g, i) for i in range(len(defaults))]
    road = turned = None
    if name == 'Layered':
        # BoardGrain 1: a board or a post of the building scripts has its grain along its length. bc/world_buildings.py, WOOD.
        k = box_space(g)
        turned = g.code('Grain', P=s['P'], DX=s['DX'], DY=s['DY'], VN=s['ProjN'], AX=k['AX'], AY=k['AY'], AZ=k['AZ'], Grain=g.scalar('BoardGrain', 0., 'Box'))
        pins.update(P=g.switch('BoxEdges', turned, s['P']), DX=g.switch('BoxEdges', (turned, 'OutDX'), s['DX']), DY=g.switch('BoxEdges', (turned, 'OutDY'), s['DY']), VN=g.switch('BoxEdges', (turned, 'OutVN'), s['ProjN']))
    if name == 'Layered':
        uv = g.uv(None, 1)  # metres across the road: bc/slice.py, Sheet
        road = g.code('Road', UV=uv, UVX=g.one('DDX', uv), UVY=g.one('DDY', uv), P=s['P'], DX=s['DX'], DY=s['DY'], B=share[1], C=share[2], Place=g.scalar('RoadPlace', 0., 'Road'), Relief=g.scalar('RutDepth', .035, 'Road'), Masks1=pins['Masks1'])
        share[1] = g.switch('Road', g.one('ComponentMask', road, r=True, g=False, b=False, a=False), share[1])
        share[2] = g.switch('Road', (road, 'OutC'), share[2])
    for i, d in enumerate(defaults):
        group = 'Layer ' + d['name']
        prefix = d['name'] + ' '
        pins.update({f'C{i}': g.texture(prefix + 'BaseColor', 'White', 'color', group), f'N{i}': g.texture(prefix + 'Normal', 'FlatN', 'normal', group), f'O{i}': g.texture(prefix + 'ORM', 'DefaultORM', 'masks', group),
                     f'Weight{i}In': share[i], f'Tile{i}': g.vector(prefix + 'Tile', (d.get('size', 200.), d.get('stochastic', 1.), d.get('relief', 1.)), group)})
        tint = g.vector(prefix + 'Tint', d.get('tint', (1, 1, 1)), group)
        pins[f'Tint{i}'] = g.switch('InstanceTint', instance_tint(g), tint) if name == 'Layered' else tint
    c = g.code(kind, **pins)
    orm = (c, 'OutORM')
    mask = lambda ch: g.one('ComponentMask', orm, r=ch == 'r', g=ch == 'g', b=ch == 'b', a=False)
    ao, rough, metal = mask('r'), mask('g'), mask('b')
    color_, bent = c, (c, 'OutN')
    if turned is not None:
        bent = g.switch('BoxEdges', g.code('GrainBack', N=bent, Turn=(turned, 'OutTurn')), bent)
    # Layer B of a road is where the wheels run (its amount is above .5 on roads only): there snow and soil are driven off.
    trodden = g.one('Saturate', g.math('Multiply', g.math('Subtract', pins['Weight1In'], .5), 3.)) if name == 'Layered' else None
    if road:
        # What wheels have ground and polished is paler, closer and a little smoother than the rest.
        rut = (road, 'OutRut')
        # The picture of the dirt road is orange, which few roads are, and its light colours every wall beside it. SoilGain brings it to the soil of the place.
        soil = g.node('LinearInterpolate')
        g.link(g.constant((1, 1, 1)), soil, 'A')
        g.link(g.vector('SoilGain', (1, 1, 1), 'Road'), soil, 'B')
        g.link(g.world('RoadSoil'), soil, 'Alpha')
        worn = g.math('Multiply', g.math('Multiply', c, soil), g.math('Add', 1., g.math('Multiply', rut, .42)))
        bent = g.switch('Road', g.one('Normalize', g.math('Add', bent, (road, 'OutN'))), bent)
        color_ = g.switch('Road', worn, c)
        rough = g.switch('Road', g.math('Multiply', rough, g.math('Subtract', 1., g.math('Multiply', rut, .1))), rough)
        trodden = g.switch('Road', rut, trodden)
    if name == 'Layered':
        # Boxes of the building scripts have mathematically sharp edges, which is what makes them look like boxes.
        e = g.code('BoxEdge', N=bent, VN=s['ProjN'], P=s['P'], DX=s['DX'], DY=s['DY'], Radius=g.scalar('EdgeRadius', .7, 'Box'), Wear=g.scalar('EdgeWear', .6, 'Box'), Masks1=pins['Masks1'], Color=color_, Rough=rough, **box_space(g))
        color_, bent, rough = g.switch('BoxEdges', e, color_), g.switch('BoxEdges', (e, 'OutN'), bent), g.switch('BoxEdges', (e, 'OutRough'), rough)
    # The weather code works in tangent space. A normal in world space goes there and comes back.
    to_tangent = g.one('Transform', bent, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    w = weather(g, s, color_, rough, metal, ao, to_tangent, trodden=trodden, touch=60. if name == 'Layered' else 0., rise=rise_in_box(g) if name == 'Layered' else None, Grime=.05, Streaks=0., Dust=0., Macro=.8, Porous=.9, Puddle=puddle)
    back = g.one('Transform', (w, 'OutN'), transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=back)
    g.finish(slab, ao=(w, 'OutAO'), usage=('NANITE', 'INSTANCED_STATIC_MESHES', 'SPLINE_MESH'))


def layered_mesh():
    """Roads, yards, rocks, river banks: layer A everywhere, B where vertex red is, C where vertex green is."""
    def weights(g, i):
        if 'layers vc' not in g.params:
            g.params['layers vc'] = g.node('VertexColor')
        vc = g.params['layers vc']
        if i:
            return g.math('Multiply', (vc, 'RG'[i - 1]), g.scalar('BC'[i - 1] + ' Amount', 0., 'Layers'))
        return g.scalar('A Amount', .35, 'Layers')
    layered('Layered', hlsl.LAYERED_MESH, weights, [dict(name=n) for n in 'ABC'], 1.)


# Layer names are those of tools/worldgen/cover.py. size in cm.
LAND = [dict(name='Grass_Lush', size=180, tint=(.42, .5, .3)), dict(name='Grass_Dry', size=180, tint=(.62, .5, .3)), dict(name='Soil_Red', size=240, tint=(.4, .2, .12)), dict(name='Soil_Brown', size=240, tint=(.3, .21, .14)),
        dict(name='Mud', size=200, tint=(.17, .12, .08)), dict(name='Sand', size=260, tint=(.6, .47, .32)), dict(name='Gravel', size=160, tint=(.4, .37, .33)), dict(name='Rock', size=420, tint=(.36, .33, .3)),
        dict(name='Leaf_Litter', size=170, tint=(.3, .2, .11)), dict(name='Pine_Needles', size=150, tint=(.32, .19, .1)), dict(name='Field', size=300, tint=(.28, .19, .12)), dict(name='Packed', size=260, tint=(.42, .32, .23))]


def landscape():
    layered('Landscape', hlsl.LAYERED_LAND, lambda g, i: g.node('LandscapeLayerSample', parameter_name=LAND[i]['name'], preview_weight=1. if i == 1 else 0.), LAND, 1.)


def car_paint():
    g = Graph('CarPaint')
    uv = g.uv()
    s = space(g, object_space=True, from_actor=True)
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv))
    paint = g.append(g.append(g.data('PaintR'), g.data('PaintG')), g.data('PaintB'))
    use = g.data('UsePaint')
    chosen = g.node('LinearInterpolate')
    g.link(g.vector('PaintColor', (.012, .014, .018), 'Paint'), chosen, 'A')
    g.link(paint, chosen, 'B')
    g.link(use, chosen, 'Alpha')
    k = g.code('Paint', Tex=bc, Color=chosen, UseColor=g.one('Saturate', g.math('Add', use, g.scalar('UsePaintColor', 0., 'Paint'))), TexMean=g.vector('TextureMean', (.05, .05, .05), 'Paint'),
               RoughIn=(orm, 'G'), AO=(orm, 'R'), N=n, Mask=g.sample('Mask', 'WhiteMask', 'masks', uv), P=s['P'], DX=s['DX'], DY=s['DY'], ProjN=s['ProjN'],
               Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Masks2=g.texture('Masks2', 'Masks2', 'masks', 'Shared'), PeelN=g.texture('PeelNormal', 'PeelN', 'normal', 'Shared'),
               Fade=g.scalar('SunFade', .35, 'Paint'), Scratches=g.scalar('Scratches', .25, 'Paint'), Damage=g.data('Damage'), Peel=g.scalar('OrangePeel', .35, 'Paint'),
               RustColor=g.vector('RustColor', (.17, .055, .018), 'Paint'), PrimerColor=g.vector('PrimerColor', (.16, .11, .09), 'Paint'), Gloss=g.scalar('Gloss', .85, 'Paint'),
               Sound=g.switch('TornPaint', g.one('ComponentMask', vertex_color(g), r=False, g=False, b=False, a=True), g.constant(1.)))
    w = weather(g, s, k, (k, 'OutRough'), (k, 'OutMetal'), (orm, 'R'), (k, 'OutN'), Grime=.3, Streaks=.15, Dust=.12, Splash=0., Porous=.15, Macro=.12)
    # Pigment gives the broad first highlight, the gloss of the binder the sharp second one. Dust and mud hide the gloss: the more the first got rougher, the less is left.
    clean = g.one('Saturate', g.math('Subtract', 1.75, g.math('Multiply', (w, 'OutRough'), 1.9)))
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'), SecondRoughness=(k, 'OutCoatRough'), SecondRoughnessWeight=g.math('Multiply', (k, 'OutCoat'), clean))
    g.finish(slab, ao=(w, 'OutAO'), usage=('NANITE', 'INSTANCED_STATIC_MESHES', 'SKELETAL_MESH', 'GEOMETRY_COLLECTIONS'))


def pane_f0(g):
    """A sheet of glass mirrors on both of its faces: 8% straight on, not the 4.3% of one. By day that second half is what makes a window a window."""
    return g.math('Multiply', g.constant((1, 1, 1)), g.math('Add', .043, g.math('Multiply', g.world('Panes'), .034)))


def glass():
    """Windows and windscreens: a thin clear pane, with dirt lying on it."""
    g = Graph('Glass', blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING, two_sided=True,
              screen_space_reflections=True, allow_front_layer_translucency=True, refraction_method=unreal.RefractionMode.RM_NONE)
    s = space(g, object_space=True)
    low, high = corners(g)
    forward = g.one('Transform', g.constant((1, 0, 0)), transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    ahead = g.math('DotProduct', from_owner(g), forward)
    k = g.code('Glass', Low=low, High=high, Ahead=ahead, OnCar=g.scalar('OnCar', 0., 'Glass'), P=s['P'], DX=s['DX'], DY=s['DY'], ProjN=s['ProjN'], Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Masks2=g.texture('Masks2', 'Masks2', 'masks', 'Shared'),
               Dirt=g.math('Add', g.scalar('GlassDirt', .12, 'Glass'), g.math('Multiply', g.data('Dirt'), .55)), Smears=g.scalar('Smears', .5, 'Glass'), Rain=g.world('Rain'), Wetness=g.world('Wetness'), Sheltered=g.data('Sheltered'), DustColor=g.world('DustColor'), Time=g.node('Time'))
    mfp = g.substrate('TransmittanceToMFP', TransmittanceColor=g.vector('GlassColor', (.93, .96, .94), 'Glass'), Thickness=g.scalar('Thickness', .4, 'Glass'), optional=('Thickness',))
    # Without a volume below the surface the engine ignores how far light gets, and glass is black.
    clear = g.substrate('SlabBSDF', props=dict(sub_surface_type=unreal.MaterialSubSurfaceType.MSS_SIMPLE_VOLUME), DiffuseAlbedo=g.constant((0, 0, 0)), F0=g.math('Multiply', pane_f0(g), g.scalar('Mirror', 1., 'Glass')), Roughness=(k, 'OutRough'), Normal=(k, 'OutN'), SSSMFP=(mfp, 'MFP'))
    film = g.substrate('SlabBSDF', DiffuseAlbedo=k, F0=g.constant((.03, .03, .03)), Roughness=g.constant(.9), Normal=(k, 'OutN'))
    mixed = g.substrate('HorizontalMixing', Background=clear, Foreground=film, Mix=(k, 'OutDirt'))
    g.finish(mixed, usage=('INSTANCED_STATIC_MESHES', 'SKELETAL_MESH', 'GEOMETRY_COLLECTIONS'))


def room_window():
    """An opaque pane with a room painted behind it, for floors nobody can enter. One room per UV unit."""
    g = Graph('RoomWindow')
    uv = g.uv()
    view = g.one('Transform', g.node('CameraVectorWS'), transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    seed = g.math('Add', g.node('PerInstanceRandom'), g.scalar('Seed', 0., 'Room'))
    s = space(g)
    r = g.code('Room', P=s['P'], DX=s['DX'], DY=s['DY'], ProjN=s['ProjN'], Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), UV=uv, ViewT=view, Seed=seed, Night=g.world('Night'), Depth=g.scalar('RoomDepth', 1.3, 'Room'), LitShare=g.scalar('LitShare', .45, 'Room'), Curtain=g.scalar('Curtains', 1., 'Room'),
               Warm=g.vector('LampColor', (1, .64, .33), 'Room'), Nits=g.scalar('Nits', 420., 'Room'))
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=r, F0=pane_f0(g), Roughness=g.one('Saturate', g.math('Multiply', (r, 'OutRough'), g.scalar('PaneRoughness', 1., 'Room'))), Normal=(r, 'OutN'), EmissiveColor=(r, 'OutEmissive'))
    g.finish(slab)


def signs(name='Signs', masked=False):
    """Boxes that show one piece each of a page of signs: instance number 0 is a colour (0 none), 1 to 4 the piece as u0 v0 u1 v1. SignsPainted is only the paint: for walls,
    5 mm in front of the brick, which shows where the paint has gone. Pages: sign_page()."""
    settings = dict(blend_mode=unreal.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.4, dither_opacity_mask=True) if masked else {}
    g = Graph(name, **settings)
    s = space(g)
    rect = instance_number(g, 1)
    for i in (2, 3, 4):
        rect = g.append(rect, instance_number(g, i))
    k = g.code('Page', Color=g.texture('BaseColor', 'White', 'color'), Orm=g.texture('ORM', 'DefaultORM', 'masks'), Rect=rect, VN=s['ProjN'], P=s['P'], DX=s['DX'], DY=s['DY'],
               Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Wear=g.scalar('Wear', .35, 'Sign'), Texels=g.scalar('PageTexels', 4096., 'Sign'), BackColor=g.vector('BackColor', (.06, .045, .032), 'Sign'), **box_space(g))
    base = g.math('Multiply', k, g.code('Unpack', V=instance_number(g, 0)))
    w = weather(g, s, base, (k, 'OutRough'), (k, 'OutMetal'), g.constant(1.), g.constant((0, 0, 1)), Grime=.2, Streaks=.4, Dust=.05, Macro=.3, Porous=.35 if not masked else .9)
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'))
    g.finish(slab, ao=(w, 'OutAO'), mask=(k, 'OutMask') if masked else None)


def cloth(name='Cloth', masked=False):
    settings = dict(two_sided=True)
    if masked:
        settings.update(blend_mode=unreal.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.4, dither_opacity_mask=True)
    g = Graph(name, **settings)
    uv = g.uv()
    s = space(g, object_space=True, skinned=True)
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv))
    k = g.code('Cloth', Tex=bc, Tint=g.vector('Tint'), RoughIn=(orm, 'G'), AO=(orm, 'R'), N=n, UV=uv, UVX=g.one('DDX', uv), UVY=g.one('DDY', uv), Weave=g.texture('Weave', 'Weave', 'masks', 'Shared'), WeaveN=g.texture('WeaveNormal', 'WeaveN', 'normal', 'Shared'),
               Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Threads=g.scalar('Threads', 900., 'Cloth'), WeaveDepth=g.scalar('WeaveDepth', .7, 'Cloth'), Faded=g.scalar('Faded', .25, 'Cloth'), Fuzz=g.scalar('Fuzz', .35, 'Cloth'), Blood=g.data('Blood'), Distance=g.node('PixelDepth'))
    w = weather(g, s, k, (k, 'OutRough'), g.constant(0.), (k, 'OutAO'), (k, 'OutN'), Grime=.15, Streaks=0., Dust=.06, Splash=25., Porous=1., Macro=.2)
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'), FuzzAmount=(k, 'OutFuzz'), FuzzColor=g.math('Multiply', k, g.scalar('FuzzBrightness', 1.8, 'Cloth')), FuzzRoughness=g.scalar('FuzzRoughness', .55, 'Cloth'))
    g.finish(slab, ao=(w, 'OutAO'), mask=(bc, 'A') if masked else None, usage=PEOPLE)


def profile(name, albedo, distance, tint):
    """Light under the skin. distance: mean free path in centimetres. At a scale of 1 the engine spread it ten times too far and skin was washed out in blocks (shots/skin_effect.jpg);
    scale .1 with .12 for skin and .04 for eyes was found in the engine, round seven."""
    p = create(ROOT + '/' + name, unreal.SubsurfaceProfile, unreal.SubsurfaceProfileFactory())
    s = p.get_editor_property('settings')
    for k, v in dict(surface_albedo=color(albedo), mean_free_path_color=color(tint), mean_free_path_distance=distance, enable_burley=True, enable_mean_free_path=True, world_unit_scale=.1, ior=1.4, roughness0=.75, roughness1=1.3, lobe_mix=.85, extinction_scale=1., normal_scale=.08).items():
        s.set_editor_property(k, v)
    p.set_editor_property('settings', s)
    EAL.save_loaded_asset(p, False)
    return p


def body_space(g):
    """A person at rest: place in centimetres with its derivatives, and three wounds. PreSkinnedPosition is known per vertex only, so an interpolator carries it."""
    g.person = True
    rest = g.one('VertexInterpolator', g.node('PreSkinnedPosition'))
    out = dict(Rest=rest, RestX=g.one('DDX', rest), RestY=g.one('DDY', rest))
    for i in range(3):
        w = g.vector(f'Wound{i}', (0, 0, 0, 0), 'Per object')
        g.set(w, use_custom_primitive_data=True, primitive_data_index=4 + 4 * i)
        out[f'Wound{i}'] = g.append(w, (w, 'A'))
    return out


def face_fill(g, albedo, share=1.):
    """The white board that film people hold beside the camera. BC.Look.Faces shows people without and with it.
    FaceFill is a number of these two materials and not of MPC_BC_World: one more there, and the shaders of every material that reads it are compiled again."""
    if not all(hasattr(unreal, 'MaterialExpression' + n) for n in ('EyeAdaptation', 'VertexNormalWS')):
        unreal.log_warning('materials: this engine lacks a node for the light on faces; they stay dark in the shade')
        return g.constant((0, 0, 0))
    return g.code('FaceFill', Albedo=albedo, N=g.node('VertexNormalWS'), V=g.node('CameraVectorWS'), Depth=g.node('PixelDepth'), Eye=g.node('EyeAdaptation'), Night=g.world('Night'), On=g.math('Multiply', g.scalar('FaceFill', 1.), share))


def skin():
    """Faces and hands. The numbers of the object are those of UBCAppearanceComponent. Eyes says where the face is, see face_place(); without it there are no zones and lines."""
    p = profile('SP_BC_Skin', (.91, .55, .43), .12, (1., .37, .2))
    g = Graph('Skin', subsurface_profile=p)
    rest = body_space(g)
    uv = g.uv()
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv))
    eyes = g.vector('Eyes', (0, 0, 0, 0), 'Face')
    k = g.code('Skin', Tex=bc, Tint=g.vector('Tint'), RoughIn=g.one('Saturate', g.math('Multiply', (orm, 'G'), g.scalar('RoughnessScale', 1.))), AO=(orm, 'R'), N=n, UV=uv, UVX=g.one('DDX', uv), UVY=g.one('DDY', uv),
               PoresN=g.texture('PoresNormal', 'SkinN', 'normal', 'Shared'), Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), PoreTile=g.scalar('PoreTiling', 14., 'Skin'), PoreDepth=g.scalar('PoreDepth', .45, 'Skin'), **rest,
               Eyes=g.append(eyes, (eyes, 'A')), Zones=g.scalar('Zones', .6, 'Face'), Age=g.scalar('Age', .4, 'Face'), Beard=g.scalar('Beard', 0., 'Face'), LipCalm=g.scalar('LipCalm', .6, 'Face'), Fuzz=g.scalar('PeachFuzz', .05, 'Skin'),
               Pallor=g.data('Pallor'), Sweat=g.scalar('Sweat', .16, 'Skin'), Dirt=g.math('Add', g.data('Dirt'), g.scalar('SkinDirt', .02, 'Skin')), Blood=g.data('Blood'), Wetness=g.data('Soaked'), DirtColor=g.world('DustColor'), Distance=g.node('PixelDepth'), Relief=g.world('Pores'))
    slab = g.substrate('SlabBSDF', props=dict(sub_surface_type=unreal.MaterialSubSurfaceType.MSS_DIFFUSION, subsurface_profile=p),
                       DiffuseAlbedo=k, F0=(k, 'OutF0'), Roughness=(k, 'OutRough'), Normal=(k, 'OutN'), SecondRoughness=(k, 'OutRough2'), SecondRoughnessWeight=g.scalar('Oil', .28, 'Skin'),
                       SSSMFPScale=g.math('Multiply', (k, 'OutThin'), g.scalar('Translucence', 1., 'Skin')), FuzzAmount=(k, 'OutFuzz'), FuzzColor=g.math('Multiply', k, 1.1), FuzzRoughness=g.constant(.55), EmissiveColor=face_fill(g, k))
    g.finish(slab, ao=(k, 'OutAO'), usage=PEOPLE)


def garment():
    """What people wear. Cloth stays the master for curtains, awnings and everything else that nobody has on."""
    g = Graph('Garment', two_sided=True)
    rest = body_space(g)
    uv = g.uv()
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv))
    up = g.one('ComponentMask', g.one('VertexInterpolator', g.node('PreSkinnedNormal')), r=False, g=False, b=True, a=False)
    k = g.code('Garment', Tex=bc, Tint=g.vector('Tint'), RoughIn=(orm, 'G'), AO=(orm, 'R'), N=n, UV=uv, UVX=g.one('DDX', uv), UVY=g.one('DDY', uv), Weave=g.texture('Weave', 'Weave', 'masks', 'Shared'), WeaveN=g.texture('WeaveNormal', 'WeaveN', 'normal', 'Shared'),
               Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'), Threads=g.scalar('Threads', 900., 'Cloth'), WeaveDepth=g.scalar('WeaveDepth', .3, 'Cloth'), Fuzz=g.scalar('Fuzz', .3, 'Cloth'), Distance=g.node('PixelDepth'), **rest, RestUp=up,
               Dirt=g.data('Dirt'), Blood=g.data('Blood'), Wetness=g.data('Soaked'), DirtColor=g.world('DustColor'))
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=k, F0=(k, 'OutF0'), Roughness=(k, 'OutRough'), Normal=(k, 'OutN'), FuzzAmount=(k, 'OutFuzz'), FuzzColor=g.math('Multiply', k, g.scalar('FuzzBrightness', 1.5, 'Cloth')), FuzzRoughness=g.scalar('FuzzRoughness', .55, 'Cloth'))
    g.finish(slab, ao=(k, 'OutAO'), usage=PEOPLE)


def eye():
    p = profile('SP_BC_Eye', (.85, .8, .77), .04, (1., .55, .45))
    g = Graph('Eye', subsurface_profile=p)
    uv = g.uv(None)
    view = g.one('Transform', g.node('CameraVectorWS'), transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    k = g.code('Eye', Tex=g.texture('BaseColor', 'White', 'color'), UV=uv, UVX=g.one('DDX', uv), UVY=g.one('DDY', uv), ViewT=view, IrisRadius=g.scalar('IrisRadius', .16, 'Eye'), IrisDepth=g.scalar('IrisDepth', .05, 'Eye'),
               PupilScale=g.scalar('PupilScale', 1., 'Eye'), Limbus=g.scalar('Limbus', .12, 'Eye'), IrisTint=g.vector('IrisTint', (1, 1, 1), 'Eye'), ScleraTint=g.vector('ScleraTint', (.94, .89, .85), 'Eye'), LidShade=g.scalar('LidShade', .28, 'Eye'), TearLine=g.scalar('TearLine', .8, 'Eye'), TearAt=g.scalar('TearAt', .95, 'Eye'))
    slab = g.substrate('SlabBSDF', props=dict(sub_surface_type=unreal.MaterialSubSurfaceType.MSS_DIFFUSION, subsurface_profile=p),
                       DiffuseAlbedo=k, F0=(k, 'OutF0'), Roughness=(k, 'OutRough'), Normal=(k, 'OutN'), SSSMFPScale=g.math('Subtract', 1., (k, 'OutIris')), EmissiveColor=face_fill(g, k, .5))
    g.finish(slab, usage=PEOPLE)


def hair_cards():
    g = Graph('HairCards', blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True, dither_opacity_mask=True, opacity_mask_clip_value=.33)
    uv = g.uv()
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    names = [str(x) for x in MEL.get_material_expression_output_names(bc)]
    k = g.code('Strand', Tex=(bc, 'RGBA') if 'RGBA' in names else g.append(bc, (bc, 'A')), Tint=g.vector('Tint'), UV=uv, UVX=g.one('DDX', uv), UVY=g.one('DDY', uv), Masks1=g.texture('Masks1', 'Masks1', 'masks', 'Shared'),
               Strips=g.scalar('Strips', 1., 'Hair'), Hairs=g.scalar('Hairs', 7., 'Hair'), RootAt=g.scalar('RootAt', 1., 'Hair'), RootFade=g.scalar('RootFade', .12, 'Hair'), Density=g.scalar('Density', 1.15, 'Hair'), Painted=g.scalar('Painted', 0., 'Hair'))
    base = g.math('Multiply', k, g.math('Add', .35, g.math('Multiply', (orm, 'R'), .65)))
    slab = g.substrate('HairBSDF', optional=('Backlit', 'Tangent'), BaseColor=base, Scatter=g.one('Saturate', g.math('Multiply', (k, 'OutScatter'), g.scalar('Scatter', .45, 'Hair'))), Specular=g.scalar('Shine', .5, 'Hair'),
                       Roughness=g.one('Saturate', g.math('Multiply', (k, 'OutRough'), g.math('Multiply', (orm, 'G'), g.scalar('RoughnessScale', .75)))), Backlit=g.scalar('Backlit', .8, 'Hair'), Tangent=g.vector('StrandDirection', (0, 1, 0), 'Hair'))
    g.finish(slab, mask=(k, 'OutAlpha'), usage=PEOPLE + ('STATIC_MESH', 'HAIR_STRANDS'))


def hair_strands():
    g = Graph('HairStrands')
    seed = g.node('HairAttributes')
    c = g.node('HairColor')
    g.link(g.scalar('Melanin', .75, 'Hair'), c, 'Melanin')
    g.link(g.scalar('Redness', .25, 'Hair'), c, 'Redness')
    g.link(g.vector('Dye', (1, 1, 1), 'Hair'), c, 'DyeColor')
    names = [str(n) for n in MEL.get_material_expression_output_names(seed)]
    random = next((n for n in names if _norm(n) == 'seed'), None)
    vary = g.math('Add', .8, g.math('Multiply', (seed, random), .4)) if random else g.constant(1.)
    slab = g.substrate('HairBSDF', optional=('Backlit',), BaseColor=g.math('Multiply', c, vary), Scatter=g.scalar('Scatter', .2, 'Hair'), Specular=g.scalar('Shine', .5, 'Hair'), Roughness=g.scalar('HairRoughness', .38, 'Hair'), Backlit=g.scalar('Backlit', 1., 'Hair'))
    g.finish(slab, usage=('HAIR_STRANDS',))


def foliage(name='Foliage', masked=False):
    """Leaves and grass modelled as real shapes. Vertex colours carry the wind, see docs/unreal/core.md."""
    settings = dict(two_sided=True, is_thin_surface=True)
    if masked:
        settings.update(blend_mode=unreal.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.35, dither_opacity_mask=True)
    g = Graph(name, **settings)
    s = space(g)
    facing = g.node('TwoSidedSign')
    uv = g.uv()
    # Leaf pictures hold the upper side in the upper half and the underside in the lower half.
    under = g.math('Multiply', g.one('Saturate', g.math('Multiply', facing, -1.)), .5)
    uv = g.switch('TwoFacedTexture', g.math('Add', uv, g.append(0., under)), uv)
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv))
    vc = vertex_color(g)
    random = g.node('PerInstanceRandom')
    k = g.code('Leaf', Tex=g.math('Multiply', bc, g.vector('Tint')), VC=vc, Season=g.world('Season'), Deciduous=g.scalar('Deciduous', 1., 'Leaf'), AutumnColor=g.vector('AutumnColor', (.32, .16, .035), 'Leaf'), DryColor=g.vector('DryColor', (.3, .21, .1), 'Leaf'), Dry=g.scalar('Dry', .05, 'Leaf'),
               AO=(orm, 'R'), Facing=facing, Translucency=g.math('Multiply', g.scalar('Translucency', .7, 'Leaf'), (g.sample('Translucence', 'WhiteMask', 'masks', uv), 'R')), TransTint=g.vector('LightThrough', (1.1, 1.25, .45), 'Leaf'), InstanceRandom=random, Hue=g.world('LeafHue'))
    w = weather(g, s, k, (orm, 'G'), g.constant(0.), (k, 'OutAO'), n, spec=g.scalar('Specular', .4), Grime=0., Streaks=0., Dust=.02, Porous=.2, Macro=.35)
    leaf = g.substrate('SlabBSDF', props=dict(sub_surface_type=unreal.MaterialSubSurfaceType.MSS_TWO_SIDED_WRAP), DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'), SSSMFP=(k, 'OutTrans'))
    wind = g.code('Wind', VC=vc, WP=g.one('TruncateLWC', g.node('WorldPosition', world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)), Origin=g.one('TruncateLWC', g.node('ObjectPositionWS')), Time=g.node('Time'),
                  Wind=g.world('Wind'), Gust=g.world('WindGust'), Direction=g.world('WindDirection'), Bend=g.scalar('Bend', 45., 'Wind'), Flutter=g.scalar('Flutter', 1.2, 'Wind'), InstanceRandom=random, SnowCover=g.world('SnowCover'))
    g.finish(leaf, ao=(w, 'OutAO'), mask=(bc, 'A') if masked else None, offset=wind)


def bark():
    """Trunks and branches: a surface that bends with the leaves it carries."""
    g = Graph('Bark')
    uv = g.uv()
    s = space(g)
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = detail_normal(g, scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv)), uv, .2)
    vc = vertex_color(g)
    ao = g.math('Multiply', (orm, 'R'), g.math('Add', .35, g.math('Multiply', g.one('ComponentMask', vc, r=False, g=False, b=True, a=False), .65)))
    w = weather(g, s, g.math('Multiply', bc, g.vector('Tint')), (orm, 'G'), g.constant(0.), ao, n, Grime=.15, Streaks=.1, Dust=.03, Porous=1., Macro=.5)
    wind = g.code('Wind', VC=vc, WP=g.one('TruncateLWC', g.node('WorldPosition', world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)), Origin=g.one('TruncateLWC', g.node('ObjectPositionWS')), Time=g.node('Time'),
                  Wind=g.world('Wind'), Gust=g.world('WindGust'), Direction=g.world('WindDirection'), Bend=g.scalar('Bend', 45., 'Wind'), Flutter=g.scalar('Flutter', 0., 'Wind'), InstanceRandom=g.node('PerInstanceRandom'), SnowCover=g.world('SnowCover'))
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=w, F0=(w, 'OutF0'), Roughness=(w, 'OutRough'), Normal=(w, 'OutN'))
    g.finish(slab, ao=(w, 'OutAO'), offset=wind)


def decal():
    """Projected marks: bullet holes, blood, oil, posters, tyre tracks, painted signs."""
    g = Graph('Decal', material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT)
    uv = g.uv()
    bc = g.sample('BaseColor', 'White', 'color', uv)
    orm = g.sample('ORM', 'DefaultORM', 'masks', uv)
    n = scaled_normal(g, g.sample('Normal', 'FlatN', 'normal', uv))
    worn = g.sample('WearMask', 'Masks1', 'masks', g.math('Multiply', uv, g.scalar('WearTiling', 1., 'Decal')), 'Shared')
    # Wear 0 leaves the picture whole, 1 leaves almost nothing.
    left = g.one('Saturate', g.math('Multiply', g.math('Subtract', (worn, 'G'), g.math('Subtract', g.math('Multiply', g.scalar('Wear', 0., 'Decal'), 1.2), .2)), 5.))
    shape = g.sample('OpacityMask', 'WhiteMask', 'masks', uv)
    cover = g.math('Multiply', g.math('Multiply', (bc, 'A'), (shape, 'R')), g.math('Multiply', left, g.math('Multiply', g.scalar('Opacity', 1., 'Decal'), g.node('DecalLifetimeOpacity'))))
    rough = g.one('Saturate', g.math('Multiply', (orm, 'G'), g.scalar('RoughnessScale', 1.)))
    slab = g.substrate('SlabBSDF', DiffuseAlbedo=g.math('Multiply', bc, g.vector('Tint')), F0=g.constant((.04, .04, .04)), Roughness=rough, Normal=n)
    g.finish(g.substrate('ConvertToDecal', DecalMaterial=slab, Coverage=cover), usage=())


# ================================================================ instances
def master(name):
    m = load(ROOT + '/M_BC_' + name)
    if not m:
        raise RuntimeError('no master material M_BC_' + name)
    return m


def instance(path, parent, scalars=None, vectors=None, textures=None, switches=None, phys=None, save=True):
    """Creates or updates a material instance. parent: a master's short name, a path or an asset. Unknown parameters are an error: a typing mistake would otherwise show up as a wrong picture."""
    p = parent if not isinstance(parent, str) else (load(parent) if parent.startswith('/') else master(parent))
    mi = create(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, p)
    MEL.clear_all_material_instance_parameters(mi)
    known = {'scalar': MEL.get_scalar_parameter_names(p), 'vector': MEL.get_vector_parameter_names(p), 'texture': MEL.get_texture_parameter_names(p), 'switch': MEL.get_static_switch_parameter_names(p)}
    known = {k: {str(n) for n in v} for k, v in known.items()}

    def check(kind_, name):
        if name not in known[kind_]:
            raise RuntimeError(f'{path}: the parent has no {kind_} parameter {name}; it has {sorted(known[kind_])}')
    for k, v in (scalars or {}).items():
        check('scalar', k)
        MEL.set_material_instance_scalar_parameter_value(mi, k, float(v))
    for k, v in (vectors or {}).items():
        check('vector', k)
        MEL.set_material_instance_vector_parameter_value(mi, k, color(hex_color(v) if isinstance(v, str) else v))
    for k, v in (textures or {}).items():
        check('texture', k)
        t = load(v) if isinstance(v, str) else v
        if t:
            MEL.set_material_instance_texture_parameter_value(mi, k, t)
        else:
            unreal.log_warning(f'{path}: texture for {k} is missing: {v}')
    for k, v in (switches or {}).items():
        check('switch', k)
        MEL.set_material_instance_static_switch_parameter_value(mi, k, bool(v))
    if phys:
        mi.set_editor_property('phys_material', physical(phys))
        mi.set_editor_property('override_phys_material', True)
    MEL.update_material_instance(mi)
    if save:
        keep.later(mi)
    return mi


def sign_page(page, color_texture, orm_texture=None, painted=False, wear=None, texels=4096, moving=False):
    """The material of a page of signs, where bc/world_buildings.py looks for it: the plan calls it 'atlas:<page>'. Textures: assets or paths. painted: straight on the wall, alpha is paint.
    moving: for cars and trains, whose dirt has to travel with them; MI_Signs_<page>_Moving."""
    textures = {'BaseColor': color_texture}
    if orm_texture:
        textures['ORM'] = orm_texture
    return instance(f'/Game/Generated/World/Buildings/Materials/MI_Signs_{page}' + ('_Moving' if moving else ''), 'SignsPainted' if painted else 'Signs', textures=textures,
                    scalars={'Wear': wear if wear is not None else .55 if painted else .35, 'PageTexels': texels}, phys='Metal' if moving or not painted else 'Brick',
                    switches={'ObjectSpace': True} if moving else None)


def face_place(files):
    """Where the face is on the resting body: x, y, z between the pupils and half their distance, in Unreal centimetres, from the bones eye_l and eye_r of a person's GLB files.
    None when they are not there or not where eyes can be."""
    for file in [files] if isinstance(files, str) else files:
        try:
            with open(file, 'rb') as f:
                size = int.from_bytes(f.read(20)[12:16], 'little')
                nodes = json.loads(f.read(size)).get('nodes', [])
        except (OSError, ValueError):
            continue
        above = {c: i for i, n in enumerate(nodes) for c in n.get('children', ())}

        def move(node, p):
            if 'matrix' in node:
                m = node['matrix']
                return [m[r] * p[0] + m[4 + r] * p[1] + m[8 + r] * p[2] + m[12 + r] for r in range(3)]
            p = [a * b for a, b in zip(p, node.get('scale', (1, 1, 1)))]
            x, y, z, w = node.get('rotation', (0, 0, 0, 1))
            t = [2 * (y * p[2] - z * p[1]), 2 * (z * p[0] - x * p[2]), 2 * (x * p[1] - y * p[0])]
            p = [p[0] + w * t[0] + y * t[2] - z * t[1], p[1] + w * t[1] + z * t[0] - x * t[2], p[2] + w * t[2] + x * t[1] - y * t[0]]
            return [a + b for a, b in zip(p, node.get('translation', (0, 0, 0)))]
        found = {}
        for i, node in enumerate(nodes):
            if node.get('name') in ('eye_l', 'eye_r') and 'mesh' not in node:
                p, at = [0., 0., 0.], i
                while at is not None:
                    p, at = move(nodes[at], p), above.get(at)
                # glTF is Y up with the face towards +Z; the importer makes Z up with the face towards +Y.
                found[node['name']] = (p[0] * 100, p[2] * 100, p[1] * 100)
        if len(found) == 2:
            a, b = found.values()
            half = abs(a[0] - b[0]) / 2
            if 2. < half < 4.5 and 80 < a[2] < 215:
                return ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2, half)
    return None


def person(kind, path, textures, colour=None, files=(), cast=False, name='', **more):
    """The material of one part of a person, for characters.py. kind: skin, eye, hair, cloth. name: the material's own name, which tells brows and lashes from hair, beards and wool from silk.
    files: the person's GLB files. cast: made by assets-src/cast, whose hair and eyes are laid out differently from those of assets-src/characters. more: scalars that win."""
    word, scalars, vectors = name.lower(), {}, {}
    if colour:
        vectors['Tint'] = (colour.r, colour.g, colour.b) if hasattr(colour, 'r') else colour
    if kind == 'skin':
        at = face_place(files)
        if at and ('body' not in word or 'head' in word):
            vectors['Eyes'] = at
        # Faces of assets-src/characters have red noses, spots and lines painted in; the shader only adds a breath.
        scalars = dict(Zones=.6, Age=.4, LipCalm=.6) if cast else dict(Zones=.25, Age=.1, LipCalm=.2)
    elif kind == 'eye':
        textures = {k: v for k, v in textures.items() if k == 'BaseColor'}
        vectors, scalars = {}, {'IrisRadius': .145 if cast else .16}
    elif kind == 'hair':
        textures = {k: v for k, v in textures.items() if k != 'Normal'}
        fine = any(w in word for w in ('brow', 'lash', 'lip', 'moustache', 'stubble'))
        # Brows and lashes are single hairs already.
        scalars = dict(Strips=1. if cast or fine else 8., Hairs=1. if fine else 7., RootAt=1. if cast else 0., RootFade=0. if fine else .12, Density=1. if fine else 1.15)
        if not cast and 'BaseColor' in textures:
            # The hair of assets-src/characters has its single hairs, starts and ends in the picture. Cutting it into hairs once more left a third of them.
            scalars.update(Strips=8., Hairs=1., RootFade=0., Density=1.25, Painted=2.)
        if cast and not fine:
            # 28 hairs across the picture, a quarter of it on each strip.
            scalars.update(Hairs=28., RootFade=0., Density=1.35, Painted=1.)
    elif kind == 'cloth':
        scalars = dict(Fuzz=.05, FuzzRoughness=.4) if any(w in word for w in ('silk', 'tie', 'band', 'ribbon')) else dict(Fuzz=.5) if any(w in word for w in ('felt', 'wool', 'fur', 'coat', 'jacket')) else {}
    scalars.update(more)
    return instance(path, {'skin': 'Skin', 'eye': 'Eye', 'hair': 'HairCards', 'cloth': 'Garment'}[kind], textures=textures, scalars=scalars, vectors=vectors)


def describe(name):
    m = master(name)
    for title, names in (('scalars', MEL.get_scalar_parameter_names(m)), ('vectors', MEL.get_vector_parameter_names(m)), ('textures', MEL.get_texture_parameter_names(m)), ('switches', MEL.get_static_switch_parameter_names(m))):
        unreal.log(f'M_BC_{name} {title}: ' + ', '.join(str(n) for n in names))


def physical(name):
    return load(ROOT + '/Physical/PM_' + name)


def physical_materials():
    for i, (name, friction, bounce, density) in enumerate(PHYSICAL):
        p = create(ROOT + '/Physical/PM_' + name, unreal.PhysicalMaterial, unreal.PhysicalMaterialFactoryNew())
        for k, v in dict(friction=friction, static_friction=friction * 1.1, restitution=bounce, density=density).items():
            p.set_editor_property(k, v)
        unreal.BCEditorLibrary.set_surface_type(p, i + 1)
        EAL.save_loaded_asset(p, False)


def world_collection():
    """Adds what is missing and leaves the rest alone: every parameter has a hidden number that the masters refer to."""
    c = create(ROOT + '/MPC_BC_World', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    for prop, cls, wanted in (('scalar_parameters', unreal.CollectionScalarParameter, WORLD_SCALARS), ('vector_parameters', unreal.CollectionVectorParameter, WORLD_VECTORS)):
        have = list(c.get_editor_property(prop))
        names = {str(p.get_editor_property('parameter_name')) for p in have}
        new = []
        for name, value in wanted.items():
            if name not in names:
                p = cls()
                p.set_editor_property('parameter_name', name)
                p.set_editor_property('default_value', color(value) if isinstance(value, tuple) else value)
                new.append(p)
        if new:
            c.set_editor_property(prop, have + new)
    EAL.save_loaded_asset(c, False)


def roof_map():
    """The picture BCEnvironment draws the roofs into. Made here because every master refers to it; bc/environment.py must keep the asset."""
    if not load(ROOFS):
        t = create(ROOFS, unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
        for k, v in dict(size_x=512, size_y=512, render_target_format=unreal.TextureRenderTargetFormat.RTF_R32F, clear_color=unreal.LinearColor(0, 0, 0, 0), address_x=unreal.TextureAddress.TA_CLAMP, address_y=unreal.TextureAddress.TA_CLAMP).items():
            t.set_editor_property(k, v)
        EAL.save_loaded_asset(t, False)


def table():
    """material_table.json: ready-made instances that need no model, such as mud, chrome and blood."""
    with open(os.path.join(os.path.dirname(__file__), 'material_table.json'), encoding='utf-8') as f:
        rows = json.load(f)['instances']
    failed = []
    for r in rows:
        try:
            instance(f"{ROOT}/Instances/MI_{r['name']}", r['parent'], r.get('scalars'), r.get('vectors'), r.get('textures'), r.get('switches'), r.get('phys'))
        except Exception as e:
            failed.append(f"{r['name']}: {e}")
    if failed:
        raise RuntimeError('material_table.json: ' + ' | '.join(failed))


MASTERS = [surface, lambda: surface('SurfaceMasked', masked=True, two_sided=True), lambda: surface('SurfaceSkinned', skinned=True, two_sided=True), kit, layered_mesh, landscape, car_paint, glass, room_window,
           cloth, lambda: cloth('ClothMasked', masked=True), skin, garment, eye, hair_cards, hair_strands, foliage, lambda: foliage('FoliageMasked', masked=True), bark, decal, signs, lambda: signs('SignsPainted', masked=True)]
# Same order as MASTERS. Those that move in the wind are made last.
WINDY = ('Foliage', 'FoliageMasked', 'Bark')
NAMES = ('Surface', 'SurfaceMasked', 'SurfaceSkinned', 'Kit', 'Layered', 'Landscape', 'CarPaint', 'Glass', 'RoomWindow', 'Cloth', 'ClothMasked', 'Skin', 'Garment', 'Eye', 'HairCards', 'HairStrands', 'Foliage', 'FoliageMasked', 'Bark', 'Decal', 'Signs', 'SignsPainted')


def build():
    with keep.together():
        _build()
    save_stamps()


def _build():
    importlib.reload(hlsl)
    core_textures()
    physical_materials()
    world_collection()
    roof_map()
    here = os.path.dirname(os.path.abspath(__file__))
    sources = [os.path.join(here, f) for f in ('materials.py', 'material_hlsl.py')]
    # Rebuilding a master compiles thousands of shaders, so it only happens when this code has changed. Each master is remembered by itself, so a crash loses one and not all.
    # Which one is being made is written down first: if the editor dies on it, the next run leaves it out, says so, and goes on with the rest.
    code = hashlib.sha1(''.join(build_inputs.plain(open(f, encoding='utf-8').read()) for f in sources).encode()).hexdigest()[:12]
    notes, failed = stamps(), []
    if notes.get('master/trying', '').endswith(code):
        name = notes['master/trying'].split('|')[0]
        notes['master/crashed ' + name] = code
    for name, make in sorted(zip(NAMES, MASTERS), key=lambda row: row[0] in WINDY):
        if load(ROOT + '/M_BC_' + name) and notes.get('master/' + name) == code:
            continue
        if notes.get('master/crashed ' + name) == code:
            failed.append(f'M_BC_{name} was left out: the editor crashed on it. After a change in materials.py it is tried again')
            unreal.log_error('materials: ' + failed[-1])
            continue
        notes['master/trying'] = f'{name}|{code}'
        save_stamps()
        try:
            make()
            notes['master/' + name] = code
        except Exception as e:
            failed.append(f'{name}: {e}')
            unreal.log_error('materials: ' + failed[-1])
        notes['master/trying'] = ''
        save_stamps()
    # world.py asks whether the masters are new.
    for f in sources:
        if not failed:
            stamp_done('master/' + os.path.basename(f), f)
    try:
        table()
    except Exception as e:
        failed.append(str(e))
    if failed:
        raise RuntimeError(f'{len(failed)} materials failed: ' + ' | '.join(failed))
