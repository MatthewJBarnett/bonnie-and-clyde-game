"""Things that only missions use, their look asset, and the empty map in which every mission is played by itself.

In the editor: build(). Outside of it, python3 Content/Python/bc/missions.py checks missions.json and encounters.json the way the game reads them:
unknown fields, unknown places, people nobody makes, jumps to nowhere, paths that never end."""
import json
import os
import re
import sys

try:
    import unreal
except ImportError:
    unreal = None

ROOT = '/Game/Generated/Missions'
TEST_MAP = ROOT + '/L_MissionTest'

# ================================================================ the data
# The names of all fields stand in one place only, the reader of the game. A new one is known here as soon as the game reads it.
READER = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'Source', 'BCMissions', 'Private', 'BCMissionDef.cpp')
# In the data on purpose, and not read by the game: for people, for the browser version and for the checks in tools/.
UNREAD = dict(setup='freezeTime')


def read_fields(path=READER):
    """What BCMissionDef.cpp asks for: 'stage', 'spawn' and so on -> names. Empty where the source is not at hand: then no field counts as unknown."""
    try:
        with open(path, encoding='utf-8') as f:
            text = f.read()
    except OSError:
        return {}

    def function(name):
        """Every function of that name, each up to the bracket at its own depth."""
        return '\n'.join(m.group(0) for m in re.finditer(r'^\t[^\s/][^\n;]*\b' + name + r'\([^\n;]*\)\n\t\{.*?^\t\}', text, re.M | re.S))

    def names(body, reader):
        return set(re.findall(r'\b' + reader + r'\.\w+\(TEXT\("(\w+)"\)', body)) | set(re.findall(r'\b' + reader + r', TEXT\("(\w+)"\)', body))

    def inside(body, field):
        """The fields of the object or the list that stands in this field."""
        m = re.search(r'^(\t+)[^\n]*\b\w+\.(?:Child|Array)\(TEXT\("' + field + r'"\)\)[^\n]*\n(?:\1if [^\n]*\n)?\1\{\n(.*?)^\1\}', body, re.M | re.S)
        reader = m and re.search(r'\bFReader (\w+)\(', m.group(2))
        if not reader:
            raise RuntimeError(f'BCMissionDef.cpp reads "{field}" in another way than bc/missions.py understands: mend read_fields()')
        return names(m.group(2), reader.group(1))
    stage, mission, effects, fails = function('ReadStage'), function('ReadMission'), function('ReadEffects'), function('ReadFails')
    out = dict(place=names(function('ReadPlace'), 'Reader'), effects=names(effects, 'Reader'), spawn=names(function('ReadSpawns'), 'Reader'), fail=names(fails, 'Fail'),
               stage=names(stage, 'Reader') | names(fails, 'Reader'), mission=names(mission, 'Reader') | names(function('ReadMedals'), 'Reader'))
    # Two fields of the same kind, read in one loop
    for some in re.findall(r'Field : \{([^}]*)\}\)\s*\{\s*for \([^\n]*Reader\.Array\(Field\)', stage):
        out['stage'] |= set(re.findall(r'"(\w+)"', some))
    out['unlock'] = inside(effects, 'unlock')
    out['distance'] = inside(fails, 'distance')
    for field in ('friends', 'steps', 'noise', 'if', 'train', 'shots', 'cam', 'place', 'options', 'waves'):
        out['of ' + field] = inside(stage, field)
    for field in ('giver', 'requires', 'setup', 'where', 'crew'):
        out[field] = inside(mission, field)
    out['medals'] = inside(function('ReadMedals'), 'medals')
    for kind, more in UNREAD.items():
        out[kind] |= set(more.split())
    small = [kind for kind, found in out.items() if not found]
    if small:
        raise RuntimeError('BCMissionDef.cpp reads nothing for ' + ', '.join(small) + ': mend read_fields() in bc/missions.py')
    return out


FIELDS = read_fields()
TYPES = ('goto cutscene dialogue choice enter steal deliver collect eliminate defend escape lose chase follow escort destroy rob race minigame survive wait interact photograph sneak '
         'hold_up rescue buy plant switch label jump ending').split()
# opts of a minigame: what UBCMinigameServiceComponent::ReadOptions and the runner understand
OPTIONS = ('difficulty time timeLimit stake hands rounds edge count tempo laps label title weapon target scramble song theme targets species mode subject text lines opponent opponents at location vehicle '
           'brawl words').split()
