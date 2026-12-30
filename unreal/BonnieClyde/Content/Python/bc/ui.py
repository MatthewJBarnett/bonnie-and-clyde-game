"""Interface pictures: Content/Data/UI/*.png -> /Game/Generated/UI/T_UI_<name>, with smaller copies for the signs on the map.
The game also runs without this step: BCUI then reads the PNG files itself. Drawn by assets-src/ui/pictures.py; the typefaces are read from Content/Data/UI."""
import os
import unreal

DEST = '/Game/Generated/UI'
SOURCE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', 'UI')
FONTS = ('BCText.ttf', 'BCTextBold.ttf', 'BCHead.ttf')
TILED = {'paper', 'newsprint', 'ink'}


def _set(texture, name, value):
    """Some of these properties were renamed between engine versions; a missing one is not worth stopping for."""
    try:
        if texture.get_editor_property(name) != value:
            texture.set_editor_property(name, value)
            return True
    except Exception as error:
        unreal.log_warning('ui: %s has no %s (%s)' % (texture.get_name(), name, error))
    return False


def _configure(texture, name):
    # The ground of the map is 4096 pixels wide: 85 MB as it is, 22 MB in blocks.
    changed = _set(texture, 'compression_settings', unreal.TextureCompressionSettings.TC_BC7 if name == 'roadmap' else unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    changed |= _set(texture, 'lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
    changed |= _set(texture, 'srgb', True)
    changed |= _set(texture, 'never_stream', True)
    size = (texture.blueprint_get_size_x(), texture.blueprint_get_size_y())
    square = all(side & (side - 1) == 0 for side in size)
    mips = unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE if square else unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS
    changed |= _set(texture, 'mip_gen_settings', mips)
    address = unreal.TextureAddress.TA_WRAP if name in TILED else unreal.TextureAddress.TA_CLAMP
    changed |= _set(texture, 'address_x', address)
    changed |= _set(texture, 'address_y', address)
    return changed


def build():
    for font in FONTS:
        if not os.path.exists(os.path.join(SOURCE, font)):
            unreal.log_error('ui: %s is missing. Run python3 assets-src/ui/fonts.py' % font)
    names = sorted(file[:-4] for file in os.listdir(SOURCE) if file.endswith('.png'))
    if not names:
        raise RuntimeError('ui: no pictures in %s. Run python3 assets-src/ui/pictures.py' % SOURCE)

    tasks = []
    for name in names:
        task = unreal.AssetImportTask()
        task.set_editor_property('filename', os.path.join(SOURCE, name + '.png'))
        task.set_editor_property('destination_path', DEST)
        task.set_editor_property('destination_name', 'T_UI_' + name)
        task.set_editor_property('automated', True)
        task.set_editor_property('replace_existing', True)
        task.set_editor_property('replace_existing_settings', False)
        task.set_editor_property('save', False)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    missing = []
    for name in names:
        path = '%s/T_UI_%s' % (DEST, name)
        texture = unreal.EditorAssetLibrary.load_asset(path)
        if not isinstance(texture, unreal.Texture2D):
            missing.append(name)
            continue
        _configure(texture, name)
        unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    if missing:
        raise RuntimeError('ui: not imported: ' + ', '.join(missing))
    unreal.log('ui: %d pictures' % len(names))
