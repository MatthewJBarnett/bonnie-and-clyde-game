"""People: imports skinned models and clips, makes their materials, and writes one UBCCharacterBody per person and one shared UBCAnimSet.

Reads   SourceArt/cast/<id>.glb or SourceArt/cast/<id>/*.glb          the ten playable characters
        SourceArt/characters/<id>.glb or SourceArt/characters/<id>/*.glb   everybody else
        SourceArt/characters/anim/*.glb and SourceArt/cast/anim/*.glb  clips on the same skeleton
Writes  /Game/Generated/Characters/...
Names inside the files are described in docs/unreal/character.md. Safe to run again.
"""
import json
import os
import re
import time
import unreal

import build_inputs
from bc import compiled, emptying, keep, people_glb, parts

ROOT = '/Game/Generated/Characters'
LIB = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

# Ground speed (cm/s) and walk cycles in one loop. Overridden by a clips.json beside the clips: {"walk": {"speed": 150, "cycles": 1}}
CLIP_SPEED = {'walk': (150, 1), 'run': (390, 1), 'sprint': (600, 1), 'crouch_walk': (150, 1), 'swim': (0, 1), 'crawl': (0, 1)}
LOOPS = re.compile(r'^(hotwire|idle|walk|run|sprint|crouch|swim|ladder|cover|drive|sit|crawl|down|aim|fall|ride|revive|cuffed|hands_up|dance|sleep|talk|smoke|write|sax|cower|held)')


def log(text):
    unreal.log('characters: ' + text)


def warn(text):
    unreal.log_warning('characters: ' + text)


def source_root():
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'SourceArt')


def set_props(target, **values):
    """Sets what exists in this engine version and says what does not."""
    for name, value in values.items():
        try:
            target.set_editor_property(name, value)
        except Exception as error:  # noqa: BLE001
            warn('%s has no %s (%s)' % (target.get_class().get_name() if hasattr(target, 'get_class') else type(target).__name__, name, error))


def get_or_create(name, folder, cls, factory):
    path = folder + '/' + name
    if LIB.does_asset_exist(path):
        return LIB.load_asset(path)
    return TOOLS.create_asset(name, folder, cls, factory)


# ---------------------------------------------------------------- import

def pipeline(skeleton, only_animation, physics, one=False):
    pipe = unreal.InterchangeGenericAssetsPipeline()
    pipe.set_editor_property('reimport_strategy', unreal.ReimportStrategyFlags.APPLY_NO_PROPERTIES)
    common = pipe.get_editor_property('common_skeletal_meshes_and_animations_properties')
    if skeleton:
        set_props(common, skeleton=skeleton)
    set_props(common, import_only_animations=only_animation)
    mesh = pipe.get_editor_property('mesh_pipeline')
    keep_apart = {}
    for name, kind in (('skeletal', 'InterchangeCombineSkeletalMeshesBehavior'), ('static', 'InterchangeCombineStaticMeshesBehavior')):
        join = one and name == 'skeletal'
        behaviour = getattr(getattr(unreal, kind, None), 'BY_SKELETON' if join else 'DO_NOT_COMBINE', None)
        keep_apart['combine_%s_meshes%s' % (name, '_behavior' if behaviour is not None else '')] = join if behaviour is None else behaviour
    set_props(mesh, **keep_apart, import_skeletal_meshes=not only_animation, create_physics_asset=physics, import_morph_targets=True)
    # The eyes of the townspeople are 768 pixels wide, and the importer leaves out what is not a power of two. square_up() stretches them.
    set_props(pipe.get_editor_property('material_pipeline').get_editor_property('texture_pipeline'), allow_non_power_of_two=True)
    animation = pipe.get_editor_property('animation_pipeline')
    set_props(animation, import_animations=True)
    return pipe


ONE = ' one mesh'  # at the end of the stamp; raise it to 'one mesh 2' to import townspeople again


def ready_levels(path):
    """The lighter versions that the artists have made of a person: SourceArt/characters_lod/<id>/ and SourceArt/cast_lod/<id>/, lod1.glb and lod2.glb, and lod3.glb if there is one.
    [] when there are none: then the engine makes them. The layout stands at the top of docs/ASSETS.md."""
    area = os.path.basename(os.path.dirname(os.path.dirname(path)))
    if os.path.basename(path) != 'body.glb' or area not in ('characters', 'cast'):
        return []
    found = [os.path.join(source_root(), area + '_lod', os.path.basename(os.path.dirname(path)), 'lod%d.glb' % level) for level in (1, 2, 3)]
    there = [file for file in found if os.path.exists(file)]
    return there if len(there) >= 2 and there == found[:len(there)] else []


def is_cast(path):
    return os.path.basename(os.path.dirname(os.path.dirname(path))) == 'cast'


# Townspeople are one skinned mesh each, with two lighter levels: a dozen meshes a person were the largest single cost outdoors. The ten players keep
# their pieces. False brings the pieces back at the next run.
ONE_MESH = True


def is_one(path):
    return ONE_MESH and not is_cast(path) and bool(ready_levels(path))


def stamp_of(path, dated=False):
    """What was imported. dated: as it was written down before 31 December 2026, with the date of the file."""
    files = [path] + ready_levels(path)
    which = max(map(os.path.getmtime, files)) if dated else ' '.join(map(keep.content, files))
    return '%s v%d' % (which, people_glb.VERSION if path.lower().endswith('.glb') and os.sep + 'anim' + os.sep not in path else 0) + (ONE if is_one(path) else '')


def is_done(folder, path):
    """Has exactly this file been imported here? An old note with the same date counts, and is written anew."""
    marker, now = folder + '|' + os.path.basename(path), stamp_of(path)
    if STAMPS.get(marker) and STAMPS[marker] != now and STAMPS[marker] == stamp_of(path, True):
        STAMPS[marker] = now
    return STAMPS.get(marker) == now


def note(key, value):
    """Written down when everything that waits is on the disk, and not before: whoever is done stays done when something stops, and nobody else counts as done."""
    keep.after(lambda: STAMPS.__setitem__(key, value))


def prepared(path, folder, cast):
    """The file with thinner hair for a distance beside the full one. See people_glb.py."""
    place = os.path.join(os.path.dirname(stamp_file()), 'BCPeople', os.path.basename(folder))
    os.makedirs(place, exist_ok=True)
    target = os.path.join(place, os.path.basename(path))
    try:
        text, problems = people_glb.prepare(path, target, cast, ready_levels(path))
        log('%s: %s' % (os.path.basename(folder), text))
        for problem in problems:
            warn('%s WILL LOOK BALD AT A DISTANCE: %s' % (os.path.basename(folder), problem))
        return target
    except Exception as error:  # noqa: BLE001
        warn('%s is imported as it is (%s)' % (path, error))
        return path


def import_file(path, folder, skeleton=None, only_animation=False, cast=False):
    """True when it was imported now."""
    stamp = stamp_of(path)
    marker = folder + '|' + os.path.basename(path)
    if is_done(folder, path) and LIB.does_directory_exist(folder):
        return False
    if is_one(path):
        if import_one(path, folder, skeleton):
            keep.later_folder(folder)
            note(marker, stamp)
            return True
        warn('could not import ' + path)
        return False
    if not only_animation:
        with keep.timed('preparing the file'):
            path = prepared(path, folder, cast)
    # Clips have no pictures, and a hat comes after the body. A person of one file has its own name: default.glb.
    name = os.path.splitext(os.path.basename(path))[0].lower()
    bring = import_whole if not only_animation and ('body' in name or name == os.path.basename(folder)) else run_import
    if bring(path, folder, pipeline(skeleton, only_animation, not only_animation and os.path.basename(folder) == 'default')):
        keep.later_folder(folder)
        note(marker, stamp)
        return True
    warn('could not import ' + path)
    return False


def run_import(path, folder, pipe):
    with keep.timed('Unreal reads the file'):
        return _run_import(path, folder, pipe)


