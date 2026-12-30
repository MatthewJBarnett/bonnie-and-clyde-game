"""A test: Clyde as a MetaHuman beside our own Clyde, in the light and through the lens of look.portraits. Facts, terms and plan: docs/unreal/METAHUMAN.md.

In a terminal, nobody has to be there:   python3 Content/Python/bc/metahuman.py probe             what is there, one yes or NO a line; changes nothing
                                         python3 Content/Python/bc/metahuman.py presets           a small portrait of every starting face, to choose the closest
                                         python3 Content/Python/bc/metahuman.py clyde [preset]    makes him without the cloud and photographs both Clydes
                                         python3 Content/Python/bc/metahuman.py cloud             only after the probe said yes to a stored sign-in: textures, rig, assembly, photographs
                                         python3 Content/Python/bc/metahuman.py clean             deletes what the test made

HARD LIMITS. Nobody, person or agent, signs in, creates an account, accepts terms, enters or reads credentials, clicks through a licence, installs from a store or
spends money for this test. If a window asks for any of that: leave it, stop, report it in one line. This script never opens a sign-in by itself: 'cloud' refuses
to start unless the plugin says that a session is already stored. Nothing here goes into Git: the repository is public.

The plugins are switched on for this one start by -EnablePlugins; BonnieClyde.uproject stays as it is. Assets: /Game/Generated/MetaHuman (with a .gitignore of its own).
Pictures and result.txt: Saved/MetaHuman. Our own Clyde is only read; the map is never saved. There is no build() on purpose, so that build_all.py leaves this alone.

Never run in Unreal so far. [doc] = the name stands in Epic's documentation, seen through a search, not on the page itself. [?] = a guess: looked up while running, and a warning if missing."""
import glob
import html
import json
import math
import os
import shutil
import subprocess
import sys
import time

try:
    import unreal
except ImportError:
    unreal = None
if unreal and not hasattr(unreal, 'log'):
    unreal = None  # Python started at the root of the repository takes its folder unreal/ for the module

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
OUT = os.path.join(PROJECT, 'Saved', 'MetaHuman')
RESULT = os.path.join(OUT, 'result.txt')
ROOT = '/Game/Generated/MetaHuman'
DISK = os.path.join(PROJECT, 'Content', 'Generated', 'MetaHuman')
CLYDE = ROOT + '/MH_Clyde'
MAP = '/Game/Generated/Sandbox/L_Sandbox'
# Plugin files that are switched on if they exist. The second one only answers the question about the sign-in. [?] names of the files
PLUGINS = ('MetaHumanCharacter', 'MetaHumanAnimator')
# Minutes for the whole program. After that it is closed from outside, whatever it is waiting for.
LIMITS = {'probe': 20, 'presets': 60, 'clyde': 60, 'cloud': 90}
FLOOR = {'portrait_shade': 15.0, 'portrait_noon': 0.0, 'portrait_window': 15.0}  # pavement, open ground, floor of the shop: bc/sandbox.py

# Clyde at 23: 1.68 m, slight, tired. The measures of assets-src/cast/clyde_shape.py in words that the body tool may know. [?] names of the constraints
HEIGHT = 168.0
BODY = (('height', HEIGHT), ('fat', .12), ('weight', .15), ('muscul', .35), ('waist', .15), ('chest', .25), ('bust', .25), ('shoulder', .30), ('neck', .25))  # a share between least and most, except for the height
ROUGH = 1.08         # drier, weathered skin; Epic allows 0.85 to 1.15 [doc]
CROOKED = .12        # cm: one eye lower, chin to one side
LIPS = ()            # numbers of the landmarks on the lips, once landmarks.json has been looked at: then they get thinner
THIN = .10           # cm
HAIR = ('sidepart', 'side_part', 'parted', 'slick', 'combed', 'sweptback', 'crop', 'short')  # [?] words in the names of wardrobe items


# ================================================================ both sides
def say(text, bad=False):
    text = text.replace(os.path.expanduser('~'), '~')
    if unreal:
        (unreal.log_warning if bad else unreal.log)('metahuman: ' + text)
    else:
        print(('warning: ' if bad else '') + text)
    os.makedirs(OUT, exist_ok=True)
    with open(RESULT, 'a', encoding='utf-8') as f:
        f.write(('warning: ' if bad else '') + text + '\n')


def answer(question, yes, more=''):
    say(('yes  ' if yes else 'NO   ') + question + (': ' + more if more else ''))
    return yes


# ================================================================ terminal: starts Unreal, watches the clock
def engine_root():
    sys.path.insert(0, HERE)
    import look
    program = look.engine()
    return program, program.split(os.sep + 'Engine' + os.sep + 'Binaries')[0] if program else None


