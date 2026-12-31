"""Draws the interface over the pictures of first_minute.py, with the letters, colours and sizes of BCUI (BCUIStyle.h, BCPagesFront.cpp, SBCHud.cpp), and puts them in a row."""
import json, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); UI = REPO + '/unreal/BonnieClyde/Content/Data/UI/'; RAW = REPO + '/.tmp/postcards/first_%s.jpg'
W, H = 1152, 748; K = H / 1080                                   # the interface is always 1080 units high
s = lambda v: round(255 * (12.92 * v if v < .0031308 else 1.055 * v ** (1 / 2.4) - .055)); C = lambda r, g, b, a=1.: (s(r), s(g), s(b), round(a * 255))
INK, FADED, CREAM, ORANGE = C(.012, .010, .008), C(.115, .082, .048), C(.91, .83, .66), C(.95, .70, .30)
font = lambda f, z: ImageFont.truetype(UI + {'t': 'BCText.ttf', 'b': 'BCTextBold.ttf', 'h': 'BCHead.ttf'}[f], z * 96 / 72 * K)


class Page:
    def __init__(p, im): p.im = im.convert('RGB').resize((W, H)).convert('RGBA')
    def box(p, x, y, w, h, c): o = Image.new('RGBA', p.im.size); ImageDraw.Draw(o).rectangle([x * K, y * K, (x + w) * K, (y + h) * K], fill=c); p.im.alpha_composite(o)
    def text(p, t, x, y, f, c, align=0., shade=False):
        d = ImageDraw.Draw(p.im); x = x * K - d.textlength(t, font=f) * align
        if shade: d.text((x + 1.5 * K, y * K + 1.5 * K), t, font=f, fill=(0, 0, 0, 200))
        d.text((x, y * K), t, font=f, fill=c)
    def wrap(p, t, f, w):
        d = ImageDraw.Draw(p.im); out = ['']
        for q in t.split(): out = out[:-1] + [(out[-1] + ' ' + q).strip()] if d.textlength(out[-1] + ' ' + q, font=f) <= w * K else out + [q]
        return out
    def para(p, t, x, y, w, f, c, align=0., shade=False):
        high = sum(f.getmetrics()) / K
        for i, l in enumerate(p.wrap(t, f, w)): p.text(l, x + w * align, y + i * high, f, c, align, shade)
        return high * len(p.wrap(t, f, w))
    def pic(p, n, x, y, w, h, nine=0):
        im = Image.open(UI + n + '.png').convert('RGBA'); w, h = round(w * K), round(h * K)
        if nine:
            e, r, o = round(im.width * nine), round(im.width * nine * K), Image.new('RGBA', (w, h)); a, b, X, Y = (0, e, im.width - e, im.width), (0, e, im.height - e, im.height), (0, r, w - r, w), (0, r, h - r, h)
            for i in range(3):
                for j in range(3): o.paste(im.crop((a[i], b[j], a[i + 1], b[j + 1])).resize((max(1, X[i + 1] - X[i]), max(1, Y[j + 1] - Y[j]))), (X[i], Y[j]))
            im = o
        else: im = im.resize((w, h))
        p.im.alpha_composite(im, (round(x * K), round(y * K)))
    def paper(p, x, y, w, h):
        t = Image.open(UI + 'newsprint.png').convert('RGBA'); o = Image.new('RGBA', (round(w * K), round(h * K))); [o.paste(t, (i, j)) for i in range(0, o.width, t.width) for j in range(0, o.height, t.height)]; o.putalpha(240); p.im.alpha_composite(o, (round(x * K), round(y * K)))


def title():
    p = Page(Image.open(RAW % 'title')); p.pic('sheet', 70, 25, 790, 1030, .125); x, w = 128, 674; y = 71
    p.text('Vol. I, No. 1', x, y, font('t', 11), FADED); p.text('Dallas, Texas', x + w / 2, y, font('t', 11), FADED, .5); p.text('Price two cents', x + w, y, font('t', 11), FADED, 1.)
    [p.box(x, v, w, 2, INK) for v in (y + 26, y + 31, y + 152, y + 157)]; p.text('BONNIE & CLYDE', x + w / 2, y + 36, font('h', 66), INK, .5); y += 174
    p.pic('p_clyde', x, y, 192, 240); p.pic('p_bonnie', x + 202, y, 192, 240); h = p.para('PAIR SOUGHT IN FIVE STATES', x + 412, y, w - 412, font('h', 24), INK)
    p.para('Officers ask the public to watch for a fast Ford and a young couple of good manners. Do not approach them. Those who have met them say they were polite, tired and in a hurry.', x + 412, y + h + 8, w - 412, font('t', 13), INK); y += 256; p.box(x, y, w, 1, INK); y += 18
    for a, b in (('New or saved game', 'Play alone or with up to five friends.'), ('Join a friend', "Type in your friend's code, or pick a game on your home network."), ('Settings', 'Graphics, sound, controls, text size and subtitles.'), ('Quit the game', '')): p.text(a, x + 16, y, font('h', 25), INK); p.text(b, x + 16, y + 42, font('t', 14), FADED); y += 82
    p.text('A story from the years 1930 to 1934. Officers and townspeople have invented names.', x, 985, font('t', 11), FADED); return p.im