def _run_import(path, folder, pipe):
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    data = unreal.InterchangeManager.create_source_data(path)
    parameters = unreal.ImportAssetParameters()
    parameters.set_editor_property('is_automated', True)
    parameters.set_editor_property('replace_existing', True)
    try:
        parameters.set_editor_property('override_pipelines', [unreal.SoftObjectPath(pipe.get_path_name())])
    except Exception as error:  # noqa: BLE001
        warn('using the default import settings (%s)' % error)
    return bool(manager.import_asset(folder, data, parameters))


def square_up(folder):
    """Pictures of an odd size get no smaller versions and would flicker at a distance, so the engine stretches them to the next good size."""
    for texture in assets_in(folder, unreal.Texture2D):
        size = (texture.blueprint_get_size_x(), texture.blueprint_get_size_y())
        if any(side & (side - 1) for side in size) and prop_of(texture, 'power_of_two_mode') == unreal.TexturePowerOfTwoSetting.NONE:
            set_props(texture, power_of_two_mode=unreal.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
            keep.later(texture)


def prop_of(target, name):
    try:
        return target.get_editor_property(name)
    except Exception:  # noqa: BLE001
        return None


# Folders of people whose materials and pictures are from the same file and stay: only the mesh is made anew.
DRESSED = set()


def import_one(path, folder, skeleton):
    """One mesh for the whole person. Whoever was imported in pieces before keeps materials and pictures, which take most of the time."""
    start = time.time()
    place = os.path.join(os.path.dirname(stamp_file()), 'BCPeople', os.path.basename(folder))
    os.makedirs(place, exist_ok=True)
    target, one = os.path.join(place, os.path.basename(path)), folder + '/One'
    ok = False
    if folder in DRESSED:
        slots = people_glb.joined(path, target, pictures=False)
        ok = run_import(target, one, pipeline(skeleton, False, False, True)) and take_materials(folder, one)
        if not ok:
            warn('%s: the old materials do not fit, everything is imported again' % os.path.basename(folder))
            LIB.delete_directory(one)
    if not ok:
        slots = people_glb.joined(path, target)
        ok = import_whole(target, folder, pipeline(skeleton, False, False, True), True)
        square_up(folder)
    if ok:
        count = len(assets_in(folder, unreal.SkeletalMesh))
        (log if count == 1 else warn)('%s: %d skinned mesh%s, %d slots, %.0f s' % (os.path.basename(folder), count, '' if count == 1 else 'es INSTEAD OF ONE', slots, time.time() - start))
    return ok


def take_materials(folder, one):
    """Gives the one mesh the materials that its person already has. False when one is missing."""
    meshes = assets_in(one, unreal.SkeletalMesh)
    if len(meshes) != 1:
        return False
    there = {}
    for path in LIB.list_assets(folder, recursive=True, include_folder=False):
        if not str(path).startswith(one + '/') and class_of(path) in ('Material', 'MaterialInstanceConstant'):
            there[str(path).rsplit('.', 1)[-1].lower()] = path
    slots = list(meshes[0].get_editor_property('materials'))
    if not slots:
        return False
    left = []
    for slot in slots:
        source = slot.get_editor_property('material_interface')
        names = [re.sub(r'\W', '_', name.lower()) for name in (str(slot.get_editor_property('material_slot_name')), source.get_name() if source else '')]
        if any(name.startswith(people_glb.PLAIN) for name in names):
            continue
        known = next((there[key] for name in names for key in ('mi_' + name, name) if key in there), None)
        if not known:
            return False
        slot.set_editor_property('material_interface', LIB.load_asset(known))
        if source:
            left.append(source.get_path_name())
    meshes[0].set_editor_property('materials', slots)
    keep.later(meshes[0])
    for path in left:
        LIB.delete_asset(path)
    return True


STAMPS = {}

# Numbers of M_BC_Skin that belong to one face: shaved jaw, age, lipstick.
FACES = {'clyde': {'Beard': 0.6}, 'floyd': {'Beard': 0.6}, 'ma_barker': {'Age': 0.9}, 'blanche': {'LipCalm': 0.0}}


def contents(path):
    """What a file brings: how many skinned meshes, how many pictures. Only its table is read."""
    try:
        with open(path, 'rb') as handle:
            head = handle.read(20)
            table = json.loads(handle.read(int.from_bytes(head[12:16], 'little')))
        return sum('mesh' in node and 'skin' in node for node in table.get('nodes', [])), len(table.get('images', []))
    except (OSError, ValueError) as error:
        warn('%s cannot be read (%s)' % (path, error))
        return 1, 0


def has_body(folder, path, one):
    """Has all of this file arrived? False when the folder is missing, holds only what is left after its models were deleted, or only the first mesh without
    head, clothes and pictures. one: its meshes were joined. The pictures of hats do not count, hats are files of their own."""
    found = [(class_of(asset), str(asset).rsplit('/', 1)[-1]) for asset in LIB.list_assets(folder, recursive=True, include_folder=False)] if LIB.does_directory_exist(folder) else []
    kinds = [kind for kind, _ in found]
    # Where the registry does not say what something is, nobody is made again for that.
    if '' in kinds:
        return True
    meshes, pictures = contents(path)
    if kinds.count('SkeletalMesh') < (1 if one or meshes < 2 else 2):
        return False
    return not pictures or any(kind == 'Texture2D' and not name.startswith('hat_') for kind, name in found)


def import_whole(path, folder, pipe, one=False):
    """The first import of an editor that has just deleted the old files of a person makes one mesh and ends without an error (5.8.2, 31 December 2026:
    of Bonnie only the hat was seen in the street). The second is whole, once that mesh is deleted."""
    ok = run_import(path, folder, pipe)
    if ok and not has_body(folder, path, one):
        warn('%s: only a part came in, importing once more' % os.path.basename(folder))
        # What came in goes first: over it Unreal only makes that one mesh anew.
        for part in LIB.list_assets(folder, recursive=True, include_folder=False):
            if class_of(part) != 'Skeleton':
                LIB.delete_asset(part)
        ok = run_import(path, folder, pipe) and has_body(folder, path, one)
    return ok


def forget_old(files, folder):
    """A model that is imported over an older one of the same name keeps the old textures. So when a file has changed, everything made from
    that person's files goes first. The skeleton stays: all others and all clips hang on it."""
    markers = {folder + '|' + os.path.basename(path): stamp_of(path) for path in files}
    if not LIB.does_directory_exist(folder) or all(is_done(folder, path) for path in files):
        return
    # The same files as before, only in pieces: materials and pictures can stay.
    # Not without a picture for the eyes: an older version of this script lost it.
    pieces = any('/eye' in str(path) and '_base' in str(path) for path in LIB.list_assets(folder)) and all(is_one(path) for path in files) and all(STAMPS.get(folder + '|' + os.path.basename(path)) in (stamp_of(path)[:-len(ONE)], stamp_of(path, True)[:-len(ONE)]) for path in files)
    if pieces:
        DRESSED.add(folder)
    for marker in markers:
        STAMPS.pop(marker, None)
    # On the disk before anything is deleted: when the editor ended in between, 'default' and 'buck' counted as done without a body (31 December 2026).
    save_stamps()
    for path in LIB.list_assets(folder, recursive=True, include_folder=False):
        if pieces and class_of(path) not in ('SkeletalMesh', 'PhysicsAsset'):
            continue
        if class_of(path) != 'Skeleton' and not isinstance(LIB.load_asset(path), unreal.Skeleton) and not LIB.delete_asset(path):
            warn('could not delete the old ' + str(path))


def stamp_file():
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'bc_characters.json')


def load_stamps():
    STAMPS.clear()
    try:
        with open(stamp_file()) as handle:
            STAMPS.update(json.load(handle))
    except (OSError, ValueError):
        pass


def save_stamps():
    keep.write_json(stamp_file(), STAMPS)
    keep.remember_files()


