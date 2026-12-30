from fk import *; from fmat import *
@asset('zz_test')
def f():
    box(OAK, (1, .5, .04), (0, 0, .7))
    for x in (-.45, .45):
        for y in (-.2, .2):
            with share('leg'): lathe(OAK, [(.02, 0), (.025, .1), (.02, .12), (.03, .3), (.02, .5), (.035, .55), (.035, .7)], (x, y, 0), 10)
    panel(MAHOG, .4, .5, RAISED(.07), (0, -.22, .15), frame=.07)
    cushion(leather('5a2a18'), .4, .35, .1, (0, 0, .74))
    tube(BRASS, [(-.45, 0, .74), (-.45, 0, 1.), (-.2, 0, 1.1), (.3, 0, .9)], .015, 8, smooth=4)
    extrude(paint('5a7a6a'), [(0, 0), (.06, 0), (.06, .02), (.03, .05), (0, .06)], .4, 'x', (.2, 0, .85))
    box(enamel(), (.15, .15, .2), (.35, .1, .74), paint={'f': [lambda: art(lambda d, w, h: (d.rectangle((10, 10, w - 10, h - 10), fill='#a01c12'), text(d, (w / 2, h / 2), 'COFFEE', 60, 'white')), 200, 260)]})
    loft(enamel(), .3, .2, [(0, 0), (0, .1), (.01, .11), (.02, .1), (.03, .02), (.06, .01)], .05, (-.3, 0, .74))
