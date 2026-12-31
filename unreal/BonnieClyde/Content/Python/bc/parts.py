"""An import in several parts: when this editor has made many things, or holds much memory, it stops by itself and the next one goes on where it stopped.
On 31 December 2026 one editor had grown to 80 GB after about 1,000 models and made one a minute, because the computer swapped.

Scripts/editor_until.sh and build.sh open the next editor. They set BC_RESTART=1; without that nothing ever stops here, as in an editor that somebody has opened by hand.
    parts.done()                 after each thing that is finished: raises Again when it is time. Never inside of a try that catches BaseException
    parts.failed(key, text)      this one is not tried again by the next editor, or an import with 300 broken models would never end
    parts.seen(key)              the same for things that leave no note of their own
    parts.Progress(...)          keep.Progress that goes on counting
BC_EDITOR_MODELS (280) and BC_EDITOR_GB (24, or half the memory of the computer): after how many things, and at how many gigabytes."""
import ctypes
import json
import os
import time

import unreal
from bc import keep

FILE = os.path.join(keep.WORK, 'again.json')
MOST = max(1, int(os.environ.get('BC_EDITOR_MODELS') or 280))
# So many at least, or a computer that is full of other programs would open an editor for each model.
LEAST = 20


class Again(BaseException):
    """Not a fault: this editor has done its part. Not an Exception, so that the many places that go on after a fault let it through."""


_before, _made, _looked, _gb = None, 0, 0.0, 0.0
_now = dict(counts={}, failed={}, seen=[])


def before():
    """What the editor before this one has left: done, broken, texts (steps), counts, failed, seen. Empty when this is the first."""
    global _before
    if _before is None:
        try:
            with open(FILE, encoding='utf-8') as f:
                _before = json.load(f)
        except (OSError, ValueError):
            _before = {}
        # Read once. After a crash the next editor must not believe it a second time.
        if os.path.exists(FILE):
            os.remove(FILE)
        for k, empty in _now.items():
            _now[k] = _before.get(k) or empty
    return _before


def leave(**steps):
    """For the next editor. Its being there tells Scripts/editor_until.sh to open one."""
    before()
    keep.write_json(FILE, dict(_now, **steps))


def failed(key, text):
    before()
    _now['failed'][key] = str(text)


def failures(prefix):
    before()
    return {key: text for key, text in _now['failed'].items() if key.startswith(prefix)}


def seen(key):
    before()
    _now['seen'].append(key)


def was_seen():
    before()
    return set(_now['seen'])


def computer_gb():
    try:
        return os.sysconf('SC_PHYS_PAGES') * os.sysconf('SC_PAGE_SIZE') / 2 ** 30
    except (AttributeError, OSError, ValueError):
        return 0.0


def limit_gb():
    if os.environ.get('BC_EDITOR_GB'):
        return float(os.environ['BC_EDITOR_GB'])
    return min(24.0, computer_gb() * 0.5 or 24.0)


def memory_gb():
    """What this process holds, also what the system has compressed or written to the disk: the number that Activity Monitor calls Memory. 0 when nobody can say."""
    try:
        # Mac: struct rusage_info_v0 is 16 bytes of name and then numbers of 8 bytes; the eighth is ri_phys_footprint.
        numbers = (ctypes.c_uint64 * 32)()
        if ctypes.CDLL(None).proc_pid_rusage(os.getpid(), 0, ctypes.byref(numbers)) == 0:
            return numbers[2 + 7] / 2 ** 30
    except (AttributeError, OSError, TypeError):
        pass
    try:
        with open('/proc/self/status', encoding='ascii') as f:
            return sum(int(line.split()[1]) for line in f if line.startswith(('VmRSS', 'VmSwap'))) / 2 ** 20
    except OSError:
        return 0.0


def done():
    """One more thing is finished, or has failed for good. Raises Again when the rest is for another editor."""
    global _made, _looked, _gb
    before()
    _made += 1
    if time.time() - _looked > 5 or _made % 10 == 0:
        _looked, _gb = time.time(), memory_gb()
    if _made % 50 == 0:
        unreal.log('parts: %d things in this editor, %.1f GB' % (_made, _gb))
    if os.environ.get('BC_RESTART') != '1':
        return
    limit = limit_gb()
    if _made >= MOST or _gb > limit and _made >= LEAST or _gb > 2 * limit:
        raise Again('%d things in this editor, which holds %.1f GB of memory. The next editor goes on from here' % (_made, _gb))


class Progress(keep.Progress):
    """work: only of what is left."""

    def __init__(self, what, total, work=None):
        before()
        have = int(_now['counts'].get(what, 0))
        super().__init__(what, total + have, [1.] * have + list(work) if work and len(work) == total else None)
        if have:
            self.done = min(have, self.total)
            self.show()
        self._note()

    def _note(self):
        # Finished lists begin at nothing again: another step may use the same words.
        if self.done < self.total:
            _now['counts'][self.what] = self.done
        else:
            _now['counts'].pop(self.what, None)

    def step(self, count=1):
        super().step(count)
        self._note()
