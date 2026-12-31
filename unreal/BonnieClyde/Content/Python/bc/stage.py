"""Ground, horizon, plants and light for maps that are not the real world: the test map, and what lies around the Grapevine slice.
Everything takes what has been imported so far and falls back to plain colours, so it works on the first day and gets better with every import.

build() runs after the art was imported and lays the test map again, now with real surfaces. By hand:
    from bc import sandbox; sandbox.build()                 the test map with a sun of its own
    from bc import sandbox; sandbox.build(weather=True)     the same yard under BCEnvironment: clock, weather, seasons, night. Then BC.Time 19, BC.Weather Storm 0 now"""
import math
import os
import random

import unreal

SURFACES = '/Game/Generated/Surfaces'
NATURE = '/Game/Generated/Art/nature'
EAL = unreal.EditorAssetLibrary


def warn(text):
    unreal.log_warning('stage: ' + text)


def tiled(path, layers, fallback, box=False, scalars=None, tints=None, phys=None, road=None):
    """A Layered material on world coordinates, or a plain colour. layers: up to three texts, each a list of surfaces of which the first that exists is used.
    fallback: r g b roughness. road: 0 the road itself, 1 the pavement, 2 the land beside it, for ground that bc/slice.py has laid; B and C then follow the wheels."""
    try:
        from bc import materials as mat
        from bc import world
        textures, vectors, amounts = {}, {}, {}
        for letter, wanted in zip('ABC', list(layers) + [layers[0]] * (3 - len(layers))):
            name, maps, size = world.surface(wanted)
            if not name:
                raise RuntimeError('no surface ' + wanted)
            textures.update({f'{letter} {k}': v for k, v in maps.items()})
            loose = 0. if any(w in name for w in ('brick', 'board', 'plank', 'sidewalk', 'clap')) else 1.
            vectors[f'{letter} Tile'] = (size, loose, 1.)
            vectors[f'{letter} Tint'] = (tints or {}).get(letter, (1, 1, 1))
        if road == 0:
            # Blackland and grey-brown clay (10YR 6/3 of the soil charts, red to blue 2.2) instead of the 2.9 of the picture. As bright as before. Compare: BC.Look.Set RoadSoil 0.
            vectors['SoilGain'] = (.95, 1.02, 1.22)
        for letter in 'BC'[:len(layers) - 1]:
            amounts[f'{letter} Amount'] = .35
        if road is not None:
            amounts['RoadPlace'] = float(road)
        return mat.instance(path, 'Layered', textures=textures, vectors=vectors, scalars={**amounts, **(scalars or {})}, switches={'BoxEdges': box, 'Road': road is not None}, phys=phys)
    except Exception as e:
        warn(f'{path.rsplit("/", 1)[1]} is a plain colour: {e}')
        return plain(path, fallback)


def plain(path, colour):
    folder, name = path.rsplit('/', 1)
    if EAL.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    edit = unreal.MaterialEditingLibrary
    edit.set_material_instance_parent(mi, unreal.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
    edit.clear_all_material_instance_parameters(mi)
    edit.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(*colour[:3], 1))
    edit.set_material_instance_scalar_parameter_value(mi, 'Roughness', colour[3])
    edit.update_material_instance(mi)
    EAL.save_loaded_asset(mi)
    return mi


def ball(path, colour, rough, metal=0.):
    """One even surface, without age or dust, for the chart."""
    try:
        from bc import materials as mat
        return mat.instance(path, 'Surface', scalars=dict(RoughnessScale=rough, MetalScale=metal, Macro=0, Grime=0, Streaks=0, Dust=0, Grain=0, Porous=0), vectors={'Tint': colour}, textures={'ORM': mat.core('UnitORM')})
    except Exception as e:
        warn(f'chart: {e}')
        return plain(path, (*colour, rough))


