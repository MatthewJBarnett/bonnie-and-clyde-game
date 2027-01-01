"""People, crowds and traffic: writes the population asset, the animation banks of the crowd, merged bodies for traffic cars, and the State Trees.

Runs after characters and vehicles. Reads what they made:
  /Game/Generated/Characters/DA_Body_<look>   one body with its outfits (BCCharacterBody); <look> is an id from LOOKS below
  /Game/Generated/Characters/DA_AnimSet       the shared clips (BCAnimSet)
  /Game/Generated/Art/vehicles/DA_<model>     the parts of a car (BCModelAsset)
Writes /Game/Generated/AI/...  Safe to run again. Whatever art is missing is reported and replaced by a stand-in in the game.
"""
import json
import os
import re

import unreal

from bc import compiled, emptying

ROOT = '/Game/Generated/AI'
PEOPLE = '/Game/Generated/Characters'
CARS = '/Game/Generated/Art/vehicles'
LIB = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

# Must stay in step with UBCPeopleSubsystem::GetPopulation, which is used until this asset exists.
# id: (woman, share of the crowd in the city, small towns, countryside)
LOOKS = {
    'man_town': (False, 6, 4, 1), 'woman_town': (True, 6, 4, 1), 'worker': (False, 3, 2, 1), 'farmer': (False, 0.5, 3, 5),
    'woman_country': (True, 0.5, 3, 4), 'hobo': (False, 0.7, 0.6, 1), 'banker': (False, 1, 0.3, 0), 'waitress': (True, 0.4, 0.3, 0),
    'preacher': (False, 0.2, 0.2, 0.1), 'guard': (False, 0, 0, 0), 'deputy': (False, 0, 0, 0), 'police': (False, 0, 0, 0),
    'ranger': (False, 0, 0, 0), 'gangster': (False, 0, 0, 0), 'moonshiner': (False, 0, 0, 0), 'doctor': (False, 0, 0, 0),
    'hamer': (False, 0, 0, 0),
    'clerk': (False, 1.2, 0.8, 0.1), 'well_off_man': (False, 1.2, 0.2, 0), 'well_off_woman': (True, 1, 0.2, 0), 'musician': (False, 0.2, 0.1, 0),
    'miner': (False, 0.1, 0.3, 0.3), 'drifter': (False, 0.3, 0.4, 0.8), 'nurse': (True, 0.2, 0.05, 0), 'sheriff': (False, 0, 0, 0),
}
# In the city, in towns and in the country there are more looks than these: man_town_2, man_town_3 and so on are further bodies of the same preset,
# as many as bc/characters.py has imported. They become further dresses of the look, so that they share its part of the crowd and everybody's seed
# picks one of them. Named residents have a body under their own id; they get a look without a share, see residents().
# Until a look has a body of its own it borrows one of these.
BORROW = {
    'woman_country': ['woman_town'], 'waitress': ['woman_town'], 'worker': ['farmer', 'man_town'], 'farmer': ['worker', 'man_town'], 'hobo': ['worker', 'farmer', 'man_town'],
    'police': ['deputy', 'guard'], 'deputy': ['police', 'guard'], 'guard': ['police', 'deputy'], 'ranger': ['deputy'], 'hamer': ['ranger', 'deputy'],
    'clerk': ['banker', 'man_town'], 'well_off_man': ['banker', 'man_town'], 'well_off_woman': ['woman_town'], 'musician': ['man_town'], 'miner': ['worker', 'man_town'],
    'drifter': ['hobo', 'worker', 'man_town'], 'nurse': ['waitress', 'woman_town'], 'sheriff': ['deputy', 'ranger'],
    'banker': ['man_town'], 'doctor': ['banker', 'man_town'], 'preacher': ['banker', 'man_town'], 'gangster': ['banker', 'man_town'], 'moonshiner': ['farmer', 'man_town'],
}
# Clip of UBCNPCAnimInstance -> names in the shared set, best first.
CLIPS = {
    'idle': ['idle', 'idle_stand'], 'walk': ['walk'], 'run': ['run', 'sprint'], 'crouch': ['crouch_idle', 'crouch'], 'crouch_walk': ['crouch_walk'],
    'aim_pistol': ['aim_pistol', 'aim'], 'aim_rifle': ['aim_rifle', 'aim_pistol'], 'reload': ['reload', 'reload_revolver'], 'cower': ['cower', 'crouch_idle'],
    'hands_up': ['hands_up'], 'sit': ['sit'], 'sit_car': ['sit_car', 'sit'], 'drive': ['drive', 'sit'], 'drive_high': ['drive_high', 'drive', 'sit'], 'talk': ['talk'], 'look': ['look', 'look_around', 'idle'], 'write': ['write', 'idle'],
    'carry': ['carry'], 'phone': ['phone', 'talk'], 'wave': ['wave'], 'down': ['down', 'crawl'], 'death': ['death', 'death_back', 'die_back', 'die_front', 'down'],
    # For people near the camera: the other ways to walk and to wait.
    **{walk: [walk] for walk in ('walk_young', 'walk_woman', 'walk_stout', 'walk_old')},
    # The first and the last step of each walk, for the crowd
    **{ease: [ease] for ease in ('ease', 'ease_young', 'ease_woman', 'ease_stout', 'ease_old')},
    'walk_b': ['walk_b'], 'walk_l': ['walk_l'], 'walk_r': ['walk_r'], 'run_b': ['run_b'], 'run_l': ['run_l'], 'run_r': ['run_r'],
    # What people do in the street and at work, see BCNPCActs.cpp
    **{act: [act] for act in ('count', 'sketch', 'cuffed', 'cuffed_sit', 'sweep', 'read', 'read_sit', 'fan_sit', 'doze_sit', 'play_sit', 'sew_sit', 'wash_board', 'hang_line', 'fix_wheel', 'repair', 'crank', 'stir', 'skip_rope', 'lean_wall', 'unlock', 'wipe', 'eat', 'drink', 'pray', 'talk_2', 'sax', 'dance', 'dig', 'beg_', 'wipe_brow', 'tip_hat', 'nod', 'shrug', 'laugh')},
    'help_up': ['help_up'], 'helped_up': ['helped_up'],
    # Onto a bench; the crowd shows it in four poses that stand still, sit_down_1 to _4
    'sit_down': ['sit_down'], **{'sit_down_%d' % step: ['sit_down_%d' % step] for step in (1, 2, 3, 4)},
    # The gun out of the belt or from the back, and there again
    **{act: [act] for act in ('equip', 'holster', 'equip_long', 'holster_long')},
    # In and out of cars, and a driver pulled out: assets-src/people/cars.py
    **{way + side: [way + side] for way in ('get_in', 'get_out', 'drag_out', 'dragged_out') for side in ('_l', '_r', '_rear_l', '_rear_r')},
    # Robbed (from hands_up and back to it) and arrested
    **{act: [act] for act in ('throw_wallet', 'throw_purse', 'arrest', 'arrested')},
    # Beside the words: 'gestures' in Content/Data/faces.json
    **{move: [move] for move in ('say_open', 'say_left', 'say_both', 'say_down', 'say_near', 'say_away', 'refuse', 'point')},
    # Fear: BCNPCLife.cpp, ChooseFear
    **{act: [act] for act in ('fear_low', 'fear_head', 'fear_start', 'fear_down', 'fear_floor', 'fear_shock', 'fear_hide', 'held',
                               'dive_aside', 'get_up_front', 'get_up_back',
                               'fear_counter', 'sit_up', 'sit_rise', 'sit_drop', 'sit_fear', 'counter_alarm', 'counter_drawer', 'counter_notes', 'counter_bag')},
    # Wagons and horses
    **{act: [act] for act in ('wagon_drive', 'wagon_sit', 'wagon_go', 'wagon_stop', 'hold_horse', 'pet_horse', 'hitch_horse')},
    # Into a car, out of it, and pulled out of it: BCCarClips.h. enter_car is what they have until get_in is there.
    **{clip + side: [clip + side] for clip in ('get_in', 'get_out', 'dragged_out', 'enter_car') for side in ('_l', '_r')},
    **{clip + side: [clip + side] for clip in ('get_in', 'get_out', 'dragged_out') for side in ('_rear_l', '_rear_r')},
    'light_cigarette': ['light_cigarette'], 'smoke': ['smoke'],
    'idle_2': ['idle_2'], 'idle_3': ['idle_3'], 'guard': ['guard'], 'sit_talk': ['sit_talk'],
    'punch': ['melee', 'melee_1', 'punch'], 'hit': ['hit', 'stagger'], 'throw': ['throw'],
}
# EBCCrowdClip, in order, with the play rate. Each is entered VARIANTS times at different moments (BCCrowdVariants).
CROWD = [('idle', 1.0), ('walk', 1.0), ('run', 1.15), ('talk', 1.0), ('look', 1.0), ('sit', 1.0), ('lean_wall', 1.0), ('ease', 1.0), ('sit_down', 1.0)]
VARIANTS = 4
# Play rates of the variants of the walk. BCCrowdSubsystem.cpp has the same numbers (BCCrowdWalks) and gives everybody the speed that goes with one of them.
WALK_RATES = [0.80, 0.87, 0.94, 1.01]
# Pieces that nobody can see on somebody in the street.
SKIP_PIECE = re.compile(r'(teeth|tongue|lash|eyelash|tear)')

