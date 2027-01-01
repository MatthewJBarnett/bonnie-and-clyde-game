"""Builds the map from Content/Data/World, one stage after another. Each stage goes on where the last run stopped, whatever stopped it.

    Scripts/world.sh grapevine     a square kilometre round Grapevine with everything on it, in minutes: /Game/Generated/World/BC_Grapevine
    Scripts/world.sh land          the whole ground, roads, rail, bridges, tunnels, fences, water, plants: /Game/Generated/World/BC_World
    Scripts/world.sh city          West Dallas, Dallas and Grapevine on it: from here on it is the map of the game
    Scripts/world.sh town joplin   the buildings of one town on it
    Scripts/world.sh all           all towns, then sky and whatever else has a populate(ctx)
In the editor's Python console the same: from bc import world; world.start('grapevine')

A step has one or more ways to do its work. If a way fails, or takes the whole editor down, the next one is used; if none works the step is left out and
the rest goes on. What happened is in Saved/BCImport/world_report.txt; the memory of finished steps is Saved/BCImport/world.json.
A finished step runs again when its data, its scripts or the imported models changed. To repeat one: ONLY=roads Scripts/world.sh land, or world.start('land', only=['roads']).

The data comes from tools/worldgen/gen.py, the geometry from BCWorldGen (UBCWorldBuilder). For contributors: docs/unreal/build-the-world.md, design: docs/unreal/worldgen.md."""
import fnmatch
import hashlib
import importlib
import json
import math
import os
import re
import time
import traceback

import unreal

from bc import compiled, materials as mat

MAP = '/Game/Generated/World/BC_World'
PART = '/Game/Generated/World/BC_Grapevine'      # a piece of the same world, at the same coordinates
PART_TOWN, PART_MARGIN = 'grapevine', 35000       # cm of land round the lots of this town
FOLDER = '/Game/Generated/World'
SURFACES = '/Game/Generated/Surfaces'
DATA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', 'World')
WORK = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport')
VERSION = 2                                     # raise it when a change in C++ must rebuild the map
LOADING_RANGE = 60000                           # cm of map kept loaded round every player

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
    Ground=dict(a='grass_dry grass_green', b='dirt_road red_clay', c='grass_green grass_dry', b_amount=1., c_amount=1., phys='Dirt'),      # only for the ground of meshes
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
# Light swallowed in a metre of water, and light scattered back, by colour. What one sees of deep water is about scatter / (scatter + absorb): the first
# numbers were a tenth of what silt does, and the rivers came out black. Now red-brown from the red beds, clay, clean gravel streams, tannin.
WATER = dict(red=dict(absorb=(.9, 2.2, 4.4), scatter=(8., 5.2, 3.)), brown=dict(absorb=(.8, 1.2, 2.3), scatter=(4.2, 3.2, 1.9)), green=dict(absorb=(.9, .32, .42), scatter=(.22, .34, .26)), bayou=dict(absorb=(1.6, 2.4, 4.6), scatter=(.7, .5, .2)))


def log(text):
    unreal.log('world: ' + text)


def warn(text):
    unreal.log_warning('world: ' + text)


class Context:
    """What populate(ctx) gets. region: (min x, min y, max x, max y) in cm when the map is a part of the world, else None; the lots are those that stand on it."""

    def __init__(self, region=None):
        self.region = region
        self.lots = [l for l in read('lots')['lots'] if not region or inside(region, l['pos'])]
        self.network = read('network')
        self.structures = read('structures')
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def inside(region, pos):
    return region[0] <= pos[0] <= region[2] and region[1] <= pos[1] <= region[3]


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


