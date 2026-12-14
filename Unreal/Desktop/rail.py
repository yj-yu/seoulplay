"""Sait Line carriage, local metres. Positive Y is towards the exit reader."""

from math import cos, sin, tau


def carriage(face, box, pot, finish):
    milk, shell, rubber, steel = 0xF6F0D9, 0xD4DED9, 0x172630, 0xB9CCCD
    green, gold, seat = 0x127E74, 0xFFB44A, 0x1A6872
    box(0, 0, -0.06, 3.2, 12.2, 0.12, 0x76878A, 20)
    box(0, 0, 2.53, 3.2, 12.2, 0.1, milk)
    for x in (-0.83, 0.83):
        box(x, 0, 2.43, 0.29, 12, 0.11, shell)
        box(x, 0, 2.362, 0.21, 12, 0.03, milk, 2)
    for i in range(-5, 6):
        box(0, i, 2.47, 1.32, 0.012, 0.02, steel)
        for j in range(7):
            box(0, i + j * 0.036, 2.45, 0.53, 0.014, 0.017, 0x62777B)
    for s in [-1, 1]:
        box(s * 1.55, 0, 1.23, 0.09, 12, 2.5, shell)
        box(s * 1.39, 0, 2.31, 0.24, 12, 0.29, milk)
        box(s * 1.29, 0, 2.18, 0.14, 12, 0.055, green)
        box(s * 1.24, 0, 2.11, 0.07, 12, 0.067, steel, 21)
        box(s * 0.72, 0, 2.10, 0.036, 12, 0.036, steel, 21)
        box(s * 1.45, 0, 0.19, 0.12, 12, 0.38, rubber)
        for i in range(-9, 10):
            y = i * 0.61
            if abs(y) < 0.6 or abs(y) > 4.4:
                continue
            box(s * 0.72, y, 2.09, 0.066, 0.12, 0.066, rubber)
            box(s * 0.72, y, 1.993, 0.021, 0.04, 0.193, 0x456067, 26)
            for j in range(14):

                def ring(k, r, y=y, s=s):
                    a = k * tau / 14
                    return (s * 0.72, y + sin(a) * r, 1.818 + cos(a) * r)

                face(
                    (
                        ring(j, 0.092),
                        ring(j, 0.069),
                        ring(j + 1, 0.069),
                        ring(j + 1, 0.092),
                    ),
                    gold,
                    26,
                )
            box(s * 0.72, y, 1.743, 0.03, 0.106, 0.025, gold, 26)
        for y in (-4.46, -0.99, 0.99, 4.46):
            pot(s * 0.79, y, 0.012, 0.022, 0.022, 2.1, steel, 21)
            for z in (0.05, 1.12, 2.04):
                pot(s * 0.79, y, z, 0.032, 0.032, 0.058, gold)
        # Two banks of contoured upholstery with a contrasting end seat.
        for direction in [-1, 1]:
            y = direction * 2.74
            box(s * 1.21, y, 0.285, 0.52, 3.42, 0.29, 0x465B60)
            box(s * 1.2, y, 0.38, 0.68, 3.42, 0.08, steel, 21)
            for j in range(6):
                yy = direction * (1.24 + 0.59 * j)
                cloth = 0xB15747 if j == 5 else seat
                box(s * 1.17, yy, 0.465, 0.59, 0.568, 0.105, cloth, 22)
                box(s * 1.405, yy, 0.717, 0.12, 0.568, 0.424, cloth, 22)
                box(s * 1.34, yy, 0.881, 0.012, 0.38, 0.023, 0x67B1A0)
            for yy in [direction * 1.88, direction * 3.59]:
                box(s * 1.485, yy, 1.51, 0.068, 1.68, 1.116, rubber)
                box(s * 1.45, yy, 1.51, 0.012, 1.595, 1.034, steel, 23)
            box(s * 1.26, y, 2.23, 0.02, 2.61, 0.108, rubber)
            for k in range(25):
                box(
                    s * 1.24,
                    y - 1.19 + k * 0.099,
                    2.23,
                    0.03,
                    0.042,
                    0.044,
                    green if k % 5 else gold,
                    2,
                )
        for y in (-5.31, 0, 5.31):
            for sign in (-1, 1):
                yy = y + sign * 0.386
                box(s * 1.454, yy, 1.05, 0.086, 0.756, 2.08, steel, 21)
                box(s * 1.398, yy, 1.50, 0.035, 0.598, 0.941, rubber)
                box(s * 1.375, yy, 1.50, 0.014, 0.54, 0.866, steel, 23)
                box(s * 1.395, yy, 0.88, 0.033, 0.736, 0.104, green)
            box(s * 1.402, y, 1.05, 0.06, 0.023, 2.1, rubber)
            box(s * 1.22, y, 0.004, 0.27, 1.53, 0.008, gold)
        box(s * 0.64, 0, 0.004, 0.044, 12, 0.008, 0xEDBA64)
        box(0, s * 5.95, 1.24, 3.13, 0.12, 2.52, shell)
        box(0, s * 5.86, 1.08, 1.35, 0.13, 2.16, rubber)
        for a in [-1, 1]:
            box(a * 0.31, s * 5.778, 1.04, 0.59, 0.048, 2.02, steel, 21)
            box(a * 0.31, s * 5.739, 1.49, 0.45, 0.033, 0.824, 0x132A33)
            box(a * 1.06, s * 5.83, 1.39, 0.46, 0.05, 0.67, green)
            for j in range(6):
                box(
                    a * 1.06,
                    s * 5.79,
                    1.56 - j * 0.06,
                    0.30 - j % 2 * 0.08,
                    0.03,
                    0.019,
                    milk,
                )
        box(0, s * 5.704, 2.03, 1.75, 0.16, 0.402, rubber)
    # Destination displays face the aisle.
    for s in (-1, 1):
        face(
            [
                (-0.82 * s, 5.61 * s, 1.86),
                (0.82 * s, 5.61 * s, 1.86),
                (0.82 * s, 5.61 * s, 2.2),
                (-0.82 * s, 5.61 * s, 2.2),
            ],
            milk,
            24,
        )
    box(0, 5.54, 0.61, 0.46, 0.27, 1.22, green)
    box(0, 5.52, 1.27, 0.72, 0.231, 0.741, rubber)
    box(0, 5.385, 1.29, 0.657, 0.042, 0.59, 0x184149)
    box(0, 5.346, 1.05, 0.64, 0.037, 0.028, gold, 2)
    for i in range(2):
        x = 0.3 * i - 0.15
        box(x, 5.345, 1.32, 0.244, 0.047, 0.305, green if not i else 0x995529)
        for k in range(i + 1):
            box(x + 0.058 * k - 0.029 * i, 5.31, 1.32, 0.026, 0.043, 0.151, milk, 2)
    for j in range(-5, 6):
        y = j + 0.13
        for a in [-1, 1]:
            for k in range(5):
                box(
                    a * 0.043 * k,
                    y - k * 0.035,
                    0.008,
                    0.044,
                    0.042,
                    0.005,
                    0x85D6AF,
                    25,
                )
    finish("SaitLine")
