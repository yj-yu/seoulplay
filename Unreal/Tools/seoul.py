"""Seoul street set, in metres, +Y forward. Run inside Blender 4.3."""

import bpy, sys, json, math, random
from math import pi, cos, sin, radians
from pathlib import Path
from mathutils import Vector, Matrix

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "Art"
ASSETS = ROOT.parent / "assets"
data = json.loads((ROOT / "Tools/_work/coupe.json").read_text())
rng = random.Random(37)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
MATS = {}
library = {}
placed = []
lamps = []
obstacles = []


def color(s):
    return [((int(s[i : i + 2], 16) / 255 + 0.055) / 1.055) ** 2.4 for i in [0, 2, 4]]


def mat(name, s, r=0.48, m=0, e=0, tex=None, nor=None):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    bs = material.node_tree.nodes.get("Principled BSDF")
    nodes = material.node_tree.nodes
    link = material.node_tree.links.new
    rgb = color(s)
    bs.inputs["Base Color"].default_value = (*rgb, 1)
    bs.inputs["Emission Color"].default_value = (*rgb, 1)
    bs.inputs["Roughness"].default_value = r
    bs.inputs["Metallic"].default_value = m
    bs.inputs["Emission Strength"].default_value = e
    if name in ["Paint", "Road", "Glass"]:
        bs.inputs["Coat Weight"].default_value = 0.65 if name != "Road" else 0.47
        bs.inputs["Coat Roughness"].default_value = 0.095

    def image(path):
        node = nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(str(path), check_existing=True)
        return node.outputs[0]

    if tex:
        source = image(tex)
        link(source, bs.inputs["Base Color"])
        if e:
            link(source, bs.inputs["Emission Color"])
    if nor:
        mapping = nodes.new("ShaderNodeNormalMap")
        amount = 0.21 if name == "Road" else 0.44
        mapping.inputs["Strength"].default_value = amount
        src = image(nor)
        src.node.image.colorspace_settings.name = "Non-Color"
        link(src, mapping.inputs["Color"])
        link(mapping.outputs[0], bs.inputs["Normal"])
    if name == "Road":
        # Pooled water breaks up the mirror surface.
        noise = nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 1.2
        noise.inputs["Detail"].default_value = 7
        uv = nodes.new("ShaderNodeTexCoord")
        link(uv.outputs["UV"], noise.inputs["Vector"])
        ramp = nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.41
        ramp.color_ramp.elements[0].color = (0.068, 0.068, 0.068, 1)
        ramp.color_ramp.elements[1].position = 0.61
        ramp.color_ramp.elements[1].color = (0.47, 0.47, 0.47, 1)
        link(noise.outputs["Fac"], ramp.inputs[0])
        link(ramp.outputs[0], bs.inputs["Roughness"])
        link(ramp.outputs[0], bs.inputs["Coat Roughness"])
        mult = nodes.new("ShaderNodeMath")
        mult.operation = "MULTIPLY"
        mult.inputs[1].default_value = 0.82
        link(ramp.outputs[0], mult.inputs[0])
        link(mult.outputs[0], mapping.inputs["Strength"])
    MATS[name] = dict(
        rgb=rgb,
        rough=r,
        metal=m,
        emission=e,
        tex=tex.name if tex else None,
        nor=nor.name if nor else None,
    )
    return name


mat("Road", "47464b", 0.24, 0.08, 0, ASSETS / "asphalt_02_Diffuse.jpg", ASSETS / "asphalt_02_nor_gl.jpg")
mat(
    "Pave",
    "a99f90",
    0.37,
    0.06,
    0,
    ASSETS / "concrete_pavement_02_Diffuse.jpg",
    ASSETS / "concrete_pavement_02_nor_gl.jpg",
)
mat("Plaster", "968480", 0.82, 0, 0, ASSETS / "concrete_wall_004_Diffuse.jpg")
mat("Brick", "7f4b32", 0.86, 0, 0, ASSETS / "brick_wall_10_Diffuse.jpg")
for name, em, rough in [
    ("Office", 0.44, 0.21),
    ("Neon", 2.18, 0.28),
    ("Film", 1.72, 0.35),
    ("Plate", 0.47, 0.3),
]:
    mat(name, "ffffff", rough, 0.08, em, ART / (name + ".png"))
