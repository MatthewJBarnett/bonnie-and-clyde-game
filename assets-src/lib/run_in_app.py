"""Runs a script inside the Blender app as if it had been started with Python: see tools/blender.sh."""
import os, runpy, sys
args = sys.argv[sys.argv.index('--') + 1:]
script = os.path.abspath(args[0])
sys.path[:0] = [os.path.dirname(script), os.path.dirname(os.path.abspath(__file__))]
sys.argv = [script] + args[1:]
runpy.run_path(script, run_name='__main__')
