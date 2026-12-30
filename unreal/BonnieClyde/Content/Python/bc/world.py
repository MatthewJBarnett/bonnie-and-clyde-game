"""Builds the map /Game/Generated/World/BC_World from Content/Data/World: ground, horizon, roads, rail, bridges, tunnels, fences, water, plants.
Then every module in bc/ that has a populate(ctx) puts its own things on it: buildings, sky, vehicles.

The data comes from tools/worldgen/gen.py, the geometry from BCWorldGen (UBCWorldBuilder). Design and file formats: docs/unreal/worldgen.md.
Safe to run again: a step runs only when its data changed. To repeat one:  from bc import world; world.build(only=['roads'])"""
import fnmatch
import hashlib
import importlib
import json
import os
import re
import traceback

import unreal

from bc import materials as mat

MAP = '/Game/Generated/World/BC_World'
FOLDER = '/Game/Generated/World'
SURFACES = '/Game/Generated/Surfaces'
DATA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', 'World')
STAMP = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport', 'world.json')
VERSION = 1                                     # raise it when a change in C++ must rebuild the map
LOADING_RANGE = 80000                           # cm of map kept loaded round every player

EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary

# What each landscape layer feels like under a foot or a wheel.
GROUND = dict(Grass_Lush='Grass', Grass_Dry='Grass', Soil_Red='Dirt', Soil_Brown='Dirt', Mud='Mud', Sand='Sand', Gravel='Gravel', Rock='Stone', Leaf_Litter='Grass', Pine_Needles='Grass', Field='Dirt', Packed='Dirt')

# Slots of the generated meshes -> master material and surfaces.
# Layered: A everywhere, B where wheels run (vertex red), C where water stands (vertex green). Surfaces are tried from left to right.
LAYERED = dict(
    Road_Asphalt=dict(a='asphalt', b='asphalt', c='gravel mud', b_amount=.8, c_amount=1.3, b_tint=(.78, .77, .76), phys='Asphalt'),
    Road_Brick=dict(a='brick_paving cobbles', b='brick_paving cobbles', c='dirt_road', b_amount=.7, c_amount=.8, b_tint=(.82, .8, .78), phys='Brick'),
    Road_Concrete=dict(a='concrete_sidewalk concrete_board', b='concrete_sidewalk', c='dirt_road', b_amount=.6, c_amount=.8, b_tint=(.8, .79, .77), phys='Stone'),
    Road_Gravel=dict(a='gravel', b='dirt_road', c='mud', b_amount=.9, c_amount=1.2, phys='Gravel'),
    Road_Dirt=dict(a='dirt_road red_clay', b='red_clay dirt_road', c='mud', b_amount=.7, c_amount=1.4, b_tint=(.9, .84, .78), phys='Dirt'),
    Ballast=dict(a='ballast gravel', b='cinders', c='cinders', b_amount=.6, c_amount=.6, phys='Gravel'),
    MineRock=dict(a='limestone_rubble cracked_earth', b='cinders', c='mud', b_amount=0., c_amount=.35, a_tint=(.6, .56, .52), phys='Stone'),
    MineFloor=dict(a='gravel dirt_road', b='mud', c='mud', b_amount=0., c_amount=.9, a_tint=(.62, .58, .54), phys='Gravel'),
    DrainFloor=dict(a='concrete_board concrete_sidewalk', b='mud', c='mud', b_amount=0., c_amount=.8, a_tint=(.6, .58, .52), phys='Mud'),
    Bank=dict(a='grass_dry grass_green', b='grass_dry', c='grass_dry', b_amount=0., c_amount=0., phys='Grass'),
    Horizon=dict(a='grass_dry', b='grass_green forest_leaves', c='forest_leaves', b_amount=.5, c_amount=0., size=9000., phys='Grass'),
)
# Surface: texture coordinates are metres, so the tiling is one over the size of the picture.
SURFACE = dict(
    Kerb=dict(use='limestone_ashlar concrete_sidewalk', tint=(.8, .79, .76), phys='Stone', Grime=.6), Pavement=dict(use='concrete_sidewalk', phys='Stone', Grime=.5), Boardwalk=dict(use='boardwalk planks_weathered', phys='Wood', Dust=.35),
    Rail=dict(use='rust_plate steel_bare', phys='Metal'), Sleeper=dict(use='planks_weathered boardwalk', tint=(.42, .36, .31), phys='Wood', Grime=.8), PaintedWood=dict(use='wood_painted_chipped clapboard_worn', phys='Wood'), FenceWood=dict(use='planks_weathered bark_mesquite', phys='Wood', Dust=.2),
    Wire=dict(use='rust_plate steel_bare', phys='Metal'), BridgeSteel=dict(use='painted_steel rust_plate', tint=(.5, .52, .5), phys='Metal', Grime=.6, Streaks=.6), BridgeTimber=dict(use='planks_weathered', tint=(.6, .54, .48), phys='Wood', Grime=.6), BridgePlanks=dict(use='boardwalk planks_weathered', phys='Wood', Dust=.3),
    Concrete=dict(use='concrete_board concrete_sidewalk', phys='Stone', Grime=.6, Streaks=.7), CastIron=dict(use='cast_iron_black', phys='Metal'), LampGlobe=dict(use='enamel_white', phys='Glass'), DarkPipe=dict(use='corrugated_rust rust_plate', tint=(.4, .36, .32), phys='Metal'), DrainBrick=dict(use='brick_sooty brick_red', phys='Brick', Grime=.9, Streaks=.8),
    RustySteel=dict(use='rust_plate corrugated_rust', phys='Metal'),
)
# Light lost in a metre of water, and light scattered back: silt from the red beds, clay, clean gravel streams, tannin.
WATER = dict(red=dict(absorb=(1.6, 4.2, 7.5), scatter=(.52, .2, .1)), brown=dict(absorb=(2.4, 3.2, 5.6), scatter=(.2, .15, .075)), green=dict(absorb=(1.1, .42, .5), scatter=(.018, .05, .036)), bayou=dict(absorb=(2.6, 4.4, 8.), scatter=(.016, .013, .006)))