def wait():
    r = next(q for q in json.load(open(UI + 'stills.json'))['stills'] if q['picture'] == 'still_grapevine'); im = Image.open(UI + r['picture'] + '.png').convert('RGB'); w = max(W, H * 1.5); im = im.resize((round(w), round(w / 1.5))); p = Page(im.crop(((im.width - W) // 2, (im.height - H) // 2, (im.width + W) // 2, (im.height + H) // 2)))
    f, g = font('b', 17), font('t', 17); help_ = r['help'].replace('{Interact}', '[E]').replace('{Map}', '[M]'); n = len(p.wrap(r['caption'], f, 560)) + len(p.wrap(help_, g, 560)); high = n * sum(f.getmetrics()) / K + 78; x = W / K - 640 if r['right'] else 80; y = 70 if r['top'] else 1080 - high - 60
    p.box(x - 24, y - 18, 608, high + 18, (0, 0, 0, 184)); p.text('Loading...', x, y, font('h', 22), ORANGE); y += 40; y += p.para(r['caption'], x, y, 560, f, CREAM) + 12; p.para(help_, x, y, 560, g, CREAM); return p.im


def town():
    p = Page(Image.open(RAW % 'town')); wide = W / K; bar = 1080 * .105; p.box(0, 0, wide, bar, (0, 0, 0, 255)); p.box(0, 1080 - bar, wide, bar + 2, (0, 0, 0, 255)); f = font('b', 22); t = "Radio announcer: Good morning, everybody in Grapevine, Texas. It's Monday, May 29th, 1933. One in four American workers has no job."
    L = p.wrap(t, f, min(1050, wide - 790)); h = sum(f.getmetrics()) / K; y = 1080 - bar - 22 - h * len(L); m = max(ImageDraw.Draw(p.im).textlength(l, font=f) for l in L) / K; p.box(wide / 2 - m / 2 - 16, y - 6, m + 32, h * len(L) + 12, (0, 0, 0, 153))
    for i, l in enumerate(L):
        p.text(l, wide / 2, y + i * h, f, C(.97, .94, .86), .5)
        if not i: p.text('Radio announcer:', wide / 2 - ImageDraw.Draw(p.im).textlength(l, font=f) / K / 2, y, f, ORANGE)
    return p.im


def walk():
    p = Page(Image.open(RAW % 'walk')); f = font('t', 15); t = 'Walk with [W] [A] [S] [D] and look around with the mouse. Hold [Shift] to run.'; L = p.wrap(t, f, 570); h = sum(f.getmetrics()) / K; m = max(ImageDraw.Draw(p.im).textlength(l, font=f) for l in L) / K; c = W / K / 2
    p.paper(c - m / 2 - 20, 27, m + 40, h * len(L) + 26); [p.text(l, c, 40 + i * h, f, INK, .5) for i, l in enumerate(L)]; return p.im


if __name__ == '__main__':
    rows = [(title, '1  Title: Main Street, 6:20 in the morning'), (wait, '2  Waiting: the same street as a photograph'), (town, '3  Opening: the same street, a quarter past nine'), (walk, '4  First step: across from the bank')]
    g, cap = 14, 34; out = Image.new('RGB', (2 * W + 3 * g, 2 * (H + cap) + 3 * g + 30), (24, 22, 20)); d = ImageDraw.Draw(out); f = ImageFont.truetype(UI + 'BCText.ttf', 21)
    for i, (fn, name) in enumerate(rows): x, y = g + i % 2 * (W + g), g + i // 2 * (H + cap + g); out.paste(fn().convert('RGB'), (x, y)); d.text((x, y + H + 5), name, font=f, fill=(225, 215, 190))
    d.text((g, out.height - 34), 'Our models in Blender, the interface drawn over them from its code. Not pictures of the game: air, exposure and ground are different in the engine.', font=f, fill=(170, 160, 140)); out.save(REPO + '/docs/unreal/shots/art/first_minute.jpg', quality=88)
