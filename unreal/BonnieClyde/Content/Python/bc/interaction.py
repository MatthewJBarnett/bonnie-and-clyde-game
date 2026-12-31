"""The asset that tells sacks, pickups and things on the ground which model to wear: /Game/Generated/Interaction/DA_InteractionArt.

Models come from import_art (/Game/Generated/Art/<area>/SM_<model>). Every item of Content/Data/items.json gets the model with its own name if there
is one, else the closest thing of its shape. What has no model at all stays a plain box in a paper or canvas material made here.
Safe to run again at any time, for example after new props have been imported.
"""
import json
import os
import unreal
from bc import compiled

ROOT = '/Game/Generated/Interaction'
ART = '/Game/Generated/Art'
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary

# The first model that exists wins.
FIXED = {
    'money': ['good_money_bag', 'bag_money', 'sack_money'],
    'crate': ['crate', 'good_sack_feed'],
    'bills': ['good_money_stack'],
    'silver_coins': ['good_coins_rolls'],
    'gold_coins': ['good_coins_rolls'],
    'canned_beans': ['good_can_beans'],
    'coffee_tin': ['good_can_coffee'],
    'moonshine': ['good_jug_moonshine', 'good_jar_mason'],
    'whiskey': ['good_bottle_rye', 'good_bottle_bourbon'],
    'bandage': ['good_bottle_iodine'],
    'groceries': ['good_sack_flour'],
    'typewriter': ['typewriter'],
}
# What has no model of its own is carried in a sack, a pail or a case: never a bare box. Paper stays a plain sheet.
# items.json "shape": models, and centimetres (length, width, height) for the plain box and for models of another size
SHAPES = {
    'tin': (['good_can_soup', 'good_can_peas'], (9, 9, 11)), 'jar': (['good_jar_mason', 'good_jar_candy'], (10, 10, 17)), 'bottle': (['good_bottle_soda', 'good_bottle_tonic'], (8, 8, 24)),
    'cup': (['good_can_milk'], (8, 8, 9)), 'plate': (['good_lunch_pail'], (24, 24, 5)), 'box': (['good_box_crackers', 'good_box_oats'], (18, 7, 24)), 'small_box': (['good_box_cigs', 'good_box_match'], (8, 5, 3)),
    'sack': (['good_sack_flour', 'good_sack_feed'], (34, 24, 42)), 'crate': (['crate'], (50, 38, 36)), 'parcel': (['good_box_soap'], (28, 20, 14)), 'paper': ([], (22, 15, 1)), 'envelope': ([], (17, 11, 1)),
    'book': ([], (20, 14, 4)), 'roll': (['good_sack_flour'], (30, 8, 8)), 'coil': (['good_sack_flour'], (34, 34, 10)), 'tool': (['good_lunch_pail'], (28, 7, 5)), 'long_tool': (['suitcase'], (95, 12, 8)), 'cloth': (['good_sack_flour'], (34, 26, 8)), 'hat': (['good_sack_flour'], (32, 28, 14)),
    'shoes': (['good_sack_flour'], (30, 22, 12)), 'case': (['good_lunch_pail'], (42, 18, 30)), 'trinket': (['good_box_match'], (6, 5, 3)), 'coin': (['good_coins_rolls'], (12, 8, 4)), 'bills': (['good_money_stack'], (17, 9, 4)),
    'gun': (['revolver'], None), 'long_gun': (['shotgun'], None), 'ammo_box': (['good_box_shells'], (12, 8, 6)), 'can': (['good_bottle_oil'], (24, 16, 34)), 'drum': (['barrel'], None), 'basket': (['good_sack_flour'], (38, 28, 22)),
    'bunch': (['good_sack_flour'], (30, 14, 12)), 'animal': (['good_sack_flour'], (40, 18, 22)), 'instrument': (['suitcase'], (70, 24, 12)), 'radio': (['radio_cathedral'], None), 'frame': (['picture_plains'], (40, 4, 50)), 'machine': (['typewriter'], None), 'blade': (['knife'], (26, 5, 3)),
}
PAPER_SHAPES = {'paper', 'envelope', 'book', 'roll', 'parcel', 'small_box', 'box', 'bills'}