def far_land(folder, inner=16000.0, outer=4500000.0, spokes=192, rings=72, seed=5):
    """A ring of low hills from 160 m to 45 km around the origin, so that no picture ends in a straight edge. Returns the mesh."""
    from bc import slice as cut
    rnd = random.Random(seed)
    waves = [(rnd.uniform(0, 6.283), 6.283 / size, high, rnd.uniform(0, 6.283)) for size, high in ((9000, 45), (23000, 150), (61000, 420), (170000, 1300), (520000, 3600))]

    def height(x, y):
        away = math.hypot(x, y)
        rise = min(1.0, max(0.0, (away - inner) / 60000.0))
        z = sum(high * math.sin((x * math.cos(a) + y * math.sin(a)) * k + p) * min(1.0, away * k / 12.0) for a, k, high, p in waves)
        # The land drops away behind the curve of the earth.
        return -4.0 + (z + 120.0 + min(away * .011, 6000.0)) * rise * rise * (3 - 2 * rise) - away * away / (2 * 637100000.0 * 1.17)
    sheet = cut.Sheet(0.0, 0.0, 0.0)
    rows = []
    for r in range(rings + 1):
        away = inner * (outer / inner) ** (r / rings)
        row = []
        for s in range(spokes):
            a = 2 * math.pi * s / spokes
            x, y = away * math.cos(a), away * math.sin(a)
            step = away * .02
            gx, gy = height(x - step, y) - height(x + step, y), height(x, y - step) - height(x, y + step)
            n = math.sqrt(gx * gx + gy * gy + 4 * step * step)
            row.append(sheet.vertex('Ground', x, y, height(x, y), (gx / n, gy / n, 2 * step / n)))
        rows.append(row)
    index = sheet.slot('Ground')[2]
    for low, high in zip(rows, rows[1:]):
        for s in range(spokes):
            t = (s + 1) % spokes
            a, b, c, d = low[s], high[s], high[t], low[t]
            index.extend((a, c, b, a, d, c))
    work = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport', 'stage')
    os.makedirs(work, exist_ok=True)
    path = os.path.join(work, 'FarLand.glb')
    sheet.write(path)
    options = unreal.BCGlbOptions()
    for key, value in dict(folder=folder, model='FarLand', missing_collision=unreal.BCMissingCollision.NONE).items():
        options.set_editor_property(key, value)
    ground = tiled(folder + '/MI_FarLand', ('grass_dry', 'grass_green grass_dry', 'forest_leaves leaf_litter grass_dry'), (.27, .22, .12, .97), scalars={'Macro': 1.})
    result = unreal.BCGlbImporter.import_model(path, options, {unreal.Name('Ground'): ground})
    model, messages = result if isinstance(result, tuple) else (result, [])
    for m in messages:
        warn(str(m))
    mesh = next((p.get_editor_property('mesh') for p in (model.get_editor_property('parts') if model else ()) if p.get_editor_property('mesh')), None)
    if not mesh:
        raise RuntimeError('the far land was not imported')
    EAL.save_loaded_asset(mesh, False)
    EAL.save_loaded_asset(model, False)
    return mesh


def plants(spawn, keep_clear, reach=9000.0, seed=11):
    """Grass, weeds, straw and stones round the yard, a few trees further out. keep_clear: [(x0, y0, x1, y1)]. Nothing of it is solid. Returns how many."""
    found = {}
    if EAL.does_directory_exist(NATURE):
        for path in EAL.list_assets(NATURE, recursive=False, include_folder=False):
            name = path.rsplit('/', 1)[1].split('.')[0]
            if name.startswith('SM_'):
                found[name[3:]] = path.split('.')[0]
    # name, tries on two hundred square metres, smallest and largest size, how strongly it gathers in patches
    mix = [('grass_bluestem_a', 7, .7, 1.1, 1), ('grass_bluestem_b', 7, .7, 1.1, 1), ('grass_short_a', 9, .8, 1.3, .6), ('grass_dust', 9, .7, 1.2, .5), ('weed_ragweed', .9, .5, 1., .8), ('weed_dead_stalks', 1.1, .6, 1., .8),
           ('weed_thistle', .5, .7, 1.1, .5), ('straw_scatter', 1.6, .8, 1.3, .2), ('stones_field', .9, .6, 1.1, .3)]
    trees = [('tree_post_oak_mature', 7200, 3900), ('tree_mesquite_mature', 5200, -2600), ('tree_mesquite_old', -3300, 6900), ('tree_post_oak_young', 6100, 5200), ('tree_live_oak_mature', 12500, -900), ('tree_pecan_mature', 9800, 9300), ('tree_dead_plains', 3900, -6100), ('tree_cottonwood_mature', 14800, 5200)]
    rnd = random.Random(seed)
    patches = [(rnd.uniform(-reach, reach), rnd.uniform(-reach, reach), rnd.uniform(300, 1300)) for _ in range(90)]
    part = spawn(unreal.BCBuildingPart, 'Plants', (0, 0, 0))
    count = 0

    def add(name, places, cull):
        nonlocal count
        mesh = unreal.load_asset(found[name]) if name in found else None
        if not isinstance(mesh, unreal.StaticMesh) or not places:
            return
        options = unreal.BCPieceOptions()
        options.set_editor_property('collision', 'None')
        options.set_editor_property('cull_distance', cull)
        part.add_pieces(mesh, places, options, [])
        count += len(places)
    for name, dense, small, large, gather in mix:
        if name not in found:
            continue
        places = []
        for _ in range(int(dense * (2 * reach / 1000) ** 2 / 2)):
            x, y = rnd.uniform(-reach, reach), rnd.uniform(-reach, reach)
            if any(a < x < c and b < y < d for a, b, c, d in keep_clear):
                continue
            inside = any(math.hypot(x - px, y - py) < r for px, py, r in patches)
            if not inside and rnd.random() < gather:
                continue
            size = rnd.uniform(small, large)
            places.append(unreal.Transform(location=unreal.Vector(x, y, -1.5), rotation=unreal.Rotator(roll=0, pitch=0, yaw=rnd.uniform(0, 360)), scale=unreal.Vector(size, size, size * rnd.uniform(.85, 1.15))))
        add(name, places, 11000.0)
    for name, x, y in trees:
        add(name, [unreal.Transform(location=unreal.Vector(x, y, -12), rotation=unreal.Rotator(roll=0, pitch=0, yaw=rnd.uniform(0, 360)), scale=unreal.Vector(1, 1, 1))], 0.0)
    if not count:
        warn('no plants yet: they come with import_art, area nature')
    return count


