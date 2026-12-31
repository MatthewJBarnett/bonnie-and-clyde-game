"""For all asset scripts: saving many assets together and without pictures for the content browser, knowing files by their content, and one line about how far it is.

    with keep.together():            what is saved in here is written in one go now and then, while pictures and models are compiled side by side in the background
        keep.later(asset)            to be saved; outside of together() it is saved at once
        keep.later_folder(folder)    everything below it that is new or changed, also what an importer made without telling
        keep.after(function)         runs once all of this is on the disk: for notes such as "this model is done"
    keep.content(file)               changes only when the file itself does, never with its date: git gives every file a new date
    p = keep.Progress('People', 214); p.step()      writes Saved/BCImport/progress.txt, which Scripts/editor_until.sh shows once a minute"""
import contextlib
import hashlib
import json
import os
import time

import unreal

EAL = unreal.EditorAssetLibrary
WORK = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport')
# So many assets are written together. More would be faster and need more memory: pictures of 4096 pixels wait here before they are compressed.
# BC_BATCH=1 writes each asset at once, as before 31 December 2026: slower, but a crash costs nothing.
MOST = max(1, int(os.environ.get('BC_BATCH') or 48))

_waiting, _folders, _after = {}, {}, []
# Whatever could not be written since somebody asked for it with trouble().
_bad = []
_depth = 0


def warn(text):
    unreal.log_warning('keep: ' + text)


# ================================================================ saving
def _ours(name):
    """A function of UBCEditorLibrary, or None while the C++ of this computer is older than this script."""
    return getattr(getattr(unreal, 'BCEditorLibrary', None), name, None)


@contextlib.contextmanager
def together():
    global _depth
    _depth += 1
    try:
        yield
    finally:
        _depth -= 1
        if not _depth:
            flush()


def later(asset):
    if not asset:
        return
    _waiting[asset.get_path_name()] = asset
    if not _depth or len(_waiting) >= MOST:
        flush()


def now(asset):
    """At once, whatever else waits."""
    quiet = _ours('save_quietly')
    return not quiet([asset]) if quiet else EAL.save_loaded_asset(asset, False)


def later_folder(folder, light=False):
    """light: a large folder, of which only what has changed is looked at, also with C++ that is older than this script."""
    _folders[folder] = light and _folders.get(folder, True)
    if not _depth:
        flush()


def after(function):
    _after.append(function)
    if not _depth:
        flush()


def _alive(asset):
    try:
        return unreal.SystemLibrary.is_valid(asset)
    except Exception:  # noqa: BLE001  deleted since
        return False


def flush():
    """Writes everything that waits. Notes are only made when all of it was written."""
    with timed('writing files'):
        return _flush()


def _flush():
    assets, folders, notes = [a for a in _waiting.values() if _alive(a)], dict(_folders), list(_after)
    _waiting.clear()
    _folders.clear()
    _after.clear()
    bad = []
    quiet, changed = _ours('save_quietly'), _ours('save_changed')
    if assets:
        if quiet:
            bad += [str(name) for name in quiet(assets)]
        else:
            bad += [a.get_path_name() for a in assets if not EAL.save_loaded_asset(a, False)]
    for folder, light in folders.items():
        if changed:
            bad += [str(name) for name in changed(folder)]
        elif EAL.does_directory_exist(folder) and not EAL.save_directory(folder, light, True):
            bad.append(folder)
    if bad:
        _bad.extend(bad)
        warn('%d could not be saved, they are made again next time: %s' % (len(bad), ', '.join(bad[:8])))
        return False
    for note in notes:
        note()
    return True


def trouble():
    """Names of all that could not be saved since the last time this was asked."""
    out = list(_bad)
    _bad.clear()
    return out


# ================================================================ what is in a file
_files = None
FILES = os.path.join(WORK, 'files.json')


