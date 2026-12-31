"""Imports SourceArt: textures, tileable surfaces, material instances, static models with their moving parts, and animals.

Reads   SourceArt/<area>/*.glb with catalog*.json, materials.json and textures/;  SourceArt/materials/<name>/<name>.json (tileable surfaces)
Writes  /Game/Generated/Art/<area>/DA_<model>, SM_<model>, SM_<model>_<part>, Materials/, Textures/;  /Game/Generated/Surfaces/
Animals get DA_<model> too (UBCAnimalAsset: the mesh, its clips and their speeds). Their _far1 and _far2 become levels of the same mesh.
People (SourceArt/cast, SourceArt/characters) are imported by characters.py. Conventions for artists: docs/unreal/core.md.
Safe to run again: only files that changed are imported. Force one with:  from bc import import_art; import_art.build(only='props/crate')"""
import hashlib
import json
import os
import re
import struct
import subprocess
import sys

import unreal

from bc import keep, parts
from bc import materials as mat

ART = '/Game/Generated/Art'
SURFACES = '/Game/Generated/Surfaces'
VERSION = 2
EAL = unreal.EditorAssetLibrary
WORK = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport')

SKIP = {'core', 'audio', 'cast', 'cast_lod', 'characters', 'characters_lod', 'materials', 'reference'}
# Areas whose vertex colours are age (R random, G cavity, B grime, A wear), a tint, or wind.
PAINT = {'buildings': 'kit', 'rail': 'kit', 'props': 'kit', 'furniture': 'tint', 'nature': 'wind'}
# Tables that say so themselves in "_about" win over this.
OPENGL_TABLES = {'furniture', 'nature'}
# Largest texture that is kept, by area.
LARGEST = {'vehicles': 4096, 'weapons': 4096, 'buildings': 4096, 'props': 2048, 'furniture': 2048, 'nature': 2048, 'rail': 4096}
# Without UCX_ pieces: a house keeps its triangles, a chair gets a box.
COLLISION = {'buildings': 'MESH', 'rail': 'MESH', 'nature': 'NONE'}

PHYS_WORDS = [('Foliage', 'leaf leaves foliage grass needle fern flower petal moss wheat corn'), ('Wood', 'bark pw young door'), ('Glass', 'glass pane bulb bottle mirror porcelain window'), ('Rubber', 'rubber tyre tire hose'), ('Leather', 'leather hide saddle'), ('Cloth', 'cloth canvas fabric curtain felt velvet rope sack burlap denim wool cotton linen shade carpet rug'),
              ('Paper', 'paper print poster card book wallpaper cork'), ('Hay', 'hay straw'), ('Metal', 'pm silver metal steel iron brass copper bronze gilt tin galv chrome nickel paint carsteel under rusttin enam'),
              ('Brick', 'brick terracotta claytile'), ('Asphalt', 'asphalt tar shingle'), ('Plaster', 'plaster stucco'), ('Stone', 'stone rock marble concrete mortar limestone granite tile lino hextile'), ('Gravel', 'gravel ballast'), ('Sand', 'sand'), ('Mud', 'mud'),
              ('Wood', 'wood oak pine cherry mahogany maple walnut ebony bark board plank cedar siding trim barrel crate log timber'), ('Dirt', 'dirt soil earth clay')]


def log(text):
    unreal.log('import_art: ' + text)


def warn(text):
    unreal.log_warning('import_art: ' + text)


def safe(name):
    return re.sub(r'[^A-Za-z0-9_]+', '_', str(name)).strip('_') or 'unnamed'


def physical_name(*words):
    """The first text that says something wins. Matches whole words, and longer keys also at the end of compounds: carwood, limestone."""
    for w in words:
        parts = [p for p in re.split(r'[^a-z0-9]+', str(w or '').lower()) if p]
        for name, keys in PHYS_WORDS:
            if any(p == k or (len(k) > 3 and (p.endswith(k) or p.startswith(k))) for k in keys.split() for p in parts):
                return name
    return None


def read_json(path, default):
    try:
        with open(path, encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError) as e:
        if os.path.exists(path):
            warn(f'{path}: {e}')
        return default


# ================================================================ GLB
class Glb:
    """The JSON of a file, and its embedded pictures."""

    def __init__(self, path):
        self.path = path
        with open(path, 'rb') as f:
            head = f.read(20)
            if len(head) < 20 or head[:4] != b'glTF':
                raise RuntimeError(os.path.basename(path) + ' is not a GLB (git lfs pull?)')
            size = struct.unpack('<I', head[12:16])[0]
            self.j = json.loads(f.read(size))
            self.bin = 20 + size + 8

    def list(self, name):
        return self.j.get(name, [])

    @property
    def skinned(self):
        return bool(self.j.get('skins'))

    def image(self, texture_index):
        """Returns (file on disk, name without hash). Embedded pictures are written to Saved/BCImport/images first."""
        t = self.list('textures')[texture_index]
        source = t.get('source', t.get('extensions', {}).get('EXT_texture_webp', {}).get('source'))
        im = self.list('images')[source]
        if im.get('uri') and not im['uri'].startswith('data:'):
            file = os.path.normpath(os.path.join(os.path.dirname(self.path), im['uri']))
            if not os.path.exists(file):
                raise RuntimeError(f'{os.path.basename(self.path)} needs {im["uri"]}, which is not there')
            return usable_image(file), os.path.splitext(os.path.basename(file))[0]
        view = self.list('bufferViews')[im['bufferView']]
        with open(self.path, 'rb') as f:
            f.seek(self.bin + view.get('byteOffset', 0))
            data = f.read(view['byteLength'])
        digest = hashlib.sha1(data).hexdigest()[:8]
        extension = {'image/png': '.png', 'image/jpeg': '.jpg', 'image/webp': '.webp'}.get(im.get('mimeType'), '.png')
        name = safe(im.get('name') or os.path.splitext(os.path.basename(self.path))[0])
        folder = os.path.join(WORK, 'images')
        os.makedirs(folder, exist_ok=True)
        file = os.path.join(folder, f'{name}_{digest}{extension}')
        if not os.path.exists(file):
            with open(file, 'wb') as f:
                f.write(data)
        return usable_image(file), f'{name}_{digest}'


