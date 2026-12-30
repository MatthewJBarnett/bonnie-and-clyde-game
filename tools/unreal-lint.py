#!/usr/bin/env python3
"""Reads all Unreal C++ of the game and reports what the compiler, or the first start, would stumble over.

  python3 tools/unreal-lint.py            everything, by module
  python3 tools/unreal-lint.py BCLaw BCUI only these
  --json                                  for scripts

It knows nothing about the engine: it checks our own code against itself and against the lessons in docs/UNREAL.md.
  include     "BC..." or Interfaces/... that does not exist or that lies in a module the Build.cs does not list
  module      engine headers whose module is missing from Build.cs (a short list: the ones that went wrong before)
  tag         gameplay tags in the code that neither Config/Tags/*.ini nor C++ defines, and tags listed twice
  twice       the same class, struct or enum name in two modules, and FBCx beside EBCx without a ScriptName
  interface   a call of a function that no interface of that name has, or with an impossible number of arguments
  implement   a class that does not implement every pure function of its interfaces, or marks an unknown one as override
  define      functions declared in a class of ours that are defined nowhere
  shadow      a local or parameter in a function body with the name of a member of the same class
  lesson      int8 or uint16 in Blueprint, missing PushModel or GameplayTagContainer include, block comment inside a comment, unwrapped GetPawn in a ?:
  service     class paths in ini files and RegisterService that name no class of ours
  python      syntax of Content/Python
Exit code 1 when anything was found."""
import ast, collections, json, os, re, sys

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'unreal', 'BonnieClyde')
SOURCE = os.path.join(ROOT, 'Source')
found = collections.defaultdict(list)
seen = set()


def report(module, kind, path, line, text):
    key = (module, kind, path, text)
    if key not in seen:
        seen.add(key)
        found[module].append((kind, os.path.relpath(path, SOURCE) if path.startswith(SOURCE) else os.path.relpath(path, ROOT), line, text))


def blank(text):
    """Comments and strings become spaces; every character keeps its place."""
    out, i, n = list(text), 0, len(text)
    def wipe(a, b):
        for k in range(a, min(b, n)):
            if out[k] != '\n':
                out[k] = ' '
    while i < n:
        two = text[i:i + 2]
        if two == '//':
            j = text.find('\n', i); j = n if j < 0 else j
            wipe(i, j); i = j
        elif two == '/*':
            j = text.find('*/', i + 2); j = n if j < 0 else j + 2
            wipe(i, j); i = j
        elif text[i] == '"':
            j = i + 1
            while j < n and text[j] != '"' and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            wipe(i + 1, j); i = j + 1
        elif text[i] == "'" and (i == 0 or not text[i - 1].isalnum()):
            j = i + 1
            while j < n and text[j] != "'" and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            wipe(i + 1, j); i = j + 1
        else:
            i += 1
    return ''.join(out)


def line_of(text, at):
    return text.count('\n', 0, at) + 1


def match(text, at, a='{', b='}'):
    """Index after the bracket that closes the one at `at`."""
    depth = 0
    for i in range(at, len(text)):
        if text[i] == a:
            depth += 1
        elif text[i] == b:
            depth -= 1
            if depth == 0:
                return i + 1
    return len(text)


def split(args):
    parts, depth, now = [], 0, ''
    for c in args:
        if c in '(<[{':
            depth += 1
        elif c in ')>]}':
            depth -= 1
        if c == ',' and depth == 0:
            parts.append(now); now = ''
        else:
            now += c
    if now.strip():
        parts.append(now)
    return [p.strip() for p in parts]


def split_call(args):
    """Arguments of a call: < and > are mostly comparisons there, so only template arguments directly behind a name count."""
    args = re.sub(r'(\w)<([\w:\s\*&,]*)>(?=\s*[({:])', lambda m: m.group(1) + '_' * (len(m.group(2)) + 2), args)
    parts, depth, now = [], 0, ''
    for c in args.replace('->', '..'):
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        if c == ',' and depth == 0:
            parts.append(now); now = ''
        else:
            now += c
    if now.strip():
        parts.append(now)
    return parts


