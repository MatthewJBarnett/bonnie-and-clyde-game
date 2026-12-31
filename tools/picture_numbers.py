"""Reads pictures of the game with numbers instead of taste.   python3 tools/picture_numbers.py <folder or files> [skin=x0,y0,x1,y1] [any_name=...]     (parts of the picture, 0 to 1)
                                                             python3 tools/picture_numbers.py light     what things should be on the screen at each height of the sun
Needs numpy and pillow. For each picture: how the light is spread, how much is lost in black and white, the bluest sky, the road in front of the camera, and how much fine detail the
road has (a street with the smallest textures has none). Beside it the range a good picture has at that hour. "scene" turns the film curve and grading of our settings round:
1.0 is a white sheet lying in the noon sun; at noon the camera then opens by one stop (bc.Noon). Local exposure, bloom and fog are not turned round."""
import glob
import math
import os
import sys
import numpy as np
from PIL import Image

XYZ = np.array([[.4124564, .3575761, .1804375], [.2126729, .7151522, .0721750], [.0193339, .1191920, .9503041]])
D60 = np.array([[1.01303, .00610531, -.014971], [.00769823, .998165, -.00503203], [-.00284131, .00468516, .924507]])
AP1 = np.array([[.6624541811, .1340042065, .1561876870], [.2722287168, .6740817658, .0536895174], [-.0055746495, .0040607335, 1.0103391003]])
AP0 = np.array([[.9525523959, 0, .0000936786], [.3439664498, .7281660966, -.0721325464], [0, 0, 1.0088251844]])
IN = np.linalg.inv(AP1) @ D60 @ XYZ
OUT = np.linalg.inv(IN)
SWAP = np.linalg.inv(AP0) @ AP1
BLUE = np.linalg.inv(SWAP) @ np.array([[.9404372683, -.0183068787, .0778696104], [.0083786969, .8286599939, .1629613092], [.0005471261, -.0008833746, 1.0003362486]]) @ SWAP
UNBLUE = np.linalg.inv(BLUE)
Y709 = np.array([.2126, .7152, .0722])


def film(x, slope=.84, toe=.50, shoulder=.30, white=.04):
    """The engine's film curve with the numbers of ABCEnvironmentRig::DrawPicture."""
    low, high = 1 - toe, 1 + white - shoulder
    b = .18 / low - 1
    at = math.log10(.18) - .5 * math.log((1 + b) / (1 - b)) * low / slope
    line = (1 - toe) / slope - at
    top = shoulder / slope - line
    lx = np.log10(np.maximum(x, 1e-10))
    mid = slope * (lx + line)
    t = np.where(lx < at, 2 * low / (1 + np.exp(-2 * slope / low * (lx - at))), mid)
    s = np.where(lx > top, 1 + white - 2 * high / (1 + np.exp(2 * slope / high * (lx - top))), mid)
    k = np.clip((lx - at) / (top - at), 0, 1)
    k = 1 - k if top < at else k
    k = (3 - 2 * k) * k * k
    return t + (s - t) * k


def screen(scene):
    """Light in the scene to 0..255 on the screen. scene: (..., 3)."""
    a = np.asarray(scene, float) @ IN.T
    y = (a @ AP1[1])[..., None]
    a = np.maximum(0, y + (a - y) * .90)
    a = np.maximum(a / .18, 0) ** 1.03 * .18
    k = np.clip((y - .5) / .5, 0, 1)
    a = a * (1 + (np.array([1.02, 1.006, .97]) - 1) * (3 - 2 * k) * k * k)
    a = a + (a @ BLUE.T - a) * .6
    y = (a @ AP1[1])[..., None]
    t = film(np.maximum(0, y + (a - y) * .96))
    y = (t @ AP1[1])[..., None]
    t = np.maximum(0, y + (t - y) * .93)
    t = np.clip((t + (t @ UNBLUE.T - t) * .6) @ OUT.T, 0, 1)
    return np.where(t < .0031308, 12.92 * t, 1.055 * np.maximum(t, 1e-9) ** (1 / 2.4) - .055) * 255