def chart(spawn, folder, at):
    """Grey card, white, black, matt grey ball and mirror ball: what the light really is, in every round. Real reflectances: 0.9, 0.18 and 0.03."""
    x, y = at
    swatches = [('White', (.86, .86, .85), .9, 0.), ('Grey', (.18, .18, .18), .9, 0.), ('Black', (.03, .03, .03), .9, 0.), ('Skin', (.42, .25, .17), .55, 0.), ('Sky', (.11, .19, .34), .9, 0.), ('Leaf', (.10, .15, .05), .9, 0.)]
    for i, (name, colour, rough, metal) in enumerate(swatches):
        card = spawn(unreal.StaticMeshActor, 'Chart ' + name, (x - 50 + 20 * i, y, 30), 0)
        card.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
        card.set_actor_scale3d(unreal.Vector(.196, .012, .30))
        card.static_mesh_component.set_material(0, ball(f'{folder}/MI_Chart_{name}', colour, rough, metal))
        card.static_mesh_component.set_collision_profile_name('NoCollision')
    for name, dx, colour, rough, metal in (('MattBall', -45, (.18, .18, .18), .95, 0.), ('MirrorBall', 45, (.95, .95, .95), .02, 1.)):
        b = spawn(unreal.StaticMeshActor, 'Chart ' + name, (x + dx, y + 45, 15), 0)
        b.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Sphere'))
        b.set_actor_scale3d(unreal.Vector(.3, .3, .3))
        b.static_mesh_component.set_material(0, ball(f'{folder}/MI_Chart_{name}', colour, rough, metal))
        b.static_mesh_component.set_collision_profile_name('NoCollision')


def light(spawn, pitch=-34.0, yaw=-140.0):
    """Late afternoon with dust in the air, in real units, without BCEnvironment. The picture settings are those of ABCEnvironmentRig by day."""
    movable = unreal.ComponentMobility.MOVABLE
    sun = spawn(unreal.DirectionalLight, 'Sun', (0, 0, 1000), yaw, pitch)
    # 133,000 lux arrive above the air; the atmosphere takes its share and gives the colour.
    sun.light_component.set_editor_properties({'mobility': movable, 'intensity': 128000.0, 'atmosphere_sun_light': True, 'light_source_angle': 0.533, 'cast_cloud_shadows': True, 'volumetric_scattering_intensity': 1.0})
    air = spawn(unreal.SkyAtmosphere, 'Sky')
    set_all(air.get_component_by_class(unreal.SkyAtmosphereComponent), mie_scattering_scale=.05, mie_absorption_scale=.0055, ground_albedo=unreal.Color(r=112, g=96, b=70, a=255))
    # No clouds: the engine's default layer hung as a dark lid over the first pictures of cars, took the blue fill out of every shadow and cost GPU time.
    # Real clouds come with ABCEnvironmentRig.
    sky = spawn(unreal.SkyLight, 'Sky light', (0, 0, 1000))
    sky.light_component.set_editor_properties({'mobility': movable, 'real_time_capture': True})
    haze = spawn(unreal.ExponentialHeightFog, 'Haze')
    # 25 km of sight, half as thick 600 m up. Fog that hugs the ground turns into a dark wall at the horizon, which is what the first pictures showed.
    set_all(haze.component, fog_density=.0023, fog_height_falloff=.0167, enable_volumetric_fog=True, volumetric_fog_albedo=unreal.Color(r=242, g=236, b=224, a=255), volumetric_fog_scattering_distribution=.6, volumetric_fog_distance=14000.0,
            # Ignored while r.SupportExpFogMatchesVolumetricFog is on; without it, light of the sun scattered evenly: 75,000 lux by 4 pi.
            fog_inscattering_luminance=unreal.LinearColor(5400.0, 5000.0, 4300.0, 1.0), directional_inscattering_luminance=unreal.LinearColor(5200.0, 4500.0, 3500.0, 1.0), directional_inscattering_exponent=6.0)
    # The limit of the meter is a grey card in this sun: 60,000 lux on the ground, log2(60,000 / pi) = 14.2. It was 15.6 with bias -.25, which made the first cars 1.6 stops too dark.
    volume = spawn(unreal.PostProcessVolume, 'Picture')
    volume.set_editor_property('unbound', True)
    settings = volume.get_editor_property('settings')
    for key, value in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_HISTOGRAM, auto_exposure_min_brightness=4.2, auto_exposure_max_brightness=14.2, auto_exposure_bias=0.0, auto_exposure_low_percent=55.0, auto_exposure_high_percent=92.0,
                           local_exposure_shadow_contrast_scale=.72, local_exposure_highlight_contrast_scale=.8, bloom_method=unreal.BloomMethod.BM_SOG, bloom_intensity=.55, bloom_threshold=-1.0, vignette_intensity=.32, film_slope=.84, film_toe=.5, film_shoulder=.3, film_grain_intensity=.1, motion_blur_amount=.35).items():
        try:
            settings.set_editor_property('override_' + key, True)
            settings.set_editor_property(key, value)
        except Exception as e:
            warn(f'picture: {key}: {e}')
    volume.set_editor_property('settings', settings)
    for actor in (sun, air, sky, haze, volume):
        actor.set_editor_property('tags', [unreal.Name('BCTestLight')])


