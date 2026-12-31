"""Runs the C++ of the pages as it stands: a small interpreter for the plain style of BCUI. No types are checked; what is not C++ of ours comes from slate.py."""
import re

TOKEN = re.compile(r'''\s+|//[^\n]*|/\*.*?\*/|(?P<str>(?:TEXT\(\s*)?"(?:[^"\\]|\\.)*"(?:\s*\))?)|(?P<chr>TEXT\('(?:[^'\\]|\\.)'\)|'(?:[^'\\]|\\.)')|(?P<num>0x[0-9a-fA-F]+|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][-+]?\d+)?[fuUlL]*)|(?P<id>[A-Za-z_]\w*)|(?P<op>::|->|\+\+|--|<<=|>>=|&&|\|\||[-+*/%&|^=!<>]=|<<|\.\.\.|[-+*/%&|^~!=<>?:;,.(){}\[\]])''', re.S)


def tokens(text):
    text = re.sub(r'^[ \t]*#[^\n]*(?:\\\n[^\n]*)*', '', text, flags=re.M)
    out, at = [], 0
    while at < len(text):
        m = TOKEN.match(text, at)
        if not m:
            raise SyntaxError(text[at:at + 60])
        at = m.end()
        kind = m.lastgroup
        if not kind:
            continue
        word = m[0]
        if kind == 'str':
            word = re.search(r'"((?:[^"\\]|\\.)*)"', word, re.S)[1]
            word = re.sub(r'\\u([0-9a-fA-F]{4})', lambda x: chr(int(x[1], 16)), word).replace('\\n', '\n').replace('\\"', '"').replace('\\t', '\t').replace('\\\\', '\\')
            if out and out[-1][0] == 'str':
                out[-1] = ('str', out[-1][1] + word)
                continue
        elif kind == 'chr':
            kind, word = 'str', re.search(r"'(.*)'", word)[1]
        elif kind == 'num':
            low = word.lower()
            if low.startswith('0x'):
                word = int(low.rstrip('ul'), 16)
            else:
                real = '.' in low or 'e' in low or low.endswith('f')
                word = float(low.rstrip('ful')) if real else int(low.rstrip('ul'))
        out.append((kind, word))
    return out


class Return(Exception):
    def __init__(self, value):
        self.value = value


class Break(Exception):
    pass


class Continue(Exception):
    pass


class Ref:
    """A place that a function of the engine writes into."""
    def __init__(self, get, put):
        self.get, self.put = get, put


class Env:
    __slots__ = ('names', 'up')

    def __init__(self, up=None, names=None):
        self.up, self.names = up, names if names is not None else {}

    def find(self, name):
        env = self
        while env is not None:
            if name in env.names:
                return env.names
            env = env.up
        return None


class Obj:
    """An object of a class written in the pages."""
    def __init__(self, cls):
        self.cls = cls


class Class:
    def __init__(self, name, base):
        self.name, self.base, self.fields, self.methods, self.args, self.promised = name, base, [], {}, {}, {}


TYPES = {'int32', 'int64', 'uint8', 'uint32', 'float', 'double', 'bool', 'auto', 'void', 'TCHAR', 'int'}
CAST = {'static_cast', 'const_cast', 'reinterpret_cast'}
# Functions of the engine with results in their arguments: which ones.
OUT = {'SinCos': (0, 1), 'TryGetStringField': (1,), 'TryGetNumberField': (1,), 'TryGetObjectField': (1,), 'TryGetArrayField': (1,), 'TryGetBoolField': (1,), 'GetMissionView': (1,), 'GetWaypoint': (0,), 'GetItemInfo': (1,)}
BINARY = {'=': 1, '+=': 1, '-=': 1, '*=': 1, '/=': 1, '|=': 1, '%=': 1, '?': 2, '||': 3, '&&': 4, '|': 5, '^': 6, '&': 7, '==': 8, '!=': 8, '<': 9, '>': 9, '<=': 9, '>=': 9, '<<': 10, '>>': 10, '+': 11, '-': 11, '*': 12, '/': 12, '%': 12}


