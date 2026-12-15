"""Small curved hard surfaces and stitched trim in the desktop prop stream.
Distances are metres. Each sample supplies a position, UV and (optionally) normal.
"""

import struct
from math import cos, hypot, sin, tau


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def add(a, b, t=1.0):
    return tuple(x + t * y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return (y * w - z * v, z * u - x * w, x * v - y * u)


def unit(v):
    length = hypot(*v)
    if length < 1e-12:
        raise ValueError(f"Degenerate frame at {v}")
    return tuple(x / length for x in v)


def curve(x, power):
    return (1 if x > 0 else -1) * abs(x) ** power if abs(x) > 1e-8 else 0.0


class Surface:
    def __init__(self, stream):
        self.stream = stream

    def grid(self, cols, rows, sample, paint, *, wrap=False, flip=False):
        mesh = [[sample(i, j) for i in range(cols + 1)] for j in range(rows + 1)]
        previous = []
        for j, samples in enumerate(mesh):
            output = []
            for i, vertex in enumerate(samples):
                p, uv = vertex[:2]
                if len(vertex) > 2:
                    n = unit(vertex[2])
                else:
                    a, b = (
                        (i - 1) % cols if wrap else max(0, i - 1),
                        (i + 1) % cols if wrap else min(i + 1, cols),
                    )
                    dx = sub(samples[b][0], samples[a][0])
                    dy = sub(mesh[min(rows, j + 1)][i][0], mesh[max(0, j - 1)][i][0])
                    n = unit(cross(dy, dx) if flip else cross(dx, dy))
                color = paint(i, j) if callable(paint) else paint
                output.append(struct.pack("<8f4B", *p, *n, *uv, *color))
            if j:
                for i in range(cols):
                    a, b, c, d = previous[i], previous[i + 1], output[i + 1], output[i]
                    face = (a, d, c, c, b, a) if flip else (a, b, c, c, d, a)
                    self.stream.extend(b"".join(face))
            previous = output

    def tube(
        self, path, paint, width, up=(0.0, 0.0, 1.0), *, depth=None, sides=8, shape=1.0
    ):
        # Parallel transport keeps a flat ribbon from rolling at the elbows.
        depth = depth or width
        frames = []
        length = 0.0
        for j, p in enumerate(path):
            before = path[max(0, j - 1)]
            after = path[min(len(path) - 1, j + 1)]
            length += hypot(*sub(p, before))
            tangent = unit(sub(after, before))
            right = unit(cross(tangent, up))
            up = unit(cross(right, tangent))
            frames.append((up, right, length))

        def vertex(i, j):
            u, v, distance = frames[j]
            theta = tau * i / sides
            x, y = cos(theta), sin(theta)
            p = add(
                add(path[j], u, width * curve(x, shape)), v, depth * curve(y, shape)
            )
            n = add(
                tuple(k * curve(x, 2 - shape) / width for k in u),
                v,
                curve(y, 2 - shape) / depth,
            )
            return p, (i / sides, distance), n

        self.grid(sides, len(path) - 1, vertex, paint)

    def panel(self, center, half_size, bevel, paint, sides=3, axes=None):
        # Rounded extrusion along local X. The end caps and each quarter-
        # round meet tangentially, even on the face of a very thin buckle.
        h, w, z = half_size
        edge = min(h * 0.85, bevel, w * 0.85, z * 0.85)
        bevel = min(bevel, w * 0.9, z * 0.9)
        orient = axes or ((1, 0, 0), (0, 1, 0), (0, 0, 1))

        def vector(x, y, z):
            return tuple(x * a + y * b + z * c for a, b, c in zip(*orient))

        loop = []
        for quadrant, (y, t) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
            for i in range(sides + 1):
                angle = (quadrant + i / sides) * tau / 4
                loop.append(((w - bevel) * y, (z - bevel) * t, cos(angle), sin(angle)))
        profile = [(-h, 0, -1, 0)]
        for sign in (-1, 1):
            for i in range(sides + 1):
                angle = (i / sides if sign > 0 else 1 - i / sides) * tau / 4
                profile.append(
                    (
                        sign * (h - edge + edge * sin(angle)),
                        bevel - edge + edge * cos(angle),
                        sign * sin(angle),
                        cos(angle),
                    )
                )
        profile.append((h, 0, 1, 0))

        def vertex(i, j):
            u, v, c, s = loop[i % len(loop)]
            x, r, a, b = profile[j]
            y, t = (0, 0) if not j or j == len(profile) - 1 else (u + r * c, v + r * s)
            return add(center, vector(x, y, t)), (y, t), vector(a, b * c, b * s)

        self.grid(len(loop), len(profile) - 1, vertex, paint)