class File:
    def __init__(self, module, path):
        self.module, self.path = module, path
        with open(path, encoding='utf-8') as f:
            self.raw = f.read()
        self.code = blank(self.raw)


modules = sorted(m for m in os.listdir(SOURCE) if os.path.isdir(os.path.join(SOURCE, m)))
files, headers = [], collections.defaultdict(list)
builds = {}
for module in modules:
    for folder, _, names in os.walk(os.path.join(SOURCE, module)):
        for name in names:
            path = os.path.join(folder, name)
            if name.endswith(('.h', '.cpp', '.inl')):
                file = File(module, path)
                files.append(file)
                if name.endswith(('.h', '.inl')):
                    headers[re.sub(r'.*?/(Public|Private)/', '', path[len(SOURCE):])].append(file)
            elif name.endswith('.Build.cs'):
                builds[module] = set(re.findall(r'"(\w+)"', open(path).read()))

# ---------------------------------------------------------------- includes and modules
NEEDS = {  # header -> module
    'InputCoreTypes.h': 'InputCore', 'EnhancedInputComponent.h': 'EnhancedInput', 'EnhancedInputSubsystems.h': 'EnhancedInput', 'InputAction.h': 'EnhancedInput', 'InputActionValue.h': 'EnhancedInput',
    'EnhancedPlayerInput.h': 'EnhancedInput', 'InputMappingContext.h': 'EnhancedInput', 'Dom/JsonObject.h': 'Json', 'Serialization/JsonReader.h': 'Json', 'JsonObjectConverter.h': 'JsonUtilities', 'AIController.h': 'AIModule', 'NavigationSystem.h': 'NavigationSystem',
    'NavigationInvokerComponent.h': 'NavigationSystem', 'NiagaraComponent.h': 'Niagara', 'NiagaraFunctionLibrary.h': 'Niagara', 'AbilitySystemComponent.h': 'GameplayAbilities', 'Net/Core/PushModel/PushModel.h': 'NetCore',
    'Engine/DeveloperSettings.h': 'DeveloperSettings', 'Blueprint/UserWidget.h': 'UMG', 'CommonActivatableWidget.h': 'CommonUI', 'CommonInputSubsystem.h': 'CommonInput', 'Widgets/SCompoundWidget.h': 'Slate',
    'MotionWarpingComponent.h': 'MotionWarping', 'GroomComponent.h': 'HairStrandsCore', 'HAL/PlatformApplicationMisc.h': 'ApplicationCore', 'OnlineSubsystem.h': 'OnlineSubsystem', 'SocketSubsystem.h': 'Sockets', 'GameMapsSettings.h': 'EngineSettings',
    'CineCameraComponent.h': 'CinematicCamera', 'GameplayTagContainer.h': 'GameplayTags', 'WaterBodyActor.h': 'Water', 'Landscape.h': 'Landscape', 'PhysicsEngine/BodySetup.h': 'Engine', 'PhysicalMaterials/PhysicalMaterial.h': 'PhysicsCore',
    'MeshDescription.h': 'MeshDescription', 'StaticMeshAttributes.h': 'StaticMeshDescription', 'GameFramework/OnlineReplStructs.h': 'Engine', 'ChaosWheeledVehicleMovementComponent.h': 'ChaosVehicles'}