def class_of(path):
    """Name of the class without loading the asset: a folder of 4K pictures takes minutes. Empty when the registry does not say."""
    try:
        return str(LIB.find_asset_data(path).get_editor_property('asset_class_path').get_editor_property('asset_name'))
    except Exception:  # noqa: BLE001
        return ''


def assets_in(folder, cls):
    found = []
    if LIB.does_directory_exist(folder):
        for path in LIB.list_assets(folder, recursive=True, include_folder=False):
            kind = class_of(path)
            if kind and kind not in ('None', cls.__name__):
                continue
            asset = LIB.load_asset(path)
            if isinstance(asset, cls):
                found.append(asset)
    return found


def people(area):
    """id -> list of glb files."""
    result = {}
    root = os.path.join(source_root(), area)
    if not os.path.isdir(root):
        return result
    for entry in sorted(os.listdir(root)):
        full = os.path.join(root, entry)
        if entry.lower().endswith('.glb'):
            result[os.path.splitext(entry)[0].lower()] = [full]
        elif os.path.isdir(full) and entry != 'anim':
            files = [os.path.join(full, name) for name in sorted(os.listdir(full)) if name.lower().endswith('.glb')]
            if files:
                # The body brings the skeleton, so it goes first.
                files.sort(key=lambda name: (0 if 'body' in os.path.basename(name).lower() else 1, name))
                result[entry.lower()] = files
    return result


# ---------------------------------------------------------------- materials

class Graph:
    """Small helper for building a material."""

    def __init__(self, material):
        self.material = material
        self.y = -600

    def node(self, cls, x=-900, **values):
        self.y += 130
        made = MEL.create_material_expression(self.material, cls, x, self.y)
        set_props(made, **values)
        return made

    def wire(self, source, target, pin, output=''):
        if not MEL.connect_material_expressions(source, output, target, pin):
            warn('%s: could not connect %s.%s' % (self.material.get_name(), target.get_name(), pin))
        return target

    def scalar(self, name, index=None, value=0.0):
        made = self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)
        if index is not None:
            set_props(made, use_custom_primitive_data=True, primitive_data_index=index)
        return made

    def math(self, cls, a, b, x=-600, outputs=('', '')):
        made = self.node(cls, x)
        self.wire(a, made, 'A', outputs[0])
        self.wire(b, made, 'B', outputs[1])
        return made

    def lerp(self, a, b, alpha, x=-300, outputs=('', '', '')):
        made = self.math(unreal.MaterialExpressionLinearInterpolate, a, b, x, outputs[:2])
        return self.wire(alpha, made, 'Alpha', outputs[2])


def linear_white():
    """WhiteSquareTexture is a colour texture, which the linear sampler of ORM refuses."""
    path = ROOT + '/Materials/T_White_Linear_BC'
    if not LIB.does_asset_exist(path):
        LIB.duplicate_asset('/Engine/EngineResources/WhiteSquareTexture', path)
        texture = LIB.load_asset(path)
        set_props(texture, srgb=False)
        keep.later(texture)
    return LIB.load_asset(path)