GAMES = 'safecrack lockpick hotwire poker dice arm_wrestle race shooting_gallery fishing photo sax poem'.split()
CLIPS = 'die_back die_front sleep sit dance crawl run walk cower talk wave point hands_up work write idle'.split()


houses = set()  # ids in buildings.json: the game finds a house by its own id as well as by its place on the map (UBCBuildingSubsystem::FindBuilding)


def check_mission(m, locations, cast, ids, encounter, known=None):
    """The same rules as FBCMissionDef::Check and the parser in BCMissionDef.cpp."""
    bad = []
    who = m.get('id', '?')
    say = lambda i, text: bad.append(f'{who}[{i}]: {text}')

    def fields(i, what, o, kind):
        names = FIELDS.get(kind) if isinstance(kind, str) else kind
        for k in o if names else ():
            if k not in names:
                say(i, f'unknown field "{k}" in {what}')

    companions = (m.get('setup') or {}).get('companions') or []
    made = set()
    stages = m.get('stages') or []
    for group in [m.get('spawn')] + [s.get('spawn') for s in stages] + [w.get('spawn') for s in stages for w in s.get('waves') or []]:
        for s in group or []:
            made.add(s.get('key'))
            made.update(f"{s.get('key')}_{n}" for n in range(s.get('count') or 0))
    is_key = lambda k: k is None or k in made or k in cast or k in companions or k in ('player', 'partner') or str(k).startswith('giver_')   # giver_<job>: whoever waits there already

    def place(i, at):
        if at is None:
            return
        if isinstance(at, str):
            if at not in locations:
                say(i, 'unknown location ' + at)
            return
        fields(i, 'a place', at, 'place')
        ref = at.get('ref')
        if ref is not None and (not isinstance(ref, list) or len(ref) != 4 or ref[0] not in ('front', 'in', 'back', 'way') or ref[1] not in locations and (ref[0] == 'way' or ref[1] not in houses) or (ref[0] == 'way' and ref[2] not in locations)):
            say(i, f'bad ref {ref}')
        if 'loc' in at and at['loc'] not in locations:
            say(i, 'unknown location ' + at['loc'])
        if 'spawn' in at and not is_key(at['spawn']):
            say(i, 'nothing makes the actor ' + at['spawn'])
        if not ({'loc', 'spawn'} & set(at) or {'x', 'z'} <= set(at)) and not encounter:
            say(i, 'only encounters may leave a place out')

    def effects(i, e):
        if e:
            fields(i, 'effects', e, 'effects')
            fields(i, 'unlock', e.get('unlock') or {}, 'unlock')

    def spawns(i, group):
        for s in group or []:
            fields(i, 'spawn ' + str(s.get('key')), s, 'spawn')
            if s.get('at') is None and not encounter:
                say(i, f"{s.get('key')} has no place")
            place(i, s.get('at'))
            if not is_key(s.get('driver')):
                say(i, 'nothing makes the driver ' + s['driver'])

    fields('', 'the mission', m, 'mission')
    for need in (m.get('requires') or {}).get('missions') or []:
        if need not in ids:
            say('', 'requires a mission that does not exist: ' + need)
    fields('', 'giver', m.get('giver') or {}, 'giver')
    place('', (m.get('giver') or {}).get('location'))
    fields('', 'setup', m.get('setup') or {}, 'setup')
    place('', (m.get('setup') or {}).get('teleport'))
    for held in (m.get('setup') or {}).get('holds') or []:
        place('', held)
    fields('', 'requires', m.get('requires') or {}, 'requires')
    fields('', 'where', m.get('where') or {}, 'where')
    fields('', 'crew', m.get('crew') or {}, 'crew')
    for medal in m.get('medals') or []:
        fields('', 'a medal', medal, 'medals')
    effects('', m.get('rewards'))
    spawns('', m.get('spawn'))

    labels = {s.get('name'): i for i, s in enumerate(stages) if s.get('type') == 'label'}
    follow = []
    for i, s in enumerate(stages):
        kind = s.get('type')
        if kind not in TYPES:
            say(i, f'unknown stage type {kind}')
        fields(i, kind, s, 'stage')
        for k in ('at', 'deliver', 'teleport'):
            place(i, s.get(k))
        for k, at in (s.get('move') or {}).items():
            place(i, at)
            if not is_key(k):
                say(i, 'nothing makes the actor ' + k)
        for k, how in (s.get('doors') or {}).items():
            if k.partition('/')[0] not in locations or not k.partition('/')[2] or how not in ('open', 'shut', 'locked', 'unlocked'):
                say(i, f'doors: {k} {how}')
        if s.get('cuts') and s['cuts'] not in locations:
            say(i, 'unknown location ' + s['cuts'])
        if not is_key(s.get('across')):
            say(i, 'nothing makes the actor ' + s['across'])
        for p in (s.get('path') or []) + (s.get('checkpoints') or []):
            place(i, p)
        spawns(i, s.get('spawn'))
        effects(i, s.get('onDone'))
        effects(i, s.get('onFail'))
        for w in s.get('waves') or []:
            fields(i, 'wave', w, 'of waves')
            spawns(i, w.get('spawn'))
        for f in s.get('failIf') or []:
            fields(i, 'failIf', f, 'fail')
            for k in (f.get('dead'), (f.get('distance') or {}).get('key')):
                if not is_key(k):
                    say(i, 'nothing makes the actor ' + k)
        for k in (s.get('keys') or []) + (s.get('detectors') or []) + [s.get('key'), s.get('ped')]:
            if not is_key(k):
                say(i, 'nothing makes the actor ' + k)
        for k in ('noise', 'train', 'if'):
            if isinstance(s.get(k), dict):
                fields(i, k, s[k], 'of ' + k)
        for friend in s.get('friends') or []:
            fields(i, 'a second task', friend, 'of friends')
            effects(i, friend.get('onDone'))
            if not friend.get('steps'):
                say(i, 'a second task needs a place')
            for part in friend.get('steps') or []:
                fields(i, 'a step of a second task', part, 'of steps')
                place(i, part.get('at'))
        for shot in s.get('shots') or []:
            fields(i, 'shot', shot, 'of shots')
            fields(i, 'cam', shot.get('cam') or {}, 'of cam')
            place(i, (shot.get('cam') or {}).get('at'))
            place(i, (shot.get('cam') or {}).get('look'))
        if kind == 'minigame':
            opts = s.get('opts') or {}
            fields(i, 'opts', opts, OPTIONS)
            if s.get('game') not in GAMES:
                say(i, f"no minigame {s.get('game')}")
            for what, name in (('song', opts.get('song')), ('poem', opts.get('theme') and 'poem_' + opts['theme'])):
                if known and name and name not in known['games']:
                    say(i, f'no {what} called {name}: something else would be played')
            if opts.get('species') and known and opts['species'] not in known['games']:
                say(i, 'no fish called ' + opts['species'])
        for item in [s.get('item') if kind == 'buy' else None] + [q.get('item') for q in s.get('spawn') or []]:
            if known and item and item not in known['items']:
                say(i, 'no item called ' + item)
        for mark in s.get('place') or []:
            if mark.get('clip') and mark['clip'] not in CLIPS:
                say(i, 'no movement called ' + mark['clip'])
            fields(i, 'place', mark, 'of place')
            place(i, mark.get('at'))
            place(i, mark.get('face'))
            if not is_key(mark.get('key')):
                say(i, 'nothing makes the actor ' + mark['key'])

        go = set()

        def jump(label):
            if label in labels:
                go.add(labels[label])
            else:
                say(i, f'no label {label}')
                go.add(i + 1)
        if kind == 'jump':
            jump(s.get('to'))
            if s.get('if'):
                go.add(i + 1)
        elif kind == 'choice':
            for o in s.get('options') or []:
                fields(i, 'option', o, 'of options')
                effects(i, o.get('effects'))
                jump(o['goto']) if o.get('goto') else go.add(i + 1)
            go = go or {i + 1}
        else:
            go.add(i + 1)
        # Losing can be a turn in the story.
        if s.get('failGoto'):
            jump(s['failGoto'])
        elif 'onFail' in s:
            go.add(i + 1)
        follow.append(go)
    if not stages:
        say('', 'no stages')
        return bad

    end = len(stages)
    reached, todo = set(), [0]
    while todo:
        i = todo.pop()
        if i not in reached:
            reached.add(i)
            todo += list(follow[i]) if i < end else []
    finishes, grew = {end}, True
    while grew:
        more = {i for i in range(end) if i not in finishes and follow[i] & finishes}
        finishes |= more
        grew = bool(more)
    for i, s in enumerate(stages):
        if i in reached and i not in finishes:
            say(i, 'the mission can never end from here')
        if i not in reached and s.get('type') not in ('label', 'jump'):
            say(i, 'no path leads to this stage')
    return bad


