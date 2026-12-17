"""Build the articulated meshes for the original 9.5 m Seoul Riverline EV.
Run from Unreal with blender -b -t 4 --python-exit-code 1 -P Tools/nightbus.py.
Metres. Forward is +X, doors at -Y. Body origin is at road height. The
separate wheels spin around Y. Keep the glass separate for the depth pass.
"""

import json
import sys
from itertools import pairwise
from math import cos, pi, sin, tau
from pathlib import Path

from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from grand_tour import ART, Kit
from night_letters import FIELDS, SIZE

# Colors are linear. Locally painted surfaces are not baked into the body UVs.
FINISHES = {
    #                 rgb                     rough metal emission
    "LapisE": ((0.016, 0.104, 0.371), 0.21, 0.32, 0),
    "PearlE": ((0.79, 0.77, 0.72), 0.24, 0.27, 0),
    "SealE": ((0.009, 0.014, 0.022), 0.24, 0.27, 0),
    "WindowE": ((0.14, 0.26, 0.37), 0.08, 0.16, 0),
    "RouteE": ((1.0, 1.0, 1.0), 0.43, 0, 0.68),
    "VinylE": ((1.0, 1.0, 1.0), 0.34, 0, 0),
    "CeilingE": ((1.0, 0.835, 0.603), 0.33, 0, 1.36),
    "RiderE": ((0.018, 0.117, 0.165), 0.73, 0, 0.14),
    "RailE": ((0.84, 0.426, 0.047), 0.31, 0.21, 0.095),
    "CoveE": ((0.51, 0.454, 0.37), 0.62, 0.02, 0.11),
    "StepE": ((0.152, 0.18, 0.202), 0.75, 0.04, 0.044),
    "SeatE": ((0.388, 0.092, 0.063), 0.69, 0.0, 0.143),
    "ReefE": ((0.071, 0.463, 0.538), 0.25, 0.37, 0.11),
}

WIDTH = 1.23
AXLE = 2.83
END = 4.44
BEND = 0.34
GLASS = 2.45
SILL = 1.14
DOORS = ((-1.62, -0.32), (3.43, 4.42))
SIGNS = ("route", "number")
UP = (0, 0, 1)


def inset(k, key, center, right, width, height, bevel=0.004):
    """Texture rectangle in the outward-facing local basis, with a mip gutter."""
    x0, y0, x1, y1 = FIELDS[key]
    p = Vector(center)
    u = Vector(right)
    v = Vector(UP)
    n = u.cross(v)
    points = [
        p + u * (i * width / 2) + v * (j * height / 2) + n * bevel
        for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))
    ]
    uv = [
        ((x + dx) / SIZE, 1.0 - (y + dy) / SIZE)
        for x, y, dx, dy in ((x0, y1, 6, -6), (x1, y1, -6, -6), (x1, y0, -6, 6), (x0, y0, 6, 6))
    ]
    k.face("RouteE" if key in SIGNS else "VinylE", points, [n] * 4, uv)


def stadium(k, mat, center, size, radius=0.04, steps=6, cap=True):
    """A softly rolled horizontal rectangular housing."""
    a, b, c = center
    l, w, h = [v * 0.5 for v in size]
    assert radius < min(l, w)
    base = []
    for i, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        for j in range(steps + 1):
            t = (i + j / steps) * pi * 0.5
            base.append(
                (
                    a + sx * (l - radius) + radius * cos(t),
                    b + sy * (w - radius) + radius * sin(t),
                    cos(t),
                    sin(t),
                )
            )
    for v, u in pairwise([*base, base[0]]):
        x, y, n, m = v
        p, q, r, s = u
        k.face(
            mat,
            [(x, y, c - h), (p, q, c - h), (p, q, c + h), (x, y, c + h)],
            [(n, m, 0), (r, s, 0), (r, s, 0), (n, m, 0)],
        )
        if cap:
            k.face(mat, [(a, b, c + h), (x, y, c + h), (p, q, c + h)])
            k.face(mat, [(a, b, c - h), (p, q, c - h), (x, y, c - h)])


