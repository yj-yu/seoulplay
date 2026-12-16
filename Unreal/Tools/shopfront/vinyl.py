"""Listening booths, vinyl bins and the listening desk in the record shop."""

from math import tau
from random import Random

from fixtures import credenza, kiosk, partition, pendant, plant, room
from lettering import SLEEVES, notice
from solids import HALF, INK, INOX


def speaker(s, x, y, z, w, h):
    box = s.box
    box(x, y, z + h / 2, w, w * 0.95, h, 0x422D1E, "wood", 0.009)
    box(
        x, y - w * 0.482, z + h / 2, w * 0.93, 0.026, h * 0.95, 0x292426, "satin", 0.006
    )
    for height, r in ((0.319, 0.372), (0.72, 0.23), (0.916, 0.06)):
        start = y - w * 0.5
        s.profile(
            (x, start, z + h * height),
            (x, start - 0.054, z + h * height),
            [(0.0, w * r), (0.66, w * r), (0.93, w * r * 0.82)],
            INK,
            "satin",
            40,
        )
        s.rod(
            (x, start - 0.048, z + h * height),
            (x, start - 0.054, z + h * height),
            w * r * 0.802,
            0x9D8865,
            "satin",
            40,
        )
        s.rod(
            (x, start - 0.054, z + h * height),
            (x, start - 0.068, z + h * height),
            w * r * 0.648,
            0x5D4C34,
            "satin",
            40,
            w * r * 0.34,
        )
        s.ball(
            x,
            start - 0.065,
            z + h * height,
            r * w * 0.32,
            r * w * 0.19,
            r * w * 0.32,
            INK,
            "lacquer",
        )


def disc(s, x, y, z, r, tone=0xD59F45):
    for k, c in (
        (1.0, 0x121316),
        (0.962, 0x25252A),
        (0.92, 0x17171A),
        (0.8, 0x282932),
        (0.775, 0x191B1E),
        (0.708, 0x282932),
        (0.69, 0x191B1E),
        (0.395, INK),
        (0.321, tone),
        (0.024, 0xC0B9B0),
    ):
        s.rod(
            (x, y, z),
            (x, y - (1.1 - k) * 0.008, z),
            k * r,
            c,
            "disc" if k > 0.35 else "paint",
            64,
        )


def hifi(s, x, y, z):
    s.box(x, y, z + 0.06, 0.94, 0.58, 0.12, 0xC2AD8B, "wood", 0.017)
    s.box(x + 0.026, y, z + 0.137, 0.84, 0.545, 0.034, INOX, "satin", 0.009)
    s.cyl(x - 0.047, y, z + 0.18, 0.25, 0.047, INK, "steel", 52)
    s.cyl(x - 0.047, y, z + 0.211, 0.248, 0.01, 0x272323, "disc", 52)
    s.cyl(x - 0.047, y, z + 0.217, 0.081, 0.005, 0xAB533A, "satin")
    s.cyl(x - 0.047, y, z + 0.222, 0.008, 0.042, INOX, "steel")
    s.cyl(x + 0.332, y + 0.16, z + 0.211, 0.05, 0.16, INK, "steel")
    s.rod(
        (x + 0.332, y + 0.16, z + 0.282), (x + 0.147, y - 0.136, z + 0.25), 0.009, INOX
    )
    s.box(x + 0.147, y - 0.145, z + 0.249, 0.034, 0.068, 0.032, INK)
    for j in range(2):
        s.cyl(x + 0.322 + j * 0.041, y - 0.207, z + 0.171, 0.018, 0.032, INK, "steel")
    s.box(x + 0.345, y - 0.273, z + 0.134, 0.037, 0.016, 0.012, 0xB9ED86, "led")