def make(path, parent, colour, **values):
    """A material instance, or a plain colour under the same name when the master or a parameter is not there."""
    try:
        return mat.instance(path, parent, **values)
    except Exception as e:
        from bc import stage
        warn(f'{path.rsplit("/", 1)[1]} is a plain colour: {e}')
        return stage.plain(path, colour)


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
        if name == 'Road_Dirt':
            # The same soil as in the streets of bc/stage.py. BC.Look.Set RoadSoil 0 shows the orange picture as it is.
            vectors['SoilGain'] = (.95, 1.02, 1.22)
        make(f'{FOLDER}/Materials/MI_World_{name}', 'Layered', (.2, .16, .11, .95), textures=textures, vectors=vectors, scalars={'A Amount': .35, 'B Amount': m['b_amount'], 'C Amount': m['c_amount']}, phys=m['phys'])
    for name, m in SURFACE.items():
        found, maps, size = surface(m['use'])
        if not found:
            missing.append(f'{name}: {m["use"]}')
        scalars = {k: m[k] for k in ('Grime', 'Streaks', 'Dust') if k in m}
        scalars['Tiling'] = 100. / size
        make(f'{FOLDER}/Materials/MI_World_{name}', 'Surface', (*(.4 * v for v in m.get('tint', (1, 1, 1))), .8), textures=maps, scalars=scalars, vectors={'Tint': m.get('tint', (1, 1, 1))}, phys=m['phys'])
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
        compiled.material(made)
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
        try:
            out[color] = mat.instance(f'{FOLDER}/Materials/MI_Water_{color}', parent, vectors=vectors)
        except Exception as e:
            warn(f'{color} water keeps the look of the plugin: {e}')
    # For the first judgement by eye: the plugin's own numbers beside ours tell whether they are meant per centimetre, as assumed here.
    for name in filter(None, (absorb, scatter)):
        try:
            v = MEL.get_material_instance_vector_parameter_value(parent, name) if isinstance(parent, unreal.MaterialInstanceConstant) else MEL.get_material_default_vector_parameter_value(parent, name)
            report(f'water, the plugin\'s own {name}: {v.r:.5f} {v.g:.5f} {v.b:.5f}')
        except Exception as e:
            log(f'{name}: {e}')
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


# ---------------------------------------------------------------- what has been done, and what went wrong
class Journal:
    """Saved/BCImport/world.json. A step that was running when the editor went away is found here by the next run."""

    def __init__(self):
        self.path = os.path.join(WORK, 'world.json')
        self.data = dict(done={}, ways={}, crashed={}, tried=[], running=None)
        if os.path.exists(self.path):
            try:
                with open(self.path, encoding='utf-8') as f:
                    old = json.load(f)
                self.data.update({k: old[k] for k in self.data if k in old})
            except (ValueError, OSError):
                warn('world.json cannot be read; every step runs again')
        lost = self.data['running']
        if lost:
            self.data['crashed'][lost] = self.data['crashed'].get(lost, 0) + 1
            self.data['running'] = None
            report(f'the editor stopped during "{lost}" last time')
        self.save()

    def save(self):
        os.makedirs(WORK, exist_ok=True)
        with open(self.path + '.new', 'w', encoding='utf-8') as f:
            json.dump(self.data, f, indent=1)
        os.replace(self.path + '.new', self.path)

    def running(self, key):
        self.data['running'] = key
        # What a step leaves behind when it fails or crashes may have been saved: its next run has to load it before it clears.
        if key and key not in self.data['tried']:
            self.data['tried'].append(key)
        self.save()

    def crashes(self, key):
        return self.data['crashed'].get(key, 0)

    def done(self, level, step):
        return self.data['done'].get(level, {}).get(step)

    def way(self, level, step):
        return self.data['ways'].get(level, {}).get(step)

    def finish(self, level, step, way, wanted):
        self.data['done'].setdefault(level, {})[step] = wanted
        self.data['ways'].setdefault(level, {})[step] = way
        self.data['running'] = None
        self.save()

    def forget(self, level):
        self.data['done'].pop(level, None)
        self.data['ways'].pop(level, None)
        self.data['tried'] = [k for k in self.data['tried'] if not k.startswith(level.rsplit('/', 1)[1] + ': ')]
        self.save()