def log(text):
    unreal.log('interaction: ' + text)


def wanted_models():
    """Names of all models that a thing in the hand, on the ground or in a sack can look like."""
    return {name for names in FIXED.values() for name in names} | {name for names, _ in SHAPES.values() for name in names}


def models():
    """Every imported static mesh, by the name of its model."""
    found = {}
    if not EAL.does_directory_exist(ART):
        return found
    for path in EAL.list_assets(ART, recursive=True, include_folder=False):
        name = path.rsplit('/', 1)[-1].split('.')[0]
        if name.startswith('SM_'):
            found.setdefault(name[3:], path.split('.')[0])
    return found


def material(name, colour, roughness):
    """A plain, slightly uneven surface for things without a model."""
    path = '%s/%s' % (ROOT, name)
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    made = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())
    noise = MEL.create_material_expression(made, unreal.MaterialExpressionNoise, -700, 0)
    noise.set_editor_property('scale', 0.35)
    noise.set_editor_property('levels', 4)
    noise.set_editor_property('output_min', 0.72)
    noise.set_editor_property('output_max', 1.0)
    base = MEL.create_material_expression(made, unreal.MaterialExpressionConstant3Vector, -700, 220)
    base.set_editor_property('constant', unreal.LinearColor(*colour, 1.0))
    mix = MEL.create_material_expression(made, unreal.MaterialExpressionMultiply, -420, 80)
    MEL.connect_material_expressions(base, '', mix, 'A')
    MEL.connect_material_expressions(noise, '', mix, 'B')
    MEL.connect_material_property(mix, '', unreal.MaterialProperty.MP_BASE_COLOR)
    rough = MEL.create_material_expression(made, unreal.MaterialExpressionConstant, -420, 260)
    rough.set_editor_property('r', roughness)
    MEL.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    compiled.material(made)
    EAL.save_loaded_asset(made)
    return made


def thing(meshes, wanted, size, plain):
    """One FBCThingArt: the first wanted model, or a box of that size."""
    entry = unreal.BCThingArt()
    for name in wanted:
        if name in meshes:
            mesh = unreal.load_asset(meshes[name])
            if isinstance(mesh, unreal.StaticMesh):
                entry.set_editor_property('mesh', mesh)
                return entry, True
    if size:
        entry.set_editor_property('size', unreal.Vector(*[float(v) for v in size]))
    entry.set_editor_property('material', plain)
    entry.set_editor_property('mesh', unreal.load_asset('/Engine/BasicShapes/Cube'))
    return entry, False


def items():
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', 'items.json')
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def build():
    if not EAL.does_directory_exist(ROOT):
        EAL.make_directory(ROOT)
    meshes = models()
    paper = material('M_PlainPaper', (0.52, 0.44, 0.31), 0.85)
    canvas = material('M_PlainCanvas', (0.23, 0.19, 0.13), 0.92)

    things, own = {}, 0
    for key, wanted in FIXED.items():
        size = {'money': (46, 30, 34), 'crate': (50, 38, 36), 'bills': (17, 9, 4)}.get(key, (16, 12, 12))
        things[key], real = thing(meshes, wanted, size, paper if key == 'bills' else canvas)
        own += real
    for item in items():
        key, shape = item['id'], item.get('shape')
        if key in things:
            continue
        wanted, size = SHAPES.get(shape, ([], (16, 12, 10)))
        things[key], real = thing(meshes, [key] + wanted, size or (30, 20, 20), paper if shape in PAPER_SHAPES else canvas)
        own += real

    name = 'DA_InteractionArt'
    path = '%s/%s' % (ROOT, name)
    asset = unreal.load_asset(path) if EAL.does_asset_exist(path) else None
    if not asset:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property('data_asset_class', unreal.BCInteractionArt)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, unreal.BCInteractionArt, factory)
    asset.set_editor_property('things', things)
    EAL.save_loaded_asset(asset, only_if_is_dirty=False)
    log('%d things, %d with a model' % (len(things), own))


if __name__ == '__main__':
    build()