def log(text):
    unreal.log('world: ' + text)


def warn(text):
    unreal.log_warning('world: ' + text)


class Context:
    """What populate(ctx) gets."""

    def __init__(self):
        self.lots = read('lots')['lots']
        self.network = read('network')
        self.structures = read('structures')
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def read(name):
    with open(os.path.join(DATA, name + '.json'), encoding='utf-8') as f:
        return json.load(f)


def digest(*files):
    h = hashlib.sha1(str(VERSION).encode())
    for name in files:
        path = os.path.join(DATA, name)
        if not os.path.exists(path):
            raise RuntimeError(f'{path} is missing. Run tools/worldgen/gen.py')
        with open(path, 'rb') as f:
            for block in iter(lambda: f.read(1 << 20), b''):
                h.update(block)
    return h.hexdigest()


# ---------------------------------------------------------------- materials
def surface(names):
    """The first of these tileable surfaces that has been made: its textures and its size in cm."""
    for name in names.split():
        maps = {key: mat.load(f'{SURFACES}/Textures/T_{name}_{suffix}') for key, suffix in (('BaseColor', 'BC'), ('Normal', 'N'), ('ORM', 'ORM'))}
        if maps['BaseColor']:
            size = 200.
            info = os.path.join(mat.SOURCE, 'materials', name, name + '.json')
            if os.path.exists(info):
                with open(info, encoding='utf-8') as f:
                    size = float((json.load(f).get('size_m') or [2.])[0]) * 100.
            return name, {k: v for k, v in maps.items() if v}, size
    return None, {}, 200.


def build_materials():
    missing = []
    for name, m in LAYERED.items():
        textures, vectors = {}, {}
        for layer in 'abc':
            found, maps, size = surface(m[layer])
            if not found:
                missing.append(f'{name}: {m[layer]}')
            L = layer.upper()
            textures.update({f'{L} {k}': v for k, v in maps.items()})
            loose = 0. if found and re.search('brick|board', found) else 1.
            vectors[f'{L} Tile'] = (m.get('size', size), loose, 1.)
            vectors[f'{L} Tint'] = m.get(layer + '_tint', (1, 1, 1) if found else (.35, .29, .22))
        mat.instance(f'{FOLDER}/Materials/MI_World_{name}', 'Layered', textures=textures, vectors=vectors, scalars={'A Amount': .35, 'B Amount': m['b_amount'], 'C Amount': m['c_amount']}, phys=m['phys'])
    for name, m in SURFACE.items():
        found, maps, size = surface(m['use'])
        if not found:
            missing.append(f'{name}: {m["use"]}')
        scalars = {k: m[k] for k in ('Grime', 'Streaks', 'Dust') if k in m}
        scalars['Tiling'] = 100. / size
        mat.instance(f'{FOLDER}/Materials/MI_World_{name}', 'Surface', textures=maps, scalars=scalars, vectors={'Tint': m.get('tint', (1, 1, 1))}, phys=m['phys'])
    if missing:
        warn('surfaces not made yet, plain colours are used: ' + '; '.join(missing))