def build_master(name, kind):
    """kind: skin, cloth or hair. Custom primitive data as in BCAppearanceComponent.h: 0 dirt, 1 blood, 2 wet, 3 pallor, 4..15 wounds."""
    material = get_or_create(name, ROOT + '/Materials', unreal.Material, unreal.MaterialFactoryNew())
    emptying.material(material)
    set_props(material, used_with_skeletal_mesh=True, used_with_morph_targets=True, used_with_clothing=True, two_sided=kind != 'skin')
    g = Graph(material)
    # By object path: the asset registry of a commandlet does not know the engine's own content.
    white = unreal.load_object(None, '/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture')
    flat = unreal.load_object(None, '/Engine/EngineMaterials/DefaultNormal.DefaultNormal')

    base = g.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name='BaseColor', texture=white)
    normal = g.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name='Normal', texture=flat, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = g.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name='ORM', texture=linear_white(), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    tint = g.node(unreal.MaterialExpressionVectorParameter, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    colour = g.math(unreal.MaterialExpressionMultiply, base, tint, outputs=('RGB', ''))

    dirt, blood, wet, pallor = (g.scalar(*row) for row in (('Dirt', 0, 0.04), ('Blood', 1), ('Wet', 2), ('Pallor', 3)))

    # Uneven in the space of the resting body, so that it stays on the cloth when the person moves.
    # Known per vertex only, so an interpolator carries it to the pixels.
    resting = g.node(unreal.MaterialExpressionPreSkinnedPosition)
    place = g.node(unreal.MaterialExpressionVertexInterpolator)
    g.wire(resting, place, '')
    noise = g.node(unreal.MaterialExpressionNoise, scale=0.07, levels=4, output_min=0.0, output_max=1.0)
    g.wire(place, noise, 'World Position')

    if kind == 'skin':
        pale = g.node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.78, 0.86, 0.88, 1))
        colour = g.lerp(colour, g.math(unreal.MaterialExpressionMultiply, colour, pale), pallor)
    dust = g.node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.19, 0.125, 0.075, 1))
    share = g.math(unreal.MaterialExpressionMultiply, dirt, noise)
    if kind == 'cloth':  # at full strength it looks like mould on dark cloth
        share = g.math(unreal.MaterialExpressionMultiply, share, g.node(unreal.MaterialExpressionConstant, r=0.2))
    colour = g.lerp(colour, dust, share)

    # Wounds: a dark wet middle inside a stain that the noise frays
    stain = None
    for index in range(3):
        spot = g.node(unreal.MaterialExpressionVectorParameter, parameter_name='Wound%d' % index, default_value=unreal.LinearColor(0, 0, 0, 0))
        set_props(spot, use_custom_primitive_data=True, primitive_data_index=4 + index * 4)
        far = g.node(unreal.MaterialExpressionDistance)
        g.wire(place, far, 'A')
        g.wire(spot, far, 'B')
        reach = g.math(unreal.MaterialExpressionMultiply, spot, g.math(unreal.MaterialExpressionAdd, noise, g.node(unreal.MaterialExpressionConstant, r=0.5)), outputs=('A', ''))
        edge = g.math(unreal.MaterialExpressionSubtract, reach, far)
        soft = g.node(unreal.MaterialExpressionSaturate)
        g.wire(g.math(unreal.MaterialExpressionMultiply, edge, g.node(unreal.MaterialExpressionConstant, r=0.7)), soft, '')
        stain = soft if stain is None else g.math(unreal.MaterialExpressionMax, stain, soft)
    stain = g.math(unreal.MaterialExpressionMultiply, stain, g.math(unreal.MaterialExpressionMin, g.math(unreal.MaterialExpressionMultiply, blood, g.node(unreal.MaterialExpressionConstant, r=4.0)), g.node(unreal.MaterialExpressionConstant, r=1.0)))
    red = g.node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(0.085, 0.006, 0.004, 1))
    colour = g.lerp(colour, red, stain)

    # Water darkens cloth and makes everything shine.
    dark = g.math(unreal.MaterialExpressionMultiply, colour, g.node(unreal.MaterialExpressionConstant, r=0.9 if kind == 'skin' else 0.45))
    colour = g.lerp(colour, dark, wet)
    rough = g.lerp(orm, g.node(unreal.MaterialExpressionConstant, r=0.24), wet, outputs=('G', '', ''))
    rough = g.lerp(rough, g.node(unreal.MaterialExpressionConstant, r=0.3), stain)

    prop = unreal.MaterialProperty
    MEL.connect_material_property(colour, '', prop.MP_BASE_COLOR)
    MEL.connect_material_property(normal, 'RGB', prop.MP_NORMAL)
    MEL.connect_material_property(rough, '', prop.MP_ROUGHNESS)
    MEL.connect_material_property(orm, 'R', prop.MP_AMBIENT_OCCLUSION)
    if kind == 'cloth':
        set_props(material, shading_model=unreal.MaterialShadingModel.MSM_CLOTH)
        fuzz = g.math(unreal.MaterialExpressionMultiply, colour, g.node(unreal.MaterialExpressionConstant, r=0.6))
        MEL.connect_material_property(fuzz, '', prop.MP_SUBSURFACE_COLOR)
        if hasattr(prop, 'MP_CUSTOM_DATA0'):  # not offered to Python in 5.8
            MEL.connect_material_property(g.scalar('Fuzz', None, 0.5), '', prop.MP_CUSTOM_DATA0)
    elif kind == 'skin':
        set_props(material, shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
        MEL.connect_material_property(g.scalar('Specular', None, 0.38), '', prop.MP_SPECULAR)
    else:
        set_props(material, blend_mode=unreal.BlendMode.BLEND_MASKED, dithered_lod_transition=True)
        MEL.connect_material_property(base, 'A', prop.MP_OPACITY_MASK)
    MEL.layout_material_expressions(material)
    compiled.material(material)
    keep.later(material)
    return material


class Masters:
    """Our simple masters, each built when it is first needed: only when bc/materials.py could not deliver."""

    def __init__(self):
        self.made = {}

    def __call__(self, kind):
        if kind not in self.made:
            self.made[kind] = build_master('M_Person_' + kind.capitalize(), kind)
        return self.made[kind]


def kind_of(name):
    """skin, eye, hair or cloth. None keeps the imported material: teeth, leather and metal are fine as they are."""
    name = name.lower()
    if any(word in name for word in ('hair', 'brow', 'lash', 'beard', 'moustache', 'stubble')):
        return 'hair'
    if any(word in name for word in ('leather', 'shoe', 'glass', 'metal', 'buckle', 'button', 'jewel', 'teeth', 'tongue', 'gum', 'wet', 'tear')):
        return None
    if any(word in name for word in ('cloth', 'felt', 'wool', 'silk', 'scarf', 'fur', 'kerchief')):
        return 'cloth'
    if 'eye' in name:
        return 'eye'
    if any(word in name for word in ('skin', 'face', 'head', 'body', 'hand')) or re.search(r'(^|_)ears?(_|$)', name):
        return 'skin'
    return 'cloth'


def slot_of(texture_name):
    """BaseColor, Normal, ORM, or None for what has no place. Whole words: 'nelson' is no normal map and 'uniform' no ORM."""
    words = re.split(r'[_\W]+', texture_name.lower())
    if any(word in ('base', 'basecolor', 'color', 'colour', 'albedo', 'diffuse') for word in words):
        return 'BaseColor'
    if any(word in ('normal', 'normals', 'nrm', 'n') for word in words):
        return 'Normal'
    if any(word in ('orm', 'rough', 'roughness', 'metal', 'metallic', 'metallicroughness', 'occlusion', 'ao') for word in words):
        return 'ORM'
    if any(word in ('emissive', 'emission') for word in words):
        return None
    return 'BaseColor'


def colour_of(source):
    """The plain colour of an imported material: BaseColorFactor in the importer's own masters. Brows and lashes may have nothing else."""
    names = [str(name) for name in MEL.get_vector_parameter_names(source)]
    for wanted in ('basecolorfactor', 'basecolor', 'diffusecolor', 'base color'):
        for name in names:
            if name.lower().replace('_', '').startswith(wanted):
                if isinstance(source, unreal.MaterialInstanceConstant):
                    return MEL.get_material_instance_vector_parameter_value(source, name)
                return MEL.get_material_default_vector_parameter_value(source, name)
    return None


def colour_in_file(name, folder):
    """The same from the file that was imported. This engine makes plain materials without parameters, so colour_of finds nothing and the scalp turned white."""
    try:
        with open(os.path.join(os.path.dirname(stamp_file()), 'BCPeople', os.path.basename(folder), 'body.glb'), 'rb') as file:
            head = file.read(20)
            table = json.loads(file.read(int.from_bytes(head[12:16], 'little')))
        for material in table.get('materials', []):
            if re.sub(r'\W', '_', material.get('name', '')) == name and 'baseColorFactor' in material.get('pbrMetallicRoughness', {}):
                return unreal.LinearColor(*material['pbrMetallicRoughness']['baseColorFactor'])
    except (OSError, ValueError):
        pass
    return None


def allow_on_people(source):
    """Teeth, shoes and the clear film over the eye keep the imported material. Without these marks the game shows the grey default material instead."""
    base = source.get_base_material()
    if not base:
        return
    if not base.get_path_name().startswith('/Game/'):
        # Materials of the engine cannot be changed here, and the app cannot mend a missing mark while it runs.
        missing = [mark for mark in ('used_with_skeletal_mesh', 'used_with_morph_targets') if not base.get_editor_property(mark)]
        if missing:
            warn('%s hangs on %s, which lacks %s: GREY IN THE APP' % (source.get_name(), base.get_path_name(), ', '.join(missing)))
        return
    wanted = [mark for mark in ('used_with_skeletal_mesh', 'used_with_morph_targets', 'used_with_nanite') if not base.get_editor_property(mark)]
    if wanted:
        set_props(base, **{mark: True for mark in wanted})
        MEL.recompile_material(base)
        keep.later(base)


def instance_for(source, folder, masters, who):
    """Our own material with the textures of the imported one. None keeps the imported material: eyes, leather and metal are fine as they are."""
    kind = kind_of(source.get_name())
    if not kind or source.get_path_name().startswith(ROOT + '/Materials'):
        return None
    name = 'MI_' + source.get_name()
    if name.startswith('MI_MI_'):
        return source
    # Needs a renderer: with -nullrhi the list is empty, so commandlets need -AllowCommandletRendering.
    textures = {}
    for texture in MEL.get_used_textures(source):
        if not texture.get_path_name().startswith('/Game/') or texture.get_name().startswith(('T_White', 'T_Generic')):
            continue  # the importer's own blanks
        slot = slot_of(texture.get_name())
        if slot:
            textures[slot] = texture
    colour = colour_of(source) or (None if textures else colour_in_file(source.get_name(), folder))
    made = living(kind, folder + '/' + name, textures, colour, source.get_name(), who)
    if made or kind == 'eye':
        return made
    made = get_or_create(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(made, masters(kind))
    for slot, texture in textures.items():
        MEL.set_material_instance_texture_parameter_value(made, slot, texture)
    if colour:
        MEL.set_material_instance_vector_parameter_value(made, 'Tint', colour)
    MEL.update_material_instance(made)
    keep.later(made)
    return made


def living(kind, path, textures, colour, name, who):
    """Skin, eyes, hair and clothes with the materials of bc/materials.py. None when those are not there: the simple masters then stand in, and eyes
    stay as imported. who: the person's id and files, and whether the cast workshop made them."""
    if kind == 'eye' and 'BaseColor' not in textures:
        return None  # an eye without a painted iris
    try:
        from bc import materials as mat
        own = FACES.get(who['id'], {}) if kind == 'skin' else {}
        return mat.person(kind, path, dict(textures), colour=colour, files=who['files'], cast=who['cast'], name=name, **own)
    except Exception as error:  # noqa: BLE001
        warn('%s: no %s material from bc/materials.py (%s)' % (path, kind, error))
        return None


def dress(mesh, folder, masters, who):
    """The slots of the mesh with our own materials in them. The mesh itself gets them in wear(), once: every change of it makes the engine build it again, seconds for each person."""
    materials = list(mesh.get_editor_property('materials'))
    for slot in materials:
        source = slot.get_editor_property('material_interface')
        made = instance_for(source, folder, masters, who) if source else None
        if source and not made:
            allow_on_people(source)
        if made and made != source:
            slot.set_editor_property('material_interface', made)
    return materials


def plain_slot(name):
    """The name of a slot without the number that Blender or an import has put behind it: skin_head.001."""
    return re.sub(r'([._]\d{3})+$', '', str(name).lower())


def new_slots(mesh, files, materials):
    """Slots that only the lighter files have, such as cloth_shell, the closed hair for a distance: nobody has made a material for them, and they would be grey."""
    known = {plain_slot(slot.get_editor_property('material_slot_name')) for slot in materials}
    out, folder = [], mesh.get_path_name().rsplit('/', 1)[0]
    for slot in mesh.get_editor_property('materials'):
        name = plain_slot(slot.get_editor_property('material_slot_name'))
        if name in known:
            continue
        colour = next((found for found in (people_glb.colour_named(file, name) for file in files) if found), None)
        kind = kind_of(name)
        made = living(kind, folder + '/MI_' + re.sub(r'\W', '_', name), {}, unreal.LinearColor(*colour), name, {'id': '', 'files': (), 'cast': True}) if colour and kind in ('cloth', 'hair') else None
        if not made:
            # A wrong colour far away is better than grey.
            warn('%s: the lighter versions have a material %s that nobody knows' % (mesh.get_name(), name))
            made = materials[0].get_editor_property('material_interface') if materials else None
        slot.set_editor_property('material_interface', made)
        out.append(slot)
        known.add(name)
    return out


def wear(mesh, materials):
    """By the names of the slots, whatever an import has done to them since. Not touched when everything is there already."""
    ours = {}
    for slot in materials:
        ours.setdefault(plain_slot(slot.get_editor_property('material_slot_name')), slot.get_editor_property('material_interface'))
    ours.update({str(slot.get_editor_property('material_slot_name')): slot.get_editor_property('material_interface') for slot in materials})
    slots, changed = list(mesh.get_editor_property('materials')), False
    for slot in slots:
        kept = ours.get(str(slot.get_editor_property('material_slot_name'))) or ours.get(plain_slot(slot.get_editor_property('material_slot_name')))
        if kept and kept != slot.get_editor_property('material_interface'):
            slot.set_editor_property('material_interface', kept)
            changed = True
    if changed:
        mesh.set_editor_property('materials', slots)
    keep.later(mesh)


def ready_hat(mesh):
    """Hats are small and move with a head. Nanite, which the importer switches on, shows its coarse stand-in where it cannot draw them: brims with corners, or the grey default material."""
    try:
        settings = mesh.get_editor_property('nanite_settings')
        if settings.get_editor_property('enabled'):
            settings.set_editor_property('enabled', False)
            mesh.set_editor_property('nanite_settings', settings)
            keep.later(mesh)  # at once, whatever becomes of the lighter versions
        editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) if hasattr(unreal, 'StaticMeshEditorSubsystem') else None
        if editor and editor.get_lod_count(mesh) < 2:
            # Whole within arm's length to a few metres, then lighter; the shares are of the triangles.
            steps = [unreal.StaticMeshReductionSettings(percent_triangles=share, screen_size=size) for share, size in ((1., 1.), (.35, .16), (.1, .05))]
            editor.set_lods(mesh, unreal.StaticMeshReductionOptions(auto_compute_lod_screen_size=False, reduction_settings=steps))
        keep.later(mesh)
    except Exception as error:  # noqa: BLE001  a hat with corners is still a hat
        warn('%s stays as imported (%s)' % (mesh.get_name(), error))


# What a townsperson of one mesh is called here, whatever name the importer gave.
PERSON = 'person'
# Their two levels, for the whole height: from about 4 m and from about 17 m at 90 degrees; a third, if there is one, from about 36 m.
PERSON_SCREEN = [0.45, 0.11, 0.05]
# Screen sizes (1 = as tall as the picture) from which levels 1, 2 and 3 are shown: about 2.4, 5 and 13 m. The engine's own steps make 50, 25 and 12 percent.
# The body decides for all pieces of a person (they follow its pose), so every piece needs the same number of levels.
SCREEN = [0.75, 0.35, 0.14]


def steps_of(mesh, name):
    """What the engine's own steps would spoil: None for no lighter versions at all, [] for the engine's own, else the share of the level before."""
    if name.startswith(('hair', 'facehair')):
        return None  # thinned by people_glb.py; the reduction removes thin things first
    if name == PERSON:
        return [0.6, 0.5, 0.4]  # gently: the hair is in it, and the reduction removes thin things first
    names = [str(slot.get_editor_property('material_slot_name')).lower() for slot in mesh.get_editor_property('materials')]
    if any(word in slot for slot in names for word in ('brow', 'lash')):
        return [1.0, 1.0, 0.15]  # townspeople: brows and lashes are still part of the head
    if re.search(r'(^|_)(hat|cap|fedora|cloche|beret|boater)(_|$)', name):
        return [1.0, 0.6, 0.4]  # round brims
    if name.startswith('head'):
        return [0.5, 0.5, 0.4]  # with the shapes of the face
    return []


# The ten with only two levels of their own: about 3 and 10 m. With three, as assets-src/cast/levels.py makes them, SCREEN.
CAST_SCREEN = [0.6, 0.18, 0.1]


# Whose levels the engine has refused, townspeople (True) or pieces of the ten (False): then nobody tries another two thousand times.
REFUSED = set()


def squares_of(level):
    """The colours of the full person that belongs to a lighter level."""
    who = os.path.basename(os.path.dirname(level))
    return people_glb.plain_names(people_glb.Glb(os.path.join(source_root(), 'characters', who, 'body.glb')))


def import_levels(editor, mesh, name, files, materials):
    """Takes the ready-made levels of one part. False when that did not work, and the mesh is as it was."""
    ok, sizes = True, []
    for level, source in enumerate(files, 1):
        who = os.path.basename(os.path.dirname(source))
        part = os.path.join(os.path.dirname(stamp_file()), 'BCPeople', 'lod%d.glb' % level)
        os.makedirs(os.path.dirname(part), exist_ok=True)
        if name == PERSON:
            people_glb.joined(source, part, squares_of(source))  # the same slots as the full person
        else:
            size = people_glb.level_part(source, name, os.path.join(os.path.dirname(stamp_file()), 'BCPeople', who, 'body.glb'), part)
            ok = ok and size is not None
            sizes.append(size)
        if ok and editor.import_lod(mesh, level, part) != level:
            ok = False
            REFUSED.add(name == PERSON)  # the engine, and not something in this one file
    vertices = [editor.get_num_verts(mesh, level) for level in range(editor.get_lod_count(mesh))]
    # A small piece that is the same at two distances is no fault; a whole person that does not get lighter is one.
    ok = ok and len(vertices) == len(files) + 1 and (name != PERSON or vertices[1] < vertices[0]) and vertices == sorted(vertices, reverse=True)
    if name != PERSON:
        log('%s: own levels, triangles %s' % (mesh.get_name(), ' '.join('gone' if size == 0 else str(size) for size in sizes)))
    # The files have no pictures: only now each slot gets its material.
    wear(mesh, materials if name == PERSON else [*materials, *new_slots(mesh, files, materials)])
    if ok:
        unreal.BCCharacterTools.set_lod_steps(mesh, [], (PERSON_SCREEN if name == PERSON else SCREEN if len(files) > 2 else CAST_SCREEN)[:len(files)], False)
    return ok


def thin_out(mesh, name, files, materials):
    """Lighter versions for people farther away: the ready-made ones when there are any, else one pass of the reducer for most, two for heads and hats."""
    editor = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem) if hasattr(unreal, 'SkeletalMeshEditorSubsystem') else None
    if name.startswith('hairlevel') or name.startswith('hair') and not all(people_glb.has_piece(file, name) for file in files):
        # The lighter hair is a mesh of its own, and the game changes from one to the other with the level of the body.
        files = ()
    if not editor or editor.get_lod_count(mesh) > 1:
        wear(mesh, materials)
        return
    if files and (name == PERSON) not in REFUSED:
        try:
            if import_levels(editor, mesh, name, files, materials):
                keep.later(mesh)
                return
            warn('%s: the ready-made levels were not taken' % mesh.get_name())
        except Exception as error:  # noqa: BLE001
            warn('%s: the ready-made levels cannot be imported (%s)' % (mesh.get_name(), error))
        if (name == PERSON) in REFUSED:
            warn('from here on the engine makes the lighter versions of %s itself' % ('townspeople' if name == PERSON else 'the ten'))
        if editor.get_lod_count(mesh) > 1:
            editor.remove_lods(mesh, list(range(1, editor.get_lod_count(mesh))))
    wear(mesh, materials)
    steps = steps_of(mesh, name)
    if steps is None:
        return
    try:
        if not editor.regenerate_lod(mesh, 4):
            warn('no lighter versions for ' + mesh.get_name())
            return
        # The steps lie in LODInfo, which Python does not offer.
        if unreal.BCCharacterTools.set_lod_steps(mesh, steps, SCREEN, name == PERSON or name.startswith('head')) and steps:
            editor.regenerate_lod(mesh, 4, True)
        log('%s: %s vertices' % (mesh.get_name(), ' '.join(str(editor.get_num_verts(mesh, level)) for level in range(editor.get_lod_count(mesh)))))
    except Exception as error:  # noqa: BLE001  the engine's own steps stay
        warn('levels of detail of %s keep the default steps (%s)' % (mesh.get_name(), error))
    keep.later(mesh)


