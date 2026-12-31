#!/usr/bin/env python3
"""Checks the files of the ten against docs/ASSETS.md, with the code of the import and without Unreal.
  python3 Scripts/check_people.py SourceArt              the folder that holds cast/ and cast_lod/
  python3 Scripts/check_people.py SourceArt clyde bonnie only these
One line of numbers for each file, then what is wrong. Ends with 1 when something is."""
import os
import re
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Content', 'Python'))
from bc import people_glb as g  # noqa: E402

SHAPES = 'blink smile frown brow_up brow_down eyes_wide jaw_open lips_round lips_wide brow_sad lids_narrow mouth_corner_l mouth_corner_r'.split()
MOST = {'body.glb': (240000, 16), 'lod1.glb': (62000, 14), 'lod2.glb': (26000, 11), 'lod3.glb': (11000, 11)}
KNOWN = ('skin', 'eye', 'hair', 'cloth', 'wool', 'cotton', 'silk', 'nylon', 'felt', 'leather', 'teeth', 'tongue', 'metal', 'glass', 'fur')
base = lambda name: re.sub(r'([._]\d{3})+$', '', name.lower())


def read(path):
    glb = g.Glb(path)
    pieces, shapes, materials = {}, {}, {}
    for node in glb.json['nodes']:
        if 'mesh' not in node:
            continue
        mesh, name = glb.json['meshes'][node['mesh']], base(node.get('name', ''))
        names = mesh.get('extras', {}).get('targetNames', [])
        count = 0
        for part in mesh['primitives']:
            count += glb.json['accessors'][part['indices']]['count'] // 3
            materials.setdefault(base(glb.json['materials'][part['material']]['name']) if 'material' in part else '(none)', set()).add(name)
            if len(part.get('targets', ())) != len(names):
                shapes.setdefault(name, []).append('?')
        pieces[name] = count
        shapes[name] = shapes.get(name, []) + names
    skins = [sorted(glb.json['nodes'][joint].get('name', '') for joint in skin['joints']) for skin in glb.json.get('skins', ())]
    return glb, pieces, shapes, materials, skins


def check(root, who):
    wrong, near = [], None
    folder = os.path.join(root, 'cast', who)
    files = [os.path.join(folder, 'body.glb')] + [os.path.join(root, 'cast_lod', who, 'lod%d.glb' % n) for n in (1, 2, 3)]
    for path in files:
        name = os.path.basename(path)
        if not os.path.exists(path):
            wrong.append(name + ' is missing')
            continue
        try:
            glb, pieces, shapes, materials, skins = read(path)
        except Exception as error:  # noqa: BLE001
            wrong.append('%s cannot be read: %s' % (name, error))
            continue
        total, face = sum(pieces.values()), shapes.get('head', [])
        print('%-12s %-9s %7d triangles, %2d materials, %2d shapes, %2d bones, %2d pictures, %5.1f MB' % (
            who, name, total, len(materials), len(face), max([len(skin) for skin in skins] or [0]), len(glb.json.get('images', ())), os.path.getsize(path) / 1e6))
        most = MOST[name]
        if total > most[0] or len(materials) > most[1]:
            wrong.append('%s: %d triangles and %d materials, at most %d and %d' % (name, total, len(materials), *most))
        if any(len(skin) != 56 for skin in skins) or not skins:
            wrong.append('%s: bones %s instead of 56' % (name, [len(skin) for skin in skins]))
        if any('?' in names for names in shapes.values()):
            wrong.append(name + ': shapes without a name')
        for material in materials:
            if not material.startswith(KNOWN):
                wrong.append('%s: the import does not know what %s is made of' % (name, material))
        if near is None:
            near = pieces, face, materials, skins
            if sorted(face) != sorted(SHAPES):
                wrong.append('%s: shapes missing %s, unknown %s' % (name, sorted(set(SHAPES) - set(face)), sorted(set(face) - set(SHAPES))))
            for piece in ('body', 'head'):
                if piece not in pieces:
                    wrong.append('%s: no node %s' % (name, piece))
        else:
            if skins != near[3]:
                wrong.append(name + ': other bones than body.glb')
            for piece, count in pieces.items():
                if piece not in near[0]:
                    wrong.append('%s: the node %s is not in body.glb, so nobody sees it' % (name, piece))
                elif count > last.get(piece, near[0][piece]):
                    wrong.append('%s: %s has %d triangles, more than the level before (%d)' % (name, piece, count, last.get(piece, near[0][piece])))
            if set(face) - set(near[1]):
                wrong.append('%s: shapes that body.glb has not: %s' % (name, sorted(set(face) - set(near[1]))))
            if name != 'lod3.glb' and not face:
                wrong.append(name + ': the face has no shapes')
            if glb.json.get('images'):
                wrong.append(name + ': has pictures')
            for material in set(materials) - set(near[2]):
                plain = g.colour_named(path, material)
                if plain[:3] == [1.0, 1.0, 1.0]:
                    wrong.append('%s: %s is new here and has no colour of its own' % (name, material))
        last = dict(pieces)
    lights = [path for path in files[1:] if os.path.exists(path)]
    if near and lights:
        # What the import does with them.
        with tempfile.TemporaryDirectory() as place:
            full, part = os.path.join(place, 'body.glb'), os.path.join(place, 'part.glb')
            text, problems = g.prepare(files[0], full, True, lights)
            wrong += problems
            for piece in [base(node['name']) for node in g.Glb(full).json['nodes'] if 'mesh' in node]:
                sizes = [g.level_part(path, piece, full, part) for path in lights]
                if None in sizes:
                    wrong.append('the import finds no %s' % piece)
                elif 0 in sizes and piece != 'facehair' or any(b > a for a, b in zip(sizes, sizes[1:])):
                    wrong.append('%s in the lighter files: %s triangles' % (piece, ' '.join(map(str, sizes))))
    return wrong


def main():
    root = sys.argv[1] if len(sys.argv) > 1 else 'SourceArt'
    there = os.path.join(root, 'cast')
    people = sys.argv[2:] or sorted(name for name in os.listdir(there) if os.path.exists(os.path.join(there, name, 'body.glb')))
    bad = 0
    for who in people:
        for line in check(root, who):
            bad += 1
            print('  WRONG  %s: %s' % (who, line))
    print('%d people, %d things wrong' % (len(people), bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
