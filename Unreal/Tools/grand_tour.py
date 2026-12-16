"""Rebuild the detailed player coupé and wheels from the stock SeoulPlay FBX.

Run from Unreal with blender -b -t 4 --python-exit-code 1 -P Tools/grand_tour.py.
Model in metres, forward X, vertical Z. Keep the same pivots, tyre contact
patch, plate UVs and paint as the commuter model. The FBX export uses cm.
"""

import json
from itertools import pairwise
from math import cos, pi, sin, tau
from pathlib import Path

import bpy
from mathutils import Vector

ART = Path(__file__).resolve().parents[1] / "Art"
FOLDER = ART / "Meshes"
MATERIALS = {
    #               linear RGB             roughness  metallic
    "WeaveGT": ((0.016, 0.020, 0.024), 0.34, 0.16),
    "TyreGT": ((0.019, 0.020, 0.023), 0.73, 0.0),
    "RimGT": ((0.43, 0.465, 0.51), 0.175, 0.88),
    "RotorGT": ((0.194, 0.181, 0.164), 0.365, 0.76),
    "BronzeGT": ((0.547, 0.37, 0.155), 0.286, 0.83),
    "IntakeGT": ((0.027, 0.032, 0.039), 0.36, 0.62),
    "SmokeGT": ((0.058, 0.077, 0.102), 0.224, 0.79),
    "EnamelGT": ((0.758, 0.092, 0.014), 0.237, 0.44),
}


class Kit:
    def __init__(self):
        self.positions = []
        self.faces = []
        self.codes = []
        self.uv = []
        self.splits = []
        self.id = {}

    def vertex(self, p):
        key = tuple(round(t, 7) for t in p)
        if key not in self.id:
            self.id[key] = len(self.positions)
            self.positions.append(tuple(t * 100.0 for t in p))
        return self.id[key]

    def face(self, material, corners, normals=None, uv=None, out=None):
        ids = [self.vertex(p) for p in corners]
        assert len(set(ids)) == len(ids), (material, corners)
        mapping = uv if uv is not None else [(0, 0), (1, 0), (1, 1), (0, 1)][: len(ids)]
        ns = normals if normals is not None else [(0.0, 0.0, 0.0)] * len(ids)
        if out is not None:
            a, b, c = map(Vector, corners[:3])
            if (b - a).cross(c - a).dot(Vector(out)) < 0:
                ids = ids[::-1]
                mapping = mapping[::-1]
                ns = ns[::-1]
        self.faces.append(ids)
        self.uv.extend(mapping)
        self.codes.append(material)
        self.splits.extend(ns)

    def tube(self, mat, path, radius, sides=8):
        path = list(map(Vector, path))
        prev, old = [], []
        tangent = None
        for i, p in enumerate(path):
            direction = (path[min(i + 1, len(path) - 1)] - path[max(0, i - 1)]).normalized()
            if tangent is None:
                tangent = direction.cross(Vector((0, 0, 1)) if abs(direction.z) < 0.79 else Vector((0, 1, 0)))
            tangent = (tangent - direction * direction.dot(tangent)).normalized()
            cross = direction.cross(tangent)
            ns = [cos(j * tau / sides) * tangent + sin(j * tau / sides) * cross for j in range(sides)]
            ring = [p + radius * n for n in ns]
            if i:
                for j in range(sides):
                    k = (j + 1) % sides
                    self.face(
                        mat, [prev[j], prev[k], ring[k], ring[j]], [old[j], old[k], ns[k], ns[j]], out=ns[j]
                    )
            prev, old = ring, ns

    def box(self, mat, p, s):
        x, y, z = p
        l, w, h = (t * 0.5 for t in s)
        q = [(x + u * l, y + v * w, z + t * h) for t in [-1, 1] for v in [-1, 1] for u in [-1, 1]]
        for f in ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (1, 3, 7, 5), (3, 2, 6, 7), (2, 0, 4, 6)):
            self.face(mat, [q[i] for i in f])

    def export(self, name, palette):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.positions, [], self.faces)
        mesh.update()
        slots = list(dict.fromkeys(self.codes))
        for key in slots:
            mat = bpy.data.materials.new(key)
            mat.diffuse_color = (*palette["materials"][key]["rgb"], 1)
            mesh.materials.append(mat)
        dots = mesh.uv_layers.new(name="UVMap").data
        for item, value in zip(dots, self.uv, strict=True):
            item.uv = value
        index = {key: j for j, key in enumerate(slots)}
        for face, key in zip(mesh.polygons, self.codes, strict=True):
            face.material_index = index[key]
            face.use_smooth = True
        # Explicit normals on spun and curved parts, hard facets on cut
        # sections. Preserve boundaries even if adjacent corners coincide.
        normals = [
            n if any(n) else mesh.polygons[f].normal
            for f, poly in enumerate(mesh.polygons)
            for n in self.splits[poly.loop_start : poly.loop_start + poly.loop_total]
        ]
        mesh.normals_split_custom_set(normals)
        mesh.update()
        assert not mesh.validate(verbose=True, clean_customdata=False), name
        scene = bpy.context.scene
        scene.unit_settings.system = "METRIC"
        scene.unit_settings.scale_length = 0.01
        ob = bpy.data.objects.new("SM_" + name, mesh)
        scene.collection.objects.link(ob)
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        bpy.ops.export_scene.fbx(
            filepath=str(FOLDER / (name + ".fbx")),
            use_selection=True,
            global_scale=1,
            apply_unit_scale=True,
            axis_forward="-Y",
            axis_up="Z",
            use_mesh_modifiers=False,
            mesh_smooth_type="FACE",
            bake_anim=False,
            add_leaf_bones=False,
            object_types={"MESH"},
            path_mode="STRIP",
        )
        palette["meshes"][name] = slots
        print(
            name,
            len(mesh.vertices),
            "vertices",
            len(mesh.loop_triangles),
            "triangles",
            len(slots),
            "materials",
        )