class Parser:
    def __init__(self, toks):
        self.t, self.i = toks, 0

    def peek(self, n=0):
        return self.t[self.i + n] if self.i + n < len(self.t) else ('end', None)

    def next(self):
        self.i += 1
        return self.t[self.i - 1]

    def at(self, word, n=0):
        k, w = self.peek(n)
        return k in ('op', 'id') and w == word

    def eat(self, word):
        if self.at(word):
            self.i += 1
            return True
        return False

    def need(self, word):
        if not self.eat(word):
            raise SyntaxError(f'{word} wanted, got {self.t[max(0, self.i - 12):self.i + 6]}')

    def skip(self, open_, close):
        """From an opening bracket to behind its end. Returns what is between."""
        self.need(open_)
        start, depth = self.i, 1
        while depth:
            k, w = self.next()
            if k == 'op':
                depth += (w == open_) - (w == close)
        return self.t[start:self.i - 1]

    # ---- types
    def type_end(self, i):
        """Index behind a type that begins at i, or None."""
        t = self.t
        while i < len(t) and t[i] in (('id', 'const'), ('id', 'static'), ('id', 'constexpr'), ('id', 'inline'), ('id', 'struct'), ('id', 'mutable')):
            i += 1
        if i >= len(t) or t[i][0] != 'id':
            return None
        i += 1
        while i < len(t):
            if t[i] == ('op', '::') and t[i + 1][0] == 'id':
                i += 2
            elif t[i] == ('op', '<'):
                depth, j = 0, i
                while j < len(t):
                    w = t[j]
                    if w[0] == 'op':
                        if w[1] == '<':
                            depth += 1
                        elif w[1] == '>':
                            depth -= 1
                        elif w[1] == '>>':
                            depth -= 2
                        elif w[1] not in ('::', ',', '*', '&', '(', ')'):
                            return None
                    elif w[0] != 'id' and w[0] != 'num':
                        return None
                    j += 1
                    if depth <= 0:
                        break
                i = j
            else:
                break
        while i < len(t) and t[i] in (('op', '*'), ('op', '&'), ('id', 'const')):
            i += 1
        return i

    def declaration(self):
        """Index of the name when a declaration begins here."""
        if self.peek()[0] != 'id' or self.peek()[1] in ('return', 'if', 'for', 'while', 'switch', 'case', 'break', 'continue', 'default', 'else', 'delete', 'new', 'this', 'do'):
            return None
        e = self.type_end(self.i)
        if e is None or e >= len(self.t) or self.t[e][0] != 'id' or e == self.i:
            return None
        after = self.t[e + 1] if e + 1 < len(self.t) else ('end', None)
        return e if after in (('op', '='), ('op', ';'), ('op', '('), ('op', '['), ('op', '{'), ('op', ','), ('op', ':')) else None

    # ---- statements
    def block(self):
        out = []
        while self.peek()[0] != 'end' and not self.at('}'):
            s = self.statement()
            if s:
                out.append(s)
        return ('block', out)

    def braces(self):
        self.need('{')
        b = self.block()
        self.need('}')
        return b

    def statement(self):
        k, w = self.peek()
        if w == '{' and k == 'op':
            return self.braces()
        if self.eat(';'):
            return None
        if k == 'id':
            if w == 'using' or w == 'typedef':
                while not self.eat(';'):
                    self.i += 1
                return None
            if w == 'return':
                self.i += 1
                e = None if self.at(';') else self.braced() if self.at('{') else self.expression()
                self.need(';')
                return ('return', e)
            if w in ('break', 'continue'):
                self.i += 1
                self.need(';')
                return (w,)
            if w == 'if':
                self.i += 1
                self.eat('constexpr')
                self.need('(')
                first = self.init_declaration()
                second = None
                if self.eat(';'):
                    second = self.expression()
                self.need(')')
                yes = self.statement()
                no = self.statement() if self.eat('else') else None
                return ('if', first, second, yes, no)
            if w == 'while':
                self.i += 1
                self.need('(')
                c = self.init_declaration()
                self.need(')')
                return ('for', None, c, None, self.statement())
            if w == 'for':
                self.i += 1
                self.need('(')
                if self.at(';'):
                    start = None
                else:
                    name = self.declaration()
                    if name is not None and self.t[name + 1] == ('op', ':'):
                        ref = ('op', '&') in self.t[self.i:name]
                        self.i = name + 2
                        what = self.braced() if self.at('{') else self.expression()
                        self.need(')')
                        return ('each', self.t[name][1], ref, what, self.statement())
                    start = self.init_declaration()
                self.need(';')
                cond = None if self.at(';') else self.expression()
                self.need(';')
                step = None if self.at(')') else self.expression(comma=True)
                self.need(')')
                return ('for', start, cond, step, self.statement())
            if w == 'switch':
                self.i += 1
                self.need('(')
                what = self.expression()
                self.need(')')
                self.need('{')
                rows = []
                while not self.eat('}'):
                    if self.eat('case'):
                        rows.append(('case', self.expression(2)))
                        self.need(':')
                    elif self.eat('default'):
                        self.need(':')
                        rows.append(('default', None))
                    else:
                        s = self.statement()
                        if s:
                            rows.append(('do', s))
                return ('switch', what, rows)
            if w == 'struct' and self.peek(2) == ('op', '{'):
                self.i += 1
                name = self.next()[1]
                body = self.skip('{', '}')
                self.need(';')
                return ('struct', name, fields_of(body))
        s = self.init_declaration()
        self.need(';')
        return s

    def init_declaration(self):
        name = self.declaration()
        if name is None:
            return ('do', self.expression())
        type_ = self.t[self.i:name]
        ref = ('op', '&') in type_ or ('op', '*') in type_
        words = [x[1] for x in type_ if x[0] == 'id' and x[1] not in ('const', 'static', 'constexpr', 'inline', 'mutable')]
        self.i = name
        rows = []
        while True:
            n = self.next()[1]
            array = False
            while self.at('['):
                inside = self.skip('[', ']')
                array = inside[0][1] if len(inside) == 1 and inside[0][0] == 'num' else True
            if self.eat('='):
                value = self.braced() if self.at('{') else self.expression()
                if array and value[0] == 'list':
                    value = ('rows', value[1])
            elif self.at('{'):
                value = ('make', words, self.braced()[1])
            elif self.at('('):
                self.need('(')
                value = ('make', words, self.arguments(')'))
            else:
                value = ('array', 0 if array is True else array) if array else ('null',) if [x for x in type_ if x != ('id', 'const')][-1] == ('op', '*') else ('make', words, [])
            rows.append((n, value, ref, words))
            if not self.eat(','):
                break
        return ('declare', rows)

    # ---- expressions
    def braced(self):
        self.need('{')
        return ('list', self.arguments('}'))

    def arguments(self, close):
        out = []
        while not self.eat(close):
            out.append(self.braced() if self.at('{') else self.expression())
            self.eat(',')
        return out

    def expression(self, least=0, comma=False):
        left = self.unary()
        while True:
            k, w = self.peek()
            if comma and self.eat(','):
                left = ('comma', left, self.expression(1))
                continue
            if k != 'op' or w not in BINARY or BINARY[w] < max(1, least):
                return left
            level = BINARY[w]
            self.i += 1
            if w == '?':
                yes = self.expression(1)
                self.need(':')
                left = ('?', left, yes, self.expression(1))
            elif level == 1:
                left = ('set', w, left, self.braced() if self.at('{') else self.expression(1))
            else:
                left = ('two', w, left, self.expression(level + 1))

    def unary(self):
        k, w = self.peek()
        if k == 'op' and w in ('!', '-', '+', '*', '&', '~', '++', '--'):
            self.i += 1
            return ('one', w, self.unary())
        if k == 'op' and w == '(':
            # A cast in the old way does not occur; brackets are brackets.
            self.i += 1
            e = self.expression(comma=True)
            self.need(')')
            return self.after(e)
        return self.after(self.atom())

    def atom(self):
        k, w = self.next()
        if k in ('str', 'num'):
            return ('is', w)
        if k == 'op' and w == '[':
            self.i -= 1
            return self.function()
        if k == 'op' and w == '::':
            return self.atom()
        if k != 'id':
            raise SyntaxError(f'{w} {self.t[max(0, self.i - 14):self.i + 4]}')
        if w in ('true', 'false'):
            return ('is', w == 'true')
        if w == 'nullptr':
            return ('is', None)
        if w == 'this':
            return ('this',)
        if w in CAST:
            self.i -= 1
            e = self.type_end(self.i + 2)
            kind = [x[1] for x in self.t[self.i + 2:e]]
            self.i = e
            self.need('>')
            self.need('(')
            v = self.expression()
            self.need(')')
            return ('cast', kind, v)
        if w == 'new':
            e = self.type_end(self.i)
            words = [x[1] for x in self.t[self.i:e] if x[0] == 'id']
            self.i = e
            return ('make', words, self.arguments(')') if self.eat('(') else [])
        path = [w]
        templ = None
        while True:
            if self.at('::') and self.peek(1)[0] == 'id':
                self.i += 1
                path.append(self.next()[1])
            elif self.at('<'):
                e = self.type_end(self.i - 1)
                if e and self.t[e - 1] == ('op', '>') and e < len(self.t) and self.t[e] in (('op', '('), ('op', '{'), ('op', '::')):
                    templ = [x[1] for x in self.t[self.i + 1:e - 1] if x[0] == 'id' and x[1] != 'const']
                    self.i = e
                else:
                    break
            else:
                break
        if self.at('{') and path[-1][:1] in 'FT' and path[-1][1:2].isupper():
            return ('make', path + (templ or []), self.braced()[1])
        return ('name', path, templ)

    def after(self, e):
        while True:
            if self.eat('('):
                e = ('call', e, self.arguments(')'))
            elif self.at('['):
                self.i += 1
                e = ('at', e, self.expression())
                self.need(']')
            elif self.eat('.') or self.eat('->'):
                e = ('member', e, self.next()[1])
                if self.at('<') and e[2] in ('GetPlayerState', 'GetGameState', 'Emplace', 'GetSubsystem', 'FindComponentByClass'):
                    self.i = self.type_end(self.i - 1)
            elif self.eat('++'):
                e = ('step', e, 1)
            elif self.eat('--'):
                e = ('step', e, -1)
            else:
                return e

    def function(self):
        self.need('[')
        held, every = [], False
        while not self.eat(']'):
            if self.eat('&'):
                if self.peek()[0] == 'id':
                    self.next()
                else:
                    every = True
            elif self.eat('='):
                pass
            elif self.eat('this'):
                pass
            else:
                n = self.next()[1]
                held.append((n, self.expression(1) if self.eat('=') else ('name', [n], None)))
            self.eat(',')
        names = parameters(self.skip('(', ')')) if self.at('(') else []
        while not self.at('{'):
            self.i += 1
        return ('function', held, names, self.braces())


