"""Common architectural details, light fittings and moveable fixtures."""

from math import cos, sin

from solids import DEPTH, HALF, HEIGHT, INK, OAK, colour


def room(s, tint=0x8A7564, side=0x73675D, stone=0x8B7762, night=False):
    box = s.box
    s.section = "rear"
    box(0, DEPTH + 0.055, HEIGHT * 0.5, 8.68, 0.11, HEIGHT + 0.19, tint, "plaster")
    box(0, DEPTH - 0.058, 0.106, 8.64, 0.12, 0.212, INK, "satin")
    for u, part in ((1, "right"), (-1, "left")):
        s.section = part
        box((HALF + 0.048) * u, 2.63, 1.59, 0.096, 5.6, 3.4, side, "plaster")
        box((HALF - 0.028) * u, 2.63, 0.09, 0.057, 5.48, 0.18, INK, "satin")
        for j in range(8):
            box(
                (HALF - 0.011) * u,
                0.37 + j * 0.67,
                1.63,
                0.027,
                0.663,
                2.91,
                colour(side, s.r.uniform(0.937, 1.05)),
                "wood",
                0.003,
            )
    s.section = "floor"
    box(0, 2.61, -0.036, 8.83, 5.65, 0.064, 0x302E2E, "plaster")
    for i in range(-6, 6):
        for j in range(8):
            box(
                (i + 0.5) * 0.767,
                j * 0.757 + 0.213,
                -0.02,
                0.763,
                0.753,
                0.04,
                colour(stone, s.r.uniform(0.92, 1.04)),
                "plaster",
                0.0018,
            )
    s.section = "roof"
    box(0, 2.66, 3.226, 8.91, 5.69, 0.092, 0x282725 if night else 0xBCB6A7, "plaster")
    for k in range(-5, 6):
        box(0.838 * k, 2.64, 3.157, 0.042, 5.55, 0.047, 0x252526, "satin")
    for y in (1.34, 3.26, 4.67):
        box(0, y, 3.091, 8.8, 0.064, 0.075, INK, "steel")
        for x in (-3.32, -1.68, 0.0, 1.68, 3.32):
            box(x, y, 3.05, 1.32, 0.041, 0.029, 0xFFF0CC, "lamp")
    for x in (-2.42, 2.42):
        box(x, 2.21, 3.119, 1.31, 0.58, 0.122, 0x56534C, "steel")
        box(x, 2.21, 3.05, 1.28, 0.54, 0.073, 0x1F1F1E, "satin")
        for j in range(14):
            box(x, 1.957 + j * 0.039, 3.013, 1.26, 0.022, 0.03, 0xB1B2A9, "steel")
    # A cool street-side fill and warmer pools towards the back.
    s.area((0, -2.8, 2.75), (0, 3.0, 0.82), 6.85, 3.9, 309, 0xDFE9FF)
    for x in (-2.13, 2.13):
        for y in (1.36, 3.92):
            s.area(
                (x, y, 2.99),
                (x, y + 0.31, 0.18),
                2.31,
                1.24,
                72 if night else 121,
                0xFFE3BD if night else 0xFFECD9,
            )
    for x in (-3.0, 0.0, 3.0):
        s.area(
            (x, 4.45, 2.91), (x, 5.19, 1.1), 2.0, 0.32, 38 if night else 61, 0xFFDCAB
        )


def partition(s, x, y, w, h, detail=0x9B6C42):
    count = round(w / 0.087)
    s.box(x, y + 0.025, h * 0.5, w, 0.05, h, 0x322721, "wood")
    for j in range(count):
        s.box(
            x + (j - (count - 1) / 2.0) * w / count,
            y - 0.021,
            h * 0.5,
            w / count - 0.017,
            0.062,
            h,
            colour(detail, s.r.uniform(0.89, 1.06)),
            "wood",
            0.004,
        )


def pendant(s, x, y, z, r=0.21, c=0x5C4B36):
    s.cyl(x, y, (z + HEIGHT) * 0.5, 0.009, HEIGHT - z, 0x1B1817, "steel", 10)
    s.cyl(x, y, z + 0.23, 0.05, 0.108, c, "satin")
    s.profile(
        (x, y, z),
        (x, y, z + 0.22),
        [(0, r), (0.06, r), (0.65, r * 0.58), (1.0, 0.065)],
        c,
        "satin",
        32,
    )
    s.cyl(x, y, z - 0.008, r * 0.997, 0.024, 0xFFF3CD, "lamp", 28)
    s.ball(x, y, z - 0.025, 0.064, 0.064, 0.052, 0xFFDA83, "lamp")
    s.area((x, y, z - 0.064), (x, y, 0.0), r * 1.45, r * 1.45, 17.0, 0xFFD293)