# id: (pace, top speed cm/s, share in the city, small towns, countryside, paints)
VEHICLES = {
    'ford_model_t': (0.72, 1500, 3, 6, 7, (0x0d0d0e, 0x111110)),
    'ford_model_a': (0.95, 2200, 7, 6, 5.5, (0x33402f, 0x1c2338, 0x4b3b2b, 0x141414, 0x5d5a4c)),
    'chevrolet_confederate': (0.98, 2300, 4, 2, 1, (0x6e5a3f, 0x2b3f56, 0x3f2520, 0x55604a)),
    'plymouth': (1.0, 2400, 3, 1.5, 1, (0x5a1c22, 0x274034, 0x23304d, 0x6c6858)),
    'ford_v8_sedan': (1.08, 2600, 2, 1, 0.6, (0xa58f66, 0x1b1c1f, 0x26364a, 0x43151a, 0x2f3c30)),
    'packard': (1.05, 2600, 1, 0.2, 0.1, (0x0f1013, 0x1b2338, 0x32120f, 0x2b2f28)),
    'buick_roadster': (1.1, 2700, 1, 0.4, 0.3, (0xcfc19a, 0x6d1d1c, 0x2c4a45, 0xb5a36c)),
    'truck_flatbed': (0.82, 1700, 2, 2, 3, (0x3c4a38, 0x5a2a1c, 0x2f3b4c, 0x6b6552)),
    'truck_mail': (0.85, 1600, 0.6, 0.4, 0.3, (0x2f3a26,)),
    'truck_oil': (0.78, 1600, 0.5, 0.4, 1, (0x8a1c14, 0x1f4a2e)),
    'bus': (0.86, 1700, 0.8, 0.1, 0.4, (0x23456b, 0x6a231c, 0x2d5038)),
    # The 1920s: with the Model T about half of what drives by, as in 1932.
    'ford_tt_truck': (0.62, 1107, 0.4, 2.2, 4.5, (0x15171a, 0x2c3a2e, 0x3a2018, 0x24303a)),
    'dodge_touring': (0.84, 1845, 1.5, 3, 4, (0x23282b, 0x2f3a2c, 0x33251c, 0x3d3a33)),
    'chevrolet_superior': (0.86, 1804, 3, 4, 3, (0x2d4a5a, 0x3d4a35, 0x5a2a22, 0x55504a, 0x1a1b1d)),
    'essex_coach': (0.9, 2050, 4, 3, 1.5, (0x4a5238, 0x26364a, 0x4a2420, 0x4d463c, 0x17181a)),
    'mack_ac': (0.55, 1025, 1.2, 0.4, 0.5, (0x2a3d2c, 0x1f2c3c, 0x5a2018, 0x4b4a3e)),
    'studebaker_commander': (1, 2600, 2.4, 1.4, 0.6, (0x3b1f22, 0x1f2f3c, 0x2c3a2c, 0x4f473a, 0x141517)),
    'cadillac_341': (1.02, 2600, 1.1, 0.25, 0.1, (0x1d3328, 0x121315, 0x2a1518, 0x1c2536, 0x4a4438)),
    'packard_roadster': (1.1, 2600, 0.6, 0.15, 0.1, (0xb7a77c, 0x7d1f1a, 0x25364a, 0x1c1d20, 0x6f7a66)),
}
# Half length, width and height, when the model has not been imported yet.
SIZES = {
    'ford_model_t': (165, 85, 95), 'ford_model_a': (191, 88, 92), 'chevrolet_confederate': (197, 88, 87), 'plymouth': (208, 89, 83), 'ford_v8_sedan': (204, 90, 86),
    'packard': (265, 99, 94), 'buick_roadster': (217, 93, 75), 'truck_flatbed': (260, 94, 99), 'truck_mail': (257, 96, 114), 'truck_oil': (260, 94, 99),
    'bus': (406, 114, 151),
    'ford_tt_truck': (234, 89, 97), 'dodge_touring': (205, 82, 92), 'chevrolet_superior': (192, 82, 91), 'essex_coach': (195, 82, 93),
    'mack_ac': (282, 104, 122), 'studebaker_commander': (215, 82, 92), 'cadillac_341': (246, 86, 92), 'packard_roadster': (234, 86, 77),
}
# Middle of the underside from the origin, for the same case. With art it comes from the model.
BASES = {'bus': (-170, 0, -4), 'truck_mail': (-20, 0, 0)}
WHEELS = ('wheel_fl', 'wheel_fr', 'wheel_rl', 'wheel_rr')