def usable_image(file):
    """Unreal reads PNG and JPEG. WebP is converted with what the computer has."""
    if not file.lower().endswith('.webp'):
        return file
    folder = os.path.join(WORK, 'images')
    os.makedirs(folder, exist_ok=True)
    out = os.path.join(folder, os.path.splitext(os.path.basename(file))[0] + '.png')
    if os.path.exists(out) and os.path.getmtime(out) >= os.path.getmtime(file):
        return out
    commands = [['/usr/bin/sips', '-s', 'format', 'png', file, '--out', out]] if sys.platform == 'darwin' else []
    commands += [['dwebp', file, '-o', out], ['ffmpeg', '-y', '-loglevel', 'error', '-i', file, out], ['magick', file, out]]
    for c in commands:
        try:
            if subprocess.run(c, capture_output=True, timeout=120).returncode == 0 and os.path.exists(out):
                return out
        except (OSError, subprocess.SubprocessError):
            pass
    raise RuntimeError(f'{os.path.basename(file)} is WebP, which Unreal cannot read. Export PNG or JPEG, or install the "webp" tools.')


# ================================================================ textures
# Paths of the textures this run has looked at.
_textures = set()


def texture(file, folder, name, use, opengl=False, largest=0, group=None):
    """Imports a picture once, however many models use it. The same picture used in two ways becomes two assets."""
    name = 'T_' + re.sub(r'^T_', '', safe(name))
    path = f'{folder}/{name}'
    # Which picture owns a name is remembered between runs, so that two pictures of the same name never take turns.
    wanted = os.path.basename(os.path.dirname(os.path.dirname(file))) + '/' + os.path.basename(file) + '|' + use
    if mat.stamps().get('owner' + path, wanted) != wanted:
        name += '_' + hashlib.sha1(wanted.encode()).hexdigest()[:4]
        path = f'{folder}/{name}'
    mat.stamps()['owner' + path] = wanted
    key = f'texture{VERSION}{path}'
    tex = mat.load(path)
    if tex and path in _textures:
        return tex
    if not tex or mat.stamp_changed(key, file):
        tex = mat.import_texture(file, folder, name, use, flip_green=opengl, max_size=largest, group=group)
        mat.stamp_done(key, file)
    _textures.add(path)
    return tex


def texture_group(area, use):
    kind = {'vehicles': 'VEHICLE', 'weapons': 'WEAPON', 'animals': 'CHARACTER'}.get(area)
    if not kind:
        return None
    return kind + {'normal': '_NORMAL_MAP', 'masks': '_SPECULAR'}.get(use, '')


# ================================================================ material instances
def linear(value):
    """A colour written as 'a4604a' or as three numbers of light."""
    return mat.hex_color(value) if isinstance(value, str) else tuple(float(v) for v in value[:3])


class Area:
    """One folder of SourceArt with its tables."""

    def __init__(self, name, root):
        self.name = name
        self.dir = os.path.join(root, name)
        self.assets = f'{ART}/{safe(name)}'
        self.catalog = []
        for f in sorted(os.listdir(self.dir)):
            if re.match(r'catalog.*\.json$', f):
                rows = read_json(os.path.join(self.dir, f), [])
                self.catalog += rows if isinstance(rows, list) else list(rows.values())
        self.tables = {name: Table(self.dir, name)}
        self.root = root
        self.made = {}

    def table(self, row):
        """The table a model takes its slots from: "surfaces": "rail/materials.json", or the one in its own folder."""
        ref = (row or {}).get('surfaces')
        area = ref.split('/')[0] if isinstance(ref, str) and '/' in ref else self.name
        if area not in self.tables:
            self.tables[area] = Table(os.path.join(self.root, area), area)
        return self.tables[area]


class Table:
    """materials.json: slot name -> textures and settings."""

    def __init__(self, folder, area):
        self.dir = folder
        self.area = area
        data = read_json(os.path.join(folder, 'materials.json'), {})
        about = str(data.get('_about', '')).lower() if isinstance(data, dict) else ''
        # Props and rail say how their masks are to be read; it differs a little from the buildings.
        self.road = isinstance(data, dict) and '_formula' in data
        self.opengl = 'opengl' in about or (area in OPENGL_TABLES and 'directx' not in about)
        slots = data.get('slots', data.get('materials', data)) if isinstance(data, dict) else data
        if isinstance(slots, list):
            slots = {s['name']: s for s in slots if 'name' in s}
        self.slots = {k: v for k, v in slots.items() if not k.startswith('_') and isinstance(v, dict)}

    def file(self, entry, *keys):
        for k in keys:
            v = entry.get(k) or (entry.get('maps') or {}).get(k)
            if isinstance(v, str) and v:
                f = os.path.join(self.dir, v)
                if os.path.exists(f):
                    return f
                f = os.path.join(os.path.dirname(self.dir), v)
                if os.path.exists(f):
                    return f
                warn(f'{self.area}/materials.json: {v} is not there')
        return None


def choose_master(area, name, slot, gltf, row, painted):
    """Returns (master, is transparent)."""
    n = name.lower()
    tags = {str(t).lower() for t in (row or {}).get('tags', [])}
    kind = str(slot.get('kind', '')).lower() if slot else ''
    alpha = str((slot or {}).get('alpha', '')).upper() or gltf.get('alphaMode', '')
    if (slot or {}).get('glass') or kind == 'glass' or re.match(r'^(glass|windscreen|windshield)', n) or area == 'furniture' and re.match(r'^(furn_)?g_', n):
        return 'Glass', True
    if slot and kind == 'flat' and slot.get('opacity', 1) < .95 and not n.startswith('window_lit'):
        return 'Glass', True
    if n == 'room' or n.startswith('room_window'):
        return 'RoomWindow', False
    if n.startswith('paint') and area == 'vehicles':
        return 'CarPaint', False
    if area == 'nature':
        leaf = name in (row or {}).get('translucency', {}) or re.search(r'leaf|leaves|needle|petal|frond|blade', n) or (gltf.get('doubleSided') and 'rock' not in tags)
        if leaf:
            return ('FoliageMasked' if alpha.startswith('MASK') else 'Foliage'), False
        return ('Surface' if tags & {'rock', 'stone', 'boulder', 'rubble'} else 'Bark'), False
    masked = alpha.startswith('MASK') or alpha.startswith('BLEND') or kind == 'decal' or (slot or {}).get('decal') or (n.startswith('decal') and not slot)
    if kind in ('cloth', 'fabric') or re.search(r'cloth|canvas|curtain|velvet|felt|linen|sack', n):
        if PAINT.get(area) != 'kit':
            return ('ClothMasked' if masked else 'Cloth'), False
    if masked:
        return 'SurfaceMasked', False
    if PAINT.get(area) == 'kit' or (slot and row and row.get('surfaces')):
        return 'Kit', False
    return 'Surface', False


def known_slots(table, name):
    """A slot, and the tint in names such as under__5b5451."""
    if name in table.slots:
        return table.slots[name], None
    base, mark, tint = name.partition('__')
    if mark and base in table.slots and re.fullmatch(r'[0-9a-fA-F]{6}', tint):
        return table.slots[base], tint
    return None, None