def check_data(folder):
    def read(name):
        path = os.path.join(folder, name + '.json')
        return json.load(open(path, encoding='utf-8')) if os.path.exists(path) else []
    locations = {l['id'] for l in read('locations')}
    built = read('buildings')
    houses.update(b['id'] for b in (built if isinstance(built, list) else built['buildings']))
    cast = {c['id'] for c in read('cast')}
    missions, encounters = read('missions'), read('encounters')
    ids = {m.get('id') for m in missions}
    known = dict(games={g['id'] for g in read('minigames')}, items={i['id'] for i in read('items')})
    if not known['items'] or not known['games']:
        known = None
    bad = [t for m in missions for t in check_mission(m, locations, cast, ids, False, known)]
    bad += [t for m in encounters for t in check_mission(m, locations, cast, ids, True, known)]
    return len(missions), len(encounters), bad


# ================================================================ meshes
# Tint, roughness, metal, physical surface
SURFACES = dict(
    wood=((.30, .20, .12), .8, 0, 'Wood'), old_wood=((.36, .33, .29), .92, 0, 'Wood'), iron=((.10, .095, .09), .6, 1, 'Metal'), zinc=((.42, .43, .43), .5, 1, 'Metal'),
    rust=((.26, .12, .06), .9, 0, 'Metal'), brass=((.55, .38, .14), .35, 1, 'Metal'), glass=((.55, .6, .55), .12, 0, 'Glass'), burlap=((.42, .32, .19), .95, 0, 'Cloth'),
    cloth=((.20, .22, .27), .95, 0, 'Cloth'), straw=((.58, .45, .19), .95, 0, 'Hay'), paper=((.78, .72, .58), .85, 0, 'Paper'), ink=((.05, .045, .04), .8, 0, 'Paper'),
    leather=((.20, .105, .05), .55, 0, 'Leather'), sand=((.55, .41, .26), .98, 0, 'Sand'), ash=((.13, .12, .11), .98, 0, 'Dirt'), hide=((.27, .16, .09), .9, 0, 'Flesh'),
    ivory=((.72, .67, .55), .3, 0, 'Plaster'), black=((.02, .02, .02), .25, 0, 'Metal'))