def part_name(mesh, person):
    """hair, head, outfit_default_jacket... without what the importer or the artist put in front."""
    name = re.sub(r'^sk_', '', mesh.get_name().lower())
    return name[len(person) + 1:] if name.startswith(person + '_') else name


# ---------------------------------------------------------------- clips

def clip_name(asset_name, known):
    """body_walk_l, Anim_walk_l or walk_l_Anim all become walk_l."""
    name = asset_name.lower()
    name = re.sub(r'^(anim|as|a)_', '', name)
    name = re.sub(r'_(anim|animation|sequence)$', '', name)
    for prefix in known:
        if name.startswith(prefix + '_'):
            name = name[len(prefix) + 1:]
    # Some importers put the name of the file, of the skeleton or of the marker mesh in front.
    while re.match(r'^(armature|rig_marker|rig|skeleton|people|person|body)_', name):
        name = re.sub(r'^(armature|rig_marker|rig|skeleton|people|person|body)_', '', name)
    # file_clip, both the same: enter_car_l_enter_car_l
    half = len(name) // 2
    return name[:half] if len(name) % 2 == 1 and name[half] == '_' and name[:half] == name[half + 1:] else name


# What the C++ looks for by name around cars. Everything else is optional as well; these are only worth a word in the log.
EXPECTED = ['idle', 'walk', 'run', 'sprint', 'drive', 'drive_high', 'sit', 'sit_car', 'hotwire', 'enter_car_l', 'enter_car_r', 'exit_car_l', 'exit_car_r']