def log(text):
    unreal.log('ai: ' + text)


def warn(text):
    unreal.log_warning('ai: ' + text)


def load(path):
    return LIB.load_asset(path) if LIB.does_asset_exist(path) else None


def prop(target, name, default=None):
    try:
        return target.get_editor_property(name)
    except Exception:  # noqa: BLE001
        return default


def set_props(target, **values):
    """Sets what exists in this engine version and says what does not."""
    for name, value in values.items():
        try:
            target.set_editor_property(name, value)
        except Exception as error:  # noqa: BLE001
            warn('%s: could not set %s (%s)' % (type(target).__name__, name, error))


def create(name, folder, cls, factory=None):
    made = load(folder + '/' + name)
    if made:
        return made
    return TOOLS.create_asset(name, folder, cls, factory)


def data_asset(name, folder, cls):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property('data_asset_class', cls)
    return create(name, folder, cls, factory)


# ---------------------------------------------------------------- people

def nothing_material():
    """Masked away completely. Put on the skin that lies under clothes."""
    material = create('M_Nothing', ROOT, unreal.Material, unreal.MaterialFactoryNew())
    emptying.material(material)
    set_props(material, blend_mode=unreal.BlendMode.BLEND_MASKED, used_with_skeletal_mesh=True)
    zero = MEL.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 0)
    zero.set_editor_property('r', 0.0)
    MEL.connect_material_property(zero, '', unreal.MaterialProperty.MP_OPACITY_MASK)
    compiled.material(material)
    LIB.save_loaded_asset(material)
    return material


