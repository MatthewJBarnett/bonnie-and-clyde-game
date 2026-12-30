"""All printed matter in one go (about 25 minutes on four busy cores):

    uv run --with skia-python --with numpy --with pillow python assets-src/brands/print_all.py [billboards] [posters] [print]

Linux needs libegl1. Only the parts named are made; a few billboards: python assets-src/brands/billboards.py ott_left muir_sea; a few groups: python assets-src/brands/print.py marks ads."""
import sys, subprocess, os
H = os.path.dirname(os.path.abspath(__file__))
for p in sys.argv[1:] or ['billboards', 'posters', 'print']: subprocess.run([sys.executable, f'{H}/{p}.py'], check=True)