def build_anim_set(name, folder, sequences, known, speeds, loops):
    asset = get_or_create(name, ROOT, unreal.BCAnimSet, data_factory(unreal.BCAnimSet))
    clips = {}
    for sequence in sequences:
        clip = clip_name(sequence.get_name(), known)
        base = re.sub(r'_(b|l|r|f)$', '', clip)
        speed, cycles = speeds.get(clip) or speeds.get(base) or CLIP_SPEED.get(base, (0, 1))
        entry = unreal.BCClip()
        entry.set_editor_property('animation', sequence)
        entry.set_editor_property('speed', float(speed))
        entry.set_editor_property('cycles', int(cycles))
        clips[clip] = entry
        # The first bone is the hips. Root motion or a locked root would take the way of the body out of a clip, so no clip has them; those into
        # a car and out of it carry the body with the hips (FBCLocomotionNode::PlaceHips).
        set_props(sequence, enable_root_motion=False, force_root_lock=False, loop=loops.get(clip, bool(LOOPS.match(clip))))
        keep.later(sequence)
    asset.set_editor_property('clips', clips)
    missing = [clip for clip in EXPECTED if clip not in clips]
    if missing:
        warn('no clips for %s: the computed poses stand in' % ', '.join(missing))
    for prop, database in (('standing_database', 'PSD_Standing'), ('crouched_database', 'PSD_Crouched')):
        path = ROOT + '/MotionMatching/' + database
        if LIB.does_asset_exist(path):
            loaded = LIB.load_asset(path)
            # An empty database would freeze people, so it only counts once it has clips.
            count = loaded.get_num_animation_assets() if hasattr(loaded, 'get_num_animation_assets') else 0
            if count > 0:
                asset.set_editor_property(prop, loaded)
    keep.later(asset)
    log('%s: %d clips' % (name, len(clips)))
    return asset


# Height of the hips of the man for whom the clips are made; every row of clips.json says it too.
CLIP_HIPS = 94.1


def keep_sizes(skeleton, sequences, everybody):
    """Clips move the hips in proportion to each person's own hip height, and leave the length of all other bones alone. The engine compares with a
    mesh, so every clip is told whose size it has: the person with the hips nearest to those of the clips. Needed for the crowd, which no code of
    ours moves; the animation instances notice it and then do not scale a second time."""
    if not skeleton or not unreal.BCCharacterTools.set_retargeting(skeleton):
        warn('the skeleton keeps its settings: people in the crowd will have the bones of the average man')
        return
    keep.later(skeleton)
    try:
        with open(os.path.join(source_root(), 'characters', 'catalog.json'), encoding='utf-8') as handle:
            hips = {row['id']: row['hips'] for row in json.load(handle)['people'] if 'hips' in row}
    except (OSError, ValueError, KeyError):
        hips = {}
    near = sorted((person for person in hips if person in everybody), key=lambda person: abs(hips[person] - CLIP_HIPS))
    for person in near[:1] + ['default']:
        meshes = assets_in(ROOT + '/' + person, unreal.SkeletalMesh)
        mesh = next((mesh for mesh in meshes if len(meshes) == 1 or part_name(mesh, person).startswith('body')), None)
        if mesh:
            break
    else:
        warn('nobody of the size of the clips; their size is taken from the skeleton')
        return
    for sequence in sequences:
        try:
            if sequence.get_retarget_source_asset() != mesh:
                sequence.set_retarget_source_asset(mesh)
                sequence.update_retarget_source_asset_data()
                keep.later(sequence)
        except Exception as error:  # noqa: BLE001
            warn('%s: its size could not be set (%s)' % (sequence.get_name(), error))
            return
    log('clips have the size of %s (%s cm)' % (person, hips.get(person, 'about 94.8')))


def data_factory(cls):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', cls)
    return factory


def read_speeds():
    """clip -> (speed, cycles), and clip -> does it loop, from the clips.json beside the clips."""
    speeds, loops = {}, {}
    for area in ('characters', 'cast', 'people'):
        path = os.path.join(source_root(), area, 'anim', 'clips.json')
        if os.path.exists(path):
            with open(path) as handle:
                for name, row in json.load(handle).items():
                    speeds[name] = (row.get('speed', 0), row.get('cycles', 1))
                    if 'loop' in row:
                        loops[name] = bool(row['loop'])
    return speeds, loops


# ---------------------------------------------------------------- bodies

def height_of(mesh):
    try:
        return mesh.get_bounds().get_editor_property('box_extent').z * 2.0
    except Exception as error:  # noqa: BLE001
        warn('size of %s unknown (%s)' % (mesh.get_name(), error))
        return 0.0


def whole_physics():
    """Of the plain person from default.glb: a body from head to toe on the shared skeleton."""
    for mesh in sorted(assets_in(ROOT + '/default', unreal.SkeletalMesh), key=height_of, reverse=True):
        if height_of(mesh) > 120.0 and mesh.get_editor_property('physics_asset'):
            return mesh.get_editor_property('physics_asset')
    return None


