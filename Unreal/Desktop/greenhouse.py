"""A rooftop market garden. Share the room builder's metre-based primitives."""

from math import sin, cos, tau, hypot
from random import Random


def build_greenhouse(face, box, pot, finish):
    rng = Random(2035)
    pine, lacquer, amber, cream = 0x244344, 0x218379, 0xF2A849, 0xF3E2BC
    iron, clay, earth, wood = 0x203333, 0xBA5939, 0x513225, 0xA66737

    # Flush street marker with an inlaid sprout. Local +X points up the street.
    pot(0, 0, 0, 0.79, 0.78, 0.02, iron, 6, 40)
    pot(0, 0, 0.02, 0.746, 0.746, 0.007, 0xFFD176, 13, 40)
    pot(0, 0, 0.027, 0.71, 0.71, 0.005, lacquer, 0, 40)
    box(-0.21, 0, 0.038, 0.45, 0.046, 0.01, cream, 13)
    for side in (-1, 1):
        for i in range(8):
            a, b = i / 8, (i + 1) / 8

            def sprout(t, k):
                return (0.4 * t, side * (0.45 * t + k * 0.16 * sin(t * 3.14159)), 0.045)

            face(
                [sprout(a, -1), sprout(b, -1), sprout(b, 1), sprout(a, 1)], 0xBCE68B, 13
            )
    finish("GardenLift")

    def beam(a, b, radius, color, mat=0):
        x, y, z = (b[i] - a[i] for i in range(3))
        length = hypot(x, y, z)
        h = hypot(x, y)
        u = (y / h, -x / h, 0) if h else (1, 0, 0)
        v = (-z * u[1] / length, z * u[0] / length, (x * u[1] - y * u[0]) / length)

        def end(p, i):
            t = tau * i / 6
            return tuple(
                p[j] + radius * (u[j] * cos(t) + v[j] * sin(t)) for j in range(3)
            )

        for i in range(6):
            face([end(a, i), end(a, i + 1), end(b, i + 1), end(b, i)], color, mat)

    def fruit(x, y, z, r, color):
        def point(i, j):
            t, a = tau * i / 10, tau * (j / 12 - 0.25)
            return (
                x + r * cos(t) * cos(a),
                y + r * sin(t) * cos(a),
                z + 0.92 * r * sin(a),
            )

        for i in range(10):
            for j in range(6):
                face(
                    [
                        point(i, j),
                        point(i + 1, j),
                        point(i + 1, j + 1),
                        point(i, j + 1),
                    ],
                    color,
                    12,
                )
        pot(x, y, z + r * 0.82, r * 0.53, r * 0.09, r * 0.28, 0x476027, 11, 6)

    def leaf(base, angle, size, rise, width, color, mat=11):
        c, s = cos(angle), sin(angle)

        def point(t, k):
            cross = width * k * sin(t * tau * 0.5) * (1 + 0.09 * cos(t * tau * 3))
            return (
                base[0] + size * (c * t - s * cross),
                base[1] + size * (s * t + c * cross),
                base[2]
                + size
                * (
                    rise * t
                    + (0.31 - 0.12 * abs(k)) * sin(t * tau * 0.5)
                    - 0.13 * t * t
                ),
            )

        for i in range(4):
            for k in (-1, 1):
                face(
                    [
                        point(i / 4, 0),
                        point(i / 4, k),
                        point((i + 1) / 4, k),
                        point((i + 1) / 4, 0),
                    ],
                    color if k < 0 else color + 0x080704,
                    mat,
                )

    def plant(x, y, z, kind, size=1.0):
        shift = rng.random() * tau
        if kind == 1:
            h = size * rng.uniform(0.72, 1.04)
            beam((x, y, z), (x, y, z + h), 0.012, 0x5C7333, 11)
            for i in range(12):
                a = shift + i * 2.4
                stem = z + h * (0.19 + i * 0.067)
                leaf(
                    (x, y, stem),
                    a,
                    0.23 * size,
                    0.25,
                    0.27,
                    rng.choice((0x416F28, 0x689536, 0x305D2A)),
                )
                if i in (2, 5, 9):
                    for j in range(3):
                        t = a + 0.65 * j
                        fruit(
                            x + 0.096 * size * cos(t),
                            y + 0.096 * size * sin(t),
                            stem - 0.042 * j,
                            0.056 * size,
                            rng.choice((0xF44920, 0xD6331C, 0xFA8730)),
                        )
        else:
            for i in range(13):
                a = shift + 2.4 * i
                if kind == 2:
                    h = size * (0.12 + i * 0.036)
                    if i == 0:
                        beam((x, y, z), (x, y, z + 0.56 * size), 0.01, 0x50432B, 11)
                    leaf(
                        (x, y, z + h),
                        a,
                        0.235 * size,
                        0.17,
                        0.41,
                        rng.choice((0x306537, 0x4D8C42, 0x438231)),
                    )
                else:
                    leaf(
                        (x, y, z + 0.006 * i),
                        a,
                        size * (0.24 - i * 0.009),
                        0.35 + i * 0.113,
                        0.43,
                        rng.choice((0x95BC39, 0x71A436, 0xABC94C, 0x65992F)),
                    )

    # Tiled deck, low parapet, panoramic glazing with timber handrails.
    box(0, 0, -0.09, 9.36, 9.76, 0.16, iron)
    for i in range(15):
        for j in range(16):
            box(
                (i - 7) * 0.62,
                (j - 7.5) * 0.60,
                -0.019,
                0.616,
                0.596,
                0.039,
                rng.choice((0xA59C8C, 0xA69782, 0xAFA492, 0xB9AA98)),
                10,
            )
    for s in (-1, 1):
        box(4.58 * s, 0, 0.21, 0.14, 9.6, 0.42, pine)
        box(0, 4.74 * s, 0.21, 9.15, 0.13, 0.42, pine)
        for z in (0.44, 1.01, 2.76):
            box(4.53 * s, 0, z, 0.09, 9.6, 0.07, wood if z == 1.01 else iron, 1)
            box(0, 4.71 * s, z, 9.12, 0.08, 0.07, wood if z == 1.01 else iron, 1)
        for x in (-3, -1.5, 0, 1.5, 3):
            box(x, s * 4.71, 1.82, 0.044, 0.06, 2.86, iron)
        for i in range(10):
            box(4.33 * s, -4.39 + i * 0.97, 1.035, 0.29, 0.935, 0.03, wood, 1)
        for j in range(9):
            y = j * 0.79 - 3.16
            x = 4.04 * s
            box(x, y, 0.46, 0.62, 0.77, 0.87, pine)
            box(x, y, 0.90, 0.65, 0.77, 0.08, wood, 1)
            pot(x, y, 0.94, 0.219, 0.258, 0.255, clay, 0, 12)
            pot(x, y, 1.18, 0.225, 0.225, 0.033, earth)
            plant(x, y, 1.20, 2 if j % 3 else 0, 1.14)
            if j % 3 == 0:
                beam((x, y, 1.21), (x, y, 1.79), 0.012, pine)
                for k in range(12):
                    leaf((x, y, 1.79), k * tau / 12, 0.145, 0.08, 0.18, 0xF49B24)
                fruit(x, y, 1.795, 0.064, earth)

    # Trusses, vent rails, orange glass pendant lamps and the lift doorway.
    for i in range(6):
        y = -4.69 + 1.876 * i
        for side in (-1, 1):
            box(4.53 * side, y, 1.45, 0.082, 0.09, 2.90, iron)
            beam((4.53 * side, y, 2.78), (0, y, 4.36), 0.061, pine)
            beam((4.53 * side, y, 2.18), (3.46 * side, y, 3.15), 0.038, pine)
            x = side * 2.88
            pot(x, y, 2.47, 0.011, 0.011, 0.90, iron)
            pot(x, y, 2.43, 0.078, 0.061, 0.11, amber)
            pot(x, y, 2.34, 0.19, 0.06, 0.115, clay)
            pot(x, y, 2.313, 0.174, 0.174, 0.029, 0xFFBD69, 2)
    for i in range(-3, 4):
        box(i * 1.21, 0, 4.36 - abs(i) * 0.421, 0.046, 9.46, 0.053, iron)
    box(0, -4.68, 1.28, 2.65, 0.19, 2.56, pine)
    for s in (-1, 1):
        box(s * 0.512, -4.562, 1.15, 1.01, 0.022, 2.29, 0x768483)
    box(0, -4.55, 2.39, 1.4, 0.06, 0.053, cream, 2)
    box(1.17, -4.54, 1.15, 0.19, 0.04, 0.36, iron)
    pot(3.72, 4.09, 0.02, 0.53, 0.53, 1.95, lacquer)
    for z in (0.19, 0.28, 1.63, 1.77, 1.96):
        pot(3.72, 4.09, z, 0.56, 0.56, 0.044, cream)
    # Packing table and empty market baskets.
    box(0, 3.79, 0.51, 3.02, 1.02, 1.02, pine)
    box(0, 3.79, 1.05, 3.13, 1.14, 0.09, wood, 1)
    for x in (-0.95, 0, 0.95):
        for j in range(3):
            for s in (-1, 1):
                box(x, 3.79 + s * 0.34, 1.15 + j * 0.105, 0.82, 0.033, 0.08, amber, 1)
                box(x + s * 0.395, 3.79, 1.15 + j * 0.105, 0.035, 0.67, 0.08, wood, 1)
        box(x, 3.205, 0.72, 0.56, 0.035, 0.05, cream, 2)
    finish("Atrium")
    for x in (-2.62, 0, 2.62):
        for s in (-1, 1):
            for t in (-1, 1):
                box(x + 0.61 * s, 0.12 + 0.55 * t, 0.37, 0.067, 0.067, 0.74, iron)
        box(x, 0.12, 0.23, 1.38, 1.34, 0.07, wood, 1)
        box(x, 0.12, 0.755, 1.46, 1.45, 0.39, clay)
        box(x, 0.12, 0.956, 1.39, 1.39, 0.022, earth)
        for z in (0.621, 0.912):
            box(x, 0.12, z, 1.50, 1.49, 0.074, pine)
        box(x, -0.64, 0.76, 0.78, 0.07, 0.19, cream)
        for j in range(9):
            box(x - 0.307 + j * 0.077, -0.682, 0.76, 0.055, 0.03, 0.087, 0x2B4B49, 13)
        for y in (-0.36, 0.12, 0.60):
            beam((x - 0.72, y, 0.98), (x + 0.72, y, 0.98), 0.012, iron)
        for dx in (-0.46, 0, 0.46):
            for dy in (-0.445, 0, 0.445):
                plant(x + dx, 0.12 + dy, 0.97, round(x / 2.62) + 1)
        finish("Garden" + str(round(x / 2.62) + 1))
    for x, k in ((-0.95, 0), (0, 1), (0.95, 2)):
        for j in range(4):
            if k == 1:
                for t in range(6):
                    fruit(
                        x + rng.uniform(-0.31, 0.31),
                        3.79 + rng.uniform(-0.23, 0.23),
                        1.35 + j * 0.035,
                        0.085,
                        0xED4922,
                    )
            else:
                plant(
                    x + (0.15 if j % 2 else -0.15),
                    3.79 + (0.14 if j // 2 else -0.14),
                    1.29,
                    k,
                    0.78,
                )
    finish("Baskets")