# (shape, size x y z in cm, centre x y z, rotation roll pitch yaw, surface). Cylinder: diameter, -, height. X is the front.
B, C, S = 'box', 'cylinder', 'sphere'
THINGS = {
    'telephone_booth': [(B, (86, 86, 6), (0, 0, 3), None, 'wood'), (B, (86, 86, 10), (0, 0, 225), None, 'wood'), (B, (4, 84, 214), (-41, 0, 113), None, 'wood'),
                        (B, (80, 4, 90), (0, -41, 51), None, 'wood'), (B, (80, 4, 90), (0, 41, 51), None, 'wood'), (B, (76, 1, 118), (0, -41, 157), None, 'glass'), (B, (76, 1, 118), (0, 41, 157), None, 'glass'),
                        *[(B, (6, 6, 214), (x, y, 113), None, 'wood') for x in (-40, 40) for y in (-40, 40)],
                        (B, (14, 22, 46), (-32, 0, 140), None, 'black'), (C, (7, 0, 14), (-22, 0, 150), (0, 90, 0), 'black'), (C, (5, 0, 18), (-28, -16, 138), None, 'black'), (B, (20, 44, 3), (-30, 0, 102), None, 'wood')],
    'sandbags': [(S, (62, 38, 20), (0, (i - (2 - r / 2)) * 52, 10 + r * 17), (0, 0, 86 + 9 * ((i * 7 + r * 3) % 3)), 'burlap') for r in range(4) for i in range(5 - r)],
    'haystack': [(S, (330, 330, 210), (0, 0, 85), None, 'straw'), (S, (220, 230, 190), (10, 5, 150), (4, 3, 20), 'straw'), (S, (90, 80, 90), (0, 0, 238), None, 'straw')],
    'fence_post': [(C, (13, 0, 165), (0, 0, 72), (2, 3, 0), 'old_wood')],
    'fence': [*[(C, (12, 0, 150), (0, y, 65), (y / 200, 2, 0), 'old_wood') for y in (-240, 0, 240)], *[(C, (1, 0, 500), (6, 0, z), (90, 0, 0), 'rust') for z in (45, 80, 115)]],
    'cattle_pen': [*[(C, (15, 0, 175), (x, y, 75), None, 'old_wood') for x in (-300, 0, 300) for y in (-300, 300)], *[(C, (15, 0, 175), (x, 0, 75), None, 'old_wood') for x in (-300, 300)],
                   *[(B, (600, 4, 16), (0, y, z), None, 'old_wood') for y in (-292, 292) for z in (40, 80, 120)], *[(B, (4, 590, 16), (x, 0, z), None, 'old_wood') for x in (-292,) for z in (40, 80, 120)]],
    'sack': [(S, (46, 40, 66), (0, 0, 31), (3, 4, 0), 'burlap'), (C, (11, 0, 12), (2, 0, 68), (6, 8, 0), 'burlap')],
    'water_trough': [(B, (60, 190, 6), (0, 0, 14), None, 'zinc'), (B, (4, 190, 42), (-30, 0, 34), (0, -8, 0), 'zinc'), (B, (4, 190, 42), (30, 0, 34), (0, 8, 0), 'zinc'), (B, (62, 4, 42), (0, -95, 34), None, 'zinc'),
                     (B, (62, 4, 42), (0, 95, 34), None, 'zinc'), (B, (56, 184, 1), (0, 0, 46), None, 'glass'), (B, (66, 10, 12), (0, -70, 6), None, 'old_wood'), (B, (66, 10, 12), (0, 70, 6), None, 'old_wood')],
    'cattle_carcass': [(S, (74, 170, 58), (0, 0, 24), (0, 0, 4), 'hide'), (S, (30, 58, 26), (24, 104, 14), (0, 0, 24), 'hide'), *[(C, (9, 0, 82), (54, y, 9), (0, 90, a), 'hide') for y, a in ((-60, 12), (-42, -8), (46, 6), (62, -14))],
                       *[(C, (3, 0, 44), (18, y, 50), (18, 50, 0), 'ivory') for y in (-20, -8, 4, 16)], (C, (4, 0, 26), (16, 128, 28), (30, 0, 0), 'ivory')],
    'sand_drift': [(S, (420, 760, 130), (0, 0, 0), (0, 0, 8), 'sand'), (S, (300, 420, 90), (130, 260, 0), (0, 0, 24), 'sand'), (S, (260, 380, 70), (90, -290, 0), (0, 0, -16), 'sand')],
    'paw_prints': [(S, (11, 11, 1.4), (i * 62, (-1) ** i * 11, .2), None, 'ash') for i in range(6)] + [(S, (4, 4, 1.2), (i * 62 + 8, (-1) ** i * 11 + t, .2), None, 'ash') for i in range(6) for t in (-5, 0, 5)],
    'lion_cage': [(B, (200, 340, 14), (0, 0, 72), None, 'wood'), (B, (206, 346, 12), (0, 0, 246), None, 'wood'), *[(C, (3, 0, 162), (x, y, 160), None, 'iron') for x in (-98, 98) for y in range(-165, 166, 22)],
                  *[(C, (3, 0, 162), (x, y, 160), None, 'iron') for y in (-168, 168) for x in range(-80, 81, 22)], *[(C, (64, 0, 9), (x, y, 32), (90, 0, 90), 'iron') for x in (-92, 92) for y in (-120, 120)],
                  (S, (110, 150, 18), (20, 40, 84), None, 'straw')],
    'pump_organ': [(B, (52, 128, 84), (0, 0, 42), None, 'wood'), (B, (28, 128, 66), (-12, 0, 118), None, 'wood'), (B, (22, 112, 3), (26, 0, 78), None, 'ivory'), *[(B, (12, 1.6, 2.6), (22, y, 80), None, 'ink') for y in range(-50, 51, 7)],
                   (B, (4, 90, 40), (4, 0, 120), None, 'cloth'), (B, (30, 22, 4), (34, -16, 10), (0, 16, 0), 'cloth'), (B, (30, 22, 4), (34, 16, 10), (0, 16, 0), 'cloth'), (B, (34, 134, 6), (-10, 0, 154), None, 'wood')],
    'lunch_pail': [(B, (15, 26, 16), (0, 0, 8), None, 'zinc'), (C, (15, 0, 26), (0, 0, 16), (90, 0, 0), 'zinc'), (B, (2, 16, 2), (0, 0, 27), None, 'iron')],
    'scarecrow': [(C, (8, 0, 210), (0, 0, 100), (0, 2, 0), 'old_wood'), (C, (6, 0, 170), (0, 0, 152), (90, 0, 0), 'old_wood'), (S, (30, 44, 66), (2, 0, 130), None, 'cloth'), (C, (15, 0, 62), (2, -52, 150), (84, 0, 0), 'cloth'),
                  (C, (15, 0, 62), (2, 52, 150), (96, 0, 0), 'cloth'), (S, (24, 22, 28), (3, 0, 184), None, 'burlap'), (C, (44, 0, 2), (3, 0, 194), (3, 4, 0), 'straw'), (C, (20, 0, 13), (3, 0, 201), (3, 4, 0), 'straw')],
    'lantern': [(C, (15, 0, 6), (0, 0, 3), None, 'zinc'), (S, (13, 13, 17), (0, 0, 15), None, 'glass'), (C, (9, 0, 7), (0, 0, 26), None, 'zinc'), (B, (1, 1, 24), (0, -8, 16), None, 'zinc'), (B, (1, 1, 24), (0, 8, 16), None, 'zinc'),
                (B, (1, 16, 1), (0, 0, 35), None, 'iron')],
    'cotton_scale': [*[(C, (9, 0, 270), (x, y, 125), (y / 7, -x / 5, 0), 'old_wood') for x, y in ((-62, -40), (-62, 40), (70, 0))], (C, (3, 0, 40), (0, 0, 232), None, 'iron'), (B, (3, 90, 5), (0, 12, 210), None, 'brass'),
                     (S, (16, 9, 20), (0, 44, 196), None, 'iron'), (S, (58, 58, 80), (0, -28, 150), None, 'burlap')],
    'campfire': [*[(S, (22, 18, 15), (46 * x, 46 * y, 5), (0, 0, 40 * n), 'ash') for n, (x, y) in enumerate(((1, 0), (.7, .7), (0, 1), (-.7, .7), (-1, 0), (-.7, -.7), (0, -1), (.7, -.7)))],
                 (S, (76, 76, 7), (0, 0, 1), None, 'ash'), *[(C, (8, 0, 62), (0, 0, 12), (0, 74, a), 'old_wood') for a in (10, 75, 140, 205, 280)]],
    # Small things to pick up, for items that have no model of their own
    'any_paper': [(B, (21, 28, .5), (0, 0, .3), (0, 0, 6), 'paper'), (B, (20, 27, .5), (1, 1, .8), (0, 0, -5), 'paper'), *[(B, (.8, 19, .1), (x, 1, 1.1), (0, 0, -5), 'ink') for x in range(-7, 8, 2)]],
    'any_book': [(B, (15, 21, 3), (0, 0, 1.6), None, 'leather'), (B, (14, 20.4, 2.2), (.8, 0, 1.6), None, 'paper')],
    'any_box': [(B, (30, 40, 22), (0, 0, 11), None, 'wood'), (B, (31, 41, 3), (0, 0, 22), None, 'wood'), (B, (2, 9, 7), (16, 0, 17), None, 'brass')],
    'any_bag': [(S, (22, 40, 30), (0, 0, 14), None, 'leather'), (B, (5, 38, 5), (0, 0, 29), None, 'brass'), (C, (2, 0, 18), (0, 0, 36), (90, 0, 0), 'leather')],
    'any_bottle': [(C, (8, 0, 17), (0, 0, 8.5), None, 'glass'), (C, (3, 0, 9), (0, 0, 21), None, 'glass'), (C, (3.4, 0, 2), (0, 0, 26), None, 'brass')],
    'any_tool': [(B, (4, 46, 4), (0, 0, 2), (0, 0, 18), 'iron'), (B, (12, 7, 5), (5, 21, 2.5), (0, 0, 18), 'iron')],
    'any_coin': [(C, (3.8, 0, .4), (0, 0, .3), None, 'brass'), (C, (3.8, 0, .4), (3, 2, .5), (4, 3, 0), 'brass')],
    'any_record': [(C, (25, 0, .4), (0, 0, .4), None, 'black'), (C, (9, 0, .5), (0, 0, .5), None, 'paper')],
    'any_plate': [(B, (15, 34, .4), (0, 0, .5), (2, 0, 0), 'zinc'), (B, (8, 28, .2), (0, 0, .8), (2, 0, 0), 'ink')],
    'any_hen': [(S, (20, 15, 17), (0, 0, 14), (0, -8, 0), 'hide'), (S, (8, 7, 9), (11, 0, 25), None, 'hide'), (B, (4, 1.6, 1.6), (16, 0, 25), None, 'brass'), (B, (4, 1, 4), (11, 0, 31), None, 'rust'), (S, (12, 5, 12), (-12, 0, 21), (0, 35, 0), 'hide'),
                *[(C, (1.4, 0, 8), (0, y, 4), None, 'brass') for y in (-3, 3)]],
    'any_cloth': [(B, (30, 36, 5), (0, 0, 2.5), None, 'cloth'), (B, (28, 34, 3), (1, 0, 6), (0, 0, 3), 'cloth')],
}

