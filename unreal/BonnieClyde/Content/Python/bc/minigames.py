"""Checks that the minigames find what they need. The models come from SourceArt/minigames through import_art; a missing one is replaced by a plain block in the game."""
import json
import os

import unreal

ART = '/Game/Generated/Art'
# Model -> parts that Source/BCMinigames asks for. An empty list means the whole model.
NEEDED = {
    'minigames/cards': [f'card_{i}' for i in range(52)],
    'minigames/chips': ['stack', 'loose'],
    'minigames/dice': ['die'],
    'minigames/fishing': ['rod', 'line', 'float', 'fish'],
    'minigames/gallery': ['bottle', 'tin_duck', 'balloon', 'plate', 'rail', 'post'],
    'furniture/table_saloon': [],
    'furniture/chair_bentwood': [],
}


def check_models():
    missing = []
    for model, parts in NEEDED.items():
        area, name = model.split('/')
        path = f'{ART}/{area}/DA_{name}'
        asset = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
        if not asset:
            missing.append(model)
            continue
        there = {str(p.get_editor_property('name')) for p in asset.get_editor_property('parts')}
        missing += [f'{model}: {p}' for p in parts if p not in there]
    return missing


def check_data():
    """Songs, poems, fish and places: the ids missions use have to be there."""
    folder = os.path.join(unreal.SystemLibrary.get_project_content_directory(), 'Data')
    with open(os.path.join(folder, 'minigames.json'), encoding='utf-8') as f:
        ids = {row['id'] for row in json.load(f)}
    with open(os.path.join(folder, 'missions.json'), encoding='utf-8') as f:
        missions = json.load(f)
    missing = set()

    def walk(node):
        if isinstance(node, list):
            for item in node:
                walk(item)
        elif isinstance(node, dict):
            opts = node.get('opts') or {}
            if node.get('type') == 'minigame':
                wanted = {'sax': opts.get('song'), 'fishing': opts.get('species'), 'poem': opts.get('theme') and 'poem_' + opts['theme']}.get(node.get('game'))
                if wanted and wanted not in ids:
                    missing.add(wanted)
            for item in node.values():
                walk(item)

    walk(missions)
    return sorted(missing)


def build():
    for what in check_models():
        unreal.log_warning('minigames: no model ' + what)
    for what in check_data():
        unreal.log_error('minigames: missions ask for ' + what + ', which is not in Data/minigames.json')
    unreal.log('minigames: checked')