def shared_clips():
    """name -> AnimSequence"""
    asset = load(PEOPLE + '/DA_AnimSet')
    clips = {}
    for name, entry in (prop(asset, 'clips') or {}).items() if asset else ():
        sequence = prop(entry, 'animation')
        if isinstance(sequence, unreal.AnimSequence):
            clips[str(name).lower()] = sequence
    return clips


def choose_clips(shared):
    chosen = {}
    for clip, names in CLIPS.items():
        for name in names:
            if name in shared:
                chosen[clip] = shared[name]
                break
    return chosen


def dresses_of(body):
    """[(name, skeletal meshes, hidden slots)], one for each outfit."""
    base = [prop(body, 'body'), prop(body, 'head'), prop(body, 'hair_mesh')]
    base = [mesh for mesh in base if mesh]
    outfits = prop(body, 'outfits') or {}
    if not base:
        return []
    if not outfits:
        return [('plain', base, [])]
    result = []
    for name in sorted(outfits, key=str):
        outfit = outfits[name]
        pieces = [mesh for mesh in (prop(outfit, 'pieces') or []) if mesh]
        result.append((str(name), base + pieces, [str(slot) for slot in (prop(outfit, 'hidden_body_slots') or [])]))
    return result


def bodies_of(look):
    """The body of a look and its variations."""
    found = [load('%s/DA_Body_%s' % (PEOPLE, look))]
    for number in range(2, 40):
        other = load('%s/DA_Body_%s_%d' % (PEOPLE, look, number))
        if other:
            found.append(other)
    return [body for body in found if body]