def _known():
    global _files
    if _files is None:
        try:
            with open(FILES, encoding='utf-8') as f:
                _files = json.load(f)
        except (OSError, ValueError):
            _files = {}
    return _files


def content(file):
    """Sixteen letters that stand for the bytes. Read once; after that size and date say whether it has to be read again."""
    s, name = os.stat(file), os.path.abspath(file)
    row = _known().get(name)
    if row and row[0] == s.st_size and row[1] == s.st_mtime_ns:
        return row[2]
    h = hashlib.sha1()
    with open(file, 'rb') as f:
        while True:
            block = f.read(1 << 22)
            if not block:
                break
            h.update(block)
    _known()[name] = [s.st_size, s.st_mtime_ns, h.hexdigest()[:16]]
    return h.hexdigest()[:16]


def remember_files():
    if _files is not None:
        write_json(FILES, _files)


def write_json(path, value):
    """Whole or not at all: an editor that crashes while it writes must not leave half a list."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + '.new', 'w', encoding='utf-8') as f:
        json.dump(value, f, sort_keys=True)
    os.replace(path + '.new', path)


# ================================================================ how far
_place = ''


def place(text):
    """What comes before every line, such as 'Step 3 of 13 before you can play. '. Set by build_all.py."""
    global _place
    _place = text
    say('')


def say(text):
    try:
        os.makedirs(WORK, exist_ok=True)
        with open(os.path.join(WORK, 'progress.txt'), 'w', encoding='utf-8') as f:
            f.write(_place + text + '\n')
    except OSError:
        pass


class Progress:
    """total: only what really has to be made, or the guess is wrong. work: how much each of them is, in any unit, when they differ much; in the order in which they come."""

    def __init__(self, what, total, work=None):
        self.what, self.total, self.done, self.last = what, total, 0, 0.0
        self.work = [max(float(w), .001) for w in work] if work and len(work) == total else [1.] * total
        # When each step ended, and how much was done by then.
        self.ends = [(time.time(), 0.)]
        if total:
            self.show()

    def step(self, count=1):
        before, self.done = self.done, min(self.done + count, self.total)
        self.ends.append((time.time(), self.ends[-1][1] + sum(self.work[before:self.done])))
        if time.time() - self.last > 3 or self.done == self.total:
            self.show()

    def left(self):
        """Seconds for the rest, or None when it is too early to say. Only the last steps count: the first ones are often of another kind."""
        steps = len(self.ends) - 1
        if self.done >= self.total or steps < min(3, self.total):
            return None
        then, was = self.ends[-1 - min(steps, max(12, self.total // 10))]
        now, have = self.ends[-1]
        # Since the last step ended time has gone on as well.
        return max((now - then) / max(have - was, .001) * sum(self.work[self.done:]) - (time.time() - now), 0.)

    def text(self):
        text, left = '%s: %d of %d' % (self.what, self.done, self.total), self.left()
        if left is not None:
            minutes = int(left // 60) + 1  # rather a little too much than too little
            text += ', less than a minute for the rest of them' if left < 45 else ', about %d minute%s for the rest of them' % (minutes, '' if minutes == 1 else 's')
        return text

    def show(self):
        self.last = time.time()
        say(self.text())


# ================================================================ where the time goes
_spent, _inside = {}, []


@contextlib.contextmanager
def timed(what):
    """Adds up seconds. What is timed inside of it counts there and not here as well."""
    start = time.time()
    _inside.append(0.)
    try:
        yield
    finally:
        whole = time.time() - start
        _spent[what] = _spent.get(what, 0.) + whole - _inside.pop()
        if _inside:
            _inside[-1] += whole


def spent():
    """One line with what was timed since the last time this was asked, the most first."""
    text = ', '.join('%s %.0f s' % (what, seconds) for what, seconds in sorted(_spent.items(), key=lambda row: -row[1]) if seconds >= .5)
    _spent.clear()
    return text or 'nothing that takes time'