def arch(k, side, x):
    # Real opening, a deep wheel tub, and a rolled arch lip. Leave room for suspension travel.
    samples = 32
    d = WIDTH * side

    def point(t, r, y):
        return (x + r * cos(t), y * side, 0.45 + r * sin(t))

    for i in range(samples):
        t, s = pi * i / samples, pi * (i + 1) / samples
        a, b = point(t, 0.544, WIDTH), point(s, 0.544, WIDTH)
        left = (a[0], d, 1.028)
        right = (b[0], d, 1.028)
        k.face("LapisE", [a, b, right, left], out=(0, d, 0))
        for mat, low, r1, high, r2 in (
            ("SealE", 0.723, 0.502, 1.23, 0.502),
            ("SealE", 1.23, 0.502, 1.241, 0.519),
            ("SmokeGT", 1.241, 0.519, 1.244, 0.535),
            ("SealE", 1.244, 0.535, WIDTH, 0.544),
        ):
            n1 = (cos(t) * (low - high), side * (r2 - r1), sin(t) * (low - high))
            n2 = (cos(s) * (low - high), side * (r2 - r1), sin(s) * (low - high))
            k.face(
                mat,
                [point(t, r1, low), point(s, r1, low), point(s, r2, high), point(t, r2, high)],
                [Vector(n).normalized() for n in (n1, n2, n2, n1)],
                out=n1,
            )
        k.face(
            "WeaveGT",
            [(x, 0.722 * side, 0.45), point(t, 0.502, 0.722), point(s, 0.502, 0.722)],
            out=(0, d, 0),
        )
    for u in (-1, 1):
        k.box("SealE", (x + 0.523 * u, d, 0.32), (0.042, 0.026, 0.26))
        k.box("WeaveGT", (x + 0.516 * u, 1.01 * side, 0.33), (0.012, 0.4, 0.24))
    k.box("WeaveGT", (x, side * 0.704, 0.711), (1.026, 0.032, 0.579))
    k.box("StepE", (x, side * 0.933, 1.024), (1.038, 0.453, 0.051))


def joint(k, start, number):
    """Store a rigid part ID outside the base UV tile on unprinted faces.

    Preserve the fractional coordinates for materials. Both the shadow and
    colour passes can animate the original mesh without duplicating it.
    """
    for index in range(start, len(k.uv)):
        u, v = k.uv[index]
        assert 0 <= u <= 1
        k.uv[index] = (3 * number + u, v)


