"""The test map: a small yard with things to walk on, through, under and around. Real sizes, engine shapes, no art.

Data axes as everywhere: X north, Y east, centimetres. The player starts at the south end looking north.
"""
import unreal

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


def _materials():
    parent = unreal.load_asset(SHAPES + 'BasicShapeMaterial')
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    result = {}
    for name, (r, g, b, rough) in COLOURS.items():
        path = f'{FOLDER}/MI_{name}'
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            instance = unreal.load_asset(path)
        else:
            instance = tools.create_asset('MI_' + name, FOLDER, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        edit = unreal.MaterialEditingLibrary
        edit.set_material_instance_parent(instance, parent)
        edit.set_material_instance_vector_parameter_value(instance, 'Color', unreal.LinearColor(r, g, b, 1))
        edit.set_material_instance_scalar_parameter_value(instance, 'Roughness', rough)
        edit.update_material_instance(instance)
        unreal.EditorAssetLibrary.save_loaded_asset(instance)
        result[name] = instance
    return result


def build():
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

    # Mid-morning sun in real units, sky, haze.
    sun = spawn(unreal.DirectionalLight, 'Sun', (0, 0, 1000), pitch=-38, yaw=-140)
    sun.light_component.set_editor_properties({
        'mobility': unreal.ComponentMobility.MOVABLE, 'intensity': 75000.0, 'atmosphere_sun_light': True, 'light_source_angle': 0.53})
    spawn(unreal.SkyAtmosphere, 'Sky')
    spawn(unreal.VolumetricCloud, 'Clouds')
    sky = spawn(unreal.SkyLight, 'Sky light', (0, 0, 1000))
    sky.light_component.set_editor_properties({'mobility': unreal.ComponentMobility.MOVABLE, 'real_time_capture': True})
    haze = spawn(unreal.ExponentialHeightFog, 'Haze')
    haze.component.set_editor_property('fog_density', 0.008)

    # One place for each of the six players.
    for index in range(6):
        spawn(unreal.PlayerStart, f'Player start {index + 1}', (-700 - 150 * (index // 3), 150 * (index % 3 - 1), 100))

    game_mode = unreal.load_class(None, '/Script/BCSandbox.BCSandboxGameMode')
    world.get_world_settings().set_editor_property('default_game_mode', game_mode)
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
        raise RuntimeError('could not save ' + MAP)