USES = [(re.compile(r'GetUniqueId\(\)|FUniqueNetId(Wrapper|Repl)'), 'CoreOnline'), (re.compile(r'\bMARK_PROPERTY_DIRTY'), 'NetCore'), (re.compile(r'\bEKeys::|\bFKey\b'), 'InputCore')]
for file in files:
    if file.module not in builds:
        continue
    listed = builds[file.module] | {file.module}
    # What BCCore exports comes along.
    via = listed | {'Core', 'CoreUObject', 'Engine', 'InputCore', 'EnhancedInput', 'GameplayTags', 'NetCore', 'PhysicsCore', 'Json', 'JsonUtilities'} if 'BCCore' in listed else listed
    for m in re.finditer(r'^[ \t]*#include "([^"]+)"', file.raw, re.M):
        name, line = m.group(1), line_of(file.raw, m.start())
        base = os.path.basename(name)
        if name.endswith('.generated.h'):
            if base != os.path.basename(file.path).replace('.h', '.generated.h'):
                report(file.module, 'include', file.path, line, f'{name} is not the generated header of this file')
            continue
        if re.match(r'(S?BC[A-Z]|Interfaces/BC)', name):
            owners = headers.get(name)
            if not owners:
                report(file.module, 'include', file.path, line, f'{name} does not exist')
            elif not any(o.module == file.module or (o.module in listed and '/Public/' in o.path) for o in owners):
                report(file.module, 'include', file.path, line, f'{name} belongs to {owners[0].module}, which this module cannot see')
        elif name in NEEDS and NEEDS[name] not in via and NEEDS[name] != 'Engine':
            report(file.module, 'module', file.path, line, f'{name} needs {NEEDS[name]} in Build.cs')
    for pattern, need in USES:
        m = pattern.search(file.code)
        if m and need not in via:
            report(file.module, 'module', file.path, line_of(file.code, m.start()), f'{m.group(0)} needs {need} in Build.cs')
    if re.search(r'\bMARK_PROPERTY_DIRTY', file.code) and 'Net/Core/PushModel/PushModel.h' not in file.raw:
        report(file.module, 'lesson', file.path, 1, 'uses MARK_PROPERTY_DIRTY without including Net/Core/PushModel/PushModel.h')
    m = re.search(r'\bFGameplayTag\b', file.code)
    if m and file.path.endswith('.h') and 'GameplayTagContainer.h' not in file.raw and 'NativeGameplayTags.h' not in file.raw and not re.search(r'(struct|class) FGameplayTag;', file.code):
        report(file.module, 'lesson', file.path, line_of(file.code, m.start()), 'FGameplayTag without #include "GameplayTagContainer.h"')

# ---------------------------------------------------------------- lessons
for file in files:
    for m in re.finditer(r'/\*(.*?)\*/', file.raw, re.S):
        if '/*' in m.group(1) and not re.search(r'//[^\n]*$', file.raw[:m.start()].split('\n')[-1]):
            report(file.module, 'lesson', file.path, line_of(file.raw, m.start()), '/* inside a comment')
    for m in re.finditer(r'UPROPERTY\(([^;\n]*Blueprint(?:Read|ReadWrite|ReadOnly|Assignable)[^;\n]*)\)\s*(?:mutable\s+)?(?:TArray<|TSet<)?(int8|uint16|int16|uint32|uint64)\b', file.code):
        report(file.module, 'lesson', file.path, line_of(file.code, m.start()), f'{m.group(2)} in a Blueprint property')
    for m in re.finditer(r'UFUNCTION\([^)]*Blueprint[^)]*\)\s*[^;{]*\b(int8|uint16|int16|uint32|uint64)\b', file.code):
        report(file.module, 'lesson', file.path, line_of(file.code, m.start()), f'{m.group(1)} in a Blueprint function')
    for m in re.finditer(r'\?[^;?\n]*:\s*[\w.>()-]*(?:->|\.)GetPawn\(\)', file.code):
        text = m.group(0)
        if 'nullptr :' not in text and not re.search(r'ToRawPtr\s*\([^)]*GetPawn', text):
            report(file.module, 'lesson', file.path, line_of(file.code, m.start()), 'a ? b : X->GetPawn(): wrap it in ToRawPtr')
    for m in re.finditer(r'\?\s*[\w.>()-]*->GetPawn\(\)\s*:(?!\s*nullptr)', file.code):
        report(file.module, 'lesson', file.path, line_of(file.code, m.start()), 'a ? X->GetPawn() : b: wrap it in ToRawPtr')
    if 'EPathFollowingRe' in file.code and 'Navigation/PathFollowingComponent.h' not in file.raw:
        report(file.module, 'lesson', file.path, 1, 'path-following results need Navigation/PathFollowingComponent.h')