def lend_physics(everybody):
    """Everybody who has not the body for falling of default.glb yet gets it, without being dressed again. How many."""
    physics, lent = whole_physics(), 0
    if not physics:
        return 0
    for person in everybody:
        asset = LIB.load_asset(ROOT + '/DA_Body_' + person) if person != 'default' and LIB.does_asset_exist(ROOT + '/DA_Body_' + person) else None
        body = asset.get_editor_property('body') if asset else None
        if not body:
            continue
        for one, name in ((asset, 'physics'), (body, 'physics_asset')):
            if one.get_editor_property(name) != physics:
                one.set_editor_property(name, physics)
                keep.later(one)
                lent += one is body
    return lent


def build_body(person, folder, anim_set, masters, who):
    skinned = assets_in(folder, unreal.SkeletalMesh)
    if not skinned:
        warn(person + ' has no skinned mesh')
        return None
    one = len(skinned) == 1 and any(map(is_one, who['files']))
    for mesh in skinned:
        materials = dress(mesh, folder, masters, who)
        thin_out(mesh, PERSON if one else part_name(mesh, person), next((levels for levels in map(ready_levels, who['files']) if levels), ()), materials)

    body = head = hair = None
    outfits, masks, hats, levels, always = {}, {}, {}, {}, []
    for mesh in skinned:
        name = PERSON if one else part_name(mesh, person)
        match = re.match(r'(outfit|mask)_([a-z0-9]+)', name)
        if match and match.group(1) == 'outfit':
            outfits.setdefault(match.group(2), []).append(mesh)
        elif match:
            masks[match.group(2)] = mesh
        elif name.startswith('hairlevel'):
            levels[name] = mesh
        elif name.startswith('facehair'):
            always.append(mesh)
        elif name.startswith('hair'):
            hair = mesh
        elif name.startswith('head'):
            head = mesh
        elif body is None or name.startswith('body'):
            body = mesh
    for mesh in assets_in(folder, unreal.StaticMesh):
        match = re.search(r'hat_([a-z0-9]+)', mesh.get_name().lower())
        if match:
            hats[match.group(1)] = mesh
            ready_hat(mesh)
    if body is None:
        warn(person + ' has no body mesh')
        return None

    asset = get_or_create('DA_Body_' + person, ROOT, unreal.BCCharacterBody, data_factory(unreal.BCCharacterBody))
    asset.set_editor_property('body', body)
    asset.set_editor_property('head', head)
    asset.set_editor_property('hair_mesh', hair)
    asset.set_editor_property('hair_levels', [levels[name] for name in sorted(levels)] if hair else [])
    asset.set_editor_property('anim_set', anim_set)
    # Under clothes the body is only what shows: hands, perhaps legs. Falling over, being hit and being seen by the camera go by the whole person.
    physics = body.get_editor_property('physics_asset')
    if person != 'default':
        physics = whole_physics() or physics
    if physics and not unreal.BCCharacterTools.is_whole_person(physics):
        warn('%s has no physics of a whole person and will not fall over' % person)
    if physics:
        asset.set_editor_property('physics', physics)
        if person != 'default' and body.get_editor_property('physics_asset') != physics:
            # Townspeople have no DA_Body in the game, only the mesh.
            body.set_editor_property('physics_asset', physics)
            keep.later(body)
    dressed = {}
    if always and not outfits:
        outfits['default'] = []
    for name, pieces in outfits.items():
        outfit = unreal.BCOutfit()
        outfit.set_editor_property('pieces', pieces + always)
        # Slots of the body called covered_<outfit>_... lie under these clothes.
        slots = [str(slot.get_editor_property('material_slot_name')) for slot in body.get_editor_property('materials')]
        outfit.set_editor_property('hidden_body_slots', [slot for slot in slots if slot.lower().startswith(('covered_all', 'covered_' + name))])
        dressed[name] = outfit
    asset.set_editor_property('outfits', dressed)
    asset.set_editor_property('hats', hats)
    asset.set_editor_property('masks', masks)
    if dressed:
        asset.set_editor_property('default_outfit', sorted(dressed)[0] if 'default' not in dressed else 'default')
    if hats:
        asset.set_editor_property('default_hat', sorted(hats)[0] if 'default' not in hats else 'default')
    grooms = assets_in(folder, unreal.GroomAsset)
    if grooms:
        grooms.sort(key=lambda groom: groom.get_name())
        bindings = {binding.get_editor_property('groom').get_name(): binding for binding in assets_in(folder, unreal.GroomBindingAsset) if binding.get_editor_property('groom')}
        asset.set_editor_property('grooms', grooms)
        asset.set_editor_property('groom_bindings', [bindings.get(groom.get_name()) for groom in grooms])
    keep.later(asset)
    return asset


# So many people are finished together: their pictures are compressed side by side, and then all is written.
GROUP = 6 if keep.MOST > 1 else 1
# So many are made once more at the end of the step. When it is more, something else is wrong, and an hour more would not help.
AGAIN = 12
# Who is in the missions that everybody plays first.
FIRST_MISSIONS = ('gv_opening', 'bk_grapevine', 'st_01_hot_chocolate')


def first():
    """The ten players, one body of each kind for the streets, and everybody who lives or works in Grapevine or has something to say in the first missions."""
    build(first=True)


def is_first(person, cast, words):
    from bc import ai
    return person in cast or person in ai.LOOKS or person == 'default' or person in words


def first_words():
    data = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data')
    words = set()
    with open(os.path.join(data, 'missions.json'), encoding='utf-8') as handle:
        missions = json.load(handle)
    words.update(re.findall(r'"([a-z_]+)"', json.dumps([mission for mission in missions if mission['id'] in FIRST_MISSIONS])))
    # Whoever gives or has something to say in the other jobs of the small game (as in audio.first). Of a job that is shorter there, only that part.
    with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Config', 'DefaultGame.ini'), encoding='utf-8') as handle:
        offers = re.findall(r'^\+Offers=(\w+)', handle.read(), re.M)
    words.update(re.findall(r'"([a-z_]+)"', json.dumps([mission.get('town') or mission for mission in missions if mission['id'] in offers])))
    with open(os.path.join(data, 'residents.json'), encoding='utf-8') as handle:
        words.update(row['id'] for row in json.load(handle) if 'grapevine' in json.dumps([row.get('home'), row.get('work'), row.get('routine')]))
    return words


def build(first=False):
    load_stamps()
    try:
        with keep.together():
            _build(first)
    finally:
        save_stamps()