def hole_material(ground):
    """The landscape material once more, cut out where the hole layer is painted. Only the tiles with tunnel mouths use it."""
    path = FOLDER + '/Materials/M_World_LandscapeHole'
    source = mat.master('Landscape')
    key, file = 'world/hole', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'materials.py')
    made = mat.load(path)
    if not made or mat.stamp_changed(key, file):
        if made:
            EAL.delete_asset(path)
        made = EAL.duplicate_asset(source.get_path_name().split('.')[0], path)
        if not made:
            raise RuntimeError('could not copy the landscape material')
        made.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
        node = MEL.create_material_expression(made, unreal.MaterialExpressionLandscapeVisibilityMask, -400, 900)
        if not MEL.connect_material_property(node, '', unreal.MaterialProperty.MP_OPACITY_MASK):
            raise RuntimeError('the hole mask did not connect')
        MEL.recompile_material(made)
        EAL.save_loaded_asset(made, False)
        mat.stamp_done(key, file)
        mat.save_stamps()
    # The same pictures as the ordinary ground.
    mi = mat.create(FOLDER + '/Materials/MI_World_LandscapeHole', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, made)
    MEL.clear_all_material_instance_parameters(mi)
    for name in MEL.get_texture_parameter_names(made):
        t = MEL.get_material_instance_texture_parameter_value(ground, name)
        if t:
            MEL.set_material_instance_texture_parameter_value(mi, name, t)
    for name in MEL.get_vector_parameter_names(made):
        MEL.set_material_instance_vector_parameter_value(mi, name, MEL.get_material_instance_vector_parameter_value(ground, name))
    for name in MEL.get_scalar_parameter_names(made):
        MEL.set_material_instance_scalar_parameter_value(mi, name, MEL.get_material_instance_scalar_parameter_value(ground, name))
    MEL.update_material_instance(mi)
    EAL.save_loaded_asset(mi, False)
    return mi


def water_materials():
    """One instance of the Water plugin's river material for each kind of water."""
    parent = next((m for m in (mat.load(p) for p in ('/Water/Materials/WaterSurface/Water_Material_River', '/Water/Materials/WaterSurface/Water_Material')) if m), None)
    if not parent:
        warn('the Water plugin has no river material where it used to be; rivers keep its default')
        return {}
    names = [str(n) for n in MEL.get_vector_parameter_names(parent)]
    find = lambda word: next((n for n in names if n.lower() == word), None) or next((n for n in names if word in n.lower()), None)
    absorb, scatter = find('absorption'), find('scattering')
    out = {}
    for color, w in WATER.items():
        vectors = {}
        if absorb:
            vectors[absorb] = w['absorb']
        if scatter:
            vectors[scatter] = w['scatter']
        # Per centimetre in the shader, per metre in the table above.
        vectors = {k: tuple(v * .01 for v in value) for k, value in vectors.items()}
        out[color] = mat.instance(f'{FOLDER}/Materials/MI_Water_{color}', parent, vectors=vectors)
    if not absorb or not scatter:
        warn('water colours were not set: the plugin material has only ' + ', '.join(names))
    return out


# ---------------------------------------------------------------- plants
def catalog():
    """Names of all static models that were imported, and their assets."""
    found = {}
    for area in ('nature', 'props', 'world'):
        folder = f'/Game/Generated/Art/{area}'
        if EAL.does_directory_exist(folder):
            for path in EAL.list_assets(folder, recursive=False, include_folder=False):
                name = path.rsplit('/', 1)[1].split('.')[0]
                if name.startswith('SM_'):
                    found[name[3:]] = path.split('.')[0]
    return found


def foliage_set():
    scatter = read('scatter')
    have = catalog()
    lost = []

    def meshes(patterns, what):
        """Sorted, because the choice of a plant's model must be the same on every machine."""
        out = []
        for pattern in patterns:
            for name in sorted(n for n in have if fnmatch.fnmatchcase(n, pattern)):
                mesh = mat.load(have[name])
                if isinstance(mesh, unreal.StaticMesh) and mesh not in out:
                    size = mesh.get_bounding_box()
                    if max(size.max.x - size.min.x, size.max.y - size.min.y, size.max.z - size.min.z) > 6000:
                        warn(f'{name} is more than 60 m large and was left out')
                        continue
                    out.append(mesh)
        if not out:
            lost.append(what + ' (' + ', '.join(patterns) + ')')
        return out

    def entry(name, patterns):
        e = unreal.BCFoliageModels()
        e.set_editor_property('id', name)
        e.set_editor_property('meshes', meshes(patterns, name))
        return e
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', unreal.BCFoliageSet)
    asset = mat.create(FOLDER + '/DA_Foliage', unreal.BCFoliageSet, factory)
    asset.set_editor_property('plants', [entry(p['id'], p['models']) for p in scatter['plants']])
    models = sorted({i['model'] for c in scatter['cover'] for i in c['items']})
    asset.set_editor_property('ground_cover', [entry(m, m.split('|')) for m in models])
    EAL.save_loaded_asset(asset, False)
    if lost:
        warn('no model yet for: ' + '; '.join(lost))
    return asset