# ---------------------------------------------------------------- types
TYPE = re.compile(r'\b(class|struct|enum class|enum)\s+(?:alignas\(\d+\)\s*)?(?:\w+_API\s+)?(\w+)\s*(?:final\s*)?(?::\s*([^{;]*?))?\s*\{')
types = collections.defaultdict(list)


class Type:
    pass


def members_of(body):
    """The body of a class with every inner block and every macro line emptied."""
    flat = []
    i = 0
    while i < len(body):
        if body[i] == '{':
            j = match(body, i)
            flat.append(';' if re.search(r'\)\s*(const|override|final|noexcept|\s)*$', ''.join(flat)[-200:]) else ' ')
            i = j
        else:
            flat.append(body[i]); i += 1
    return ''.join(flat)


def strip_macros(text):
    while True:
        m = re.search(r'\b(UPROPERTY|UFUNCTION|UE_DEPRECATED|GENERATED_BODY|UMETA|DECLARE_\w+|PRAGMA_\w+)\s*\(', text)
        if not m:
            return text
        end = match(text, m.end() - 1, '(', ')')
        text = text[:m.start()] + re.sub(r'[^\n]', ' ', text[m.start():end]) + text[end:]


def functions_in(flat):
    result = []
    for m in re.finditer(r'(?:^|[;}:])\s*((?:[\w:<>,\*&\s\[\]]|\((?=\s*\*))*?[\w>\*&]\s*[\s\*&])(~?\w+)\s*\(', flat):
        head, name = m.group(1), m.group(2)
        if name in ('if', 'for', 'while', 'switch', 'return', 'sizeof', 'decltype', 'operator') or re.search(r'\b(return|friend|typedef|using|new)\b', head):
            continue
        close = match(flat, m.end() - 1, '(', ')')
        tail = re.match(r'\s*(const)?\s*(noexcept)?\s*(override|final)?\s*(final)?\s*(=\s*(?:0|default|delete)|PURE_VIRTUAL\s*\([^;]*\))?\s*;?', flat[close:])
        args = flat[m.end():close - 1]
        if not flat[close:close + 200].strip().startswith((';', 'const', 'override', 'final', '=', 'PURE', 'noexcept', '')):
            continue
        parts = [] if args.strip() in ('', 'void') else split(args)
        result.append({'name': name, 'head': head.strip(), 'args': parts, 'const': bool(tail and tail.group(1)), 'override': bool(re.search(r'\b(override|final)\b', tail.group(0))) if tail else False,
                       'pure': bool(tail and tail.group(5) and re.sub(r'\s', '', tail.group(5)) == '=0'), 'body': False, 'at': m.start(2)})
    return result


for file in files:
    for m in TYPE.finditer(file.code):
        t = Type()
        t.kind, t.name, bases = m.group(1), m.group(2), m.group(3) or ''
        t.file, t.at = file, m.start()
        t.bases = re.findall(r'(?:public|protected|private)?\s*([\w:<>]+)', bases) if t.kind != 'enum class' else []
        end = match(file.code, m.end() - 1)
        t.body = file.code[m.end():end - 1]
        t.start = m.end()
        depth = file.code.count('{', 0, m.start()) - file.code.count('}', 0, m.start())
        t.nested = depth > 0
        t.local = file.path.endswith('.cpp')
        if not t.kind.startswith('enum'):
            t.flat = members_of(strip_macros(t.body))
            t.functions = functions_in(t.flat)
        types[t.name].append(t)

