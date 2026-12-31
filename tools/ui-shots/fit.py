#!/usr/bin/env python3
"""Does every page fit? python3 tools/ui-shots/fit.py [name ...]
Lays out all pages and the instruments at four screens, with the size of everything and the size of letters at their default and at their largest. What is longer than its list is
allowed: lists have a bar and "more". Anything else that is larger than its place is a fault, and the exit code is 1."""
import sys
sys.dont_write_bytecode = True
import shots
import slate

default, read = {}, shots.Settings.__init__
screens = ((1280, 720), (1512, 850), (1440, 810), (1512, 982), (1728, 1117), (2560, 1440))
bad = 0
for everything, letters in ((125, 100), (160, 100), (125, 160), (160, 160), (80, 80)):
    def init(self):
        read(self)
        self.values['hud.size'], self.values['text.size'] = float(everything), float(letters)
    shots.Settings.__init__ = init
    slate.World.scale = property(lambda self: letters / 100, lambda self, value: None)
    for size in screens:
        for name in sys.argv[1:] or shots.PAGES:
            try:
                lost = [x for x in shots.draw(name, size)[1].overflow if x[0] != 'more to scroll']
            except Exception as e:
                lost = [repr(e)[:150]]
            if lost:
                bad += 1
                print(f'{name} at {size[0]}x{size[1]}, everything {everything}, letters {letters}: {lost[:5]}', flush=True)
print(f'{bad} pages do not fit' if bad else 'Every page fits.')
sys.exit(bool(bad))
