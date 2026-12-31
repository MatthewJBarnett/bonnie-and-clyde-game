"""The part of Unreal and Slate that the pages use, just enough to lay them out and draw them. The numbers all come from the C++."""
import copy as copying
import datetime
import functools
import math
import os
import re
from PIL import Image, ImageDraw, ImageFont
import numpy as np
from cpp import Obj, Env

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SOURCE = ROOT + '/unreal/BonnieClyde/Source'
UI = SOURCE + '/BCUI/Private'
DATA = ROOT + '/unreal/BonnieClyde/Content/Data'


class S:
    """A bag of values."""
    def __init__(self, **k):
        self.__dict__.update(k)


class V:
    def __init__(self, *a):
        a = [float(x) for x in a]
        if len(a) == 1:
            a = a * 2
        self.X, self.Y = (a + [0., 0.])[:2]
        if len(a) > 2:
            self.Z = a[2]

    def all(self):
        return [self.X, self.Y] + ([self.Z] if 'Z' in self.__dict__ else [])

    def _do(self, o, f):
        b = o.all() if isinstance(o, V) else [o] * 3
        return V(*[f(x, y) for x, y in zip(self.all(), b)])

    def __add__(self, o): return self._do(o, lambda a, b: a + b)
    def __sub__(self, o): return self._do(o, lambda a, b: a - b)
    def __mul__(self, o): return self._do(o, lambda a, b: a * b)
    __rmul__ = __mul__
    def __truediv__(self, o): return self._do(o, lambda a, b: a / b)
    def __neg__(self): return self * -1
    def Equals(self, o, far=1e-4): return (self - o).Size() <= far
    def Size(self): return math.sqrt(sum(x * x for x in self.all()))
    def IsZero(self): return not any(self.all())
    def IsNearlyZero(self): return self.Size() < 1e-4


class Colour:
    def __init__(self, r=0., g=0., b=0., a=1.):
        self.R, self.G, self.B, self.A = map(float, (r, g, b, a))

    def __mul__(self, o):
        if isinstance(o, Colour):
            return Colour(self.R * o.R, self.G * o.G, self.B * o.B, self.A * o.A)
        return Colour(self.R * o, self.G * o, self.B * o, self.A * o)


class Key(str):
    """An FKey."""
    def IsValid(self): return self != 'Invalid'
    def IsGamepadKey(self): return self.startswith('Gamepad')


class Arr(list):
    of = None


class Map(dict):
    pass


class Margin:
    def __init__(self, *a):
        a = [float(x) for x in a] or [0.]
        self.L, self.T, self.R, self.B = a if len(a) == 4 else (a[0], a[1], a[0], a[1]) if len(a) == 2 else a * 4


class Font:
    def __init__(self, face_, size):
        self.face, self.size, self.Size, self.OutlineSettings = face_, size, size, None


class Brush:
    def __init__(self, name, how='image', margin=None):
        self.name, self.how, self.margin = name, how, margin
        self.picture = None if name in ('solid', 'none') else Image.open(f'{DATA}/UI/{name}.png').convert('RGBA')
        self.size = self.picture.size if self.picture else (32, 32)


