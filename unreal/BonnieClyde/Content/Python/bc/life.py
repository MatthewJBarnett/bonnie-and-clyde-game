"""Checks what BCLife needs: the three models on the fronts of changed places, the residents, the places they go to and the looks they wear.

The models come from assets-src/life/build.py through import_art. Run after import_art, characters and ai. Safe to run again.
    from bc import life; life.build()
"""
import json
import os

import unreal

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


def build():
    check_models()
    check_people()
