"""Loaded by Python itself, because tools/blender.sh puts this folder on PYTHONPATH. On computers without the Linux font folder it sends
font paths to BC_FONTS, the folder that holds liberation/ and freefont/. Does nothing when BC_FONTS is not set."""
import os

_LINUX = '/usr/share/fonts/truetype'
_HERE = os.environ.get('BC_FONTS')


def _moved(path):
    if isinstance(path, (str, os.PathLike)):
        text = os.fspath(path)
        if text.startswith(_LINUX):
            return _HERE + text[len(_LINUX):]
        if text.startswith('/usr/share/fonts'):
            return _HERE + text[len('/usr/share/fonts'):]
    return path


if _HERE and not os.path.isdir(_LINUX):
    import glob as _glob
    _HERE = _HERE.rstrip('/')
    _find = _glob.glob
    _glob.glob = lambda pattern, *a, **k: _find(_moved(pattern), *a, **k)
    try:
        from PIL import ImageFont as _F
        _load = _F.truetype
        _F.truetype = lambda font=None, *a, **k: _load(_moved(font), *a, **k)
    except ImportError:
        pass