mat("Glass", "243648", 0.14, 0.76)
mat("Steel", "343b40", 0.28, 0.69)
mat("Aluminum", "919fa5", 0.26, 0.74)
mat("White", "c2c2ad")
mat("Trim", "161921", 0.33, 0.28)
mat("Ivory", "dacfb8", 0.48)
mat("Ruby", "911c15")
mat("Teal", "185459")
mat("Orange", "db5720")
mat("Gold", "ffb729", 0.31)
mat("Wood", "6a4026")
mat("Slate", "35323a")
mat("Black", "080b10", 0.67)
mat("Head", "c2eeff", 0.2, 0.1, 19)
mat("Brake", "ff0219", 0.16, 0.02, 14)
mat("Bulb", "ffb65c", 0.31, 0, 9)
mat("Walk", "34ffbe", 0.3, 0, 8)
mat("Paint", "29456e", 0.19, 0.8)
mat("Tyre", "111117", 0.61)
mat("Wine", "6d1721", 0.24)
mat("Coat", "494d5e")
mat("Skin", "a97053")
mat("Amber", "b33f13")
mat("BusBlue", "114d9f", 0.31, 0.53)


def unique_mesh(name, v, faces, matnames, uvs, smooth=False):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(v, [], faces)
    mesh.update()
    slots = list(dict.fromkeys(matnames))
    for s in slots:
        mesh.materials.append(bpy.data.materials[s])
    uv = mesh.uv_layers.new(name="UVMap")
    for poly, uvset, m in zip(mesh.polygons, uvs, matnames):
        poly.material_index = slots.index(m)
        poly.use_smooth = smooth
        for ii, q in zip(poly.loop_indices, uvset):
            uv.data[ii].uv = q
    library[name] = mesh
    return mesh


