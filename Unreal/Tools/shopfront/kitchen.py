"""A tiled soup kitchen and a cedar-panelled neighbourhood dining room."""

from math import cos, sin, tau

from fixtures import credenza, kiosk, partition, pendant, plant, room
from lettering import notice
from solids import INK, INOX, WHITE, colour


def bowl(s, x, y, z, r, bibim=False):
    dark = 0x262321 if bibim else 0xDCD6C9
    s.profile(
        (x, y, z),
        (x, y, z + r * 0.89),
        [
            (0, r * 0.58),
            (0.11, r * 0.58),
            (0.21, r * 0.647),
            (0.51, r * 0.923),
            (0.93, r),
            (1, r * 0.993),
        ],
        dark,
        "porcelain",
        24,
    )
    soup = 0xB05126 if bibim else 0xE4C57C
    s.cyl(x, y, z + 0.87 * r, 0.891 * r, 0.042 * r, soup, "paint")
    for j in range(10):
        a = tau * j / 10
        s.ball(
            x + 0.51 * r * cos(a),
            y + 0.51 * r * sin(a),
            z + r * 0.93,
            r * 0.15,
            r * 0.088,
            r * s.r.uniform(0.076, 0.205),
            s.r.choice((0x558245, 0x5D7936, 0xB7936C, 0xEDEADB)),
            n=7,
        )


def jug(s, x, y, z, tone):
    s.profile(
        (x, y, z),
        (x, y, z + 0.234),
        [(0, 0.042), (0.7, 0.042), (0.82, 0.021), (0.954, 0.021), (1, 0.022)],
        tone,
        "lacquer",
        14,
    )
    s.cyl(x, y, z + 0.106, 0.043, 0.083, 0xEBE0C3, "paint", 14)
    s.cyl(x, y, z + 0.232, 0.022, 0.04, tone, "satin", 14)


def table(s, x, y, casual):
    box = s.box
    finish = 0x996443 if casual else 0xB68050
    for dx in (-0.608, 0.608):
        for dy in (-0.307, 0.307):
            box(x + dx, y + dy, 0.351, 0.065, 0.065, 0.702, 0x332420, "wood", 0.01)
    box(x, y, 0.709, 1.4, 0.807, 0.085, finish, "wood", 0.015)
    box(x, y, 0.742, 1.405, 0.81, 0.012, 0x88522B, "lacquer")
    for i in (-1, 1):
        cx = x + i * 0.757
        for dx in (-0.165, 0.165):
            for dy in (-0.189, 0.189):
                box(
                    cx + dx, y + dy, 0.214, 0.043, 0.045, 0.426, 0x4E3222, "wood", 0.006
                )
        for dy in (-0.18, 0.18):
            box(cx + i * 0.172, y + dy, 0.655, 0.058, 0.047, 0.553, 0x51311D, "wood")
        box(
            cx,
            y,
            0.444,
            0.434,
            0.464,
            0.088,
            0x7E2B20 if casual else 0x585344,
            "cloth",
            0.021,
        )
        box(cx + i * 0.172, y, 0.827, 0.065, 0.402, 0.171, 0x673E24, "wood", 0.008)
        bowl(s, x + i * 0.39, y - 0.067, 0.751, 0.108, casual)
        s.cyl(x + i * 0.472, y - 0.246, 0.811, 0.038, 0.119, INOX, "steel", 18)
        s.box(
            x + i * 0.339,
            y + 0.112,
            0.774,
            0.163,
            0.149,
            0.046,
            WHITE,
            "porcelain",
            0.014,
        )
        for j in range(5):
            s.box(
                x + i * 0.365 + s.r.uniform(-0.044, 0.034),
                y + 0.112 + j * 0.008,
                0.796,
                0.04,
                0.027,
                0.031,
                0xBB4427,
            )
    box(x + 0.062, y + 0.263, 0.879, 0.137, 0.143, 0.247, 0x8A5942, "wood", 0.013)
    for i in range(10):
        a = x + 0.063 + s.r.uniform(-0.049, 0.043)
        s.rod(
            (a, y + 0.256, 0.914),
            (a + 0.1 * (i - 5) * 0.041, y + 0.29, s.r.uniform(1.084, 1.166)),
            0.0046,
            INOX,
        )
    jug(s, x - 0.226, y + 0.008, 0.751, 0x184A37)
    jug(s, x - 0.119, y + 0.023, 0.751, 0x803428)
    s.cyl(x + 0.228, y + 0.246, 0.869, 0.066, 0.239, INOX, "steel")
    s.cyl(x + 0.228, y + 0.246, 0.994, 0.069, 0.031, 0x7F3122, "satin")


