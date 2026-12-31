"""Puts every building of the plan into the open level: shells, interiors, doors, lamps, yards and street furniture.

bc/world.py calls populate() after landscape and roads. Safe to run again: it removes what it made before.
From the console, for one place only:  from bc import world_buildings; world_buildings.build(only='dallas_bank')
bc/world.py raises the map in chunks, one town or a quarter of the countryside at a time, so that a stopped build goes on where it was.

The plan itself is pure Python and can be checked without Unreal:  python3 Content/Python/bc/world_buildings_check.py
"""
import importlib
import math
import os

import unreal

from bc import materials as mat
from bc import world_buildings_lots, world_buildings_plan, world_buildings_furnish, world_buildings_design, world_buildings_compile, world_buildings_pieces, world_buildings_town, world_buildings_check

TAG = 'BCGenerated:buildings'
ART = '/Game/Generated/Art'
OWN = '/Game/Generated/World/Buildings'
CUBE = '/Engine/BasicShapes/Cube.Cube'
FOLDER = 'Buildings'
# Street furniture and yards are gathered in actors of this size, so that World Partition can load them by the piece. Metres.
CELL = 64
# Ordinary buildings share their instanced components with their neighbours in squares of this size: a quarter of the draw work.
# Named places keep their own, because they can burn or be boarded up.
POOL = 128
# Centimetres. Furniture behind glass cannot be made out from further away.
CULL = {'interior': 9000.0, 'small': 4500.0, 'yard': 26000.0, 'shell': 0.0, 'inner': 0.0}
# Panes cannot be drawn by Nanite. Beyond this the dark room behind them looks the same.
GLASS_CULL = 18000.0
# Interiors, their doors and lamps have a grid of their own in World Partition. Residents get bodies up to 175 m from a player and need floors there.
INTERIOR_GRID, INTERIOR_CELL, INTERIOR_RANGE = 'Interior', 12800, 20000
# Pieces whose bodies come and go with the players are gathered in smaller squares. Metres.
NEAR_POOL = 64
# Colours of a piece as numbers of the instance instead of a material for each: slot -> place among the numbers. The masters need the
# switch InstanceTint (docs/unreal/INTEGRATION.md, Performance). Until they have it, each colour is a material of its own as before.
TINT_SLOT = dict(siding=0, trim=1, metal_trim=1, stucco=2, door_paint=3, canvas=4, curtain=5)
# What shines. Their lamps are switched by ABCBuildingPart, not by the night of the material collection.
SHINING = {'window_lit', 'bulb', 'shade', 'neon_red', 'neon_blue', 'neon_gold', 'neon_green', 'glass_amber', 'stained'}
GLASS = {'glass', 'glass_prism', 'glass_amber', 'glass_shop', 'glass_shut'}
# The panes of shops: whoever keeps one washes them, and a closed one is blind with dust. Mirror: share of the reflection of a sheet of glass; at noon the whole of it, 8 percent of a street in the sun, is brighter than any room.
PANES = {'glass_shop': {'GlassDirt': 0.0, 'Smears': 0.1, 'Mirror': 0.2}, 'glass_shut': {'GlassDirt': 0.75, 'Smears': 1.0, 'Mirror': 0.6},
         # Glass and shades of lamps. The kit's materials read chips and dirt from the colours of the vertices, and models of furniture have none: every globe was a lump of rust.
         'milk_lamp': {'Wear': 0.0, 'KitGrime': 0.0, 'Vary': 0.0, 'FollowNight': 0.0}, 'shade_lamp': {'Wear': 0.0, 'KitGrime': 0.0, 'Vary': 0.0, 'FollowNight': 0.0}}

EAL = unreal.EditorAssetLibrary
# How towns are seen from beyond the loaded map: 'hlod' (distant models made afterwards), 'grid' (walls and roofs load up to 5 km), or None. Set by bc/world.py.
FAR = dict(mode=None, layer=None)
SKYLINE_GRID, SKYLINE_CELL, SKYLINE_RANGE = 'Skyline', 51200, 500000
_plan = None
# Models that this part of the map does not take, set by bc/slice.py. They stay in the lists even if they have not been imported yet, because each piece is chosen by counting through its list:
# so Grapevine looks the same whether it is raised after a third of the import or at the end.
NOT_TAKEN = set()


def _reload():
    """While the scripts are being worked on the editor would keep the old ones."""
    for m in (world_buildings_lots, world_buildings_plan, world_buildings_furnish, world_buildings_design, world_buildings_compile, world_buildings_pieces, world_buildings_town, world_buildings_check):
        importlib.reload(m)


def log(text):
    unreal.log('world_buildings: ' + text)