class Kit:
    def __init__(self):
        self.v = []
        self.faces = []
        self.mat = []
        self.uv = []

    def face(self, m, corners, uv=None):
        start = len(self.v)
        self.v.extend(corners)
        self.faces.append(list(range(start, len(self.v))))
        self.mat.append(m)
        if uv is None:
            w = (Vector(corners[0]) - Vector(corners[1])).length / 4
            h = (Vector(corners[0]) - Vector(corners[-1])).length / 4
            uv = [(0, 0), (w, 0), (w, h), (0, h)][: len(corners)]
        self.uv.append(uv)

    def box(self, m, x, y, z, w, d, h):
        a, b = x - w / 2, x + w / 2
        c, f = y - d / 2, y + d / 2
        g, k = z - h / 2, z + h / 2
        self.face(m, [(a, c, g), (b, c, g), (b, c, k), (a, c, k)])
        self.face(m, [(b, c, g), (b, f, g), (b, f, k), (b, c, k)])
        self.face(m, [(b, f, g), (a, f, g), (a, f, k), (b, f, k)])
        self.face(m, [(a, f, g), (a, c, g), (a, c, k), (a, f, k)])
        self.face(m, [(a, c, k), (b, c, k), (b, f, k), (a, f, k)])
        self.face(m, [(a, f, g), (b, f, g), (b, c, g), (a, c, g)])

    def ad(self, x, y, z, w, h, num=None, m="Neon", side=0):
        if num is None:
            uv = [(0, 0), (1, 0), (1, 1), (0, 1)]
        else:
            u = num % 4 * 0.25
            v = 1 - (num // 4) * 0.25 - (0.25 if side else 0.125)
            uv = [
                (u + 0.002, v + 0.002),
                (u + 0.248, v + 0.002),
                (u + 0.248, v + 0.123),
                (u + 0.002, v + 0.123),
            ]
            if side:
                uv = uv[1:] + uv[:1]
        vec = (0, side, 0) if side else (1, 0, 0)
        self.face(
            m,
            [
                (x + i * w * vec[0] / 2, y + i * w * vec[1] / 2, z + j * h / 2)
                for i, j in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            ],
            uv,
        )

    def rod(self, m, a, b, r, n=8):
        a, b = Vector(a), Vector(b)
        d = (b - a).normalized()
        u = d.orthogonal().normalized() * r
        v = d.cross(u)
        pts = [u * cos(2 * pi * i / n) + v * sin(2 * pi * i / n) for i in range(n)]
        for i, p in enumerate(pts):
            q = pts[(i + 1) % n]
            self.face(m, [a + p, a + q, b + q, b + p])

    def finish(self, name):
        return unique_mesh(name, self.v, self.faces, self.mat, self.uv)


def put(name, x, y, z=0, yaw=0, scale=(1, 1, 1), game=True):
    o = bpy.data.objects.new(name, library[name])
    scene.collection.objects.link(o)
    o.location = (x, y, z)
    o.rotation_euler.z = radians(yaw)
    o.scale = scale
    if game:
        placed.append([name, x, y, z, yaw, *scale])
    return o


def light(p, c, energy, r, kind="POINT", game=True):
    if game:
        lamps.append([*p, c, energy, r])
    if abs(p[0]) > 48 or not -85 < p[1] < 45:
        return
    l = bpy.data.lights.new("Practical", kind)
    l.energy = energy
    l.color = color(c)
    if kind == "AREA":
        l.shape = "DISK"
        l.size = r
    else:
        l.shadow_soft_size = r
    o = bpy.data.objects.new("Practical", l)
    scene.collection.objects.link(o)
    o.location = p
    return o


def shop(i):
    k = Kit()
    b = k.box
    h = [13, 20, 10, 17, 23, 13, 10, 16, 14, 21, 18, 16][i]
    wall = ["Plaster", "Slate", "Brick", "Plaster", "Steel", "Brick"][i % 6]
    b(wall, 0, 6, h / 2, 9.98, 12, h)
    b("Trim", 0, -0.08, 1.73, 9.96, 0.2, 3.44)
    for j in range(5):
        x = -3.92 + j * 1.96
        if i in [0, 7] and j in [0, 1, 2]:
            b("Steel", x, -0.2, 1.63, 1.96, 0.04, 3.17)
            for r in range(26):
                b("Aluminum", x, -0.239, 0.2 + 0.116 * r, 1.96, 0.038, 0.018)
        else:
            b("Glass", x, -0.2, 1.62, 1.94, 0.06, 3.07)
            # Reflected shop window, service counter and a shallow display case.
            rng.randrange(3)  # Preserve the district seed across display variants.
            if i in [3, 6, 11]:
                b("Wood", x, -0.339, 0.65, 1.9, 0.27, 0.92)
                b("Steel", x, -0.371, 1.13, 1.91, 0.34, 0.059)
                b("Bulb", x, -0.32, 2.83, 1.76, 0.12, 0.055)
                if j != 3:
                    k.ad(x, -0.438, 1.782, 0.689, 1.036, None, "Film")
                b("Gold", x - 0.56, -0.42, 1.26, 0.068, 0.067, 0.214)
            elif i in [2, 5, 9] and j % 2 == 0:
                k.ad(x, -0.253, 1.441, 1.28, 1.915, None, "Film")
                b("Steel", x, -0.272, 2.405, 1.5, 0.137, 0.088)
                b("Head", x, -0.289, 2.35, 1.46, 0.11, 0.019)
            elif j != 3 and (j + i) % 2 == 0:
                for shelf in range(4):
                    z = 0.61 + shelf * 0.526
                    b("Steel", x, -0.31, z, 1.83, 0.23, 0.048)
                    for t in range(9):
                        b(
                            rng.choice(["Gold", "Ruby", "Ivory", "Teal", "Wood", "Slate"]),
                            x - 0.811 + t * 0.202,
                            -0.371,
                            z + 0.166,
                            0.16,
                            0.117,
                            rng.uniform(0.17, 0.27),
                        )
                    b("Bulb", x, -0.33, z - 0.048, 1.72, 0.035, 0.03)
            else:
                b("Aluminum", x, -0.24, 1.226, 1.917, 0.044, 0.11)
                b("Ivory", x, -0.24, 2.344, 1.918, 0.06, 0.041)
                b("Head", x, -0.241, 2.72, 1.51, 0.039, 0.022)
            b("Steel", x - 0.92, -0.26, 1.62, 0.069, 0.15, 3.14)
            b("Aluminum", x, -0.27, 0.26, 1.92, 0.12, 0.083)
            b("Steel", x, -0.28, 2.56, 1.98, 0.11, 0.072)
            if j == 3:
                b("Ivory", x - 0.62, -0.382, 1.28, 0.035, 0.11, 0.54)
    b("Trim", 0, -0.232, 3.72, 9.93, 0.51, 1.17)
    k.ad(0, -0.496, 3.72, 9.62, 1.061, i)
    if i % 2 == 0:
        b("Ruby" if i % 4 == 0 else "Teal", 0, -0.788, 3.08, 9.94, 1.64, 0.163)
        b("Bulb", 0, -1.32, 2.972, 9.75, 0.081, 0.042)
        for n in range(11):
            b("Ivory", -4.67 + n * 0.927, -0.785, 3.17, 0.139, 1.57, 0.021)
            b("Ivory", -4.67 + n * 0.927, -1.612, 3.08, 0.139, 0.016, 0.148)
    else:
        b("Head", 0, -0.52, 3.127, 9.61, 0.082, 0.044)
    for j in range(int((h - 4) / 3.12)):
        z = 5.67 + j * 3.12
        for t in range(4):
            x = -3.58 + t * 2.38
            b("Trim", x, -0.104, z, 2.14, 0.23, 1.956)
            b("Glass", x, -0.229, z, 1.98, 0.023, 1.79)
            u = (t * 2 + i * 3) % 15 / 16
            v = ((i + j * 3) % 15) / 16
            k.face(
                "Office",
                [
                    (x - 1, -0.245, z - 0.866),
                    (x + 1, -0.245, z - 0.866),
                    (x + 1, -0.245, z + 0.866),
                    (x - 1, -0.245, z + 0.866),
                ],
                [(u, v), (u + 0.12, v), (u + 0.12, v + 0.061), (u, v + 0.061)],
            )
            b("Steel", x, -0.26, z, 0.055, 0.09, 1.81)
            b("Aluminum", x, -0.225, z - 0.982, 2.25, 0.439, 0.061)
        if i % 3 != 1:
            b("Steel", 0, -0.073, z + 1.27, 10, 0.19, 0.153)
    # Service pipes, service brackets, split outdoor unit, fan grille.
    for x in (-4.81, -4.68):
        k.rod("Steel", (x, -0.196, 0.1), (x, -0.196, h), 0.048)
    for x in [-4.44, 4.44]:
        b("Steel", x, -0.17, 1.52, 0.084, 0.23, 3.04)
    b("White", 2.6, -0.504, 4.85, 1.15, 0.5, 0.72)
    for t in range(9):
        b("Steel", 2.6, -0.76, 4.595 + t * 0.065, 1.025, 0.023, 0.022)
    for x in (2.28, 2.91):
        b("Trim", x, -0.4, 4.44, 0.063, 0.874, 0.065)
    b("Steel", 0, 5.9, h, 10, 12.5, 0.3)
    b(wall, 1, 4, h + 1.19, 4.28, 4.8, 2.41)
    b("Steel", 4.233, -0.958, 6.71, 0.255, 1.22, 4.46)
    for side in [-1, 1]:
        k.ad(4.233 + 0.134 * side, -0.958, 6.71, 1.17, 4.34, i, side=side)
    for z in (4.95, 8.45):
        b("Steel", 4.233, -0.318, z, 0.115, 0.616, 0.12)
    if i in (11, 5):
        b("Black", 0, -0.51, 9.166, 5.62, 0.42, 8.32)
        k.ad(0, -0.731, 9.166, 5.4, 8.1, None, "Film")
    k.finish("Shop%02d" % i)


for i in range(12):
    shop(i)


def tower(i):
    k = Kit()
    b = k.box
    glass = "Glass" if i % 2 else "Steel"
    b(glass, 0, 0, 30, 24, 24, 60)
    for j in range(4):
        theta = j * pi / 2

        def p(x, y, z):
            return (x * cos(theta) - y * sin(theta), x * sin(theta) + y * cos(theta), z)

        k.face(
            "Office",
            [
                p(-11.96, -12.022, 0.05),
                p(11.96, -12.022, 0.05),
                p(11.96, -12.022, 59.87),
                p(-11.96, -12.022, 59.87),
            ],
            [(0, 0), (1, 0), (1, 1), (0, 1)],
        )
    for f in range(1, 17):
        b("Steel", 0, 0, f * 3.75, 24.39, 24.39, 0.347)
    for u in range(-12, 13, 3 if i else 6):
        b("Aluminum" if i == 2 else "Steel", u, 0, 30, 0.163, 24.337, 60)
        b("Steel", 0, u, 30, 24.34, 0.189, 60)
    b("Slate", 0, 0, 61.63, 16, 13, 4)
    b("Brake", 0, 0, 64, 0.26, 0.26, 0.71)
    k.finish("Tower" + str(i))


for i in range(3):
    tower(i)


def prop():
    k = Kit()
    b = k.box
    k.rod("Steel", (0, 0, 0.02), (0, 0, 7.62), 0.09, 12)
    k.rod("Steel", (0, 0, 0), (0, 0, 0.85), 0.144, 12)
    k.rod("Steel", (0, 0, 7.3), (-2.3, 0, 7.94), 0.063)
    b("Steel", -2.48, 0, 7.93, 1.26, 0.44, 0.16)
    b("Bulb", -2.48, 0, 7.835, 1.136, 0.367, 0.06)
    b("Trim", 0, 0, 4.38, 1.07, 0.141, 2.37)
    for s in [-1, 1]:
        b("Gold", 0.456 * s, 0, 4.38, 0.054, 0.156, 2.31)
    k.ad(0, -0.074, 4.38, 1.01, 2.31, None, "Film")
    for t in range(6):
        k.rod(
            "Gold" if t % 2 else "Black", (0, 0, 0.207 + t * 0.107), (0, 0, 0.31 + t * 0.107), 0.146, 12
        )
    k.finish("Lamp")
    k = Kit()
    b = k.box
    k.rod("Steel", (0, 0, 0), (0, 0, 6.04), 0.117, 12)
    k.rod("Steel", (0, 0, 5.91), (-8, 0, 5.91), 0.079)
    k.rod("Steel", (0, 0, 5.24), (-3.6, 0, 5.91), 0.049)
    b("Steel", -3.15, 0, 6.692, 5.81, 0.22, 1.46)
    k.ad(-3.15, -0.114, 6.692, 5.65, 1.35, 13)
    b("Black", -6.65, 0, 5.47, 2.41, 0.32, 0.68)
    for i in range(4):
        b("Walk" if i == 3 else "Steel", -7.48 + 0.54 * i, -0.171, 5.47, 0.381, 0.047, 0.381)
        b("Black", -7.48 + 0.54 * i, -0.264, 5.713, 0.479, 0.33, 0.056)
    k.finish("Signal")
    k = Kit()
    b = k.box
    for i in range(4):
        k.rod("Steel", (0, i * 2, 0.1), (0, i * 2, 0.998), 0.042)
        b("Gold", 0, i * 2, 0.847, 0.1, 0.1, 0.11)
    for h in [0.51, 0.963]:
        b("Steel", 0, 3, h, 0.065, 6, 0.051)
    k.finish("Rail")
    k = Kit()
    b = k.box
    for x in [-1, 1]:
        b("Pave", x, 0, 0.55, 0.23, 6.8, 1.04)
        for y in [-3, 0, 3]:
            b("Steel", x, y, 1.55, 0.118, 0.118, 3)
        b("Aluminum", x, 0, 1.096, 0.24, 6.6, 0.064)
    b("Glass", 0, 0, 3.05, 2.42, 6.87, 0.184)
    b("Head", 0, 0, 2.919, 2.29, 6.642, 0.034)
    b("Trim", 0, -3.38, 2.683, 2.41, 0.236, 0.638)
    k.ad(0, -3.507, 2.683, 2.33, 0.57, 12)
    k.finish("Subway")
    k = Kit()
    b = k.box
    b("Pave", 0, 0, 0.072, 4, 10, 0.144)
    b("Ivory", -1.923, 0, 0.147, 0.154, 10, 0.074)
    b("Gold", -0.483, 0, 0.15, 0.293, 10, 0.018)
    for u in range(20):
        b("Slate", -1.814, u * 0.5 - 4.9, 0.148, 0.04, 0.011, 0.012)
    k.finish("Sidewalk")
    k = Kit()
    k.box("Road", 0, 0, -0.063, 20, 20, 0.126)
    k.finish("Asphalt")
    k = Kit()
    b = k.box
    for i in range(-8, 8):
        b("White", i + 0.5, 0, 0.006, 0.54, 3.42, 0.012)
    b("White", 4, -2.38, 0.009, 7.94, 0.405, 0.018)
    k.finish("Crossing")
    k = Kit()
    b = k.box
    for i in [-1, 1]:
        b("Gold", i * 0.126, 0, 0.006, 0.115, 10, 0.012)
        b("White", i * 4, 0, 0.004, 0.137, 4, 0.008)
        b("Gold", i * 7.77, 0, 0.006, 0.121, 10, 0.012)
    k.finish("Lanes")
    k = Kit()
    b = k.box
    b("BusBlue", 0, 0, 1.61, 2.41, 9.48, 2.56)
    b("Glass", 0, 0, 1.974, 2.44, 9.513, 1.29)
    for y in range(-4, 5):
        b("Black", 0, y, 1.974, 2.47, 0.067, 1.34)
    for s in [-1, 1]:
        for y in [-2.93, 2.93]:
            k.rod("Black", (s * 0.923, y, 0.45), (s * 1.27, y, 0.45), 0.449, 20)
            b("Tyre", s * 1.23, y, 0.45, 0.13, 0.53, 0.528)
        b("Brake", s * 0.911, -4.78, 0.82, 0.25, 0.06, 0.38)
        b("Head", s * 0.92, 4.78, 0.65, 0.32, 0.032, 0.163)
    b("Steel", 0, 0, 2.94, 1.85, 6.05, 0.256)
    for y in [-4.768, 4.768]:
        b("Black", 0, y, 2.586, 1.916, 0.035, 0.378)
        b("Bulb", 0, y * 1.005, 2.584, 1.43, 0.018, 0.13)
        b("Black", 0, y * 1.002, 0.351, 2.33, 0.091, 0.22)
        b("White", 0, y * 1.01, 0.56, 0.489, 0.023, 0.117)
    b("Steel", 0, 4.774, 1.951, 0.045, 0.031, 1.113)
    for i in range(8):
        b("Trim", 0, -4.773, 0.87 + 0.059 * i, 1.48, 0.026, 0.027)
    for x in [-1.26, 1.26]:
        b("White", x, 0, 1.17, 0.02, 9.41, 0.11)
        b("Steel", x, 4.522, 2.18, 0.29, 0.183, 0.331)
    k.finish("Bus")


prop()


def car(part):
    cols = {
        "7b9da9": "Paint",
        "203047": "Glass",
        "1a1d24": "Steel",
        "060910": "Trim",
        "c6cfe0": "Aluminum",
        "121217": "Tyre",
    }
    k = Kit()
    for chunk in data[part]:
        pos, norm, uv = chunk["position"], chunk["normal"], chunk["uv"]
        c = chunk["color"]
        m = (
            ("Plate" if len(pos) == 18 else "Head" if c == "ffffff" else "Brake")
            if chunk.get("emission")
            else cols.get(c, "Tyre")
        )

        def vec(a, i):
            return Vector((a[i], -a[i + 2], a[i + 1]))

        for i in range(0, len(pos), 9):
            pts = [vec(pos, i + j * 3) for j in range(3)]
            face = (pts[1] - pts[0]).cross(pts[2] - pts[0])
            if face.length_squared < 1e-18:
                continue
            j = i // 3 * 2
            uvset = [uv[t : t + 2] for t in range(j, j + 6, 2)]
            if face.dot(vec(norm, i)) < 0:
                pts.reverse()
                uvset.reverse()
            k.face(m, pts, uvset)
    mesh = k.finish("Coupe" if part == "body" else "Wheel")
    import bmesh

    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=0.000013)
    for p in bm.faces:
        p.smooth = True
    for edge in bm.edges:
        if edge.is_manifold and edge.calc_face_angle() > 0.48:
            edge.smooth = False
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()