def pan(s, x, y, z, r, short=False):
    h = r * (0.45 if short else 1.12)
    s.cyl(x, y, z + h * 0.5, r, h, INOX, "steel", 36)
    for side in (-1, 1):
        s.box(
            x + side * r * 1.076,
            y,
            z + h * 0.81,
            r * 0.33,
            r * 0.34,
            0.023,
            INK,
            "satin",
        )
    s.cyl(x, y, z + h, r * 1.028, 0.031, 0xE0E0D9, "steel", 36)
    s.ball(x, y, z + h + 0.011, r, r, 0.096, 0xAFAFA9, "steel", 32)
    s.cyl(x, y, z + h + 0.108, 0.057, 0.072, 0x393431, "steel", 18)


def kitchen(s, casual):
    box = s.box
    s.section = "rear"
    warm = 0x835033 if casual else 0xDCD4BF
    box(0, 5.266, 1.6, 8.43, 0.068, 3.21, 0x68665C, "paint")
    if casual:
        partition(s, 0, 5.159, 8.472, 3.184, 0x9B663B)
    else:
        for j in range(15):
            for k in range(-9, 9):
                box(
                    (k + 0.5) * 0.484,
                    5.206,
                    0.113 + j * 0.215,
                    0.48,
                    0.035,
                    0.211,
                    colour(warm, s.r.uniform(0.87, 1.04)),
                    "porcelain",
                    0.002,
                )
    credenza(s, 0, 4.862, 7.94, 0.856, 0.692, 0x737675, INOX)
    box(-2.78, 4.817, 1.268, 1.54, 0.661, 0.809, 0x303538, "steel", 0.032)
    for a in (-3.214, -2.548):
        box(a, 4.456, 1.297, 0.59, 0.056, 0.665, 0x3F6366, "lacquer", 0.021)
        for k in range(4):
            box(a, 4.424, 1.036 + k * 0.142, 0.45, 0.033, 0.019, 0xB2BAAB, "steel")
    box(-2.808, 4.8, 1.784, 1.699, 0.774, 0.234, INK, "satin", 0.018)
    s.print(
        -2.808,
        4.401,
        1.792,
        1.48,
        0.191,
        notice(
            "세척 완료   •   그릇 회수", paper="#293B3B", ink="#AEE6D0", size=(500, 71)
        ),
        "lightbox",
    )
    box(-0.071, 4.861, 0.934, 3.3, 0.616, 0.175, 0x5A5A51, "steel")
    for j in range(4):
        x = -1.204 + j * 0.752
        s.cyl(x, 4.82, 1.028, 0.298, 0.047, INK, "steel")
        pan(s, x, 4.82, 1.043, 0.294, casual and j % 2 == 0)
        s.rod((x, 4.561, 0.925), (x, 4.493, 0.925), 0.04, INK)
    box(-0.098, 4.776, 1.957, 3.452, 0.774, 0.249, INOX, "steel", 0.017)
    box(-0.098, 4.792, 2.197, 3.203, 0.689, 0.33, 0x727070, "steel", 0.012)
    for k in range(5):
        box(-0.1, 4.402, 1.868 + k * 0.047, 3.267, 0.016, 0.011, 0x394040, "steel")
    s.area((-0.08, 4.67, 1.807), (0.0, 4.786, 1.023), 3.21, 0.174, 28, 0xFFE3CA)
    for j in range(3):
        z = 0.944 + j * 0.403
        box(2.796, 4.929, z, 2.276, 0.491, 0.061, INOX, "steel")
        for i in range(7):
            x = 1.843 + i * 0.31
            if j == 2:
                jug(s, x, 4.782, z + 0.031, 0x185442 if i % 3 else 0x83452D)
            else:
                for k in range(s.r.randrange(3, 8)):
                    s.cyl(
                        x,
                        4.851,
                        z + 0.045 + k * 0.039,
                        0.124,
                        0.0435,
                        WHITE if i % 2 else INK,
                        "porcelain",
                        16,
                        0.139,
                    )
    meals = (
        (
            ("제육볶음", "11,000"),
            ("들깨 수제비", "9,000"),
            ("김치찌개", "10,000"),
            ("갈치구이", "12,000"),
            ("콩나물국", "8,000"),
        )
        if casual
        else (
            ("설렁탕", "11,000"),
            ("특설렁탕", "15,000"),
            ("도가니탕", "17,000"),
            ("꼬리곰탕", "21,000"),
            ("수육", "32,000"),
        )
    )
    for i, (dish, price) in enumerate(meals):
        x = -3.0 + i * 1.5
        box(x, 4.822, 2.68, 1.441, 0.161, 0.626, 0x493120, "wood", 0.014)
        s.print(
            x,
            4.725,
            2.685,
            1.349,
            0.549,
            notice(
                dish,
                price,
                "#39241D" if casual else "#E3C493",
                "#FFE7B2" if casual else "#361B13",
                (560, 261),
                "S",
            ),
            "sign",
        )
    for sign, name in ((1, "right"), (-1, "left")):
        s.section = name
        box(sign * 4.192, 2.65, 0.528, 0.099, 5.321, 1.076, 0x60432F, "wood")
        for j in range(8):
            box(
                sign * 4.12,
                0.346 + j * 0.662,
                0.539,
                0.063,
                0.62,
                0.92,
                0x77482F,
                "wood",
                0.005,
            )
        for j, line in enumerate(
            ("밥과 김치는 셀프", "온기패스 가능", "종이 식권 환영")
        ):
            y = 0.934 + j * 1.628
            box(sign * 4.163, y, 1.87, 0.09, 1.18, 0.639, 0x32251B, "wood", 0.017)
            s.print(
                sign * 4.11,
                y,
                1.87,
                1.124,
                0.59,
                notice(
                    line,
                    ["고맙습니다", "한 끼를 함께", "익명 식사"][j],
                    "#64402D",
                    "#FFEBD3",
                    (442, 241),
                    "S",
                ),
                "sign",
                rot=-sign * tau * 0.25,
            )


