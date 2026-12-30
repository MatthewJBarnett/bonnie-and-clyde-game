"""The test map: a small yard with things to walk on, through, under and around, at real sizes. The shapes are the engine's; surfaces, plants and the
land around them are ours as soon as they are imported (bc/stage.py). Pictures of every round are taken here, see docs/unreal/GRAPHICS.md.

Data axes as everywhere: X north, Y east, centimetres. The player starts at the south end looking north. Automatic tests know the places of the
platform, the ramp and the shop: do not move them, and put nothing solid between them.
"""
import unreal

from bc import stage

FOLDER = '/Game/Generated/Sandbox'
MAP = FOLDER + '/L_Sandbox'
SHAPES = '/Engine/BasicShapes/'

COLOURS = {
    'Dirt': (0.20, 0.145, 0.095, 0.95),
    'Concrete': (0.36, 0.34, 0.31, 0.85),
    'Brick': (0.23, 0.075, 0.05, 0.9),
    'Wood': (0.17, 0.095, 0.045, 0.7),
    'CarBlack': (0.012, 0.012, 0.014, 0.25),
}


# Our surfaces for the same names. The first that exists is used, see stage.tiled.
SURFACES = {
    'Dirt': dict(layers=('dirt_road red_clay', 'soil_brown gravel', 'gravel dirt_road'), scalars={'Macro': .9, 'Dust': .15}, phys='Dirt'),
    'Concrete': dict(layers=('concrete_sidewalk concrete_board',), box=True, scalars={'Grime': .3, 'Dust': .1, 'EdgeRadius': 1.2}, phys='Stone'),
    'Brick': dict(layers=('brick_red',), box=True, scalars={'Grime': .25, 'Streaks': .4, 'Splash': 45., 'EdgeRadius': .5}, phys='Brick'),
    'Wood': dict(layers=('planks_weathered boardwalk',), box=True, scalars={'Grime': .2, 'EdgeRadius': .6}, phys='Wood'),
}


def _materials():
    return {name: stage.tiled(f'{FOLDER}/MI_{name}', SURFACES[name]['layers'], colour, **{k: v for k, v in SURFACES[name].items() if k != 'layers'}) if name in SURFACES else stage.plain(f'{FOLDER}/MI_{name}', colour)
            for name, colour in COLOURS.items()}


def build(weather=False):
    """weather: no lights of its own; ABCEnvironmentRig stands in the map, and its tag tells the game to run BCEnvironment here."""
    materials = _materials()
    world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    def spawn(cls, name, at=(0, 0, 0), pitch=0, yaw=0):
        actor = actors.spawn_actor_from_class(cls, unreal.Vector(*at), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
        actor.set_actor_label(name)
        return actor

    def shape(name, material, size, at, pitch=0, yaw=0, mesh='Cube'):
        """size and at in centimetres. at is the middle of the underside, unless the shape is tilted."""
        actor = spawn(unreal.StaticMeshActor, name, (at[0], at[1], at[2] + size[2] / 2), pitch, yaw)
        component = actor.static_mesh_component
        component.set_static_mesh(unreal.load_asset(SHAPES + mesh))
        component.set_material(0, materials[material])
        actor.set_actor_scale3d(unreal.Vector(size[0] / 100, size[1] / 100, size[2] / 100))
        return actor

    # Ground out to the horizon and a pavement with a 15 cm kerb.
    shape('Ground', 'Dirt', (600000, 600000, 100), (0, 0, -100))
    shape('Pavement', 'Concrete', (1800, 300, 15), (300, 500, 0))

    # A brick shop: 7 x 6 m, 3.4 m walls 25 cm thick, a 1.0 x 2.1 m door in the west wall, a flat roof.
    x, y, z = 300, 960, 15
    shape('Shop floor', 'Wood', (700, 620, 15), (x, y, 0))
    shape('Shop north wall', 'Brick', (25, 620, 340), (x + 337.5, y, z))
    shape('Shop south wall', 'Brick', (25, 620, 340), (x - 337.5, y, z))
    shape('Shop east wall', 'Brick', (650, 25, 340), (x, y + 297.5, z))
    shape('Shop front, north part', 'Brick', (275, 25, 340), (x + 187.5, y - 297.5, z))
    shape('Shop front, south part', 'Brick', (275, 25, 340), (x - 187.5, y - 297.5, z))
    shape('Shop front, over the door', 'Brick', (100, 25, 130), (x, y - 297.5, z + 210))
    shape('Shop roof', 'Concrete', (700, 620, 20), (x, y, z + 340))
    shape('Counter', 'Wood', (300, 60, 105), (x, y + 130, z))

    # Eight steps of 17 x 28 cm up to a loading platform, with a ramp down the far side.
    for step in range(8):
        shape(f'Step {step + 1}', 'Concrete', (28, 200, 17 * (step + 1)), (600 + 28 * step, -600, 0))
    shape('Platform', 'Concrete', (400, 300, 136), (1010, -600, 0))
    shape('Ramp', 'Wood', (520, 200, 12), (1461, -600, 56), pitch=-15.2)

    # A block the size of a 1930 Model A sedan, crates to jump on, and posts for the camera to get past.
    shape('Car-sized block', 'CarBlack', (390, 170, 180), (450, 150, 0))
    shape('Crate, 40 cm', 'Wood', (90, 90, 40), (0, -450, 0), yaw=12)
    shape('Crate, 80 cm', 'Wood', (90, 90, 80), (95, -450, 0), yaw=-6)
    for index in range(4):
        shape(f'Post {index + 1}', 'Wood', (22, 22, 420), (-100 + 350 * index, -180, 0), mesh='Cylinder')

    def attempt(what, run):
        """The yard is needed for testing even when its scenery fails."""
        try:
            run()
        except Exception as e:
            unreal.log_warning(f'sandbox: {what}: {e}')

    def place(cls, name, at=(0, 0, 0), yaw=0, pitch=0):
        return spawn(cls, name, at, pitch, yaw)

    def land():
        mesh = stage.far_land(FOLDER)
        far = place(unreal.StaticMeshActor, 'Far land')
        far.static_mesh_component.set_static_mesh(mesh)
        far.static_mesh_component.set_collision_profile_name('NoCollision')
    attempt('far land', land)
    # Free for walking, driving and the row of ten people that BC.Sandbox.Lineup photographs.
    attempt('plants', lambda: stage.plants(place, [(-1500, -900, 2300, 1500), (-7600, -5600, -4600, -2400)]))
    attempt('chart', lambda: stage.chart(place, FOLDER, (1290, -1310)))

    if weather:
        rig = place(unreal.BCEnvironmentRig, 'Environment')
        rig.set_editor_property('tags', [unreal.Name('BCWeather')])
    else:
        stage.light(place)

    # One place for each of the six players.
    for index in range(6):
        spawn(unreal.PlayerStart, f'Player start {index + 1}', (-700 - 150 * (index // 3), 150 * (index % 3 - 1), 100))

    game_mode = unreal.load_class(None, '/Script/BCSandbox.BCSandboxGameMode')
    world.get_world_settings().set_editor_property('default_game_mode', game_mode)
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
        raise RuntimeError('could not save ' + MAP)
