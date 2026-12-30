"""Really empties a material or a material function before it is built again.

One call of the engine walks its list while it shortens it, so every other node stays behind (seen in 5.8). Mostly that is only waste, but a second output
for clouds stops the material. So: repeat until nothing is left, or until nothing changes any more."""
import unreal

MEL = unreal.MaterialEditingLibrary


def _repeat(target, delete, number):
    count = getattr(MEL, number, None)
    if not count:
        for _ in range(16):  # halves each time: enough for 65,000 nodes
            delete(target)
        return
    left = count(target)
    while left:
        delete(target)
        now = count(target)
        if now >= left:
            unreal.log_warning('%s: %d old nodes stay' % (target.get_name(), now))
            break
        left = now


def material(target):
    _repeat(target, MEL.delete_all_material_expressions, 'get_num_material_expressions')


def function(target):
    _repeat(target, MEL.delete_all_material_expressions_in_function, 'get_num_material_expressions_in_function')
