"""Builds every generated asset. Safe to run again: only what changed is made anew.
In the editor: Tools, Execute Python Script. Without the editor: Scripts/build.sh assets.
In the Python console, one step:  import build_all; build_all.run(['materials', 'import_art'])
Result: Saved/BCImport/result.txt

What is needed to play Grapevine is made first (FIRST); then Saved/BCImport/grapevine_ready appears and one can play while the rest (REST) follows.
A step whose scripts, data and art are the same as last time is left out, see build_inputs.py. Everything once more: BC_AGAIN=1. A step that is asked for by name always runs.
BC_PART=town: only FIRST, for whoever wants to play Grapevine today. What REST would add stays as it was, and the next run without BC_PART makes it.
Back to the slow ways, should a short one be at fault: BC_ORDER=whole (no early play), BC_BATCH=1 (every asset written at once)."""
import importlib
import os
import re
import sys
import time
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import build_inputs  # noqa: E402

# 'slice.first' calls first() of bc/slice.py, without a point it is build().
# Materials first, because imported models need them. The map comes after everything that is placed on it.
FIRST = ['materials', 'environment', 'import_art.first', 'characters.first', 'vehicles.first', 'combat', 'interaction.first', 'life', 'missions.first', 'ui', 'audio.first', 'ai.first', 'slice.first']
REST = ['import_art', 'characters', 'vehicles', 'interaction', 'missions', 'ai', 'audio', 'stage', 'slice.rest', 'economy', 'law', 'minigames', 'online', 'brands', 'world']
# Made by another step.
INSIDE = {'sandbox'}
# What the person in front of the computer reads.
WORDS = dict(materials='Materials', environment='Sky and weather', import_art='Buildings, cars and things', characters='People', vehicles='Cars', combat='Weapons and smoke', interaction='Things to pick up',
             life='Posters', missions='Missions', ui='Menus', audio='Sounds', ai='Crowds and traffic', slice='The town', stage='Test map', brands='Signs', world='The land')

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SAVED = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport')
READY = os.path.join(SAVED, 'grapevine_ready')
TOWN = os.path.join(PROJECT, 'Content', 'Generated', 'Slice', 'L_Grapevine.umap')


def there(name):
    return os.path.exists(os.path.join(HERE, 'bc', name.split('.')[0] + '.py'))


def rest():
    """REST, then any other module in bc/ that has a build(). Modules that only help others have none."""
    folder = os.path.join(HERE, 'bc')
    known, extra = {name.split('.')[0] for name in FIRST + REST} | INSIDE, []
    for name in sorted(f[:-3] for f in os.listdir(folder) if f.endswith('.py') and not f.startswith('_')):
        if name not in known and not name.startswith('world_'):
            with open(os.path.join(folder, name + '.py'), encoding='utf-8') as f:
                if any(line.startswith('def build(') for line in f):
                    extra.append(name)
    return [name for name in REST if there(name)] + extra


# BC_ORDER=whole: every step once and completely, and one can play at the end. As before 31 December 2026.
WHOLE = os.environ.get('BC_ORDER') == 'whole'
ONLY_TOWN = os.environ.get('BC_PART') == 'town' and not WHOLE


def steps():
    if WHOLE:
        return list(dict.fromkeys(name.split('.')[0] for name in FIRST if there(name) if name != 'slice.first')) + [name for name in rest() if name.split('.')[0] not in {n.split('.')[0] for n in FIRST}] + ['slice']
    return [name for name in FIRST if there(name)] + ([] if ONLY_TOWN else rest())


class Known:
    """Which steps have been built from what they would be built from now."""

    def __init__(self):
        self.steps = build_inputs.load(PROJECT)
        if self.steps is None:
            try:
                self.steps = build_inputs.from_history(PROJECT)
                unreal.log('build_all: from the time before there was a list: ' + (', '.join(sorted(self.steps)) or 'nothing certain'))
            except Exception:  # noqa: BLE001: then everything is looked at once more
                unreal.log_warning('build_all: ' + traceback.format_exc())
                self.steps = {}
            build_inputs.save(PROJECT, self.steps)
        self.keys = {}

    def key(self, name):
        name = build_inputs.step_name(name)
        if name not in self.keys:
            self.keys[name] = build_inputs.now(name, PROJECT)
        return self.keys[name]

    def same(self, name):
        whole = build_inputs.step_name(name)
        return build_inputs.there(name, PROJECT) and self.key(name) in (self.steps.get(name), self.steps.get(whole))

    def again(self, name):
        """Would this do once more what name.first has just done? So it is when nothing has been imported in between, as on a computer that has everything."""
        return self.steps.get(name + '.first') == self.key(name) and self.steps.get(name + '.first with') == build_inputs.imported(PROJECT)

    def done(self, name, whole=True):
        self.steps[name] = self.key(name)
        if name.endswith('.first') and whole:
            self.steps[name + ' with'] = build_inputs.imported(PROJECT)
        if name == 'characters':
            self.steps['dress'] = build_inputs.dress_key(build_inputs.reader(PROJECT))
        if name == 'slice':
            self.steps['slice.first'] = self.steps['slice.rest'] = self.steps[name]
        build_inputs.save(PROJECT, self.steps)