# Collectible sets, and what the "shape" of an entry in items.json looks like here. Only used when the item has no model of its own.
SETS = dict(poems='any_paper', clippings='any_paper', photos='any_paper', coins='any_coin', records='any_record', plates='any_plate', soap_gun='any_tool', flare_pot='lantern', drag_chain='any_tool')
SHAPES = dict(cloth='any_cloth', hat='any_cloth', shoes='any_cloth', roll='any_cloth', bunch='any_cloth', paper='any_paper', envelope='any_paper', frame='any_paper', book='any_book', crate='any_box', box='any_box',
              small_box='any_box', case='any_box', parcel='any_box', ammo_box='any_box', machine='any_box', radio='any_box', instrument='any_box', basket='any_box', sack='any_bag', bottle='any_bottle', can='any_bottle',
              jar='any_bottle', tin='any_bottle', cup='any_bottle', drum='any_bottle', trinket='any_coin', coin='any_coin', tool='any_tool', long_tool='any_tool', gun='any_tool', long_gun='any_tool', blade='any_tool',
              coil='any_tool', plate='any_record', animal='any_hen')


def picked_up(folder):
    """Every item that lies about in a mission or an encounter, with its shape."""
    def read(name):
        path = os.path.join(folder, name + '.json')
        return json.load(open(path, encoding='utf-8')) if os.path.exists(path) else []
    shapes = {i['id']: i.get('shape') for i in read('items')}
    found = {}
    for m in read('missions') + read('encounters'):
        groups = [m.get('spawn')] + [s.get('spawn') for s in m['stages']] + [w.get('spawn') for s in m['stages'] for w in s.get('waves') or []]
        for s in (s for g in groups for s in g or []):
            if s.get('type') == 'pickup':
                found[s['item']] = SHAPES.get(shapes.get(s['item']), 'any_bag')
    return found