def report(text, bad=False):
    """The log, and a short text for people."""
    (unreal.log_warning if bad else unreal.log)('world: ' + text)
    os.makedirs(WORK, exist_ok=True)
    with open(os.path.join(WORK, 'world_report.txt'), 'a', encoding='utf-8') as f:
        f.write(time.strftime('%H:%M:%S ') + ('! ' if bad else '  ') + text + '\n')


class Listener:
    """Counts what the engine writes into its log while a step runs."""

    def __init__(self):
        self.path = os.environ.get('BC_WORLD_LOG') or os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_log_dir()), 'BonnieClyde.log')
        self.at = os.path.getsize(self.path) if os.path.exists(self.path) else 0

    def result(self):
        """(warnings, errors, first error)"""
        try:
            with open(self.path, 'rb') as f:
                f.seek(self.at)
                lines = f.read().decode('utf-8', 'replace').splitlines()
        except OSError:
            return 0, 0, ''
        bad = [q for q in lines if ': Error:' in q]
        return sum(': Warning:' in q for q in lines), len(bad), bad[0][:300] if bad else ''


class Step:
    """ways: [(name, function)], tried from left to right. A function that returns False or 0 has failed. wanted: the step runs again when this text changes.
    check: asked after some ticks of the editor; False means that the way did not work after all."""

    def __init__(self, name, wanted, *ways, check=None):
        self.name, self.wanted, self.ways, self.check = name, wanted, ways, check


# ---------------------------------------------------------------- the steps
def region_of(town=PART_TOWN, margin=PART_MARGIN):
    """A rectangle round a town, in whole landscape components of 126 m, as SetRegion of the builder makes it."""
    lots = [l['pos'] for l in read('lots')['lots'] if l['town'] == town]
    down, up = (lambda v: math.floor((v + 252000) / 12600) * 12600 - 252000), (lambda v: math.ceil((v + 252000) / 12600) * 12600 - 252000)
    return tuple(max(-252000, down(min(p[k] for p in lots) - margin)) for k in (0, 1)) + tuple(min(252000, up(max(p[k] for p in lots) + margin)) for k in (0, 1))


def cellar_squares():
    """Squares of the ground that are open over the stairs of cellars, from buildings.json: ix, iy, ix, iy..."""
    path = os.path.join(os.path.dirname(DATA), 'buildings.json')
    if not os.path.exists(path):
        warn('no buildings.json: stairs into cellars will be closed by the ground')
        return []
    with open(path, encoding='utf-8') as f:
        return [v for b in json.load(f) for v in b.get('cut', ())]


def text_digest(*texts):
    return hashlib.sha1('\n'.join(str(t) for t in texts).encode()).hexdigest()


def scripts_digest(start):
    """Changes when one of our own scripts with this beginning changes."""
    here, h = os.path.dirname(os.path.abspath(__file__)), hashlib.sha1()
    for name in sorted(os.listdir(here)):
        if name.startswith(start) and name.endswith('.py'):
            with open(os.path.join(here, name), 'rb') as f:
                h.update(f.read())
    return h.hexdigest()


def art_mark(*areas):
    """Changes when more models have been imported, so that they take the place of the stand-ins."""
    names = []
    for area in areas:
        folder = f'/Game/Generated/Art/{area}'
        if EAL.does_directory_exist(folder):
            names += sorted(q.rsplit('/', 1)[1] for q in EAL.list_assets(folder, recursive=False, include_folder=False))
    return text_digest(*names)


def build_landscape():
    ground = mat.load(SURFACES + '/MI_Landscape') or mat.load(mat.ROOT + '/M_BC_Landscape')
    if not ground:
        warn('no landscape material yet: run build_all.run([\'materials\', \'import_art\']). The ground is grey until then')
    hole = None
    try:
        hole = hole_material(ground) if isinstance(ground, unreal.MaterialInstanceConstant) else None
    except Exception:
        # Nanite cuts the holes by itself; only the fallback without Nanite needs this material.
        warn('no hole material:\n' + traceback.format_exc())
    surfaces = {layer: mat.physical(name) for layer, name in GROUND.items()}
    return unreal.BCWorldBuilder.build_landscape(ground, hole, {k: v for k, v in surfaces.items() if v}, cellar_squares())


