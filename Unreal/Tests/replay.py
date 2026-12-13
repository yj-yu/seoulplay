"""Compare the baked Blender camera take to every other 60 Hz C++ sample."""

import bpy, csv, math
from pathlib import Path

work = Path(__file__).resolve().parents[1] / "Tools/_work"
bpy.ops.wm.open_mainfile(filepath=str(work / "SeoulPlay-Chase.blend"), load_ui=False)
scene = bpy.context.scene
with (work / "chase.csv").open() as f:
    rows = [list(map(float, r)) for r in list(csv.reader(f))[1:]][::2]
assert len(rows) == scene.frame_end and scene.render.fps == 30
assert all(i.packed_file for i in bpy.data.images if i.source == "FILE")
car = scene.objects["Coupe"]
for n, (x, y, yaw, steer, roll, speed, *traffic) in enumerate(rows, 1):
    scene.frame_set(n)
    assert math.dist((x, y), tuple(car.location)[:2]) < 0.0001
    assert abs(car.rotation_euler.z + yaw) < 0.0001
    assert math.dist(car.location, scene.camera.location) < 10
    for wheel in ["Wheel", "Wheel.001", "Wheel.002", "Wheel.003"]:
        ob = scene.objects[wheel]
        assert math.dist(car.location, ob.matrix_world.translation) < 2.1
        assert abs(ob.rotation_euler.x + roll) < 0.0001
    for bus, along in zip(["Bus", "Bus.001", "Bus.002"], traffic):
        assert abs(scene.objects[bus].location.y - along) < 0.0001
print("Checked all poses", len(rows))