def ages():
    """id -> years, from catalog.json; empty without it: the game then guesses."""
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'SourceArt', 'characters', 'catalog.json')
    try:
        with open(path, encoding='utf-8') as handle:
            return {row['id']: float(row.get('age') or 0) for row in json.load(handle)['people']}
    except (OSError, ValueError, KeyError):
        return {}


def residents():
    """id -> female, for everybody in catalog.json who is not a preset or a variation of one and has a body. Children are among them: they are
    residents only, never part of the crowd that can be robbed or shot."""
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'SourceArt', 'characters', 'catalog.json')
    try:
        with open(path, encoding='utf-8') as handle:
            people = json.load(handle)['people']
    except (OSError, ValueError, KeyError) as error:
        warn('no list of residents (%s): they wear the looks of their presets' % error)
        return {}
    return {row['id']: row.get('sex') == 'female' for row in people
            if re.sub(r'_\d+$', '', row['id']) not in LOOKS and LIB.does_asset_exist('%s/DA_Body_%s' % (PEOPLE, row['id']))}


def bank_name(mesh):
    folders = mesh.get_path_name().split('/Characters/')[-1].split('/')
    own = re.sub(r'^SK_', '', mesh.get_name())
    return '%s_%s' % (folders[0], own) if len(folders) > 1 and not own.startswith(folders[0]) else own


def forget_banks(looks):
    """Takes away what an earlier run made for meshes that nobody wears any more."""
    used = {str(bank.get_name())[4:] for entry in looks for dress in prop(entry, 'dresses') or [] for bank in prop(dress, 'crowd_anims') or [] if bank}
    old = [path for path in LIB.list_assets(ROOT + '/Crowd', recursive=False, include_folder=False) if re.sub(r'^(ABD|AB)_', '', str(path).rsplit('.', 1)[-1]) not in used] if used and LIB.does_directory_exist(ROOT + '/Crowd') else []
    for path in sorted(old, key=lambda path: '/ABD_' not in str(path)):
        LIB.delete_asset(path)
    if old:
        log('%d old crowd banks taken away' % len(old))


def walks():
    """id -> walk, young woman stout old, made by assets-src/people/walk_kinds.py; empty without it: all walk alike."""
    path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data', 'walks.json')
    try:
        with open(path, encoding='utf-8') as handle:
            return json.load(handle)
    except (OSError, ValueError) as error:
        warn('no list of walks (%s): everybody walks alike' % error)
        return {}


