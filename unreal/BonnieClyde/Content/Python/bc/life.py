"""Checks what BCLife needs: the three models on the fronts of changed places, the residents, the places they go to and the looks they wear.

Also makes the paper of the wanted posters. The models come from assets-src/life/build.py through import_art. Run after import_art, characters and ai. Safe to run again.
    from bc import life; life.build()
"""
import json
import os

import unreal

from bc import compiled, emptying

EAL = unreal.EditorAssetLibrary
MODELS = ['wreath', 'notice', 'window_lamp']
ART = '/Game/Generated/Art/life/SM_'
GLASS = ('lamp_glass', 'kerosene', 'chimney_glass')
POPULATION = '/Game/Generated/AI/DA_Population'


def read(name):
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', name + '.json')
    if not os.path.exists(path):
        unreal.log_warning('life: no ' + path + '. Run: node tools/export-data.mjs')
        return []
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def check_models():
    for name in MODELS:
        mesh = EAL.load_asset(ART + name) if EAL.does_asset_exist(ART + name) else None
        if not mesh:
            unreal.log_warning('life: ' + ART + name + ' is missing. Build it with tools/blender.sh assets-src/life/build.py, then run import_art')
            continue
        if name != 'window_lamp':
            continue
        # Glass is drawn without Nanite; the lamp is a few thousand triangles, so the whole of it can go that way.
        settings = mesh.get_editor_property('nanite_settings')
        slots = [str(m.get_editor_property('material_slot_name')).lower() for m in mesh.get_editor_property('static_materials')]
        if any(g in s for s in slots for g in GLASS) and settings.get_editor_property('enabled'):
            settings.set_editor_property('enabled', False)
            mesh.set_editor_property('nanite_settings', settings)
            EAL.save_loaded_asset(mesh)


def check_people():
    residents = read('residents')
    places = {p['id'] for p in read('locations')}
    known = {r['id'] for r in residents}
    problems = 0
    for r in residents:
        lives = [r] + list(r.get('after', {}).values())
        wrong = [row['at'] for life in lives for row in life.get('routine', []) if row['at'] not in places and row['at'] not in ('home', 'work')]
        wrong += [k for k in r.get('relations', {}) if k not in known]
        wrong += [s['loc'] for s in r.get('secrets', []) if s.get('loc') and s['loc'] not in places]
        to = (r.get('favour') or {}).get('to')
        wrong += [to] if to and to not in known else []
        if wrong:
            problems += 1
            unreal.log_warning('life: ' + r['id'] + ' refers to unknown ' + ', '.join(sorted(set(wrong))))
    if EAL.does_asset_exist(POPULATION):
        looks = {str(l.get_editor_property('id')) for l in EAL.load_asset(POPULATION).get_editor_property('looks')}
        # BCLife turns these two into looks that exist.
        missing = {r['preset'] for r in residents} - looks - {'drifter', 'hamer'}
        if missing:
            unreal.log_warning('life: no look for ' + ', '.join(sorted(missing)) + '. They will wear man_town; see Looks in Project Settings, BC Life')
    unreal.log(f'life: {len(residents)} residents checked, {problems} with problems')


def poster_material():
    """Old paper that takes light. Print: the sheet as printed by BCLegendPoster.cpp. Torn 1: only the strip under the nails is left."""
    mel = unreal.MaterialEditingLibrary
    path = '/Game/Generated/Life/M_BC_Poster'
    if EAL.does_asset_exist(path):
        material = EAL.load_asset(path)
        emptying.material(material)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_BC_Poster', '/Game/Generated/Life', unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property('two_sided', True)
    sheet = mel.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0)
    sheet.set_editor_property('parameter_name', 'Print')
    sheet.set_editor_property('texture', EAL.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
    mel.connect_material_property(sheet, 'RGB', unreal.MaterialProperty.MP_BASE_COLOR)
    rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 250)
    rough.set_editor_property('r', 0.88)
    mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    shine = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 330)
    shine.set_editor_property('r', 0.25)
    mel.connect_material_property(shine, '', unreal.MaterialProperty.MP_SPECULAR)
    uv = mel.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate, -900, 450)
    torn = mel.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -900, 560)
    torn.set_editor_property('parameter_name', 'Torn')
    torn.set_editor_property('default_value', 0.0)
    edge = mel.create_material_expression(material, unreal.MaterialExpressionCustom, -600, 450)
    pins = []
    for name in ('UV', 'Torn'):
        pin = unreal.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    edge.set_editor_property('inputs', pins)
    edge.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1)
    edge.set_editor_property('code', 'return UV.y < lerp(2.0, 0.10 + 0.035 * sin(UV.x * 23.0) + 0.02 * sin(UV.x * 71.0 + 1.3), Torn) ? 1.0 : 0.0;')
    mel.connect_material_expressions(uv, '', edge, 'UV')
    mel.connect_material_expressions(torn, '', edge, 'Torn')
    mel.connect_material_property(edge, '', unreal.MaterialProperty.MP_OPACITY_MASK)
    compiled.material(material)
    EAL.save_loaded_asset(material)


def build():
    poster_material()
    check_models()
    check_people()