car("body")
car("wheel")


def courier():
    bpy.ops.import_scene.gltf(filepath=str(ASSETS / "courier.glb"))
    bpy.context.view_layer.update()
    parts = {}
    for o in list(scene.objects):
        if o.type != "MESH":
            continue
        parts[o.name] = list(o.matrix_world.translation)
        mesh = o.data.copy()
        mesh.name = o.name
        for mat0 in list(mesh.materials):
            if mat0.name not in MATS:
                bs = mat0.node_tree.nodes.get("Principled BSDF")
                rgb = list(bs.inputs["Base Color"].default_value[:3])
                MATS[mat0.name] = dict(
                    rgb=rgb,
                    rough=bs.inputs["Roughness"].default_value,
                    metal=bs.inputs["Metallic"].default_value,
                    emission=0,
                    tex=None,
                    nor=None,
                )
        library["Rider" + o.name] = mesh
    for o in list(scene.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    return parts


parts = courier()


def roads():
    # X east, Y north. Keep the core junction spacings from Seoulplay.
    xs = data["streets"]["X"][2:7]
    ys = [-v for v in data["streets"]["Z"][2:6]][::-1]
    for x in range(-280, 241, 20):
        for y in range(-220, 181, 20):
            put("Asphalt", x, y)

    def stretch(x, y, a, d):
        # From a junction to the next, facing north or east.
        def loc(u, v):
            return (x + u * cos(a) - v * sin(a), y + u * sin(a) + v * cos(a))

        def add(obj, u, v, turn=0, s=(1, 1, 1)):
            put(obj, *loc(u, v), 0, math.degrees(a) + turn, s)

        add("Crossing", 0, 10.18, 180)
        add("Crossing", 0, d - 10.18)
        for start in range(13, d - 13, 10):
            span = min(10, d - 13 - start)
            add("Lanes", 0, start + span * 0.5, 0, (1, span / 10, 1))
        for sign in [-1, 1]:
            yaw = math.degrees(a) + (-90 if sign > 0 else 90)
            add("Signal", sign * 8.442, d - 12.51 if sign > 0 else 12.51, 0 if sign > 0 else 180)
            for v in range(20, d - 12, 26):
                u = sign * 8.88
                add("Lamp", u, v, 0 if sign > 0 else 180)
                light((*loc(sign * 6.45, v), 7.696), "ffcd8d", 228, 1.34, "AREA")
                if v + 8 < d - 12 and not (x == 0 and y == -91 and sign == 1):
                    add("Rail", u, v + 1)
            span = d - 24
            n = max(round(span / 10), 1)
            for j in range(n):
                v = 12 + (j + 0.5) * span / n
                add("Sidewalk", sign * 10, v, 0 if sign == 1 else 180, (1, span / (n * 10), 1))
                k = rng.randrange(12)
                if x == 0 and y == -91 and sign == -1 and a == 0:
                    k = [0, 2, 1, 5, 3, 8, 9][j]
                if x == 0 and y == -91 and sign == 1 and a == 0:
                    k = [7, 3, 5, 2, 4, 0, 11][j]
                if x == -255 and y == -91 and sign == 1 and a == 0 and j == 3:
                    k = 11
                pos = loc(sign * 12, v)
                put("Shop%02d" % k, *pos, 0, yaw, (span / (n * 10), 1, 1))
                if abs(pos[0]) < 35 and -108 < pos[1] < 30:
                    col = ["76c8ff", "dcfceb", "ff6847", "ff985c", "73e4fa", "ff58a4"][k % 6]
                    light((*loc(sign * 10.21, v), 3.06), col, 62, 1.24)
        for side in [-1, 1]:
            for v in [10, d - 10]:
                add("Sidewalk", side * 10, v, 0 if side == 1 else 180, (1, 0.4, 1))

    for x in xs:
        for y, t in zip(ys, ys[1:]):
            stretch(x, y, 0, t - y)
    for y in ys:
        for x, t in zip(xs, xs[1:]):
            stretch(x, y, -pi / 2, t - x)
    for x, u in zip(xs, xs[1:]):
        for y, v in zip(ys, ys[1:]):
            obstacles.append([x + 12, y + 12, u - 12, v - 12])
            for dx in range(x + 31, u - 22, 24):
                for dy in range(y + 31, v - 22, 24):
                    put(
                        "Tower" + str(rng.randrange(3)),
                        dx,
                        dy,
                        0,
                        0,
                        (0.963, 0.963, rng.uniform(0.45, 1.69)),
                    )
    for x in range(-390, 350, 28):
        for y in [-226, 171, 214]:
            put("Tower" + str(rng.randrange(3)), x, y, 0, 0, (1, 1, rng.uniform(0.38, 2.56)))
    for x in [-298, 244]:
        for y in range(-217, 181, 28):
            put("Tower1", x, y, 0, 0, (1, 1, rng.uniform(0.52, 2)))
    put("Subway", -10, -24, 0.146)
    put("Subway", 10, 23, 0.146)
    put("Subway", -161, -42, 0.146)
    return xs, ys


xs, ys = roads()


def foottraffic():

    for var, c in enumerate(["Amber", "Wine", "Trim", "Teal"]):
        k = Kit()

        def ell(m, x, y, z, w, d, h):
            def pt(i, j):
                a = i * pi / 6
                r = sin(a)
                return (x + r * w * cos(j * pi / 6), y + r * d * sin(j * pi / 6), z + h * cos(a))

            for i in range(6):
                for j in range(12):
                    coords = [pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1)]
                    if i == 0:
                        coords = coords[:3]
                    if i == 5:
                        coords = coords[:2] + coords[-1:]
                    k.face(m, coords)

        ell("Skin", 0, 0, 1.576, 0.117, 0.12, 0.14)
        ell("Black", 0, -0.028, 1.631, 0.12, 0.131, 0.123)
        ell("Coat", 0, 0, 1.149, 0.193, 0.143, 0.366)
        for side in [-1, 1]:
            ell("Trim", side * 0.092, side * 0.051, 0.666, 0.099, 0.114, 0.28)
            ell("Black", side * 0.091, side * 0.061, 0.292, 0.076, 0.083, 0.239)
            ell("Black", side * 0.091, side * 0.061 + 0.045, 0.081, 0.082, 0.144, 0.076)
            ell("Coat", 0.214 * side, 0.031, 1.2, 0.068, 0.088, 0.241)
            ell("Skin", 0.209 * side, 0.032, 0.924, 0.044, 0.045, 0.067)
        k.rod("Steel", (0.196, 0.097, 1.009), (0.01, 0.047, 2.25), 0.011)
        for j in range(12):

            def canopy(t, r, z):
                return (r * sin(t * pi / 6), r * cos(t * pi / 6), z)

            k.face(c, [(0, 0, 2.18), canopy(j + 1, 0.46, 2.05), canopy(j, 0.46, 2.05)])
            k.face(
                c,
                [
                    canopy(j, 0.46, 2.05),
                    canopy(j + 1, 0.46, 2.05),
                    canopy(j + 1, 0.644, 1.844),
                    canopy(j, 0.644, 1.844),
                ],
            )
        k.finish("Walker" + str(var))
    for j, (x, y) in enumerate(
        [
            (10, -24),
            (-10, -34),
            (-10.4, -16),
            (10.72, -20),
            (-9.38, -33),
            (9.55, -14.45),
            (10, 31),
            (-10, 62),
        ]
    ):
        put("Walker" + str(j % 4), x, y, 0.144, 0 if j % 3 else 180)


