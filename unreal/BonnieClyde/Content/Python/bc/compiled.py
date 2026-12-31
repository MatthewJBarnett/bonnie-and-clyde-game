"""Compiles a material and remembers when that did not work. build_all.py asks after each step, and a step that leaves a broken material has failed.
On 31 December 2026 the sky was made with a warning only, the import said "everything is there", and the first player read a text of the engine where the sky should be."""
import unreal

_broken = {}


def material(target):
    """The errors, as MaterialEditingLibrary.recompile_material gives them. Whoever tries several ways: only the last one of a material counts."""
    errors = [str(error) for error in unreal.MaterialEditingLibrary.recompile_material(target) or ()]
    if errors:
        _broken[target.get_name()] = errors[0]
        unreal.log_error('compiled: %s does not compile: %s' % (target.get_name(), ' / '.join(errors[:4])))
    else:
        _broken.pop(target.get_name(), None)
    return errors


def take():
    """name -> first error of all that are broken now, and forgets them."""
    found = dict(_broken)
    _broken.clear()
    return found
