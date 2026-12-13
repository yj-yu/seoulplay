"""Bake the C++ drive test as an editable Blender camera take at 30 fps."""

import bpy
import csv
from math import cos, sin, radians, pi, hypot, atan2
from mathutils import Vector
from pathlib import Path

work = Path(__file__).resolve().parent / "_work"
with (work / "chase.csv").open() as f:
    rows = [list(map(float, r)) for r in list(csv.reader(f))[1:]][::2]
bpy.ops.wm.open_mainfile(filepath=str(work / "AfterRain.blend"), load_ui=False)
scene = bpy.context.scene
scene.render.fps = 30
scene.frame_start = 1
scene.frame_end = len(rows)
car = scene.objects["Coupe"]
wheels = [o for o in scene.objects if o.name.startswith("Wheel")]
buses = sorted((o for o in scene.objects if o.name.startswith("Bus")), key=lambda o: o.name)
assert len(wheels) == 4 and len(buses) == 3
for ob in scene.objects:
    if ob.name.startswith("Rider"):
        ob.hide_render = ob.hide_viewport = True
    if ob.type == "LIGHT" and ob.data.type == "POINT":
        if ob.data.energy in (18, 64):
            ob.parent = car
            ob.location -= car.location
        if ob.data.energy == 104:
            ob.parent = buses[0]
            ob.location = (-(ob.location.x - buses[0].location.x), 4.88, 0.68)
for ob in wheels:
    ob.parent = car
    ob.location -= car.location


def key(ob, prop):
    ob.keyframe_insert(data_path=prop, frame=frame)


cam = scene.camera
heading = 0
for frame, (x, y, yaw, steer, roll, speed, *traffic) in enumerate(rows, 1):
    car.location.x = x
    car.location.y = y
    car.rotation_euler = (0, radians(speed * steer * 0.077), -yaw)
    key(car, "location")
    key(car, "rotation_euler")
    for ob in wheels:
        ob.rotation_euler = (-roll, 0, -steer * radians(25) if ob.location.y > 0 else 0)
        key(ob, "rotation_euler")
    for ob, lane, along in zip(buses, (-2.15, 2.15, -153.2), traffic):
        ob.location = (lane, along, 0)
        key(ob, "location")
    # Ease from the rear quarter into an over-the-boot tracking camera.
    heading += (yaw - heading) * 0.176
    orbit = 0.39 * max(0, 1 - frame / 103) ** 2
    angle = heading - orbit
    dist = 6.64 + speed * 0.044
    height = 1.42 + 0.055 * abs(speed)
    cam.location = (x - sin(angle) * dist, y - cos(angle) * dist, height)
    point = Vector((x + sin(yaw) * 2.6, y + cos(yaw) * 2.6, 1.16))
    dx, dy, dz = point - cam.location
    q = atan2(dx, dy)
    q += 2 * pi * round((angle - q) / (2 * pi))
    cam.rotation_euler = (pi / 2 + atan2(dz, hypot(dx, dy)), 0, -q)
    key(cam, "location")
    key(cam, "rotation_euler")

scene.render.filepath = "//frames/seoul-"
scene.render.use_motion_blur = True
scene.render.motion_blur_shutter = 0.36
scene.render.use_persistent_data = True
scene.frame_set(1)
for area in bpy.context.screen.areas:
    if area.type == "VIEW_3D":
        area.spaces.active.region_3d.view_perspective = "CAMERA"
bpy.ops.wm.save_as_mainfile(filepath=str(work / "SeoulPlay-Chase.blend"), compress=True)
print("Saved", len(rows), "frames,", len(rows) / 30, "seconds")