def panels(k):
    """Bisect the curved surfaces along tangent-preserving Hermite arcs.
    Share the midpoint position across split normals and UV charts.
    """
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(FOLDER / "Coupe.fbx"), use_image_search=False)
    (ob,) = bpy.context.scene.objects
    mesh = ob.data
    mesh.calc_loop_triangles()
    rot = ob.matrix_world.to_3x3().inverted().transposed()
    positions = [ob.matrix_world @ p.co for p in mesh.vertices]
    normals = [(rot @ n.vector).normalized() for n in mesh.corner_normals]
    tex = mesh.uv_layers.active.data
    midpoints = {}
    sharp = {tuple(sorted(edge.vertices)) for edge in mesh.edges if edge.use_edge_sharp}
    for tri in mesh.loop_triangles:
        material = mesh.materials[tri.material_index].name
        ix = tri.vertices
        pos = [positions[i] for i in ix]
        ns = [normals[j] for j in tri.loops]
        uv = [tex[j].uv.copy() for j in tri.loops]
        if material not in {"Paint", "Glass", "Head", "Brake"}:
            if material == "Steel" and min(p.z for p in pos) > 1.15:
                material = "WeaveGT"
            if material == "Steel" and max(p.z for p in pos) < 0.19:
                material = "WeaveGT"
            k.face(material, pos, ns, uv)
            continue
        for i, j in ((0, 1), (1, 2), (2, 0)):
            pair = tuple(sorted((ix[i], ix[j])))
            if pair not in midpoints:
                m = (pos[i] + pos[j]) * 0.5
                d = pos[j] - pos[i]
                if pair not in sharp and ns[i].dot(ns[j]) > 0.77:
                    delta = (ns[j] * d.dot(ns[j]) - ns[i] * d.dot(ns[i])) * 0.125
                    m += delta * min(1.0, 0.0045 / max(0.000001, delta.length))
                midpoints[pair] = m
            pos.append(midpoints[pair])
            ns.append((ns[i] + ns[j]).normalized())
            uv.append((uv[i] + uv[j]) * 0.5)
        for ids in ((0, 3, 5), (1, 4, 3), (2, 5, 4), (3, 4, 5)):
            k.face(material, [pos[i] for i in ids], [ns[i] for i in ids], [uv[i] for i in ids])


def caliper(k, side, front):
    """Fixed enamel hardware behind the moving spokes.

    Keep the upper front mount narrow at steering lock. The rear clamp
    spans the leading sector of the larger, fixed-axis wheel well.
    """
    x, y = (1.425, 0.88) if front else (-1.425, 0.902)
    arc = 0.235 if front else 0.414
    bearing = pi / 2 if front else 0.12
    low, high = (0.076, 0.084) if front else (0.057, 0.095)

    def bracket(j, r, t):
        angle = bearing + arc * (j / 7 - 1)
        return x + r * cos(angle), (y + t) * side, 0.355 + r * sin(angle)

    for j in range(14):
        for start, end in ((0.141, 0.149), (0.149, 0.202), (0.202, 0.214)):
            k.face(
                "EnamelGT" if start != 0.141 else "SmokeGT",
                [
                    bracket(j, start, high),
                    bracket(j, end, high),
                    bracket(j + 1, end, high),
                    bracket(j + 1, start, high),
                ],
                out=(0, side, 0),
            )
        for r in [0.141, 0.214]:
            k.face(
                "EnamelGT",
                [bracket(j, r, low), bracket(j + 1, r, low), bracket(j + 1, r, high), bracket(j, r, high)],
            )
    for j in [0, 14]:
        k.face(
            "SmokeGT",
            [
                bracket(j, 0.141, low),
                bracket(j, 0.214, low),
                bracket(j, 0.214, high),
                bracket(j, 0.141, high),
            ],
        )
    for j in [3, 11]:
        k.tube("RimGT", [bracket(j, 0.157, high + 0.0005), bracket(j, 0.197, high + 0.0005)], 0.0024, 6)