def material(area, glb, gltf, row):
    """Makes or finds the instance for one material of a model. Returns (asset, is transparent)."""
    name = re.sub(r'\.\d{3}$', '', gltf.get('name') or 'default')
    table = area.table(row)
    slot, tint = known_slots(table, name)
    if not slot and name in surfaces():
        found = mat.load(f'{SURFACES}/MI_{safe(name)}')
        if not found:
            # In the first round only some of the surfaces are there.
            build_surface(name, surfaces()[name])
            found = mat.load(f'{SURFACES}/MI_{safe(name)}')
        if found:
            return found, False
    painted = any('COLOR_0' in p.get('attributes', {}) for m in glb.list('meshes') for p in m.get('primitives', []))
    master, transparent = choose_master(area.name, name, slot, gltf, row, painted)
    if master == 'Surface' and getattr(glb, 'skinned', False):
        # Dust and grime are laid over the resting body, or they would swim over the coat with every step.
        master = 'SurfaceSkinned'
    folder = area.assets
    largest = LARGEST.get(area.name, 2048)
    pbr = gltf.get('pbrMetallicRoughness', {})

    scalars, vectors, textures, switches = {}, {}, {}, {}
    if slot:
        opengl = str(slot.get('normal_format', 'opengl' if table.opengl else 'directx')).lower() == 'opengl'
        slot_folder = f'{ART}/{safe(table.area)}'
        for parameter, use, keys in (('BaseColor', 'color', ('base_color', 'basecolor', 'bc', 'color_map')), ('Normal', 'normal', ('normal', 'n')), ('ORM', 'masks', ('orm',)), ('Emissive', 'color', ('emissive',))):
            f = table.file(slot, *keys)
            if f:
                textures[parameter] = texture(usable_image(f), slot_folder + '/Textures', os.path.splitext(os.path.basename(f))[0], use, opengl, largest)
        slot_values(slot, tint, master, scalars, vectors, switches, textures, pbr, table.road, name)
    else:
        gltf_values(area, glb, gltf, pbr, master, scalars, vectors, switches, textures, folder, largest)
    if master == 'CarPaint':
        car_values(area, row, folder, scalars, vectors, textures, largest)
        if area.name == 'vehicles':
            scalars.update(Splash=55., HeightFromActor=1.)
    if master.startswith('Foliage'):
        leaf_values(area, name, row, folder, textures, switches, scalars)
    if master.startswith('Surface'):
        switches['VertexTint'] = painted and PAINT.get(area.name) == 'tint' or bool(slot and slot.get('vertex_color') == 'tint')
        # Furniture and weapons are small: the shared weather should whisper.
        if area.name in ('weapons', 'furniture'):
            scalars.update(Macro=.15, Grime=.15, Streaks=0., Dust=.03 if area.name == 'furniture' else 0.)
        elif area.name == 'vehicles':
            scalars.update(Macro=.15, Grime=.35, Splash=55., HeightFromActor=1., Streaks=.1)
    if transparent:
        allowed = {'GlassColor'}
        vectors = {k: v for k, v in vectors.items() if k in allowed}
        scalars, textures, switches = {k: v for k, v in scalars.items() if k in ('GlassDirt', 'Smears', 'Thickness')}, {}, {}
        if master == 'Glass' and area.name == 'vehicles':
            scalars['OnCar'] = 1.

    scalars, vectors, textures, switches = only_known(master, scalars, vectors, textures, switches)

    phys = physical_name((slot or {}).get('phys'), (slot or {}).get('kind'), name, ' '.join((row or {}).get('materials', [])) if name in ('default', 'body') else '', row.get('name') if row and master == 'Surface' else '')
    if transparent or master == 'RoomWindow':
        phys = 'Glass'
    elif not phys:
        phys = 'Foliage' if master.startswith('Foliage') else 'Wood' if master == 'Bark' else {'vehicles': 'Metal', 'weapons': 'Metal', 'rail': 'Metal', 'furniture': 'Wood', 'buildings': 'Stone'}.get(area.name)
    content = repr((master, sorted(scalars.items()), sorted((k, tuple(v) if not isinstance(v, str) else v) for k, v in vectors.items()), sorted((k, t.get_path_name()) for k, t in textures.items()), sorted(switches.items()), phys))
    digest = hashlib.sha1(content.encode()).hexdigest()[:6]
    path = f'{folder}/Materials/MI_{safe(name)}' if slot else f'{folder}/Materials/MI_{safe(name)}_{digest}'
    if path not in area.made:
        key = f'material{VERSION}{path}'
        have = mat.load(path)
        if not have or mat.stamps().get(key) != digest:
            have = mat.instance(path, master, scalars, vectors, textures, switches, phys)
            mat.note(key, digest)
        area.made[path] = have
    return area.made[path], transparent


_known = {}


def only_known(master, scalars, vectors, textures, switches):
    """Tables describe more than every master can show: a leaf has no metal. What a master does not know is left out here."""
    if master not in _known:
        m = mat.master(master)
        _known[master] = [{str(n) for n in f(m)} for f in (mat.MEL.get_scalar_parameter_names, mat.MEL.get_vector_parameter_names, mat.MEL.get_texture_parameter_names, mat.MEL.get_static_switch_parameter_names)]
    return [{k: v for k, v in d.items() if k in names} for d, names in zip((scalars, vectors, textures, switches), _known[master])]


# Candela a square metre of what shines in the kits. Their own numbers are only relative. Sources: "Lamps" in docs/unreal/environment.md.
# An opal globe of 25 cm with 900 lumens in it has 1500 nits. As bright as a bare bulb it flared green (shots/app2_street_night.jpg).
SHINE = dict(bulb=9000., milk=1500., shade=220., window_lit=100., stained=40., neon=1800.)


