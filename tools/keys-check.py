#!/usr/bin/env python3
"""The keys of the game (BCInputSubsystem.cpp): only keys that every computer has and everybody finds, nothing twice, the pages up to date, and no text that names a key by hand.
A text gets the name from the table: GetKeyLabel(BCInput::Map) or "{Map}" in a hint, "[...]" around it. Otherwise it is wrong as soon as somebody changes the key, or holds a gamepad."""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = ROOT + '/unreal/BonnieClyde/Source'
sys.path.insert(0, ROOT + '/tools/ui-shots')
import keys  # noqa: E402

BAD = {'BackSpace', 'Delete', 'Insert', 'Home', 'End', 'PageUp', 'PageDown', 'NumLock', 'ScrollLock', 'Pause', 'RightControl', 'LeftCommand', 'RightCommand', 'LeftControl'} | {f'F{n}' for n in range(1, 13)}
# "Press E", "hold Space", "[Tab]", and names of keys that are never an ordinary word.
WORDS = r'Esc|Escape|Tab|Space|Spacebar|Enter|Return|Shift|Ctrl|Alt|Option|Backspace|Delete|[A-Z]|[0-9]|F[0-9]+'
HAND = re.compile(r'\b(?:[Pp]ress|[Hh]old|[Tt]ap)(?: the)? (?:' + WORDS + r')\b(?!\'|-| [a-z]+ing)|\[(?:' + WORDS + r')\]|\bBackspace\b|\bEsc\b')
# These read fixed keys themselves, which nobody can change, and say so beside their picture.
OWN = ('BCMinigames/', 'BCUI/Private/BCPagePhoto.cpp', 'BCUI/Private/BCUISubsystem.cpp:GetKeyLabel', 'BCSandbox/')
TESTS = re.compile(r'(Test|Check|Tour|Soak|Passes|Commands)\w*\.cpp$')
wrong = []


def table():
    text = open(SOURCE + '/BCCore/Private/BCInputSubsystem.cpp').read()
    extra = set(re.findall(r'\w+', re.search(r'TSet<FName> Extra = \{(.*?)\}', text, re.S)[1].replace('BCInput::', '')))
    rows = keys.bindings()
    seen = {}
    for binding, pad, key, context, change in rows:
        if key in BAD or key.startswith('NumPad'):
            wrong.append(f'the key table: {binding} is on {key}')
        action = binding.split('.')[0]
        off = action in extra or (action == 'Horn' and not pad) or binding.endswith('.Key')
        # Common is active together with everything but a menu, the weapons with feet and car.
        for other in {'Common': ('Common', 'Foot', 'Weapon', 'Vehicle'), 'Weapon': ('Common', 'Foot', 'Weapon', 'Vehicle'), 'Foot': ('Common', 'Foot', 'Weapon'), 'Vehicle': ('Common', 'Weapon', 'Vehicle'), 'Menu': ('Menu',)}.get(context, ()):
            before = seen.get((other, pad, key))
            if before and before[0].split('.')[0] != action and not (off and before[1]) and not off and not before[1]:
                wrong.append(f'the key table: {key} is {before[0]} and {binding} at the same time')
        seen[(context, pad, key)] = (binding, off)
    names = {b for b, *_ in rows} | {b.split('.')[0] for b, *_ in rows}
    page = open(SOURCE + '/BCUI/Private/BCPageKeys.cpp').read()
    shown = {n for row in re.findall(r'\{ TEXT\("[^"]+"\), TEXT\("([\w. ]+)"\) \}', page) for n in row.split()}
    for n in sorted(shown - names):
        wrong.append(f'BCPageKeys.cpp: there is no {n}')
    for n in sorted(extra - {s.split('.')[0] for s in shown}):
        wrong.append(f'BCPageKeys.cpp: the extra key {n} stands nowhere, so nobody can know of it')
    side = open(SOURCE + '/BCUI/Private/BCUINow.cpp').read()
    for row in re.findall(r'\{ TEXT\("[^"]+"\), TEXT\("([\w. ]+)"\), Side', side):
        for n in row.split():
            if n not in names or n.split('.')[0] in extra:
                wrong.append(f'BCUINow.cpp: the list at the side has {n}, ' + ('which is turned off' if n in names else 'which does not exist'))
    return names, extra


def texts(names, extra):
    for folder, _, files in os.walk(SOURCE):
        for name in files:
            path = os.path.relpath(os.path.join(folder, name), SOURCE)
            if not name.endswith(('.cpp', '.h')) or TESTS.search(name) or path.startswith(OWN):
                continue
            for number, line in enumerate(open(os.path.join(folder, name), encoding='utf-8'), 1):
                for text in re.findall(r'TEXT\("((?:[^"\\]|\\.)*)"\)|NSLOCTEXT\([^;]*?"((?:[^"\\]|\\.)*)"\)', line):
                    text = text[0] or text[1]
                    if ' ' in text and HAND.search(text):
                        wrong.append(f'{path}:{number}: a key by hand: "{HAND.search(text)[0]}" in "{text[:90]}"')
                    for key in re.findall(r'\{([A-Z]\w+(?:\.\w+)?)\}', text):
                        if 'BCUI/' in path and key not in names:
                            wrong.append(f'{path}:{number}: there is no key {{{key}}}')
                        elif 'BCUI/' in path and key.split('.')[0] in extra and 'HasKey(' not in line and 'HasKey(' not in previous:
                            wrong.append(f'{path}:{number}: {{{key}}} is one of the extra keys: ask HasKey first')
                previous = line
    data = ROOT + '/unreal/BonnieClyde/Content/Data'

    def walk(value):
        if isinstance(value, str):
            yield value
        elif isinstance(value, dict):
            for v in value.values():
                yield from walk(v)
        elif isinstance(value, list):
            for v in value:
                yield from walk(v)
    sure = re.compile(r'\[(?:E|F|Q|R|Esc|Tab|Space|Shift|Enter|Return)\]|\b(?:[Pp]ress|[Hh]old|[Tt]ap) (?:[B-HJ-Z]|Esc|Tab|Space|Shift|Enter|Backspace)\b(?!\.)|\bBackspace\b')
    for name in ('missions.json', 'encounters.json', 'items.json', 'about.json'):
        if os.path.exists(f'{data}/{name}'):
            for text in walk(json.load(open(f'{data}/{name}', encoding='utf-8'))):
                if ' ' in text and sure.search(text):
                    wrong.append(f'{name}: a key by hand: "{text[:90]}"')


if __name__ == '__main__':
    texts(*table())
    card = subprocess.run([sys.executable, ROOT + '/tools/ui-shots/keys_card.py', '--check'], capture_output=True, text=True)
    if card.returncode:
        wrong.append((card.stderr or card.stdout).strip())
    print('\n'.join(wrong + [f'{len(wrong)} found.' if wrong else f'{len(keys.table())} keys, nothing wrong']))
    sys.exit(bool(wrong))