foottraffic()


def dress():
    k = Kit()
    for i in range(5):
        for j in range(18):

            def cable(n):
                f = n / 18
                return (i * 0.187, f * 26, -(0.74 + i * 0.112) * sin(pi * f) + 0.063 * i)

            k.rod("Black", cable(j), cable(j + 1), 0.018, 5)
    k.finish("Wire")
    for x in [0, -255, -151, 68]:
        for u in [-8.88, 8.88]:
            for v in [-166, -140, -114, -71, -45, 20, 46, 72]:
                if v != -114:
                    put("Wire", x + u, v, 7.33)
    k = Kit()
    for i in range(3):
        k.rod("Steel", (-1.14, 0, 0.58 + i * 0.163), (1.14, 0, 0.58 + i * 0.163), 0.028)
    for j in range(6):
        k.box("Wood", 0, 0.061 * j, 0.525, 2.44, 0.054, 0.073)
    for s in [-1, 1]:
        k.box("Steel", s * 0.89, 0.167, 0.252, 0.09, 0.362, 0.518)
        k.box("Steel", s * 0.89, 0, 0.754, 0.073, 0.072, 0.47)
    k.finish("Bench")
    for x in [-255, -151, 0, 68, 201]:
        for y in [-150, -56, -29, 62, 87]:
            put("Bench", x + 9.1, y, 0.144, -90)
    k = Kit()
    for j in range(4):
        k.box("Steel", 0, j * 0.217, 0.003, 0.312, 0.034, 0.006)
    k.finish("Drain")
    for y in range(-165, 122, 6):
        put("Drain", 7.55, y)
    k = Kit()
    # Street boundary wall and reflectors.
    k.box("Plaster", 0, 0, 0.46, 10, 0.46, 0.925)
    for x in [-4, -2, 0, 2, 4]:
        k.box("Gold", x, 0, 0.812, 0.59, 0.483, 0.107)
    k.finish("Barrier")
    k = Kit()
    k.box("Wood", 0, 0, 0.683, 0.754, 0.057, 1.124)
    k.ad(0, -0.031, 0.683, 0.678, 1.016, None, "Film")
    for sign in [-1, 1]:
        for d in [-1, 1]:
            k.rod("Steel", (sign * 0.367, d * 0.291, 0), (sign * 0.367, 0, 1.31), 0.033)
    k.finish("Marquee")
    for x, y in [(9.641, -32.14), (10.45, -17.24), (-9.74, -20.115), (10, -69), (10.51, 43)]:
        put("Marquee", x, y, 0.151, -26)
    k = Kit()
    k.rod("Steel", (0, 0, 0.15), (0, 0, 1.004), 0.089, 14)
    for z in [0.75, 0.837]:
        k.rod("Gold", (0, 0, z), (0, 0, z + 0.058), 0.092, 14)
    k.box("Steel", 0, 0, 0.993, 0.14, 0.14, 0.042)
    k.finish("Post")
    for x in [-255, -151, 0, 68, 201]:
        for side in [-1, 1]:
            for y in [-91, 0]:
                for i in range(4):
                    put("Post", x + side * (8.635 + i * 0.976), y - 8.494)
    for x in range(-260, 211, 10):
        for y in [ys[0] - 8, ys[-1] + 8]:
            put("Barrier", x, y)
    for y in range(ys[0] - 7, ys[-1] + 12, 10):
        for x in [xs[0] - 8, xs[-1] + 8]:
            put("Barrier", x, y, 0, 90)