def slot_values(slot, tint, master, scalars, vectors, switches, textures, pbr, road=False, name=''):
    get = slot.get
    kit = master == 'Kit'
    rough, metal = get('rough', get('roughness')), get('metal', get('metallic'))
    if 'ORM' in textures:
        if isinstance(rough, (int, float)):
            scalars['RoughnessScale'] = rough
        # The kit writes 0 for everything that has a picture: there the picture says what is metal.
        if isinstance(metal, (int, float)) and metal > 0:
            scalars['MetalScale'] = metal
    else:
        textures['ORM'] = mat.core('UnitORM')
        scalars['RoughnessScale'] = rough if isinstance(rough, (int, float)) else pbr.get('roughnessFactor', .8)
        scalars['MetalScale'] = metal if isinstance(metal, (int, float)) else pbr.get('metallicFactor', 0.)
    # Without a picture, the mean colour is the colour. With one, it is only information.
    plain = get('color', get('color_linear')) or (None if 'BaseColor' in textures else get('avg_color_linear'))
    whole = tint or get('tint_all')
    part = get('tint')
    if 'BaseColor' not in textures and plain is None and not whole and not part:
        plain = pbr.get('baseColorFactor', (.5, .5, .5))
    if plain is not None and whole is None:
        whole = plain
    if master == 'Glass':
        c = linear(plain or 'dfe6e0')
        vectors['GlassColor'] = tuple(max(v, .02) ** .35 for v in c)
        return
    if kit:
        if whole is not None:
            vectors['TintAll'] = linear(whole)
        if part is not None:
            vectors['Tint'] = linear(part)
        if get('chip') is not None:
            vectors['Chip'] = linear(get('chip'))
        palette = get('palette') or []
        scalars['PaletteCount'] = min(len(palette), 12)
        for i, c in enumerate(palette[:12]):
            vectors[f'Palette{i}'] = linear(c)
        for key, parameter in (('var', 'Vary'), ('id_variation', 'Vary'), ('vary', 'Vary'), ('grime', 'KitGrime'), ('wear', 'Wear')):
            if isinstance(get(key), (int, float)):
                scalars[parameter] = get(key)
        # Values worked out for this master by the artist win.
        ready = get('M_BC_Kit') or {}
        if isinstance(ready.get('Vary'), (int, float)):
            scalars['Vary'] = ready['Vary']
        if road:
            scalars.update(RoadDust=1., Vary=.16)
    elif not master.startswith(('Foliage', 'Bark')):
        c = whole if whole is not None else part
        if c is not None:
            vectors['Tint'] = linear(c)
    night = get('night', get('night_emission', get('emission')))
    if isinstance(night, (list, tuple)) and len(night) == 4 and master in ('Kit', 'Surface', 'SurfaceMasked'):
        # Lamps and fires of the railway: colour and strength.
        switches['Glows'] = True
        vectors['EmissiveColor'] = tuple(night[:3])
        scalars.update(FollowNight=0., AlwaysOn=1. if 'fire' in name else 0., Nits=20000. if 'head' in name else 600. if 'tail' in name else 300. * night[3])
        return
    if night is None and name.startswith('window_lit'):
        night = 4.
    if isinstance(night, (int, float)) and night > 0 and master in ('Kit', 'Surface', 'SurfaceMasked'):
        # The kit's numbers are relative: blinds with a lamp behind them 4, neon 18. Fifty nits a step puts neon at 900.
        switches['Glows'] = True
        scalars.update(FollowNight=1., Nits=next((v for k, v in SHINE.items() if name.startswith(k)), night * 50.))
        glow = get('emit', get('emission_color', 'ffb765'))
        # "base color": light through the cloth of a blind. The master multiplies by the surface's own colour.
        vectors['EmissiveColor'] = linear(glow) if not isinstance(glow, str) or re.fullmatch(r'[0-9a-fA-F]{6}', glow) else (1., .78, .5)


def gltf_values(area, glb, gltf, pbr, master, scalars, vectors, switches, textures, folder, largest):
    def add(parameter, info, use, opengl=False):
        if info is None:
            return
        file, name = glb.image(info['index'])
        textures[parameter] = texture(file, folder + '/Textures', name, use, opengl, largest, texture_group(area.name, use))
        if info.get('texCoord'):
            warn(f'{os.path.basename(glb.path)}: {gltf.get("name")} uses a second UV set for {parameter}; the first is used')

    add('BaseColor', pbr.get('baseColorTexture'), 'color')
    add('Normal', gltf.get('normalTexture'), 'normal', True)
    if master.startswith('Hair'):
        return
    add('ORM', pbr.get('metallicRoughnessTexture'), 'masks')
    factor = pbr.get('baseColorFactor')
    if factor and list(factor[:3]) != [1, 1, 1]:
        if master == 'Glass':
            vectors['GlassColor'] = tuple(max(v, .02) ** .35 for v in factor[:3])
        elif master == 'CarPaint':
            vectors['PaintColor'] = tuple(factor[:3])
            scalars['UsePaintColor'] = 0. if 'BaseColor' in textures else 1.
        else:
            vectors['TintAll' if master == 'Kit' else 'Tint'] = tuple(factor[:3])
    if 'ORM' not in textures:
        textures['ORM'] = mat.core('UnitORM')
    if master in ('Surface', 'SurfaceMasked', 'SurfaceSkinned', 'Kit'):
        scalars['RoughnessScale'] = pbr.get('roughnessFactor', 1.)
        scalars['MetalScale'] = pbr.get('metallicFactor', 1.)
    if gltf.get('normalTexture', {}).get('scale', 1.) != 1.:
        scalars['NormalStrength'] = gltf['normalTexture']['scale']
    glow = gltf.get('emissiveFactor')
    name = (gltf.get('name') or '').lower()
    lamp = name.startswith(('light_', 'lamp', 'bulb', 'window_lit', 'neon'))
    if master in ('Surface', 'SurfaceMasked', 'Kit') and (lamp or (glow and max(glow) > 0)):
        switches['Glows'] = True
        add('Emissive', gltf.get('emissiveTexture'), 'color')
        strength = gltf.get('extensions', {}).get('KHR_materials_emissive_strength', {}).get('emissiveStrength', 1.)
        vectors['EmissiveColor'] = tuple(glow) if glow and max(glow) > 0 else ((1., .08, .03) if 'tail' in name else (1., .74, .45))
        # Six volt headlamps are bright only in the beam; the lens itself is some tens of thousands of nits.
        scalars['Nits'] = 20000. if 'head' in name else 600. if 'tail' in name else 300. * max(strength, 1.)
        scalars['FollowNight'] = 1. if name.startswith(('window_lit', 'neon', 'bulb')) else 0.


def car_values(area, row, folder, scalars, vectors, textures, largest):
    row = row or {}
    # The table of the cars writes "paint_mask", with the folder in front.
    mask = row.get('mask') or re.sub(r'^SourceArt/', '', str(row.get('paint_mask') or ''))
    if mask:
        f = os.path.join(area.root, mask)
        if os.path.exists(f):
            textures['Mask'] = texture(usable_image(f), folder + '/Textures', os.path.splitext(os.path.basename(f))[0], 'masks', False, largest, texture_group(area.name, 'masks'))
    if row.get('paint_color', row.get('default_paint')) is not None:
        colour = row.get('paint_color', row.get('default_paint'))
        vectors['TextureMean'] = linear(colour.lstrip('#') if isinstance(colour, str) else colour)
    elif 'BaseColor' in textures:
        c = unreal.BCEditorLibrary.get_average_color(textures['BaseColor'])
        vectors['TextureMean'] = (max(c.r, .01), max(c.g, .01), max(c.b, .01))


