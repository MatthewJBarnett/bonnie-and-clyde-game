"""Hangs the brands of docs/BRANDS.md in the open map: billboards, rhyming boards, posters, tins, graves, scribbles. Reads Content/Data/brand_placements.json.

What hangs where is decided offline by tools/worldgen/brands.py; nothing is decided here. bc/world.py calls populate() after the towns. Safe to run again: it removes what it made before.
From the console, one town only:  from bc import brands; brands.populate(town='grapevine')
The names of the shops themselves are pieces of the houses (world_buildings_pieces.brand_board); they ask material() for their page.

Each picture is a thin box that shows its piece of a page (master Signs, five numbers for each instance). All boxes of one page within 128 m are one component.
Signs that change have a component of their own, tagged BCSign.<id>; what they say when is `changing` in the same file (docs/unreal/brands.md)."""
import json
import math
import os
import re

import unreal

from bc import materials as mat
from bc import world_buildings

TAG = 'BCGenerated:brands'
TEXTURES = '/Game/Generated/World/Buildings/Textures'
MATERIALS = '/Game/Generated/World/Buildings/Materials'
CELL = 12800.0
# Centimetres: how far the pictures of each layer are drawn. 0 = as far as the cell is loaded.
CULL = dict(far=0.0, street=16000.0, small=6000.0, inside=2600.0)
GAS = dict(gold='neon_gold', red='neon_red', rose='neon_red', blue='neon_blue', green='neon_green', white='neon_blue')
_data = None
_made = {}


def log(text):
    unreal.log('brands: ' + text)


def read():
    global _data
    if _data is None:
        path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', 'brand_placements.json')
        if not os.path.exists(path):
            raise RuntimeError(path + ' is missing. Run tools/worldgen/brands.py')
        with open(path, encoding='utf-8') as f:
            _data = json.load(f)
    return _data


def page_file(page):
    """(picture, painted straight on the wall?) of a page. The names of shops may be on pages that no loose sign uses."""
    row = read()['pages'].get(page)
    if row:
        return os.path.join(mat.SOURCE, 'brands', *row['file'].split('/')), row['painted']
    family, _, number = page.rpartition('_')
    painted = family not in ('boards', 'gate')
    return os.path.join(mat.SOURCE, 'brands', 'signs', 'T_%s_%s_BC.%s' % (family, number, 'png' if painted else 'jpg')), painted


def fleet_pages():
    """Pages with names for the doors of vans, for engines and boxcars."""
    data = read()
    return {data['art'][r['a']]['page'] for rows in data.get('fleet', {}).values() for r in rows if r['a'] in data['art']}


def material(page):
    """MI_Signs_<page>, made when it is asked for the first time. None when the picture has not been drawn on this computer."""
    if page in _made:
        return _made[page]
    file, painted = page_file(page)
    out = None
    if os.path.exists(file):
        name = 'T_Signs_' + page
        have = mat.load('%s/%s' % (TEXTURES, name))
        if not have or mat.stamp_changed('brands/' + page, file):
            have = mat.import_texture(file, TEXTURES, name, 'color', max_size=4096)
            mat.stamp_done('brands/' + page, file)
        # Paper and iron are whole; paint on brick has gone in places, and the drawings show that already.
        wear = 0.12 if painted else 0.05 if page.startswith(('bb_', 'films', 'elections', 'bills', 'handbills', 'windowcards', 'labels', 'calendars', 'pictures', 'cards', 'money', 'matchbooks', 'ads', 'comics')) else 0.2
        size = max(1024, have.blueprint_get_size_x())
        out = mat.sign_page(page, have, painted=painted, wear=wear, texels=size)
        if page in fleet_pages():
            mat.sign_page(page, have, painted=painted, wear=wear, texels=size, moving=True)
    else:
        unreal.log_warning('brands: no picture %s; render jobs 10 and 11 of docs/RENDER_JOBS.md make it' % file)
    _made[page] = out
    return out


def build():
    """All pages, so that a game without the map has them too (the newspaper uses some)."""
    pages = read()['pages']
    missing = [p for p in sorted(pages) if material(p) is None]
    log('%d pages of pictures, %d not drawn here' % (len(pages) - len(missing), len(missing)))