class Assets:
    """Meshes and materials by the names the plan uses."""

    def __init__(self, catalog):
        self.catalog = catalog
        self.models, self.made, self.lost = {}, {}, {}
        self.slots = {}
        table = os.path.join(world_buildings_pieces.ART, 'buildings', 'materials.json')
        if os.path.exists(table):
            import json
            with open(table, encoding='utf-8') as f:
                self.slots = json.load(f).get('slots', {})
        self.cube = self._box()
        self.plain = mat.load(CUBE)
        # Does the master take colours from the instance?
        self.by_instance = {}
        for name in ('Kit', 'Layered'):
            try:
                self.by_instance[name] = 'InstanceTint' in {str(n) for n in unreal.MaterialEditingLibrary.get_static_switch_parameter_names(mat.master(name))}
            except RuntimeError:
                self.by_instance[name] = False

    def instance_box(self, slot, tint):
        """True when a box of this surface gets its colour from the instance."""
        row = self.slots.get(slot)
        return bool(tint and self.by_instance['Layered'] and row and row.get('base_color') and slot not in GLASS and slot not in SHINING)

    def instance_slot(self, slot):
        return self.by_instance['Kit'] and slot in TINT_SLOT and slot in self.slots and slot not in SHINING

    def _box(self):
        """A one-metre box with Nanite and a simple collision."""
        path = OWN + '/SM_Box'
        mesh = mat.load(path)
        if not mesh:
            mesh = EAL.duplicate_asset(CUBE.split('.')[0], path)
            # In a commandlet there is no mesh editor subsystem. The property does the same, and a box without Nanite is still a box.
            if mesh:
                try:
                    settings = mesh.get_editor_property('nanite_settings')
                    settings.set_editor_property('enabled', True)
                    mesh.set_editor_property('nanite_settings', settings)
                except Exception as problem:
                    unreal.log_warning('world_buildings: the box stays without Nanite: %s' % problem)
                EAL.save_loaded_asset(mesh, False)
        return mesh

    def model(self, name):
        """Parts of a model at rest: [(part name, name of its topmost part, mesh, transform, see-through)]. Empty when it was not imported."""
        if name not in self.models:
            area = (self.catalog.rows.get(name) or {}).get('area', 'buildings')
            asset = mat.load('%s/%s/DA_%s' % (ART, area, name))
            parts, places, tops = [], {}, {}
            if asset:
                for p in asset.get_editor_property('parts'):
                    n, parent = str(p.get_editor_property('name')), str(p.get_editor_property('parent'))
                    at = p.get_editor_property('transform')
                    if parent in places:
                        at = unreal.MathLibrary.compose_transforms(at, places[parent])
                    places[n] = at
                    # body carries everything; what hangs on it is its own top.
                    tops[n] = tops[parent] if parent in tops and not tops[parent].startswith('body') else n
                    mesh = p.get_editor_property('mesh')
                    if mesh:
                        parts.append((n, tops[n], mesh, at, bool(p.get_editor_property('transparent'))))
            else:
                self.lost[name] = self.lost.get(name, 0) + 1
            self.models[name] = parts
        return self.models[name]

    def tiled(self, slot, tint=None, instanced=False):
        """A material for boxes: the kit's surface laid on in world space, so that any size of box has the right grain."""
        shared = instanced and self.instance_box(slot, tint)
        key = ('tiled', slot, 'instance' if shared else tint)
        if key in self.made:
            return self.made[key]
        if shared:
            tint = None
        out = None
        row = self.slots.get(slot)
        if row is None and slot in LIKE:
            # The art on this computer is older than the code.
            return self.tiled(LIKE[slot], tint, instanced)
        if slot.startswith('atlas:'):
            # A page of signs, see "Signs" in docs/unreal/performance.md.
            page = slot.partition(':')[2]
            # Asked every time: the page may have been painted again. It is imported only when it has changed.
            from bc import brands
            out = brands.material(page) or mat.load('%s/Materials/MI_Signs_%s' % (OWN, page))
        elif slot in GLASS or slot in SHINING or (row and not row.get('base_color')):
            out = self.painted(slot, tint)
        elif row:
            textures = {}
            for parameter, field in (('BaseColor', 'base_color'), ('Normal', 'normal'), ('ORM', 'orm')):
                if row.get(field):
                    t = mat.load('%s/buildings/Textures/%s' % (ART, os.path.splitext(os.path.basename(row[field]))[0]))
                    if t:
                        textures[parameter] = t
            colour = tint or row.get('tint') or row.get('tint_all') or (row.get('palette') or [None])[0]
            size = float(row.get('metres_per_tile') or 1.0) * 100.0
            path = '%s/Materials/MI_Tiled_%s%s' % (OWN, slot, '_instance' if shared else '_' + tint if tint else '')
            # Without joints there is nothing to line up: random shifts keep the stains of plaster from standing in rows.
            vectors = {l + ' Tile': (size, 1.0 if slot in EVEN else 0.0, 1.0) for l in 'ABC'}
            if colour and not shared:
                vectors.update({l + ' Tint': colour for l in 'ABC'})
            try:
                out = mat.instance(path, 'Layered', vectors=vectors, scalars=dict({'TintSlot': 0.0} if shared else {}, BoardGrain=1.0 if slot in WOOD else 0.0, **(SWEPT if slot in INDOORS else {})), switches={'BoxEdges': True, 'InstanceTint': bool(shared)}, textures={'%s %s' % (l, k): v for l in 'ABC' for k, v in textures.items()}, phys=PHYSICAL.get(slot, 'Wood'))
            except RuntimeError as e:
                unreal.log_warning('world_buildings: %s: %s' % (slot, e))
        elif slot == 'dirt':
            out = next((m for m in (mat.load('/Game/Generated/Surfaces/MI_%s_World' % n) for n in ('packed_dirt', 'dirt_road', 'dirt', 'soil_brown', 'red_clay')) if m), None) or self.tiled('concrete', '6a5038')
        if out is None:
            self.lost['material ' + slot] = self.lost.get('material ' + slot, 0) + 1
        self.made[key] = out
        return out

    def painted(self, slot, tint=None, room=None):
        """The kit's own material for a slot, in another colour, or with its lamp under our control."""
        shared = tint is True
        # room: the height of the lamp in a made-up room behind windows. Its walls then shine back what the lamp would throw on them.
        room = None if slot in SHINING or slot in GLASS or not self.by_instance['Kit'] else room
        key = ('painted', slot, tint, room)
        if key in self.made:
            return self.made[key]
        if slot in PANES:
            base = mat.load('%s/buildings/Materials/MI_%s' % (ART, slot.partition('_')[0]))
            self.made[key] = base
            # The second try is for a master material that has no Mirror yet.
            for scalars in (PANES[slot], {k: v for k, v in PANES[slot].items() if k != 'Mirror'}) if base else ():
                try:
                    self.made[key] = mat.instance('%s/Materials/MI_%s' % (OWN, slot), base, scalars=scalars)
                    break
                except RuntimeError as e:
                    unreal.log_warning('world_buildings: %s: %s' % (slot, e))
            return self.made[key]
        base = mat.load('%s/buildings/Materials/MI_%s' % (ART, slot))
        out = base
        if base and (tint or room or slot in SHINING):
            row = self.slots.get(slot, {})
            path = '%s/Materials/MI_%s%s%s' % (OWN, slot, '' if room and not tint else '_instance' if shared else '_' + tint if tint else '_lamp', '_room%d' % room if room else '')
            vectors, scalars, switches = {}, {}, {}
            if shared:
                switches = {'InstanceTint': True, 'InstanceTintAll': bool(row.get('tint_all'))}
                scalars['TintSlot'] = float(TINT_SLOT[slot])
            elif tint:
                vectors['TintAll' if row.get('tint_all') else 'Tint'] = tint
            if slot in SHINING:
                scalars['FollowNight'] = 0.0
                if slot == 'window_lit':
                    scalars['GlowUneven'] = 1.0
            if room:
                switches['RoomLit'] = True
                vectors['RoomLamp'] = (-140.0, 0.0, float(room))
            try:
                out = mat.instance(path, base, scalars=scalars, vectors=vectors, switches=switches)
            except RuntimeError as e:
                unreal.log_warning('world_buildings: %s: %s' % (slot, e))
                out = base
        self.made[key] = out
        return out

    def overrides(self, mesh, swap, tint, instanced=False, room=None):
        """Materials for a component of this mesh: one entry per slot, None where the mesh keeps its own."""
        out, any_ = [], False
        for s in mesh.get_editor_property('static_materials'):
            slot = str(s.get_editor_property('material_slot_name'))
            wanted = (swap or {}).get(slot, slot)
            colour = (tint or {}).get(wanted) if isinstance(tint, dict) else None
            if instanced and colour and self.instance_slot(wanted):
                colour = True
            m = self.painted(wanted, colour, room) if wanted != slot or colour or room or wanted in SHINING else None
            any_ = any_ or m is not None
            out.append(m)
        return out if any_ else []