def flank(k, glass, side):
    left = side > 0
    orient = (0, side, 0)
    horiz = (-side, 0, 0)
    y = side * WIDTH

    def strip(mat, x0, x1, z0, z1, offset=0, mesh=k):
        y0 = y + offset * side
        mesh.face(mat, [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)], out=orient)

    cuts = [-END, -AXLE - 0.544, -AXLE + 0.544, AXLE - 0.544, AXLE + 0.544, END]
    if not left:
        cuts = sorted(cuts + [x for a, b in DOORS for x in (a, b)])

    def door(x):
        return not left and any(a < x < b for a, b in DOORS)

    for x0, x1 in pairwise(cuts):
        x = (x0 + x1) * 0.5
        if door(x):
            continue
        if abs(abs(x) - AXLE) < 0.001:
            arch(k, side, x)
        else:
            for mat, z0, z1 in (
                ("SealE", 0.191, 0.258),
                ("SmokeGT", 0.258, 0.278),
                ("LapisE", 0.278, 0.391),
                ("ReefE", 0.391, 0.408),
                ("LapisE", 0.408, 1.028),
            ):
                strip(mat, x0, x1, z0, z1)
            # Shallow pressed seams and a flush fastener at the removable panels.
            for edge in (x0 + 0.026, x1 - 0.026):
                strip("SealE", edge - 0.003, edge + 0.003, 0.28, 1.001, 0.002)
                k.box("RimGT", (edge + 0.012, y, 0.966), (0.013, 0.008, 0.013))
        strip("PearlE", x0, x1, 1.028, 1.079)
        strip("SealE", x0, x1, 1.079, SILL)
    for mat, a, b in (("SealE", GLASS, 2.739), ("LapisE", 2.739, 2.811), ("PearlE", 2.811, 2.918)):
        strip(mat, -END, END, a, b)
    supports = (
        [-END, -3.49, -2.23, -0.93, 0.42, 1.86, 3.27, END]
        if left
        else [-END, -3.35, -1.62, -0.32, 1.44, 2.75, 3.43, 4.42, END]
    )
    for x in supports:
        if x >= END and not left:
            continue
        k.box("SealE", (x, y - 0.023 * side, 1.795), (0.071, 0.066, 1.426))
        k.box("SmokeGT", (x, y + 0.01 * side, 1.795), (0.019, 0.005, 1.36))
    for a, b in pairwise(supports):
        if door((a + b) * 0.5):
            continue
        strip("WindowE", a, b, SILL, GLASS, -0.005, glass)
        for z in (SILL + 0.014, GLASS - 0.025):
            strip("SealE", a, b, z - 0.018, z + 0.018)
        if b < 2.78:
            strip("SealE", a, b, 2.216, 2.24)
            strip("SmokeGT", a, b, 2.226, 2.232, 0.002)
    if not left:
        for j, (a, b) in enumerate(DOORS):
            w = b - a
            mid = (a + b) / 2
            for v in (-1, 1):
                begin, pane = len(k.uv), len(glass.uv)
                x = mid + v * w * 0.25
                for z, h in ((0.289, 0.177), (1.109, 0.042), (2.38, 0.146)):
                    k.box("SealE", (x, y + 0.009, z), (w * 0.5 - 0.003, 0.052, h))
                for u in (-1, 1):
                    k.box(
                        "SealE",
                        (x + u * (w * 0.25 - 0.023), y + 0.009, 1.338),
                        (0.043, 0.053, 2.227),
                    )
                strip("WindowE", x - w * 0.25, x + w * 0.25, 0.37, 2.37, -0.003, glass)
                k.tube(
                    "RailE",
                    [
                        (x - 0.16, y + 0.04, 1.12),
                        (x - 0.16, y + 0.104, 1.12),
                        (x + 0.16, y + 0.104, 1.12),
                        (x + 0.16, y + 0.04, 1.12),
                    ],
                    0.017,
                )
                k.box("RailE", (x, y - 0.018, 0.377), (w * 0.43, 0.008, 0.01))
                group = 1 + j * 2 + int(v > 0)
                joint(k, begin, group)
                joint(glass, pane, group)
            k.box("SmokeGT", (mid, y + 0.069, 0.294), (w, 0.156, 0.043))
            k.box("CeilingE", (mid, y - 0.008, 2.456), (w * 0.93, 0.04, 0.038))
            k.box("SealE", (mid, y + 0.029, 2.585), (w, 0.084, 0.243))
            inset(k, "board" if j else "leave", (mid, y - 0.016, 2.596), horiz, 0.623, 0.201)
            inset(k, "call", (mid, y - 0.019, 2.38), horiz, 0.537, 0.107)
        inset(k, "chair", (-1.811, y, 0.841), horiz, 0.285, 0.285)
        inset(k, "access", (3.23, y, 1.26), horiz, 0.151, 0.151, 0.023)
        k.box("SealE", (3.23, y, 1.26), (0.17, 0.04, 0.17))
    # Roadside information and the city operator's livery.
    x = 1.023 if not left else 0.864
    k.box("PearlE", (x, y, 0.798), (1.914, 0.009, 0.358))
    inset(k, "fleet", (x, y, 0.798), horiz, 1.865, 0.339, 0.007)
    inset(
        k,
        "record",
        (-0.964 if left else -3.91, y, 0.746),
        horiz,
        1.487 if left else 0.965,
        0.361 if left else 0.225,
    )
    inset(k, "trim", (-3.919 if left else 1.703, y, 0.482), horiz, 0.485, 0.216)
    sign_x = 1.612 if not left else -0.952
    k.box("SealE", (sign_x, y, 2.58), (2.10, 0.017, 0.28))
    inset(k, "route", (sign_x, y, 2.58), horiz, 1.995, 0.245, 0.012)
    inset(k, "number", (-3.737, y, 2.589), horiz, 0.495, 0.213)
    for x in (-4.203, -2.069, 2.099, 4.009):
        if not door(x):
            k.box("SealE", (x, y, 0.321), (0.147, 0.026, 0.06))
            k.box("Bulb", (x, y + 0.014 * side, 0.326), (0.103, 0.008, 0.022))
    for x in (-4.116, -2.85, -0.147, 2.28, 4.17):
        k.box("SmokeGT", (x, y, 2.872), (0.111, 0.012, 0.043))
        k.box("Bulb", (x, y + 0.008 * side, 2.874), (0.088, 0.006, 0.017))
    # Digital mirrors, with short camera stalks and a circular lens.
    k.tube(
        "SmokeGT",
        [(4.27, y, 2.701), (4.433, y + 0.107 * side, 2.724), (4.609, y + 0.128 * side, 2.714)],
        0.035,
    )
    stadium(k, "SealE", (4.62, y + 0.128 * side, 2.716), (0.226, 0.105, 0.088), 0.044)
    k.box("ReefE", (4.51, y + 0.128 * side, 2.72), (0.007, 0.052, 0.04))