class Cell:
    """Everything of one square of the map, one layer, in one actor."""

    def __init__(self, maker, key):
        self.maker, self.key, self.groups, self.single = maker, key, {}, []
        self.base = None

    def add(self, mesh, materials, x, y, z, yaw, pitch, scale, data=(), group=None, tag=None, shadow=False, cull=0.0, collision=None):
        if self.base is None:
            self.base = (x, y, z)
        at = unreal.Transform(location=unreal.Vector(x - self.base[0], y - self.base[1], z - self.base[2]), rotation=unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw), scale=unreal.Vector(*scale))
        key = (mesh.get_path_name(), tuple(m.get_path_name() if m else '' for m in materials), group or '', tag or '', shadow, cull, collision or '', len(data))
        row = self.groups.setdefault(key, (mesh, materials, [], []))
        row[2].append(at)
        row[3].extend(float(v) for v in data)

    def build(self):
        (i, j, layer) = self.key
        if not self.groups:
            return 0
        inside = layer == 'inside'
        part = self.maker.builder.spawn(unreal.BCBuildingPart, unreal.Transform(location=unreal.Vector(*self.base)), 'Brands_%s_%d_%d' % (layer, i, j), 'brands', inside)
        part.set_editor_property('tags', [unreal.Name(t) for t in (TAG, *(['BCChunk:' + self.maker.chunk] if self.maker.chunk else []))])
        part.set_editor_property('layer', unreal.BCBuildingLayer.INTERIOR if inside else unreal.BCBuildingLayer.YARD)
        part.set_editor_property('habit', unreal.BCLampHabit.BAR)
        for (_, _, group, tag, shadow, cull, collision, floats), (mesh, materials, transforms, data) in sorted(self.groups.items(), key=lambda q: q[0]):
            o = unreal.BCPieceOptions()
            o.set_editor_property('group', group or 'None')
            o.set_editor_property('collision', collision or 'None')
            o.set_editor_property('tags', [unreal.Name(t) for t in tag.split(' ') if t])
            o.set_editor_property('cull_distance', cull)
            o.set_editor_property('cast_shadow', shadow)
            if floats:
                o.set_editor_property('piece_floats', floats)
                o.set_editor_property('piece_data', data)
            component = part.add_pieces(mesh, transforms, o, materials)
            if component and 'BCSignEmpty' in tag:
                component.set_visibility(False)
        return len(self.groups)