def on_disk(root):
    """Reads folder names only. Returns the plugins that may be switched on."""
    plugins = os.path.join(root, 'Engine', 'Plugins')
    found = {os.path.splitext(os.path.basename(p))[0]: os.path.dirname(p) for p in glob.glob(os.path.join(plugins, '**', '*.uplugin'), recursive=True) if 'metahuman' in p.lower()}
    for name in PLUGINS:
        answer(f'plugin {name} is installed with the engine', name in found, '' if name in found else 'there are: ' + (', '.join(sorted(found)) or 'none'))
    home = found.get('MetaHumanCharacter')
    files = 0
    folders = []
    if home:
        for folder, _, names in os.walk(os.path.join(home, 'Content')):
            count = sum(n.endswith(('.uasset', '.uexp', '.ubulk', '.bin')) for n in names)
            if os.sep + 'Optional' in folder and count:  # [?] where the installer puts the optional content
                files += count
                folders.append(os.path.basename(folder))
    answer('MetaHuman Creator Core Data is installed', files > 0, f'{files} files in {", ".join(sorted(set(folders))[:12])}' if files else 'no optional content beside the plugin. Only a person may add it, in the Epic launcher; stop there')
    return [name for name in PLUGINS if name in found]


def ignored():
    """Makes the folder of the test invisible to Git before anything is written into it, and asks Git whether that worked."""
    os.makedirs(DISK, exist_ok=True)
    with open(os.path.join(DISK, '.gitignore'), 'w', encoding='utf-8') as f:
        f.write('# MetaHuman test: never commit, this repository is public. docs/unreal/METAHUMAN.md\n*\n')
    try:
        return subprocess.run(['git', 'check-ignore', '-q', os.path.join(DISK, 'x.uasset')], cwd=PROJECT, timeout=30).returncode == 0
    except (OSError, subprocess.TimeoutExpired):
        return False


def clean():
    if os.path.isdir(DISK) and os.path.normpath(DISK).endswith(os.path.join('Content', 'Generated', 'MetaHuman')):
        shutil.rmtree(DISK)
    say('the assets of the test are deleted; pictures stay in Saved/MetaHuman')


