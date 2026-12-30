"""Shortcut for `cast.py clyde ...`: tools/blender.sh assets-src/cast/clyde.py [draft|final] [views]"""
import sys, os, runpy
d = os.path.dirname(os.path.abspath(__file__)); sys.argv = [os.path.join(d, 'cast.py'), 'clyde'] + (sys.argv[1:] or ['draft']); runpy.run_path(sys.argv[0], run_name='__main__')