def run(names=None):
    from bc import compiled, keep, parts
    importlib.reload(build_inputs)
    build_inputs.content = keep.content
    keep.place('')
    keep.say('Looking at what has changed. The first time every file is read, a minute or two')
    asked = bool(names)
    names = list(names) if names else steps()
    known = Known()
    keep.remember_files()
    old = [] if asked or os.environ.get('BC_AGAIN') else [name for name in names if known.same(name)]
    # What an editor before this one has done in the same import, see bc/parts.py.
    last = parts.before()
    had = [name for name in names if name in last.get('done', []) + last.get('broken', [])]
    old += [name for name in had if name not in old]
    todo = [name for name in names if name not in old]
    if old:
        unreal.log('build_all: nothing new for ' + ', '.join(old))
    before = [] if asked else list(todo) if WHOLE else [name for name in todo if name in FIRST]
    if before and os.path.exists(READY):
        os.remove(READY)
    done, failed, began = list(last.get('texts', [])), list(last.get('broken', [])), last.get('began') or time.time()
    through = list(last.get('done', []))

    def ready():
        """Grapevine can be played: Play Grapevine.command waits for this file. When the town could not be written it would be the old one with the new program; then the game from before stays the one to play.
        A person or a sign that failed is no reason to wait."""
        if 'slice.first' in failed and not (os.path.exists(TOWN) and os.path.getmtime(TOWN) >= began):
            unreal.log_error('build_all: the town could not be made, so Grapevine is not ready')
            return
        os.makedirs(SAVED, exist_ok=True)
        with open(READY, 'w', encoding='utf-8') as f:
            f.write(time.strftime('%H:%M\n'))
        unreal.log('build_all: Grapevine can be played')
    if not asked and not before:
        ready()
    with unreal.ScopedSlowTask(max(len(todo), 1), 'Building the game') as task:
        task.make_dialog(False)
        for number, name in enumerate(todo, 1):
            task.enter_progress_frame(1, name)
            if not asked and name in REST and not os.environ.get('BC_AGAIN') and known.again(name):
                known.done(name)
                continue
            what = WORDS.get(name.split('.')[0], name)
            # Nobody plays beside an import any more (Scripts/complete.sh), so there is one count for everything.
            keep.place('Step %d of %d. ' % (len(had) + number, len(had) + len(todo)))
            keep.say(what)
            start = time.time()
            try:
                module = importlib.reload(importlib.import_module('bc.' + name.split('.')[0]))
                part = name.partition('.')[2]
                compiled.take()
                (getattr(module, part, None) or module.build)()
                keep.flush()
                broken = compiled.take()
                if broken:
                    # What does not compile is drawn in the grey of the engine, or not at all.
                    raise RuntimeError('%d materials do not compile: %s' % (len(broken), '; '.join('%s (%s)' % row for row in broken.items())))
                unsaved = keep.trouble()
                if unsaved:
                    raise RuntimeError('%d assets could not be saved: %s' % (len(unsaved), ', '.join(unsaved[:8])))
                done.append(f'{name} {time.time() - start:.0f} s')
                known.done(name, not hasattr(module, 'first'))
                through.append(name)
                unreal.log(f'build_all: finished {done[-1]}')
            except parts.Again as stop:
                # Everything up to here is on the disk. The next editor leaves out what is finished.
                keep.flush()
                # What was noted in the last five seconds as well, or the last models are imported twice.
                from bc import materials
                materials.save_stamps()
                keep.trouble()
                parts.leave(done=through, broken=failed, texts=done, began=began)
                unreal.log(f'build_all: {name}: {stop}')
                raise
            except Exception:
                failed.append(name)
                keep.flush()
                keep.trouble()
                unreal.log_error('build_all: ' + name + '\n' + traceback.format_exc())
            if before and name == before[-1]:
                ready()
    keep.place('')
    keep.say('Everything is made' if not failed else 'Everything is made, except: ' + ', '.join(failed))
    os.makedirs(SAVED, exist_ok=True)
    with open(os.path.join(SAVED, 'result.txt'), 'w', encoding='utf-8') as f:
        f.write('done: ' + (', '.join(done) or 'nothing was new') + '\nfailed: ' + (', '.join(failed) or 'none') + '\n')
    unreal.log('build_all: done' + (', failed: ' + ', '.join(failed) if failed else ''))
    return failed


if __name__ == '__main__':
    try:
        run()
    except BaseException as stop:  # noqa: BLE001
        if type(stop).__name__ != 'Again':
            raise
