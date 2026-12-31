"""What each step of build_all.py is made from: its scripts, the data they read and the art. A step whose sources are the same as last time is left out.
Plain Python without Unreal. Saved/BCImport/steps.json keeps what was built from what.

A computer that built everything before this file existed has no such list. from_history() then makes it from the editor's log, which says when each step ran, and from git,
which knows which commit was checked out at that hour. Where anything is in doubt the step runs again."""
import ast
import calendar
import glob
import hashlib
import json
import os
import re
import subprocess
import time

PYTHON, DATA = 'Content/Python', 'Content/Data'
# Folders of SourceArt a step reads or depends on. import_art: everything except these.
NOT_ART = {'audio', 'cast', 'cast_lod', 'characters', 'characters_lod', 'reference', 'effects'}
ART = dict(materials=['core'], characters=['cast', 'cast_lod', 'characters', 'characters_lod', 'people'], audio=['audio'], ai=['cast', 'characters', 'people', 'vehicles'], vehicles=['vehicles', 'effects'], environment=['environment'],
           combat=['weapons', 'effects'], interaction=['items', 'weapons', 'props', 'furniture'], missions=['items', 'weapons', 'props', 'furniture'], life=['life'], minigames=['minigames'], brands=['brands'], slice=['buildings', 'furniture', 'props', 'rail', 'nature', 'materials', 'brands'],
           stage=['nature', 'materials'], import_art=None)
# art-<name> of GitHub -> its folders, where they are not the same.
BRANCH = {'surfaces': ['materials'], 'sounds': ['audio'], 'sky': ['environment', 'minigames'], 'props': ['props'], 'trees': ['nature'], 'voices': ['audio'], 'places': ['props'], 'cars': ['vehicles'], 'clips': ['characters'], 'people': ['characters', 'characters_lod', 'people'], 'vehicles': ['vehicles'], 'cast': ['cast', 'cast_lod', 'characters']}
# Lists that a script puts together from pieces of names, so that data_files() does not see them.
ALSO = dict(missions=['items.json', 'missions.json', 'encounters.json'], life=['residents.json'])
# What proves that a step has left something. Without it the step runs, whatever the list says.
MADE = dict(slice='Slice/L_Grapevine.umap', characters='Characters/DA_AnimSet.uasset', ai='AI', audio='Audio', environment='Environment', materials='Materials', import_art='Art')


def step_name(step):
    return step.split('.')[0]


def modules(step, read):
    """The step's own script and all of bc/ that it uses: name -> text."""
    found, todo = {}, [step_name(step)]
    while todo:
        name = todo.pop()
        if name in found:
            continue
        text = read(f'{PYTHON}/bc/{name}.py')
        if text is None:
            continue
        found[name] = text.decode('utf-8', 'replace')
        for line in re.findall(r'^\s*from bc import (.+)$', found[name], re.M):
            todo += [part.split(' as ')[0].strip(' ();') for part in line.split('#')[0].split(';')[0].split(',')]
    return found


def plain(text):
    """A script without comments, layout and descriptions, so that a better sentence does not build a town."""
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return text
    for node in ast.walk(tree):
        body = getattr(node, 'body', None)
        if isinstance(body, list) and body and isinstance(body[0], ast.Expr) and isinstance(getattr(body[0], 'value', None), ast.Constant) and isinstance(body[0].value.value, str):
            body[0].value = ast.Constant(value='')
    return dump(tree)


def dump(node):
    """The same text in every version of Python, unlike ast.dump: 5.8 and 5.9 may bring different ones."""
    if isinstance(node, ast.AST):
        return type(node).__name__ + '(' + ','.join(name + '=' + dump(value) for name, value in ast.iter_fields(node) if value is not None and value != [] and name not in ('ctx', 'kind', 'type_ignores')) + ')'
    if isinstance(node, list):
        return '[' + ','.join(map(dump, node)) + ']'
    return repr(node)


def data_files(texts, listed, step=''):
    """Every file of Content/Data whose name stands in one of the scripts, with or without its ending. listed: all paths below Content/Data."""
    words = {w for text in texts for w in re.findall(r"""['"]([\w./-]+)['"]""", text)}
    words |= {w.rsplit('/', 1)[-1] for w in words}
    out = []
    for path in listed:
        name = path.rsplit('/', 1)[-1]
        stem, _, end = name.rpartition('.')
        # A bare word counts only for the lists of the map: 'missions' or 'radio' are words of their own.
        if end in ('json', 'bcz') and (name in words or ('/World/' in path and stem in words)):
            out.append(path)
        elif step == 'ui' and '/UI/' in path or name in ALSO.get(step, ()):
            out.append(path)
    return sorted(out)