def crowd_bank(mesh, clips, walk='walk'):
    """AnimBank and AnimBankData for one skinned mesh: what lets the graphics card animate hundreds of copies. None when clips are missing."""
    own = {'walk': clips.get(walk) or clips.get('walk'), 'ease': clips.get(walk.replace('walk', 'ease')) or clips.get(walk) or clips.get('walk'),
           # Without the clip they sit at once, as before, and do not stand in the bench.
           'sit_down': clips.get('sit_down') or clips.get('sit')}
    wanted = [(own.get(name) or clips.get(name) or clips.get('idle'), rate) for name, rate in CROWD]
    if not mesh or not clips.get('walk') or any(sequence is None for sequence, _ in wanted):
        return None
    # With the name of the person: every person's mesh may be called the same.
    name = bank_name(mesh)
    folder = ROOT + '/Crowd'
    try:
        bank = create('AB_' + name, folder, unreal.AnimBank)
        entries = []
        for (sequence, rate), (clip, _) in zip(wanted, CROWD):
            length = sequence.get_play_length() if hasattr(sequence, 'get_play_length') else unreal.AnimationLibrary.get_sequence_length(sequence)
            for variant in range(VARIANTS):
                entry = unreal.AnimBankSequence()
                held = clips.get('sit_down_%d' % (variant + 1)) if clip == 'sit_down' else None  # one pose each: how far down they are
                set_props(entry, sequence=held or sequence, looping=True, auto_start=True, position=0.0 if held else float(length * variant / VARIANTS), play_rate=WALK_RATES[variant] if clip in ('walk', 'ease') else rate * (0.97 + 0.02 * variant), bounds_scale=1.2)
                entries.append(entry)
        bank.set_editor_property('asset', mesh)
        bank.set_editor_property('sequences', entries)
        LIB.save_loaded_asset(bank)

        data = create('ABD_' + name, folder, unreal.AnimBankData)
        items = []
        for index in range(len(entries)):
            item = unreal.AnimBankItem()
            item.set_editor_property('bank_asset', bank)
            item.set_editor_property('sequence_index', index)
            items.append(item)
        data.set_editor_property('anim_bank_items', items)
        LIB.save_loaded_asset(data)
        return data
    except Exception as error:  # noqa: BLE001
        warn('no crowd animation for %s (%s)' % (mesh.get_name(), error))
        return None


PLAYABLE = ('clyde', 'bonnie', 'buck', 'blanche', 'dillinger', 'nelson', 'floyd', 'kelly', 'st_clair', 'ma_barker')


def allow_crowd(base):
    """set_material_usage does not last: the log of the game still missed the flag. So the properties themselves, once, then compiled and saved."""
    wanted = [flag for flag in ('used_with_skeletal_mesh', 'used_with_instanced_skinned_mesh', 'used_with_nanite') if prop(base, flag, True) is False]
    if not wanted:
        return
    try:
        for flag in wanted:
            base.set_editor_property(flag, True)
        errors = compiled.material(base)
        if errors:
            warn('%s does not compile for the crowd: %s' % (base.get_name(), '; '.join(str(e) for e in list(errors)[:3])))
        LIB.save_loaded_asset(base, False)
        if any(prop(base, flag, True) is False for flag in wanted):
            warn('%s did not keep %s' % (base.get_name(), ', '.join(wanted)))
    except Exception as error:  # noqa: BLE001
        warn('%s: %s (%s)' % (base.get_name(), ', '.join(wanted), error))


def blend_of(material):
    """The blend mode a material really has: its own, or that of the material it comes from."""
    while isinstance(material, unreal.MaterialInstance):
        own = prop(material, 'base_property_overrides')
        if own and prop(own, 'override_blend_mode', False):
            return prop(own, 'blend_mode')
        material = prop(material, 'parent')
    return prop(material, 'blend_mode') if material else None


def allow_instancing(mesh):
    """The materials of a mesh that is drawn hundreds of times, and Nanite for it where the engine has that."""
    solid = True
    for slot in prop(mesh, 'materials') or []:
        material = prop(slot, 'material_interface')
        base = material.get_base_material() if material else None
        path = base.get_path_name() if base else ''
        # Nanite cannot draw what one can see through: the game stops in LumenSceneCardCapture.cpp.
        if material and blend_of(material) not in (unreal.BlendMode.BLEND_OPAQUE, unreal.BlendMode.BLEND_MASKED):
            solid = False
        # What belongs to a player alone stays as it is, even when somebody else wears it.
        if path.startswith('/Game/') and not any('/Characters/%s/' % who in path for who in PLAYABLE):
            allow_crowd(base)
    nanite = prop(mesh, 'nanite_settings')
    if nanite and prop(nanite, 'enabled', False) != solid:
        set_props(nanite, enabled=solid)
        set_props(mesh, nanite_settings=nanite)
        LIB.save_loaded_asset(mesh)


