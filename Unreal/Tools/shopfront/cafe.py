"""Haedam, an independent roastery with a pavement cake counter."""

from math import cos, sin, tau

from clinic import poster, seat
from fixtures import credenza, kiosk, partition, pendant, plant, room
from lettering import notice
from solids import INK, INOX, OAK, WHITE, colour

COPPER = 0xAB6637
OIL = 0x242C29
COFFEE = 0x2B150D


def cup(s, x, y, z, c=WHITE):
    s.cyl(x, y, z + 0.012, 0.072, 0.024, c, "porcelain", 24, 0.087)
    s.cyl(x, y, z + 0.065, 0.041, 0.086, c, "porcelain", 24, 0.058)
    s.cyl(x, y, z + 0.109, 0.052, 0.005, COFFEE, "lacquer")
    s.cyl(x, y, z + 0.112, 0.031, 0.004, 0xD2A463, "satin")
    for n in range(9):

        def at(i):
            a = i * tau / 18
            return x + 0.047 + 0.032 * sin(a), y, z + 0.066 + 0.028 * cos(a)

        s.rod(at(n), at(n + 1), 0.007, c, "porcelain", 6)


def machine(s, x, y, z):
    box = s.box
    box(x, y, z + 0.081, 1.117, 0.619, 0.151, INK, "satin", 0.042)
    box(x, y - 0.161, z + 0.164, 1.058, 0.293, 0.026, INOX, "steel")
    box(x, y + 0.137, z + 0.353, 1.086, 0.283, 0.543, 0x756E60, "steel", 0.026)
    for side in (-1, 1):
        box(
            x + side * 0.518,
            y,
            z + 0.349,
            0.117,
            0.591,
            0.549,
            0x253A32,
            "lacquer",
            0.031,
        )
        s.rod(
            (x + side * 0.531, y - 0.256, z + 0.492),
            (x + side * 0.661, y - 0.231, z + 0.241),
            0.014,
            INOX,
        )
    box(x, y, z + 0.581, 1.164, 0.667, 0.242, INOX, "steel", 0.061)
    box(x, y - 0.34, z + 0.59, 1.028, 0.033, 0.162, COPPER, "brass", 0.017)
    for d in (-1, 0, 1):
        a = x + d * 0.293
        s.cyl(a, y - 0.187, z + 0.452, 0.087, 0.109, INK, "steel")
        s.cyl(a, y - 0.187, z + 0.393, 0.076, 0.032, INOX, "steel")
        s.rod(
            (a + 0.046, y - 0.226, z + 0.406),
            (a + 0.17, y - 0.423, z + 0.374),
            0.022,
            INK,
            "satin",
        )
        s.cyl(a, y - 0.187, z + 0.343, 0.015, 0.054, COPPER, "brass")
        s.cyl(a, y - 0.187, z + 0.239, 0.069, 0.123, WHITE, "porcelain", 20, 0.078)
        box(a, y - 0.36, z + 0.611, 0.182, 0.019, 0.067, INK, "lacquer")
        for i in range(4):
            box(
                a + (i - 1.5) * 0.041,
                y - 0.373,
                z + 0.611,
                0.025,
                0.009,
                0.014,
                0xA6C6A5,
                "led",
            )
    for i in range(8):
        s.cyl(
            x + (i - 3.5) * 0.127,
            y - 0.139,
            z + 0.755,
            0.059,
            0.109,
            0xE1D8C5,
            "porcelain",
            20,
            0.043,
        )
    a = x - 0.896
    s.cyl(a, y, z + 0.108, 0.166, 0.215, INK)
    s.cyl(a, y, z + 0.327, 0.134, 0.323, 0x304237, "lacquer")
    s.rod((a, y, z + 0.386), (a, y - 0.17, z + 0.342), 0.057, INOX)
    s.profile(
        (a, y, z + 0.469),
        (a, y, z + 0.875),
        ((0, 0.067), (0.47, 0.183), (1, 0.172)),
        0x4C2615,
        "lacquer",
    )
    s.cyl(a, y, z + 0.888, 0.182, 0.034, COPPER, "brass")