def body(palette):
    k = Kit()
    panels(k)
    # Folded splitter with a drawn metal lip, and a second, inset
    # honeycomb behind the original vertical guides.
    for side in [-1, 1]:
        k.tube(
            "RimGT",
            [
                (2.344, 0.025 * side, 0.159),
                (2.343, 0.57 * side, 0.159),
                (2.313, 0.803 * side, 0.156),
                (2.253, 0.942 * side, 0.151),
                (2.112, 0.975 * side, 0.147),
                (1.973, 0.978 * side, 0.157),
            ],
            0.007,
        )
        k.tube(
            "SmokeGT",
            [
                (2.351, 0.025 * side, 0.437),
                (2.345, 0.504 * side, 0.433),
                (2.324, 0.578 * side, 0.407),
                (2.324, 0.568 * side, 0.273),
                (2.326, 0.511 * side, 0.243),
                (2.348, 0.025 * side, 0.243),
            ],
            0.007,
        )
        # Direction indicators and guides along the mirror caps.
        k.tube(
            "SmokeGT",
            [
                (0.762, 0.963 * side, 0.88),
                (0.766, 1.071 * side, 0.881),
                (0.735, 1.11 * side, 0.887),
                (0.647, 1.118 * side, 0.886),
            ],
            0.007,
        )
        k.tube(
            "BronzeGT",
            [(0.772, 0.973 * side, 0.886), (0.775, 1.076 * side, 0.887), (0.742, 1.114 * side, 0.893)],
            0.0034,
            6,
        )
        # Undercut side sill continues underneath the door. No changes
        # to the wheel well or the clearance between tyre and fender.
        strip = [
            (-1.009, 1.015, 0.157),
            (-0.876, 1.046, 0.152),
            (-0.476, 1.06, 0.139),
            (0.311, 1.04, 0.131),
            (0.807, 1.03, 0.127),
            (1.039, 1.01, 0.155),
        ]
        for (x0, z0, h0), (x1, z1, h1) in pairwise(strip):
            a = (x0, z0 * side, h0)
            b = (x1, z1 * side, h1)
            c = (x1, (z1 + 0.02) * side, h1 - 0.049)
            d = (x0, (z0 + 0.02) * side, h0 - 0.049)
            k.face("WeaveGT", [a, b, c, d], out=(0, side, 0))
            k.face(
                "WeaveGT",
                [a, b, (x1, 0.913 * side, h1 + 0.018), (x0, 0.913 * side, h0 + 0.018)],
                out=(0, 0, 1),
            )
            k.face(
                "WeaveGT",
                [d, c, (x1, 0.913 * side, h1 - 0.02), (x0, 0.913 * side, h0 - 0.02)],
                out=(0, 0, -1),
            )
        k.tube("BronzeGT", [(a, (b + 0.02) * side, c - 0.049) for a, b, c in strip], 0.005, 6)
        # Small conductors, diffuser vanes, and the capped sides of the spoiler.
        for i in range(3):
            k.tube(
                "SmokeGT",
                [(2.318, 0.619 * side, 0.303 + 0.046 * i), (2.315, 0.835 * side, 0.303 + 0.046 * i)],
                0.0045,
                6,
            )
            k.box("WeaveGT", (-2.147, (0.326 + 0.118 * i) * side, 0.157), (0.249, 0.024, 0.173))
        k.box("WeaveGT", (-2.155, 0.918 * side, 0.867), (0.167, 0.028, 0.069))
        k.box("SmokeGT", (-2.128, 0.607 * side, 0.822), (0.087, 0.034, 0.106))
        k.tube("RimGT", [(-2.161, 0.608 * side, 0.806), (-2.194, 0.608 * side, 0.862)], 0.005)
        k.tube(
            "SmokeGT",
            [
                (-2.27, 0.51 * side, 0.181),
                (-2.253, 0.768 * side, 0.163),
                (-2.097, 0.927 * side, 0.157),
                (-1.924, 0.964 * side, 0.151),
            ],
            0.008,
        )
        for front in (True, False):
            caliper(k, side, front)
    # Black anodised grille cells. The bevel is modelled rather than
    # floating over the front fascia in the shadow and reflection passes.
    for row in range(5):
        for col in range(-14, 15):
            w = col * 0.037 + (0.0185 if row % 2 else 0.0)
            if abs(w) > 0.515:
                continue
            h = 0.276 + 0.0317 * row

            def point(i, r, depth, w=w, h=h):
                a = (i + 0.5) * tau / 6
                return 2.3475 - 0.006 * w * w + depth, w + r * cos(a), h + r * sin(a)

            for i in range(6):
                k.face(
                    "IntakeGT",
                    [
                        point(i, 0.0208, 0),
                        point(i + 1, 0.0208, 0),
                        point(i + 1, 0.018, -0.002),
                        point(i, 0.018, -0.002),
                    ],
                    out=(1, 0, 0),
                )
    # Two folded strokes form an original enamel emblem on both ends.
    for side, height, depth in [(1, 0.363, 2.362), (-1, 0.579, -2.272)]:
        k.box("SmokeGT", (depth, 0.0, height), (0.019, 0.122, 0.065))
        for sign in (-1, 1):
            k.tube(
                "RimGT",
                [
                    (depth + 0.012 * side, 0.0, height + 0.017),
                    (depth + 0.012 * side, sign * 0.036, height - 0.012),
                    (depth + 0.012 * side, sign * 0.045, height - 0.003),
                ],
                0.0043,
                8,
            )
    k.export("CoupeGT", palette)