def front(k, glass, end):
    front = end > 0
    # A continuous bevel between the end caps and the two side walls.
    # Shoulder of the windscreen recedes toward the brow.
    sections = [
        (0.191, -0.056),
        (0.224, -0.027),
        (0.277, -0.012),
        (0.326, -0.009),
        (0.34, 0.017),
        (0.513, 0.035),
        (0.572, 0.036),
        (0.603, 0.031),
        (0.69, 0.038),
        (0.716, 0.038),
        (0.812, 0.041),
        (0.872, 0.038),
        (0.916, 0.026),
        (0.971, 0.016),
        (1.076, 0.012),
        (1.14, 0.016),
        (1.63, 0.009),
        (2.11, -0.011),
        (2.45, -0.036),
        (2.506, -0.04),
        (2.74, -0.064),
        (2.803, -0.078),
        (2.853, -0.102),
        (2.918, -0.148),
    ]
    end_colors = [
        "SealE",
        "SmokeGT",
        "SealE",
        "LapisE",
        "LapisE",
        "PearlE",
        "SmokeGT",
        "SealE",
        "ReefE",
        "SealE",
        "SealE",
        "SealE",
        "LapisE",
        "LapisE",
        "SealE",
        "WindowE",
        "WindowE",
        "WindowE",
        "SealE",
        "SealE",
        "LapisE",
        "PearlE",
        "PearlE",
    ]
    horiz = (0, end, 0)
    out = (end, 0, 0)

    def point(section, side, t=0, offset=0):
        z, d = section
        return (
            end * (END + (BEND + d + offset) * cos(t)),
            side * (WIDTH - BEND + (BEND + offset) * sin(t)),
            z,
        )

    for i, ((a, b), mat) in enumerate(zip(pairwise(sections), end_colors, strict=True)):
        mesh = glass if mat == "WindowE" else k
        if not front and i in (7, 8, 9, 10, 11):
            mat = "SealE" if i != 8 else "Brake"
        mesh.face(mat, [point(a, -1), point(a, 1), point(b, 1), point(b, -1)], out=out)
        for s in (-1, 1):
            for j in range(12):
                t = j * pi / 24
                u = (j + 1) * pi / 24
                color = mat
                if mat == "WindowE" and j >= 9:
                    color = "SealE"
                name = (
                    "Brake"
                    if not front and i == 10 and j < 10
                    else "Head"
                    if front and i == 10 and j < 10
                    else color
                )
                sink = glass if name == "WindowE" else k
                pts = [point(a, s, t), point(a, s, u), point(b, s, u), point(b, s, t)]
                ns = [
                    Vector(
                        (end * cos(z), s * sin(z), (a[1] - b[1]) / (b[0] - a[0]) * cos(z))
                    ).normalized()
                    for z in (t, u, u, t)
                ]
                sink.face(name, pts, ns, out=ns[0])
    # Lamp black mask, registration and service hatches.
    x = (END + BEND) * end
    k.box("SealE", (x + 0.044 * end, 0, 0.425), (0.033, 0.54, 0.198))
    inset(k, "permit", (x + 0.061 * end, 0, 0.425), horiz, 0.503, 0.169)
    k.box("SealE", (x - 0.013 * end, 0, 2.607), (0.071, 1.99, 0.282))
    inset(k, "route", (x + 0.026 * end, 0, 2.609), horiz, 1.936, 0.241)
    inset(k, "model", (x + 0.045 * end, 0, 0.779), horiz, 0.629, 0.101)
    # Active headlamps wrap around the front rather than lighting a solid panel.
    for s in (-1, 1):
        if front:
            for j in range(5):
                y = s * (0.497 + 0.073 * j)
                k.box("RimGT", (x + 0.042, y, 0.769), (0.018, 0.068, 0.08))
                k.box("Head", (x + 0.055, y, 0.77), (0.012, 0.057, 0.056))
            for j in range(3):
                x0 = END + BEND + 0.047
                k.box("IntakeGT", (x0 - 0.018, s * (0.42 + 0.195 * j), 0.445), (0.056, 0.19, 0.094))
                k.box("SmokeGT", (x0 + 0.01, s * (0.42 + 0.195 * j), 0.449), (0.005, 0.175, 0.021))
            k.box("Head", (x + 0.043, s * 0.644, 0.851), (0.021, 0.593, 0.021))
            k.box("Bulb", (x + 0.055, s * 0.814, 0.64), (0.01, 0.131, 0.02))
            # Slim crossed arms park just above the base of the front window.
            wiper = len(k.uv)
            p = (x + 0.041, s * 0.414, 1.01)
            q = (x + 0.052, s * 0.665, 1.263)
            k.tube("SealE", [p, q], 0.012)
            k.tube("SealE", [(x + 0.056, s * 0.248, 1.223), (x + 0.054, s * 1.016, 1.291)], 0.014)
            joint(k, wiper, 5 + int(s > 0))
        else:
            for j in range(4):
                k.box("Brake", (x - 0.043, s * (0.526 + 0.102 * j), 0.787), (0.033, 0.093, 0.044))
            for j in range(5):
                k.box("IntakeGT", (x - 0.037, s * 0.566, 0.406 + 0.027 * j), (0.008, 0.483, 0.014))
            k.box("Bulb", (x - 0.046, s * 0.714, 0.646), (0.012, 0.312, 0.022))
            k.box("Brake", (x + 0.043, s * 0.631, 2.789), (0.025, 0.357, 0.026))
            k.box("SealE", (x + 0.01, s * 0.813, 1.813), (0.037, 0.039, 1.358))
        k.box("SmokeGT", (x + 0.017 * end, s * 0.712, 1.005), (0.032, 0.154, 0.02))
    k.box("SealE", (x - 0.041 * end, 0, 2.817), (0.137, 0.192, 0.052))
    k.box("ReefE", (x + 0.032 * end, 0, 2.819), (0.014, 0.071, 0.021))


