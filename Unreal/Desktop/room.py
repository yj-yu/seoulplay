"""Modular overnight room. Coordinates are metres east, north and up."""

from math import sin, cos, tau, hypot
import struct
from greenhouse import build_greenhouse
from exhibition import build_gallery
from rail import carriage
from airwave import booth


def build_room(file):
    wood, dark, ash, milk = 0xAB6240, 0x282829, 0x603932, 0xFFEAC7
    brass, blue, plant = 0xDA934B, 0x21616A, 0x32785C
    data = bytearray()

    def finish(name):
        file.write(struct.pack("<24s3fI", name.encode(), 0, 0, 0, len(data) // 36))
        file.write(data)
        data.clear()

    def face(points, color, mat=0):
        p, q, r, _ = points
        a, b, c = (q[i] - p[i] for i in range(3))
        d, e, f = (r[i] - p[i] for i in range(3))
        n = (b * f - c * e, c * d - a * f, a * e - b * d)
        length = max(hypot(*n), 1e-10)
        for i in (0, 1, 2, 2, 3, 0):
            data.extend(
                struct.pack(
                    "<8f4B",
                    *points[i],
                    *(j / length for j in n),
                    int(i in (1, 2)),
                    int(i > 1),
                    color >> 16,
                    (color >> 8) & 255,
                    color & 255,
                    mat,
                )
            )

    def box(x, y, z, w, d, h, color, mat=0):
        p = [
            (
                x + w * (i % 2 - 0.5),
                y + d * ((i >> 1) % 2 - 0.5),
                z + h * ((i >> 2) - 0.5),
            )
            for i in range(8)
        ]
        for ids in (
            (0, 1, 3, 2),
            (4, 6, 7, 5),
            (0, 4, 5, 1),
            (3, 7, 6, 2),
            (0, 2, 6, 4),
            (1, 5, 7, 3),
        ):
            face([p[i] for i in ids], color, mat)

    def pot(x, y, z, r, s, h, color, mat=0, steps=24):
        def pt(i, t):
            a = tau * i / steps
            radius = s if t else r
            return (x + cos(a) * radius, y + sin(a) * radius, z + t * h)

        for i in range(steps):
            face((pt(i, 0), pt(i + 1, 0), pt(i + 1, 1), pt(i, 1)), color, mat)
            for t in (0, 1):
                m = (x, y, z + t * h)
                face((pt(i, t), pt(i + 1, t), m, m), color, mat)

    # Elm boards with staggered joints, deep sill and narrow bronze mullions.
    box(0, 0, -0.09, 6.2, 6.2, 0.15, dark)
    for j in range(24):
        for k in range(4):
            x = -3 + (j % 3) * 0.58 + 2 * (k - 1)
            a, b = max(-3, x), min(3, x + 2)
            if b > a:
                box(
                    (a + b) / 2,
                    -2.875 + j * 0.25,
                    -0.016,
                    b - a - 0.004,
                    0.247,
                    0.032,
                    [wood, 0xB9744F, 0xC7865D][(j + 2 * k) % 3],
                    1,
                )
    box(0, 0, 3.14, 6.2, 6.2, 0.2, 0xEFDEBF)
    box(0, -3.08, 1.5, 6.2, 0.16, 3.1, 0xDBC6AC)
    box(0, 3.06, 0.22, 6.1, 0.14, 0.44, ash, 1)
    box(0, 2.9, 0.46, 6, 0.34, 0.065, wood, 1)
    for x in (-3, -1.12, 1.12, 3):
        box(x, 2.98, 1.74, 0.055, 0.115, 2.62, dark)
        box(x, 2.915, 1.74, 0.012, 0.012, 2.62, brass)
    box(0, 2.98, 2.58, 6, 0.11, 0.055, dark)
    box(0, 2.95, 2.97, 6, 0.20, 0.14, ash, 1)
    for k in (-1, 1):
        box(3.075 * k, 0, 1.5, 0.15, 6.1, 3.1, 0xD7CCB1 if k < 0 else 0x346068)
        box(2.94 * k, 0, 2.92, 0.115, 6, 0.18, wood, 1)
        box(2.93 * k, 0, 2.82, 0.065, 6, 0.023, milk, 2)
        box(2.94 * k, 0, 0.08, 0.105, 6, 0.16, ash, 1)
        for j in range(8):
            pot(
                k * (2.95 - j * 0.054),
                2.78 + 0.05 * (j % 2),
                0.51,
                0.063,
                0.052,
                2.43,
                0xD4BE96,
                3,
                10,
            )
        for i in range(18):
            box(k * 2.97, -2.96 + i * 0.09, 1.45, 0.07, 0.055, 2.8, wood, 1)
    # Entry, storage and a woven runner.
    box(0, -2.975, 1.15, 1.21, 0.07, 2.32, dark)
    box(0, -2.922, 1.12, 1.09, 0.05, 2.23, blue)
    box(0.39, -2.86, 1, 0.065, 0.08, 0.25, dark)
    box(0.39, -2.80, 1, 0.15, 0.04, 0.036, brass)
    box(-2.61, -2.12, 1.12, 0.68, 1.34, 2.24, ash, 1)
    for i in range(2):
        box(-2.24, -2.45 + i * 0.66, 1.12, 0.055, 0.64, 2.19, wood, 1)
        box(-2.18, -2.19 + i * 0.15, 1.12, 0.045, 0.032, 0.33, brass)
    box(0.27, 0.09, 0.014, 2.41, 3.12, 0.028, 0x983E2D, 4)
    # Triptych above the quilt.
    for i in range(3):
        y = 0.35 + i * 0.64
        box(-2.97, y, 1.76, 0.056, 0.54, 0.97, ash, 1)
        box(-2.93, y, 1.76, 0.028, 0.49, 0.92, milk)
        face(
            [
                (-2.91, y + u, z)
                for u, z in ((-0.21, 1.34), (0.21, 1.34), (0.21, 2.18), (-0.21, 2.18))
            ],
            milk,
            7 + i,
        )
    # Bed, stacked pillows, quilt and lantern.
    box(-2.07, 1.04, 0.21, 1.81, 2.43, 0.42, ash, 1)
    box(-2.07, 1.04, 0.51, 1.76, 2.4, 0.23, milk, 3)
    box(-2.07, 0.64, 0.64, 1.77, 1.62, 0.12, blue, 3)
    box(-1.18, 0.64, 0.5, 0.065, 1.62, 0.36, blue, 3)
    for i in range(6):
        box(
            -2.07,
            0.01 + i * 0.037,
            0.704,
            1.77,
            0.016,
            0.006,
            brass if i in (0, 5) else milk,
            3,
        )
    for x in (-2.48, -1.67):

        def cushion(i, j):
            a = tau * i / 32
            b = tau * (j / 32 - 0.25)

            def puff(v):
                return (1 if v >= 0 else -1) * abs(v) ** 0.55

            return (
                x + 0.37 * puff(cos(a) * cos(b)),
                1.85 + 0.26 * puff(sin(a) * cos(b)),
                0.71 + 0.108 * puff(sin(b)),
            )

        for i in range(32):
            for j in range(16):
                face(
                    [
                        cushion(i + u, j + v)
                        for u, v in ((0, 0), (1, 0), (1, 1), (0, 1))
                    ],
                    milk,
                    3,
                )
    box(-2.06, 2.34, 0.48, 1.85, 0.14, 0.96, wood, 1)
    box(-2.64, -0.65, 0.30, 0.66, 0.61, 0.6, ash, 1)
    pot(-2.64, -0.65, 0.60, 0.17, 0.17, 0.04, brass)
    pot(-2.64, -0.65, 0.64, 0.026, 0.026, 0.24, dark)
    pot(-2.64, -0.65, 0.88, 0.19, 0.12, 0.32, 0xFFCB78, 2)
    # Woven pendant and work lamp.
    for x, y, z, r in [(-1.86, 1.07, 2.24, 0.31), (2.22, 2.06, 2.02, 0.20)]:
        pot(x, y, z, 0.012, 0.012, 3.04 - z, dark)
        pot(x, y, z - 0.04, 0.088, 0.078, 0.12, brass)
        pot(x, y, z - 0.23, r, r * 0.38, 0.19, 0xCB5F32)
        pot(x, y, z - 0.26, r * 0.85, r * 0.85, 0.035, 0xFFCC88, 2)
    # Framed private print and books.
    box(2.94, 0, 1.62, 0.098, 1.84, 1.30, ash, 1)
    box(2.88, 0, 1.62, 0.04, 1.76, 1.22, milk)
    face(
        [
            (2.855, y, z)
            for y, z in ((0.78, 1.10), (-0.78, 1.10), (-0.78, 2.14), (0.78, 2.14))
        ],
        milk,
        5,
    )
    box(2.72, 0, 0.37, 0.51, 2.08, 0.74, ash, 1)
    box(2.71, 0, 0.76, 0.55, 2.14, 0.06, wood, 1)
    for i in range(28):
        y = -0.98 + i * 0.068
        h = 0.19 + 0.12 * (sin(i * 49) ** 2)
        box(2.56, y, 0.41, 0.25, 0.057, h, [milk, blue, brass, 0xAC392B][i % 4])
        box(2.43, y, 0.44, 0.015, 0.058, 0.016, ash)
    # A crane-shaped planter with broad leaves.
    for x, y, z, size in [
        (2.68, -0.78, 0.79, 0.49),
        (-2.45, 2.62, 0.5, 0.66),
        (0.64, 2.63, 0.81, 0.33),
    ]:
        pot(x, y, z, 0.18 * size, 0.28 * size, 0.57 * size, 0xBB5535)
        pot(x, y, z + 0.54 * size, 0.30 * size, 0.30 * size, 0.085 * size, milk)
        pot(x, y, z + 0.62 * size, 0.25 * size, 0.25 * size, 0.018 * size, ash)
        for i in range(21):
            a = 2.4 * i

            def leaf(r, t, h):
                return (
                    x + size * (cos(a) * r - sin(a) * t),
                    y + size * (sin(a) * r + cos(a) * t),
                    z + size * h,
                )

            h = 0.84 + i * 0.041
            r = 0.55 - i * 0.016
            for k in (-1, 1):
                face(
                    (
                        leaf(0, 0, 0.62),
                        leaf(0.55 * r, 0, h + 0.1),
                        leaf(r, 0, h),
                        leaf(0.57 * r, k * 0.118, h - 0.025),
                    ),
                    plant if i % 2 else 0x6C974B,
                )
    # Desk and three stands for objects sent after the post routes.
    box(1.65, 2.42, 0.77, 2.42, 0.91, 0.08, wood, 1)
    for x in (0.52, 2.73):
        for y in (2.13, 2.71):
            box(x, y, 0.38, 0.065, 0.07, 0.76, dark)
    for x in (0.98, 1.66, 2.34):
        box(x, 2.28, 0.836, 0.58, 0.43, 0.052, ash, 1)
        box(x, 2.052, 0.836, 0.19, 0.019, 0.036, brass)
    finish("Room")
    # Material 6 follows the policy chosen for each individual keepsake.
    box(0.98, 2.26, 1.026, 0.485, 0.202, 0.214, blue, 6)
    box(0.98, 2.26, 1.14, 0.482, 0.20, 0.023, milk)
    box(0.98, 2.153, 1.064, 0.479, 0.02, 0.086, dark)
    for i in range(6):
        box(0.79 + i * 0.072, 2.138, 1.064, 0.007, 0.012, 0.09, milk)
    for x in (0.84, 1.12):
        box(x, 2.26, 0.914, 0.104, 0.232, 0.104, dark)
        box(x, 2.136, 0.914, 0.047, 0.01, 0.047, milk)
    box(0.98, 2.153, 0.991, 0.481, 0.02, 0.022, milk)
    finish("NightBus")
    pot(1.66, 2.27, 0.863, 0.14, 0.114, 0.048, dark)
    pot(1.66, 2.27, 0.911, 0.066, 0.064, 0.081, brass)
    box(1.66, 2.27, 1.046, 0.182, 0.087, 0.142, milk)
    box(1.66, 2.214, 1.04, 0.104, 0.03, 0.071, blue, 6)
    for i in range(5):
        x = 1.586 + i * 0.048
        z = 1.095 if i < 4 else 1.0
        for j in range(3):
            pot(x, 2.27, z, 0.019, 0.019, 0.013, dark)
            h = [0.035, 0.054, 0.062, 0.05, 0.038][i]
            pot(x, 2.27, z + 0.013, 0.021, 0.019, h, milk if j else brass)
            z += 0.013 + h
    finish("Paperweight")
    box(2.34, 2.26, 0.988, 0.38, 0.19, 0.25, wood, 6)
    box(2.34, 2.154, 1.07, 0.34, 0.034, 0.043, 0xFFBC61, 2)
    for i in range(13):
        box(2.19 + i * 0.016, 2.154, 0.965, 0.007, 0.023, 0.119, dark)
    for z in (0.93, 1.006):
        box(2.462, 2.14, z, 0.053, 0.047, 0.048, milk)
    pot(2.49, 2.30, 1.10, 0.006, 0.006, 0.22, dark)
    finish("Receiver")
    build_greenhouse(face, box, pot, finish)
    build_gallery(face, box, pot, finish)
    carriage(face, box, pot, finish)
    booth(face, box, pot, finish)