def plant(s, x, y, z, h, pot=0x94714F, count=32):
    r = 0.121 * h
    s.profile(
        (x, y, z),
        (x, y, z + h * 0.218),
        [(0, r * 0.72), (0.08, r * 0.77), (0.88, r), (0.91, r * 1.04), (1, r * 1.04)],
        pot,
        "satin",
    )
    s.cyl(x, y, z + 0.218 * h, r * 0.9, 0.007, 0x32261E, "plaster")
    for k in range(count):
        a = k * 2.39996 + s.r.uniform(-0.39, 0.39)
        u, v = cos(a), sin(a)
        spread = 0.238 * (0.72 + 0.6 * s.r.random()) * h
        height = h * (0.19 + 0.47 * k / count)
        lift = h * (0.105 + 0.115 * s.r.random())
        p = (x + u * 0.04 * h, y + v * 0.04 * h, z + 0.18 * h)
        b = (x + u * spread * 0.3, y + v * spread * 0.3, z + height + 0.11 * h)
        s.rod(p, b, 0.0035 * h, 0x4C6936, "foliage", 5)
        pts = []
        width = h * (0.016 + 0.028 * s.r.random())
        for j in range(7):
            t = j / 6
            w = width * (sin(t * 3.1415926) ** 0.73 + 0.02)
            for d in (-1, 0, 1):
                pts.append(
                    (
                        b[0] + u * spread * t - v * w * d,
                        b[1] + v * spread * t + u * w * d,
                        b[2] + lift * (1.2 * t - 0.96 * t * t) + w * 0.45 * abs(d),
                    )
                )
        faces = [(i, i + 3, i + 4, i + 1) for j in range(6) for i in (3 * j, 3 * j + 1)]
        s.batch("foliage").add(
            pts, faces, s.r.choice((0x537E39, 0x284836, 0x2F5931, 0x749A4E, 0x607B39))
        )


def credenza(s, x, y, w, h=0.88, d=0.63, tone=OAK, top=0xC8B292):
    box = s.box
    box(x, y, 0.064, w - 0.081, d - 0.12, 0.128, INK, "wood")
    box(x, y, h * 0.5 + 0.031, w - 0.022, d - 0.061, h - 0.144, 0x241B14, "wood")
    n = round(w / 0.472)
    for j in range(n):
        mid = x + (j - (n - 1) * 0.5) * (w - 0.026) / n
        box(
            mid,
            y - d * 0.5 + 0.027,
            h * 0.5 + 0.031,
            (w - 0.026) / n - 0.006,
            0.021,
            h - 0.149,
            colour(tone, s.r.uniform(0.92, 1.055)),
            "wood",
            0.003,
        )
        box(
            mid,
            y - d * 0.5 + 0.003,
            h - 0.133,
            0.163,
            0.024,
            0.022,
            0xBCAD88,
            "brass",
            0.004,
        )
    box(x, y, h - 0.023, w, d, 0.046, top, "satin", 0.009)


def kiosk(s, x, y, z, c=INK):
    box = s.box
    box(x, y, z + 0.012, 0.24, 0.21, 0.024, c, "satin", 0.008)
    box(x, y, z + 0.118, 0.07, 0.067, 0.226, c, "satin", 0.009)
    box(x, y, z + 0.266, 0.428, 0.048, 0.282, c, "satin", 0.011)
    box(x, y - 0.026, z + 0.264, 0.39, 0.015, 0.251, 0x36565B, "lacquer", 0.006)
    box(x - 0.145, y - 0.035, z + 0.294, 0.027, 0.005, 0.135, 0x499E93, "led")
    for i in range(5):
        box(
            x + 0.016,
            y - 0.035,
            z + 0.353 - i * 0.043,
            s.r.uniform(0.083, 0.23),
            0.005,
            0.012,
            0xA6CFC1,
            "led",
        )
    box(x + 0.141, y - 0.035, z + 0.191, 0.056, 0.005, 0.065, 0xE6AA56, "led")