def drum(s, x):
    # Fluted cooling tray, cast endplate and trier handle.
    y = 4.372
    box = s.box
    for d in (-1, 1):
        box(x + 0.588 * d, y, 0.585, 0.13, 0.63, 1.177, INK, "steel", 0.031)
    s.rod((x, y - 0.041, 1.48), (x, y + 0.733, 1.48), 0.807, INK, "satin", 48)
    for i, (r, c) in enumerate(
        ((0.773, COPPER), (0.687, OIL), (0.441, INK), (0.224, INOX), (0.169, 0x322619))
    ):
        s.rod(
            (x, y - 0.091 - 0.046 * i, 1.48),
            (x, y - 0.036 - 0.046 * i, 1.48),
            r,
            c,
            "brass" if c == COPPER else "lacquer",
            48,
        )
    for j in range(16):
        a = tau * j / 16
        s.ball(
            x + cos(a) * 0.731,
            y - 0.091,
            1.48 + sin(a) * 0.731,
            0.022,
            0.022,
            0.022,
            0xCAB992,
            "brass",
            8,
        )
    for d in (-1, 1):
        s.rod(
            (x + d * 0.394, y - 0.204, 1.767),
            (x + d * 0.394, y - 0.131, 1.767),
            0.109,
            0xE2CEAD,
            "porcelain",
            28,
        )
        s.rod(
            (x + d * 0.394, y - 0.21, 1.767),
            (x + d * 0.348, y - 0.21, 1.813),
            0.01,
            INK,
        )
    s.rod(
        (x - 0.439, y - 0.168, 1.239), (x - 0.607, y - 0.334, 1.391), 0.04, OAK, "wood"
    )
    s.cyl(x, y + 0.34, 2.424, 0.127, 0.531, INOX, "steel")
    s.cyl(x, y + 0.34, 2.79, 0.127, 0.501, COPPER, "brass", 32, 0.457)
    s.cyl(x, y + 0.34, 3.049, 0.464, 0.053, OIL, "satin", 32)
    s.cyl(x, y - 0.187, 0.416, 0.419, 0.832, OIL, "satin", 32)
    s.cyl(x, y - 0.187, 0.813, 0.727, 0.209, COPPER, "brass", 32)
    s.cyl(x, y - 0.187, 0.924, 0.688, 0.02, COFFEE, "paint", 32)
    s.cyl(x, y - 0.187, 0.993, 0.056, 0.117, INOX, "steel")
    box(x, y - 0.187, 0.995, 1.361, 0.045, 0.069, INOX, "steel", 0.012, 0.41)


def pastries(s, x, y, z, variety):
    s.cyl(x, y, z + 0.021, 0.188, 0.043, 0xE6D1AD, "porcelain", 24, 0.209)
    cream = 0xF4D7A3
    if variety % 3 == 0:
        for j in range(6):
            s.cyl(
                x,
                y,
                z + 0.059 + 0.029 * j,
                0.155,
                0.03,
                cream if j % 2 else 0xAD6836,
                "satin",
                24,
            )
        for j in range(8):
            a = j * tau / 8
            s.ball(
                x + 0.109 * cos(a),
                y + 0.109 * sin(a),
                z + 0.251,
                0.033,
                0.032,
                0.047,
                0xB5271C,
                "satin",
                10,
            )
        s.ball(x, y, z + 0.245, 0.068, 0.068, 0.04, WHITE)
    elif variety % 3 == 1:
        s.cyl(x, y, z + 0.109, 0.137, 0.132, 0x4C2817, "lacquer", 28)
        for i in range(11):
            a = i * tau / 11
            s.ball(
                x + 0.112 * cos(a),
                y + 0.112 * sin(a),
                z + 0.183,
                0.027,
                0.036,
                0.023,
                cream,
                "satin",
                8,
            )
        s.ball(x, y, z + 0.201, 0.044, 0.042, 0.041, 0xD3492C, "satin", 10)
    else:
        for k in range(3):
            for n in range(5):
                a = n * tau / 5 + k
                s.ball(
                    x + 0.096 * cos(a),
                    y + 0.096 * sin(a),
                    z + 0.087 + 0.07 * k,
                    0.068,
                    0.063,
                    0.046,
                    0xB57037 if k % 2 == 0 else 0xDBA055,
                    "satin",
                    10,
                )