def record_shop(s):
    room(s, 0x534239, 0x765645, 0x8C674E, True)
    box = s.box
    pick = s.r.choice
    s.section = "rear"
    plank = 0x98633D
    for x in (-2.73, 2.73):
        box(x, 5.12, 1.44, 2.76, 0.33, 2.86, 0x312820, "wood")
        for j in range(7):
            sleeves = Random(5103 + j + int(41 * x)).sample(SLEEVES, 7)
            z = 0.11 + j * 0.419
            box(x, 4.874, z, 2.74, 0.364, 0.044, plank, "wood", 0.004)
            for k in range(7):
                a = x + (k - 3) * 0.375
                if j < 2 or s.r.random() < 0.25:
                    for n in range(18):
                        tone = pick(
                            (0x1C1E22, 0xCEB887, 0x847561, 0xAEB8B6, 0xB35134, 0xF1DFAB)
                        )
                        box(
                            a + (n - 8.5) * 0.0193,
                            4.89 + s.r.random() * 0.014,
                            z + 0.186,
                            0.017,
                            0.317,
                            s.r.uniform(0.308, 0.34),
                            tone,
                        )
                else:
                    box(a, 4.93, z + 0.186, 0.328, 0.206, 0.328, 0x392E24)
                    s.print(a, 4.825, z + 0.186, 0.327, 0.327, sleeves[k])
            if j >= 2:
                box(x, 4.757, z - 0.022, 2.68, 0.018, 0.009, 0xF5C489, "led")
                s.area(
                    (x, 4.692, z - 0.042),
                    (x, 5.0, z - 0.21),
                    2.52,
                    0.051,
                    1.94,
                    0xFFE2B6,
                )
        for k in (-1, 1):
            box(x + k * 1.356, 4.918, 1.543, 0.04, 0.428, 2.98, plank, "wood")
    partition(s, 0, 5.0, 2.72, 3.18)
    box(0, 4.903, 2.4, 2.22, 0.081, 0.642, INK, "wood", 0.012)
    s.print(
        0,
        4.856,
        2.4,
        2.135,
        0.554,
        notice(
            "빈티지 레코드",
            "서 울    /    LP  ·  수 리  ·  청 음",
            "#302622",
            "#FFDB9C",
            (960, 260),
            "S",
        ),
        "lightbox",
    )
    for x in (-0.628, 0.628):
        disc(s, x, 4.907, 1.412, 0.471, 0xC78F4A if x > 0 else 0x709483)
    for side, name in ((1, "right"), (-1, "left")):
        s.section = name
        for j in range(5):
            y = 0.697 + j * 0.916
            box(side * (HALF - 0.061), y, 1.758, 0.052, 0.748, 1.09, INK, "wood", 0.005)
            s.print(
                side * (HALF - 0.093),
                y,
                1.758,
                0.708,
                1.04,
                SLEEVES[(j + 7 * side) % 34],
                rot=-side * tau * 0.25,
            )
        box(side * 3.925, 2.597, 0.553, 0.475, 5.065, 1.106, 0x252122, "wood")
        for j in range(130):
            box(
                side * 3.689,
                0.126 + 0.038 * j,
                0.635,
                0.064,
                0.035,
                s.r.uniform(0.64, 0.893),
                pick((0xECE0CC, 0x493529, 0xBB9474)),
                "wood",
            )
    s.section = "counter"
    credenza(s, 0, 3.116, 4.44, 1.038, 0.75, 0x996439, 0x654026)
    for j in range(6):
        s.print((j - 2.5) * 0.53, 2.732, 0.577, 0.427, 0.427, SLEEVES[j + 5])
    hifi(s, -1.15, 3.03, 1.038)
    hifi(s, 0.19, 3.03, 1.038)
    kiosk(s, 1.58, 3.0, 1.038)
    for x in (-3.17, 3.17):
        speaker(s, x, 3.18, 0.0, 0.836, 1.598)
        plant(s, x, 3.18, 1.6, 0.663, 0xAE794E, 16)
    for x in (-1.71, 0.0, 1.71):
        pendant(s, x, 3.04, 2.329, 0.266, 0xA57247)
    s.section = "near"
    for side in (-1, 1):
        x = side * 2.42
        box(x, 1.135, 0.11, 2.5, 0.53, 0.189, INK, "wood", 0.012)
        box(x, 1.129, 0.458, 2.59, 0.634, 0.665, plank, "wood", 0.008)
        for i in range(7):
            a = x + (i - 3) * 0.363
            for k in range(11):
                z = 0.895 + s.r.random() * 0.034 + 0.013 * k
                box(
                    a,
                    0.932 + k * 0.035,
                    z,
                    0.321,
                    0.024,
                    0.318,
                    pick((0x252427, 0xCBA056, 0xB3ADA2, 0xBB7844)),
                )
            s.print(a, 0.913, 0.898, 0.321, 0.321, SLEEVES[4 + side * 4 + i], tilt=0.04)
            box(a - 0.18, 1.139, 0.779, 0.017, 0.64, 0.278, 0x302216, "wood")
        for k in range(9):
            box(
                x + (k - 4) * 0.279, 0.803, 0.403, 0.019, 0.039, 0.486, 0x6A4427, "wood"
            )
        box(x, 0.792, 0.699, 2.57, 0.024, 0.031, 0x957454, "brass")
        label = "국내 음반" if side < 0 else "중고 수입반"
        s.print(
            x,
            0.767,
            0.51,
            1.03,
            0.311,
            notice(
                label, "33⅓     /     STEREO", "#252221", "#F2D5A0", (512, 172), "S"
            ),
            "sign",
        )
    plant(s, -3.799, 0.992, 0.0, 1.915, 0x78472F)
    plant(s, 3.823, 1.16, 0.0, 1.428, 0x473A30)
    box(2.43, 1.06, 2.004, 1.21, 0.079, 1.209, 0x262228, "wood", 0.02)
    disc(s, 2.43, 1.014, 2.004, 0.518)
    for x in (1.974, 2.886):
        s.cyl(x, 1.06, 2.884, 0.009, 0.751, INK)