# What is in a file. build_all.py puts keep.content here, which reads each file once and remembers it.
content = os.path.getsize


def art_of(step, project):
    """What is in the art, and which delivery of GitHub it is."""
    name = step_name(step)
    if name not in ART:
        return ''
    root, wanted = os.path.join(project, 'SourceArt'), ART[name]
    if not os.path.isdir(root):
        return ''
    folders = [d for d in sorted(os.listdir(root)) if os.path.isdir(os.path.join(root, d)) and (d in wanted if wanted is not None else d not in NOT_ART and not d.startswith('.'))]
    rows = []
    for folder in folders:
        for here, dirs, files in os.walk(os.path.join(root, folder)):
            dirs.sort()
            rows += ['%s %s' % (os.path.relpath(os.path.join(here, f), root), content(os.path.join(here, f))) for f in sorted(files) if not f.startswith('.')]
    for mark in marks(project, folders):
        with open(mark) as f:
            rows.append(os.path.basename(mark) + ' ' + f.read().strip())
    return '\n'.join(rows)


def marks(project, folders):
    out = []
    for mark in sorted(glob.glob(os.path.join(project, 'SourceArt', '.fetched-*'))):
        name = os.path.basename(mark)[len('.fetched-'):]
        touches = BRANCH.get(name, BRANCH.get(name.split('-')[0], [name]))
        # A branch whose folders are not known here, such as next-plymouth, may have changed anything.
        if set(touches) & set(folders) or not any(os.path.isdir(os.path.join(project, 'SourceArt', d)) for d in touches):
            out.append(mark)
    return out


def key(step, read, listed, project):
    texts = modules(step, read)
    h = hashlib.sha1(art_of(step, project).encode())
    for name in sorted(texts):
        h.update((name + plain(texts[name])).encode())
    for path in data_files(texts.values(), listed, step_name(step)):
        h.update(path.encode() + hashlib.sha1(read(path) or b'').digest())
    return h.hexdigest()


# ================================================================ now
def reader(project):
    def read(path):
        try:
            with open(os.path.join(project, path), 'rb') as f:
                return f.read()
        except OSError:
            return None
    return read


def listing(project):
    out = []
    for here, _, files in os.walk(os.path.join(project, DATA)):
        out += [os.path.relpath(os.path.join(here, f), project).replace(os.sep, '/') for f in files]
    return sorted(out)


def now(step, project):
    return key(step, reader(project), listing(project), project)


def there(step, project):
    made = MADE.get(step_name(step))
    return made is None or os.path.exists(os.path.join(project, 'Content', 'Generated', made))


def imported(project):
    """Changes when another model or person has been imported."""
    names = glob.glob(os.path.join(project, 'Content/Generated/Art/*/DA_*.uasset')) + glob.glob(os.path.join(project, 'Content/Generated/Characters/DA_Body_*.uasset'))
    return hashlib.sha1('\n'.join(sorted(os.path.basename(n) for n in names)).encode()).hexdigest()


def path_of(project):
    return os.path.join(project, 'Saved', 'BCImport', 'steps.json')


def load(project):
    try:
        with open(path_of(project), encoding='utf-8') as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


def save(project, steps):
    os.makedirs(os.path.dirname(path_of(project)), exist_ok=True)
    with open(path_of(project) + '.new', 'w', encoding='utf-8') as f:
        json.dump(steps, f, indent=0, sort_keys=True)
    os.replace(path_of(project) + '.new', path_of(project))


# ================================================================ how a person is dressed
# These functions decide what a person looks like. As long as they stay the same nobody is dressed again, whatever else changes in the two files.
DRESS = dict(characters=['kind_of', 'slot_of', 'colour_of', 'colour_in_file', 'allow_on_people', 'instance_for', 'living', 'dress', 'ready_hat', 'steps_of', 'CAST_SCREEN', 'import_levels', 'wear', 'new_slots', 'plain_slot', 'thin_out', 'part_name', 'build_body',
                         'FACES', 'PERSON', 'PERSON_SCREEN', 'SCREEN', 'ONE_MESH'],
             materials=['person', 'face_place'])


