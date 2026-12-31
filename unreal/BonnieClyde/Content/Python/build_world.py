"""What Scripts/world.sh runs inside of the editor: one stage of bc/world.py between the frames of the window, then the editor closes.
STAGE, TOWN, ONLY (steps to repeat, with commas) and KEEP=1 (leave the editor open) come from the environment."""
import os
import sys
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__)) if '__file__' in globals() else os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), 'Python')
if HERE not in sys.path:
    sys.path.insert(0, HERE)
RESULT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport', 'world_result.txt')


def finished(ok):
    os.makedirs(os.path.dirname(RESULT), exist_ok=True)
    with open(RESULT, 'w', encoding='utf-8') as f:
        f.write('done\n' if ok else 'done, with something left out\n')
    if not os.environ.get('KEEP'):
        unreal.SystemLibrary.quit_editor()


try:
    from bc import world
    if os.environ.get('STAGE') == 'art':
        # The order of docs/unreal/GRAPHICS.md. Only what is new or has changed is imported.
        import build_all
        finished(not build_all.run(['materials', 'import_art', 'stage']))
        raise SystemExit
    only = [q.strip() for q in os.environ.get('ONLY', '').split(',') if q.strip()]
    world.start(os.environ.get('STAGE', 'grapevine'), os.environ.get('TOWN') or None, only or None, finished)
except SystemExit:
    pass
except BaseException as stop:  # noqa: BLE001
    if type(stop).__name__ == 'Again':
        # This editor has done its part, Scripts/editor_until.sh opens the next one. bc/parts.py
        unreal.SystemLibrary.quit_editor()
    else:
        unreal.log_error('world:\n' + traceback.format_exc())
        finished(False)
