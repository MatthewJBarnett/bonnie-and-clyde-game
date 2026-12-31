"""What Scripts/by_time.sh runs inside of the editor: the steps of build_all.py named in BC_STEPS, then the editor closes."""
import os
import sys
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Python')
if HERE not in sys.path:
    sys.path.insert(0, HERE)
try:
    import build_all
    build_all.run([q.strip() for q in os.environ.get('BC_STEPS', '').split(',') if q.strip()])
except BaseException as stop:  # noqa: BLE001
    # Again: this editor has done its part, Scripts/editor_until.sh opens the next one. bc/parts.py
    if type(stop).__name__ != 'Again':
        unreal.log_error('build_steps:\n' + traceback.format_exc())
unreal.SystemLibrary.quit_editor()