for name, all_of in types.items():
    outer = [t for t in all_of if not t.nested and not t.local]
    if len({t.file.path for t in outer}) > 1:
        for t in outer:
            report(t.file.module, 'twice', t.file.path, line_of(t.file.code, t.at), f'{name} is also in ' + ', '.join(sorted({os.path.basename(o.file.path) for o in outer} - {os.path.basename(t.file.path)}) or ['another module']))
    if name.startswith('EBC') and 'F' + name[1:] in types:
        a, b = all_of[0], types['F' + name[1:]][0]
        if not a.nested and not b.nested and not a.local and not b.local and all('BlueprintType' in x.file.raw[max(0, x.at - 160):x.at] or 'U' in x.file.raw[max(0, x.at - 160):x.at] for x in (a, b)):
            near = a.file.raw[max(0, a.at - 160):a.at] + b.file.raw[max(0, b.at - 160):b.at]
            if ('UENUM' in a.file.raw[max(0, a.at - 160):a.at] and 'USTRUCT' in b.file.raw[max(0, b.at - 160):b.at]) and 'ScriptName' not in near:
                report(b.file.module, 'twice', b.file.path, line_of(b.file.code, b.at), f'F{name[1:]} and {name} get one Python name: give one a ScriptName')


def find_type(name):
    here = [t for t in types.get(name, []) if not t.kind.startswith('enum')]
    return here[0] if here else None


def every_base(t, done=None):
    done = done if done is not None else []
    for base in t.bases:
        b = find_type(base)
        if b and b not in done:
            done.append(b)
            every_base(b, done)
    return done


# ---------------------------------------------------------------- interfaces: implementations and calls
def counts(function):
    optional = sum(1 for a in function['args'] if '=' in a)
    return len(function['args']) - optional, len(function['args'])


def parameter_type(text):
    text = re.sub(r'=.*', '', text)
    text = re.sub(r'\b(class|struct|enum)\s+', '', text).strip()
    m = re.match(r'(.*[\s&\*>])(\w+)$', text, re.S)
    if m and m.group(1).strip() not in ('const', 'unsigned'):
        text = m.group(1)
    return re.sub(r'\s+', '', re.sub(r'\bconst\b(?!.*[&\*])', '', text))


contracts = {n: t[0] for n, t in types.items() if re.match(r'(IBC\w+|UBC\w+(?:Base|Service))$', n) and not t[0].kind.startswith('enum') and '/Interfaces/' in t[0].file.path}
for name, all_of in types.items():
    for t in all_of:
        if t.kind.startswith('enum') or name in contracts:
            continue
        chain = [t] + every_base(t)
        wanted = [c for c in chain if c.name in contracts]
        if not wanted:
            continue
        own = {}
        for c in chain:
            if c.name not in contracts:
                for f in c.functions:
                    own.setdefault(f['name'], []).append(f)
        line = line_of(t.file.code, t.at)
        for c in wanted:
            for f in c.functions:
                if not f['pure'] and 'PURE_VIRTUAL' not in c.body[max(0, 0):]:
                    continue
                if not f['pure'] and not re.search(r'\b' + f['name'] + r'\s*\([^;]*PURE_VIRTUAL', c.body):
                    continue
                mine = own.get(f['name'], [])
                same = [g for g in mine if [parameter_type(a) for a in g['args']] == [parameter_type(a) for a in f['args']] and g['const'] == f['const']]
                if not same:
                    report(t.file.module, 'implement', t.file.path, line, f'{name} lacks {c.name}::{f["name"]}({", ".join(f["args"])}){" const" if f["const"] else ""}' + ('' if not mine else ': the one it has differs'))

by_function = collections.defaultdict(list)
for c in contracts.values():
    for f in c.functions:
        by_function[f['name']].append((c, f))

def scope_end(code, at):
    """Where a name declared at `at` ends: its block, or, inside if ( ) and parameter lists, the statement that follows with its else."""
    depth = round_ = 0
    for i in range(at, len(code)):
        c = code[i]
        if c == '(':
            round_ += 1
        elif c == ')':
            round_ -= 1
            if round_ < 0:
                end = i + 1
                while True:
                    m = re.compile(r'[^;{]*').match(code, end)
                    end = m.end()
                    end = match(code, end) if end < len(code) and code[end] == '{' else end + 1
                    m = re.compile(r'\s*else\b').match(code, end)
                    if not m:
                        return end
                    end = m.end()
        elif c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth < 0:
                return i
    return len(code)