def build_looks():
    everybody = dict(LOOKS)
    everybody.update({person: (female, 0, 0, 0) for person, female in residents().items()})
    bodies = {look: bodies_of(look) for look in everybody}
    clips = choose_clips(shared_clips())
    if not clips.get('walk'):
        warn('DA_AnimSet has no walk yet: people will stand like chessmen until characters.py has clips')
    banks = {}
    years = ages()
    ways = walks()
    looks, missing = [], []
    for look, (female, city, town, country) in everybody.items():
        own = bodies[look]
        if not own:
            missing.append(look)
            own = next((bodies[other] for other in BORROW.get(look, []) if bodies.get(other)), None) or [load(PEOPLE + ('/DA_Body_bonnie' if female else '/DA_Body_default'))]  # without any body the game shows a grey post
        entry = unreal.BCPersonLook()
        set_props(entry, id=look, female=female, crowd_share=unreal.Vector(city, town, country), mesh_yaw=-90.0)  # the front of a model arrives as +Y
        dresses = []
        for who, pieces, hidden in [(body.get_name().replace('DA_Body_', ''), dress[1], dress[2]) for body in own if body for dress in dresses_of(body)]:
            age, walk = years.get(who, 0.0), ways.get(who, 'walk_woman' if female else 'walk')
            pieces = [mesh for mesh in pieces if not SKIP_PIECE.search(mesh.get_name().lower())]
            dress = unreal.BCPersonDress()
            anims = []
            if city + town + country > 0:
                for mesh in pieces:
                    key = mesh.get_path_name()
                    if key not in banks:
                        if key.split('/Characters/')[-1].split('/')[0] not in PLAYABLE:  # borrowed bodies of players stay as they are
                            allow_instancing(mesh)
                        banks[key] = crowd_bank(mesh, clips, walk)
                    anims.append(banks[key])
            set_props(dress, pieces=pieces, crowd_anims=anims, crowd_clips=len(CROWD), hidden_slots=hidden, age=age, walk=walk)
            dresses.append(dress)
        set_props(entry, dresses=dresses, clips=clips)
        looks.append(entry)
    if missing:
        warn('no body of their own yet: ' + ', '.join(missing))
    log('%d dresses' % sum(len(prop(entry, 'dresses') or []) for entry in looks))
    log('%d looks, %d crowd banks, %d clips' % (len(looks), sum(1 for bank in banks.values() if bank), len(clips)))
    return looks


# ---------------------------------------------------------------- cars

def placed(parts):
    """Part name -> transform relative to the model. Parents come first."""
    result = {}
    for part in parts:
        here = prop(part, 'transform')
        parent = result.get(str(prop(part, 'parent')))
        result[str(prop(part, 'name'))] = here.multiply(parent) if parent else here
    return result


def merged_body(model, asset, parts, where):
    """Everything but the wheels in one mesh. A street of cars then costs one component each instead of twenty."""
    path = '%s/Traffic/SM_Traffic_%s' % (ROOT, model)
    source_time = LIB.get_metadata_tag(asset, 'BCTrafficSource')
    ready = load(path)
    signature = '%s, %d parts, %s' % (asset.get_name(), len(parts), prop(asset, 'notes') or '')
    if ready and source_time == signature:
        return ready
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    meshes = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    spawned, merged = [], None
    try:
        for part in parts:
            name, mesh = str(prop(part, 'name')), prop(part, 'mesh')
            if not mesh or name.startswith('wheel_') or name == 'engine':  # nobody opens the hood of a passing car
                continue
            here = where[name]
            actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, here.translation, here.rotation.rotator())
            actor.set_actor_scale3d(here.scale3d)
            actor.static_mesh_component.set_static_mesh(mesh)
            spawned.append(actor)
        if not spawned:
            return None
        settings = unreal.MeshMergingSettings()
        set_props(settings, merge_physics_data=False, pivot_type=unreal.MeshMergePivotType.WORLD_ORIGIN, bake_vertex_data_to_mesh=False, merge_materials=False)
        options = unreal.MergeStaticMeshActorsOptions()
        set_props(options, base_package_name=path, destroy_source_actors=False, spawn_merged_actor=False, mesh_merging_settings=settings)
        meshes.merge_static_mesh_actors(spawned, options)
        merged = load(path)
        if merged:
            nanite = prop(merged, 'nanite_settings')
            # Glass cannot be Nanite, and then the engine draws those sections in the ordinary way.
            if nanite:
                set_props(nanite, enabled=True)
                set_props(merged, nanite_settings=nanite)
            LIB.save_loaded_asset(merged)
            LIB.set_metadata_tag(asset, 'BCTrafficSource', signature)
            LIB.save_loaded_asset(asset)
    except Exception as error:  # noqa: BLE001
        warn('%s: could not merge the body, its parts are used instead (%s)' % (model, error))
    finally:
        for actor in spawned:
            actors.destroy_actor(actor)
    return merged


