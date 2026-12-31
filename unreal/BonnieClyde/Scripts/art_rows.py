#!/usr/bin/env python3
"""Rows over rows: python3 art_rows.py <folder with a fetched art branch> <SourceArt>

An art branch that lies over older ones (docs/unreal/art.json, "over") brings its models under the old names, and for them catalog_<anything>.json with only their rows.
Each row takes the place of the row of the same name, in whichever catalog of that folder it stands; rows with new names stay in the file of the branch.
A file called catalog.json is no such list: it replaces the older one as a whole, as every other file does. Nothing in SourceArt is written here: the changed catalogs are laid into the
fetched folder, from where second_mac.sh moves them. Prints how many rows were replaced."""
import json
import os
import re
import sys


def rows_of(data):
    """The list of rows inside of a catalog: the file itself, or its one list of named things ({"people": [...]})."""
    if isinstance(data, list):
        return data
    lists = [v for v in data.values() if isinstance(v, list) and v and all(isinstance(r, dict) for r in v)]
    return max(lists, key=len) if lists else None


def name_of(row):
    return row.get('name') or row.get('id')


def read(path):
    with open(path, encoding='utf-8') as file:
        return json.load(file)


def main(fetched, art):
    replaced = 0
    for here, _, files in os.walk(fetched):
        folder = os.path.join(art, os.path.relpath(here, fetched))
        for own in sorted(f for f in files if re.fullmatch(r'catalog_.*\.json', f)):
            new = read(os.path.join(here, own))
            rows = rows_of(new)
            if rows is None:
                continue
            names = {name_of(r): r for r in rows if name_of(r)}
            there = {f for f in (os.listdir(folder) if os.path.isdir(folder) else ()) if re.fullmatch(r'catalog.*\.json', f)} | {f for f in os.listdir(here) if f == 'catalog.json'}
            placed = set()
            for other in sorted(there - {own}):
                # What an earlier list of this branch has laid here already counts, and so does a whole new catalog.json.
                staged = os.path.join(here, other)
                old = read(staged if os.path.exists(staged) and not (other in files and other != 'catalog.json') else os.path.join(folder, other))
                list_ = rows_of(old)
                hits = [i for i, r in enumerate(list_ or ()) if name_of(r) in names]
                if hits:
                    for i in hits:
                        placed.add(name_of(list_[i]))
                        list_[i] = names[name_of(list_[i])]
                    write(staged, old)
                    replaced += len(hits)
            left = [r for r in rows if name_of(r) not in placed]
            # Where the rows stand inside of one catalog.json ({"people": [...]}), the scripts read only that file: newcomers go there too.
            whole = next((f for f in (os.path.join(here, 'catalog.json'), os.path.join(folder, 'catalog.json')) if os.path.exists(f)), None)
            if left and whole and isinstance(read(whole), dict):
                old = read(whole)
                rows_of(old).extend(left)
                write(os.path.join(here, 'catalog.json'), old)
                left = []
            before = os.path.join(folder, own)
            if os.path.exists(before):
                # The branch has been here before: what it no longer names stays.
                kept = [r for r in rows_of(read(before)) or () if name_of(r) not in names]
                left = kept + left
            if left or os.path.exists(before):
                rows[:] = left
                write(os.path.join(here, own), new)
            else:
                os.remove(os.path.join(here, own))
    print('%d rows of catalogs replaced' % replaced)


def write(path, data):
    with open(path, 'w', encoding='utf-8') as file:
        json.dump(data, file, indent=1, ensure_ascii=False)
        file.write('\n')


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
