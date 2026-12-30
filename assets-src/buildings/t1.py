import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bscene import *; from bk import *; from masonry import *
S = Scene(); 
a = Piece('a'); brick_field(a, -1.25, 1.25, 0, 3.6, [Hole(0, 1.25, .8, 2.0)]); b = Piece('b'); brick_field(b, -1.25, 1.25, 0, 3.6, [Hole(0, 1.25, .8, 1.8, 'seg')], fine=False)
c = Piece('c'); filler(c, 'seam', 0, 3.6); d = Piece('d'); rubble(d, -1.25, 1.25, 0, 3.6, [Hole(0, 1.25, .8, 2.0)]); e = Piece('e'); filler(e, 'corner', 0, 3.6)
print(a.tris(), b.tris(), d.tris())
S.put(a); S.put(b, 2.5); S.put(c, 1.25); S.put(d, 5); S.put(e, -1.25); S.put(b, -1.25, 1.25, 0, 270)
S.light((45, 235)); S.ground()
S.shot('t1', (2.0, -7.5, 1.7), (2.0, 0, 1.7), 30); S.shot('t2', (-2.2, -1.6, 1.3), (-.7, 0, 1.1), 35)
