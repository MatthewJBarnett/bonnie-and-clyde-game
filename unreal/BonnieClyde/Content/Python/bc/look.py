"""The picture loop: the same views in every round, taken by the console command BC.Look inside of the real game, with the time of a frame beside each.

In the editor's Python console:     from bc import look; look.run()                  Grapevine if it was built (BC.Slice), else the test map
                                    look.run(where='test', only=['face', 'gun'])     some views only
                                    look.run(level=4)                                Cinematic; without a level, what the game chooses for this computer
In a terminal, without the editor:  python3 Content/Python/bc/look.py run [slice|test|world] [level=3] [names of views]
                                    python3 Content/Python/bc/look.py page <round>   writes the page again
Faces:                              look.portraits(['clyde', 'floyd'])               or in a terminal: look.py faces clyde floyd

It starts the game as a program of its own, because the editor keeps its own graphics settings and costs milliseconds.
Result: docs/unreal/shots/look/<round>/: one JPEG a view, sheet.jpg, look.json, index.html with the round before beside it. Scores: docs/unreal/GRAPHICS.md.
What is missing is a note in look.json, never a failure. The views are in Content/Data/Look/views.json."""
import glob
import html
import json
import os
import re
import subprocess
import sys

try:
    import unreal
except ImportError:
    unreal = None

PROJECT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
SHOTS = os.path.normpath(os.path.join(PROJECT, '..', '..', 'docs', 'unreal', 'shots', 'look'))
MAPS = dict(slice='/Game/Generated/Slice/L_Grapevine', world='/Game/Generated/World/BC_World', test='/Game/Generated/Sandbox/L_Sandbox')
RULES = '/Script/BCOnline.BCOnlineGameMode'
_running = {}


def say(text, bad=False):
    if unreal:
        (unreal.log_warning if bad else unreal.log)('look: ' + text)
    else:
        print(('warning: ' if bad else '') + text)


def exists(where):
    return os.path.exists(os.path.join(PROJECT, 'Content', MAPS[where][len('/Game/'):] + '.umap'))


def engine():
    """The program that runs the game."""
    roots = [os.path.dirname(os.path.normpath(unreal.Paths.convert_relative_path_to_full(unreal.Paths.engine_dir())))] if unreal else []
    roots += [os.environ.get('UE_ROOT', ''), '/Users/Shared/Epic Games/UE_5.8', '/Users/Shared/Epic Games/UE_5.9', *sorted(glob.glob('/Volumes/*/Epic Games/UE_5.8')), os.path.expanduser('~/UnrealEngine'), '/opt/UnrealEngine', 'C:/Program Files/Epic Games/UE_5.8']
    for root in roots:
        for binary in ('Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor', 'Linux/UnrealEditor', 'Win64/UnrealEditor.exe'):
            path = os.path.join(root, 'Engine', 'Binaries', binary) if root else ''
            if path and os.path.exists(path):
                return path
    return None


def rounds():
    return sorted((d for d in (os.listdir(SHOTS) if os.path.isdir(SHOTS) else ()) if os.path.exists(os.path.join(SHOTS, d, 'look.json'))), key=lambda d: os.path.getmtime(os.path.join(SHOTS, d, 'look.json')))


def next_round(where):
    taken = [int(m.group(1)) for m in (re.match(r'r(\d+)', d) for d in (os.listdir(SHOTS) if os.path.isdir(SHOTS) else ())) if m]
    return 'r%02d_%s' % (max(taken, default=0) + 1, where)


def portraits(who=('clyde', 'bonnie'), label=None, level=None):
    """Faces only, on the test map: 85 mm in open shade, in the sun of noon and beside a door, one round a person, one after the other. who: ids of the cast, or any id with a
    DA_Body_<id>: ours, a new version, or a head from elsewhere brought in under a name of its own. Light, lens, distance and exposure are the same for all.
    Two faces, or two versions of one, may only be compared with these three pictures."""
    who = [who] if isinstance(who, str) else list(who)
    if not who:
        return
    first = who.pop(0)
    label = label or next_round('faces')
    _running['then'] = (lambda: portraits(who, label, level)) if who else (lambda: faces_page(label))
    if not run(f'{label}_{first}', 'test', ['portrait_'], level, cast=first) or not unreal:
        _running.pop('then', lambda: None)()


def faces_page(label):
    """All persons of a round of portraits side by side."""
    rows = [d for d in rounds() if d.startswith(label + '_')]
    out = ['<!doctype html><meta charset="utf-8"><title>Faces, ' + html.escape(label) + '</title><style>body{background:#161513;color:#ddd4c0;font:15px Georgia,serif;margin:16px}td{padding:4px;vertical-align:top}img{width:31vw;display:block}</style><table>']
    for row in rows:
        out.append('<tr>' + ''.join(f'<td><img src="{html.escape(row)}/{v}.jpg" alt="">{html.escape(row[len(label) + 1:])}, {v[9:]}</td>' for v in ('portrait_shade', 'portrait_noon', 'portrait_window') if os.path.exists(os.path.join(SHOTS, row, v + '.jpg'))) + '</tr>')
    if rows:
        path = os.path.join(SHOTS, label + '.html')
        with open(path, 'w', encoding='utf-8') as f:
            f.write('\n'.join(out) + '</table>')
        say('faces side by side: ' + path)