LIKE = dict(wainscot='darkwood', marblefloor='marble')
# Boards and posts of these have their grain along their length.
WOOD = {'rawwood', 'darkwood', 'oakfloor', 'trim', 'siding', 'door_paint'}
# What is only inside: a poor room is painted and swept. The big patches and the runs of rain of the open country looked like mould on ceilings and walls.
INDOORS = {'plaster', 'wallpaper', 'tin_ceiling', 'lino', 'hextile', 'marblefloor', 'wainscot'}
SWEPT = {'Macro': 0.25, 'Grime': 0.0, 'Streaks': 0.0, 'Dust': 0.0}
EVEN = {'plaster', 'stucco', 'concrete', 'tar', 'asphalt'}
PHYSICAL = dict(brick_red='Brick', brick_brown='Brick', brick_buff='Brick', brick_white='Brick', mortar='Stone', stone='Stone', stone_dark='Stone', fieldstone='Stone', terracotta='Brick', concrete='Stone', plaster='Plaster', wallpaper='Plaster', stucco='Plaster', marble='Stone', hextile='Stone', lino='Wood',
                iron='Metal', galv='Metal', rusttin='Metal', copper='Metal', metal_trim='Metal', tin_ceiling='Metal', tar='Asphalt', asphalt='Asphalt', claytile='Brick', canvas='Cloth', canvas_b='Cloth', curtain='Cloth')


def chunk_of(town, x, y):
    """The part of the map that is raised in one go: a town, a quarter of Dallas, or a quarter of the countryside. Metres."""
    if town == 'dallas':
        return 'dallas_%s%s' % ('n' if x >= -688 else 's', 'e' if y >= 138 else 'w')
    return town if town and town != 'country' else 'country_%s%s' % ('n' if x >= 0 else 's', 'e' if y >= 0 else 'w')


# What a game needs first comes first: where one starts, the city, the first bank. Then a map that can be played exists, and it grows.
FIRST = ('west_dallas', 'dallas_nw', 'dallas_ne', 'dallas_sw', 'dallas_se', 'grapevine')
THEN = ('country_sw', 'joplin', 'gibsland', 'boise_city', 'country_se', 'country_ne', 'country_nw', 'kilgore', 'stringtown')


def chunks():
    """All of them, in the order in which they are raised."""
    there = {chunk_of(l['town'], l['x'], l['y']) for l in plan()['lots']}
    return [c for c in FIRST + THEN if c in there] + sorted(there - set(FIRST + THEN))


