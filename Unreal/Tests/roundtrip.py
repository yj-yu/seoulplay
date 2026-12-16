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
    if name in ("WheelGT", "CoupeGT"):
        # Import in metres again and catch a wrong axis, a missing UV
        # layer, an inverted scale, or a partial template export.
        mesh.calc_loop_triangles()
        expected = (49000, 82000) if name == "CoupeGT" else (14000, 26000)
        assert expected[0] < len(mesh.loop_triangles) < expected[1]
        assert {mat.name for mat in mesh.materials} >= {"SmokeGT", "BronzeGT", "RimGT"}
        assert all(p.area > 1e-13 for p in mesh.polygons)
        assert all(abs(n.vector.length - 1) < 0.005 for n in mesh.corner_normals)
        for j in range(3):
            a, b = min(p.co[j] for p in mesh.vertices), max(p.co[j] for p in mesh.vertices)
            if name == "WheelGT":
                assert abs((a + b) * ob.scale[j]) < 0.001
            if j == 2 and name == "CoupeGT":
                assert 0.05 < a * ob.scale[j] < 0.15
        if name == "WheelGT":
            assert abs(ob.dimensions.x - 0.712) < 0.001
            assert abs(ob.dimensions.z - 0.712) < 0.001
            assert 0.30 < ob.dimensions.y < 0.32
        print("Detailed player asset", name, len(mesh.loop_triangles))
    if name in ("Coupe", "CoupeGT"):
        assert 4.5 < ob.dimensions.x < 4.75 and 2 < ob.dimensions.y < 2.5, ob.dimensions
        plate = next(p for p in mesh.polygons if mesh.materials[p.material_index].name == "Plate")
        assert (ob.matrix_world @ plate.center).x < -2.2
    if name.startswith("Shop"):
        assert (ob.matrix_world @ Vector((0, 0, 0))).length < 0.01
        assert 9.95 < ob.dimensions.y < 10.1
print("FBX round trip OK:", len(slots))