def cafe(s):
    room(s, 0x655341, 0x554A42, 0x776353, True)
    box = s.box
    s.section = "rear"
    partition(s, -0.444, 5.166, 7.53, 3.18, 0x715139)
    drum(s, -3.096)
    credenza(s, 0.989, 4.747, 5.88, 0.933, 0.772, 0x5E3E2C, 0xBE9469)
    for i, (a, b) in enumerate(
        (
            ("핸드드립", "6.0"),
            ("바닐라 라떼", "5.5"),
            ("플랫 화이트", "5.0"),
            ("오늘의 원두", "산미  /  고소함"),
        )
    ):
        x = -1.166 + 1.403 * i
        box(x, 4.998, 2.514, 1.344, 0.114, 0.852, 0x4C2A19, "wood", 0.017)
        s.print(
            x,
            4.921,
            2.514,
            1.291,
            0.798,
            notice(a, b, "#162420", "#F4DEBB", (636, 418), "S"),
            "sign",
        )
    machine(s, -0.531, 4.731, 0.933)
    for row in range(3):
        z = 0.988 + row * 0.369
        box(2.266, 4.799, z, 2.951, 0.527, 0.052, OAK, "wood")
        for j in range(12):
            x = 1.012 + 0.231 * j
            h = s.r.uniform(0.191, 0.298)
            c = (0x885024, 0xB9935B, 0xCEBE9F, 0x5C4030, 0x20302F)[(j // 4 + row) % 5]
            box(x, 4.746, z + 0.026 + h / 2, 0.182, 0.121, h, c, "cloth", 0.017)
            box(x, 4.746, z + 0.026 + h, 0.181, 0.031, 0.036, c, "cloth", 0.008)
            box(
                x,
                4.679,
                z + 0.136,
                0.105,
                0.009,
                0.132,
                WHITE if c != 0xCEBE9F else OIL,
            )
            box(x, 4.67, z + 0.14, 0.057, 0.01, 0.026, COPPER)
    for side in (-1, 1):
        for j, title in enumerate(("생두", "로스팅", "오늘의 향")):
            poster(
                s,
                side,
                1.033 + j * 1.46,
                title,
                "H A E D A M",
                "#292321",
                "#CCAC76",
                1.153,
                0.839,
            )
    s.section = "counter"
    credenza(s, 1.047, 3.119, 5.611, 1.089, 0.953, 0x684630, 0xBE9F78)
    for j in range(73):
        box(
            1.047 + (j - 36) * 0.075,
            2.631,
            0.563,
            0.05,
            0.052,
            0.891,
            colour(0x794729, s.r.uniform(0.76, 1.09)),
            "wood",
            0.006,
        )
    box(1.047, 2.591, 0.596, 1.933, 0.047, 0.541, OIL, "satin", 0.008)
    s.print(
        1.047,
        2.554,
        0.596,
        1.796,
        0.45,
        notice(
            "해 담   커 피", "시 간 을    볶 다", "#202720", "#E2B374", (856, 191), "S"
        ),
        "sign",
    )
    kiosk(s, -1.169, 2.861, 1.089)
    for j in range(5):
        x = -0.501 + 0.216 * j
        for k in range(s.r.randint(3, 9)):
            s.cyl(
                x,
                3.129,
                1.167 + 0.033 * k,
                0.063,
                0.146,
                0xAF8256 if j % 2 else WHITE,
                "paint",
                16,
                0.081,
            )
    machine(s, 2.059, 3.117, 1.089)
    plant(s, 3.516, 3.192, 1.089, 1.014, 0xD8BA86)
    for x in (-1.036, 0.31, 1.648, 2.971):
        pendant(s, x, 2.873, 2.252, 0.251, 0x98603F)
    seat(s, -3.466, 2.991, 0x765137)
    seat(s, -2.614, 2.991, 0x765137)
    s.section = "near"
    credenza(s, 2.687, 1.108, 2.666, 0.664, 0.789, 0x342E27, 0xB6885B)
    for i in (-1, 1):
        box(
            2.687 + 1.307 * i, 1.118, 1.066, 0.048, 0.777, 0.944, COPPER, "brass", 0.011
        )
    for row in range(2):
        z = 0.689 + row * 0.393
        box(2.687, 1.106, z, 2.593, 0.731, 0.034, 0x453629, "steel", 0.006)
        for j in range(5):
            pastries(s, 1.692 + j * 0.49, 1.111, z + 0.019, row + j)
        box(2.687, 0.761, z + 0.357, 2.623, 0.041, 0.034, 0xFFC683, "lamp")
        s.area(
            (2.687, 0.771, z + 0.33),
            (2.687, 1.132, z + 0.083),
            2.484,
            0.031,
            9,
            0xFFD19F,
        )
    box(2.687, 1.106, 1.495, 2.664, 0.791, 0.071, 0x38342B, "satin", 0.014)
    s.print(
        2.687,
        0.704,
        0.356,
        1.236,
        0.273,
        notice(
            "오늘 구운 빵", paper="#281C18", ink="#DEC391", size=(555, 118), style="S"
        ),
        "sign",
    )
    plant(s, -3.856, 1.11, 0, 1.967, 0x865235, 39)
    seat(s, -3.106, 1.214, 0x695748, 0.661)
    seat(s, -1.406, 1.214, 0x695748, 0.661)
    s.cyl(-2.287, 1.119, 0.394, 0.06, 0.761, COPPER, "brass")
    s.cyl(-2.287, 1.119, 0.081, 0.326, 0.099, OIL, "steel")
    s.cyl(-2.287, 1.119, 0.794, 0.436, 0.059, OAK, "wood", 40)
    cup(s, -2.511, 1.046, 0.831)
    cup(s, -2.084, 1.081, 0.831, 0x45605D)
    plant(s, -2.296, 1.29, 0.827, 0.41, WHITE, 12)
    pendant(s, -2.287, 1.148, 2.079, 0.263, OIL)