def wheel(palette):
    k = Kit()

    def radial(r, y, a):
        return r * cos(a), y, r * sin(a)

    def lathe(mat, profile, steps=80):
        # Profile in radius and axial position. Travel upwards (+Y) on
        # the outside of the tyre, back down the inside of the barrel.
        def pair(i, j):
            a = i * tau / steps
            r, y = profile[j]
            return radial(r, y, a)

        for j in range(len(profile) - 1):
            r0, y0 = profile[j]
            r1, y1 = profile[j + 1]
            dr, dy = r1 - r0, y1 - y0
            size = (dr * dr + dy * dy) ** 0.5

            def normal(i, dy=dy, dr=dr, size=size):
                return radial(dy / size, -dr / size, i * tau / steps)

            for i in range(steps):
                a, b = normal(i), normal(i + 1)
                k.face(
                    mat, [pair(i, j), pair(i, j + 1), pair(i + 1, j + 1), pair(i + 1, j)], [a, a, b, b], out=a
                )

    # Actual grooves in the running surface, bead and sidewall shoulders.
    half = [
        (0.356, 0.0),
        (0.356, 0.013),
        (0.348, 0.016),
        (0.348, 0.022),
        (0.356, 0.025),
        (0.356, 0.067),
        (0.347, 0.072),
        (0.347, 0.077),
        (0.355, 0.081),
        (0.354, 0.101),
        (0.348, 0.12),
        (0.336, 0.132),
        (0.319, 0.139),
        (0.295, 0.141),
        (0.278, 0.14),
        (0.27, 0.132),
    ]
    lathe("TyreGT", [(r, -y) for r, y in half[:0:-1]] + half, 96)
    lathe("SmokeGT", [(0.267, 0.139), (0.246, 0.14), (0.246, -0.14), (0.267, -0.139)])
    for side in [-1, 1]:

        def ring(mat, profile, steps=80, side=side):
            lathe(mat, [(r, y * side) for r, y in profile[::side]], steps)

        ring("TyreGT", [(0.328, 0.137), (0.325, 0.139), (0.322, 0.138)])
        ring("TyreGT", [(0.304, 0.14), (0.303, 0.142), (0.300, 0.142), (0.298, 0.14)])
        ring("RimGT", [(0.269, 0.121), (0.279, 0.136), (0.276, 0.151), (0.271, 0.154), (0.267, 0.147)])
        ring("BronzeGT", [(0.259, 0.146), (0.256, 0.149), (0.251, 0.149), (0.25, 0.143)])
        ring("SmokeGT", [(0.269, 0.143), (0.26, 0.148), (0.244, 0.131), (0.242, 0.091)])
        ring("RotorGT", [(0.211, 0.017), (0.211, 0.049), (0.209, 0.054), (0.111, 0.054), (0.10, 0.047)])
        ring(
            "SmokeGT",
            [(0.128, 0.052), (0.123, 0.065), (0.08, 0.068), (0.076, 0.128), (0.06, 0.141), (0.001, 0.141)],
            64,
        )
        ring("RimGT", [(0.048, 0.14), (0.046, 0.149), (0.042, 0.149), (0.04, 0.14)], 48)
        ring("BronzeGT", [(0.015, 0.141), (0.015, 0.148), (0.002, 0.148)], 36)
        for a in range(5):
            for j in range(8):

                def bolt(i, r, h, a=a, side=side):
                    angle = a * tau / 5
                    x, y, z = radial(0.057, h * side, angle)
                    return x + r * cos(i * pi / 4), y, z + r * sin(i * pi / 4)

                k.face(
                    "RimGT",
                    [
                        bolt(j, 0.008, 0.14),
                        bolt(j + 1, 0.008, 0.14),
                        bolt(j + 1, 0.006, 0.15),
                        bolt(j, 0.006, 0.15),
                    ],
                    out=(0, side, 0),
                )
        # Recessed, offset slots and two rows of ventilation holes.
        for i in range(48):
            a = i * tau / 48

            def slot(r, t, d=0.055, side=side, a=a):
                return radial(r, d * side, a + t)

            k.face(
                "IntakeGT",
                [slot(0.193, -0.03), slot(0.2, -0.019), slot(0.171, 0.088), slot(0.166, 0.081)],
                out=(0, side, 0),
            )
            for r, offset in ((0.155, 0.011), (0.193, 0.062)):

                def hole(j, r=r, offset=offset, slot=slot):
                    b = tau * j / 6
                    return slot(r + 0.0036 * cos(b), offset + 0.0036 / r * sin(b))

                k.face("WeaveGT", [hole(j) for j in range(6)], [(0, side, 0)] * 6, [(0, 0)] * 6)

            def emboss(r, t, h, side=side, a=a):
                return radial(r, h * side, a + t)

            k.face(
                "TyreGT",
                [
                    emboss(0.303, 0, 0.142),
                    emboss(0.305, 0.024, 0.142),
                    emboss(0.321, 0.07, 0.139),
                    emboss(0.32, 0.053, 0.139),
                ],
                out=(0, side, 0),
            )
        # Seven split, concave spokes. Machined leading faces rise over
        # a recessed dark web. Each fork reaches into the inner barrel.
        for blade in range(7):
            turn = blade * tau / 7
            for fork in [-1, 1]:
                profile = [
                    (0.064, 0.123, 0.0, 0.19),
                    (0.107, 0.111, 0.036, 0.156),
                    (0.136, 0.114, 0.092, 0.121),
                    (0.194, 0.13, 0.174, 0.068),
                    (0.236, 0.141, 0.219, 0.045),
                    (0.261, 0.137, 0.243, 0.063),
                ]

                def edge(j, u, d, profile=profile, side=side, turn=turn, fork=fork):
                    r, y, bend, width = profile[j]
                    return radial(r, (y + d) * side, turn + fork * (bend + width * u) + 0.39 * r)

                for j in range(len(profile) - 1):
                    for u, v, h0, h1, mat in [
                        (-1, -0.64, -0.003, 0.008, "SmokeGT"),
                        (-0.64, 0.52, 0.008, 0.011, "RimGT"),
                        (0.52, 0.68, 0.011, 0.01, "BronzeGT"),
                        (0.68, 1, 0.01, -0.004, "SmokeGT"),
                    ]:
                        k.face(
                            mat,
                            [edge(j, u, h0), edge(j + 1, u, h0), edge(j + 1, v, h1), edge(j, v, h1)],
                            out=(0, side, 0),
                        )
                    for u in [-1, 1]:
                        h = -0.003 if u < 0 else -0.004
                        k.face(
                            "SmokeGT",
                            [edge(j, u, h), edge(j + 1, u, h), edge(j + 1, u, -0.023), edge(j, u, -0.023)],
                            out=radial(u * fork, 0, turn + pi * 0.5),
                        )
        # Single balancing valve on the rim.
        k.tube("WeaveGT", [(0.239, 0.117 * side, 0.079), (0.216, 0.143 * side, 0.073)], 0.006)
    k.export("WheelGT", palette)


if __name__ == "__main__":
    palette = json.loads((ART / "palette.json").read_text())
    for name, (rgb, rough, metal) in MATERIALS.items():
        palette["materials"][name] = {
            "rgb": rgb,
            "rough": rough,
            "metal": metal,
            "emission": 0,
            "tex": None,
            "nor": None,
        }
    body(palette)
    wheel(palette)
    (ART / "palette.json").write_text(json.dumps(palette, separators=(",", ":")) + "\n")