# ---------------------------------------------------------------- the map
def open_map():
    """The level itself, with every part of it loaded: a step has to find what it made last time."""
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if EAL.does_asset_exist(MAP):
        if not levels.load_level(MAP):
            raise RuntimeError('could not open ' + MAP)
        found = unreal.WorldPartitionBlueprintLibrary.get_actor_descs()
        guids = [d.get_editor_property('guid') for d in (found or [])]
        if guids:
            unreal.WorldPartitionBlueprintLibrary.load_actors(guids)
        return False
    if not levels.new_level(MAP, True):
        raise RuntimeError('could not make ' + MAP)
    return True


def save():
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


def load_stamps(new_map):
    if new_map or not os.path.exists(STAMP):
        return {}
    with open(STAMP, encoding='utf-8') as f:
        return json.load(f)


def store_stamps(stamps):
    os.makedirs(os.path.dirname(STAMP), exist_ok=True)
    with open(STAMP, 'w', encoding='utf-8') as f:
        json.dump(stamps, f, indent=1)


def build_landscape():
    ground = mat.load(SURFACES + '/MI_Landscape') or mat.master('Landscape')
    try:
        hole = hole_material(ground) if isinstance(ground, unreal.MaterialInstanceConstant) else None
    except Exception:
        # Nanite cuts the holes by itself; only the fallback without Nanite needs this material.
        hole = None
        warn('no hole material:\n' + traceback.format_exc())
    surfaces = {layer: mat.physical(name) for layer, name in GROUND.items()}
    if not unreal.BCWorldBuilder.build_landscape(ground, hole, {k: v for k, v in surfaces.items() if v}):
        raise RuntimeError('the landscape was not built, see the log above')


def build(only=None, populate=True):
    """only: names of steps to repeat even if nothing changed."""
    lib = unreal.BCWorldBuilder
    if not lib.reload_data():
        raise RuntimeError('Content/Data/World is incomplete. Run tools/worldgen/gen.py')
    build_materials()
    plants = foliage_set()
    stamps = load_stamps(open_map())
    layers = [f'weight_{name}.bcz' for name in GROUND]
    steps = [
        ('landscape', build_landscape, digest('height.bcz', 'hole.bcz', *layers)),
        ('horizon', lib.build_horizon, digest('height.bcz', 'horizon.bcz')),
        ('roads', lib.build_roads, digest('network.json', 'structures.json')),
        ('rail', lib.build_rail, digest('network.json', 'structures.json', 'height.bcz')),
        ('bridges', lib.build_bridges, digest('structures.json', 'height.bcz')),
        ('tunnels', lib.build_tunnels, digest('structures.json')),
        ('fences', lib.build_fences, digest('network.json', 'height.bcz')),
        ('water', lambda: lib.build_water(water_materials()), digest('network.json', 'structures.json')),
        ('managers', lambda: lib.place_managers(plants), digest('lots.json')),
        ('partition', lambda: lib.configure_partition(LOADING_RANGE), str(LOADING_RANGE)),
    ]
    failed = []
    with unreal.ScopedSlowTask(len(steps), 'Building the map') as task:
        task.make_dialog(False)
        for name, run, wanted in steps:
            task.enter_progress_frame(1, name)
            if stamps.get(name) == wanted and not (only and name in only):
                continue
            try:
                result = run()
                if result is False or result == 0:
                    raise RuntimeError(f'{name} made nothing')
                stamps[name] = wanted
                log(f'{name} {"" if result in (None, True) else result}')
                save()
                store_stamps(stamps)
            except Exception:
                failed.append(name)
                unreal.log_error(f'world: {name}\n' + traceback.format_exc())
    if populate:
        failed += run_populate()
    save()
    if failed:
        raise RuntimeError('failed: ' + ', '.join(failed))
    log('done. For distant land and buildings use Build, Build HLODs; for the landscape Build, Build Nanite Only, if the log asked for it')


def run_populate():
    """Hands the open map to every module that has something to put on it."""
    here = os.path.dirname(os.path.abspath(__file__))
    context = Context()
    failed = []
    for file in sorted(os.listdir(here)):
        name = file[:-3]
        if not file.endswith('.py') or name.startswith('_') or name == 'world' or name.startswith('world_'):
            continue
        with open(os.path.join(here, file), encoding='utf-8') as f:
            if not any(line.startswith('def populate(') for line in f):
                continue
        try:
            importlib.import_module('bc.' + name).populate(context)
            save()
            log(name + ' is on the map')
        except Exception:
            failed.append(name)
            unreal.log_error(f'world: {name}.populate\n' + traceback.format_exc())
    return failed
