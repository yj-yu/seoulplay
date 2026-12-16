"""Metric set pieces for the Seoul kerbside interiors.

X runs along the window, Y away from the street, Z up. Objects share
a mesh by material and camera layer. This lets the bake retain shadow
casting, reflections and bounced light from every hidden layer.
"""

from collections import defaultdict
from functools import lru_cache
from math import cos, sin, tau
from pathlib import Path
from random import Random

import bpy
import numpy as np
from mathutils import Vector

WIDTH, HEIGHT, DEPTH = 8.48, 3.18, 5.3
HALF = WIDTH / 2
WHITE = 0xE9E5D8
INK = 0x191D20
INOX = 0xB2B1A8
OAK = 0xA67143


@lru_cache(None)
def linear(rgb):
    return tuple(
        ((v / 255 + 0.055) / 1.055) ** 2.4 if v > 10 else v / 3294.6
        for v in (rgb >> 16, (rgb >> 8) & 255, rgb & 255)
    )


def colour(rgb, intensity):
    return sum(
        max(0, min(255, round(((rgb >> shift) & 255) * intensity))) << shift
        for shift in (0, 8, 16)
    )


@lru_cache(None)
def circle(steps):
    return [(cos(tau * i / steps), sin(tau * i / steps)) for i in range(steps)]


