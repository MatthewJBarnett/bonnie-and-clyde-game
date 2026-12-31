#!/usr/bin/env python3
"""The marks of jobs, in their own colours: python3 tools/ui-shots/job_icons.py -> Content/Data/UI/i_job_story.png (gold star), i_job_side.png (blue round, dollar sign), i_goal.png (yellow dot), i_way.png (yellow, points down at the place)."""
import math
import os
from PIL import Image, ImageDraw, ImageFont

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../unreal/BonnieClyde/Content/Data/UI/')
N, BIG = 128, 4
DARK = (24, 17, 10, 255)


def save(name, paint):
    picture = Image.new('RGBA', (N * BIG, N * BIG), DARK[:3] + (0,))
    paint(ImageDraw.Draw(picture))
    picture.resize((N, N), Image.LANCZOS).save(OUT + name + '.png', optimize=True)


def star(d, r, inner, colour):
    c = N * BIG / 2
    reach = lambda i: (r if i % 2 == 0 else r * inner) * BIG
    d.polygon([(c + math.sin(i * math.pi / 5) * reach(i), c + 4 * BIG - math.cos(i * math.pi / 5) * reach(i)) for i in range(10)], fill=colour)


def ring(d, r, colour):
    c = N * BIG / 2
    d.ellipse((c - r * BIG, c - r * BIG, c + r * BIG, c + r * BIG), fill=colour)


def story(d):
    star(d, 63, .47, DARK)
    star(d, 51, .47, (246, 190, 45, 255))


def side(d):
    ring(d, 60, DARK)
    ring(d, 52, (38, 104, 196, 255))
    font = ImageFont.truetype(OUT + 'BCTextBold.ttf', 88 * BIG)
    d.text((N * BIG / 2, N * BIG / 2), '$', font=font, fill=(255, 250, 235, 255), anchor='mm')


def goal(d):
    ring(d, 58, DARK)
    ring(d, 49, (255, 205, 60, 255))


def way(d):
    """Points down, at the place."""
    k = BIG
    d.polygon([(8 * k, 14 * k), (120 * k, 14 * k), (64 * k, 122 * k)], fill=DARK)
    d.polygon([(24 * k, 23 * k), (104 * k, 23 * k), (64 * k, 102 * k)], fill=(255, 205, 60, 255))


def key(d):
    """The cap of a key: coloured by the game."""
    d.rounded_rectangle((0, 0, N * BIG - 1, N * BIG - 1), 10 * BIG, fill=(255, 255, 255, 255))


if __name__ == '__main__':
    save('i_job_story', story)
    save('i_job_side', side)
    save('i_goal', goal)
    save('i_way', way)
    save('i_key', key)
