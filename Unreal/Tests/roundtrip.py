"""Read exported FBXs back into Blender to check material names, scale and axes."""

from pathlib import Path
import bpy, json
from mathutils import Vector

art = Path(__file__).resolve().parents[1] / "Art"
slots = json.loads((art / "palette.json").read_text())["meshes"]
for name, names in slots.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(art / "Meshes" / (name + ".fbx")), use_image_search=False)
    objects = list(bpy.context.scene.objects)
    assert len(objects) == 1 and objects[0].type == "MESH", name
    ob = objects[0]
    mesh = ob.data
    assert len(mesh.vertices) > 0 and len(mesh.polygons) > 0 and mesh.uv_layers, name
    assert sorted(names) == sorted(m.name for m in mesh.materials), name
    assert len(set(p.material_index for p in mesh.polygons)) == len(names), name
    if name == "Coupe":
        assert 4.5 < ob.dimensions.x < 4.75 and 2 < ob.dimensions.y < 2.5, ob.dimensions
        plate = next(p for p in mesh.polygons if mesh.materials[p.material_index].name == "Plate")
        assert (ob.matrix_world @ plate.center).x < -2.2
    if name.startswith("Shop"):
        assert (ob.matrix_world @ Vector((0, 0, 0))).length < 0.01
        assert 9.95 < ob.dimensions.y < 10.1
print("FBX round trip OK:", len(slots))
