#!/usr/bin/env python3
"""Inside a member function the names of the class come before those of `using namespace X;`. A constant of X with the name of a member (Shot, Opening) then does not compile.
Finds these in unreal/BonnieClyde/Source:     python3 tools/unreal-hidden.py [folder]     Twice on 31 December 2026 a Mac had to tell us."""
import glob, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Source')
read = lambda path: re.sub(r'/\*.*?\*/|//[^\n]*', '', open(path, encoding='utf-8').read(), flags=re.S)


def members():
    """class -> the names of its functions and variables"""
    out = {}
    for path in glob.glob(SOURCE + '/**/*.h', recursive=True):
        text = read(path)
        for found in re.finditer(r'\bclass\s+(?:\w+_API\s+)?(\w+)[^;{]*\{', text):
            depth, flat, at = 1, '', found.end()
            while depth and at < len(text):
                depth += {'{': 1, '}': -1}.get(text[at], 0)
                flat += text[at] if depth == 1 else ''
                at += 1
            out.setdefault(found[1], set()).update(re.findall(r'\b(\w+)\s*\(', flat), re.findall(r'\b(\w+)\s*(?:=[^;]*|\[[^\]]*\])?;', flat))
    return out


def main():
    known, bad = members(), 0
    for path in glob.glob(SOURCE + '/**/*.cpp', recursive=True):
        text, spaces = read(path), {}
        for found in re.finditer(r'^namespace (\w+)\s*\n\{(.*?)^\}', text, flags=re.S | re.M):
            names = spaces.setdefault(found[1], set())
            names.update(re.findall(r'^\t(?:static |inline |constexpr |const )*[\w:<>*&, ]+?[ *&](\w+)\s*(?:\[\w*\])?\s*(?:=|\(|\{)', found[2], flags=re.M), re.findall(r'^\tstruct (\w+)', found[2], flags=re.M))
        for found in re.finditer(r'^[\w:<>*& ]*?\b(\w+)::~?\w+\([^\n]*\)[^\n]*\n\{(.*?)^\}', text, flags=re.S | re.M):
            for space in re.findall(r'using namespace (\w+);', found[2]):
                for name in sorted(spaces.get(space, set()) & known.get(found[1], set())):
                    if re.search(r'(?<![\w:.>])' + name + r'\b', found[2]):
                        bad += 1
                        print('%s: %s::%s is hidden by a member of %s; write %s::%s, or this-> when the member is meant' % (os.path.relpath(path, SOURCE), space, name, found[1], space, name))
    print('%d hidden' % bad)
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