# Older versions whose people look exactly like those of the newer one on the left. Whoever changes a function of DRESS gets a new number, and everybody is dressed again:
# forty minutes. When only the way changed and not the look, write the old number behind the new one:  python3 Content/Python/build_inputs.py look
SAME_LOOK = {'340dd98641ce4061': ('e5575d55a6822476', '9417627043535825', 'fde0226f02bd5298', '9296886f3041d1ad', '8a518dc7b9074b50')}


def dress_key(read):
    h = hashlib.sha1()
    for name, wanted in DRESS.items():
        text = (read(f'{PYTHON}/bc/{name}.py') or b'').decode('utf-8', 'replace')
        # How something is saved does not change how it looks.
        text = re.sub(r'(LIB\.save_loaded_asset|keep\.later)\(', 'SAVE(', text)
        for node in ast.parse(text).body:
            names = [node.name] if isinstance(node, ast.FunctionDef) else [t.id for t in node.targets if isinstance(t, ast.Name)] if isinstance(node, ast.Assign) else []
            if set(names) & set(wanted):
                if isinstance(node, ast.FunctionDef) and ast.get_docstring(node) is not None:
                    node.body[0].value = ast.Constant(value='')
                h.update(dump(node).encode())
    return h.hexdigest()[:16]


# ================================================================ before there was a list
def git(project, *words):
    r = subprocess.run(['git', '-C', project, *words], capture_output=True, timeout=60)
    return r.stdout if r.returncode == 0 else None


def runs(project):
    """step -> (start, end) in seconds since 1970, of the last time it ended well."""
    out = {}
    for log in glob.glob(os.path.join(project, 'Saved', 'Logs', 'bc_assets*.log')) + glob.glob(os.path.join(project, 'Saved', 'Logs', 'by_time_steps*.log')):
        with open(log, encoding='utf-8', errors='replace') as f:
            for line in f:
                m = re.match(r'\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d).*build_all: finished ([\w.]+) (\d+) s', line)
                if m:
                    end = calendar.timegm(tuple(int(v) for v in m.groups()[:6]))
                    if end > out.get(m.group(7), (0, 0))[1]:
                        out[m.group(7)] = (end - int(m.group(8)) - 1, end)
    return out


def from_history(project):
    """The list for a computer that has none. Empty when git or the logs do not say enough."""
    # Scripts/night.sh works in a copy with borrowed assets: what they were made from stands in the git of the other folder.
    home = os.environ.get('BC_HISTORY') or project
    past = []
    for line in (git(home, 'reflog', 'show', '--date=unix', '--format=%H %gd', 'HEAD') or b'').decode().splitlines():
        m = re.match(r'(\w+) .*@\{(\d+)\}', line)
        if m:
            past.append((int(m.group(2)), m.group(1)))
    top = (git(home, 'rev-parse', '--show-prefix') or b'').decode().strip()
    steps, seen = {}, {}

    def commit(when):
        return next((c for t, c in past if t <= when), None)

    def look(c):
        """Reads from that commit; asks git once for each file."""
        if c not in seen:
            kept = {}

            def read(path):
                if path not in kept:
                    kept[path] = git(home, 'show', f'{c}:{top}{path}')
                return kept[path]
            names = (git(home, 'ls-tree', '-r', '--name-only', c, DATA) or b'').decode().splitlines()
            seen[c] = read, sorted(names)
        return seen[c]
    for step, (start, end) in runs(project).items():
        first, last = commit(start), commit(end)
        folders = ART.get(step, [])
        folders = [d for d in os.listdir(os.path.join(project, 'SourceArt'))] if folders is None and os.path.isdir(os.path.join(project, 'SourceArt')) else folders or []
        if step == 'characters' and first and dress_key(look(first)[0]) == dress_key(look(last)[0]):
            # Also when there are new movements or people since: whoever was dressed then is dressed.
            steps['dress'] = dress_key(look(first)[0])
        if not first or any(os.path.getmtime(m) > start for m in marks(project, folders)):
            continue
        made = key(step, *look(first), project)
        if first != last and key(step, *look(last), project) != made:
            continue
        steps[step] = made
    return steps


if __name__ == '__main__':
    print(dress_key(reader(os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')))))