# Variables whose type is one of our interfaces, then what is called on them.
ANY = re.compile(r'\b(\w+)(?:<[^;(){}]*>)?\s*[\*&]+\s*(?:const\s+)?(\w+)\s*(?==|\)|,|;|:)')
AUTO = re.compile(r'\bauto\s*[\*&]?\s*(\w+)\s*(?:=\s*(?:Cast<(\w+)>|(\w+)::Get\s*\()|=|:)')
for file in files:
    code = file.code
    # The nearest declaration above decides what a name is, whatever its type.
    known = collections.defaultdict(list)
    for m in ANY.finditer(code):
        known[m.group(2)].append((m.start(), m.group(1)))
    for m in AUTO.finditer(code):
        known[m.group(1)].append((m.start(), m.group(2) or m.group(3) or 'auto'))
    for spots in known.values():
        spots.sort()
    ends = {}

    def end_of(at):
        if at not in ends:
            ends[at] = scope_end(code, at)
        return ends[at]
    for m in re.finditer(r'(?<![.>\w])(\w+)->(\w+)\s*\(', code):
        above = [t for at, t in known.get(m.group(1), []) if at < m.start() < end_of(at)]
        if not above or not re.match(r'(IBC|UBC|ABC)', above[-1]):
            continue
        owners = {above[-1]}
        ours = [find_type(o) for o in owners]
        if not all(ours):
            continue
        chain = []
        whole = True
        for o in ours:
            more = [o] + every_base(o)
            chain += more
            for x in more:
                for b in x.bases:
                    if not find_type(b) and b not in ('UInterface',):
                        whole = False
        named = [f for c in chain for f in c.functions if f['name'] == m.group(2)]
        inline = any(re.search(r'\b' + m.group(2) + r'\s*(?:;|=|\()', c.body) for c in chain)
        line = line_of(code, m.start())
        if not named and not inline:
            if whole:
                report(file.module, 'interface', file.path, line, f'{"/".join(sorted(owners))} has no {m.group(2)}')
            continue
        if named and whole:
            args = code[m.end():match(code, m.end() - 1, '(', ')') - 1]
            number = len(split_call(args)) if args.strip() else 0
            if not any(counts(f)[0] <= number <= counts(f)[1] for f in named):
                report(file.module, 'interface', file.path, line, f'{m.group(2)} takes {" or ".join(str(counts(f)[1]) for f in named)} arguments, not {number}')

# ---------------------------------------------------------------- declared but not defined; shadowed members
definitions = collections.defaultdict(list)
DEFINE = re.compile(r'(?:^|\n)[^\n;{}#]*?\b(\w+)::(~?\w+)\s*\(')
for file in files:
    for m in DEFINE.finditer(file.code):
        close = match(file.code, m.end() - 1, '(', ')')
        after = re.match(r'\s*(?:const)?\s*(?:noexcept)?\s*(?::[^;{]*(?:\{[^{}]*\}[^;{]*)*)?\{', file.code[close:])
        if after:
            definitions[m.group(1), m.group(2)].append((file, m, close, close + after.end() - 1))
