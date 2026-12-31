"""Prepares the GLB of a person for the importer. Plain Python: no engine, no numpy. Used by characters.py.

The engine's mesh reduction removes thin hairs first, so people went bald a few steps away. Therefore hair never goes through it:
  hair          stays as it is, for close views
  hairlevel1    a third of the strands, each 1.7 times as wide, half as many joints; under it a cap in the colour of the hair
  hairlevel2    a tenth of the strands, three times as wide, with the same cap
  facehair      brows and lashes, taken out of the head, so that the head itself can be reduced
Townspeople are one mesh with levels made by the artist, so none of that is done to them. joined(source, target) only saves them material slots.
prepare(source, target, face) writes a new file and returns what it did and what went wrong; the source is not touched.
The hair is any mesh whose name begins with hair: `hair` from assets-src/characters, `hair_<id>` from assets-src/cast. Raise VERSION when the result changes: everybody is imported again then."""
import json
import math
import re
import struct
import zlib
from array import array

VERSION = 6
# Share of the strands, width, how many joints are skipped, and how coarse the scalp is, in metres.
LEVELS = ((0.34, 1.7, 2, 0.006), (0.10, 3.0, 2, 0.011))
MANY = 20000  # triangles from which hair is worth thinning
SIZES = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
CODES = {5120: 'b', 5121: 'B', 5122: 'h', 5123: 'H', 5125: 'I', 5126: 'f'}
FACE = ('brow', 'lash')