def _library(*names):
    for name in names:
        found = getattr(unreal, name, None)
        if found:
            return found
    raise RuntimeError('Geometry Script is not enabled: ' + names[0])


def _materials():
    from bc import materials
    result = {}
    for name, (tint, rough, metal, surface) in SURFACES.items():
        result[name] = materials.instance(f'{ROOT}/MI_{name}', 'Surface', scalars={'RoughnessScale': rough / .55 if rough < .55 else 1. + (rough - .55), 'MetalScale': float(metal)}, vectors={'Tint': (*tint, 1.)}, phys=surface)
    return result


def _mesh(name, parts, looks):
    """One static mesh from simple solids. Every surface is a material slot; collision is a hull around it."""
    shapes = _library('GeometryScript_Primitives')
    assets = _library('GeometryScript_NewAssetUtils')
    path = f'{ROOT}/SM_{name}'
    used = []
    for part in parts:
        if part[4] not in used:
            used.append(part[4])
    mesh = unreal.DynamicMesh()
    for kind, size, at, turn, surface in parts:
        options = unreal.GeometryScriptPrimitiveOptions()
        options.set_editor_property('material_id', used.index(surface))
        roll, pitch, yaw = turn or (0, 0, 0)
        frame = unreal.Transform(unreal.Vector(*[float(v) for v in at]), unreal.Rotator(roll=float(roll), pitch=float(pitch), yaw=float(yaw)), unreal.Vector(1, 1, 1))
        middle = unreal.GeometryScriptPrimitiveOriginMode.CENTER
        if kind == B:
            shapes.append_box(mesh, options, frame, float(size[0]), float(size[1]), float(size[2]), 0, 0, 0, middle)
        elif kind == C:
            shapes.append_cylinder(mesh, options, frame, size[0] / 2., float(size[2]), 18, 0, True, middle)
        else:
            frame.scale3d = unreal.Vector(size[0] / 100., size[1] / 100., size[2] / 100.)
            shapes.append_sphere_lat_long(mesh, options, frame, 50., 14, 22, middle)

    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.load_asset(path)
    else:
        made = assets.create_new_static_mesh_asset_from_mesh(mesh, path, unreal.GeometryScriptCreateNewStaticMeshAssetOptions())
        asset = made[0] if isinstance(made, tuple) else made
        asset = asset if isinstance(asset, unreal.StaticMesh) else unreal.load_asset(path)
    copy = unreal.GeometryScriptCopyMeshToAssetOptions()
    copy.set_editor_property('replace_materials', True)
    copy.set_editor_property('new_materials', [looks[s] for s in used])
    copy.set_editor_property('new_material_slot_names', [unreal.Name(s) for s in used])
    copy.set_editor_property('enable_recompute_normals', True)
    copy.set_editor_property('enable_recompute_tangents', True)
    lod = unreal.GeometryScriptMeshWriteLOD()
    _library('GeometryScript_AssetUtils').copy_mesh_to_static_mesh(mesh, asset, copy, lod)

    subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    # A commandlet may have no such subsystem.
    if subsystem and subsystem.get_simple_collision_count(asset) == 0:
        subsystem.add_simple_collisions(asset, unreal.ScriptCollisionShapeType.BOX)
    if 'glass' not in used:
        # Nanite cannot draw what light passes through; everything else gets it, like the rest of the world.
        nanite = asset.get_editor_property('nanite_settings')
        nanite.set_editor_property('enabled', True)
        asset.set_editor_property('nanite_settings', nanite)
    unreal.EditorAssetLibrary.save_loaded_asset(asset)
    return asset