def parameters(toks):
    # "(&Column)[3]" is a whole row of things: only its name counts here.
    plain, i = [], 0
    while i < len(toks):
        if toks[i:i + 2] == [('op', '('), ('op', '&')] and toks[i + 3:i + 5] == [('op', ')'), ('op', '[')]:
            plain.append(toks[i + 2])
            i += 7
        else:
            plain.append(toks[i])
            i += 1
    out, p = [], Parser(plain)
    while p.peek()[0] != 'end':
        e = p.type_end(p.i)
        name = p.t[e][1] if e is not None and e < len(p.t) and p.t[e][0] == 'id' else None
        p.i = e + (1 if name else 0)
        value = None
        if p.eat('='):
            value = p.expression(1)
        out.append((name, value))
        p.eat(',')
    return out


def fields_of(body):
    """The members of a class or struct, with their first values."""
    p, out = Parser(body), []
    while p.peek()[0] != 'end':
        name = p.declaration()
        if name is None or p.t[name + 1] == ('op', '('):
            # functions and the rest
            while p.peek()[0] != 'end' and not p.at(';') and not p.at('{'):
                p.i += 1
            if p.at('{'):
                p.skip('{', '}')
            p.eat(';')
            continue
        d = p.init_declaration()
        p.eat(';')
        out += d[1]
    return out