def launch(stage, preset=''):
    os.makedirs(OUT, exist_ok=True)
    with open(RESULT, 'w', encoding='utf-8') as f:
        f.write(f'metahuman.py {stage} {preset}\n'.replace(' \n', '\n'))
    program, root = engine_root()
    if not answer('Unreal Engine 5.8 found', bool(program), '' if program else 'set UE_ROOT to its folder'):
        return 1
    plugins = on_disk(root)
    if 'MetaHumanCharacter' not in plugins:
        say('stopped: without the plugin there is nothing to test. Installing it is for a person')
        return 1
    if stage != 'probe' and not answer('Git ignores the folder of the test', ignored(), DISK):
        say('stopped: nothing is made that could end up in a public repository', True)
        return 1
    log = os.path.join(PROJECT, 'Saved', 'Logs', 'bc_metahuman.log')
    os.makedirs(os.path.dirname(log), exist_ok=True)
    # Epic lists a crash on macOS when a preset is loaded with hardware ray tracing on; hair out of ray tracing is Epic's own way round it [doc].
    command = [program, os.path.join(PROJECT, 'BonnieClyde.uproject'), '-EnablePlugins=' + ','.join(plugins), '-unattended', '-nosplash', '-nosound', '-abslog=' + log, '-dpcvars=r.HairStrands.Raytracing=0',
               '-ini:EditorPerProjectUserSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=False',
               '-ExecCmds=r.HairStrands.Raytracing 0,py import bc.metahuman']
    process = subprocess.Popen(command, env=dict(os.environ, BC_METAHUMAN=stage, BC_METAHUMAN_PRESET=preset), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print(f'Unreal is starting; at most {LIMITS[stage]} minutes. The first time it compiles shaders. Log: Saved/Logs/bc_metahuman.log')
    try:
        process.wait(LIMITS[stage] * 60)
    except subprocess.TimeoutExpired:
        process.kill()  # only the program started here
        process.wait()
        say(f'closed after {LIMITS[stage]} minutes. The last line above says what it was doing; if a window asked for a sign-in or for terms, that is for a person', True)
    with open(RESULT, encoding='utf-8') as f:
        text = f.read()
    if '\nfinished' not in text:
        say('Unreal ended before the script did: see Saved/Logs/bc_metahuman.log', True)
    print('\n--- Saved/MetaHuman/result.txt ---\n' + open(RESULT, encoding='utf-8').read())
    return 0 if '\nfinished' in text and 'finished with a fault' not in text else 1


# ================================================================ inside the editor
class Stop(Exception):
    """Ends the run with one line that a person can read."""


def attempt(what, run, *args):
    try:
        return run(*args)
    except Stop:
        raise
    except Exception as error:  # noqa: BLE001
        say(f'{what}: {str(error).strip().splitlines()[-1] if str(error).strip() else type(error).__name__}', True)
        return None


def call(owner, name, *args):
    """Calls a function that this engine version may not have."""
    function = getattr(owner, name, None)
    if not function:
        say(f'{name} does not exist here', True)
        return None
    return attempt(name, function, *args)


def put(target, **values):
    for name, value in values.items():
        attempt(f'{type(target).__name__}.{name}', target.set_editor_property, name, value)
    return target


def choice(like, *words):
    """The value of an enumeration whose name contains one of the words, so that no name has to be guessed exactly."""
    kind = like if isinstance(like, type) else type(like)
    names = [n for n in dir(kind) if n.isupper()]
    return next((getattr(kind, n) for w in words for n in names if w in n.replace('_', '')), None)


def of_class(*names):
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    for name in names:
        kind = getattr(unreal, name, None)
        if kind:
            return list(attempt('list of ' + name, lambda: registry.get_assets(unreal.ARFilter(class_paths=[kind.static_class().get_class_path_name()], recursive_classes=True))) or [])
    return []


def presets():
    """Epic's finished faces: every MetaHuman character that lies in a plugin and not in the game."""
    rows = [(str(a.asset_name), str(a.package_name)) for a in of_class('MetaHumanCharacter') if not str(a.package_name).startswith('/Game/')]
    return sorted(rows, key=lambda r: ('preset' not in r[1].lower(), r[0]))


def service():
    kind = getattr(unreal, 'MetaHumanCharacterEditorSubsystem', None)  # [doc]
    made = unreal.get_editor_subsystem(kind) if kind else None
    if not made:
        raise Stop('stopped: the MetaHuman Creator plugin did not load, see the log')
    return made


def signed_in():
    """Only asks whether a session is stored. Epic: 'There is NO request sent to check if the token is actually valid' [doc]. Never signs in, never reads a token. None: cannot be told."""
    kind = getattr(unreal, 'MetaHumanIdentity', None)
    if not kind:
        return None
    name = next((n for n in dir(kind) if n.replace('_', '').lower() in ('isloggedintoservice', 'isloggedintoautorigservice')), None)
    if not name:
        return None
    try:
        return bool(getattr(unreal.new_object(kind), name)())
    except Exception:  # noqa: BLE001
        return None


def probe():
    yield 0
    kind = getattr(unreal, 'MetaHumanCharacterEditorSubsystem', None)
    if not answer('the plugin loads and Python sees it', bool(kind)):
        raise Stop('stopped: nothing more can be asked')
    api = service()
    rows = presets()
    answer('starting faces are installed', bool(rows), f'{len(rows)}: ' + ' '.join(n for n, _ in rows) if rows else 'the Core Data is missing or incomplete')
    items = of_class('MetaHumanWardrobeItem')
    answer('hair and clothes of the Creator are installed', bool(items), f'{len(items)} items' if items else '')
    for use, names in (('open a character', 'try_add_object_to_edit remove_object_to_edit is_object_added_for_editing'), ('shape the face', 'get_face_landmarks translate_face_landmarks commit_face_state'),
                       ('shape the body', 'get_body_constraints set_body_constraints commit_body_state'), ('change the skin', 'commit_skin_settings'), ('show him without a rig', 'spawn_meta_human_actor assemble_for_preview'),
                       ('fit him to our own head', 'conform_to_target_meshes get_mesh_data_for_conforming track_face_landmarks_from_image import_from_template'), ('use the cloud', 'request_texture_sources request_auto_rigging get_rigging_state'),
                       ('assemble him', 'can_build_meta_human build_meta_human')):
        missing = [n for n in names.split() if not hasattr(api, n)]
        answer('functions to ' + use, not missing, 'missing: ' + ' '.join(missing) if missing else '')
    say('     all functions: ' + ' '.join(n for n in dir(api) if not n.startswith('_') and not hasattr(unreal.Object, n)))
    for name in sorted(n for n in dir(unreal) if 'MetaHuman' in n and any(w in n for w in ('ConformTarget', 'TargetMeshKey', 'RequestParams', 'BuildParameters', 'RigType', 'SlotSelection', 'PipelineType', 'PipelineQuality'))):
        say(f'     {name}: ' + ' '.join(n for n in dir(getattr(unreal, name)) if not n.startswith('_') and not hasattr(unreal.StructBase, n) and not hasattr(unreal.EnumBase, n)))
    state = signed_in()
    answer('an Epic sign-in is stored in the editor', bool(state), {None: 'cannot be told without asking the cloud, so it counts as no', False: 'the cloud steps wait for a person', True: 'whether it is still valid is not known'}[state])
    answer('our own Clyde is there to compare with', unreal.EditorAssetLibrary.does_asset_exist('/Game/Generated/Characters/DA_Body_clyde'))
    answer('the portrait stage is there', unreal.EditorAssetLibrary.does_asset_exist(MAP), '' if unreal.EditorAssetLibrary.does_asset_exist(MAP) else 'run the step sandbox of build_all.py')


# ---------------------------------------------------------------- Clyde
OPEN = set()


def editable(api, path):
    character = unreal.EditorAssetLibrary.load_asset(path)
    if not character:
        raise Stop('stopped: could not load ' + path)
    known = getattr(api, 'is_object_added_for_editing', None)  # [?]
    if not (known and known(character)) and path not in OPEN and call(api, 'try_add_object_to_edit', character) is False:  # [doc]
        raise Stop('stopped: the Creator does not open ' + path)
    OPEN.add(path)
    return character


def begin(api, preset):
    """A copy of the chosen starting face; Epic's own files are never opened for editing."""
    library = unreal.EditorAssetLibrary
    if library.does_asset_exist(CLYDE) and not preset:
        say('goes on with the MH_Clyde that is there')
        return editable(api, CLYDE)
    rows = presets()
    source = next((p for n, p in rows if n.lower() == preset.lower()), None) if preset else (rows[0][1] if rows else None)
    if not source:
        raise Stop(f'stopped: no starting face {preset or "installed"}')
    if not preset:
        say(f'no starting face was chosen, so the first is taken: {rows[0][0]}. He will not look like Clyde; choose one with "presets"', True)
    if library.does_asset_exist(CLYDE):
        library.delete_asset(CLYDE)
    if not library.duplicate_asset(source, CLYDE):
        raise Stop('stopped: this starting face cannot be copied: ' + source)
    say('starts from ' + source)
    return editable(api, CLYDE)


def shape_body(api, character):
    rows = call(api, 'get_body_constraints', character)  # [doc]; it may want a second argument
    if not rows:
        return
    used = []
    for row in rows:
        name = str(row.get_editor_property('name'))
        low, high = (float(row.get_editor_property(k)) for k in ('min_measurement', 'max_measurement'))
        wanted = next((v for word, v in BODY if word in name.lower()), None)
        if wanted is None or high <= low:
            continue
        value = min(max(wanted if wanted > 1 else low + (high - low) * wanted, low), high)
        put(row, is_active=True, target_measurement=value)
        used.append(f'{name} {value:.1f} ({low:.1f} to {high:.1f})')
    say('body: ' + (', '.join(used) or 'no constraint has a name that is known here: ' + ' '.join(str(r.get_editor_property('name')) for r in rows)), not used)
    if used:
        call(api, 'set_body_constraints', character, rows)
        call(api, 'commit_body_state', character)


def shape_face(api, character):
    """Small and smooth, so that nothing can tear: one eye lower, the chin to one side. The likeness itself comes from the starting face."""
    points = call(api, 'get_face_landmarks', character)  # [doc]
    if not points:
        return
    rows = [(p.x, p.y, p.z) for p in points]
    with open(os.path.join(OUT, 'landmarks.json'), 'w', encoding='utf-8') as f:
        json.dump([[round(v, 3) for v in r] for r in rows], f)
    middle = [(min(r[k] for r in rows) + max(r[k] for r in rows)) / 2 for k in range(3)]
    half = [max((max(r[k] for r in rows) - min(r[k] for r in rows)) / 2, .001) for k in range(3)]

    def lopsided(k):
        """How far the points are from their mirror image: least across the face."""
        return sum(min(sum((q[j] - (2 * middle[k] - p[j] if j == k else p[j])) ** 2 for j in range(3)) for q in rows) for p in rows)
    across = min((0, 1), key=lopsided)
    deltas = []
    for i, r in enumerate(rows):
        side, up = (r[across] - middle[across]) / half[across], (r[2] - middle[2]) / half[2]
        d = [0.0, 0.0, -CROOKED * .5 * side]
        d[across] = CROOKED * max(0.0, -up) ** 2
        if i in LIPS:
            lips = [rows[j][2] for j in LIPS]
            d[2] += THIN * (1 if r[2] < sum(lips) / len(lips) else -1)
        deltas.append(unreal.Vector(*d))
    call(api, 'translate_face_landmarks', character, list(range(len(rows))), deltas)
    call(api, 'commit_face_state', character)
    say(f'face: {len(rows)} landmarks, up to {CROOKED * 10:.1f} mm out of balance; their places are in Saved/MetaHuman/landmarks.json')
    if not LIPS:
        say('thin lips, hollow cheeks and tired eyes are NOT made by this script yet: they come from the starting face only, until the numbers of the landmarks are known')


def shape_skin(api, character):
    settings = attempt('skin', character.get_editor_property, 'skin_settings')  # [?]
    if settings:
        skin = settings.get_editor_property('skin')
        put(skin, roughness=ROUGH)
        put(settings, skin=skin)
        call(api, 'commit_skin_settings', character, settings)  # [doc]; throws high textures away, so it runs before the cloud


def comb(api, character):
    """Hair of the period from the Creator's own wardrobe."""
    rows = [(str(a.asset_name).lower(), str(a.package_name)) for a in of_class('MetaHumanWardrobeItem')]
    rows = [r for r in rows if 'hair' in r[1].lower() and not any(w in r[1].lower() for w in ('beard', 'brow', 'lash', 'mustache', 'moustache', 'peach'))]
    path = next((p for word in HAIR for n, p in sorted(rows) if word in n.replace(' ', '')), None)
    say('hair: ' + (path or 'nothing suitable among ' + ' '.join(n for n, _ in rows[:40])), not path)
    if not path:
        return
    collection = character.get_editor_property('internal_collection')  # from here [doc]
    key = collection.try_add_item_from_wardrobe_item('Hair', unreal.load_asset(path))
    key = key[-1] if isinstance(key, tuple) else key
    selection = unreal.MetaHumanPipelineSlotSelection()
    put(selection, slot_name='Hair', selected_item=key)  # [?] names of the two fields
    collection.get_editor_property('default_instance').try_add_slot_selection(selection)


def make(preset):
    api = service()
    character = begin(api, preset)
    yield 5
    for what, run in (('body', shape_body), ('face', shape_face), ('skin', shape_skin), ('hair', comb)):
        attempt(what, run, api, character)
        yield 5
    call(api, 'assemble_for_preview', character)  # [doc]
    unreal.EditorAssetLibrary.save_loaded_asset(character, False)
    yield 20


# ---------------------------------------------------------------- cloud, only with a session that is already stored
def rigged(api, character):
    state = str(call(api, 'get_rigging_state', character)).upper().replace('_', '')  # [doc]
    return 'RIGGED' in state and 'UNRIGGED' not in state


def ready(api, character):
    result = attempt('can_build_meta_human', api.can_build_meta_human, character)  # [doc]
    return bool(result[0] if isinstance(result, tuple) else result)


def cloud():
    """Epic: the first request of a session starts the sign-in flow if there is no valid one. So: never without a stored session, one request each, no second try."""
    api = service()
    if not answer('an Epic sign-in is stored in the editor', bool(signed_in())):
        raise Stop('stopped: textures and rig need a person who signs in. Everything else can be done with "clyde"')
    if not unreal.EditorAssetLibrary.does_asset_exist(CLYDE):
        raise Stop('stopped: run "clyde" first')
    character = editable(api, CLYDE)
    yield 5
    kind = next((getattr(unreal, n) for n in dir(unreal) if 'MetaHumanCharacterTextureRequest' in n and n.endswith('Params')), None)  # [?]
    textures = put(kind(), blocking=False, report_progress=False) if kind else None
    call(api, 'request_texture_sources', character, *([textures] if textures else []))
    yield 120
    if not rigged(api, character):
        order = unreal.MetaHumanCharacterAutoRiggingRequestParams()  # [doc]
        put(order, blocking=False, report_progress=False, rig_type=unreal.MetaHumanRigType.JOINTS_AND_BLENDSHAPES)
        call(api, 'request_auto_rigging', character, order)
    until = time.time() + 25 * 60
    while time.time() < until and not (rigged(api, character) and ready(api, character)):
        yield 15
    unreal.EditorAssetLibrary.save_loaded_asset(character, False)
    if not answer('the cloud sent rig and textures', rigged(api, character) and ready(api, character)):
        raise Stop('stopped: the cloud did not finish in 25 minutes. A sign-in, terms or a slow service: do not try to get round it, a person decides')
    assemble(api, character)
    yield 20


def assemble(api, character):
    """Needs a rig and high textures (Epic), so only the cloud stage gets here."""
    order = unreal.MetaHumanCharacterEditorBuildParameters()  # [doc]
    best = choice(order.get_editor_property('pipeline_type'), 'CINE')
    if best is not None:
        put(order, pipeline_type=best)
    put(order, absolute_build_path=ROOT + '/Build', common_folder_path=ROOT + '/Common')
    call(api, 'build_meta_human', character, order)
    unreal.EditorAssetLibrary.save_directory(ROOT, only_if_is_dirty=True, recursive=True)
    answer('Clyde is assembled', bool(built()))


def built():
    """The Blueprint that the assembly leaves behind."""
    if not unreal.EditorAssetLibrary.does_directory_exist(ROOT + '/Build'):
        return None
    for path in unreal.EditorAssetLibrary.list_assets(ROOT + '/Build', recursive=True, include_folder=False):
        if '/BP_' in str(path):
            return unreal.EditorAssetLibrary.load_blueprint_class(str(path).split('.')[0])
    return None


# ---------------------------------------------------------------- portraits: the three views of look.portraits, taken in the editor
# The game cannot show him yet: it only accepts ids from cast.json, and his skeleton is not ours. So both Clydes stand on the same map in the editor, in the
# pose in which they were made, with the place, light, lens, distance and exposure of Content/Data/Look/views.json. Compare these pictures only with each other.
def spawn(kind, name, at=(0, 0, 0)):
    actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(kind, unreal.Vector(*at), unreal.Rotator(), transient=True)
    if actor:
        actor.set_actor_label('MetaHumanTest ' + name)
    return actor


def our_clyde(clothes_only=False):
    """Reads DA_Body_clyde and stands him there bareheaded, piece by piece."""
    body = unreal.EditorAssetLibrary.load_asset('/Game/Generated/Characters/DA_Body_clyde')
    if not body:
        return []

    def loaded(value):
        return unreal.SystemLibrary.load_asset_blocking(value) if isinstance(value, unreal.SoftObjectPath) else value
    parts = [('body', loaded(body.get_editor_property('body')))]
    if not clothes_only:
        parts += [(k, loaded(body.get_editor_property(k))) for k in ('head', 'hair_mesh')]
    for outfit in list(body.get_editor_property('outfits').values())[:1]:
        parts += [('clothes', loaded(p)) for p in outfit.get_editor_property('pieces')]
    actors = []
    for name, mesh in parts:
        actor = spawn(unreal.SkeletalMeshActor, 'ours ' + name) if mesh else None
        if actor:
            component = actor.skeletal_mesh_component
            (getattr(component, 'set_skeletal_mesh_asset', None) or component.set_skeletal_mesh)(mesh)
            actors.append(actor)
    return actors


def eyes_of(actors):
    """Point between the eyes and the direction of the face, from the bones: ours are eye_l and eye_r, Epic's FACIAL_L_Eye and FACIAL_R_Eye."""
    for actor in actors:
        for c in actor.get_components_by_class(unreal.SkeletalMeshComponent):
            for left, right in (('FACIAL_L_Eye', 'FACIAL_R_Eye'), ('eye_l', 'eye_r')):
                if c.does_socket_exist(left) and c.does_socket_exist(right):
                    a, b = c.get_socket_location(left), c.get_socket_location(right)
                    mid = unreal.Vector((a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2)
                    # Seen from above with X north and Y east, the face looks a quarter turn to the left of the way from the left eye to the right one.
                    return mid, math.degrees(math.atan2(-(b.x - a.x), b.y - a.y))
    return None, None


def stand(actors, eye, yaw, feet=None):
    """Turns a person to yaw and puts the point between the eyes over the same spot for both; the feet stay on the ground."""
    found, face = eyes_of(actors)
    for actor in actors:
        if found:
            actor.set_actor_rotation(unreal.Rotator(yaw=actor.get_actor_rotation().yaw + yaw - face), False)
        else:
            actor.set_actor_rotation(unreal.Rotator(yaw=yaw - 90), False)  # both kinds of model are made looking along +Y
    found, _ = eyes_of(actors)
    for actor in actors:
        at = actor.get_actor_location()
        actor.set_actor_location(unreal.Vector(at.x + (eye.x - found.x if found else eye.x - at.x), at.y + (eye.y - found.y if found else eye.y - at.y), feet), False, False)
    return eyes_of(actors)[0]


def views():
    with open(os.path.join(PROJECT, 'Content', 'Data', 'Look', 'views.json'), encoding='utf-8') as f:
        return [v for v in json.load(f)['views'] if v['id'].startswith('portrait_')]


def picture(view, actors, name, sun, was, width=2560, height=1440, settle=None):
    """One photograph. actors: the person; everybody else has to be hidden before."""
    x, y = view['testStand']
    way = unreal.Rotator(yaw=view['faceYaw'])
    ahead = way.get_forward_vector()
    if sun:
        sun.set_actor_rotation(unreal.Rotator(pitch=-view['sun'][0], yaw=view['sun'][1] + 180) if 'sun' in view else was, False)
    # Eyes 9 cm in front of the middle of the body, as with our Clyde; the lens 160 cm from that middle, level with the eyes.
    target = stand(actors, unreal.Vector(x + ahead.x * 9, y + ahead.y * 9, 0), view['faceYaw'], FLOOR.get(view['id'], 0.0))
    if not target:
        target = unreal.Vector(x, y, FLOOR.get(view['id'], 0.0) + 157)
        say(name + ': no eye bones were found, the aim is a guess', True)
    reach = view['from'][0]
    lens = unreal.Vector(x + ahead.x * reach, y + ahead.y * reach, target.z + 2)
    camera = spawn(unreal.CameraActor, 'camera', (lens.x, lens.y, lens.z))
    camera.set_actor_rotation(unreal.MathLibrary.find_look_at_rotation(lens, unreal.Vector(x, y, target.z - 2)), False)
    glass = camera.camera_component
    put(glass, field_of_view=view['fov'], constrain_aspect_ratio=False)
    film = glass.get_editor_property('post_process_settings')
    wanted = dict(depth_of_field_fstop=view['fstop'], depth_of_field_focal_distance=reach - 9.0)
    if 'ev' in view:
        wanted.update(auto_exposure_min_brightness=view['ev'], auto_exposure_max_brightness=view['ev'], auto_exposure_bias=0.0)
    for key, value in wanted.items():
        put(film, **{'override_' + key: True, key: value})
    put(glass, post_process_settings=film)
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    attempt('pilot', editor.pilot_level_actor, camera)
    attempt('game view', editor.editor_set_game_view, True)
    yield settle or view.get('settle', 10)
    path = os.path.join(OUT, name + '.png')
    if os.path.exists(path):
        os.remove(path)
    unreal.AutomationLibrary.take_high_res_screenshot(width, height, path, camera)
    for _ in range(60):
        yield 1
        if os.path.exists(path) and os.path.getsize(path):
            break
    else:
        say(f'no picture {name}.png', True)
    attempt('pilot', editor.eject_pilot_level_actor)
    camera.destroy_actor()


def stage():
    if not unreal.EditorAssetLibrary.does_asset_exist(MAP) or not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP):
        raise Stop('stopped: no portrait stage; run the step sandbox of build_all.py')
    everything = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
    sun = next((a for a in everything if isinstance(a, unreal.DirectionalLight) and 'BCTestLight' in [str(t) for t in a.get_editor_property('tags')]), None)
    if not sun:
        say('the map has no sun of its own (built with weather?): the light will differ from look.portraits', True)
    return sun, sun.get_actor_rotation() if sun else None


def show(actors, visible):
    for actor in actors:
        actor.set_is_temporarily_hidden_in_editor(not visible)


def spawn_metahuman(api, character):
    """The assembled one, or the Creator's own preview, which works without a rig and with the small textures."""
    blueprint = built()
    actor = spawn(blueprint, 'assembled') if blueprint else call(api, 'spawn_meta_human_actor', character, True)  # [doc]
    say('photographed: ' + ('the assembled Clyde' if blueprint else 'the PREVIEW of Clyde, no rig, textures of 512 and 1K. Assembled he would have more detail in the skin'), not blueprint)
    return actor


def photos():
    api = service()
    character = editable(api, CLYDE)
    sun, was = stage()
    yield 20
    ours = attempt('our Clyde', our_clyde) or []
    answer('our own Clyde stands on the stage', bool(ours))
    actor = spawn_metahuman(api, character)
    if not actor:
        raise Stop('stopped: the Creator gives no actor to photograph')
    yield 30
    for view in views():
        for who, people, others in (('ours', ours, [actor]), ('metahuman', [actor], ours)):
            if people:
                show(others, False)
                show(people, True)
                yield from picture(view, people, f"{view['id']}_{who}", sun, was)
    # One more, rough: his face over our suit. Epic's body is hidden and our clothes are lifted until the eyes would be at the same height.
    clothes = (attempt('our suit', our_clyde, True) or []) if ours else []
    if clothes:
        first = views()[0]
        show(ours, True)
        spot = unreal.Vector(first['testStand'][0], first['testStand'][1], 0)
        mine, his = stand(ours, spot, first['faceYaw'], 0.0), stand([actor], spot, first['faceYaw'], 0.0)
        show(ours, False)
        for c in actor.get_components_by_class(unreal.SkeletalMeshComponent):
            if 'body' in c.get_name().lower():
                c.set_visibility(False, False)
        if mine and his:
            at = ours[0].get_actor_location()
            for model in clothes:
                model.set_actor_rotation(ours[0].get_actor_rotation(), False)
                model.set_actor_location(unreal.Vector(at.x, at.y, at.z + his.z - mine.z), False, False)
                model.attach_to_actor(actor, '', unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
            yield from picture(first, [actor], first['id'] + '_metahuman_in_our_suit', sun, was)
    page('portraits', [(v['id'], [f"{v['id']}_ours", f"{v['id']}_metahuman"]) for v in views()] + [('our suit, rough', ['portrait_shade_metahuman_in_our_suit'])])


def sheet():
    """Every starting face in open shade, small. Copies, one at a time, deleted again."""
    api = service()
    rows = presets()[:60]
    if not rows:
        raise Stop('stopped: no starting faces, so the Core Data is missing')
    sun, was = stage()
    yield 20
    view, done = views()[0], []
    for name, source in rows:
        copy = f'{ROOT}/Try/{name}'
        try:
            unreal.EditorAssetLibrary.duplicate_asset(source, copy)
            character = editable(api, copy)
            yield 3
            actor = call(api, 'spawn_meta_human_actor', character, True)
            if actor:
                yield from picture(view, [actor], 'preset_' + name, sun, was, 960, 540, 8)
                actor.destroy_actor()
                done.append('preset_' + name)
            call(api, 'remove_object_to_edit', character)
        except Exception as error:  # noqa: BLE001
            say(f'{name}: {error}', True)
        attempt('delete', unreal.EditorAssetLibrary.delete_asset, copy)
        yield 1
    page('presets', [('', done[i:i + 4]) for i in range(0, len(done), 4)])
    say(f'{len(done)} starting faces photographed')


def page(name, rows):
    out = ['<!doctype html><meta charset="utf-8"><title>', name, '</title><style>body{background:#161513;color:#ddd4c0;font:15px Georgia,serif}td{padding:4px}img{width:100%}</style><table>']
    for title, shots in rows:
        out.append(f'<tr><td>{html.escape(title)}</td>' + ''.join(f'<td><img src="{html.escape(s)}.png" alt="">{html.escape(s)}</td>' for s in shots) + '</tr>')
    with open(os.path.join(OUT, name + '.html'), 'w', encoding='utf-8') as f:
        f.write(''.join(out) + '</table>')
    say(f'look at Saved/MetaHuman/{name}.html')


# ---------------------------------------------------------------- the clock
def plan(stage_name, preset):
    """name, minutes, steps. A step yields the seconds it wants to wait."""
    if stage_name == 'probe':
        return [('probe', 5, probe())]
    if stage_name == 'presets':
        return [('starting faces', 50, sheet())]
    if stage_name == 'clyde':
        return [('making Clyde', 20, make(preset)), ('portraits', 30, photos())]
    if stage_name == 'cloud':
        return [('cloud and assembly', 45, cloud()), ('portraits', 30, photos())]
    raise Stop('unknown stage ' + stage_name)


def run(stage_name, preset=''):
    """Works in small steps between the frames of the editor, because pictures and textures need frames. A single call into Epic's code cannot be cut short from
    here; the terminal side closes the program then."""
    work = {'next': time.time() + 30, 'steps': None, 'busy': False}  # the editor finishes loading first

    def end(text):
        unreal.unregister_slate_post_tick_callback(work['handle'])
        say(text)
        unreal.SystemLibrary.quit_editor()

    def tick(_):
        if work['busy'] or time.time() < work['next']:
            return
        work['busy'] = True
        try:
            if work['steps'] is None:
                work['steps'] = plan(stage_name, preset)
                work['until'] = None
            if not work['steps']:
                return end('finished')
            name, minutes, steps = work['steps'][0]
            if work['until'] is None:
                say('-- ' + name)
                work['until'] = time.time() + minutes * 60
            if time.time() > work['until']:
                say(f'{name}: given up after {minutes} minutes', True)
                steps.close() if hasattr(steps, 'close') else None
                work['steps'].pop(0)
                work['until'] = None
                return None
            try:
                work['next'] = time.time() + (next(steps) or 0)
            except StopIteration:
                work['steps'].pop(0)
                work['until'] = None
        except Stop as reason:
            say(str(reason))
            end('finished early')
        except Exception as error:  # noqa: BLE001
            say(f'{type(error).__name__}: {error}', True)
            if work['steps']:
                work['steps'].pop(0)
                work['until'] = None
            else:
                end('finished with a fault')
        finally:
            work['busy'] = False
        return None

    work['handle'] = unreal.register_slate_post_tick_callback(tick)


if unreal and os.environ.get('BC_METAHUMAN') in LIMITS:
    run(os.environ.pop('BC_METAHUMAN'), os.environ.pop('BC_METAHUMAN_PRESET', ''))
elif __name__ == '__main__' and not unreal:
    words = sys.argv[1:]
    if words[:1] == ['clean']:
        clean()
    elif words and words[0] in LIMITS:
        sys.exit(launch(words[0], words[1] if len(words) > 1 else ''))
    else:
        print(__doc__)