EVERGREEN = 'pine live_oak needle palmetto yucca cactus sage cedar moss ivy fern'.split()


def leaf_values(area, name, row, folder, textures, switches, scalars):
    if any(k in name for k in EVERGREEN):
        scalars['Deciduous'] = 0.
    through = (row or {}).get('translucency', {}).get(name)
    if through:
        f = os.path.join(area.root, through)
        if os.path.exists(f):
            textures['Translucence'] = texture(usable_image(f), folder + '/Textures', os.path.splitext(os.path.basename(f))[0], 'masks')
        # Leaves with a translucency picture are painted on both sides.
        switches['TwoFacedTexture'] = True


# ================================================================ tileable surfaces: SourceArt/materials
_surfaces = None


def surfaces():
    """name -> its description, for every surface that has been finished."""
    global _surfaces
    if _surfaces is None:
        _surfaces = {}
        root = os.path.join(mat.SOURCE, 'materials')
        for folder, _, files in os.walk(root):
            j = os.path.basename(folder) + '.json'
            if j in files:
                d = read_json(os.path.join(folder, j), None)
                if d and d.get('maps'):
                    _surfaces[d.get('name', os.path.basename(folder))] = d
    return _surfaces


def surface_textures(name):
    """Imports the pictures of a surface. Returns parameter -> texture."""
    d = surfaces()[name]
    out = {}
    for key, parameter, suffix, use in (('basecolor', 'BaseColor', 'BC', 'color'), ('normal', 'Normal', 'N', 'normal'), ('orm', 'ORM', 'ORM', 'masks'), ('height', 'Height', 'H', 'grey'), ('opacity', 'OpacityMask', 'A', 'masks')):
        f = d['maps'].get(key)
        if f:
            f = os.path.join(mat.SOURCE, 'materials', f)
            if os.path.exists(f):
                out[parameter] = texture(usable_image(f), f'{SURFACES}/Textures', f'{name}_{suffix}', use, str(d.get('normal_format', '')).lower() == 'opengl', 4096)
    return out


def let_stream(textures):
    """For one evening 35 ground pictures stayed in memory whole, 530 MB, because streets got the smallest ones. The cause is mended (bc/slice.py, Sheet.vertex): back to normal."""
    for t in textures.values():
        try:
            if t and t.get_editor_property('never_stream'):
                t.set_editor_property('never_stream', False)
                t.set_editor_property('max_texture_size', 4096)
                keep.later(t)
        except Exception as e:
            unreal.log_warning('ground pictures: %s' % e)


def build_surface(name, d):
    t = surface_textures(name)
    if name in ground_names():
        let_stream({k: v for k, v in t.items() if k != 'Height'})
    t.pop('Height', None)
    decal = d.get('kind') == 'decal' or name.startswith('decal')
    if not decal:
        t.pop('OpacityMask', None)
    phys = physical_name(d.get('phys'), name)
    key = f'surface{VERSION}{name}'
    digest = hashlib.sha1((json.dumps(d, sort_keys=True) + repr(sorted((k, v.get_path_name()) for k, v in t.items()))).encode()).hexdigest()[:10]
    path = f'{SURFACES}/MI_{safe(name)}'
    if mat.load(path) and mat.stamps().get(key) == digest:
        return
    if decal:
        mat.instance(path, 'Decal', textures=t, phys=phys)
    else:
        # Two of the same on world coordinates, for ground, roads and rock without good UVs.
        size = (d.get('size_m') or [2.])[0] * 100
        loose = 0. if {'brick', 'tile', 'boards', 'planks', 'pattern', 'siding'} & {str(x).lower() for x in d.get('tags', [])} or re.search(r'brick|tile|board|plank|clapboard|shingle|corrugated', name) else 1.
        mat.instance(path, 'Cloth' if d.get('phys') in ('cloth', 'fabric') or phys == 'Cloth' else 'Surface', textures=t, phys=phys)
        mat.instance(f'{SURFACES}/MI_{safe(name)}_World', 'Layered', vectors={f'{l} Tile': (size, loose, 1.) for l in 'ABC'},
                     textures={f'{l} {k}': v for l in 'ABC' for k, v in t.items()}, phys=phys)
    mat.note(key, digest)


def build_surfaces(first=False):
    """first: only the ones that the ground, the roads and the horizon take, and those that are there from an earlier import, because their pictures may have been painted again.
    The others come with their model."""
    ground = ground_names() if first else ()
    failed, names = [], sorted(name for name in surfaces() if not first or name in ground or mat.load(f'{SURFACES}/MI_{safe(name)}'))
    far = keep.Progress('Surfaces', len(names))
    for name in names:
        try:
            build_surface(name, surfaces()[name])
        except Exception as e:
            failed.append(f'{name}: {e}')
        far.step()
    build_landscape()
    return failed


def ground_names():
    """Every surface that stands in a list of bc/world.py or bc/stage.py, or lies on the landscape."""
    words = set(' '.join(GROUND.values()).split())
    for name in ('world.py', 'stage.py'):
        with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), name), encoding='utf-8') as f:
            for text in re.findall(r"'([a-z0-9_ ]+)'", f.read()):
                words.update(text.split())
    return words


# Which surface each landscape layer shows: the first one that has been made. Without any, the layer keeps its plain colour.
GROUND = dict(Grass_Lush='grass_lush grass_green grass meadow', Grass_Dry='grass_dry grass_dead prairie grass', Soil_Red='soil_red dirt_red red_dirt clay_red dirt', Soil_Brown='soil_brown dirt_brown soil earth dirt', Mud='mud mud_wet mud_dry',
              Sand='sand sand_dune dust', Gravel='gravel gravel_road chat stones', Rock='rock rock_limestone cliff limestone', Leaf_Litter='leaf_litter leaves forest_floor litter', Pine_Needles='pine_needles needles pine_litter',
              Field='field ploughed soil_field furrows soil', Packed='packed packed_dirt dirt_road dirt_packed dirt')


