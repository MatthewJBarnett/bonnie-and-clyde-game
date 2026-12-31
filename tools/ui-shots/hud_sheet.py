#!/usr/bin/env python3
"""The instruments as the C++ paints them now, over pictures of the game: python3 tools/ui-shots/hud_sheet.py -> docs/unreal/shots/art/hud_now.jpg. To be held beside hud_goal.jpg."""
import sys
sys.dont_write_bytecode = True
from PIL import Image
import shots

SIZE = (1600, 900)
pictures = []
for name in shots.SCENES:
    picture, _ = shots.draw(name, SIZE)
    pictures.append(picture.convert('RGB').resize((1066, 600), Image.LANCZOS))
rows = (len(pictures) + 1) // 2
sheet = Image.new('RGB', (2 * 1066 + 8, rows * 608), (18, 16, 14))
for i, picture in enumerate(pictures):
    sheet.paste(picture, ((i % 2) * 1074, (i // 2) * 608))
sheet.save(shots.OUT + '/hud_now.jpg', quality=88)