RPC = re.compile(r'UFUNCTION\(([^)]*\b(?:Server|Client|NetMulticast)\b[^)]*)\)\s*(?:virtual\s+)?void\s+(\w+)')
for name, all_of in types.items():
    for t in all_of:
        if t.kind.startswith('enum') or t.local:
            continue
        remote = {m.group(2): m.group(1) for m in RPC.finditer(t.body)}
        for f in t.functions:
            n = f['name']
            if f['pure'] or n.isupper() or n == name or n.startswith('~') and True:
                continue
            tail = t.body
            if n in remote:
                if (name, n + '_Implementation') not in definitions:
                    report(t.file.module, 'define', t.file.path, line_of(t.file.code, t.at), f'{name}::{n}_Implementation is missing')
                if 'WithValidation' in remote[n] and (name, n + '_Validate') not in definitions:
                    report(t.file.module, 'define', t.file.path, line_of(t.file.code, t.at), f'{name}::{n}_Validate is missing')
                continue
            if (name, n) in definitions or re.search(r'\b' + re.escape(n) + r'\s*\([^;{}]*(?:\{[^{}]*\})?[^;{}]*\)\s*(?:const)?\s*(?:noexcept)?\s*(?:override|final)?\s*(?::[^;{]*)?(?:\{|=\s*(?:default|delete|0)|PURE_VIRTUAL)', tail):
                continue
            if re.search(r'BlueprintImplementableEvent[^;]*\b' + re.escape(n) + r'\s*\(', t.body) or not f['head'] or f['head'] in ('explicit',):
                continue
            report(t.file.module, 'define', t.file.path, line_of(t.file.code, t.at), f'{name}::{n} is declared and not defined')

for (owner, function), all_of in definitions.items():
    t = find_type(owner)
    if not t:
        continue
    names = set()
    for c in [t] + every_base(t):
        flat, before = c.flat, None
        while flat != before:
            flat, before = re.sub(r'\([^()]*[^()\s][^()]*\)|\(\s+\)', '()', re.sub(r'\(\)(?=[^;]*\))', '', flat)), flat
        for m in re.finditer(r'[\w>\*&\]]\s+[\*&]?(\w+)\s*(?:\[[^\]]*\])?\s*(?:=[^;]*|:\s*\d+\s*)?;', flat):
            if not re.search(r'\)\s*(const|override)?\s*$', flat[:m.start(1)][-12:]):
                names.add(m.group(1))
    if {'AActor', 'APawn', 'ACharacter', 'APlayerController', 'AAIController', 'AGameModeBase', 'APlayerState', 'AGameStateBase'} & {b for c in [t] + every_base(t) for b in c.bases}:
        names |= {'Owner', 'Instigator', 'Tags', 'Children', 'RootComponent', 'InputComponent'}
    if any(b in ('APawn', 'ACharacter', 'AWheeledVehiclePawn') for c in [t] + every_base(t) for b in c.bases):
        names |= {'Controller'}
    if any(b in ('APlayerController', 'AAIController') for c in [t] + every_base(t) for b in c.bases):
        names |= {'PlayerState', 'Player', 'Pawn', 'Character'}
    names -= {'const', 'override', 'final'}
    if re.search(r'\bstatic\b[^;{}()]*\b' + re.escape(function.lstrip('~')) + r'\s*\(', t.body):
        # Clang does not mind it there: a static function has no members to hide.
        continue
    for file, m, close, opened in all_of:
        code = file.code
        parameters = [re.sub(r'=.*', '', a).strip() for a in split(code[m.end():close - 1])]
        for a in parameters:
            p = re.match(r'.*[\s&\*>](\w+)$', a, re.S)
            if p and p.group(1) in names:
                report(file.module, 'shadow', file.path, line_of(code, m.end()), f'{owner}::{function}: parameter {p.group(1)} hides a member')
        body = code[opened:match(code, opened)]
        for v in re.finditer(r'(?:^|[;{}(]|\bfor \()\s*(?:const\s+|static\s+|constexpr\s+)*(?!return\b|case\b|default\b|else\b|delete\b|case\b|goto\b|new\b|using\b|typename\b)([A-Za-z_][\w:]*(?:<[^;(){}]*>)?)(?:\s*(?:const\s*)?(?:\*+|&)\s*|\s+)(?:const\s+)?(\w+)\s*(?:=(?!=)|;|:(?!:)|\{|\[|\()', body):
            if v.group(2) in names and v.group(1) not in ('return', 'else', 'delete', 'struct', 'class', 'enum', 'typedef'):
                if re.search(r'\bstruct\s+\w+\s*\{[^}]*$', body[:v.start()]):
                    continue
                report(file.module, 'shadow', file.path, line_of(code, opened + v.start(2)), f'{owner}::{function}: local {v.group(2)} hides a member')