def plan(again=False):
    """The checked plan of all buildings. It takes a minute, so it is kept for the next chunk."""
    global _plan
    if _plan is None or again:
        _reload()
        data = world_buildings_compile.world()
        errors, _ = world_buildings_check.check(data)
        if errors:
            for e in errors[:40]:
                unreal.log_warning('world_buildings: ' + e)
            raise RuntimeError('the building plan has %d mistakes; run world_buildings_check.py' % len(errors))
        _plan = data
    return _plan


def imported(catalog):
    """Models that are in the lists but not on this computer count as not made, so that boxes stand there instead of nothing."""
    here = {}
    gone = 0
    for name, row in list(catalog.rows.items()):
        area = row.get('area', 'buildings')
        if area not in here:
            folder = '%s/%s' % (ART, area)
            here[area] = {q.rsplit('/', 1)[1].split('.')[0] for q in EAL.list_assets(folder, recursive=False, include_folder=False)} if EAL.does_directory_exist(folder) else set()
        if 'DA_' + name not in here[area] and name not in NOT_TAKEN:
            del catalog.rows[name]
            gone += 1
    if gone:
        unreal.log_warning('world_buildings: %d models of the lists are not imported here, plain boxes stand in; %d are' % (gone, len(catalog.rows)))
    return catalog


def yard_cull(size):
    """Buckets, weeds and chairs in the street are drawn only as far as they can be made out, in few steps so that components can be shared."""
    return 6000.0 if size < 0.8 else 9000.0 if size < 1.3 else 15000.0 if size < 2.6 else CULL['yard']


def _transform(x, y, z, yaw=0.0, pitch=0.0, roll=0.0, s=(1.0, 1.0, 1.0)):
    return unreal.Transform(location=unreal.Vector(x * 100.0, y * 100.0, z * 100.0), rotation=unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), scale=unreal.Vector(*s))


def packed(tint):
    """A colour 'rrggbb' as one number, exact in a float; 0 = none."""
    return float(int(tint, 16) + 1) if tint else 0.0


def colours(tint):
    out = [0.0] * (max(TINT_SLOT.values()) + 1)
    for slot, value in (tint if isinstance(tint, dict) else {}).items():
        if slot in TINT_SLOT and value and (slot != 'metal_trim' or not tint.get('trim')):
            out[TINT_SLOT[slot]] = packed(value)
    return out