def roof(k):
    # Battery cassettes above the saloon, AC pack and escape hatch.
    stadium(k, "SmokeGT", (0, 0, 2.927), (9.326, 2.402, 0.063), 0.332, 10)
    stadium(k, "PearlE", (-0.751, 0, 3.013), (6.52, 2.094, 0.144), 0.181)
    for s in (-1, 1):
        k.tube("SmokeGT", [(-3.76, s * 0.982, 3.087), (2.24, s * 0.982, 3.087)], 0.023)
        for i in range(6):
            x = -3.333 + 0.981 * i
            stadium(k, "SmokeGT", (x, s * 0.457, 3.092), (0.957, 0.881, 0.026), 0.038, 3)
            for j in range(5):
                k.box("IntakeGT", (x - 0.375 + j * 0.1875, s * 0.457, 3.108), (0.176, 0.857, 0.011))
    stadium(k, "PearlE", (3.442, 0, 3.011), (1.604, 1.695, 0.152), 0.191)
    stadium(k, "SealE", (3.447, 0, 3.09), (1.376, 1.487, 0.04), 0.118)
    for i in range(21):
        k.box("SmokeGT", (2.848 + i * 0.06, 0, 3.115), (0.033, 1.345, 0.022))
    stadium(k, "PearlE", (-4.295, 0, 2.987), (0.486, 0.916, 0.079), 0.124)
    k.box("SealE", (-4.299, 0, 3.031), (0.128, 0.386, 0.017))
    stadium(k, "CoveE", (0, 0, 2.71), (9.328, 2.37, 0.223), 0.315)
    stadium(k, "StepE", (0, 0, 0.317), (9.333, 2.392, 0.102), 0.28)
    stadium(k, "WeaveGT", (0, 0, 0.218), (9.161, 1.386, 0.164), 0.331)
    # Raised aisle at the rear, and an accessible low floor in the middle.
    stadium(k, "StepE", (-3.49, 0, 0.518), (2.289, 2.359, 0.316), 0.296)
    k.box("StepE", (-2.245, 0, 0.451), (0.202, 1.311, 0.164))
    k.box("RailE", (-2.159, 0, 0.536), (0.028, 1.296, 0.007))
    k.box("RailE", (-2.379, 0, 0.679), (0.028, 1.371, 0.007))


def chair(k, x, y, floor, mat="RiderE", backward=False):
    # Shell is a continuous lumbar curve, with a recessed fabric centre and an arch grip.
    f = -1 if backward else 1

    def p(u, v, w):
        return x + u * f, y + v, floor + w

    k.box("SmokeGT", p(-0.083, 0, 0.216), (0.174, 0.239, 0.432))
    k.box("SealE", p(-0.083, 0, 0.034), (0.315, 0.304, 0.065))
    path = [
        (0.218, 0.412, 0.183),
        (0.22, 0.444, 0.196),
        (0.137, 0.462, 0.215),
        (-0.112, 0.432, 0.218),
        (-0.162, 0.448, 0.207),
        (-0.19, 0.51, 0.205),
        (-0.172, 0.67, 0.211),
        (-0.183, 0.86, 0.218),
        (-0.216, 1.039, 0.219),
        (-0.236, 1.103, 0.19),
        (-0.261, 1.12, 0.143),
    ]
    spans = (-1.0, -0.869, -0.761, 0.0, 0.761, 0.869, 1.0)

    def point(t, v):
        u, w, b = path[t]
        a, b1, _ = path[max(0, t - 1)]
        d, e, _ = path[min(len(path) - 1, t + 1)]
        outward = Vector((e - b1, 0, a - d)).normalized()
        bias = 0.018 if abs(v) > 0.78 and abs(v) < 0.98 else (-0.015 if abs(v) > 0.98 else 0.0)
        return p(u + outward.x * bias, v * b, w + outward.z * bias)

    for i in range(len(path) - 1):
        for a, b in pairwise(spans):
            k.face(
                mat if max(abs(a), abs(b)) < 0.98 else "StepE",
                [point(i, a), point(i, b), point(i + 1, b), point(i + 1, a)],
                out=(f, 0, 1),
            )
        for s in (-1, 1):
            k.face(
                "CoveE",
                [
                    point(i, s),
                    point(i + 1, s),
                    p(-0.294, s * 0.176, path[i + 1][1]),
                    p(-0.294, s * 0.176, path[i][1]),
                ],
                out=(0, s, 0),
            )
    k.box("CoveE", p(-0.298, 0, 0.767), (0.016, 0.353, 0.707))
    k.box("StepE", p(-0.309, 0, 0.775), (0.016, 0.295, 0.274))
    # A real back shell, a rubber bead around the upholstery and a
    # two-piece latch for folding the seat when the ramp is deployed.
    for a, b in pairwise(spans):
        u = 1 if (a + b) > 0 else -1
        k.face(
            "CoveE",
            [point(10, a), point(10, b), p(-0.302, b * 0.171, 1.117), p(-0.302, a * 0.171, 1.117)],
            out=(0, u * 0.12, 1),
        )
    for side in (-1, 1):
        piping = [point(i, side * 0.77) for i in range(1, len(path))]
        k.tube("SealE", piping, 0.0046, 6)
        k.tube(
            "SmokeGT",
            [
                p(-0.106, side * 0.157, 0.399),
                p(-0.204, side * 0.157, 0.438),
                p(-0.244, side * 0.157, 0.519),
            ],
            0.024,
            8,
        )
        k.box("SealE", p(-0.317, side * 0.101, 0.674), (0.008, 0.042, 0.009))
    k.box("SealE", p(-0.319, 0, 0.846), (0.006, 0.147, 0.044))
    k.box("RimGT", p(-0.323, 0, 0.853), (0.008, 0.083, 0.007))
    k.box("ReefE", p(-0.324, 0, 0.834), (0.008, 0.043, 0.006))
    k.tube(
        "RimGT",
        [
            p(-0.29, s, z)
            for s, z in (
                (-0.136, 1.015),
                (-0.136, 1.161),
                (-0.109, 1.192),
                (0.109, 1.192),
                (0.136, 1.161),
                (0.136, 1.015),
            )
        ],
        0.014,
    )
    k.tube("RailE", [p(-0.29, -0.103, 1.192), p(-0.29, 0.103, 1.192)], 0.019)