dress()
start = (5.7, -37)


def show_vehicle(x, y):
    put("Coupe", x, y, 0.006, game=False)
    for s in [-1, 1]:
        for t in [-1, 1]:
            put("Wheel", x + s * (0.902 if t == -1 else 0.88), y + 1.425 * t, 0.36, game=False)
        light((x + 0.71 * s, y - 2.43, 0.71), "ff0921", 18, 0.18, game=False)
        light((x + 0.71 * s, y + 2.51, 0.65), "a8eaff", 64, 0.19, game=False)


show_vehicle(*start)


def pose():
    active = {}
    for n, (x, y, z) in parts.items():
        ob = put("Rider" + n, 7.242 + x, -38.12 + y, z - 0.016, game=False)
        active[n] = ob
    for side, sig in [("L", 1), ("R", -1)]:

        def bend(bone, chain, deg):
            pivot = active[bone + side].location.copy()
            R = Matrix.Rotation(radians(deg), 3, "X")
            for child in chain:
                ob = active[child + side]
                ob.location = pivot + R @ (ob.location - pivot)
                ob.rotation_euler.x += radians(deg)

        bend("Hip", ["Hip", "Knee", "Boot"], sig * 15 + 1)
        bend("Knee", ["Knee", "Boot"], -6 if sig > 0 else -20)
        bend("Boot", ["Boot"], -10 if sig > 0 else -3)
        bend("Arm", ["Arm", "Glove"], -sig * 19)
        bend("Glove", ["Glove"], 20)
    active["Helmet"].rotation_euler.z = 0.32


pose()
for x, y in [(-2.11, 11), (2.1, 68), (-3.81, 119)]:
    put("Bus", x, y, 0, 180 if x < 0 else 0, game=False)
    for side in [-1, 1]:
        light((x + side * 0.887, y - 4.88, 0.68), "ffedc9", 104, 0.19, game=False)
print("Created", len(library), "meshes,", len(placed), "placements; courier", parts, flush=True)
if "export" in sys.argv:
    exec((ROOT / "Tools/export_assets.py").read_text())
if "render" in sys.argv:
    exec((ROOT / "Tools/lookdev.py").read_text())