class Batch:
    """Gathers the pieces of one actor by mesh and material, then adds one instanced component for each."""

    def __init__(self, assets):
        self.assets, self.groups, self.base = assets, {}, None

    def _put(self, mesh, materials, group, collision, tags, cull, shadow, transform, body='', data=()):
        key = (mesh.get_path_name(), tuple(m.get_path_name() if m else '' for m in materials), group or '', collision or '', tags, cull, shadow, body, len(data))
        if key not in self.groups:
            self.groups[key] = (mesh, materials, [], [])
        self.groups[key][3].extend(data)
        self.groups[key][2].append(unreal.MathLibrary.compose_transforms(transform, self.base) if self.base else transform)

    def add(self, r, skip_doors=False, panes=None):
        """panes: a batch for the parts whose bodies come and go with the players; None keeps them here."""
        layer = r['layer']
        body = r.get('b') or ''
        at = _transform(r['x'], r['y'], r['z'], r.get('yaw', 0.0), r.get('pitch', 0.0), r.get('roll', 0.0), r['s'])
        if r['m'] == 'box':
            glass = r['mat'] in GLASS
            hull = body == 'hull'
            m = None if hull else self.assets.tiled(r['mat'], r.get('tint'), True)
            # Numbers of this piece: its colour, then whatever the row brings (the place on a page of signs).
            extra = [float(v) for v in r.get('data') or ()]
            data = [packed(r.get('tint'))] if self.assets.instance_box(r['mat'], r.get('tint')) else [0.0] if extra else []
            cull = CULL['small'] if layer == 'interior' and max(r['s']) < 0.8 else yard_cull(max(r['s'])) if layer == 'yard' else CULL[layer]
            if glass and layer == 'shell':
                cull = GLASS_CULL
            to = panes if panes is not None and body == 'near' else self
            to._put(self.assets.plain if glass else self.assets.cube, [] if hull else [m], None if r.get('g') in ('glass',) else r.get('g'), r.get('c'), ('BCBreak.Window',) if glass and r.get('c') else (), cull, r.get('shadow', True) and not glass, at, body, data + extra)
            return
        name = r['m'].partition(':')[2]
        size = (self.assets.catalog.rows.get(name) or {}).get('size') or [1, 1, 1]
        cull = CULL['small'] if layer == 'interior' and max(size) < 0.6 else yard_cull(max(size)) if layer == 'yard' else CULL[layer]
        for part, top, mesh, rest, clear in self.assets.model(name):
            if skip_doors and top.startswith('door'):
                continue
            where = unreal.MathLibrary.compose_transforms(rest, at)
            lamp = self.assets.catalog.sockets(name, 'lamp') if name.startswith('room') else ()
            materials = self.assets.overrides(mesh, r.get('swap'), r.get('tint'), True, round(lamp[0][3] * 100) if lamp else None)
            pane = clear and top.startswith('window')
            # Sashes and their glass: the glass stops people until it breaks, the wood never does.
            collision = 'BCGlass' if pane else None if clear or top.startswith('window') else r.get('c')
            how = 'near' if pane and layer != 'interior' else body if collision else ''
            to = panes if panes is not None and how == 'near' else self
            data = colours(r.get('tint')) if any(m and '_instance' in m.get_name() for m in materials) else []
            to._put(mesh, materials, r.get('g'), collision, ('BCBreak.Window',) if pane else ('BCBreak.Crate',) if name in ('crate', 'barrel') and r.get('c') else (), min(cull or GLASS_CULL, GLASS_CULL) if clear else cull, r.get('shadow', True) and not clear, where, how, data)

    def build(self, part):
        for (_, _, group, collision, tags, cull, shadow, body, floats), (mesh, materials, transforms, data) in sorted(self.groups.items(), key=lambda q: q[0]):
            o = unreal.BCPieceOptions()
            o.set_editor_property('group', group or 'None')
            o.set_editor_property('collision', collision or 'None')
            o.set_editor_property('tags', [unreal.Name(t) for t in tags])
            o.set_editor_property('cull_distance', cull)
            o.set_editor_property('cast_shadow', shadow)
            o.set_editor_property('near_only', body == 'near')
            o.set_editor_property('hull', body == 'hull')
            if floats:
                o.set_editor_property('piece_floats', floats)
                o.set_editor_property('piece_data', data)
            component = part.add_pieces(mesh, transforms, o, materials)
            if component and mesh == self.assets.cube:
                # A box is a metre wide to the engine, and a wall of eight metres gets the pictures of one metre. The pattern on it repeats every two.
                try:
                    size = sorted(max(abs(t.scale3d.x), abs(t.scale3d.y), abs(t.scale3d.z)) for t in transforms)
                    component.set_editor_property('streaming_distance_multiplier', max(1.0, min(4.0, size[len(size) * 9 // 10] / 2.0)))
                except Exception:
                    pass
        return len(self.groups)


HABIT = dict(home='HOME', shop='SHOP', bar='BAR', bank='BANK', church='CHURCH', work='WORK', always='ALWAYS', street='STREET', off='OFF')


def habit(name):
    return getattr(unreal.BCLampHabit, HABIT.get(name, 'HOME'))


class Builder:
    def __init__(self, assets):
        self.assets = assets
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.count = dict(parts=0, doors=0, lamps=0, instances=0, components=0)
        self.pools = {}
        self.painted = {}
        self.pooling = True
        # The chunk that is being raised, part of labels and tags.
        self.chunk = None
        self.far = unreal.BCBuildingPart.make_interior_grid(SKYLINE_GRID, SKYLINE_CELL, SKYLINE_RANGE) if FAR['mode'] == 'grid' else False
        # Naming a grid that does not exist would leave the actors out of the game.
        self.grid = unreal.BCBuildingPart.make_interior_grid(INTERIOR_GRID, INTERIOR_CELL, INTERIOR_RANGE)
        if not self.grid:
            unreal.log_warning('world_buildings: no grid of their own for interiors, they load as far as the houses. By hand: World Settings, Runtime Settings, a partition called "%s"' % INTERIOR_GRID)

    def spawn(self, cls, at, label, folder, indoors=False):
        actor = self.actors.spawn_actor_from_class(cls, at.translation, at.rotation.rotator())
        actor.set_actor_label(label, False)
        actor.set_folder_path('%s/%s' % (FOLDER, folder))
        actor.set_editor_property('tags', self.tags())
        actor.set_editor_property('is_spatially_loaded', True)
        if indoors and self.grid:
            actor.set_editor_property('runtime_grid', INTERIOR_GRID)
        return actor

    def tags(self, *more):
        return [unreal.Name(t) for t in (TAG, *(['BCChunk:' + self.chunk] if self.chunk else []), *more)]

    def distant(self, actor):
        """Walls and roofs of a town, seen beyond the loaded map."""
        if FAR['mode'] == 'hlod' and FAR['layer']:
            try:
                actor.set_editor_property('hlod_layer', FAR['layer'])
            except Exception as e:
                FAR['mode'] = None
                unreal.log_warning('world_buildings: towns will not be seen from afar: %s' % e)
        elif self.far:
            actor.set_editor_property('runtime_grid', SKYLINE_GRID)

    def part(self, rows, lamps, at, label, folder, layer, building=None, lamp_habit='home', boarded=False, skip_doors=()):
        if not rows and not lamps:
            return None
        actor = self.spawn(unreal.BCBuildingPart, at, label, folder, layer == 'INTERIOR')
        actor.set_editor_property('layer', getattr(unreal.BCBuildingLayer, layer))
        actor.set_editor_property('building_id', building or 'None')
        actor.set_editor_property('habit', habit(lamp_habit))
        actor.set_editor_property('boarded', boarded)
        batch = Batch(self.assets)
        for r in rows:
            batch.add(r)
        self.count['components'] += batch.build(actor)
        self.count['instances'] += len(rows)
        for l in lamps:
            actor.add_lamp(unreal.Vector(l['x'] * 100.0, l['y'] * 100.0, l['z'] * 100.0), float(l['lm']), float(l['k']), l['r'] * 100.0, habit(l.get('sw', lamp_habit)), bool(l.get('dark')), l.get('shift', 0.0))
        self.count['lamps'] += len(lamps)
        self.count['parts'] += 1
        return actor

    def marks(self, props, label):
        """Oil, damp and dragged soil on the ground: decals, one actor each, because the engine draws no instances of them. They fade out where they are a few pixels wide.
        Compare in the game with r.Decal.FadeScreenSizeMult 0."""
        made = 0
        for i, p in enumerate(props):
            surface, along, across = world_buildings_town.MARKS[p['n']]
            path = '/Game/Generated/Surfaces/MI_' + surface
            if path not in self.painted:
                self.painted[path] = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
                if self.painted[path] and p['n'] == 'mark_damp':
                    # The picture was made for ceilings and is yellow: on the ground water only makes the soil darker and smoother.
                    from bc import materials
                    self.painted[path] = materials.instance('/Game/Generated/World/Buildings/Materials/MI_Mark_Damp', path, vectors={'Tint': (.22, .3, .6)}, scalars={'RoughnessScale': .6})
                if self.painted[path] is None:
                    unreal.log_warning('world_buildings: no surface %s, streets stay without it' % path)
            if self.painted[path] is None:
                continue
            # A decal looks along its own +X, here straight down; its Z then lies along the street.
            at = unreal.Transform(location=unreal.Vector(p['x'] * 100.0, p['y'] * 100.0, p['z'] * 100.0), rotation=unreal.Rotator(roll=0.0, pitch=-90.0, yaw=p['yaw']))
            actor = self.spawn(unreal.DecalActor, at, '%s_%s_%d' % (label, p['n'], i), 'yards')
            decal = actor.get_editor_property('decal')
            decal.set_decal_material(self.painted[path])
            k = p.get('size', 1.0)
            decal.set_editor_property('decal_size', unreal.Vector(25.0, across * k * 50.0, along * k * 50.0))
            decal.set_editor_property('fade_screen_size', 0.012)
            made += 1
        self.count['marks'] = self.count.get('marks', 0) + made

    def door(self, b, d, at, folder):
        """The moving leaves of one door. Its frame goes back to the caller as a piece of the shell."""
        place = unreal.MathLibrary.compose_transforms(_transform(d['x'], d['y'], d['z'], d['yaw']), at)
        actor = self.spawn(unreal.BCBuildingDoor, place, 'Door_%s_%d' % (b.id, d['i']), folder, not d['outside'])
        s = unreal.BCDoorSetup()
        for key, value in (('building', b.id), ('index', d['i']), ('kind', d['kind']), ('room_a', d['a'] or 'None'), ('room_b', d['b'] or 'None'), ('width', d['w'] * 100.0), ('height', d['h'] * 100.0), ('lock_level', d['lock']), ('locked', d['locked']), ('outside', d['outside']), ('slides', d['slides'])):
            s.set_editor_property(key, value)
        actor.setup_door(s)
        leaves = 0
        if d['model']:
            name, x, y, z, yaw = d['model']
            model = _transform(x, y, z, yaw, s=d['scale'])
            own = unreal.MathLibrary.invert_transform(_transform(d['x'], d['y'], d['z'], d['yaw']))
            hinges = {}
            for part, top, mesh, rest, clear in self.assets.model(name):
                if not top.startswith('door'):
                    continue
                here = unreal.MathLibrary.compose_transforms(unreal.MathLibrary.compose_transforms(rest, model), own)
                # Parents come first, so the leaf itself sets the hinge for its knobs and its glass.
                hinge = hinges.setdefault(top, here.translation)
                if d['slides']:
                    # The rail of the kit's sliding doors runs to the model's own left-hand side.
                    towards = unreal.MathLibrary.transform_direction(unreal.MathLibrary.compose_transforms(model, own), unreal.Vector(0, -1, 0))
                    side = 1.0 if towards.y < 0 else -1.0
                else:
                    side = 1.0 if hinge.y < 0 else -1.0
                actor.add_leaf(mesh, here, hinge, side, self.assets.overrides(mesh, d.get('swap'), d['tint']))
                leaves += 1
        if not leaves:
            wood = self.assets.tiled('iron' if d['kind'] in ('vault', 'steel', 'cell') else 'rawwood' if b.spec.get('wear', 0) > 0.7 or d['slides'] else 'door_paint', None if d['kind'] in ('vault', 'steel', 'cell') else d['tint'].get('door_paint'))
            pair = d['w'] > 1.5 and not d['slides']
            for side in ((1.0, -1.0) if pair else (1.0,)):
                w = d['w'] / (2 if pair else 1)
                y = side * -(d['w'] / 2 - w / 2)
                actor.add_leaf(self.assets.cube, _transform(0, y, d['h'] / 2, s=(0.045, w - 0.01, d['h'] - 0.01)), unreal.Vector(0, side * -d['w'] * 50.0, 0), side, [wood])
        self.count['doors'] += 1

    def frame(self, d):
        """What stands still of a door: posts, lintel, transom."""
        if not d['model'] or d['whole']:
            return None
        name, x, y, z, yaw = d['model']
        area = (self.assets.catalog.rows.get(name) or {}).get('area', 'buildings')
        return dict(m=('kit:' if area == 'buildings' else 'art:') + name, x=x, y=y, z=z, yaw=yaw, s=d['scale'], c=world_buildings_pieces.SOLID, layer='shell', g=None, tint=d['tint'], doorway=True)

    def pool(self, b, layer):
        """The shared batch for the square a building stands in, ready to take pieces of this building. Layer 'near': what is only solid close by."""
        size = NEAR_POOL if layer == 'near' else POOL
        layer = 'interior' if layer == 'inner' else layer
        key = (layer, int(b.x // size), int(b.y // size))
        if key not in self.pools:
            self.pools[key] = (Batch(self.assets), ((key[1] + 0.5) * size, (key[2] + 0.5) * size, b.z), b.lot['town'] or 'country')
        batch, (x, y, z), _ = self.pools[key]
        batch.base = _transform(b.x - x, b.y - y, b.z + b.plinth - z, b.yaw)
        return batch

    def finish(self):
        """Makes the actors of the shared batches."""
        for (layer, i, j), (batch, at, town) in sorted(self.pools.items()):
            if not batch.groups:
                continue
            actor = self.spawn(unreal.BCBuildingPart, _transform(*at), 'Town_%s_%d_%d%s' % (layer, i, j, '_' + self.chunk if self.chunk else ''), town, layer == 'interior')
            actor.set_editor_property('layer', unreal.BCBuildingLayer.INTERIOR if layer == 'interior' else unreal.BCBuildingLayer.SHELL)
            if layer != 'interior':
                self.distant(actor)
            self.count['components'] += batch.build(actor)
            self.count['parts'] += 1
        self.pools.clear()

    def landmark(self, b):
        """What stands on this building and is seen from the country: one actor that is there wherever the players are."""
        actor = self.spawn(unreal.BCBuildingPart, _transform(b.x, b.y, b.z + b.plinth + b.plan.top, b.yaw), b.id + '_landmark', b.lot['town'] or 'country')
        actor.set_editor_property('is_spatially_loaded', False)
        actor.set_editor_property('layer', unreal.BCBuildingLayer.SHELL)
        actor.set_editor_property('building_id', b.id)
        actor.set_editor_property('habit', habit('always'))
        batch = Batch(self.assets)
        for name in b.spec['landmark']:
            # Windows that are lit belong to the lamps of the house.
            batch.add(dict(m='art:' + name, x=0.0, y=0.0, z=0.0, yaw=0.0, pitch=0.0, roll=0.0, s=(1, 1, 1), c=world_buildings_pieces.SOLID, layer='shell', g='glow' if name.endswith('tower') else None, shadow=True))
        self.count['components'] += batch.build(actor)
        self.count['instances'] += len(b.spec['landmark'])
        self.count['parts'] += 1

    def building(self, b):
        catalog = self.assets.catalog
        rows, doors = world_buildings_pieces.assemble(b, catalog)
        if not b.enter:
            doors = [d for d in doors if d['outside']]
        at = _transform(b.x, b.y, b.z + b.plinth, b.yaw)
        folder = b.lot['town'] or 'country'
        lamps_as = b.spec.get('lamps', 'home')
        shell = [r for r in rows if r['layer'] == 'shell']
        batch_rows = shell
        inner_frames = []
        for d in doors:
            f = self.frame(d)
            if f and d['outside']:
                batch_rows.append(f)
            elif f:
                inner_frames.append(dict(f, layer='inner'))
        rnd = world_buildings_lots.seeded('lamps', b.id)
        for l in b.lights:
            l.setdefault('shift', round(rnd.random(), 3))
        moving = {d['model'][0] for d in doors if d['whole'] and d['model']}

        def still(r):
            return bool(r.get('doorway')) or r['m'].partition(':')[2] in moving
        inner = [r for r in rows if r['layer'] in ('interior', 'inner')] + inner_frames
        if self.pooling and not b.lot['loc']:
            for r in batch_rows + inner:
                if not r.get('g'):
                    self.pool(b, r['layer']).add(r, skip_doors=still(r), panes=self.pool(b, 'near'))
                    self.count['instances'] += 1
            # Boards that will never be needed stay out of the map.
            batch_rows = [r for r in batch_rows if r.get('g') and (r['g'] != 'boards' or b.spec.get('boarded'))]
            inner = [r for r in inner if r.get('g')]
        actor = self.spawn(unreal.BCBuildingPart, at, b.id, folder)
        actor.set_editor_property('layer', unreal.BCBuildingLayer.SHELL)
        actor.set_editor_property('building_id', b.id)
        actor.set_editor_property('habit', habit(lamps_as))
        actor.set_editor_property('boarded', bool(b.spec.get('boarded')))
        if b.lot['loc']:
            self.distant(actor)
        batch = Batch(self.assets)
        for r in batch_rows:
            # Doors that belong to a shopfront or a frame are actors of their own.
            batch.add(r, skip_doors=still(r))
        self.count['components'] += batch.build(actor)
        self.count['instances'] += len(batch_rows)
        self.count['parts'] += 1
        if b.spec.get('landmark'):
            self.landmark(b)
        self.part(inner, b.lights, at, b.id + '_inside', folder, 'INTERIOR', b.id, lamps_as, bool(b.spec.get('boarded')))
        for d in doors:
            self.door(b, d, at, folder)
        # The law looks for its cells by tag.
        if b.lot['loc']:
            for m in b.markers:
                if m['t'] == 'bed' and m.get('role') == 'prisoner':
                    cell = self.spawn(unreal.TargetPoint, unreal.MathLibrary.compose_transforms(_transform(m['x'], m['y'], m['z'] - 0.4, m['r']), at), 'Cell_%s_%s' % (b.id, m['id']), folder)
                    cell.set_editor_property('tags', self.tags('JailCell_' + b.lot['loc']))


def clear(only=None, chunk=None):
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    old = [a for a in actors.get_all_level_actors() if a.actor_has_tag(TAG) and (not chunk or a.actor_has_tag('BCChunk:' + chunk))]
    if only:
        old = [a for a in old if a.get_actor_label().replace('Door_', '', 1).replace('Cell_', '', 1).startswith(only)]
    if old:
        actors.destroy_actors(old)
    return len(old)


def populate(ctx=None, only=None, chunk=None, area=None):
    """Builds everything. only: the lots whose id starts with this (a text or several). chunk: one town or quarter, see chunks().
    area: (min x, min y, max x, max y) in centimetres, for a map that is a part of the world."""
    # One lot of a list, or one chunk after another: the plan of a minute ago will do.
    data = plan(again=not chunk and (not only or isinstance(only, str) or len(only) > 1))
    if not only and not chunk and not area:
        world_buildings_check.write(data)
    log('removed %d old actors' % clear(only, chunk))

    # A long list of lots is a small town: its houses share their components as on the whole map.
    town = not only or (not isinstance(only, str) and len(only) > 20)
    label = only if isinstance(only, str) else 'Part' if only else chunk

    chosen = {}
    if town and only:
        for l in data['lots']:
            if l['id'].startswith(only) and l['town']:
                chosen.setdefault((int(l['x'] // 40), int(l['y'] // 40)), []).append((l['x'], l['y']))

    def wanted(x, y, town_, lot=None):
        if only:
            if lot:
                return lot.startswith(only)
            # The street in front of the chosen houses.
            return any(math.hypot(x - q[0], y - q[1]) < 38 for i in (-1, 0, 1) for j in (-1, 0, 1) for q in chosen.get((int(x // 40) + i, int(y // 40) + j), ()))
        if area:
            return area[0] <= x * 100.0 <= area[2] and area[1] <= y * 100.0 <= area[3]
        return not chunk or chunk_of(town_, x, y) == chunk

    assets = Assets(imported(world_buildings_pieces.Catalog()))
    if not assets.catalog.rows:
        unreal.log_warning('world_buildings: no model has been imported yet; everything is made of boxes')
    maker = Builder(assets)
    maker.pooling = town
    maker.chunk = chunk
    lots = {l['id']: l for l in data['lots']}
    # By the lot, not by the house: what belongs together is raised together.
    buildings = [b for b in data['buildings'] if wanted(b.lot['x'], b.lot['y'], b.lot['town'], b.lot['id'])]
    street, wires = world_buildings_town.dress(data) if town else ([], [])
    cells = {}
    for p in data['props']:
        lot = lots[p['lot']]
        if wanted(lot['x'], lot['y'], lot['town'], lot['id']):
            cells.setdefault((int(p['x'] // CELL), int(p['y'] // CELL)), ([], []))[0].append(p)
    for p in street:
        if wanted(p['x'], p['y'], p.get('town')):
            cells.setdefault((int(p['x'] // CELL), int(p['y'] // CELL)), ([], []))[0].append(p)
    for w in wires:
        if wanted(w['x'], w['y'], w.get('town')):
            cells.setdefault((int(w['x'] // CELL), int(w['y'] // CELL)), ([], []))[1].append(w)

    failed = []
    with unreal.ScopedSlowTask(len(buildings) + len(cells), 'Raising the towns') as task:
        task.make_dialog(True)
        for n, b in enumerate(buildings):
            if task.should_cancel():
                raise RuntimeError('cancelled')
            task.enter_progress_frame(1, b.id)
            try:
                maker.building(b)
            except Exception as e:
                failed.append('%s: %s' % (b.id, e))
            if n % 150 == 149:
                unreal.SystemLibrary.collect_garbage()
        maker.finish()
        for key, (props, spans) in sorted(cells.items()):
            task.enter_progress_frame(1, 'streets')
            x, y = (key[0] + 0.5) * CELL, (key[1] + 0.5) * CELL
            z = props[0]['z'] if props else spans[0]['z']
            marks = [p for p in props if p['n'] in world_buildings_town.MARKS]
            rows, lamps = world_buildings_pieces.outdoors(props, spans, assets.catalog, key)
            for r in rows + lamps:
                r['x'], r['y'], r['z'] = r['x'] - x, r['y'] - y, r['z'] - z
            maker.part(rows, lamps, _transform(x, y, z), '%s_yard_%d_%d' % (label, *key) if label else 'Yard_%d_%d' % key, 'yards', 'YARD', lamp_habit='street')
            if marks:
                try:
                    maker.marks(marks, '%s_%d_%d' % (label or 'Street', *key))
                except Exception as e:
                    # Never worth a town.
                    unreal.log_warning('world_buildings: stains of a street: %s' % e)
    log('%(parts)d parts with %(components)d components and %(instances)d pieces, %(doors)d doors, %(lamps)d lamps' % maker.count)
    if assets.lost:
        unreal.log_warning('world_buildings: not imported: ' + ', '.join('%s (%d)' % q for q in sorted(assets.lost.items())[:60]))
    missing = sorted(assets.catalog.missing.items(), key=lambda q: -q[1])[:30]
    if missing:
        log('still made of boxes: ' + ', '.join('%s (%d)' % q for q in missing))
    maker.count['failed'] = len(failed)
    if failed:
        text = '%d buildings failed: %s' % (len(failed), ' | '.join(failed[:20]))
        if not chunk or len(failed) * 4 > len(buildings):
            raise RuntimeError(text)
        # The rest of the town is worth keeping.
        unreal.log_error('world_buildings: ' + text)
    return maker.count


def build(only=None):
    return populate(None, only)
