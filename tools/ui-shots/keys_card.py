#!/usr/bin/env python3
"""docs/unreal/keys-card.md from the card of the game (BCPageKeys.cpp) and its key table (BCInputSubsystem.cpp). With --check: only says whether the page is up to date."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import keys
from slate import ROOT, UI

PAGE = ROOT + '/docs/unreal/keys-card.md'


def main():
    text = open(UI + '/BCPageKeys.cpp').read()
    bindings = {b for b, pad, key in keys.table()}
    out = ['# Keys', '', 'Made by `python3 tools/ui-shots/keys_card.py` from the key table of the game. In the game: Esc, then Keys; there it shows the keys as you have changed them.', '']
    # As they stand in the table of the page: what one has to know first.
    for array, title in sorted(re.findall(r'Column\(TEXT\("([^"]+)"\), (\w+)', text), key=lambda one: text.index('FKeyRow ' + one[1] + '[]')):
        rows = re.findall(r'\{ TEXT\("([^"]+)"\), TEXT\("([^"]+)"\) \}', re.search(r'FKeyRow ' + title + r'\[\] = \{(.*?)\n\t\};', text, re.S)[1])
        if len(rows) > 12:
            sys.exit(f'{array}: more than twelve lines')
        for what, names in rows:
            for name in names.split():
                if name not in bindings:
                    sys.exit(f'{array}, {what}: the key table has no {name}')
        out += [f'## {array.capitalize()}', '', '| | Mac | Windows | Gamepad |', '|---|---|---|---|']
        pads = {b for b, pad, key in keys.table() if pad}
        for what, names in rows:
            names = names.split()
            pad = [n if n in pads else n.split('.')[0] for n in names]
            pad = [keys.label(n, True) for n in dict.fromkeys(pad) if n in pads]
            out.append(f'| {what} | {" ".join(keys.label(n) for n in names)} | {" ".join(keys.label(n, mac=False) for n in names)} | {" ".join(pad) or "none"} |')
        out.append('')
    out += ['The extra keys do nothing until somebody turns them on: Esc, More keys. Settings, Controls, How you play, "Trackpad or keys only": F starts and stops aiming and is no key for cars, and while you aim, Space shoots. More in [keys.md](keys.md).', '']
    new = '\n'.join(out)
    if '--check' in sys.argv:
        sys.exit(0 if os.path.exists(PAGE) and open(PAGE).read() == new else 'docs/unreal/keys-card.md is old: python3 tools/ui-shots/keys_card.py')
    open(PAGE, 'w').write(new)


if __name__ == '__main__':
    main()
