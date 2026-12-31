#!/usr/bin/env python3
"""Scripts that run on a Mac: Bash 3.2 from 2007 and the BSD tools. Neither is here, and bash -n of a new Bash sees nothing wrong with them, so this looks for what is known to fail.
    python3 tools/mac-scripts.py [files]      all .sh and .command files of the repository without names. Exit code 1 when something was found.
A line that is meant for Linux only, or that asks first whether the tool is there, ends with: # not on a Mac"""
import re
import subprocess
import sys

BAD = [
    # Bash after 3.2
    (r'\b(mapfile|readarray)\b', 'Bash 4: while IFS= read -r line; do ...; done < <(...)'),
    (r'\b(declare|local|typeset)\s+-[a-zA-Z]*[Agn]', 'Bash 4: no lists by name, no -g, no -n'),
    (r'\$\{[A-Za-z_]\w*(\[[^]]*\])?(,|\^)', "Bash 4: tr '[:upper:]' '[:lower:]'"),
    (r'\$\{[A-Za-z_]\w*@[A-Za-z]\}', 'Bash 4.4'),
    (r'\$\{[A-Za-z_]\w*\[-\d', 'Bash 4.3: no counting from the end of a list'),
    (r'\|&|&>>', 'Bash 4: 2>&1 |, >> file 2>&1'),
    (r';;&|;&(?!&)', 'Bash 4'),
    (r'\bwait\s+-[np]\b|\bcoproc\b|\bBASHPID\b|\bEPOCH(SECONDS|REALTIME)\b|\bglobstar\b|\binherit_errexit\b|\blastpipe\b', 'Bash 4 or 5'),
    (r'\bprintf\s[^|;]*%\([^)]*\)T', 'Bash 4.2: date +...'),
    (r'\bread\b[^|;]*\s-t\s*0?\.\d', 'Bash 4: whole seconds only'),
    # GNU tools
    (r'\breadlink\s+-[a-zA-Z]*[fem]', 'older Macs do not know it: cd "$(dirname ...)" && pwd'),
    (r'(^|[;&|(]\s*|\b(do|then|else|nice|exec)\s+)(timeout|tac|shuf|nproc|setsid|md5sum|sha1sum|sha256sum|numfmt|free|flock|ionice)\s', 'not on a Mac (shasum -a 256, sysctl -n hw.ncpu, tail -r)'),
    (r'\bstat\s+(-c|--)', 'GNU: stat -f %m, or date -r file +%s'),
    (r'\bdate\s+(-u\s+)?(-d|--)|\bdate\b[^|;)]*\+[^\s|;)]*%[Ns]?N', 'GNU: date -r <seconds> +...; there is no %N'),
    (r'\bsed\s+(-[a-zA-Z]*\s+)*-[a-zA-Z]*i(?!\s*(\'\'|""))[a-zA-Z.]*\s', "BSD: sed -i '' ..., which GNU does not take: write to a new file"),
    (r'''\bsed\s+(?!-[a-zA-Z]*E)[^|;]*\\[+?|]''', 'BSD: sed -E and + ? | without a backslash'),
    (r'\bsed\b[^|;]*\\[swSWbt]', 'BSD: [[:space:]], and a real tab'),
    (r'\bgrep\s+(-[a-zA-Z]+\s+)*-[a-zA-Z]*P', 'GNU: no -P'),
    (r'''\bgrep\s+(?!(-[a-zA-Z]+\s+(\d+\s+)?)*-[a-zA-Z]*[EF])[^|]*("[^"]*\\\|[^"]*"|'[^']*\\\|[^']*')''', 'not every grep of a Mac knows \\|: grep -E "a|b"'),
    (r'\bxargs\s[^|;]*(-r\b|-d\b|--)', 'GNU'),
    (r'\bfind\b[^|;]*\s-(printf|regextype|readable|executable|newermt)\b', 'GNU'),
    (r'\bcp\s+[^|;]*(--|-[a-zA-Z]*u\b)', 'GNU'),
    (r'\bcp\s+-[a-zA-Z]*c', None),
    (r'\b(head|tail)\s+(-n\s*|-c\s*)-\d.*\bhead\b|\bhead\s+-[nc]\s*-', 'BSD: head does not count from the end'),
    (r'\bdu\s+-[a-zA-Z]*b|\bdf\s+-[a-zA-Z]*[BT]|\bls\s+[^|;]*--|\btouch\s+(-d|--)|\bln\s+-[a-zA-Z]*r|\bmv\s+-[a-zA-Z]*[tT]\b|\bbase64\s+-w|\bsort\s+-[a-zA-Z]*R', 'GNU'),
    (r'\bmktemp\s+(--|-p)', 'GNU: mktemp -d "$FOLDER/XXXXXX"'),
    (r'\bawk\b.*\b(gensub|strftime|systime|asorti?)\s*\(', 'gawk'),
    (r'\becho\s+-[a-zA-Z]*e\b', 'not the same everywhere: printf'),
]


def substitutions(text):
    """What Bash 3.2 takes for the inside of $( ): it only counts brackets."""
    for m in re.finditer(r'\$\((?!\()', text):
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += (text[i] == '(') - (text[i] == ')')
            i += 1
        yield m.start(), text[m.end():i]


def look(name):
    with open(name, encoding='utf-8') as file:
        text = file.read()
    found = []
    for start, inside in substitutions(text):
        if re.search(r'(^|[;&|]|\bdo|\bthen)\s*case\s[^;]*\sin\s', inside):
            found.append((text.count('\n', 0, start) + 1, 'case inside of $( ): Bash 3.2 takes the bracket after the pattern for its end'))
    careful = re.search(r'^\s*set\s+-[a-z]*u', text, re.M)
    empty = set(re.findall(r'(?:^|[\s;])([A-Za-z_]\w*)=\(\)', text)) if careful else set()
    for number, line in enumerate(text.split('\n'), 1):
        if line.lstrip().startswith('#') or line.rstrip().endswith('# not on a Mac'):
            continue
        for pattern, advice in BAD:
            if advice and re.search(pattern, line):
                found.append((number, advice))
        if 'cp -c' in line and '||' not in line:
            found.append((number, 'cp -c fails on a disk that is not APFS: say what happens then, with ||'))
        for one in empty:
            if re.search(r'(?<!\+)"\$\{' + one + r'\[@\]\}"', line) and '[@]+' not in line:
                found.append((number, 'with set -u an empty list is an error in Bash 3.2: ${%s[@]+"${%s[@]}"}' % (one, one)))
    return sorted(set(found))


def main():
    names = sys.argv[1:] or [n for n in subprocess.run(['git', 'ls-files', '-co', '--exclude-standard', '*.sh', '*.command'], capture_output=True, text=True).stdout.splitlines()]
    bad = 0
    for name in names:
        try:
            for number, words in look(name):
                bad += 1
                print('%s:%d: %s' % (name, number, words))
        except FileNotFoundError:
            pass
    print('%d scripts for the Mac, %d places that fail there' % (len(names), bad))
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