class Program:
    """All functions and classes of some files, read when they are first needed."""
    def __init__(self, world):
        self.world, self.functions, self.classes, self.globals = world, {}, {}, Env()

    def read(self, text):
        self.scan(tokens(text), [])

    def scan(self, t, space):
        p = Parser(t)
        while p.peek()[0] != 'end':
            if p.at('namespace'):
                p.i += 1
                name = p.next()[1] if p.peek()[0] == 'id' else None
                self.scan(p.skip('{', '}'), space + ([name] if name else []))
                continue
            if (p.at('class') or p.at('struct')) and p.peek(1)[0] == 'id':
                kind = p.next()[1]
                name = p.next()[1]
                if p.peek()[0] == 'id':
                    name = p.next()[1]
                base = None
                if p.eat(':'):
                    p.eat('public')
                    base = p.next()[1]
                    while not p.at('{'):
                        p.i += 1
                if p.at('{'):
                    self.classes[name] = self.make_class(name, base, p.skip('{', '}'))
                p.eat(';')
                continue
            if p.at('using') or p.at('typedef') or p.at('enum'):
                while not p.at(';'):
                    p.skip('{', '}') if p.at('{') else p.next()
                p.next()
                continue
            # A function has a name, brackets and a body; anything else with a value is a constant.
            start = p.i
            while p.peek()[0] != 'end' and not p.at('(') and not p.at('=') and not p.at(';'):
                p.i += 1
            if p.at('(') and p.i > start:
                path, j = [p.t[p.i - 1][1]], p.i - 1
                while j >= 2 and p.t[j - 1] == ('op', '::'):
                    path.insert(0, p.t[j - 2][1])
                    j -= 2
                args = p.skip('(', ')')
                while p.peek()[0] != 'end' and not p.at('{') and not p.at(';'):
                    p.i += 1
                if p.at('{'):
                    body = p.skip('{', '}')
                    if len(path) > 1 or space:
                        self.functions.setdefault('::'.join(path if len(path) > 1 else space + path), []).append((args, body))
                    self.functions.setdefault('::'.join(path), []).append((args, body))
                    if len(path) == 1:
                        continue
                    cls = self.classes.get(path[-2])
                    if cls:
                        # Values that are left out stand where the function was promised.
                        mine = parameters(args)
                        for row in map(parameters, cls.promised.get(path[-1], [])):
                            if len(row) == len(mine):
                                mine = [(n, v if v is not None else row[i][1]) for i, (n, v) in enumerate(mine)]
                        cls.methods.setdefault(path[-1], []).append([mine, None, body])
                else:
                    # A constant made with brackets looks like a function without a body.
                    try:
                        if args and args[0][0] != 'id':
                            self.run(Parser(p.t[start:p.i + 1]).init_declaration(), self.globals, None)
                    except Exception:
                        pass
                    p.eat(';')
            elif p.at('='):
                p.i = start
                q = Parser(p.t[start:])
                try:
                    d = q.init_declaration()
                    self.run(d, self.globals, None)
                except Exception:
                    while q.peek()[0] != 'end' and not q.at(';'):
                        q.i += 1
                p.i = start + q.i
                p.eat(';')
            else:
                p.i = max(p.i, start) + 1

    def make_class(self, name, base, body):
        c = Class(name, base)
        old = self.classes.get(name)
        if old:
            c.methods = old.methods
        p = Parser(body)
        while p.peek()[0] != 'end':
            if p.peek()[1] in ('public', 'protected', 'private'):
                p.i += 2
                continue
            if p.at('SLATE_BEGIN_ARGS'):
                part = []
                while not p.at('SLATE_END_ARGS'):
                    part.append(p.next())
                p.next()
                p.skip('(', ')')
                q = Parser(part)
                while q.peek()[0] != 'end':
                    if q.peek()[0] == 'id' and str(q.peek()[1]).startswith('_') and q.peek(1) == ('op', '('):
                        n = q.next()[1][1:]
                        q.need('(')
                        c.args[n] = q.arguments(')')
                    else:
                        q.next()
                continue
            if p.at('using') or p.at('typedef') or p.at('friend') or p.at('enum'):
                while not p.eat(';'):
                    p.next()
                continue
            if p.at('GENERATED_BODY') or p.at('UPROPERTY') or p.at('UFUNCTION'):
                p.next()
                p.skip('(', ')')
                continue
            if (p.at('struct') or p.at('class')) and p.peek(1)[0] == 'id':
                p.next()
                n = p.next()[1]
                if p.at('{'):
                    self.classes[n] = self.make_class(n, None, p.skip('{', '}'))
                p.eat(';')
                continue
            start = p.i
            d = p.declaration()
            if d is not None and p.t[d + 1] != ('op', '('):
                try:
                    c.fields += p.init_declaration()[1]
                except SyntaxError:
                    pass
                p.eat(';')
                continue
            while p.peek()[0] != 'end' and not p.at('(') and not p.at(';') and not p.at('{'):
                p.i += 1
            if p.at('('):
                n = p.t[p.i - 1][1]
                args = p.skip('(', ')')
                while p.peek()[0] != 'end' and not p.at('{') and not p.at(';'):
                    p.i += 1
                if p.at('{'):
                    c.methods.setdefault(n, []).append((args, p.skip('{', '}')))
                else:
                    c.promised.setdefault(n, []).append(args)
            elif p.at('{'):
                p.skip('{', '}')
            p.eat(';')
            if p.i == start:
                p.i += 1
        return c

    # ---- running
    def new(self, cls):
        o = Obj(cls)
        chain, c = [], cls
        while c:
            chain.insert(0, c)
            c = self.classes.get(c.base)
        for c in chain:
            for name, value, ref, words in c.fields:
                setattr(o, name, self.value(value, Env(self.globals), o))
        return o

    def method(self, o, name, above=False):
        c = o.cls if not above else self.classes.get(o.cls.base)
        while c:
            if name in c.methods:
                return c.methods[name], c
            c = self.classes.get(c.base)
        return None, None

    def invoke(self, versions, args, this, env=None):
        best = None
        for row in versions:
            if len(row) == 2:
                parsed = [parameters(row[0]), None, row[1]]
                versions[versions.index(row)] = parsed
                row = parsed
            need = sum(1 for n, v in row[0] if v is None)
            if need <= len(args) <= len(row[0]):
                best = row
        row = best or versions[0]
        if row[1] is None:
            row[1] = Parser(row[2]).block()
        names = {}
        for i, (name, default) in enumerate(row[0]):
            v = args[i] if i < len(args) else self.value(default, Env(self.globals), this)
            # A colour that is given by value: Tint() would fade Cream for the rest of the picture.
            names[name] = self.world.copy(v, []) if type(v).__name__ == 'Colour' else v
        try:
            self.run(row[1], Env(env or self.globals, names), this)
        except Return as r:
            return r.value
        return None

    def run(self, s, env, this):
        if s is None:
            return
        kind = s[0]
        if kind == 'block':
            inner = Env(env)
            for x in s[1]:
                self.run(x, inner, this)
        elif kind == 'do':
            self.value(s[1], env, this)
        elif kind == 'declare':
            for name, value, ref, words in s[1]:
                v = self.value(value, env, this, words)
                if words and words[-1] in ('float', 'double') and isinstance(v, int) and not isinstance(v, bool):
                    v = float(v)
                env.names[name] = v if ref else self.world.copy(v, words)
        elif kind == 'return':
            raise Return(None if s[1] is None else self.value(s[1], env, this))
        elif kind == 'if':
            inner = Env(env)
            c = self.condition(s[1], inner, this)
            if s[2] is not None:
                c = self.value(s[2], inner, this)
            self.run(s[3] if self.world.truth(c) else s[4], inner, this)
        elif kind == 'for':
            inner = Env(env)
            if s[1]:
                self.run(s[1], inner, this)
            while s[2] is None or self.world.truth(self.condition(s[2], inner, this)):
                try:
                    self.run(s[4], inner, this)
                except Break:
                    break
                except Continue:
                    pass
                if s[3]:
                    self.value(s[3], inner, this)
        elif kind == 'each':
            for x in list(self.world.each(self.value(s[3], env, this))):
                try:
                    self.run(s[4], Env(env, {s[1]: x if s[2] else self.world.copy(x, [])}), this)
                except Break:
                    break
                except Continue:
                    pass
        elif kind == 'switch':
            v, on = self.value(s[1], env, this), False
            inner = Env(env)
            for passes in (0, 1):
                try:
                    for k, x in s[2]:
                        if not on and k == 'case' and passes == 0:
                            on = self.world.same(self.value(x, env, this), v)
                        elif not on and k == 'default' and passes == 1:
                            on = True
                        elif on and k == 'do':
                            self.run(x, inner, this)
                except Break:
                    return
                if on:
                    return
        elif kind == 'break':
            raise Break()
        elif kind == 'continue':
            raise Continue()
        elif kind == 'struct':
            c = Class(s[1], None)
            c.fields = s[2]
            self.classes[s[1]] = c

    def condition(self, s, env, this):
        if s[0] == 'declare':
            self.run(s, env, this)
            return env.names[s[1][-1][0]]
        return self.value(s[1] if s[0] == 'do' else s, env, this)

    def lookup(self, path, env, this):
        name = path[-1]
        if len(path) == 1:
            home = env.find(name)
            # What a class has goes before what stands at the top of a file.
            if home is not None and not (home is self.globals.names and isinstance(this, Obj) and name in this.__dict__):
                return home[name]
            if this is not None:
                if hasattr(this, name) and name not in ('cls',):
                    return getattr(this, name)
                if isinstance(this, Obj):
                    m, c = self.method(this, name)
                    if m:
                        return lambda *a: self.invoke(m, list(a), this)
        found = self.world.find(path, this)
        if found is not self.world.nothing:
            return found
        full = '::'.join(path)
        if len(path) > 1 and name in self.globals.names:
            return self.globals.names[name]
        if len(path) > 1 and isinstance(this, Obj) and path[0] in self.classes:
            m, c = self.classes[path[0]].methods.get(name), None
            if m:
                return lambda *a: self.invoke(m, list(a), this)
        if full in self.functions:
            return lambda *a: self.invoke(self.functions[full], list(a), None)
        if name in self.functions and len(path) == 1:
            return lambda *a: self.invoke(self.functions[name], list(a), None)
        if name in self.classes:
            return self.classes[name]
        raise NameError(full)

    def member(self, o, name):
        if isinstance(o, Obj) and not self.world.waits(o, name):
            if name in o.__dict__:
                return o.__dict__[name]
            m, c = self.method(o, name)
            if m:
                return lambda *a: self.invoke(m, list(a), o)
        return self.world.member(o, name)

    def place(self, e, env, this):
        """Where a value is kept: (get, put)."""
        if e[0] == 'name':
            home, name = env.find(e[1][-1]), e[1][-1]
            if home is not None and not (home is self.globals.names and isinstance(this, Obj) and name in this.__dict__):
                return (lambda: home[name]), (lambda v: home.__setitem__(name, v))
            return (lambda: getattr(this, name)), (lambda v: setattr(this, name, v))
        if e[0] == 'member':
            o, name = self.value(e[1], env, this), e[2]
            return (lambda: self.member(o, name)), (lambda v: setattr(o, name, v))
        if e[0] == 'at':
            o, i = self.value(e[1], env, this), self.value(e[2], env, this)
            if isinstance(o, str):
                # A letter of a text: the text is written anew.
                get, put = self.place(e[1], env, this)
                return (lambda: o[i]), (lambda v: put(o[:i] + v + o[i + 1:]))
            return (lambda: o[i]), (lambda v: o.__setitem__(i, v))
        if e[0] == 'one' and e[1] in '*&':
            return self.place(e[2], env, this)
        v = self.value(e, env, this)
        return (lambda: v), (lambda x: None)

    def value(self, e, env, this, wanted=None):
        k = e[0]
        w = self.world
        if k == 'is':
            return e[1]
        if k == 'name':
            v = self.lookup(e[1], env, this)
            return v
        if k == 'this':
            return this
        if k == 'null':
            return None
        if k == 'array':
            return w.array([None] * e[1])
        if k == 'list':
            return w.make(wanted or [], [self.value(x, env, this) for x in e[1]], self)
        if k == 'rows':
            return w.array([self.value(x, env, this, wanted) for x in e[1]])
        if k == 'make':
            return w.make(e[1], [self.value(x, env, this, e[1][1:]) for x in e[2]], self)
        if k == 'cast':
            return w.cast(e[1], self.value(e[2], env, this))
        if k == 'call':
            f = e[1]
            name = f[2] if f[0] == 'member' else f[1][-1] if f[0] == 'name' else ''
            if name == 'SNew':
                return w.snew(self, e[2][0][1][-1], [self.value(x, env, this) for x in e[2][1:]], env, this)
            if name == 'SAssignNew':
                made = w.snew(self, e[2][1][1][-1], [self.value(x, env, this) for x in e[2][2:]], env, this)
                get, put = self.place(e[2][0], env, this)
                put(made)
                return made
            outs = OUT.get(name, ())
            args = [Ref(*self.place(x, env, this)) if i in outs else self.value(x, env, this) for i, x in enumerate(e[2])]
            if f[0] == 'name' and f[2]:
                return w.template(f[1], f[2], args, self)
            fn = self.member(self.value(f[1], env, this), f[2]) if f[0] == 'member' else self.value(f, env, this)
            if isinstance(fn, Class):
                o = self.new(fn)
                return o
            if not callable(fn):
                raise TypeError(f'{name} is no function but {fn!r}')
            return fn(*args)
        if k == 'member':
            return self.member(self.value(e[1], env, this), e[2])
        if k == 'at':
            return w.index(self.value(e[1], env, this), self.value(e[2], env, this))
        if k == '?':
            return self.value(e[2] if w.truth(self.value(e[1], env, this)) else e[3], env, this)
        if k == 'two':
            op = e[1]
            a = self.value(e[2], env, this)
            if op == '&&':
                return w.truth(a) and w.truth(self.value(e[3], env, this))
            if op == '||':
                return w.truth(a) or w.truth(self.value(e[3], env, this))
            return w.two(op, a, self.value(e[3], env, this))
        if k == 'one':
            op = e[1]
            if op in ('++', '--'):
                get, put = self.place(e[2], env, this)
                put(get() + (1 if op == '++' else -1))
                return get()
            v = self.value(e[2], env, this)
            return not w.truth(v) if op == '!' else -v if op == '-' else ~v if op == '~' else v
        if k == 'step':
            get, put = self.place(e[1], env, this)
            old = get()
            put(old + e[2])
            return old
        if k == 'set':
            get, put = self.place(e[2], env, this)
            v = self.value(e[3], env, this)
            if e[1] != '=':
                v = w.two(e[1][:-1], get(), v)
            else:
                old = None
                try:
                    old = get()
                except AttributeError:
                    pass
                if isinstance(old, float) and isinstance(v, int) and not isinstance(v, bool):
                    v = float(v)
                v = w.copy(v, [])
            put(v)
            return v
        if k == 'comma':
            self.value(e[1], env, this)
            return self.value(e[2], env, this)
        if k == 'function':
            held = {n: w.copy(self.value(x, env, this), []) for n, x in e[1]}
            home = Env(env, held)

            def run(*args):
                names = {n: args[i] if i < len(args) else None for i, (n, d) in enumerate(e[2])}
                try:
                    self.run(e[3], Env(home, names), this)
                except Return as r:
                    return r.value
                return None
            return run
        raise SyntaxError(k)