def build_landscape():
    """MI_Landscape: the ground of the whole map. Its layers are those of tools/worldgen/cover.py."""
    have = surfaces()
    textures, vectors, used = {}, {}, {}
    for layer in mat.LAND:
        name = layer['name']
        found = next((s for s in GROUND[name].split() if s in have), None) or next((s for s in sorted(have) if s.startswith(GROUND[name].split()[0].split('_')[0])), None)
        vectors[f'{name} Tint'] = layer['tint']
        if not found:
            continue
        for k, v in surface_textures(found).items():
            if k in ('BaseColor', 'Normal', 'ORM'):
                textures[f'{name} {k}'] = v
        vectors[f'{name} Tint'] = (1, 1, 1)
        vectors[f'{name} Tile'] = ((have[found].get('size_m') or [2.])[0] * 100, 1., 1.)
        used[name] = found
    mat.instance(f'{SURFACES}/MI_Landscape', 'Landscape', textures=textures, vectors=vectors, phys='Dirt')
    log(f'landscape layers: {used or "plain colours, no ground surfaces yet"}')


# ================================================================ models
def import_model(area, row, file):
    glb = Glb(file)
    name = safe(row.get('name') or os.path.splitext(os.path.basename(file))[0])
    if glb.skinned:
        import_skinned(area, glb, name, row, lighter(row, file))
        return
    slots, transparent = {}, []
    for g in glb.list('materials'):
        asset, clear = material(area, glb, g, row)
        slot = g.get('name') or 'default'
        slots[slot] = asset
        if clear:
            transparent.append(slot)
    options = unreal.BCGlbOptions()
    tags = [str(t) for t in row.get('tags', [])]
    small = area.name == 'nature' and not {'tree', 'rock', 'log', 'stump', 'boulder'} & set(tags)
    collision = 'NONE' if small or row.get('collision') in ('none', []) else COLLISION.get(area.name, 'BOX')
    nodes = [n.get('name') for n in glb.list('nodes')]
    values = dict(folder=area.assets, model=name, root_node=row['node'] if row.get('node') in nodes and row['node'] != name else '', transparent_materials=[unreal.Name(t) for t in transparent],
                  missing_collision=getattr(unreal.BCMissingCollision, collision), foliage=area.name == 'nature' or loose(area.name, row), whole=area.name not in ('vehicles', 'rail', 'buildings'), separate=area.name == 'vehicles' and 'damage' in tags and not name.endswith('_burnt'), tags=[unreal.Name(t) for t in tags], notes=str(row.get('notes', '')))
    for k, v in values.items():
        options.set_editor_property(k, v)
    result = unreal.BCGlbImporter.import_model(file, options, {unreal.Name(k): v for k, v in slots.items()})
    model, messages = result if isinstance(result, tuple) else (result, [])
    for m in messages:
        warn(str(m))
    if not model:
        raise RuntimeError(f'{name}: nothing was imported')
    for part in model.get_editor_property('parts'):
        mesh = part.get_editor_property('mesh')
        if mesh:
            keep.later(mesh)
    whole = model.get_editor_property('whole')
    if whole:
        keep.later(whole)
    keep.later(model)


class NoModel:
    path = ''

    @staticmethod
    def list(_):
        return []


def whole_table(area):
    """An instance for every slot of the table. The houses swap slots (brown for red bricks) and light windows with slots that no model carries by itself."""
    failed = []
    for name in area.tables[area.name].slots:
        try:
            material(area, NoModel, dict(name=name), None)
        except Exception as e:
            failed.append(f'{area.name}, slot {name}: {e}')
            unreal.log_error('import_art: ' + failed[-1])
    return failed


def refresh_materials(area, row, file):
    """The model is as it was, but the shared pictures beside it may have been painted again."""
    glb, table = Glb(file), area.table(row)
    beside = any(im.get('uri') for im in glb.list('images')) or any((row or {}).get(k) for k in ('mask', 'paint_mask', 'translucency'))
    for g in glb.list('materials'):
        if beside or known_slots(table, re.sub(r'\.\d{3}$', '', g.get('name') or 'default'))[0]:
            material(area, glb, g, row)


# Screen sizes (1 = as tall as the picture) from which the lighter versions of an animal are shown: from about 12 m and from about 35 m at 90 degrees.
ANIMAL_SCREEN = [0.31, 0.11]


def lighter(row, file):
    """The lighter versions that the catalog names for a skinned model, in order: levels of the near mesh, not models of their own."""
    there = []
    for name in (row or {}).get('lods') or []:
        path = os.path.join(os.path.dirname(file), f'{name}.glb')
        if not os.path.exists(path):
            warn(f'{name}.glb is in the catalog but not on disk; the animal has fewer levels')
            break
        there.append(path)
    return there


def level_slot(gltf, level):
    """Each level is unwrapped anew and has pictures of its own, so it needs slots of its own too: under the same name the engine would put the near pictures on it."""
    return f"{gltf.get('name') or 'default'}_level{level}"


def take_levels(area, name, row, mesh, files):
    """Hangs the lighter files on the near mesh, in the way of the cast (characters.import_levels). Returns slot -> material, or {} when the engine refused: then the near mesh is as it was."""
    from bc import people_glb
    editor = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem) if hasattr(unreal, 'SkeletalMeshEditorSubsystem') else None
    if not files or not editor:
        return {}

    def only_near():
        if editor.get_lod_count(mesh) > 1:
            editor.remove_lods(mesh, list(range(1, editor.get_lod_count(mesh))))

    slots = {}
    try:
        only_near()
        for level, file in enumerate(files, 1):
            full = Glb(file)
            for g in full.list('materials'):
                slots[level_slot(g, level)] = material(area, full, dict(g, name=level_slot(g, level)), row)[0]
            # For the engine a copy without pictures and clips: it would make assets of them that nobody needs.
            plain = people_glb.Glb(file)
            for m in plain.json.get('materials', []):
                m['name'] = level_slot(m, level)
                for owner in (m, m.get('pbrMetallicRoughness', {})):
                    for key in [k for k in owner if k.endswith('Texture')]:
                        del owner[key]
            for key in ('images', 'textures', 'samplers', 'animations'):
                plain.json.pop(key, None)
            os.makedirs(WORK, exist_ok=True)
            part = os.path.join(WORK, f'{name}_level{level}.glb')
            plain.write(part)
            if editor.import_lod(mesh, level, part) != level:
                raise RuntimeError(f'level {level} was refused')
        vertices = [editor.get_num_verts(mesh, level) for level in range(editor.get_lod_count(mesh))]
        if len(vertices) != len(files) + 1 or vertices != sorted(set(vertices), reverse=True):
            raise RuntimeError(f'the levels have {vertices} vertices')
        if not unreal.BCCharacterTools.set_lod_steps(mesh, [], ANIMAL_SCREEN[:len(files)], False):
            warn(f'{name}: the lighter versions keep the distances of the engine')
        log(f'{name}: levels with {vertices} vertices')
        return slots
    except Exception as e:
        warn(f'{name}: NO LIGHTER VERSIONS, the near mesh is used at every distance ({e})')
        try:
            only_near()
        except Exception as again:
            warn(f'{name}: what was imported of them could not be removed ({again})')
        return {}