def ground_is_right():
    share = unreal.BCWorldBuilder.check_ground()
    log(f'the ground is right in {share * 100:.0f} of 100 places')
    return share > .7


def water_sheets():
    from bc import stage
    for color, look in dict(red=(.2, .1, .055, .12), brown=(.13, .1, .06, .12), green=(.05, .08, .06, .1), bayou=(.045, .04, .025, .08)).items():
        stage.plain(f'{FOLDER}/Materials/MI_World_Water_{color}', look)
    return unreal.BCWorldBuilder.build_water_sheets()


def build_navigation(region):
    """People find their way inside of this box. The paths themselves are made while playing, round people."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    tag = 'BCGenerated:world.navigation'
    old = [a for a in actors.get_all_level_actors() if a.actor_has_tag(tag)]
    if old:
        actors.destroy_actors(old)
    x0, y0, x1, y1 = region or (-225000, -225000, 225000, 225000)
    box = actors.spawn_actor_from_class(unreal.NavMeshBoundsVolume, unreal.Vector((x0 + x1) / 2, (y0 + y1) / 2, 10000))
    # A new volume is a cube of two metres. From the mine and the drain to the roofs of the hills.
    box.set_actor_scale3d(unreal.Vector((x1 - x0) / 200, (y1 - y0) / 200, 150))
    box.set_actor_label('Paths')
    box.set_editor_property('tags', [unreal.Name(tag)])
    try:
        box.set_editor_property('is_spatially_loaded', False)
    except Exception as e:
        warn(f'the box for paths loads by distance: {e}')
    _, extent = box.get_actor_bounds(False)
    if extent.x < 1000:
        raise RuntimeError('the navigation volume has no size. By hand: Place Actors, Volumes, Nav Mesh Bounds Volume over the whole map')
    return True


def distant_layer():
    path = FOLDER + '/HLOD_Towns'
    layer = mat.load(path)
    if not layer:
        layer = mat.create(path, unreal.HLODLayer, unreal.HLODLayerFactory())
    # The pieces themselves, as instances: with Nanite there is nothing to simplify.
    layer.set_editor_property('layer_type', unreal.HLODLayerType.INSTANCING)
    EAL.save_loaded_asset(layer, False)
    return layer


def distant_models():
    return unreal.BCWorldBuilder.configure_distant_models(distant_layer(), 51200, 500000)


def set_far(way):
    """Tells the builder of the towns how they are to be seen from afar."""
    from bc import world_buildings
    world_buildings.FAR.update(mode=dict(models='hlod', grid='grid').get(way), layer=distant_layer() if way == 'models' else None)


def land(region):
    """Everything but buildings. region: only this part, on a map without World Partition."""
    lib = unreal.BCWorldBuilder
    layers = [f'weight_{name}.bcz' for name in GROUND]
    landscape, meshes = ('landscape', build_landscape), ('meshes', lambda: lib.build_ground_meshes(cellar_squares()))
    ground = {'meshes': [meshes], 'landscape': [landscape]}.get(os.environ.get('GROUND', ''), [landscape, meshes])
    water = {'sheets': [('sheets', water_sheets)]}.get(os.environ.get('WATER', ''), [('plugin', lambda: lib.build_water(water_materials())), ('sheets', water_sheets)])
    steps = [
        Step('landscape', text_digest(digest('height.bcz', 'hole.bcz', *layers), cellar_squares()), *ground, check=ground_is_right),
        Step('roads', digest('network.json', 'structures.json') + ' ends', ('roads', lib.build_roads)),
        Step('rail', digest('network.json', 'structures.json', 'height.bcz'), ('rail', lib.build_rail)),
        Step('bridges', digest('structures.json', 'height.bcz'), ('bridges', lib.build_bridges)),
        Step('fences', digest('network.json', 'height.bcz'), ('fences', lib.build_fences)),
        Step('water', digest('network.json', 'structures.json'), *water),
        Step('managers', text_digest(digest('lots.json', 'scatter.json'), art_mark('nature', 'props', 'world')), ('managers', lambda: lib.place_managers(foliage_set())), ('no plants', lambda: lib.place_managers(None))),
        Step('navigation', '2', ('volume', lambda: build_navigation(region))),
    ]
    if not region:
        steps[1:1] = [Step('horizon', digest('height.bcz', 'horizon.bcz'), ('horizon', lib.build_horizon))]
        steps[-3:-3] = [Step('tunnels', digest('structures.json'), ('tunnels', lib.build_tunnels))]
        steps += [
            Step('partition', str(LOADING_RANGE), ('range', lambda: lib.configure_partition(LOADING_RANGE))),
            # Towns beyond the loaded map cost time and memory and can wait. FAR_TOWNS=1 prepares distant models (then: Scripts/world.sh far).
            Step('distant towns', '1', *([('models', distant_models), ('grid', lambda: True)] if os.environ.get('FAR_TOWNS') else []), ('none', lambda: True)),
        ]
        # The sky belongs to the land, so that the map can be played from the first stage on.
        steps += [s for s in others(None) if s.name == 'populate environment']
    return steps


def signs_step(chunk, mark):
    def run():
        from bc import brands
        count = brands.populate(None, chunk=chunk)
        return ', '.join(f'{v} {k}' for k, v in count.items())
    return Step('signs ' + chunk, mark, (chunk, run))


def signs_mark():
    path = os.path.join(os.path.dirname(DATA), 'brand_placements.json')
    if not os.path.exists(path):
        return None
    with open(path, 'rb') as f:
        return text_digest(hashlib.sha1(f.read()).hexdigest(), scripts_digest('brands'), art_mark('brands'))


READY = os.path.join(os.path.dirname(DATA), 'world_ready.txt')


def tell_ready(journal):
    """Content/Data/world_ready.txt: enough of BC_World stands to be played. It lists what stands. The game opens that map only for whoever asks for it: bWholeMap in DefaultBCOnline.ini."""
    from bc import world_buildings
    done = journal.data['done'].get(MAP, {})
    stands = [c for c in world_buildings.chunks() if done.get('town ' + c)]
    needed = ['town ' + c for c in world_buildings.FIRST] + ['landscape', 'roads', 'bridges', 'managers', 'populate environment']
    lacking = [n for n in needed if not done.get(n)]
    if lacking:
        if os.path.exists(READY):
            os.remove(READY)
        report('BC_World is not the map of the game yet, it lacks: ' + ', '.join(lacking))
        return
    with open(READY, 'w', encoding='utf-8') as f:
        f.write('\n'.join(stands) + '\n')
    report('BC_World can be played: ' + ', '.join(stands))


def town_step(chunk, mark):
    from bc import world_buildings

    def run():
        count = world_buildings.populate(None, chunk=chunk)
        return '%(parts)d parts, %(components)d components, %(instances)d pieces, %(doors)d doors, %(lamps)d lamps, %(failed)d buildings failed' % count
    return Step('town ' + chunk, mark, (chunk, run))


def towns_mark():
    return text_digest(digest('lots.json', 'network.json', 'height.bcz'), scripts_digest('world_buildings'), art_mark('buildings', 'furniture', 'props', 'rail', 'nature'))


def others(region, but=()):
    """One step for every module that has something to put on the map: sky, vehicles."""
    here, steps = os.path.dirname(os.path.abspath(__file__)), []
    for file in sorted(os.listdir(here)):
        name = file[:-3]
        if not file.endswith('.py') or name.startswith(('_', 'world')) or name in but:
            continue
        with open(os.path.join(here, file), encoding='utf-8') as f:
            if not any(line.startswith('def populate(') for line in f):
                continue

        def run(module=name):
            importlib.import_module('bc.' + module).populate(Context(region))
            return True
        steps.append(Step('populate ' + name, scripts_digest(name + '.py'), (name, run)))
    return steps


# Which render jobs of docs/RENDER_JOBS.md a stage wants. None is needed: what is missing is a plain box or a plain colour.
NEEDS = dict(
    grapevine='5 (surfaces), 6 (building kit), 7 (furniture), 4 (trees). Without them: plain colours, boxes, no trees',
    land='5 (surfaces), 4 (trees). Without them: plain colours, no plants. Bridges, rail and roads need none',
    town='6 (building kit), 7 (furniture), 5 (surfaces). Without them: boxes',
    city='6 (building kit), 7 (furniture), 5 (surfaces). Without them: boxes',
    all='4, 5, 6, 7, and 3 (rail, derricks, windmills). Import new ones and run the stage again: only what they change is made again',
)


def plan_stage(stage, town=None):
    """(map, region, partitioned, function that lists the steps once the map is open)"""
    if stage == 'grapevine':
        region = region_of()

        def steps():
            from bc import world_buildings

            def houses():
                world_buildings.FAR.update(mode=None, layer=None)
                return '%(parts)d parts, %(components)d components, %(instances)d pieces, %(doors)d doors, %(lamps)d lamps, %(failed)d buildings failed' % world_buildings.populate(None, chunk='part', area=region)
            return land(region) + [Step('town', towns_mark(), ('houses', houses))] + others(region)
        return PART, region, False, steps
    if stage not in NEEDS:
        raise RuntimeError('stages are ' + ', '.join(NEEDS))

    def steps():
        from bc import world_buildings
        out = land(None)
        if stage == 'land':
            return out
        chunks, mark = world_buildings.chunks(), towns_mark()
        wanted = [c for c in chunks if c in world_buildings.FIRST] if stage == 'city' else chunks
        if stage == 'town':
            wanted = [c for c in chunks if c == (town or 'joplin') or c.startswith((town or 'joplin') + '_')]
            if not wanted:
                raise RuntimeError(f'no town {town}; there are ' + ', '.join(chunks))
        signs = signs_mark()
        for c in wanted:
            out += [town_step(c, mark)] + ([signs_step(c, signs)] if signs else [])
        # Anything else that has something for the map; sky and signs are there already.
        return out + (others(None, ('environment', 'brands')) if stage == 'all' else [])
    return MAP, None, True, steps


# ---------------------------------------------------------------- the map
def open_map(path, partitioned):
    """The level itself, True when it is new. Only what is always there is loaded: see load_everything."""
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if EAL.does_asset_exist(path):
        if not levels.load_level(path):
            raise RuntimeError('could not open ' + path)
        return False
    if not levels.new_level(path, partitioned):
        raise RuntimeError('could not make ' + path)
    return True


def load_everything():
    """Roads and houses that an earlier run has saved. A step that is repeated has to find what it made; nobody else needs them, and they take minutes and gigabytes."""
    found = unreal.WorldPartitionBlueprintLibrary.get_actor_descs()
    # Some versions return (True, list).
    found = next((q for q in found if isinstance(q, (list, unreal.Array))), []) if isinstance(found, tuple) else found
    guids = [d.get_editor_property('guid') for d in (found or [])]
    if guids:
        unreal.WorldPartitionBlueprintLibrary.load_actors(guids)
    log(f'{len(guids)} parts of the map loaded')


def save():
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


def picture(name, region):
    """One picture of the stage from the air, with a sun that is not saved. Yields while the editor draws."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    lights = []
    try:
        x, y = ((region[0] + region[2]) / 2, (region[1] + region[3]) / 2) if region else (-68800, 13800)
        away = 32000 if region else 90000
        if not region:
            # Only what the picture shows, if this run did not load or make it.
            box = unreal.Box(unreal.Vector(x - 60000, y - 60000, -50000), unreal.Vector(x + 60000, y + 60000, 100000))
            found = unreal.WorldPartitionBlueprintLibrary.get_intersecting_actor_descs(box)
            found = next((q for q in found if isinstance(q, (list, unreal.Array))), []) if isinstance(found, tuple) else found
            unreal.WorldPartitionBlueprintLibrary.load_actors([d.get_editor_property('guid') for d in (found or [])])
    except Exception as e:
        warn(f'the map round the picture was not loaded: {e}')
    try:
        view = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
        view.set_level_viewport_camera_info(unreal.Vector(x - away, y - away * .6, 9000 + away * .55), unreal.Rotator(roll=0, pitch=-27, yaw=31))
        sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 90000), unreal.Rotator(roll=0, pitch=-38, yaw=-60), True)
        lights.append(sun)
        sun.light_component.set_editor_property('intensity', 80000.)
        sun.light_component.set_editor_property('atmosphere_sun_light', True)
        lights.append(actors.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0), True))
        sky = actors.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 90000), unreal.Rotator(0, 0, 0), True)
        lights.append(sky)
        sky.light_component.set_editor_property('real_time_capture', True)
    except Exception as e:
        warn(f'lights for the picture: {e}')
    yield 240
    file = os.path.join(WORK, f'world_{name}.png')
    try:
        unreal.AutomationLibrary.take_high_res_screenshot(1920, 1080, file)
    except Exception as e:
        warn(f'no picture: {e}')
    yield 90
    actors.destroy_actors([a for a in lights if a])
    if os.path.exists(file):
        report('picture: ' + file)