FACES = {}
# Stands for the letters of the engine
ENGINE = next((f for f in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', '/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf', '/System/Library/Fonts/Helvetica.ttc') if os.path.exists(f)), f'{DATA}/UI/BCText.ttf')


def face(name, pixels):
    k = (name, round(pixels * 4) / 4)
    if k not in FACES:
        FACES[k] = ImageFont.truetype(ENGINE if name == 'engine' else f'{DATA}/UI/{name}', k[1], layout_engine=ImageFont.Layout.BASIC)
    return FACES[k]


@functools.lru_cache(200000)
def width_of(text, name):
    return face(name, 100).getlength(text)


def measure(text, font):
    """In Slate units: a point is 96/72 of one."""
    unit = font.size * 96 / 72 / 100
    up, down = face(font.face, 100).getmetrics()
    rows = str(text).split('\n')
    return max(width_of(r, font.face) for r in rows) * unit, (up + down) * unit * len(rows)


NULL = object()


class W:
    """A widget of the engine."""
    def __init__(self, kind):
        self.kind, self.props, self.slots, self.child, self.wrap = kind, {}, [], None, None

    def get(self, name, default=None):
        v = self.props.get(name, default)
        return v() if callable(v) else v


class Slot:
    def __init__(self, *cell):
        self.cell, self.props, self.child, self.owner = cell, {}, None, None


class Painter:
    """Draws twice as fine as the screen; made smaller at the end, for smooth edges."""
    FINE = 2

    def __init__(self, width, height, scale, back=None):
        self.k = scale * self.FINE
        self.size = (width * self.FINE, height * self.FINE)
        self.wide, self.high = width / scale, height / scale
        self.image = Image.new('RGBA', self.size, (30, 26, 22, 255))
        if back:
            b = Image.open(back).convert('RGB')
            f = max(self.size[0] / b.width, self.size[1] / b.height)
            b = b.resize((math.ceil(b.width * f), math.ceil(b.height * f)))
            self.image.paste(b, ((self.size[0] - b.width) // 2, (self.size[1] - b.height) // 2))
        self.clip = None
        self.overflow = []

    def finish(self):
        return self.image.convert('RGB').resize((self.size[0] // self.FINE, self.size[1] // self.FINE), Image.LANCZOS)

    @staticmethod
    def code(c):
        f = lambda x: x * 12.92 if x <= .0031308 else 1.055 * x ** (1 / 2.4) - .055
        return tuple(int(round(255 * f(min(1, max(0, x))))) for x in (c.R, c.G, c.B)) + (int(round(255 * min(1, max(0, c.A)))),)

    def lay(self, layer, x, y):
        x, y = int(round(x)), int(round(y))
        l, t, r, b = self.clip or (0, 0, *self.size)
        box = (max(0, l - x), max(0, t - y), min(layer.width, r - x), min(layer.height, b - y))
        if box[2] > box[0] and box[3] > box[1]:
            self.image.alpha_composite(layer.crop(box), (x + box[0], y + box[1]))

    def tint(self, picture, c):
        if (c.R, c.G, c.B, c.A) == (1, 1, 1, 1):
            return picture
        a = np.asarray(picture)
        t = np.arange(256) / 255
        lin = np.where(t <= .04045, t / 12.92, ((t + .055) / 1.055) ** 2.4)
        out = np.empty_like(a)
        for i, m in enumerate((c.R, c.G, c.B)):
            v = np.clip(lin * m, 0, 1)
            out[..., i] = np.round(255 * np.where(v <= .0031308, v * 12.92, 1.055 * v ** (1 / 2.4) - .055)).astype(np.uint8)[a[..., i]]
        out[..., 3] = np.round(a[..., 3] * min(1, max(0, c.A))).astype(np.uint8)
        return Image.fromarray(out)

    def box(self, brush, x, y, w, h, c, turn=0.):
        if brush is None or brush.name == 'none' or w <= 0 or h <= 0 or c.A <= 0:
            return
        k = self.k
        pw, ph = max(1, int(round(w * k))), max(1, int(round(h * k)))
        if brush.name == 'solid':
            self.lay(Image.new('RGBA', (min(pw, self.size[0] * 2), min(ph, self.size[1] * 2)), self.code(c)), x * k, y * k)
            return
        p = brush.picture
        if turn or pw > self.size[0] * 2 or ph > self.size[1] * 2:
            # Large or turned: only the part that is seen.
            cx, cy, r = (x + w / 2) * k, (y + h / 2) * k, math.radians(turn)
            fx, fy = p.width / (w * k), p.height / (h * k)
            l, t, rr, b = self.clip or (0, 0, *self.size)
            half = math.hypot(pw, ph) / 2
            l, t, rr, b = int(max(l, cx - half)), int(max(t, cy - half)), int(min(rr, cx + half) + 1), int(min(b, cy + half) + 1)
            if rr <= l or b <= t:
                return
            co, si = math.cos(r), math.sin(r)
            m = (co * fx, si * fx, ((l - cx) * co + (t - cy) * si) * fx + p.width / 2, -si * fy, co * fy, (-(l - cx) * si + (t - cy) * co) * fy + p.height / 2)
            self.lay(self.tint(p.transform((rr - l, b - t), Image.AFFINE, m, Image.BICUBIC), c), l, t)
            return
        if brush.how == 'tile':
            one = p.resize((max(1, int(p.width * k)), max(1, int(p.height * k))))
            layer = Image.new('RGBA', (pw, ph))
            for i in range(0, pw, one.width):
                for j in range(0, ph, one.height):
                    layer.paste(one, (i, j))
        elif brush.how == 'box':
            layer = Image.new('RGBA', (pw, ph))
            mx, my = brush.margin
            cx, cy = min(p.width * mx * k, pw / 2), min(p.height * my * k, ph / 2)
            xs, ys = [0, int(cx), pw - int(cx), pw], [0, int(cy), ph - int(cy), ph]
            sx, sy = [0, p.width * mx, p.width * (1 - mx), p.width], [0, p.height * my, p.height * (1 - my), p.height]
            for i in range(3):
                for j in range(3):
                    a, d = xs[i + 1] - xs[i], ys[j + 1] - ys[j]
                    if a > 0 and d > 0:
                        layer.paste(p.resize((a, d), Image.BICUBIC, box=(sx[i], sy[j], sx[i + 1], sy[j + 1])), (xs[i], ys[j]))
        else:
            layer = p.resize((pw, ph), Image.LANCZOS if pw < p.width else Image.BICUBIC)
        self.lay(self.tint(layer, c), x * k, y * k)

    def text(self, words, x, y, font, c, turn=0.):
        if not words or c.A <= 0:
            return
        k, out = self.k, font.OutlineSettings
        f = face(font.face, font.size * 96 / 72 * k)
        up, down = f.getmetrics()
        rows = str(words).split('\n')
        edge = int(round((out.size if out else 0) * k))
        layer = Image.new('RGBA', (int(max(f.getlength(r) for r in rows)) + 8 + edge * 2, (up + down) * len(rows) + edge * 2 + 4), self.code(c)[:3] + (0,))
        d = ImageDraw.Draw(layer)
        for i, r in enumerate(rows):
            more = dict(stroke_width=edge, stroke_fill=self.code(out.colour)) if edge else {}
            d.text((edge + 2, edge + up + i * (up + down)), r, font=f, fill=self.code(c), anchor='ls', **more)
        if turn:
            cx, cy = x * k + layer.width / 2, y * k + layer.height / 2
            layer = layer.rotate(-turn, expand=True, resample=Image.BICUBIC)
            self.lay(layer, cx - layer.width / 2, cy - layer.height / 2)
        else:
            self.lay(layer, x * k - edge - 2, y * k - edge)

    def lines(self, points, x, y, c, thick):
        k = self.k
        pts = [((p.X + x) * k, (p.Y + y) * k) for p in points]
        half = thick * k / 2 + 2
        l, t, r, b = self.clip or (0, 0, *self.size)
        x0, y0 = max(l, int(min(p[0] for p in pts) - half)), max(t, int(min(p[1] for p in pts) - half))
        x1, y1 = min(r, int(max(p[0] for p in pts) + half)), min(b, int(max(p[1] for p in pts) + half))
        if x1 > x0 and y1 > y0:
            layer = Image.new('RGBA', (x1 - x0, y1 - y0), self.code(c)[:3] + (0,))
            ImageDraw.Draw(layer).line([(p[0] - x0, p[1] - y0) for p in pts], fill=self.code(c), width=max(1, int(round(thick * k))), joint='curve')
            self.lay(layer, x0, y0)


class Geometry:
    def __init__(self, w, h):
        self.w, self.h = w, h

    def GetLocalSize(self):
        return V(self.w, self.h)

    def ToPaintGeometry(self, size=None, at=None, turn=None, pivot=None):
        return S(size=size or V(self.w, self.h), at=at or V(0, 0), turn=turn or 0.)


def keys_of_the_game():
    import keys
    return Arr(S(Binding=b, Context=c, bGamepad=p, Key=Key(k), bCanChange=o) for b, p, k, c, o in keys.bindings())


class World:
    nothing = NULL
    # What a widget of ours takes from SWidget
    COMMON = {'IsEnabled', 'Visibility', 'Cursor', 'RenderTransform', 'RenderTransformPivot', 'ToolTipText'}

    def __init__(self, ui):
        self.ui, self.scale, self.brushes, self.program = ui, 1., {}, None
        style = open(UI + '/BCUIStyle.cpp').read()
        self.tiled = set(re.findall(r'TEXT\("(\w+)"\)', re.search(r'Tiled = \{(.*?)\}', style)[1]))
        self.stretched = {n: tuple(float(x.strip(' f')) for x in m.split(',')) for n, m in re.findall(r'TEXT\("(\w+)"\), FMargin\(([^)]*)\)', style)}
        self.faces = re.findall(r'TEXT\("(\w+\.ttf)"\)', style)
        self.null, self.solid, self.empty = W('SNullWidget'), Brush('solid'), Brush('none')
        paper = [float(x.strip(' f')) for x in re.search(r'TypeBox\(\)\s*\{.*?FSlateColorBrush\(FLinearColor\(([^)]*)\)', style, re.S)[1].split(',')]
        self.type_style = S(back=self.solid, colour=Colour(*paper), ink=Colour(.012, .010, .008))
        self.known = self.names()
        self.known['TypeBox'] = self.known['BCStyle::TypeBox'] = lambda: self.type_style
        self.enums = {}
        headers = ''.join(open(f'{SOURCE}/BCCore/Public/Interfaces/{name}.h').read() for name in ('BCUIInterface', 'BCOnlineInterface'))
        for body in re.findall(r'enum class \w+ : uint8\s*\{(.*?)\}', headers, re.S):
            for i, n in enumerate(re.findall(r'\b(\w+)\b', re.sub(r'/\*.*?\*/|//[^\n]*', '', body, flags=re.S))):
                self.enums.setdefault(n, i)

    # ---- values
    def truth(self, v):
        return True if isinstance(v, (Obj, W, S, V, Colour, Slot)) else bool(v)

    def same(self, a, b):
        return a is b if isinstance(a, (W, Obj, S)) or isinstance(b, (W, Obj, S)) else a == b

    def copy(self, v, words):
        if isinstance(v, (V, Colour, Font)):
            return copying.copy(v)
        if type(v) is Arr and words and words[0] == 'TArray':
            out = Arr(v)
            out.of = v.of
            return out
        return v

    def array(self, v):
        return Arr(v)

    def each(self, v):
        return [S(Key=k, Value=x) for k, x in v.items()] if isinstance(v, Map) else v

    def index(self, o, i):
        if isinstance(o, Slot):
            o.child = self.done(i)
            if o.owner is not None:
                o.owner.child = o.child
            return o
        if isinstance(o, W):
            o.child = self.done(i)
            return o
        if isinstance(o, Obj):
            o.pending['Content'] = S(Widget=self.done(i))
            return o
        return o[i]

    def two(self, op, a, b):
        if op in ('==', '!='):
            return self.same(a, b) == (op == '==')
        if op == '+':
            if isinstance(a, W):
                a.slots.append(b)
                return a
            if isinstance(a, Arr):
                return Arr(a[b:])
            return str(a) + str(b) if isinstance(a, str) or isinstance(b, str) else a + b
        if op == '/':
            if isinstance(a, str):
                return a.rstrip('/') + '/' + b
            if isinstance(a, int) and isinstance(b, int):
                return int(a / b)
            return a / b if isinstance(a, V) or b else math.inf
        if op == '%':
            return int(math.fmod(a, b))
        return {'-': lambda: a - b, '*': lambda: a * b, '<': lambda: a < b, '>': lambda: a > b, '<=': lambda: a <= b, '>=': lambda: a >= b,
                '|': lambda: a | b, '&': lambda: a & b, '^': lambda: a ^ b, '<<': lambda: a << b, '>>': lambda: a >> b}[op]()

    def cast(self, kind, v):
        if isinstance(v, str) and kind[-1] in ('int32', 'uint32', 'uint8'):
            return self.enums[v]
        return int(v) if kind[-1] in ('int32', 'int64', 'uint8', 'uint32') else float(v) if kind[-1] in ('float', 'double') else v

    def template(self, path, kind, args, program):
        return args[0] if path[-1] == 'Cast' else self.make(path + kind, args, program)

    def make(self, words, a, program):
        first, last = (words[0], words[-1]) if words else ('', '')
        if first in ('FVector2f', 'FVector2D', 'FVector'):
            if a and isinstance(a[0], V):
                return copying.copy(a[0])
            return V(*(a or [0.] * (3 if first == 'FVector' else 2)))
        if first == 'FLinearColor':
            return copying.copy(a[0]) if a and isinstance(a[0], Colour) else Colour(*a)
        if first == 'FMargin':
            return Margin(*a)
        if first == 'FKey':
            return a[0] if a else Key('Invalid')
        if first in ('FString', 'FName', 'FText'):
            return f'{a[0]}_{a[1] - 1}' if first == 'FName' and len(a) > 1 else a[0] if a else ''
        if first == 'TArray':
            cls = program.classes.get(last)
            if len(a) == 2 and isinstance(a[0], Arr) and isinstance(a[1], int):
                return Arr(a[0][:a[1]])
            v = a[0] if len(a) == 1 and isinstance(a[0], Arr) and not cls else a
            out = Arr(self.make([last], list(x), program) if cls and type(x) is Arr else x for x in v)
            out.of = (program, cls) if cls else None
            return out
        if first == 'TMap':
            cls = program.classes.get(last)
            return Map((r[0], self.make([last], list(r[1]), program) if cls and type(r[1]) is Arr else r[1]) for r in a)
        if first == 'TSet':
            return Arr(a)
        if first in ('float', 'double'):
            return float(a[0]) if a else 0.
        if first in ('int32', 'int64', 'uint8', 'uint32', 'int'):
            return a[0] if a else 0
        if first == 'bool':
            return a[0] if a else False
        if first == 'FSlateRect':
            return S(l=a[0], t=a[1], r=a[2], b=a[3])
        if first in ('FSlateRenderTransform', 'FQuat2f', 'FSlateLayoutTransform', 'FSlateColor', 'TWeakObjectPtr', 'TWeakPtr', 'TSharedPtr', 'TSharedRef', 'TFunction', 'TStrongObjectPtr'):
            return a[0] if a else None
        if first == 'FFontOutlineSettings':
            return S(size=a[0], colour=a[1])
        cls = program.classes.get(first) or program.classes.get(last)
        if cls:
            if len(a) == 1 and isinstance(a[0], Obj):
                return a[0]
            o = program.new(cls)
            for row, v in zip(cls.fields, a):
                setattr(o, row[0], v)
            return o
        return S() if not a else a[0] if len(a) == 1 and words else Arr(a)

    # ---- widgets
    def snew(self, program, name, args, env, this):
        cls = program.classes.get(name)
        if not cls:
            return W(name)
        o = program.new(cls)
        o.program, o.first, o.child, o.shown = program, args, None, {}
        chain = cls
        o.pending = {}
        while chain:
            for n, v in chain.args.items():
                o.pending.setdefault(n, program.value(v[0], Env(program.globals), o) if v else None)
            chain = program.classes.get(chain.base)
        return o

    def done(self, w):
        """A widget of ours is made when somebody takes it."""
        if isinstance(w, Obj) and w.__dict__.get('pending') is not None:
            args, w.pending = S(**{'_' + k: v for k, v in w.pending.items()}), None
            for n in ('Look', 'On', 'Padding', 'Press', 'Lit', 'Content', 'Small'):
                args.__dict__.setdefault('_' + n, None)
            versions, c = w.program.method(w, 'Construct')
            if versions:
                w.program.invoke(versions, [args] + w.first, w)
        return w

    def waits(self, o, name):
        return o.__dict__.get('pending') is not None and (name in self.COMMON or name in o.pending or name in ('Look', 'On', 'Press', 'Lit', 'Padding', 'Small'))

    def member(self, o, name):
        if o is None:
            if name in ('IsValid', 'IsSet'):
                return lambda: False
            if name in ('Get', 'Pin', 'Reset'):
                return lambda: None
            raise AttributeError(f'nullptr->{name}')
        if isinstance(o, Obj):
            if self.waits(o, name):
                def put(*a):
                    (o.shown if name in self.COMMON else o.pending)[name] = a[0] if len(a) == 1 else a[1]
                    return o
                return put
            if name in ('ToSharedRef', 'Get', 'Pin', 'ToSharedPtr'):
                return lambda: self.done(o)
            if name == 'IsValid':
                return lambda: True
            self.done(o)
            if name in o.__dict__:
                return o.__dict__[name]
            found = self.find([name], o)
            if found is not NULL:
                return found
            raise AttributeError(f'{o.cls.name}.{name}')
        if isinstance(o, W):
            if name == 'AddSlot':
                def add(*cell):
                    o.slots.append(Slot(*cell))
                    return o.slots[-1]
                return add
            if name in ('ToSharedRef', 'Get', 'Pin'):
                return lambda: o
            if name == 'IsValid':
                return lambda: True
            if name in ('HasFocusedDescendants', 'HasKeyboardFocus'):
                return lambda: False
            if name.endswith('_Lambda') or name.startswith('On'):
                def lam(*a):
                    if not name.startswith('On'):
                        o.props[name.replace('_Lambda', '')] = a[0]
                    return o
                return lam

            def put(*a):
                o.props[name] = a[1] if len(a) == 2 and callable(a[1]) else Margin(*a) if name.endswith('Padding') and not isinstance(a[0], Margin) else a[0] if len(a) == 1 else a
                return o
            return put
        if isinstance(o, Slot):
            def put(*a):
                o.props[name] = Margin(*a) if name == 'Padding' and not isinstance(a[0], Margin) else a[0] if a else True
                return o
            return put
        if isinstance(o, Key) and name in ('IsValid', 'IsGamepadKey'):
            return getattr(o, name)
        if isinstance(o, str):
            return self.text_member(o, name)
        if isinstance(o, Arr):
            return self.array_member(o, name)
        if isinstance(o, Map):
            return {'Find': lambda k: o.get(k), 'Contains': lambda k: k in o, 'Add': lambda k, v: o.__setitem__(k, v), 'Num': lambda: len(o), 'IsEmpty': lambda: not o, 'FindRef': lambda k: o.get(k, '' if o and isinstance(next(iter(o.values())), str) else None), 'Reset': lambda *a: o.clear()}[name]
        if hasattr(o, name):
            return getattr(o, name)
        if name in ('Get', 'Pin', 'ToSharedRef'):
            return lambda: o
        if name in ('IsValid', 'IsSet'):
            return lambda: True
        raise AttributeError(f'{type(o).__name__}.{name}')

    def text_member(self, o, name):
        return {
            'IsEmpty': lambda: not o, 'IsNone': lambda: o in ('', 'None'), 'ToString': lambda: str(o), 'ToUpper': lambda: o.upper(), 'ToLower': lambda: o.lower(), 'Len': lambda: len(o), 'Num': lambda: len(o),
            'Contains': lambda x: x.lower() in o.lower(), 'StartsWith': lambda x: o.startswith(x), 'EndsWith': lambda x: o.endswith(x), 'Left': lambda n: o[:n], 'Mid': lambda i, n=None: o[i:] if n is None else o[i:i + n],
            'ParseIntoArrayLines': lambda out, skip=True: out.extend(o.split('\n')), 'ParseIntoArray': lambda out, by, skip=True: out.extend(x for x in o.split(by) if x or not skip),
            'TrimStartAndEnd': lambda: o.strip(), 'IsNumeric': lambda: o.lstrip('+-').replace('.', '', 1).isdigit(), 'TrimEnd': lambda: o.rstrip(), 'Replace': lambda a, b: o.replace(a, b), 'IsValidIndex': lambda i: 0 <= i < len(o), 'Reset': lambda: None}[name]

    def array_member(self, o, name):
        def add(x=None):
            o.append(x)
            return len(o) - 1

        def unique(x):
            if x not in o:
                o.append(x)

        def ref():
            o.append(o.of[0].new(o.of[1]) if o.of else S())
            return o[-1]

        def sort(f=None):
            o.sort(key=functools.cmp_to_key(lambda a, b: -1 if f(a, b) else 1 if f(b, a) else 0)) if f else o.sort()

        def first(f):
            return next((i for i, x in enumerate(o) if self.truth(f(x))), -1)
        return {
            'Num': lambda: len(o), 'IsEmpty': lambda: not o, 'Add': add, 'Emplace': add, 'AddUnique': unique, 'IsValidIndex': lambda i: isinstance(i, int) and 0 <= i < len(o), 'Last': lambda n=0: o[-1 - n],
            'FindByPredicate': lambda f: o[first(f)] if first(f) >= 0 else None, 'ContainsByPredicate': lambda f: first(f) >= 0, 'IndexOfByPredicate': first, 'Contains': lambda x: x in o, 'Reserve': lambda n: None,
            'Reset': lambda *a: o.clear(), 'Empty': lambda *a: o.clear(), 'Find': lambda x: x if x in o else None, 'GetData': lambda: o, 'Init': lambda v, n: o.__setitem__(slice(None), [v] * n),
            'SetNum': lambda n: o.__setitem__(slice(None), (list(o) + [None] * n)[:n]), 'Sort': sort, 'StableSort': sort, 'AddDefaulted_GetRef': ref, 'Append': lambda more: o.extend(list(more)), 'IsValid': lambda: True}[name]

    # ---- names of the engine and of the parts that are not pages
    def printf(self, text, *a):
        a = list(a)

        def one(m):
            if m[0] == '%%':
                return '%'
            v = a.pop(0)
            if m[2] == 's':
                return ('%' + m[1] + 's') % (v,)
            return ('%' + m[1].replace('l', '') + ('d' if m[2] in 'diu' else m[2])) % (int(v) if m[2] in 'diu' else v)
        return re.sub(r'%([-+ 0#]*\d*(?:\.\d+)?l*)([sdiufxXg%])', one, text)

    def font(self, which, size):
        return Font(self.faces[('Text', 'Bold', 'Head').index(which)], size * self.scale)

    def brush(self, name):
        name = str(name).lower()
        if name not in self.brushes:
            how = 'tile' if name in self.tiled else 'box' if name in self.stretched else 'image'
            self.brushes[name] = Brush(name, how, (self.stretched.get(name, (0,)) * 2)[:2]) if os.path.exists(f'{DATA}/UI/{name}.png') else self.solid
        return self.brushes[name]

    def names(self):
        def sincos(s, c, a):
            s.put(math.sin(a))
            c.put(math.cos(a))
        up = lambda v: int(math.floor(v + .5))
        fmath = {
            'Max': max, 'Min': min, 'Abs': abs, 'Clamp': lambda v, a, b: max(a, min(b, v)), 'RoundToInt32': up, 'RoundToInt': up, 'CeilToInt32': math.ceil, 'FloorToInt32': math.floor, 'RoundToFloat': up,
            'Sin': math.sin, 'Cos': math.cos, 'Tan': math.tan, 'Atan2': math.atan2, 'Atan': math.atan, 'DivideAndRoundUp': lambda a, b: -(-a // b), 'Sqrt': math.sqrt, 'Pow': pow, 'Fmod': math.fmod, 'Frac': lambda v: v - math.floor(v), 'Loge': math.log, 'Exp': math.exp,
            'DegreesToRadians': math.radians, 'RadiansToDegrees': math.degrees, 'Lerp': lambda a, b, t: a + (b - a) * t, 'Square': lambda v: v * v, 'IsNearlyEqual': lambda a, b: abs(a - b) < 1e-4, 'FindDeltaAngleDegrees': lambda a, b: (b - a + 180) % 360 - 180, 'FInterpTo': lambda a, b, d, s: b,
            'GetMappedRangeValueClamped': lambda i, o, v: o.X + (o.Y - o.X) * max(0, min(1, (v - i.X) / (i.Y - i.X))), 'SinCos': sincos}
        n = {'FMath::' + k: f for k, f in fmath.items()}
        put = lambda kind: lambda out, layer, g, *a: out.append((layer, kind, g, a))
        ui = self.ui
        n.update({
            'FString::Printf': self.printf, 'FString::FromInt': str, 'FString::Join': lambda a, b: b.join(a), 'FText::FromString': lambda a: a, 'FText::AsNumber': lambda a: f'{a:,}', 'FName::NameToDisplayString': lambda a, b=False: a.replace('_', ' ').title(),
            'INDEX_NONE': -1, 'NAME_None': '', 'HALF_PI': math.pi / 2, 'PI': math.pi, 'UE_ARRAY_COUNT': len, 'MoveTemp': lambda a: a, 'PLATFORM_MAC': True, 'FApp::IsUnattended': lambda: False, 'FBCPainter::Heard': None,
            'FLinearColor::White': Colour(1, 1, 1), 'FLinearColor::Black': Colour(0, 0, 0), 'FLinearColor::Transparent': Colour(0, 0, 0, 0), 'FVector2f::ZeroVector': V(0, 0), 'FVector::ZeroVector': V(0, 0, 0), 'FVector2D::ZeroVector': V(0, 0),
            'FVector::Dist': lambda a, b: (a - b).Size(), 'FVector::Dist2D': lambda a, b: math.hypot(a.X - b.X, a.Y - b.Y), 'BCTestMap::IsLeftOut': lambda *a: False, 'FVector::Dist2D': lambda a, b: math.hypot(a.X - b.X, a.Y - b.Y), 'BCTestMap::IsLeftOut': lambda w, i: False, 'FVector2f::Distance': lambda a, b: (a - b).Size(), 'FSlateRect::DoRectanglesIntersect': lambda a, b: a.l < b.r and b.l < a.r and a.t < b.b and b.t < a.b,
            'SNullWidget::NullWidget': self.null, 'FPlatformTime::Seconds': lambda: 12.34, 'FSlateNoResource': lambda: self.empty, 'FButtonStyle': lambda *a: W('style'), 'AsWeak': S, 'AsShared': S,
            'V2': copying.copy, 'Font': self.font, 'Measure': lambda t, f: V(*measure(t, f)), 'Brush': self.brush, 'Solid': lambda: self.solid, 'HasPicture': lambda name: bool(name) and self.brush(name) is not self.solid, 'GetTextScale': lambda: self.scale, 'ListStyle': S, 'BarStyle': S, 'BCComplete::Missing': lambda: '', 'AskNow': lambda f: f(), 'NM_Client': 'NM_Client', 'FBCSubtitleLine': lambda: S(Speaker='', Text=''), 'NM_Client': 'NM_Client',
            'UBCUISubsystem::MostToasts': 3, 'UBCUISubsystem::GetKeyLabel': ui.GetKeyLabel, 'BCTestMap::HasStory': lambda w: ui.story, 'BCTestMap::IsTownGame': lambda w: not ui.story, 'BCTestMap::IsPlaceHere': lambda w, i: ui.story or i in ui.places,
            'FBCMapData::FromWorld': lambda v: V(v.Y * .01, -v.X * .01), 'HashCombine': lambda a, b: hash((a, b)), 'GetTypeHash': lambda a: hash(str(a)), 'SetClipping': lambda *a: None, 'SetCanTick': lambda *a: None, 'ForceVolatile': lambda *a: None,
            'HasFocusedDescendants': lambda: False, 'UBCCrewComponent::Lines': lambda: ui.lines, 'UBCUISettings::Get': lambda: ui.settings, 'UBCDataSubsystem::Get': lambda w: ui.data,
            'FCoreStyle::GetDefaultFontStyle': lambda kind, size: Font('engine', size), 'FChar::ToUpper': lambda c: c.upper(), 'BCDates::OfDay': lambda day: datetime.datetime(1932, 3, 1) + datetime.timedelta(days=day), 'BCDates::Text': lambda d: f'{d:%B} {d.day}, {d.year}', 'BCDates::LongText': lambda d: f'{d:%A}, {d:%B} {d.day}, {d.year}',
            'ScreenSizes': lambda: Arr([V(1280, 720), V(1512, 982), V(1920, 1080), V(3024, 1964)]), 'UBCUISettings::FindDef': lambda k: next((d for d in self.program.invoke(self.program.functions['UBCUISettings::Defs'], [], None) if d.Key == k), None), 'UBCSignServiceBase::Get': lambda w: None, 'EVisibility::HitTestInvisible': 'HitTestInvisible',
            'UBCGameUserSettings::Get': lambda: S(UsesHardwareRayTracing=lambda: True, UsesMegaLights=lambda: True, UsesStrandHair=lambda: False), 'UBCInputSubsystem::Get': lambda c: S(GetBindings=keys_of_the_game),
            'FSlateDrawElement::MakeBox': put('box'), 'FSlateDrawElement::MakeText': put('text'), 'FSlateDrawElement::MakeLines': put('lines')})
        for name in ('Measure', 'Font', 'Brush', 'Solid', 'HasPicture', 'V2', 'GetTextScale', 'ListStyle', 'BarStyle'):
            n['BCStyle::' + name] = n[name]
        return n

    def find(self, path, this):
        full, head, tail = '::'.join(path), path[0], path[-1]
        if full in self.known:
            return self.known[full]
        if isinstance(this, Obj) and tail in ('IsEnabled', 'IsHovered', 'HasAnyUserFocus'):
            return {'IsEnabled': lambda: this.shown.get('IsEnabled') is not False, 'IsHovered': lambda: False, 'HasAnyUserFocus': lambda: S() if this.__dict__.get('focus') else None}[tail]
        if tail == 'ChildSlot' and this is not None:
            s = Slot()
            s.owner = this
            return s
        if tail == 'Slot' and len(path) > 1:
            return Slot
        if tail == 'FArguments':
            return lambda: W('arguments')
        if full == 'SButton::Construct':
            return lambda args: setattr(this, 'child', args.child)
        if full == 'SCompoundWidget::Tick':
            return lambda *a: None
        if head == 'EKeys' and len(path) == 2:
            return Key(tail)
        if len(path) > 1 and re.match(r'E[A-Z]\w+', path[-2]) or re.match(r'[HV]Align_\w+', tail):
            return tail
        if len(path) > 1 and path[-2] == 'BCInput':
            return self.ui.actions.get(tail, tail)
        if len(path) == 2 and tail == 'Get' and head.startswith('IBC'):
            return lambda *a: self.ui.services.get(head)
        if len(path) == 1 and re.match(r'[FT][A-Z]', head):
            return lambda *a: self.make([head], list(a), self.program)
        return NULL

    # ---- layout
    @staticmethod
    def pad(p):
        return p if isinstance(p, Margin) else Margin(p) if isinstance(p, (int, float)) else Margin(p.X, p.Y) if isinstance(p, V) else Margin(0)

    def colour(self, v):
        v = v() if callable(v) else v
        return v if isinstance(v, Colour) else Colour(1, 1, 1)

    def hidden(self, w):
        v = (w.shown if isinstance(w, Obj) else w.props).get('Visibility')
        return (v() if callable(v) else v) == 'Collapsed'

    def rows(self, w, width):
        words, font = str(w.get('Text', '')), w.get('Font')
        if not w.get('AutoWrapText') or not width:
            return words.split('\n')
        out = []
        for part in words.split('\n'):
            line = ''
            for word in part.split(' '):
                longer = line + ' ' + word if line else word
                if line and measure(longer, font)[0] > width + .5:
                    out.append(line)
                    longer = word
                line = longer
            out.append(line)
        return out

    def desire(self, w):
        w = self.done(w)
        if w is None or w is self.null or self.hidden(w):
            return 0., 0.
        if isinstance(w, Obj):
            f, c = w.program.method(w, 'ComputeDesiredSize')
            if f:
                v = w.program.invoke(f, [1.], w)
                return v.X, v.Y
            return self.desire(w.child)
        k = w.kind
        if k == 'STextBlock':
            rows, font = self.rows(w, w.wrap), w.get('Font')
            return max(measure(r, font)[0] for r in rows), measure('Ag', font)[1] * len(rows)
        if k == 'SImage':
            return w.get('Image').size
        if k == 'SEditableTextBox':
            return 60., measure('Ag', w.get('Font'))[1] + 8
        if k == 'SBox':
            x, y = self.desire(w.child)
            x, y = max(x, w.get('MinDesiredWidth', 0)), max(y, w.get('MinDesiredHeight', 0))
            return w.get('WidthOverride', min(x, w.get('MaxDesiredWidth', 1e9))), w.get('HeightOverride', min(y, w.get('MaxDesiredHeight', 1e9)))
        if k == 'SBorder':
            p = self.pad(w.get('Padding', 2))
            x, y = self.desire(w.child)
            return x + p.L + p.R, y + p.T + p.B
        if k in ('SVerticalBox', 'SHorizontalBox', 'SScrollBox', 'SOverlay'):
            sizes = [(0., 0.)]
            for s in w.slots:
                p = self.pad(s.props.get('Padding', 0))
                x, y = self.desire(s.child)
                sizes.append((x + p.L + p.R, y + p.T + p.B))
            xs, ys = zip(*sizes)
            return (max(xs), max(ys)) if k == 'SOverlay' else (sum(xs), max(ys)) if k == 'SHorizontalBox' else (max(xs), sum(ys))
        if k == 'SUniformGridPanel':
            p = self.pad(w.get('SlotPadding', 0))
            cells = [self.desire(s.child) for s in w.slots]
            return (max(c[0] for c in cells) + p.L + p.R) * (1 + max(s.cell[0] for s in w.slots)), (max(c[1] for c in cells) + p.T + p.B) * (1 + max(s.cell[1] for s in w.slots))
        return self.desire(w.child) if w.child else (0., 0.)

    def settle(self, w, x, y, wide, high, h='HAlign_Fill', v='VAlign_Fill', p=None):
        """Where a child stands in the room it gets."""
        p = p or Margin(0)
        x, y, wide, high = x + p.L, y + p.T, wide - p.L - p.R, high - p.T - p.B
        dx, dy = self.desire(w)
        if h != 'HAlign_Fill':
            dx = min(dx, wide)
            x += {'HAlign_Left': 0, 'HAlign_Center': (wide - dx) / 2, 'HAlign_Right': wide - dx}[h]
            wide = dx
        if v != 'VAlign_Fill':
            dy = min(dy, high)
            y += {'VAlign_Top': 0, 'VAlign_Center': (high - dy) / 2, 'VAlign_Bottom': high - dy}[v]
            high = dy
        return x, y, wide, high

    def place(self, w, x, y, wide, high, P, alpha=1.):
        """Lays a widget out, and draws it when there is a painter."""
        w = self.done(w)
        if w is None or w is self.null or self.hidden(w):
            return
        if isinstance(w, Obj):
            f, c = w.program.method(w, 'OnPaint')
            page = f and c.name == 'SBCPage'  # what a page paints itself lies over its lists: see SScrollBox below
            f = None if page else f
            if f and P:
                self.paint(w, f, x, y, wide, high, P)
            elif not f:
                self.place(w.child, x, y, wide, high, P, alpha * (.6 if w.shown.get('IsEnabled') is False else 1))
            return
        k = w.kind
        fade = lambda c: Colour(c.R, c.G, c.B, c.A * alpha)
        go = lambda child, box: self.place(child, *box, P, alpha)
        around = lambda slot, box: self.settle(slot.child, *box, slot.props.get('HAlign', 'HAlign_Fill'), slot.props.get('VAlign', 'VAlign_Fill'), self.pad(slot.props.get('Padding', 0)))
        if k == 'STextBlock':
            w.wrap = wide
            if P:
                font, c, turn = w.get('Font'), fade(self.colour(w.get('ColorAndOpacity'))), w.get('Justification')
                step = measure('Ag', font)[1]
                for i, r in enumerate(self.rows(w, wide)):
                    needs = measure(r, font)[0]
                    if needs > wide + 3:
                        P.overflow.append((r, round(needs - wide)))
                    P.text(r, x + (0 if turn not in ('Center', 'Right') else (wide - needs) / (2 if turn == 'Center' else 1)), y + i * step, font, c)
        elif k == 'SImage':
            if P:
                P.box(w.get('Image'), x, y, wide, high, fade(self.colour(w.get('ColorAndOpacity'))))
        elif k == 'SEditableTextBox':
            if P:
                self.type_box(w, x, y, wide, high, P)
        elif k in ('SBox', 'SBorder'):
            if P and k == 'SBorder':
                P.box(w.get('BorderImage'), x, y, wide, high, fade(self.colour(w.get('BorderBackgroundColor'))))
            go(w.child, self.settle(w.child, x, y, wide, high, w.get('HAlign', 'HAlign_Fill'), w.get('VAlign', 'VAlign_Fill'), self.pad(w.get('Padding', 2 if k == 'SBorder' else 0))))
        elif k == 'SScaleBox':
            dx, dy = self.desire(w.child)
            f = min(1., wide / max(1., dx), high / max(1., dy))
            x += {'HAlign_Center': (wide - dx * f) / 2, 'HAlign_Right': wide - dx * f}.get(w.get('HAlign', 'HAlign_Center'), 0)
            y += {'VAlign_Center': (high - dy * f) / 2, 'VAlign_Bottom': high - dy * f}.get(w.get('VAlign', 'VAlign_Center'), 0)
            if P:
                P.smaller = f
                P.k *= f
            self.place(w.child, x / f, y / f, dx, dy, P, alpha)
            if P:
                P.k /= f
        elif k == 'SOverlay':
            for s in w.slots:
                go(s.child, around(s, (x, y, wide, high)))
        elif k in ('SVerticalBox', 'SHorizontalBox'):
            down = k == 'SVerticalBox'
            fill = 'FillHeight' if down else 'FillWidth'
            sizes, shares = [], 0.
            for s in w.slots:
                if ('AutoHeight' if down else 'AutoWidth') in s.props:
                    p, d = self.pad(s.props.get('Padding', 0)), self.desire(s.child)
                    sizes.append((d[1] + p.T + p.B) if down else (d[0] + p.L + p.R))
                else:
                    sizes.append(None)
                    shares += s.props.get(fill, 1.)
            room = (high if down else wide) - sum(z for z in sizes if z is not None)
            if P and room < -2:
                P.overflow.append((k, round(-room)))
            at = y if down else x
            for s, z in zip(w.slots, sizes):
                z = max(0., room) * s.props.get(fill, 1.) / shares if z is None else z
                go(s.child, around(s, (x, at, wide, z) if down else (at, y, z, high)))
                at += z
        elif k == 'SScrollBox':
            total, old = self.desire(w)[1], P.clip if P else None
            if P:
                mine = (int(x * P.k), int(y * P.k), int((x + wide) * P.k), int((y + high) * P.k))
                P.clip = (max(mine[0], old[0]), max(mine[1], old[1]), min(mine[2], old[2]), min(mine[3], old[3])) if old else tuple(max(0, m) for m in mine)
            more = total > high + 1
            at = y
            for s in w.slots:
                p = self.pad(s.props.get('Padding', 0))
                z = self.desire(s.child)[1] + p.T + p.B
                go(s.child, around(s, (x, at, wide - (9 if more else 0), z)))
                at += z
            if P:
                if more:
                    P.box(self.solid, x + wide - 7, y, 5, high * high / total, Colour(.12, .10, .08, .5))
                    P.overflow.append(('more to scroll', round(total - high)))
                P.clip = old
        elif k == 'SUniformGridPanel':
            nx, ny = 1 + max(s.cell[0] for s in w.slots), 1 + max(s.cell[1] for s in w.slots)
            for s in w.slots:
                go(s.child, self.settle(s.child, x + s.cell[0] * wide / nx, y + s.cell[1] * high / ny, wide / nx, high / ny, 'HAlign_Fill', 'VAlign_Fill', self.pad(w.get('SlotPadding', 0))))
        elif w.child:
            go(w.child, (x, y, wide, high))

    def type_box(self, w, x, y, wide, high, P):
        style, font = w.get('Style'), w.get('Font')
        if style is None:
            # What the engine gives when nobody says anything: its own dark box.
            P.box(self.solid, x, y, wide, high, Colour(.005, .005, .005))
            ink = Colour(.75, .75, .75)
        else:
            P.box(style.back, x, y, wide, high, style.colour)
            ink = style.ink
        words = w.get('Text')
        P.text(words or w.get('HintText') or '', x + 12, y + (high - measure('Ag', font)[1]) / 2, font, ink if words else Colour(ink.R, ink.G, ink.B, .45))

    def paint(self, w, f, x, y, wide, high, P):
        out, g = Arr(), Geometry(wide, high)
        tick, c = w.program.method(w, 'Tick')
        if tick:
            w.program.invoke(tick, [g, 0., .016], w)
        w.program.invoke(f, [S(), g, S(), out, 0, S(GetColorAndOpacityTint=lambda: Colour(1, 1, 1)), True], w)
        old, q = P.clip, P.k
        P.clip = (max(0, int(x * q)), max(0, int(y * q)), min(P.size[0], int((x + wide) * q)), min(P.size[1], int((y + high) * q)))
        for layer, kind, g2, a in sorted(out, key=lambda e: e[0]):
            turn, at, size = math.degrees(g2.turn) if g2.turn else 0., g2.at, g2.size
            if kind == 'box':
                P.box(a[0], x + at.X, y + at.Y, size.X, size.Y, a[2], turn)
            elif kind == 'text':
                P.text(a[0], x + at.X, y + at.Y, a[1], a[3], turn)
            else:
                P.lines(a[0], x + at.X, y + at.Y, a[2], a[4])
        P.clip = old

    def draw(self, widget, P):
        # Text that breaks into lines knows its width only from the time before.
        for i in range(5):
            self.place(widget, 0, 0, P.wide, P.high, None)
        self.place(widget, 0, 0, P.wide, P.high, P)