def write_animal(area, name, row, mesh, sequences):
    """DA_<name>: what the game loads. The speeds of the clips come from the catalog, in metres a second there and centimetres here."""
    wanted = row.get('clips') or {}
    if not wanted:
        return
    if not hasattr(unreal, 'BCAnimalAsset'):
        warn(f'{name}: this build has no BCAnimalAsset; build the C++ and import animals again')
        return
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', unreal.BCAnimalAsset)
    asset = mat.create(f'{area.assets}/DA_{name}', unreal.BCAnimalAsset, factory)
    clips = {}
    for clip, about in wanted.items():
        # The importer may put the name of the file or of the skeleton in front, or "Anim" behind.
        sequence = next((s for s in sequences if re.search(rf'(^|_){re.escape(clip)}(_(anim|animation|sequence))?$', s.get_name().lower())), None)
        if not sequence:
            warn(f'{name}: no clip {clip} came out of the import')
            continue
        # On the spot: the wagon moves them, not the clip.
        sequence.set_editor_property('enable_root_motion', False)
        sequence.set_editor_property('force_root_lock', False)
        keep.later(sequence)
        entry = unreal.BCAnimalClip()
        entry.set_editor_property('animation', sequence)
        entry.set_editor_property('speed', float(about.get('speed', 0.)) * 100.)
        entry.set_editor_property('loops', bool(about.get('loop', True)))
        clips[clip] = entry
    asset.set_editor_property('mesh', mesh)
    asset.set_editor_property('clips', clips)
    asset.set_editor_property('tags', [unreal.Name(str(t)) for t in row.get('tags', [])])
    forward = (row.get('hitch') or {}).get('forward')
    if forward:
        asset.set_editor_property('ahead_of_hitch', float(forward) * 100.)
    keep.later(asset)
    log(f'{name}: {len(clips)} of {len(wanted)} clips')


def import_skinned(area, glb, name, row, levels=()):
    """Animals. Every species has one skeleton, which its variants share: horse_bay and horse_grey are both 'horse'. levels: the lighter files."""
    folder = area.assets
    species = safe(row.get('skeleton') or name.split('_')[0])
    skeleton_path = f'{folder}/SKEL_{species}'
    skeleton = mat.load(skeleton_path)
    pipe = unreal.InterchangeGenericAssetsPipeline()
    for owner, values in ((pipe, dict(use_source_name_for_asset=False, asset_type_sub_folders=False)),
                          (pipe.get_editor_property('mesh_pipeline'), dict(import_static_meshes=False, import_skeletal_meshes=True, import_morph_targets=True, create_physics_asset=True, combine_skeletal_meshes_behavior=getattr(unreal.InterchangeCombineSkeletalMeshesBehavior, 'COMBINE_ALL_SKELETAL_MESHES', None))),
                          (pipe.get_editor_property('common_skeletal_meshes_and_animations_properties'), dict(skeleton=skeleton, import_only_animations=False)),
                          (pipe.get_editor_property('animation_pipeline'), dict(import_animations=True)),
                          (pipe.get_editor_property('material_pipeline'), dict(import_materials=False))):
        for k, v in values.items():
            if v is None and k != 'skeleton':
                continue
            try:
                owner.set_editor_property(k, v)
            except Exception as e:
                warn(f'{name}: import setting {k}: {e}')
    before = set(EAL.list_assets(folder, recursive=True, include_folder=False)) if EAL.does_directory_exist(folder) else set()
    p = unreal.ImportAssetParameters()
    p.set_editor_property('is_automated', True)
    p.set_editor_property('replace_existing', True)
    p.set_editor_property('override_pipelines', [unreal.SoftObjectPath(pipe.get_path_name())])
    target = f'{folder}/{name}'
    unreal.InterchangeManager.get_interchange_manager_scripted().import_asset(target, unreal.InterchangeManager.create_source_data(glb.path), p)
    slots = {g.get('name') or 'default': material(area, glb, g, row)[0] for g in glb.list('materials')}
    meshes, sequences = [], []
    for path in EAL.list_assets(folder, recursive=True, include_folder=False):
        if path in before and not path.startswith(target + '/'):
            continue
        asset = EAL.load_asset(path)
        if isinstance(asset, unreal.SkeletalMesh):
            meshes.append(asset)
        elif isinstance(asset, unreal.AnimSequence):
            sequences.append(asset)
        elif isinstance(asset, unreal.Skeleton) and not skeleton:
            EAL.rename_asset(path.split('.')[0], skeleton_path)
            skeleton = mat.load(skeleton_path)
    if not meshes:
        raise RuntimeError(f'{name}: no skinned mesh came out of the import')
    if len(meshes) == 1:
        slots.update(take_levels(area, name, row, meshes[0], levels))
    elif levels:
        warn(f'{name}: {len(meshes)} meshes instead of one, so its lighter versions have nowhere to go')
    for mesh in meshes:
        rows = list(mesh.get_editor_property('materials'))
        for m in rows:
            found = slots.get(str(m.get_editor_property('material_slot_name')))
            if found:
                m.set_editor_property('material_interface', found)
        mesh.set_editor_property('materials', rows)
        keep.later(mesh)
    write_animal(area, name, row, meshes[0], sequences)
    # Everything, not only what is marked as changed: a skeleton that came along is otherwise gone after a restart.
    keep.later_folder(folder)


def areas(root):
    return [Area(d, root) for d in sorted(os.listdir(root)) if d not in SKIP and os.path.isdir(os.path.join(root, d))]


# Raised when the numbers this file gives to one area change, so that only that area is imported again.
REVISION = dict(vehicles=2)


def loose(area, row):
    """Walls of separate bricks. Nanite drops small loose pieces first when it simplifies, and the pale mortar behind them shows as white lines and blocks. It has to keep their area, as with leaves."""
    # 'brickside' too: the 21 pieces of side walls were left out, so every seam beside them showed as a row of pale dashes (shots/app2_street_night.jpg).
    return area == 'buildings' and any(t in ('brick', 'brickside') for t in (row or {}).get('tags', []))