class Maker:
    def __init__(self, wanted, chunk=None):
        self.chunk = chunk
        pieces = world_buildings.world_buildings_pieces
        self.assets = world_buildings.Assets(world_buildings.imported(pieces.Catalog()))
        self.builder = world_buildings.Builder(self.assets)
        self.data, self.wanted, self.cells, self.lost = read(), wanted, {}, {}
        self.cube = self.assets.cube

    def cell(self, r):
        key = (int(r['x'] // CELL), int(r['y'] // CELL), r['l'])
        return self.cells.setdefault(key, Cell(self, key))

    def picture(self, r, art, w=None, h=None, tag=None):
        """r: a row of the file, x y z the middle of its back."""
        a = self.data['art'][art]
        m = material(a['page'])
        if m is None:
            self.lost[a['page']] = self.lost.get(a['page'], 0) + 1
            return
        w, h, d = w or r['w'], h or r['h'], max(r.get('d', 0.4), 0.2)
        yaw, pitch = r['yaw'], r.get('p', 0.0)
        rect = r.get('cut') or a['rect']
        cell, cull = self.cell(r), CULL[r['l']]
        if r.get('g') in ('tin', 'bottle'):
            self.tin(cell, m, r, rect, w, h, d, cull)
            return
        if pitch > 89:
            # Flat on a table: the page reads along the box's own +X, which must point away from whoever stands in front.
            cell.add(self.cube, [m], r['x'], r['y'], r['z'] + d / 2, yaw + 180.0, 0.0, (h / 100, w / 100, d / 100), (0.0, *rect), None, tag, False, cull)
            return
        if r['k'] in ('neon', 'bracket', 'globe'):
            # Seen from both sides: the middle of the box is the place itself.
            x, y, z = r['x'], r['y'], r['z']
        else:
            a_, p_ = math.radians(yaw), math.radians(pitch)
            x, y, z = r['x'] + math.cos(a_) * math.cos(p_) * d / 2, r['y'] + math.sin(a_) * math.cos(p_) * d / 2, r['z'] + math.sin(p_) * d / 2
        cell.add(self.cube, [m], x, y, z, yaw, pitch, (d / 100, w / 100, h / 100), (0.0, *rect), None, tag, r['k'] in ('billboard', 'field_sign', 'enamel', 'bracket', 'neon'), cull)
        if r['k'] == 'neon':
            self.neon(cell, r, art, w, h, d)

    def tin(self, cell, m, r, rect, w, h, d, cull):
        """A round tin or a bottle: the label in six flat strips round its front, and a body."""
        n, radius, spread = 6, w / 2.0, 176.0
        u0, v0, u1, v1 = rect
        wide = 2 * radius * math.sin(math.radians(spread / n / 2)) + 0.03
        for i in range(n):
            a = math.radians(r['yaw'] + spread * (0.5 - (i + 0.5) / n))
            cell.add(self.cube, [m], r['x'] + math.cos(a) * radius, r['y'] + math.sin(a) * radius, r['z'], math.degrees(a), 0.0, (0.002, wide / 100, h * 0.96 / 100), (0.0, u0 + (u1 - u0) * i / n, v0, u0 + (u1 - u0) * (i + 1) / n, v1), None, None, False, cull)
        round_ = mat.load('/Engine/BasicShapes/Cylinder.Cylinder')
        bottle = r.get('g') == 'bottle'
        body = self.assets.painted('glass_amber') or self.assets.tiled('galv') if bottle else self.assets.tiled('galv')
        if body and round_:
            # A bottle goes on below its label, and up to the neck.
            for wide, tall, up in ((0.985, h, 0.0),) if not bottle else ((0.97, h + 9.0, -0.5), (0.4, 7.0, h / 2 + 7.3)):
                cell.add(round_, [body], r['x'], r['y'], r['z'] + up, r['yaw'], 0.0, (w * wide / 100, w * wide / 100, tall / 100), (), None, None, True, cull)

    def neon(self, cell, r, art, w, h, d):
        """Bent glass on both faces. What fails and what blinks are components of their own, for whoever makes them flicker."""
        rod = 1.3
        for side in (1.0, -1.0):
            a = math.radians(r['yaw'] + (0.0 if side > 0 else 180.0))
            c, s = math.cos(a), math.sin(a)
            for t in self.data['tubes'].get(art, ()):
                glass = self.assets.painted(GAS.get(t['c'], 'neon_red'))
                if not glass:
                    continue
                p = t['p']
                for i in range(0, len(p) - 2, 2):
                    u0, v0, u1, v1 = p[i:i + 4]
                    # u runs to the reader's right.
                    r0, z0, r1, z1 = (u0 - 0.5) * w, (0.5 - v0) * h, (u1 - 0.5) * w, (0.5 - v1) * h
                    long = math.hypot(r1 - r0, z1 - z0) + rod * 0.6
                    m, k, out = (r0 + r1) / 2, (z0 + z1) / 2, d / 2 + 1.6
                    slope = math.degrees(math.atan2(z1 - z0, r1 - r0))
                    # The rod lies along its own x: it points to the reader's right, which is yaw - 90, and climbs by the slope.
                    cell.add(self.cube, [glass], r['x'] + c * out + s * m, r['y'] + s * out - c * m, r['z'] + k, math.degrees(a) - 90.0, slope, (long / 100, rod / 100, rod / 100), (), 'neon',
                             {'fails': 'BCNeon.Fails', 'chase': 'BCNeon.Blinks'}.get(t['g']), False, 25000.0)

    def boxes(self):
        n = 0
        for b in self.data['boxes']:
            if not self.wanted(b):
                continue
            m = self.assets.tiled(b['m'], b.get('tint'), True)
            data = (world_buildings.packed(b['tint']),) if self.assets.instance_box(b['m'], b.get('tint')) else ()
            thick = max(b['s'][:2]) > 5 and b['s'][2] > 60
            self.cell(b).add(self.cube, [m], b['x'], b['y'], b['z'], b['yaw'], 0.0, tuple(v / 100 for v in b['s']), data, None, None, b['l'] != 'inside', CULL[b['l']], 'BCBuilding' if thick and b['m'] == 'rawwood' and b['l'] != 'inside' else None)
            n += 1
        return n

    def models(self):
        for q in self.data['models']:
            if not self.wanted(q):
                continue
            parts = self.assets.model(q['m'])
            at = unreal.Transform(location=unreal.Vector(q['x'], q['y'], q['z']), rotation=unreal.Rotator(yaw=q['yaw']))
            for _, _, mesh, rest, clear in parts:
                w = unreal.MathLibrary.compose_transforms(rest, at)
                r = w.rotation.rotator()
                self.cell(q).add(mesh, [], w.translation.x, w.translation.y, w.translation.z, r.yaw, r.pitch, (w.scale3d.x, w.scale3d.y, w.scale3d.z), (), None, None, not clear, 0.0, None if clear else 'BCBuilding')
            if not parts and q['m'] == 'billboard':
                self.plain_board(q)

    def plain_board(self, q):
        """Until the model is imported: a back of planks, a frame and four posts."""
        wood = self.assets.tiled('rawwood')
        c, s = math.cos(math.radians(q['yaw'])), math.sin(math.radians(q['yaw']))
        cell = self.cell(q)

        def put(out, right, up, deep, wide, tall):
            cell.add(self.cube, [wood], q['x'] + c * out - s * right, q['y'] + s * out + c * right, q['z'] + up, q['yaw'], 0.0, (deep / 100, wide / 100, tall / 100), (), None, None, True, 0.0, 'BCBuilding')
        put(5, 0, 290, 8, 604, 304)
        for v in (-270, -90, 90, 270):
            put(-6, v, 200, 12, 12, 480)

    def run(self):
        data, count = self.data, dict(pictures=0, changing=0, boxes=0)
        for r in data['places']:
            if self.wanted(r):
                self.picture(r, r['a'])
                count['pictures'] += 1
        for r in data['changing']:
            if self.wanted(r):
                first = r['states'][0]
                shown = first if first.get('a') and not first['when'] else None
                look = shown or next(s for s in r['states'] if s.get('a'))
                self.picture(r, look['a'], look['w'], look['h'], 'BCSign.' + r['id'] + ('' if shown else ' BCSignEmpty'))
                count['changing'] += 1
        months = data['months']
        first = sorted(months['arts'])[0] if months['arts'] else None
        for r in months['places'] if first else ():
            r = dict(r, l='inside', k='month', d=0.1)
            if self.wanted(r):
                self.picture(r, months['arts'][first], tag='BCSign.month')
        count['boxes'] = self.boxes()
        self.models()
        count['components'] = sum(c.build() for _, c in sorted(self.cells.items()))
        count['actors'] = len(self.cells)
        if self.lost:
            unreal.log_warning('brands: not drawn on this computer: ' + ', '.join('%s (%d)' % q for q in sorted(self.lost.items())))
        return count


def clear(chunk=None):
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    old = [a for a in actors.get_all_level_actors() if a.actor_has_tag(TAG) and (not chunk or a.actor_has_tag('BCChunk:' + chunk))]
    if old:
        actors.destroy_actors(old)
    return len(old)


def populate(ctx=None, town=None, chunk=None):
    """ctx.region limits it to a part of the world (bc/world.py), town to one town, chunk to one part of the map as world_buildings.chunk_of names it."""
    global _data
    _data = None
    region = getattr(ctx, 'region', None)

    def wanted(r):
        if town and r['t'] != town or chunk and world_buildings.chunk_of(r['t'], r['x'] / 100.0, r['y'] / 100.0) != chunk:
            return False
        return not region or (region[0] <= r['x'] <= region[2] and region[1] <= r['y'] <= region[3])
    log('removed %d old actors' % clear(chunk))
    count = Maker(wanted, chunk).run()
    log(', '.join('%d %s' % (v, k) for k, v in count.items()))
    return count