# ================================================================ the slice of the real map, bc/slice.py
# The picture of the green grass is a lawn in the shade: fresh grass in the sun is lighter and yellower.
MAY = {'A': (1.22, 1.50, 1.20), 'C': (.92, .95, .85)}


def slice_materials(folder):
    """What bc/slice.py paints its ground with: name of the slot -> material."""
    rows = dict(Ground=(('grass_green grass_dry', 'dirt_road soil_brown', 'grass_dry soil_brown'), (.13, .14, .06, .96), {'Macro': 1., 'A Amount': .6, 'B Amount': 1., 'C Amount': 1.}, 'Dirt'), Street=(('dirt_road red_clay', 'gravel dirt_road', 'soil_brown mud'), (.30, .25, .19, .9), {'Macro': .7, 'Dust': .2}, 'Dirt'),
                Walk=(('concrete_sidewalk concrete_board', 'dirt_road sand'), (.38, .36, .33, .85), {'Grime': .35, 'Dust': .25, 'C Amount': 1.}, 'Stone'), Deck=(('planks_weathered boardwalk',), (.24, .17, .11, .85), {'Dust': .2}, 'Wood'))
    return {unreal.Name(name): tiled(f'{folder}/MI_{name}', layers, colour, scalars=scalars, phys=phys, road=dict(Street=0, Walk=1, Ground=2).get(name), tints=MAY if name == 'Ground' else None) for name, (layers, colour, scalars, phys) in rows.items()}