def saloon(k):
    for s in (-1, 1):
        for y in (0.932, 0.457):
            chair(k, -4.21, s * y, 0.676)
            chair(k, -3.275, s * y, 1.052 if y > 0.7 else 0.676)
        chair(k, -2.575, s * 0.945, 1.052, backward=True)
        chair(k, 1.712, s * 0.957, 0.369)
        chair(k, 2.553, s * 0.957, 1.052, backward=True)
        for x in (-2.285, -1.865, -0.109, 1.391, 2.281):
            k.tube(
                "RailE",
                [
                    (x, s * 0.528, 0.361),
                    (x, s * 0.528, 2.211),
                    (x, s * 0.557, 2.288),
                    (x, s * 0.71, 2.611),
                ],
                0.016,
            )
            k.box("SmokeGT", (x, s * 0.528, 1.377), (0.069, 0.075, 0.123))
            k.box("SeatE", (x, s * 0.488, 1.377), (0.042, 0.012, 0.059))
            # Rubber grommets, couplers and a pressure switch lamp.
            for z in (0.388, 1.453, 2.21):
                k.tube("SealE", [(x, s * 0.528, z - 0.021), (x, s * 0.528, z + 0.021)], 0.023)
                k.tube("RimGT", [(x, s * 0.528, z - 0.006), (x, s * 0.528, z + 0.006)], 0.0234)
            k.box("CeilingE", (x, s * 0.489, 1.421), (0.033, 0.009, 0.004))
            k.box("RailE", (x, s * 0.481, 1.376), (0.026, 0.004, 0.008))
        k.tube(
            "RailE",
            [
                (-3.931, s * 0.533, 2.286),
                (2.715, s * 0.533, 2.286),
                (2.76, s * 0.533, 2.324),
                (2.783, s * 0.533, 2.641),
            ],
            0.018,
            10,
        )
        for i in range(10):
            begin = len(k.uv)
            x = -2.01 + i * 0.502
            k.box("SealE", (x, s * 0.534, 2.214), (0.042, 0.023, 0.186))
            k.tube("SmokeGT", [(x - 0.029, s * 0.534, 2.286), (x + 0.029, s * 0.534, 2.286)], 0.027)
            k.box("RimGT", (x, s * 0.534, 2.155), (0.052, 0.029, 0.026))
            k.tube(
                "RailE",
                [
                    (x + dx, s * 0.534, z)
                    for dx, z in (
                        (0.0, 2.142),
                        (0.077, 2.039),
                        (0.08, 2.024),
                        (0.075, 2.012),
                        (0.065, 2.006),
                        (0.052, 2.004),
                        (-0.052, 2.004),
                        (-0.065, 2.006),
                        (-0.075, 2.012),
                        (-0.08, 2.024),
                        (-0.077, 2.039),
                        (0.0, 2.142),
                    )
                ],
                0.012,
                10,
            )
            k.tube(
                "SealE", [(x - 0.054, s * 0.534, 2.004), (x + 0.054, s * 0.534, 2.004)], 0.014, 10
            )
            joint(k, begin, 7 + i + 10 * int(s > 0))
        # Recessed linear lamps under the ceiling blend into the window jambs.
        for j in range(5):
            x = -3.584 + 1.787 * j
            k.box("SmokeGT", (x, s * 0.673, 2.582), (1.697, 0.248, 0.065))
            k.box("CeilingE", (x, s * 0.673, 2.548), (1.654, 0.149, 0.022))
            k.box("CoveE", (x, s * 1.108, 2.512), (1.784, 0.201, 0.212))
            k.box("CeilingE", (x, s * 1.04, 2.41), (1.713, 0.049, 0.034))
    chair(k, -1.531, 0.932, 0.369, "SeatE")
    chair(k, -0.624, 0.932, 0.369, "SeatE")
    k.tube(
        "RailE", [(-1.901, -1.121, 1.518), (-1.901, -0.622, 1.518), (-1.901, -0.617, 0.36)], 0.02
    )
    # Cockpit and contactless reader. A wider space next to the rear door fits a wheelchair.
    k.box("SmokeGT", (4.031, 0.599, 0.461), (1.215, 1.025, 0.184))
    chair(k, 3.749, 0.651, 0.554, "RiderE")
    stadium(k, "IntakeGT", (4.421, 0.628, 0.849), (0.427, 0.972, 0.574), 0.074)
    k.box("SealE", (4.345, 0.583, 1.179), (0.225, 1.097, 0.102))
    k.box("ReefE", (4.219, 0.694, 1.176), (0.04, 0.582, 0.068))
    k.tube("SmokeGT", [(4.331, 0.634, 0.877), (4.132, 0.634, 1.364)], 0.035)
    k.tube(
        "SealE",
        [
            (
                4.132 + cos(tau * i / 26) * 0.161,
                0.634 + sin(tau * i / 26) * 0.198,
                1.364 + cos(tau * i / 26) * 0.117,
            )
            for i in range(27)
        ],
        0.021,
    )
    k.tube(
        "RailE",
        [
            (3.299, 0.08, 0.364),
            (3.299, 0.08, 1.939),
            (3.317, 0.08, 1.99),
            (3.61, 0.08, 2.18),
            (3.64, 0.08, 2.236),
            (3.64, 0.08, 2.641),
        ],
        0.021,
        12,
    )
    k.tube("RailE", [(3.491, -0.669, 0.36), (3.491, -0.669, 2.382), (3.491, -0.792, 2.568)], 0.018)
    k.box("SealE", (3.491, -0.701, 1.286), (0.192, 0.188, 0.339))
    k.box("ReefE", (3.593, -0.694, 1.307), (0.024, 0.161, 0.25))
    inset(k, "access", (3.607, -0.694, 1.338), (0, 1, 0), 0.131, 0.131)
    # Cantilevered LCD in a rolled aluminium frame. The camera and
    # contactless reader use independent mounts below the electronics.
    k.box("IntakeGT", (3.408, 0, 2.417), (0.136, 1.426, 0.256))
    for s in (-1, 1):
        k.box("RimGT", (3.357, 0.721 * s, 2.417), (0.054, 0.016, 0.231))
        k.box("SealE", (3.338, 0, 2.417 + s * 0.094), (0.012, 1.409, 0.019))
    k.box("ReefE", (3.331, -0.52, 2.3), (0.012, 0.182, 0.006))
    for i in range(13):
        k.box("RimGT", (3.336, 0.331 + 0.025 * i, 2.301), (0.008, 0.014, 0.004))
    inset(k, "route", (3.339, 0, 2.417), (0, -1, 0), 1.342, 0.167)
    k.box("IntakeGT", (-4.57, 0, 1.03), (0.124, 1.692, 0.397))