class Glb:
    def __init__(self, path):
        with open(path, 'rb') as handle:
            data = handle.read()
        length = struct.unpack_from('<I', data, 12)[0]
        self.json = json.loads(data[20:20 + length])
        at = 20 + length
        size = struct.unpack_from('<I', data, at)[0] if at < len(data) else 0
        self.bin = bytearray(data[at + 8:at + 8 + size])

    def read(self, index):
        """accessor -> (flat array, numbers in one element)"""
        accessor = self.json['accessors'][index]
        view = self.json['bufferViews'][accessor['bufferView']]
        code, width = CODES[accessor['componentType']], SIZES[accessor['type']]
        item = struct.calcsize(code) * width
        start = view.get('byteOffset', 0) + accessor.get('byteOffset', 0)
        stride = view.get('byteStride') or item
        out = array(code)
        if stride == item:
            out.frombytes(bytes(self.bin[start:start + item * accessor['count']]))
        else:
            for k in range(accessor['count']):
                out.frombytes(bytes(self.bin[start + k * stride:start + k * stride + item]))
        return out, width

    def add(self, values, kind, normalized=False, bounds=False, indices=False):
        while len(self.bin) % 4:
            self.bin.append(0)
        raw = values.tobytes()
        self.json['bufferViews'].append({'buffer': 0, 'byteOffset': len(self.bin), 'byteLength': len(raw), 'target': 34963 if indices else 34962})
        self.bin += raw
        width = SIZES[kind]
        accessor = {'bufferView': len(self.json['bufferViews']) - 1, 'componentType': next(k for k, c in CODES.items() if c == values.typecode), 'count': len(values) // width, 'type': kind}
        if normalized:
            accessor['normalized'] = True
        if bounds and len(values):
            accessor['min'] = [min(values[k::width]) for k in range(width)]
            accessor['max'] = [max(values[k::width]) for k in range(width)]
        self.json['accessors'].append(accessor)
        return len(self.json['accessors']) - 1

    def write(self, path):
        while len(self.bin) % 4:
            self.bin.append(0)
        self.json['buffers'][0]['byteLength'] = len(self.bin)
        text = json.dumps(self.json, separators=(',', ':')).encode()
        text += b' ' * (-len(text) % 4)
        with open(path, 'wb') as handle:
            handle.write(struct.pack('<III', 0x46546C67, 2, 28 + len(text) + len(self.bin)))
            handle.write(struct.pack('<II', len(text), 0x4E4F534A) + text)
            handle.write(struct.pack('<II', len(self.bin), 0x004E4942) + self.bin)

    def material(self, primitive):
        index = primitive.get('material')
        return self.json['materials'][index]['name'].lower() if index is not None else ''

    def place(self, name, mesh, like):
        """A node for a new mesh beside the node `like`, on the same skeleton."""
        nodes = self.json['nodes']
        self.json['meshes'].append(mesh)
        node = {key: value for key, value in nodes[like].items() if key not in ('name', 'mesh', 'children')}
        node.update(name=name, mesh=len(self.json['meshes']) - 1)
        nodes.append(node)
        parent = next((n for n in nodes if like in n.get('children', ())), None)
        if parent:
            parent['children'].append(len(nodes) - 1)
        else:
            for scene in self.json.get('scenes', ()):
                if like in scene.get('nodes', ()):
                    scene['nodes'].append(len(nodes) - 1)


# ---------------------------------------------------------------- colour of the hair

def picture_mean(data):
    """Mean colour, linear, of the opaque part of an 8-bit PNG. None when it is another format."""
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        return None
    at, packed, head = 8, b'', None
    while at + 8 <= len(data):
        size, kind = struct.unpack_from('>I4s', data, at)
        chunk = data[at + 8:at + 8 + size]
        if kind == b'IHDR':
            head = struct.unpack('>IIBBBBB', chunk)
        elif kind == b'IDAT':
            packed += chunk
        at += 12 + size
    width, height, depth, colour, _, _, interlace = head
    step = {2: 3, 6: 4}.get(colour)
    if depth != 8 or interlace or not step:
        return None
    raw, line = zlib.decompress(packed), width * step
    before, total, weight = bytearray(line), [0.0, 0.0, 0.0], 0
    for y in range(height):
        start = y * (line + 1)
        mode, row = raw[start], bytearray(raw[start + 1:start + 1 + line])
        for x in range(line) if mode else ():
            left = row[x - step] if x >= step else 0
            up = before[x]
            if mode == 1:
                add = left
            elif mode == 2:
                add = up
            elif mode == 3:
                add = (left + up) >> 1
            else:
                corner = before[x - step] if x >= step else 0
                guess = left + up - corner
                a, b, c = abs(guess - left), abs(guess - up), abs(guess - corner)
                add = left if a <= b and a <= c else up if b <= c else corner
            row[x] = (row[x] + add) & 255
        before = row
        if y % 8 == 0:
            for x in range(0, line, step * 4):
                if step == 3 or row[x + 3] > 127:
                    weight += 1
                    for k in range(3):
                        value = row[x + k] / 255.0
                        total[k] += value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
    return [value / weight for value in total] if weight else None


def hair_colour(glb, index):
    material = glb.json['materials'][index].get('pbrMetallicRoughness', {})
    factor = material.get('baseColorFactor', [1, 1, 1, 1])
    mean = None
    if 'baseColorTexture' in material:
        image = glb.json['images'][glb.json['textures'][material['baseColorTexture']['index']]['source']]
        if 'bufferView' in image:
            view = glb.json['bufferViews'][image['bufferView']]
            start = view.get('byteOffset', 0)
            mean = picture_mean(bytes(glb.bin[start:start + view['byteLength']]))
        mean = mean or [0.035, 0.022, 0.014]
    return [a * b for a, b in zip(mean or [1, 1, 1], factor)]


# ---------------------------------------------------------------- strands

def strands(glb, primitive):
    """Ribbons of two points a joint: [[(a, b), (a, b), ...], ...] from the root on. Anything else in the mesh is left out and counted."""
    index, _ = glb.read(primitive['indices'])
    uv, _ = glb.read(primitive['attributes']['TEXCOORD_0'])
    count = len(uv) // 2
    parent = list(range(count))

    def top(k):
        while parent[k] != k:
            parent[k] = parent[parent[k]]
            k = parent[k]
        return k
    for t in range(0, len(index), 3):
        a = top(index[t])
        for other in (index[t + 1], index[t + 2]):
            b = top(other)
            if a != b:
                parent[b] = a
    groups = {}
    for k in range(count):
        groups.setdefault(top(k), []).append(k)
    found, odd = [], 0
    for members in groups.values():
        rings = {}
        for k in members:
            rings.setdefault(round(uv[2 * k + 1] * 4096), []).append(k)
        # The root lies at v = 1.
        rows = [sorted(rings[v], key=lambda k: uv[2 * k]) for v in sorted(rings, reverse=True)]
        if len(rows) >= 2 and all(len(row) == 2 for row in rows):
            found.append(rows)
        else:
            odd += 1
    return found, odd


def attributes_of(glb, primitive):
    wanted = ('POSITION', 'NORMAL', 'TEXCOORD_0', 'JOINTS_0', 'WEIGHTS_0', 'JOINTS_1', 'WEIGHTS_1')
    return {name: glb.read(primitive['attributes'][name]) + (glb.json['accessors'][primitive['attributes'][name]].get('normalized', False),) for name in wanted if name in primitive['attributes']}


def store(glb, columns, like, faces, material):
    kinds = {1: 'SCALAR', 2: 'VEC2', 3: 'VEC3', 4: 'VEC4'}
    attributes = {name: glb.add(values, kinds[like[name][1]], like[name][2], bounds=name == 'POSITION') for name, values in columns.items()}
    return {'attributes': attributes, 'indices': glb.add(array('I', faces), 'SCALAR', indices=True), 'material': material, 'mode': 4}


def thinned(glb, primitive, ribbons, share, wide, skip):
    source = attributes_of(glb, primitive)
    columns = {name: array(values.typecode) for name, (values, _, _) in source.items()}
    faces, made = [], 0
    step = 0.6180339887
    for number, rows in enumerate(ribbons):
        # Spread evenly over the head, whatever order they come in; the same ones every time.
        if (number * step) % 1.0 >= share:
            continue
        kept = rows[:-1:skip] + [rows[-1]]
        for ring, (a, b) in enumerate(kept):
            place = source['POSITION'][0]
            for k, sign in ((a, 1.0), (b, -1.0)):
                for name, (values, width, _) in source.items():
                    if name == 'POSITION':
                        for axis in range(3):
                            middle = (place[3 * a + axis] + place[3 * b + axis]) * 0.5
                            half = (place[3 * a + axis] - place[3 * b + axis]) * 0.5
                            columns[name].append(middle + sign * half * wide)
                    else:
                        columns[name].extend(values[width * k:width * (k + 1)])
            if ring:
                now = made + 2 * ring
                faces += (now - 2, now - 1, now + 1, now - 2, now + 1, now)
        made += 2 * len(kept)
    return store(glb, columns, source, faces, primitive['material']) if faces else None


def four_bones(source):
    """Drops the second set of bones: all parts of one mesh then have the same attributes."""
    if 'JOINTS_1' not in source:
        return source
    source = {name: entry for name, entry in source.items() if name not in ('JOINTS_1', 'WEIGHTS_1')}
    weights, width, flag = source['WEIGHTS_0']
    weights = array(weights.typecode, weights)
    full = 1.0 if weights.typecode == 'f' else 255 if weights.typecode == 'B' else 65535
    for k in range(0, len(weights), 4):
        total = sum(weights[k:k + 4])
        if total and total != full:
            share = [value * full / total for value in weights[k:k + 4]]
            if weights.typecode != 'f':
                share = [int(value) for value in share]
                share[0] += full - sum(share)
            weights[k:k + 4] = array(weights.typecode, share)
    source['WEIGHTS_0'] = (weights, width, flag)
    return source


def under_hair(glb, skin, hair, ribbons):
    """Triangles of the skin of the head where hair grows on all sides. Before the hairline all roots lie on one side, so it ends where the
    hair does."""
    place = glb.read(skin['attributes']['POSITION'])[0]
    roots = glb.read(hair['attributes']['POSITION'])[0]
    cell = reach = 0.012
    grid = {}
    for rows in ribbons:
        a, b = rows[0]
        point = [(roots[3 * a + k] + roots[3 * b + k]) * 0.5 for k in range(3)]
        grid.setdefault(tuple(int(math.floor(v / cell)) for v in point), []).append(point)
    around = [(x, y, z) for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1)]
    covered = bytearray(len(place) // 3)
    for k in range(len(covered)):
        here = place[3 * k:3 * k + 3]
        home = [int(math.floor(v / cell)) for v in here]
        count, middle = 0, [0.0, 0.0, 0.0]
        for dx, dy, dz in around:
            for p in grid.get((home[0] + dx, home[1] + dy, home[2] + dz), ()):
                away = (p[0] - here[0], p[1] - here[1], p[2] - here[2])
                if away[0] ** 2 + away[1] ** 2 + away[2] ** 2 < reach * reach:
                    count += 1
                    middle = [m + v for m, v in zip(middle, away)]
        # At a straight edge the middle of the roots lies 0.42 of the reach away.
        covered[k] = count > 3 and math.sqrt(sum(v * v for v in middle)) / count < reach * 0.42
    index = glb.read(skin['indices'])[0]
    return [corner for t in range(0, len(index), 3) if covered[index[t]] and covered[index[t + 1]] and covered[index[t + 2]] for corner in index[t:t + 3]]


def scalp(glb, skin, corners, coarse, material):
    """That skin, lifted a little and made of larger triangles: what is seen between the strands is hair in shadow and not a bald head."""
    source = four_bones(attributes_of(glb, skin))
    place, normal = source['POSITION'][0], source['NORMAL'][0]
    # Points that share a cell become one. The side they face counts too, or an ear would be glued to the head.
    cells, cell_of = {}, {}
    for k in corners:
        if k not in cell_of:
            key = tuple(int(math.floor(place[3 * k + axis] / coarse)) for axis in range(3)) + tuple(normal[3 * k + axis] > 0 for axis in range(3))
            cell_of[k] = key
            cells.setdefault(key, []).append(k)
    columns = {name: array(values.typecode) for name, (values, _, _) in source.items()}
    number = {}
    for key, members in cells.items():
        number[key] = len(number)
        way = [sum(normal[3 * k + axis] for k in members) for axis in range(3)]
        size = math.sqrt(sum(v * v for v in way)) or 1.0
        way = [v / size for v in way]
        for name, (values, width, _) in source.items():
            if name == 'POSITION':
                columns[name].extend([sum(place[3 * k + axis] for k in members) / len(members) + way[axis] * 0.0016 for axis in range(3)])
            elif name == 'NORMAL':
                columns[name].extend(way)
            else:
                columns[name].extend(values[width * members[0]:width * (members[0] + 1)])
    faces, seen = [], set()
    for t in range(0, len(corners), 3):
        a, b, c = (number[cell_of[k]] for k in corners[t:t + 3])
        if a != b and b != c and a != c and tuple(sorted((a, b, c))) not in seen:
            seen.add(tuple(sorted((a, b, c))))
            faces += (a, b, c)
    return store(glb, columns, source, faces, material) if faces else None


# ---------------------------------------------------------------- one part

def single(source, name, target):
    """Writes a file with one mesh of the source and the whole skeleton: a level of detail for one asset. False when the source has no such mesh. source: a path, or a file that is open."""
    glb = source if isinstance(source, Glb) else Glb(source)
    nodes = glb.json['nodes']
    keep = next((k for k, node in enumerate(nodes) if 'mesh' in node and node.get('name', '').lower() == name), None)
    if keep is None:
        return False
    gone = {k for k, node in enumerate(nodes) if 'mesh' in node and k != keep}
    # The numbers of the nodes stay, because joints refer to them; the others just hang nowhere any more.
    for k in gone:
        nodes[k] = {'name': 'unused_%d' % k}
    for owner in nodes + glb.json.get('scenes', []):
        key = 'children' if 'children' in owner else 'nodes' if 'nodes' in owner else None
        if key:
            owner[key] = [k for k in owner[key] if k not in gone]
            if key == 'children' and not owner[key]:
                del owner[key]
    glb.write(target)
    return True


# ---------------------------------------------------------------- the artists' own lighter levels of a person in pieces

def plain_part(name):
    """Blender and the importer put numbers behind names that exist twice: outfit_suit_jacket.001, outfit_suit_jacket_001."""
    return re.sub(r'[._]\d{3}$', '', str(name).lower())


def has_piece(path, name):
    """Has this file a mesh of that name?"""
    return any('mesh' in node and plain_part(node.get('name', '')) == plain_part(name) for node in Glb(path).json.get('nodes', ()))


def colour_named(path, name):
    """The plain colour of a material, or None."""
    for material in Glb(path).json.get('materials', ()):
        if re.sub(r'([._]\d{3})+$', '', material.get('name', '').lower()) == name:
            return material.get('pbrMetallicRoughness', {}).get('baseColorFactor', [1.0, 1.0, 1.0, 1.0])
    return None


def graft(glb, other, name, like):
    """Takes the mesh `name` of another file over, beside the node `like`, on the skeleton that is here. Materials of the same name are shared, new ones come along with their plain
    colour. False when the other file has none, or uses a bone that is not here."""
    node = next((n for n in other.json['nodes'] if 'mesh' in n and plain_part(n.get('name', '')) == name), None)
    if node is None or 'skin' not in node or 'skin' not in glb.json['nodes'][like]:
        return False
    bones = lambda file, skin: [file.json['nodes'][joint].get('name', '') for joint in file.json['skins'][skin]['joints']]
    here = {bone: number for number, bone in enumerate(bones(glb, glb.json['nodes'][like]['skin']))}
    there = bones(other, node['skin'])
    parts = []
    for part in other.json['meshes'][node['mesh']]['primitives']:
        columns = attributes_of(other, part)
        values = {key: column[0] for key, column in columns.items()}
        for key in ('JOINTS_0', 'JOINTS_1'):
            if key in values:
                if any(there[joint] not in here for joint in set(values[key])):
                    return False
                values[key] = array(values[key].typecode, [here[there[joint]] for joint in values[key]])
        material = other.json['materials'][part['material']] if 'material' in part else {'name': 'cloth_shell'}
        index = next((k for k, own in enumerate(glb.json['materials']) if own.get('name') == material.get('name')), None)
        if index is None:
            look = {key: value for key, value in material.get('pbrMetallicRoughness', {}).items() if not key.endswith('Texture')}
            glb.json['materials'].append({'name': material.get('name', 'cloth_shell'), 'doubleSided': bool(material.get('doubleSided')), 'pbrMetallicRoughness': look})
            index = len(glb.json['materials']) - 1
        parts.append(store(glb, values, columns, other.read(part['indices'])[0], index))
    glb.place(name, {'name': name, 'primitives': parts}, like)
    return bool(parts)


def level_part(level, name, full, target):
    """Writes the piece `name` of one lighter level. level: the path of lod1.glb and so on, full: the prepared file of the whole person.
    Returns its triangles; 0 when the level leaves it out, because brows, lashes or a tongue are not seen from there. An asset must have something at every level, so it
    then gets one triangle of a tenth of a millimetre inside of the full piece. None when not even the full person has it."""
    glb = Glb(level)
    face_apart(glb)
    node = next((n for n in glb.json['nodes'] if 'mesh' in n and plain_part(n.get('name', '')) == plain_part(name)), None)
    if node is not None:
        count = sum(glb.json['accessors'][p['indices']]['count'] // 3 for p in glb.json['meshes'][node['mesh']]['primitives'] if 'indices' in p)
        if count and single(glb, node['name'].lower(), target):
            return count
    glb = Glb(full)
    node = next((n for n in glb.json['nodes'] if 'mesh' in n and plain_part(n.get('name', '')) == plain_part(name)), None)
    if node is None:
        return None
    mesh = glb.json['meshes'][node['mesh']]
    part = mesh['primitives'][0]
    columns = attributes_of(glb, part)
    corners = glb.read(part['indices'])[0][:3]
    kept = {key: array(values.typecode, [v for c in corners for v in values[corners[0] * width:corners[0] * width + width]]) for key, (values, width, _) in columns.items()}
    for corner, (axis, sign) in enumerate(((0, 1), (1, 1), (2, 1))):
        kept['POSITION'][corner * 3 + axis] += sign * 0.0001
    # Without the old numbers, which are most of the file.
    fresh = {key: glb.read(skin['inverseBindMatrices']) for key, skin in enumerate(glb.json.get('skins', ())) if 'inverseBindMatrices' in skin}
    glb.json['bufferViews'], glb.json['accessors'], glb.bin = [], [], bytearray()
    for key, (values, _) in fresh.items():
        glb.json['skins'][key]['inverseBindMatrices'] = glb.add(values, 'MAT4')
    glb.json['meshes'] = [dict(name=mesh.get('name', name), primitives=[store(glb, kept, columns, [0, 1, 2], part['material'])])]
    for key in ('images', 'textures', 'animations'):
        glb.json.pop(key, None)
    for material in glb.json['materials']:
        for owner in (material, material.get('pbrMetallicRoughness', {})):
            for key in [key for key in owner if key.endswith('Texture')]:
                del owner[key]
    for other in glb.json['nodes']:
        if 'mesh' in other:
            if other is node:
                other['mesh'] = 0
            else:
                del other['mesh']
                other.pop('skin', None)
    single(glb, node['name'].lower(), target)
    return 0


# ---------------------------------------------------------------- townspeople: one mesh, few slots

PLAIN = 'teeth_plain'  # the word teeth keeps the material that comes with the file, see characters.kind_of


def plain_names(glb):
    """Materials of one colour that need no slot of their own: lashes, brows, teeth, gums, a pencil. Metal shines and lenses are clear, so they stay."""
    found = []
    for material in glb.json.get('materials', []):
        look = material.get('pbrMetallicRoughness', {})
        if 'baseColorTexture' not in look and look.get('metallicFactor', 1) < 0.5 and material.get('alphaMode', 'OPAQUE') == 'OPAQUE':
            found.append(material['name'].lower())
    return sorted(found)


def swatches(colours):
    """A PNG with one square for each colour (linear), side by side. Large squares, so that the smaller sizes of the picture do not mix them."""
    side = 32
    code = [bytes(int(round(255 * (v * 12.92 if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055))) for v in (min(max(c, 0.0), 1.0) for c in colour[:3])) for colour in colours]
    # The importer refuses a picture whose size is not a power of two, so the squares share a width that is one.
    wide = side
    while wide < side * len(code):
        wide *= 2
    line = b'\0' + b''.join(code[x * len(code) // wide] for x in range(wide))

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    head = struct.pack('>IIBBBBB', wide, side, 8, 2, 0, 0, 0)
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(line * side)) + chunk(b'IEND', b'')


def welded(glb, parts, names, material):
    """Several parts of one mesh as one, each pointing at its own square of the picture. None when they do not fit together."""
    columns = [dict() for _ in range(1 + len(parts[0].get('targets', [])))]
    faces, made = array('I'), 0
    for part in parts:
        sets = [part['attributes']] + part.get('targets', [])
        if len(sets) != len(columns):
            return None
        count = glb.json['accessors'][part['attributes']['POSITION']]['count']
        for column, chosen in zip(columns, sets):
            if made and set(chosen) != set(column):
                return None
            for name, index in chosen.items():
                values, width = glb.read(index)
                if name == 'TEXCOORD_0':
                    middle = (names.index(glb.material(part)) + 0.5) / len(names)
                    values = array('f', [middle, 0.5] * count)
                kept = column.setdefault(name, (array(values.typecode), width, glb.json['accessors'][index].get('normalized', False)))
                if kept[0].typecode != values.typecode or kept[1] != width:
                    return None
                kept[0].extend(values)
        faces.extend(array('I', (corner + made for corner in glb.read(part['indices'])[0])) if 'indices' in part else array('I', range(made, made + count)))
        made += count
    kinds = {1: 'SCALAR', 2: 'VEC2', 3: 'VEC3', 4: 'VEC4'}
    stored = [{name: glb.add(values, kinds[width], flag, bounds=name == 'POSITION') for name, (values, width, flag) in column.items()} for column in columns]
    whole = {'attributes': stored[0], 'indices': glb.add(faces, 'SCALAR', indices=True), 'material': material, 'mode': 4}
    if len(stored) > 1:
        whole['targets'] = stored[1:]
    return whole


def joined(source, target, names=None, pictures=True):
    """All parts of one colour become one part with one small picture, and the clear film over the eyes goes: it is a hundredth of the look and a
    see-through part in every person of the crowd. The meshes stay apart in the file; the importer joins them, because only the head has expressions.
    names: plain_names of the full person, for the lighter levels, so that they point at the same squares.
    pictures=False leaves out all pictures but the small one: for people whose materials are there already. Returns how many slots are left."""
    glb = Glb(source)
    table = glb.json
    materials = table['materials']
    full = names is None
    names = plain_names(glb) if full else names
    index = None
    if names:
        plain = {'name': PLAIN, 'pbrMetallicRoughness': {'baseColorFactor': [1.0, 1.0, 1.0, 1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.45}}
        colour = {material['name'].lower(): material.get('pbrMetallicRoughness', {}).get('baseColorFactor', [1, 1, 1, 1]) for material in materials}
        materials.append(plain)
        index = len(materials) - 1
    for mesh in table['meshes']:
        parts = [part for part in mesh['primitives'] if not glb.material(part).startswith('eye_wet')]
        flat = [part for part in parts if glb.material(part) in names]
        whole = welded(glb, flat, names, index) if flat else None
        if whole:
            parts = [part for part in parts if part not in flat] + [whole]
        if parts:
            mesh['primitives'] = parts
    if not pictures:
        table['images'], table['textures'] = [], []
        for number, material in enumerate(materials):
            if 'baseColorTexture' in material.get('pbrMetallicRoughness', {}):
                material['pbrMetallicRoughness']['baseColorFactor'] = [0.5, 0.5, 0.01 * number, 1.0]  # no two alike, or the importer may take them for one
            for owner in (material, material.get('pbrMetallicRoughness', {})):
                for key in [key for key in owner if key.endswith('Texture')]:
                    del owner[key]
    if full and names:
        raw = swatches([colour[name] for name in names])
        while len(glb.bin) % 4:
            glb.bin.append(0)
        table['bufferViews'].append({'buffer': 0, 'byteOffset': len(glb.bin), 'byteLength': len(raw)})
        glb.bin += raw
        table.setdefault('images', []).append({'name': PLAIN + '_base', 'mimeType': 'image/png', 'bufferView': len(table['bufferViews']) - 1})
        table.setdefault('textures', []).append({'source': len(table['images']) - 1})
        plain['pbrMetallicRoughness']['baseColorTexture'] = {'index': len(table['textures']) - 1}
    for key in ('images', 'textures'):
        if key in table and not table[key]:
            del table[key]
    # Materials that nothing uses any more would become assets.
    used = sorted({part['material'] for mesh in table['meshes'] for part in mesh['primitives'] if 'material' in part})
    table['materials'] = [materials[k] for k in used]
    for mesh in table['meshes']:
        for part in mesh['primitives']:
            if 'material' in part:
                part['material'] = used.index(part['material'])
    glb.write(target)
    return len(used)


# ---------------------------------------------------------------- the file

def is_hair(name):
    return name.startswith('hair') and not name.startswith('hairlevel') and not any(word in name for word in FACE)


def face_apart(glb):
    """Takes brows and lashes out of the head as a mesh of their own, facehair. True when there were some."""
    nodes = glb.json.get('nodes', [])
    head = next((k for k, node in enumerate(nodes) if 'mesh' in node and node.get('name', '').lower() == 'head'), None)
    if head is None:
        return False
    mesh = glb.json['meshes'][nodes[head]['mesh']]
    parts = mesh['primitives']
    fine = [part for part in parts if any(word in glb.material(part) for word in FACE)]
    if not fine or len(fine) == len(parts):
        return False
    mesh['primitives'] = [part for part in parts if part not in fine]
    extra = {key: value for key, value in mesh.items() if key not in ('name', 'primitives')}
    glb.place('facehair', dict(extra, name='facehair', primitives=fine), head)
    return True


def prepare(source, target, face=True, levels=()):
    """face: take brows and lashes out of the head. levels: the artist's own lighter files. Their hairlevel1 and hairlevel2 are taken as they are; only when there are no such files the hair is
    thinned here. Returns a line for the log and a list of problems."""
    glb = Glb(source)
    meshes, nodes, notes, problems = glb.json.get('meshes', []), glb.json.get('nodes', []), [], []
    # By the name of the node: Blender may number the mesh below it (body.001).
    named = {node.get('name', '').lower(): k for k, node in enumerate(nodes) if 'mesh' in node}

    head = named.get('head')
    skin = None
    if head is not None:
        skin = next((part for part in meshes[nodes[head]['mesh']]['primitives'] if 'skin' in glb.material(part)), None)
        if face and face_apart(glb):
            notes.append('brows and lashes apart')

    level_parts = [[] for _ in LEVELS]
    beside = None
    for name, node in named.items():
        if levels or not is_hair(name):
            continue
        for part in meshes[nodes[node]['mesh']]['primitives']:
            size = glb.json['accessors'][part['indices']]['count'] // 3
            if size < MANY:
                continue
            ribbons, odd = strands(glb, part) if 'material' in part and 'TEXCOORD_0' in part['attributes'] else ([], 0)
            if len(ribbons) < 500 or odd > len(ribbons) * 0.2:
                problems.append('%s has %d triangles and is not made of ribbons (%d found, %d other pieces): no lighter hair' % (name, size, len(ribbons), odd))
                continue
            corners, material = [], None
            if skin:
                # Darker than the hair: it lies in its shadow.
                colour = [value * 0.28 for value in hair_colour(glb, part['material'])]
                glb.json['materials'].append({'name': 'cloth_scalp_hidden', 'doubleSided': True, 'pbrMetallicRoughness': {'baseColorFactor': colour + [1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.95}})
                material = len(glb.json['materials']) - 1
                corners = under_hair(glb, skin, part, ribbons)
            if not corners:
                problems.append('%s: no scalp found below the hair' % name)
            for place, (share, wide, skip, coarse) in zip(level_parts, LEVELS):
                cap = scalp(glb, skin, corners, coarse, material) if corners else None
                place += [p for p in (thinned(glb, part, ribbons, share, wide, skip), cap) if p]
            beside = node
            notes.append('%s: %d strands, thinned twice%s' % (name, len(ribbons), ', with a scalp' if corners else ''))
    if beside is not None:
        for level, parts in enumerate(level_parts, 1):
            glb.place('hairlevel%d' % level, {'name': 'hairlevel%d' % level, 'primitives': parts}, beside)
    hair = next((node for name, node in named.items() if is_hair(name)), None)
    for level, file in enumerate(levels, 1):
        # Or the lighter file has the hair under its own name: then it is a level of the hair like every other piece.
        if hair is not None and graft(glb, Glb(file), 'hairlevel%d' % level, hair):
            notes.append('hairlevel%d of the artist' % level)
    glb.write(target)
    return ', '.join(notes) or 'nothing to prepare', problems


if __name__ == '__main__':
    import sys
    print(prepare(sys.argv[1], sys.argv[2]))
