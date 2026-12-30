"""Memory of the shapes that rays meet: takes small things out of it for good, and lists what is left.

The engine never lets go of the ray tracing shape of a mesh without levels of detail. A cup or a book does nothing for bounced light, and reflections on
the screen show it anyway. Run it once after an import, in the editor or as a commandlet:  import bc.ray_memory as r; r.run()
Look first, change nothing:  r.run(dry=True)
"""
import unreal

FOLDER = '/Game/Generated'
# cm. The longest side of a thing that rays may miss.
SMALL = 45.0
# Shadows of lamps come from rays as well: what people wear, hold and drive keeps its shape.
KEEP = ('weapon', 'gun', 'hat', 'character', 'cast', 'people', 'vehicle', 'car_', 'wheel', 'lamp', 'cube', 'plane', 'box')


def run(dry=False):
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    found = registry.get_assets_by_path(FOLDER, recursive=True)
    names = [str(a.package_name) for a in found if str(a.asset_class_path.asset_name) == 'StaticMesh']
    changed, large = 0, []
    with unreal.ScopedSlowTask(len(names), 'Ray tracing memory') as task:
        task.make_dialog(True)
        for name in names:
            if task.should_cancel():
                break
            task.enter_progress_frame(1)
            mesh = unreal.EditorAssetLibrary.load_asset(name)
            if not isinstance(mesh, unreal.StaticMesh) or not mesh.get_editor_property('support_ray_tracing'):
                continue
            size = mesh.get_bounds().box_extent * 2.0
            longest = max(size.x, size.y, size.z)
            if longest >= SMALL or any(word in name.lower() for word in KEEP):
                large.append((mesh.get_num_triangles(0), mesh.get_num_lods(), name))
                continue
            changed += 1
            if not dry:
                mesh.set_editor_property('support_ray_tracing', False)
                unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    large.sort(reverse=True)
    unreal.log('ray_memory: %d meshes, %d small ones %s, %d stay' % (len(names), changed, 'would be taken out' if dry else 'taken out', len(large)))
    # Of a Nanite mesh this counts the simple version, which is what the rays use.
    for triangles, lods, name in large[:40]:
        unreal.log('ray_memory: %9d triangles, %d level(s)  %s' % (triangles, lods, name))
    return changed