def diner(s):
    casual = s.shop == 14
    room(
        s,
        0xC9B791,
        0x866A4C if casual else 0xAE9273,
        0x7A6555 if casual else 0xAD9E87,
        casual,
    )
    kitchen(s, casual)
    s.section = "counter"
    if casual:
        for x in (-2.96, 0.38):
            table(s, x, 3.026, True)
        credenza(s, 2.784, 3.176, 2.256, 0.902, 0.636, 0x675036, 0x927451)
        kiosk(s, 2.351, 3.11, 0.902)
        plant(s, 3.34, 3.2, 0.902, 0.825, 0x875F37, 21)
        for x in (-2.96, 0.38, 2.63):
            pendant(s, x, 3.124, 2.17, 0.206, 0x6A291B)
    else:
        credenza(s, -0.312, 3.223, 5.028, 0.971, 0.792, 0x845734, 0xD8C9AC)
        for j in range(46):
            s.box(
                -2.719 + j * 0.106,
                2.805,
                0.495,
                0.04,
                0.048,
                0.787,
                0xB87D45,
                "wood",
                0.003,
            )
        kiosk(s, -1.938, 3.057, 0.971)
        for j in range(2):
            pan(s, 0.667 + j * 0.601, 3.16, 0.97, 0.197, True)
        for i in range(7):
            bowl(s, -1.244 + i * 0.221, 3.153, 0.972, 0.091)
        for x in (-2.08, -0.216, 1.571):
            pendant(s, x, 3.172, 2.292, 0.207, 0x2D3B3F)
        table(s, 3.135, 3.098, False)
        plant(s, -3.59, 3.305, 0.0, 1.392)
        s.box(-0.171, 2.757, 0.568, 1.93, 0.029, 0.422, 0x551D14, "wood")
        s.print(
            -0.171,
            2.736,
            0.568,
            1.871,
            0.38,
            notice(
                "서울 설렁탕",
                paper="#61251C",
                ink="#FFE6B8",
                size=(871, 178),
                style="S",
            ),
            "sign",
        )
    s.section = "near"
    for x in (-2.468, 2.47):
        table(s, x, 1.115, casual)
        if not casual:
            pendant(s, x, 1.19, 2.31, 0.196, 0x6C592F)
    plant(s, 3.881, 1.08, 0.0, 1.311, 0x8A6244)
    if casual:
        plant(s, -3.829, 1.108, 0.0, 1.731, 0x3B382C)
        for j in range(3):
            x = 2.182 + 0.279 * j
            s.cyl(x, 1.07, 2.799, 0.008, 0.89, INK)
            s.ball(x, 1.07, 2.18, 0.136, 0.135, 0.26, 0xDF7642, "lightbox", 24)
            for z in (1.936, 2.424):
                s.cyl(x, 1.07, z, 0.088, 0.046, INK)
            for k in range(9):
                z = 2.18 + (k - 4) * 0.037
                s.cyl(
                    x,
                    1.07,
                    z,
                    0.14 * ((1 - ((k - 4) * 0.037 / 0.26) ** 2) ** 0.5),
                    0.008,
                    0x985334,
                )
    else:
        s.box(-3.774, 1.06, 0.872, 0.512, 0.424, 1.734, 0x363734, "satin", 0.025)
        s.print(
            -3.774,
            0.842,
            1.298,
            0.444,
            0.631,
            notice("식권", "온기패스", paper="#264643", ink="#B2EBC7", size=(216, 324)),
            "lightbox",
        )
        s.box(-3.774, 0.794, 0.836, 0.35, 0.133, 0.079, 0x6B7774, "steel", 0.009)
        s.box(-3.774, 0.716, 0.835, 0.269, 0.023, 0.016, 0xDB9538, "lamp")