def signature(area, row, file, dated=False):
    """Changes when the model, its catalog row, the tables or the importer change. dated: as it was written down before 31 December 2026, with the date of the file."""
    s = os.stat(file)
    table = area.table(row)
    tables = json.dumps(table.slots, sort_keys=True, default=str)
    which = f'{s.st_size}|{int(s.st_mtime)}' if dated else keep.content(file)
    if (row or {}).get('clips'):
        # The levels are part of the animal, and its asset needs a class of the C++.
        which += ' '.join(map(keep.content, lighter(row, file))) + ('' if hasattr(unreal, 'BCAnimalAsset') else 'no asset')
    return hashlib.sha1(f'{VERSION}|{which}|{json.dumps(row, sort_keys=True, default=str)}|{tables}{REVISION.get(area.name, "")}{"loose" if loose(area.name, row) else ""}'.encode()).hexdigest()


def pictures(area):
    """Changes when a table of this area or a picture that lies beside its models changes. While it stays the same the models that stay need no second look."""
    h = hashlib.sha1(f'{VERSION}'.encode())
    for table in area.tables.values():
        h.update(json.dumps(table.slots, sort_keys=True, default=str).encode())
    for here, dirs, files in os.walk(area.dir):
        dirs.sort()
        for f in sorted(files):
            if f.lower().endswith(('.png', '.jpg', '.jpeg', '.webp', '.json')):
                h.update((f + keep.content(os.path.join(here, f))).encode())
    return h.hexdigest()[:16]


def first():
    """What stands in Grapevine and in the hands of the players; everything else comes later. Which models that are is worked out from the plan of the town, so it is never out of date."""
    from bc import interaction, slice as cut
    keep.say('Working out what Grapevine is made of')
    # What is picked up stands in no plan: without these the money of the bank was a plain box.
    names = cut.models('L_Grapevine') | interaction.wanted_models()
    log(f'{len(names)} models of buildings and things are needed for Grapevine')
    build(first=names)


def is_first(area, row, names):
    name = str(row.get('name') or '')
    if area in ('buildings', 'furniture', 'props', 'rail'):
        # Next to the plan: what the scripts and the C++ ask for by name is among the props, and there are few of them. The train comes past here as well (BCTrain.cpp).
        return name in names or area in ('props', 'rail')
    # Cars with their far, dented and burnt models: they are shot at and burn in Grapevine too.
    return True


def build(only=None, first=None):
    """only: 'props' or 'props/crate' imports just that, even if it has not changed. first: names of the models that are needed at once, the others are left for the next run."""
    try:
        with keep.together():
            _build(only, first)
    finally:
        mat.save_stamps()


def _build(only, first):
    global _surfaces
    _surfaces = None
    _textures.clear()
    _known.clear()
    if not os.path.isdir(mat.SOURCE):
        raise RuntimeError('no SourceArt folder')
    failed = [] if only else build_surfaces(first is not None)
    # Broken ones that an editor before this one has tried: named at the end, not tried again.
    broken = {} if only else parts.failures('model/')
    failed += broken.values()
    todo, stay, places, total = [], [], [], 0
    for area in areas(mat.SOURCE):
        if only and only.split('/')[0] != area.name:
            continue
        rows, seen = [], set()
        for row in area.catalog:
            f = row.get('file') or f"{area.name}/{row.get('name')}.glb"
            f = f[10:] if f.startswith('SourceArt/') else f
            # Most catalogs write "props/crate.glb", some only "crate.glb".
            file = next((p for p in (os.path.join(mat.SOURCE, f), os.path.join(area.dir, f)) if os.path.exists(p)), os.path.join(mat.SOURCE, f))
            seen.add(os.path.normcase(file))
            if row.get('lod_of'):
                # Comes in with the animal it belongs to.
                continue
            if os.path.exists(file):
                rows.append((row, file))
            elif row.get('build'):
                warn(f"{f} is not in the repository; make it with: {row['build']}")
            else:
                warn(f'{f} is in the catalog but not on disk')
        for f in sorted(os.listdir(area.dir)):
            file = os.path.join(area.dir, f)
            if f.lower().endswith('.glb') and os.path.normcase(file) not in seen:
                rows.append((dict(name=os.path.splitext(f)[0]), file))
        places.append(area)
        for row, file in rows:
            name = row.get('name') or os.path.basename(file)
            if only and '/' in only and only.split('/', 1)[1] != name or first is not None and not is_first(area.name, row, first):
                continue
            total += 1
            key = f'model/{area.name}/{name}'
            if key in broken:
                continue
            exists = EAL.does_asset_exist(f'{area.assets}/DA_{safe(name)}') or EAL.does_directory_exist(f'{area.assets}/{safe(name)}')
            mark, have = signature(area, row, file), mat.stamps().get(key)
            if have and have != mark and have == signature(area, row, file, True):
                have = mat.stamps()[key] = mark
            (stay if not only and exists and have == mark else todo).append((area, row, file, name, key, mark))
    # Pictures that several models share may have been painted again although no model has changed.
    # The first round looks through the models of Grapevine and writes that down under a name of its own: with BC_PART=town no other round follows.
    looks, noted = {} if only else {area.name: pictures(area) for area in places}, 'pictures/' if first is None else 'pictures of the first round/'
    looked = parts.was_seen()
    again = [item for item in stay if item[0].name in looks and looks[item[0].name] not in (mat.stamps().get('pictures/' + item[0].name), mat.stamps().get(noted + item[0].name)) and item[4] not in looked]
    log(f'{len(todo)} of {total} models are new or changed, {len(again)} are looked through for changed pictures')
    done, far = 0, parts.Progress('Buildings, cars and things' if not only else only, len(todo))
    with unreal.ScopedSlowTask(max(len(todo) + len(again), 1), 'Importing models') as task:
        for number, (area, row, file, name, key, mark) in enumerate(todo + again):
            task.enter_progress_frame(1, f'{area.name}: {name}')
            try:
                if number >= len(todo):
                    refresh_materials(area, row, file)
                    parts.seen(key)
                    continue
                import_model(area, row, file)
                mat.note(key, mark)
                done += 1
            except Exception as e:
                failed.append(f'{area.name}/{name}: {e}')
                if number < len(todo):
                    parts.failed(key, failed[-1])
                else:
                    parts.seen(key)
                unreal.log_error('import_art: ' + failed[-1])
            finally:
                if number < len(todo):
                    far.step()
            if number % 20 == 19:
                # Hundreds of large meshes do not fit in memory together.
                unreal.SystemLibrary.collect_garbage()
            if number + 1 < len(todo) + len(again):
                # Collecting is not enough: something in the editor keeps hold of what was imported.
                parts.done()
    for area in places:
        if area.name == 'buildings' and not (only and '/' in only):
            failed += whole_table(area)
        if area.name in looks and not failed:
            mat.note(noted + area.name, looks[area.name])
    log(f'{done} of {total} models imported, the others had not changed')
    if failed:
        raise RuntimeError(f'{len(failed)} failed: ' + ' | '.join(failed[:20]))