def scene_of(code):
    """The other way, by Newton's method on the logarithm."""
    code = np.asarray(code, float)
    v = code / 255
    p = np.log(np.maximum(np.where(v > .04045, ((v + .055) / 1.055) ** 2.4, v / 12.92), 2e-3))
    for _ in range(25):
        f = screen(np.exp(p)) - code
        j = np.stack([(screen(np.exp(p + np.eye(3)[i] * 1e-3)) - screen(np.exp(p))) / 1e-3 for i in range(3)], -1)
        p = p - np.clip(np.linalg.solve(j + np.eye(3) * .05, f[..., None])[..., 0], -.7, .7)
        if np.abs(f).max() < .3:
            break
    return np.exp(p)


# Reflected share of light, red green blue.
THINGS = {'white sheet': (.80, .79, .76), 'pale dirt road': (.33, .24, .145), 'concrete': (.36, .33, .28), 'red brick': (.20, .085, .055), 'white paint, old': (.62, .59, .52), 'dry grass': (.30, .24, .12), 'green leaves': (.07, .11, .035), 'light skin': (.48, .30, .21), 'dark skin': (.13, .075, .05)}


def light(altitude):
    """(sun on the ground, sun square on, sky, all in units of a white sheet at noon as red green blue; stops the camera opens against the flat meter) at a height of the sun in degrees."""
    s = math.sin(math.radians(altitude))
    air = 1 / (s + .15 * (altitude + 3.885) ** -1.253)
    through = np.exp(-np.array([.12, .20, .345]) * air) * 1.0
    square = through * 1.36
    sky = np.array([.075, .115, .185]) * min(1, .25 + .85 * s)
    flat, up = square * s + sky, square * math.cos(math.radians(altitude)) / math.pi + sky / 2 + (square * s + sky) * .125
    ev = math.log2(max(flat @ Y709, 1e-6) * 114000 / 2.5)
    k = min(1, max(0, (ev - 11) / 3.5))
    k = k * k * (3 - 2 * k)
    # The meter follows the light; low sun keeps the old, darker limit.
    meter = math.log2(flat @ Y709) + .73 * (1 - k)
    return square * s, square, sky, meter + max(-1.1, .5 * math.log2(up @ Y709 / (flat @ Y709))) * k + .25 * (1 - k)


def table():
    print('On the screen, 0 to 255. Lying: on the ground. Facing: turned to the sun. Shade: a wall in shade across from a sunny street.\n')
    for name, altitude in (('noon in May, sun 79 degrees', 79), ('nine or three o\'clock, 45', 45), ('an hour and a half after sunrise, 17', 17), ('35 minutes after sunrise, 7', 7)):
        flat, square, sky, meter = light(altitude)
        gain = 2 ** -meter
        facing = square * max(.0, math.cos(math.radians(altitude))) + sky * .5 + (flat + sky) * np.array(THINGS['pale dirt road']) * .5
        shade = sky * .45 + (flat + sky) * np.array(THINGS['pale dirt road']) * .4
        print(name)
        for thing, a in THINGS.items():
            show = lambda e: '%4d %3d %3d' % tuple(screen(np.array(a) * e * gain).round())
            print('   %-18s lying %s    facing %s    shade %s' % (thing, show(flat + sky), show(facing), show(shade)))