def _build(first):
    LIB.make_directory(ROOT)
    masters = Masters()

    everybody = {}
    for area in ('characters', 'cast'):  # the cast comes last and wins when both have a name
        everybody.update(people(area))
    if not everybody:
        warn('no people in SourceArt/cast or SourceArt/characters yet; run this again when the models are there')
    cast = people('cast')
    for person in ('bonnie', 'clyde'):
        if person not in cast:
            warn('%s: SourceArt/cast/%s is missing, fetch the branch art-cast. Until then an old light model stands in, with hair like boards' % (person, person))
    whole = everybody
    if first:
        words = first_words()
        everybody = {person: files for person, files in everybody.items() if is_first(person, cast, words)}

    # The skeleton of an earlier run is used again, whoever is imported first this time.
    skeleton = next((found for person in everybody for found in assets_in(ROOT + '/' + person, unreal.Skeleton)), None)
    # Whose files are new, and whose look was made by another version of the scripts. 'default' lends its body for falling to everybody else.
    look = build_inputs.dress_key(build_inputs.reader(os.path.join(source_root(), '..')))
    before = build_inputs.load(os.path.join(source_root(), '..')) or {}
    lost = [person for person, files in everybody.items() if not has_body(ROOT + '/' + person, files[0], is_one(files[0]))]
    for person in lost:
        # The list may say that they are done.
        for path in everybody[person]:
            STAMPS.pop(ROOT + '/' + person + '|' + os.path.basename(path), None)
    fresh = {person for person, files in everybody.items() if person in lost or not all([is_done(ROOT + '/' + person, path) for path in files])}
    same = build_inputs.SAME_LOOK.get(look, ())
    for person in everybody:
        old = STAMPS.get('dressed|' + person)
        # Dressed by an older version that makes people look exactly the same. Or before there were such numbers (then it is a date), by functions that are the same as now.
        if old in same or old and '.' in old and before.get('dress') in (look, *same):
            STAMPS['dressed|' + person] = look
    undressed = {person for person in everybody if person in fresh or STAMPS.get('dressed|' + person) != look or not LIB.does_asset_exist(ROOT + '/DA_Body_' + person)}
    shared = get_or_create('DA_AnimSet', ROOT, unreal.BCAnimSet, data_factory(unreal.BCAnimSet))

    # The first of all brings the skeleton, the second the body for falling. Then the players, the kinds, and the rest.
    from bc import ai
    order = sorted(undressed, key=lambda person: (person not in cast, person not in ai.LOOKS))
    order = [person for person in ([next(iter(everybody))] if everybody and skeleton is None else []) + ['default'] if person in undressed] + order
    # Whoever could not be made by the editor before this one is named at the end, not tried again.
    tried = parts.was_seen()
    order = [person for person in dict.fromkeys(order) if 'person/' + person not in tried]

    def make(person, files, new_file):
        """1 when the person is ready. Nothing of what is written down counts before it is on the disk."""
        nonlocal skeleton
        folder = ROOT + '/' + person
        try:
            if new_file:
                forget_old(files, folder)
                for path in files:
                    import_file(path, folder, skeleton, cast=person in cast)
                if skeleton is None:
                    meshes = assets_in(folder, unreal.SkeletalMesh)
                    if meshes:
                        skeleton = meshes[0].get_editor_property('skeleton')
            STAMPS.pop('dressed|' + person, None)
            with keep.timed('clothes, materials and lighter versions'):
                body = build_body(person, folder, shared, masters, {'id': person, 'files': files, 'cast': person in cast})
            if body:
                note('dressed|' + person, look)
            # Everything the importer made: skeletons, physics assets, textures and untouched materials too. Without them people have no skeleton after a restart.
            keep.later_folder(folder)
            # The list itself goes to the disk in the same moment as what it speaks of: after a break only this one group is made again.
            keep.after(save_stamps)
            return 1 if body else 0
        except Exception as error:  # noqa: BLE001  one person must not cost all the others their bodies
            unreal.log_error('characters: %s: %s' % (person, error))
            return 0

    # Minutes go by the size of the files: one of the ten is as much as four people of the town. Who is only dressed again is little.
    size = lambda path: sum(os.path.getsize(one) for one in [path] + list(ready_levels(path))) / 1e6
    far, made = parts.Progress('People', len(order), [10. + (sum(map(size, everybody[person])) if person in fresh else 0.) for person in order]), 0
    log('%d of %d people are to be made: %d from new files, %d only dressed again' % (len(order), len(everybody), len(fresh), len(set(order) - fresh)))
    keep.spent()
    start = time.time()
    # Without a bar of its own the bar of Unreal stood still for an hour.
    with unreal.ScopedSlowTask(max(len(order), 1), 'People') as bar:
        for number, person in enumerate(order, 1):
            bar.enter_progress_frame(1, far.text() + '. Now: ' + person)
            made += make(person, everybody[person], person in fresh)
            if number % GROUP == 0:
                keep.flush()
                save_stamps()
                with keep.timed('clearing memory'):
                    unreal.SystemLibrary.collect_garbage()
            far.step()
            parts.seen('person/' + person)
            if number < len(order):
                parts.done()
    keep.flush()
    save_stamps()
    if order:
        log('%d people in %.0f s, %.1f s each: %s' % (len(order), time.time() - start, (time.time() - start) / len(order), keep.spent()))

    # Everybody is counted, also who was made by an earlier import. Whoever is not whole is made once more, and named when that does not help.
    def not_whole():
        return [person for person, files in everybody.items() if not has_body(ROOT + '/' + person, files[0], is_one(files[0])) or person == 'default' and not whole_physics()]

    parted = not_whole()
    if 0 < len(parted) <= AGAIN:
        warn('not whole, made once more: ' + ', '.join(parted))
        for person in parted:
            for path in everybody[person]:
                STAMPS.pop(ROOT + '/' + person + '|' + os.path.basename(path), None)
            DRESSED.discard(ROOT + '/' + person)
            made += make(person, everybody[person], True)
            keep.flush()
        parted = not_whole()
    for person in parted:
        # The next import tries again.
        for path in everybody[person]:
            STAMPS.pop(ROOT + '/' + person + '|' + os.path.basename(path), None)
    save_stamps()
    (warn if parted else log)('These people are not whole: %s.' % ', '.join(parted) if parted else 'All %d people are whole.' % len(everybody))

    # Also those who are left for later: an import from before has made them, and they walk in the street too.
    lent = lend_physics(whole)
    if lent:
        keep.flush()
        log('%d people got the body for falling of default.glb' % lent)

    clips, new = ROOT + '/Clips', 0
    todo = []
    for area in ('characters', 'cast', 'people'):  # people: short acts of our own, assets-src/people/acts.py
        folder = os.path.join(source_root(), area, 'anim')
        if skeleton and os.path.isdir(folder):
            todo += [os.path.join(folder, name) for name in sorted(os.listdir(folder)) if name.lower().endswith('.glb')]
    far = keep.Progress('Movements', len(todo))
    for path in todo:
        new += import_file(path, clips, skeleton, True)
        far.step()

    if order or new or not LIB.does_asset_exist(ROOT + '/DA_AnimSet') or not shared.get_editor_property('clips'):
        speeds, loops = read_speeds()
        known = sorted(whole, key=len, reverse=True)
        sequences = {}
        # Clips inside a person's file serve everybody unless the shared folder has the same one.
        for folder in [ROOT + '/' + person for person in whole if person in everybody or LIB.does_directory_exist(ROOT + '/' + person)] + [clips]:
            for sequence in assets_in(folder, unreal.AnimSequence):
                sequences[clip_name(sequence.get_name(), known)] = sequence
        keep_sizes(skeleton, sequences.values(), everybody)
        build_anim_set('DA_AnimSet', ROOT, list(sequences.values()), known, speeds, loops)
    if everybody and 'default' not in everybody and (order or not LIB.does_asset_exist(ROOT + '/DA_Body_default')):
        # Shown for anybody whose own model is not finished.
        bodies = [ROOT + '/DA_Body_' + person for person in ('man_town', 'clyde', 'bonnie', *everybody)]
        path = next((path for path in bodies if LIB.does_asset_exist(path)), None)
        if path:
            keep.flush()
            if LIB.does_asset_exist(ROOT + '/DA_Body_default'):
                LIB.delete_asset(ROOT + '/DA_Body_default')
            LIB.duplicate_asset(path, ROOT + '/DA_Body_default')
            keep.later(LIB.load_asset(ROOT + '/DA_Body_default'))
    keep.later_folder(ROOT, light=True)
    log('%d people, %d of them new or changed, %d new clips' % (len(everybody), made, new))
    keep.flush()
    if everybody and whole_physics() is None:
        # In every version until 31 December 2026 the file was in no art branch, only a line in the log said so, and nobody fell when shot or run over.
        raise RuntimeError('nobody can fall: SourceArt/cast/default.glb is missing or has no physics asset. It lies on the branch art-cast-next; tools/blender.sh unreal/BonnieClyde/Scripts/rough_body.py makes it')
    failed = [person for person, files in everybody.items() if STAMPS.get('dressed|' + person) != look or not all(is_done(ROOT + '/' + person, path) for path in files)]
    failed += [name for name, path in {os.path.basename(path): path for path in todo}.items() if not is_done(clips, path)]
    if failed:
        # Said aloud, or build_all.py would take the step for done and never try them again.
        raise RuntimeError('%d people or movements were not made: %s' % (len(failed), ', '.join(failed[:20])))