# ---------------------------------------------------------------- one stage
def work(stage, town=None, only=None, ticking=False):
    """The whole stage as a generator. It yields the number of ticks the editor should live before the next step. Returns the names of steps that failed."""
    lib, started, failed = unreal.BCWorldBuilder, time.time(), []
    journal = Journal()
    level, region, partitioned, list_steps = plan_stage(stage, town)
    report(f'==== {stage}{" " + town if town else ""}: {level}. Render jobs: {NEEDS[stage]}')
    if not lib.reload_data():
        raise RuntimeError('Content/Data/World is incomplete, see docs/unreal/build-the-world.md, "The data"')
    lib.set_region(*[float(v) for v in region or (0, 0, 0, 0)])
    yield 1
    if not mat.load(mat.ROOT + '/M_BC_Layered'):
        report('master materials are missing, making them first')
        try:
            mat.build()
        except Exception as e:
            report(f'master materials: {e}. Plain colours instead', True)
        yield 5
    build_materials()
    yield 5
    loaded = open_map(level, partitioned)
    if loaded:
        journal.forget(level)
    yield 20
    steps = list_steps()
    keep = bool(os.environ.get('KEEP_DONE'))
    until = float(os.environ.get('BC_WORLD_UNTIL') or 0)  # seconds since 1970: no step begins later than that
    for number, step in enumerate(steps, 1):
        again = bool(only) and step.name in only
        # GROUND and WATER may ask for another way than the one that was used.
        if (journal.done(level, step.name) == step.wanted or keep and journal.done(level, step.name)) and not again and journal.way(level, step.name) in [w for w, _ in step.ways]:
            if step.name == 'distant towns':
                set_far(journal.way(level, step.name))
            continue
        if until and time.time() > until:
            # Everything so far is saved. The same command goes on from here another time.
            report(f'the time is up before step {number} of {len(steps)}: {step.name}', True)
            break
        before, listener, used = time.time(), Listener(), None
        result = None
        tried = any(f'{level.rsplit("/", 1)[1]}: {step.name} by {way}' in journal.data['tried'] for way, _ in step.ways)
        if partitioned and not loaded and (tried or journal.done(level, step.name)):
            load_everything()
            loaded = True
            yield 20
        for way, run in step.ways:
            key = f'{level.rsplit("/", 1)[1]}: {step.name} by {way}'
            # Once is an accident only when there is no other way.
            if journal.crashes(key) >= (1 if len(step.ways) > 1 else 2):
                report(f'{key} stopped the editor before and is not tried again. To try it: delete its line in {journal.path}', True)
                continue
            log(f'{number} of {len(steps)}: {key}')
            journal.running(key)
            yield 1
            try:
                result = run()
                if result is False or (result == 0 and not region):
                    raise RuntimeError('it made nothing')
                right = True
                if step.check:
                    for _ in range(6 if ticking else 1):
                        yield 60
                        right = step.check()
                        if right:
                            break
                    if not right and not ticking:
                        warn('the ground cannot be judged while no frame is drawn. Look at it: flat or missing ground needs GROUND=meshes')
                        right = True
                if not right and way != step.ways[-1][0]:
                    raise RuntimeError('the result is not where it should be')
                if not right:
                    report(f'{key}: the check finds the result wrong. It is kept, please look at it. GROUND=landscape or GROUND=meshes chooses the way', True)
                if step.name == 'distant towns':
                    set_far(way)
                save()
                used = way
                break
            except Exception as e:
                report(f'{key}: {e}', True)
                unreal.log_error(f'world: {key}\n' + traceback.format_exc())
                journal.running(None)
        warnings, errors, first = listener.result()
        text = f'{number}/{len(steps)} {step.name}: ' + (f'by {used}, {"" if result in (None, True) else str(result) + ", "}' if used else 'LEFT OUT, ') + f'{time.time() - before:.0f} s, {warnings} warnings, {errors} errors'
        if used:
            journal.finish(level, step.name, used, step.wanted)
        else:
            failed.append(step.name)
        report(text, not used)
        if first:
            report('first error: ' + first, True)
        unreal.SystemLibrary.collect_garbage()
        yield 10
    if partitioned:
        tell_ready(journal)
    if ticking:
        yield from picture(stage if stage != 'town' else f'town_{town or "joplin"}', region)
    report(f'==== {stage}: {"done" if not failed else "done without " + ", ".join(failed)}, {(time.time() - started) / 60:.1f} minutes')
    return failed


