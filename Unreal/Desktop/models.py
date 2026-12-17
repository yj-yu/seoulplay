"""Convert our FBX files into a portable triangle stream using Blender 4.3."""

import json
import struct
import sys
from pathlib import Path

import bpy

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "Desktop"))
from people import residents
from room import build_room

out = root / "Desktop/data"
out.mkdir(exist_ok=True)
materials = json.loads((root / "Art/palette.json").read_text())["materials"]
parts = json.loads((root / "Content/Seoul/City.json").read_text())["parts"]
with (out / "vehicles.bin").open("wb") as file:
    for name in ["Coupe", "Wheel", "CoupeGT", "WheelGT", "Bus", "Cityliner", "CoachGlass", "CoachWheel", *("Rider" + p for p in parts)]:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(
            filepath=str(root / "Art/Meshes" / (name + ".fbx")), use_image_search=False
        )
        (ob,) = bpy.context.scene.objects
        mesh = ob.data
        mesh.calc_loop_triangles()
        count = len(mesh.loop_triangles) * 3
        origin = parts.get(name[5:], [0, 0, 0])
        print(name, count, tuple(round(x, 3) for x in ob.dimensions))
        file.write(struct.pack("<24s3fI", name.encode(), origin[1], origin[0], origin[2], count))
        rot = ob.matrix_world.to_3x3().inverted().transposed()
        normals = mesh.corner_normals
        uvs = mesh.uv_layers.active.data
        for tri in mesh.loop_triangles:
            mat = mesh.materials[tri.material_index].name
            color = materials[mat]["rgb"]
            code = {
                "Paint": 1,
                "Head": 2,
                "Brake": 3,
                "Plate": 4,
                "Glass": 5,
                "Aluminum": 6,
                "Bulb": 7,
                "visor": 5,
                "WeaveGT": 70,
                "TyreGT": 71,
                "RimGT": 72,
                "RotorGT": 73,
                "BronzeGT": 74,
                "IntakeGT": 75,
                "SmokeGT": 76,
                "EnamelGT": 77,
                "LapisE": 78,
                "PearlE": 79,
                "SealE": 80,
                "WindowE": 81,
                "RouteE": 82,
                "VinylE": 83,
                "CeilingE": 84,
                "RiderE": 85,
                "RailE": 86,
                "CoveE": 87,
                "StepE": 88,
                "SeatE": 89,
                "ReefE": 90,
            }.get(mat, 0)
            for i in tri.loops:
                p = ob.matrix_world @ mesh.vertices[mesh.loops[i].vertex_index].co
                n = (rot @ normals[i].vector).normalized()
                uv = uvs[i].uv
                file.write(
                    struct.pack(
                        "<8f4B",
                        p.x,
                        -p.y,
                        p.z,
                        n.x,
                        -n.y,
                        n.z,
                        uv.x,
                        1 - uv.y,
                        *(round(c ** (1 / 2.2) * 255) for c in color),
                        code,
                    )
                )
    residents(file)
    build_room(file)