def build_vehicles():
    result, missing = [], []
    for model, (pace, top, city, town, country, paints) in VEHICLES.items():
        entry = unreal.BCTrafficModel()
        half = SIZES[model]
        set_props(entry, id=model, pace=pace, top_speed=float(top), share=unreal.Vector(city, town, country), half_size=unreal.Vector(*half), base=unreal.Vector(*BASES.get(model, (0, 0, 0))),
                  paints=[unreal.Color(r=paint >> 16 & 255, g=paint >> 8 & 255, b=paint & 255, a=255) for paint in paints])
        # The lighter car of the game, when somebody has made one (assets-src/vehicles/lods.py).
        asset = load('%s/DA_%s_lite' % (CARS, model)) or load('%s/DA_%s' % (CARS, model))
        parts = list(prop(asset, 'parts') or []) if asset else []
        if not parts:
            missing.append(model)
            result.append(entry)
            continue
        where = placed(parts)
        bounds = prop(asset, 'bounds')
        if bounds and bounds.max.x > bounds.min.x:
            set_props(entry, half_size=(bounds.max - bounds.min) * 0.5,
                      base=unreal.Vector((bounds.max.x + bounds.min.x) * 0.5, 0, bounds.min.z))
        wheels = [where[name].translation for name in WHEELS if name in where]
        wheel = next((prop(part, 'mesh') for part in parts if str(prop(part, 'name')) == WHEELS[0]), None)
        body = merged_body(model, asset, parts, where)
        set_props(entry, body=body, parts=asset, wheel=wheel, wheels=wheels)
        far = [load('%s/DA_%s_far%d' % (CARS, model, level)) for level in (1, 2, 3)]
        if any(far):
            mesh_of = lambda model_asset, name: next((prop(part, 'mesh') for part in prop(model_asset, 'parts') or [] if str(prop(part, 'name')) == name), None) if model_asset else None
            set_props(entry, far_bodies=[mesh_of(one, 'body') for one in far], far_wheels=[mesh_of(one, WHEELS[0]) for one in far])
        if wheel:
            set_props(entry, wheel_radius=float(wheel.get_bounds().box_extent.z))
        for socket in prop(asset, 'sockets') or []:
            if str(prop(socket, 'name')) == 'seat_0':
                base = where.get(str(prop(socket, 'part')))
                here = prop(socket, 'transform')
                set_props(entry, driver_seat=(here.multiply(base) if base else here).translation)
        result.append(entry)
    if missing:
        warn('not imported yet: ' + ', '.join(missing))
    log('%d traffic models, %d with art' % (len(result), len(result) - len(missing)))
    return result


# ---------------------------------------------------------------- all

def build():
    LIB.make_directory(ROOT)
    nothing = nothing_material()
    population = data_asset('DA_Population', ROOT, unreal.BCPopulationAsset)
    looks = build_looks()
    population.set_editor_property('looks', looks)
    population.set_editor_property('vehicles', build_vehicles())
    population.set_editor_property('nothing', nothing)
    LIB.save_loaded_asset(population)
    forget_banks(looks)

    trees = unreal.BCAIAssetBuilder.build_state_trees(ROOT)
    log('State Trees: ' + (', '.join(path.rsplit('/', 1)[-1] for path in trees) or 'none; the same rules run in code'))
    if len(trees) < 6:
        warn('%d of 6 State Trees could not be built, see the log above' % (6 - len(trees)))