def trim_cabin(k):
    """Near-field details, sized for an eye 90 cm from the windows."""
    # Floating inner sills, two rows of ventilation slots and the
    # paper-white diffusers below the service conduit.
    for side in (-1, 1):
        for start, end in [(-4.36, 4.31)] if side > 0 else [(-4.36, -1.67), (-0.27, 3.40)]:
            center = (start + end) / 2
            k.box("CoveE", (center, side * 1.19, 1.109), (end - start, 0.068, 0.047))
            k.box("SealE", (center, side * 1.199, 1.141), (end - start, 0.045, 0.021))
            k.box("ReefE", (center, side * 1.152, 1.087), (end - start, 0.008, 0.069))
        k.box("PearlE", (0, side * 0.932, 2.533), (8.08, 0.154, 0.115))
        for j in range(9):
            x = -3.805 + j * 0.932
            k.box("SealE", (x, side * 0.927, 2.474), (0.349, 0.089, 0.016))
            for n in range(7):
                k.box("RimGT", (x + (n - 3) * 0.047, side * 0.923, 2.461), (0.014, 0.09, 0.012))
        # A thin cove where the roof vault meets the luggage rail.
        for j in range(5):
            x = -3.616 + j * 1.801
            k.box("CoveE", (x, side * 0.389, 2.572), (1.776, 0.069, 0.047))
            k.box("SealE", (x, side * 0.392, 2.548), (1.731, 0.031, 0.008))
        # Edges are flush with the rubber. Mark only the two step nosings
        # and the front wheelchair ramp so the accessible aisle stays clear.
        k.box("RimGT", (0.497, side * 0.465, 0.369), (4.987, 0.015, 0.004))
    for lo, hi in DOORS:
        x = (lo + hi) * 0.5
        k.box("RailE", (x, -1.151, 0.371), (hi - lo - 0.028, 0.059, 0.007))
        for n in range(4):
            k.box("SealE", (x, -0.933 - 0.052 * n, 0.37), (hi - lo - 0.049, 0.018, 0.005))
    # Operator's panel, stacked instrument binnacle and a passenger mirror.
    k.box("SealE", (4.217, 0.578, 1.146), (0.079, 0.376, 0.161))
    for y in (0.50, 0.666):
        k.box("ReefE", (4.173, y, 1.158), (0.018, 0.118, 0.078))
        for mark in range(5):
            k.box("PearlE", (4.16, y - 0.036 + mark * 0.018, 1.152), (0.011, 0.006, 0.023))
    k.tube("SealE", [(4.02, 0.104, 2.583), (4.04, 0.104, 2.301)], 0.025)
    k.box("SealE", (4.041, 0.104, 2.247), (0.06, 0.373, 0.118))
    k.box("SmokeGT", (4.008, 0.104, 2.247), (0.011, 0.328, 0.092))
    k.box("RimGT", (4.006, 0.104, 2.191), (0.021, 0.318, 0.007))