class Batch:
    def __init__(self):
        self.v, self.f, self.c, self.uv = [], [], [], []

    def add(self, points, faces, tint, uv=None):
        k = len(self.v)
        self.v.extend(points)
        self.f.extend(tuple(i + k for i in face) for face in faces)
        self.c.extend([(*linear(tint), 1.0)] * (len(self.v) - k))
        if uv is not None:
            self.uv.extend(uv)

    def object(self, name, mat, bevel):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.v, [], self.f)
        layer = mesh.color_attributes.new("Pigment", "FLOAT_COLOR", "POINT")
        layer.data.foreach_set("color", np.asarray(self.c, dtype=np.float32).ravel())
        if self.uv:
            assert len(self.uv) == len(mesh.loops)
            uv = mesh.uv_layers.new(name="UVMap")
            uv.data.foreach_set("uv", np.asarray(self.uv, dtype=np.float32).ravel())
        mesh.materials.append(mat)
        mesh.update()
        obj = bpy.data.objects.new(name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        if bevel:
            mod = obj.modifiers.new("Rolled lip", "BEVEL")
            mod.width = bevel
            mod.segments = 3
            mod.limit_method = "ANGLE"
            mod.angle_limit = 0.78
            mod.harden_normals = True
        return obj


def shader(kind):
    mat = bpy.data.materials.new(str(kind))
    if not mat.use_nodes:
        mat.use_nodes = True
    tree = mat.node_tree
    nodes = tree.nodes
    link = tree.links.new
    surface = nodes.get("Principled BSDF")
    material, _, path = kind.partition(":")
    tone = nodes.new("ShaderNodeVertexColor")
    tone.layer_name = "Pigment"
    base = tone.outputs["Color"]
    if path:
        texture = nodes.new("ShaderNodeTexImage")
        texture.image = bpy.data.images.load(path, check_existing=True)
        texture.extension = "EXTEND"
        base = texture.outputs["Color"]
    metal, rough = {
        "steel": (0.82, 0.28),
        "brass": (0.74, 0.32),
        "satin": (0.34, 0.39),
        "porcelain": (0.08, 0.215),
        "disc": (0.46, 0.23),
        "wood": (0.0, 0.41),
        "lacquer": (0.12, 0.24),
        "paint": (0.04, 0.49),
        "cloth": (0.0, 0.82),
        "plaster": (0.0, 0.81),
        "foliage": (0.05, 0.36),
    }.get(material, (0.0, 0.59))
    surface.inputs["Metallic"].default_value = metal
    surface.inputs["Roughness"].default_value = rough
    if material in ("wood", "cloth", "plaster", "satin", "steel"):
        tex = nodes.new("ShaderNodeTexCoord")
        axes = nodes.new("ShaderNodeVectorMath")
        axes.operation = "MULTIPLY"
        axes.inputs[1].default_value = {
            "wood": (2.4, 22.0, 105.0),
            "cloth": (214.0, 226.0, 198.0),
            "plaster": (45.0, 45.0, 45.0),
            "satin": (4.0, 25.0, 245.0),
            "steel": (9.0, 10.0, 279.0),
        }[material]
        link(tex.outputs["Object"], axes.inputs[0])
        noise = nodes.new("ShaderNodeTexNoise")
        link(axes.outputs[0], noise.inputs["Vector"])
        noise.inputs["Scale"].default_value = 1.0
        noise.inputs["Detail"].default_value = 3.0
        tint = nodes.new("ShaderNodeMixRGB")
        tint.blend_type = "MULTIPLY"
        tint.inputs[0].default_value = 0.64 if material == "wood" else 0.22
        link(noise.outputs["Fac"], tint.inputs[2])
        link(base, tint.inputs[1])
        base = tint.outputs[0]
        bump = nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.39
        bump.inputs["Distance"].default_value = (
            0.0025 if material == "plaster" else 0.00062
        )
        link(noise.outputs["Fac"], bump.inputs["Height"])
        link(bump.outputs[0], surface.inputs["Normal"])
    link(base, surface.inputs["Base Color"])
    energy = {
        "lamp": 5.6,
        "lightbox": 1.75,
        "led": 2.85,
        "print": 0.055,
        "sign": 0.29,
    }.get(material)
    if energy:
        link(base, surface.inputs["Emission Color"])
        surface.inputs["Emission Strength"].default_value = energy
    return mat


class Set:
    def __init__(self, folder, shop):
        self.r = Random(20350 + shop)
        self.folder = Path(folder)
        self.shop = shop
        self.section = "rear"
        self.groups = defaultdict(Batch)
        self.objects = []
        self.prints = {}

    def batch(self, kind, bevel=0.0):
        return self.groups[self.section, kind, bevel]

    def build(self):
        materials = {}
        for (section, kind, bevel), group in self.groups.items():
            if kind not in materials:
                materials[kind] = shader(kind)
            self.objects.append(
                (section, group.object(section, materials[kind], bevel))
            )

    def box(self, x, y, z, w, d, h, c, mat="paint", b=0.0, rot=0.0):
        u, v = cos(rot), sin(rot)
        pts = [
            (x + (u * a - v * r) * 0.5, y + (v * a + u * r) * 0.5, z + k * 0.5)
            for k in (-h, h)
            for a, r in ((-w, -d), (w, -d), (w, d), (-w, d))
        ]
        self.batch(mat, b).add(
            pts,
            (
                (0, 3, 2, 1),
                (4, 5, 6, 7),
                (0, 1, 5, 4),
                (1, 2, 6, 5),
                (2, 3, 7, 6),
                (3, 0, 4, 7),
            ),
            c,
        )

    def profile(self, p, q, rings, c, mat="paint", n=20):
        o = Vector(p)
        axis = Vector(q) - o
        v = axis.normalized()
        right = v.cross(
            Vector((0, 0, 1) if abs(v.z) < 0.99 else (0, 1, 0))
        ).normalized()
        up = v.cross(right)
        pts = [
            tuple(o + t * axis + r * (right * a + up * b))
            for t, r in rings
            for a, b in circle(n)
        ]
        faces = [tuple(reversed(range(n))), tuple(range(len(pts) - n, len(pts)))]
        for i in range(len(rings) - 1):
            for j in range(n):
                a, b = i * n + j, i * n + (j + 1) % n
                faces.append((a, b, b + n, a + n))
        self.batch(mat).add(pts, faces, c)

    def rod(self, p, q, r, c, mat="steel", n=12, top=None):
        self.profile(p, q, ((0, r), (1, r if top is None else top)), c, mat, n)

    def cyl(self, x, y, z, r, h, c, mat="paint", n=24, top=None):
        self.rod((x, y, z - h * 0.5), (x, y, z + h * 0.5), r, c, mat, n, top)

    def ball(self, x, y, z, sx, sy, sz, c, mat="paint", n=12):
        pts = []
        rings = max(5, n // 2)
        for k in range(rings + 1):
            pitch = (k / rings - 0.5) * (tau * 0.5 - 0.002)
            pts.extend(
                (x + sx * u * cos(pitch), y + sy * v * cos(pitch), z + sz * sin(pitch))
                for u, v in circle(n)
            )
        faces = []
        for k in range(rings):
            for j in range(n):
                a, b = k * n + j, k * n + (j + 1) % n
                faces.append((a, b, b + n, a + n))
        self.batch(mat).add(pts, faces, c)

    def graphic(self, image):
        if image not in self.prints:
            path = self.folder / f"ink{len(self.prints)}.png"
            image().save(path)
            self.prints[image] = str(path.resolve())
        return self.prints[image]

    def print(self, x, y, z, w, h, label, mat="print", rot=0.0, tilt=0.0):
        u, v = cos(rot), sin(rot)
        pts = [
            (
                x + u * a - v * b * sin(tilt),
                y + v * a + u * b * sin(tilt),
                z + b * cos(tilt),
            )
            for a, b in (
                (-w / 2, -h / 2),
                (w / 2, -h / 2),
                (w / 2, h / 2),
                (-w / 2, h / 2),
            )
        ]
        self.batch(mat + ":" + self.graphic(label)).add(
            pts, [(0, 1, 2, 3)], WHITE, [(0, 0), (1, 0), (1, 1), (0, 1)]
        )

    def area(self, p, q, size, width, power, c):
        light = bpy.data.lights.new("Softbox", "AREA")
        light.shape = "RECTANGLE"
        light.size = size
        light.size_y = width
        light.energy = power
        light.color = linear(c)
        obj = bpy.data.objects.new("Softbox", light)
        bpy.context.scene.collection.objects.link(obj)
        obj.location = p
        obj.rotation_euler = (Vector(q) - Vector(p)).to_track_quat("-Z", "Y").to_euler()