def run(name=None, where=None, only=(), level=None, width=2560, height=1440, wait=None, cast='clyde'):
    """Starts the game and lets it photograph itself. In the editor this returns at once and the page is written when the game has closed."""
    if where is None:
        where = 'slice' if exists('slice') else 'test'
    if not exists(where):
        say(f'{MAPS[where]} has not been built' + (', the test map is used' if where != 'test' and exists('test') else ''), True)
        if where == 'test' or not exists('test'):
            return None
        where = 'test'
    program = engine()
    if not program:
        say('Unreal Engine 5.8 was not found. Set UE_ROOT to its folder. Or play and type BC.Look <round> in the console', True)
        return None
    name = name or next_round(where)
    orders = ([f'BC.Graphics {int(level)}'] if level is not None else []) + [' '.join(['BC.Look', name, *only, 'quit'])]
    log = os.path.join(PROJECT, 'Saved', 'Logs', 'bc_look.log')
    os.makedirs(os.path.dirname(log), exist_ok=True)
    command = [program, os.path.join(PROJECT, 'BonnieClyde.uproject'), f'{MAPS[where]}?game={RULES}?Cast={cast}', '-game', '-windowed', f'-ResX={width}', f'-ResY={height}', '-ForceRes', '-nosplash', '-bcplay', '-abslog=' + log, '-ExecCmds=' + ','.join(orders)]
    process = subprocess.Popen(command, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    say(f'round {name} on {MAPS[where]}, {width} x {height}. The window closes by itself after about {6 if not only else 2} minutes; more the first time, while shaders are made. Log: {log}')
    if wait if wait is not None else not unreal:
        process.wait()
        return done(name)
    _running['process'], _running['name'] = process, name
    _running['handle'] = unreal.register_slate_post_tick_callback(_watch)
    return name


def _watch(_):
    process = _running.get('process')
    if process and process.poll() is None:
        return
    unreal.unregister_slate_post_tick_callback(_running.pop('handle'))
    _running.pop('process', None)
    done(_running.pop('name'))
    _running.pop('then', lambda: None)()


def done(name):
    if not os.path.exists(os.path.join(SHOTS, name, 'look.json')):
        say(f'round {name} left no pictures: see Saved/Logs/bc_look.log', True)
        return None
    path = page(name)
    for v in read(name)['views']:
        say(f"{v['id']:14} {v['frame_ms']:6.1f} ms, graphics card {v['gpu_ms']:.1f} ms" + (f"   {v['notes']}" if v['notes'] else ''), bool(v['notes']))
    say('look at ' + path)
    return name


def read(name):
    with open(os.path.join(SHOTS, name, 'look.json'), encoding='utf-8') as f:
        return json.load(f)


def page(name):
    """index.html: each view large, the same view of the round before, and what a photograph would show."""
    data = read(name)
    with open(os.path.join(PROJECT, 'Content', 'Data', 'Look', 'views.json'), encoding='utf-8') as f:
        views = {v['id']: v for v in json.load(f)['views']}
    order = rounds()
    earlier = order[:order.index(name)][::-1] if name in order else []
    out = ['<!doctype html><meta charset="utf-8"><title>Look, round ' + html.escape(name) + '</title><style>body{background:#161513;color:#ddd4c0;font:15px/1.5 Georgia,serif;margin:24px}img{width:100%;display:block}section{margin:0 0 48px}'
           '.two{display:grid;grid-template-columns:2fr 1fr;gap:12px;align-items:start}small{color:#9a917e}h2{margin:0 0 4px;font-size:20px}</style>',
           '<h1>Round %s</h1><p>%s, %s, %d x %d, screen percentage %s, %s. %s</p>' % tuple(html.escape(str(x)) if not isinstance(x, int) else x for x in (name, data['map'], data['graphics'], data['width'], data['height'], data['screen_percentage'], data['taken'], data['notes']))]
    for v in data['views']:
        i = v['id']
        old = next((r for r in earlier if os.path.exists(os.path.join(SHOTS, r, i + '.jpg'))), None)
        out.append('<section><h2>%s</h2><small>%.1f ms a frame, graphics card %.1f ms. %s</small><div class="two"><img src="%s.jpg" alt="">' % (html.escape(i), v['frame_ms'], v['gpu_ms'], html.escape(v['notes']), html.escape(i))
                   + '<div>' + (f'<img src="../{html.escape(old)}/{html.escape(i)}.jpg" alt=""><small>round {html.escape(old)}</small>' if old else '') + '<p>A photograph would show: ' + html.escape(views.get(i, {}).get('photo', '')) + '.</p></div></div></section>')
    path = os.path.join(SHOTS, name, 'index.html')
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\n'.join(out))
    return path


if __name__ == '__main__' and not unreal:
    words = sys.argv[1:]
    if words[:1] == ['page'] and len(words) == 2:
        print(page(words[1]))
    elif words[:1] == ['faces']:
        portraits(words[1:] or ['clyde', 'bonnie'])
    elif words[:1] == ['run']:
        level_ = next((int(w[6:]) for w in words if w.startswith('level=')), None)
        place = next((w for w in words[1:] if w in MAPS), None)
        run(where=place, level=level_, only=[w for w in words[1:] if w not in MAPS and not w.startswith('level=')])
    else:
        print(__doc__)
