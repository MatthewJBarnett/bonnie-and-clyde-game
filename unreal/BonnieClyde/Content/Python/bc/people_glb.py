"""Prepares the GLB of a person for the importer. Plain Python: no engine, no numpy. Used by characters.py.

The engine's mesh reduction removes thin hairs first, so people went bald a few steps away. Therefore hair never goes through it:
  hair          stays as it is, for close views
  hairlevel1    a third of the strands, each 1.7 times as wide, half as many joints; under it a cap in the colour of the hair
  hairlevel2    a tenth of the strands, three times as wide, with the same cap
  facehair      brows and lashes, taken out of the head, so that the head itself can be reduced
prepare(source, target, face) writes a new file; the source is not touched. Raise VERSION when the result changes: everybody is imported again then."""
import json
import math
import struct
import zlib
from array import array

VERSION = 2
# Share of the strands, width, how many joints are skipped.
LEVELS = ((0.34, 1.7, 2), (0.10, 3.0, 2))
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


def scalp(glb, skin, hair, ribbons, material):
    """The skin of the head wherever hair grows, lifted a little: what is seen between the strands is hair in shadow and not a bald head."""
    source = attributes_of(glb, skin)
    place, normal = source['POSITION'][0], source['NORMAL'][0]
    roots, _ = glb.read(hair['attributes']['POSITION'])
    cell, reach = 0.011, 0.011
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
        for dx, dy, dz in around:
            if any((p[0] - here[0]) ** 2 + (p[1] - here[1]) ** 2 + (p[2] - here[2]) ** 2 < reach * reach for p in grid.get((home[0] + dx, home[1] + dy, home[2] + dz), ())):
                covered[k] = 1
                break
    index, _ = glb.read(skin['indices'])
    columns = {name: array(values.typecode) for name, (values, _, _) in source.items()}
    number, faces = {}, []
    for t in range(0, len(index), 3):
        corners = index[t:t + 3]
        if not all(covered[k] for k in corners):
            continue
        for k in corners:
            if k not in number:
                number[k] = len(number)
                for name, (values, width, _) in source.items():
                    if name == 'POSITION':
                        columns[name].extend(array('f', [place[3 * k + axis] + normal[3 * k + axis] * 0.0016 for axis in range(3)]))
                    else:
                        columns[name].extend(values[width * k:width * (k + 1)])
            faces.append(number[k])
    return store(glb, columns, source, faces, material) if faces else None


# ---------------------------------------------------------------- the file

def prepare(source, target, face=True):
    """face: take brows and lashes out of the head. Returns a line for the log. Files without hair to thin or brows to take out are copied as they are."""
    glb = Glb(source)
    meshes, nodes, notes = glb.json.get('meshes', []), glb.json.get('nodes', []), []
    node_of = {node['mesh']: k for k, node in enumerate(nodes) if 'mesh' in node}
    by_name = {mesh.get('name', '').lower(): k for k, mesh in enumerate(meshes)}

    head = by_name.get('head')
    if face and head is not None and head in node_of:
        parts = meshes[head]['primitives']
        fine = [part for part in parts if any(word in glb.material(part) for word in FACE)]
        if fine and len(fine) < len(parts):
            meshes[head]['primitives'] = [part for part in parts if part not in fine]
            extra = {key: value for key, value in meshes[head].items() if key not in ('name', 'primitives')}
            glb.place('facehair', dict(extra, name='facehair', primitives=fine), node_of[head])
            notes.append('brows and lashes apart')

    hair = by_name.get('hair')
    if hair is not None and hair in node_of:
        for part in list(meshes[hair]['primitives']):
            if glb.json['accessors'][part['indices']]['count'] // 3 < MANY or 'material' not in part:
                continue
            ribbons, odd = strands(glb, part)
            if len(ribbons) < 500 or odd > len(ribbons) * 0.2:
                notes.append('hair is not made of ribbons, left as it is')
                continue
            skin = next((p for p in meshes[head]['primitives'] if 'skin' in glb.material(p)), None) if head is not None else None
            cap = None
            if skin:
                colour = [value * 0.7 for value in hair_colour(glb, part['material'])]
                glb.json['materials'].append({'name': 'cloth_scalp_hidden', 'doubleSided': True, 'pbrMetallicRoughness': {'baseColorFactor': colour + [1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.75}})
                cap = scalp(glb, skin, part, ribbons, len(glb.json['materials']) - 1)
            for level, (share, wide, skip) in enumerate(LEVELS, 1):
                thin = thinned(glb, part, ribbons, share, wide, skip)
                name = 'hairlevel%d' % level
                glb.place(name, {'name': name, 'primitives': [p for p in (thin, cap) if p]}, node_of[hair])
            notes.append('%d strands, thinned twice%s' % (len(ribbons), ', with a scalp' if cap else ''))
            break
    glb.write(target)
    return ', '.join(notes) or 'nothing to prepare'


if __name__ == '__main__':
    import sys
    print(prepare(sys.argv[1], sys.argv[2]))