# Hour: middle value, darkest tenth, brightest twentieth, lost in black (below 12) and white (above 250) in percent, blue to red of the clearest sky on the screen.
GOOD = {
    'noon': dict(p50=(120, 180), p10=(28, 70), p95=(190, 238), black=(0, 4), white=(0, 1.5), sky=(1.15, 1.9), detail=(2.2, 9)),
    'low': dict(p50=(60, 135), p10=(16, 50), p95=(170, 242), black=(0, 8), white=(0, 3), sky=(.75, 1.7), detail=(1.6, 9)),
    'dusk': dict(p50=(35, 85), p10=(8, 28), p95=(100, 210), black=(0, 20), white=(0, 1.5), sky=(1.1, 2.2), detail=(.8, 9)),
    'night': dict(p50=(10, 40), p10=(3, 16), p95=(60, 170), black=(5, 55), white=(0, 1), sky=None, detail=(.5, 9)),
    'room': dict(p50=(60, 125), p10=(14, 45), p95=(150, 230), black=(0, 8), white=(0, 2), sky=None, detail=None),
}
HOUR = {'twelve_01': 'low', 'twelve_02': 'dusk', 'twelve_03': 'noon', 'twelve_04': 'low', 'twelve_05': 'noon', 'twelve_06': 'low', 'twelve_07': 'low', 'twelve_08': 'low', 'twelve_09': 'noon', 'twelve_10': 'low', 'twelve_11': 'low', 'twelve_12': 'noon'}


def hour_of(name):
    n = os.path.basename(name).lower()
    for key, hour in HOUR.items():
        if key in n:
            return hour
    for words, hour in ((('night',), 'night'), (('inside', 'room', 'interior', 'cinema'), 'room'), (('dusk',), 'dusk'), (('title', 'sunset', 'dawn', 'morning', 'evening', 'field'), 'low')):
        if any(w in n for w in words):
            return hour
    return 'noon'


def read(path, parts):
    im = np.asarray(Image.open(path).convert('RGB').resize((1600, 900), Image.LANCZOS), float)
    y = im @ Y709
    hour = hour_of(path)
    top = im[:330].reshape(-1, 3)
    # The clearest sky: smooth, not dark, bluer than the rest.
    blue = top[top.sum(1) > 180]
    sky = blue[np.argsort(blue[:, 0] - blue[:, 2])[:max(1, len(blue) // 100)]].mean(0) if len(blue) else np.zeros(3)
    road = im[700:880, 560:1040]
    small = y[700:880, 560:1040]
    around = (small[1:-1, :-2] + small[1:-1, 2:] + small[:-2, 1:-1] + small[2:, 1:-1]) / 4
    got = dict(p50=np.percentile(y, 50), p10=np.percentile(y, 10), p95=np.percentile(y, 95), black=(y < 12).mean() * 100, white=(y > 250).mean() * 100, sky=sky[2] / max(sky[0], 1), detail=np.abs(small[1:-1, 1:-1] - around).mean())
    print('\n%s   (%s)' % (os.path.basename(path), hour))
    for key, value in got.items():
        good = GOOD[hour][key]
        if good:
            print('   %-7s %6.1f   good %g to %g   %s' % (key, value, *good, 'ok' if good[0] <= value <= good[1] else 'TOO LOW' if value < good[0] else 'TOO HIGH'))
    named = {'road': road.reshape(-1, 3).mean(0), 'sky': sky}
    for name, (x0, y0, x1, y1) in parts.items():
        named[name] = im[int(y0 * 900):max(int(y1 * 900), int(y0 * 900) + 1), int(x0 * 1600):max(int(x1 * 1600), int(x0 * 1600) + 1)].reshape(-1, 3).mean(0)
    for name, code in named.items():
        s = scene_of(code)
        print('   %-7s on the screen %3d %3d %3d   scene %.3f %.3f %.3f   light %.3f   red to blue %.2f' % (name, *code.round(), *s, s @ Y709, s[0] / s[2]))


def main(args):
    if args == ['light']:
        return table()
    parts = {a.split('=')[0]: [float(v) for v in a.split('=')[1].split(',')] for a in args if '=' in a}
    files = [f for a in args if '=' not in a for f in (sorted(glob.glob(a + '/*.jpg') + glob.glob(a + '/*.png')) if os.path.isdir(a) else [a])]
    if not files:
        sys.exit(__doc__)
    for f in files:
        read(f, parts)


if __name__ == '__main__':
    main(sys.argv[1:])