def build(only=None, stage=None, town=None):
    """build_all.py comes here without a stage: the map takes an hour and wants a living editor window, so it has a command of its own.
    With a stage: everything at once, without a pause. only: names of steps to repeat even if nothing changed."""
    if not stage and not only:
        log('the map is built by Scripts/world.sh grapevine, land, all; see docs/unreal/build-the-world.md')
        return
    stage = stage or 'all'
    todo = work(stage, town, only)
    while True:
        try:
            next(todo)
        except StopIteration as end:
            if end.value:
                raise RuntimeError('left out: ' + ', '.join(end.value))
            return


_ticker = None


def start(stage='grapevine', town=None, only=None, then=None):
    """The same, one step at a time between the frames of the editor: the window stays alive and the landscape can settle. then(ok) is called at the end."""
    global _ticker
    if _ticker:
        raise RuntimeError('a stage is being built already')
    todo, rest = work(stage, town, only, True), [0]

    def end(ok):
        global _ticker
        unreal.unregister_slate_post_tick_callback(_ticker)
        _ticker = None
        if then:
            then(ok)

    def tick(_seconds):
        if rest[0] < 0:
            # A step is running and opened a dialog that draws frames.
            return
        if rest[0] > 0:
            rest[0] -= 1
            return
        rest[0] = -1
        try:
            wait = next(todo)
        except StopIteration as last:
            return end(not last.value)
        except Exception as e:
            report(f'{stage} stopped: {e}', True)
            unreal.log_error('world:\n' + traceback.format_exc())
            return end(False)
        rest[0] = int(wait or 0)
    _ticker = unreal.register_slate_post_tick_callback(tick)