def _look(meshes, items):
    path = ROOT + '/DA_MissionLook'
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        look = unreal.load_asset(path)
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property('data_asset_class', unreal.BCMissionLook)
        look = unreal.AssetToolsHelpers.get_asset_tools().create_asset('DA_MissionLook', ROOT, unreal.BCMissionLook, factory)
    things = {name: mesh for name, mesh in meshes.items() if not name.startswith('any_')}
    for item, shape in {**items, **SETS}.items():
        # A real model from the artists always wins.
        if item not in things and not any(unreal.EditorAssetLibrary.does_asset_exist(f'/Game/Generated/Art/{area}/DA_{item}') for area in ('items', 'props', 'weapons', 'furniture')):
            things[item] = meshes[shape]
    for name in list(things):
        if unreal.EditorAssetLibrary.does_asset_exist(f'/Game/Generated/Art/props/DA_{name}'):
            del things[name]
    look.set_editor_property('things', {unreal.Name(k): v for k, v in things.items()})
    look.set_editor_property('any_item', meshes['any_bag'])
    look.set_editor_property('any_prop', meshes['any_box'])
    unreal.EditorAssetLibrary.save_loaded_asset(look)


def _test_map():
    """A plain the size of the world, so that every place of every mission has ground under it."""
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(TEST_MAP):
        return
    before = unreal.EditorLevelLibrary.get_editor_world().get_path_name() if hasattr(unreal, 'EditorLevelLibrary') else ''
    if not levels.new_level(TEST_MAP, False):
        raise RuntimeError('could not make ' + TEST_MAP)
    ground = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, -50))
    ground.set_actor_label('Ground')
    ground.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    ground.set_actor_scale3d(unreal.Vector(6000, 6000, 1))
    start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 120))
    start.set_actor_label('Start')
    sun = actors.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 2000), unreal.Rotator(roll=0, pitch=-45, yaw=30))
    sun.set_actor_label('Sun')
    levels.save_current_level()
    package = before.split('.')[0]
    if package.startswith('/Game/') and unreal.EditorAssetLibrary.does_asset_exist(package):
        levels.load_level(package)


def build():
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Data')
    missions, encounters, bad = check_data(folder)
    unreal.log(f'missions: {missions} missions, {encounters} encounters, {len(bad)} problems in the data')
    for text in bad:
        unreal.log_warning('missions: ' + text)
    looks = _materials()
    meshes, failed = {}, []
    for name, parts in THINGS.items():
        try:
            meshes[name] = _mesh(name, parts, looks)
        except Exception as error:
            failed.append(f'{name}: {error}')
    if failed:
        unreal.log_error('missions: meshes not made: ' + '; '.join(failed))
    if {*SHAPES.values(), *SETS.values(), 'any_bag'} <= set(meshes):
        _look(meshes, picked_up(folder))
    _test_map()
    if failed:
        raise RuntimeError(f'{len(failed)} meshes failed')


if __name__ == '__main__':
    here = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Data')
    count, more, problems = check_data(sys.argv[1] if len(sys.argv) > 1 else here)
    print('\n'.join(problems[:80]))
    print(f'{count} missions, {more} encounters, {len(problems)} problems')
    sys.exit(1 if problems else 0)