def slice_scenery(plan, heights, spawn, folder):
    """The rest of the map as coarse land without a body, the horizon, and all plants, so that Grapevine lies in Texas and not on a tray. Each part may fail alone."""
    from bc import slice as cut
    from bc import world

    def land(step=40):
        """Everything the slice left out, one point in 40 metres, a little too low so that it never cuts through the real ground."""
        sheet, known, grown = cut.Sheet(0.0, 0.0, 0.0), {}, None
        try:
            grown = cut.Grown()
        except Exception as e:
            warn(f'the coarse land is the same everywhere: {e}')
        have = {(tx, ty) for tx, ty in plan.tiles}

        def corner(ix, iy):
            if (ix, iy) not in known:
                gx, gy = heights.at(ix - step, iy) - heights.at(ix + step, iy), heights.at(ix, iy - step) - heights.at(ix, iy + step)
                n = math.sqrt(gx * gx + gy * gy + (200.0 * step) ** 2)
                known[ix, iy] = sheet.vertex('Ground', cut.ORIGIN + ix * 100, cut.ORIGIN + iy * 100, heights.at(ix, iy) - 90.0, (gx / n, gy / n, 200.0 * step / n), grown=grown.at(ix, iy) if grown else (1.0, 1.0))
            return known[ix, iy]
        index = sheet.slot('Ground')[2]
        for ix in range(0, cut.GRID - step, step):
            for iy in range(0, cut.GRID - step, step):
                # Left out where all four corners stand on tiles of the slice.
                if all((x // cut.TILE * cut.TILE, y // cut.TILE * cut.TILE) in have for x in (ix, ix + step) for y in (iy, iy + step)):
                    continue
                a, b, c, d = corner(ix, iy), corner(ix + step, iy), corner(ix + step, iy + step), corner(ix, iy + step)
                index.extend((a, c, b, a, d, c))
        path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport', 'CoarseLand.glb')
        os.makedirs(os.path.dirname(path), exist_ok=True)
        sheet.write(path)
        options = unreal.BCGlbOptions()
        for key, value in dict(folder=folder + '/Ground', model='CoarseLand', missing_collision=unreal.BCMissingCollision.NONE).items():
            options.set_editor_property(key, value)
        result = unreal.BCGlbImporter.import_model(path, options, {unreal.Name('Ground'): tiled(folder + '/MI_CoarseLand', ('grass_green grass_dry', 'dirt_road soil_brown', 'grass_dry soil_brown'), (.15, .16, .07, .97), scalars={'Macro': 1., 'A Amount': .6, 'B Amount': 1., 'C Amount': 1.}, tints=MAY)})
        model = result[0] if isinstance(result, tuple) else result
        mesh = next((p.get_editor_property('mesh') for p in (model.get_editor_property('parts') if model else ()) if p.get_editor_property('mesh')), None)
        if not mesh:
            raise RuntimeError('not imported')
        EAL.save_loaded_asset(mesh, False)
        EAL.save_loaded_asset(model, False)
        actor = spawn(unreal.StaticMeshActor, 'Coarse land', (0, 0, 0))
        actor.static_mesh_component.set_static_mesh(mesh)
        actor.static_mesh_component.set_collision_profile_name('NoCollision')

    def horizon():
        world.build_materials()
        if not unreal.BCWorldBuilder.reload_data() or not unreal.BCWorldBuilder.build_horizon():
            raise RuntimeError('see the log above')

    def grow():
        keeper = spawn(unreal.BCFoliageManager, 'Plants', (0, 0, 0))
        keeper.set_editor_property('foliage', world.foliage_set())

    def weeds():
        """In the joints of pavements, at posts and fences: what the plants of the land cannot do, because they know nothing of pavements."""
        from bc import world_buildings as wb
        data = wb.plan()
        street, _ = wb.world_buildings_town.dress(data)
        mine = {l['id'] for l in data['lots'] if l['id'].startswith(tuple(plan.lots))}
        near = [(b.x, b.y) for b in data['buildings'] if b.lot['id'] in mine]
        posts = [(p['x'] * 100, p['y'] * 100, p['z'] * 100) for p in street if any(w in p['n'] for w in ('pole', 'lamp', 'post', 'hydrant', 'letter_box')) and any(math.hypot(p['x'] - x, p['y'] - y) < 40 for x, y in near)]
        # Fences of the yards: a tuft now and then along each piece.
        posts += [(q[0] * 100, q[1] * 100, p['z'] * 100) for p in data['props'] if p['lot'] in mine and 'fence' in p['n'] for q in p['q'][:2]]
        part, count = spawn(unreal.BCBuildingPart, 'Weeds', (0, 0, 0)), 0
        for name, places in cut.weeds(plan, posts).items():
            mesh = next((m for m in (unreal.load_asset(f'{NATURE}/SM_{name}'),) if isinstance(m, unreal.StaticMesh)), None)
            if not mesh:
                warn(f'weeds: no {name}')
                continue
            options = unreal.BCPieceOptions()
            options.set_editor_property('collision', 'None')
            options.set_editor_property('cull_distance', 4500.0)
            options.set_editor_property('cast_shadow', False)
            part.add_pieces(mesh, [unreal.Transform(location=unreal.Vector(x, y, z), rotation=unreal.Rotator(roll=0, pitch=0, yaw=yaw), scale=unreal.Vector(s, s, s)) for x, y, z, yaw, s in places], options, [])
            count += len(places)
        unreal.log(f'stage: {count} weeds in pavements, at posts and fences')
    for what, run in (('coarse land', land), ('horizon', horizon), ('plants', grow), ('weeds', weeds)):
        try:
            run()
        except Exception as e:
            warn(f'slice: {what}: {e}')


def set_all(thing, **values):
    for key, value in values.items():
        try:
            thing.set_editor_property(key, value)
        except Exception as e:
            warn(f'{thing.get_class().get_name() if thing else "nothing"}.{key}: {e}')


def build():
    from bc import sandbox
    sandbox.build()