# ---------------------------------------------------------------- tags
listed_tags = collections.defaultdict(list)
for folder in (os.path.join(ROOT, 'Config', 'Tags'), os.path.join(ROOT, 'Config')):
    for name in sorted(os.listdir(folder)):
        if name.endswith('.ini') and (folder.endswith('Tags') or name == 'DefaultGameplayTags.ini'):
            for number, line in enumerate(open(os.path.join(folder, name), encoding='utf-8'), 1):
                m = re.match(r'\+?GameplayTagList=\(Tag="([^"]+)"', line)
                if m:
                    listed_tags[m.group(1)].append((os.path.join(folder, name), number))
parents = {'.'.join(t.split('.')[:k]) for t in listed_tags for k in range(1, len(t.split('.')) + 1)}
lower = {p.lower() for p in parents}
native = set()
for file in files:
    for m in re.finditer(r'UE_DEFINE_GAMEPLAY_TAG(?:_COMMENT|_STATIC)?\(\s*\w+\s*,\s*"([^"]+)"', file.raw):
        native.add(m.group(1))
native_parents = {'.'.join(t.split('.')[:k]).lower() for t in native for k in range(1, len(t.split('.')) + 1)}
for file in files:
    for m in re.finditer(r'"(BC\.(?:Event|State|Data|Tag|Status|Ability|Effect|Cue)\b[\w.]*)"', file.raw):
        tag = m.group(1).rstrip('.')
        if m.group(1).endswith('.'):
            continue
        if tag.lower() not in lower:
            # A tag defined in C++ (UE_DEFINE_GAMEPLAY_TAG) needs no entry.
            if tag.lower() not in native_parents:
                report(file.module, 'tag', file.path, line_of(file.raw, m.start()), f'{tag} exists nowhere')
for tag, places in listed_tags.items():
    if len(places) > 1:
        report('Config', 'tag', places[1][0], places[1][1], f'{tag} is listed {len(places)} times')

# ---------------------------------------------------------------- class paths
known_classes = {(t.file.module, re.sub(r'^[UAF]', '', n)) for n, all_of in types.items() for t in all_of}
places = [(f.module, f.path, f.raw) for f in files]
for folder, _, names in os.walk(os.path.join(ROOT, 'Config')):
    places += [('Config', os.path.join(folder, n), open(os.path.join(folder, n), encoding='utf-8').read()) for n in names if n.endswith('.ini')]
for module, path, text in places:
    for m in re.finditer(r'/Script/(BC\w+)\.(\w+)', text):
        if (m.group(1), m.group(2)) not in known_classes and m.group(1) in modules:
            report(module, 'service', path, line_of(text, m.start()), f'{m.group(0)} names no class')

for folder, _, names in os.walk(os.path.join(ROOT, 'Content', 'Python')):
    for name in names:
        if name.endswith('.py'):
            path = os.path.join(folder, name)
            try:
                ast.parse(open(path, encoding='utf-8').read())
            except SyntaxError as error:
                report('Python', 'python', path, error.lineno or 1, str(error))

only = [a for a in sys.argv[1:] if not a.startswith('-')]
if '--json' in sys.argv:
    print(json.dumps({m: f for m, f in found.items() if not only or m in only}, indent=1))
else:
    for module in sorted(found):
        if only and module not in only:
            continue
        print(f'{module}: {len(found[module])}')
        for kind, path, line, text in sorted(found[module]):
            print(f'  {kind:9} {path}:{line}  {text}')
    print('Nothing found.' if not found else f'{sum(len(f) for m, f in found.items() if not only or m in only)} found.')
sys.exit(1 if found else 0)