def wheel(palette):
    k = Kit()
    # Rolled sidewall, recessed wheel centre and a ring of cooling vanes.
    n = 48

    def point(t, r, y):
        return r * cos(t), y, r * sin(t)

    def band(mat, profile):
        for j, ((a, r), (b, u)) in enumerate(pairwise(profile)):

            def normal(h, t):
                c, p = profile[max(0, h - 1)]
                d, q = profile[min(len(profile) - 1, h + 1)]
                return Vector(((d - c) * cos(t), p - q, (d - c) * sin(t))).normalized()

            for i in range(n):
                t = i * tau / n
                s = (i + 1) * tau / n
                ns = [normal(j, t), normal(j, s), normal(j + 1, s), normal(j + 1, t)]
                k.face(
                    mat,
                    [point(t, r, a), point(s, r, a), point(s, u, b), point(t, u, b)],
                    ns,
                    out=ns[0],
                )

    profile = [
        (0, 0.45),
        (0.056, 0.45),
        (0.059, 0.444),
        (0.064, 0.444),
        (0.068, 0.45),
        (0.111, 0.449),
        (0.126, 0.442),
        (0.14, 0.418),
        (0.15, 0.386),
        (0.148, 0.319),
        (0.142, 0.295),
    ]
    rim = [
        (0.141, 0.304),
        (0.155, 0.301),
        (0.155, 0.289),
        (0.139, 0.278),
        (0.116, 0.267),
        (0.103, 0.218),
        (0.127, 0.162),
        (0.13, 0.091),
    ]
    band("TyreGT", [(-u, v) for u, v in profile[:0:-1]] + profile)
    for s in (-1, 1):
        band("RimGT", [(u * s, v) for u, v in (rim if s > 0 else rim[::-1])])
        for i in range(10):
            a = i * tau / 10
            for j in range(8):
                # Tapered inset slots on the aerodynamic hub cover.
                t = a + 0.129 * (j / 8 - 0.5)
                b = t + 0.129 / 8
                k.face(
                    "SealE",
                    [
                        point(t, 0.221, 0.111 * s),
                        point(b, 0.221, 0.111 * s),
                        point(b + 0.044, 0.251, 0.124 * s),
                        point(t + 0.044, 0.251, 0.124 * s),
                    ],
                    out=(0, s, 0),
                )
            x, _, z = point(a, 0.126, 0)
            k.tube("BronzeGT", [(x, 0.125 * s, z), (x, 0.14 * s, z)], 0.014, 6)
            k.box("SmokeGT", (x, 0.14 * s, z), (0.023, 0.003, 0.021))
        for i in range(n):
            a = i * tau / n
            b = (i + 1) * tau / n
            k.face(
                "SmokeGT",
                [(0, 0.156 * s, 0), point(a, 0.102, 0.147 * s), point(b, 0.102, 0.147 * s)],
                out=(0, s, 0),
            )
            k.face(
                "ReefE",
                [
                    point(a, 0.102, 0.147 * s),
                    point(b, 0.102, 0.147 * s),
                    point(b, 0.106, 0.126 * s),
                    point(a, 0.106, 0.126 * s),
                ],
                out=(0, s, 0),
            )
    k.export("CoachWheel", palette)


def assemble():
    palette = json.loads((ART / "palette.json").read_text())
    for name, (rgb, rough, metal, emission) in FINISHES.items():
        palette["materials"][name] = {
            "rgb": rgb,
            "rough": rough,
            "metal": metal,
            "emission": emission,
            "tex": "CoachAtlas.png" if name in ("RouteE", "VinylE") else None,
            "nor": None,
        }
    k = Kit()
    glass = Kit()
    for s in (-1, 1):
        flank(k, glass, s)
        front(k, glass, s)
    roof(k)
    saloon(k)
    trim_cabin(k)
    k.export("Cityliner", palette)
    glass.export("CoachGlass", palette)
    wheel(palette)
    (ART / "palette.json").write_text(json.dumps(palette, separators=(",", ":")) + "\n")


if __name__ == "__main__":
    assemble()
