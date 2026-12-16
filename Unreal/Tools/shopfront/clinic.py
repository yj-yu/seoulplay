"""Counselling, outpatient reception and the optician's workshop."""

from math import cos, sin, tau

from fixtures import credenza, kiosk, partition, pendant, plant, room
from lettering import notice
from solids import INK, INOX, OAK, WHITE, colour

JADE = 0x166F62
AQUA = 0x8CC2C3
BONE = 0xD1C7B2
NAVY = 0x203649
BRONZE = 0xBB9667


def seat(s, x, y, tone=0x36685C, w=0.563, arms=True):
    for u in (-1, 1):
        a = x + u * (w / 2 - 0.053)
        for v in (-1, 1):
            s.rod(
                (a + 0.021 * u, y + 0.26 * v, 0.027),
                (a, y + 0.158 * v, 0.403),
                0.016,
                INK,
            )
            s.cyl(a + 0.021 * u, y + 0.26 * v, 0.018, 0.023, 0.035, INK, "satin")
        s.rod((a, y + 0.134, 0.367), (a, y + 0.287, 0.802), 0.018, INK)
        if arms:
            s.rod((a, y - 0.11, 0.452), (a, y - 0.11, 0.644), 0.012, INOX)
            s.box(a, y + 0.036, 0.659, 0.054, 0.423, 0.039, 0x8C5F3D, "wood", 0.016)
    s.box(x, y, 0.441, w, 0.532, 0.124, tone, "cloth", 0.054)
    s.box(x, y + 0.242, 0.724, w, 0.103, 0.447, tone, "cloth", 0.05)
    s.box(x, y, 0.369, w * 0.862, 0.424, 0.063, INK, "steel", 0.019)


def poster(s, side, y, title, sub, paper, ink, height=0.866, width=0.648, z=1.809):
    s.section = "right" if side == 1 else "left"
    s.box(
        side * 4.17,
        y,
        z,
        0.067,
        width + 0.055,
        height + 0.062,
        0x3C3632,
        "satin",
        0.008,
    )
    s.print(
        side * 4.13,
        y,
        z,
        width,
        height,
        notice(title, sub, paper, ink, (378, 524)),
        "sign",
        rot=-side * tau * 0.25,
    )


def pharmacy(s):
    room(s, 0xBBCEC4, 0x96ADAC, 0xB1B1A1)
    box = s.box
    s.section = "rear"
    credenza(s, 0, 4.849, 8.33, 0.818, 0.771, 0x4C766C, BONE)
    colours = (0x74ACA9, 0x425E92, 0x0C7161, 0xC77E51, 0xD9AE35, 0x668D48, 0xAA4751)
    for j, heading in enumerate(
        ("건강 식품", "일반 의약품", "처방 조제", "외용제", "생활 용품")
    ):
        x = (j - 2) * 1.631
        box(x, 5.19, 1.794, 1.596, 0.093, 1.949, 0x839A92)
        box(x, 4.805, 2.701, 1.61, 0.432, 0.326, JADE, "satin", 0.016)
        s.print(
            x,
            4.579,
            2.703,
            1.53,
            0.279,
            notice(heading, paper="#094C41", ink="#D6E4CF", size=(608, 101)),
            "sign",
        )
        for k in (-1, 1):
            box(x + 0.796 * k, 4.919, 1.779, 0.04, 0.449, 1.91, BONE, "satin")
        if j == 2:
            box(x, 4.913, 1.67, 1.547, 0.31, 1.661, 0x36524E, "lacquer", 0.011)
            for m in range(6):
                box(
                    x + (m - 2.5) * 0.232,
                    4.713,
                    1.941,
                    0.217,
                    0.082,
                    0.953,
                    0xCDDCD1,
                    "satin",
                    0.013,
                )
                box(
                    x + (m - 2.5) * 0.232,
                    4.669,
                    1.941,
                    0.021,
                    0.015,
                    0.784,
                    0x385255,
                    "lacquer",
                )
                box(
                    x + (m - 2.5) * 0.232,
                    4.659,
                    1.619,
                    0.08,
                    0.013,
                    0.021,
                    0x7CC8AA,
                    "led",
                )
            box(x, 4.666, 1.184, 0.944, 0.188, 0.465, INK, "satin", 0.03)
            box(x, 4.526, 1.066, 0.922, 0.373, 0.036, INOX, "steel")
            s.print(
                x,
                4.561,
                1.325,
                0.799,
                0.129,
                notice("조제 확인  /  017", "", size=(581, 94)),
                "lightbox",
            )
            continue
        for row in range(5):
            z = 0.819 + row * 0.35
            box(x, 4.919, z, 1.56, 0.443, 0.038, 0xD7D4C3, "paint")
            for lot in range(4):
                pos = x + (lot - 1.5) * 0.38
                color = s.r.choice(colours)
                num = s.r.randint(2, 5)
                height = s.r.uniform(0.121, 0.28)
                width = 0.348 / num
                for k in range(num):
                    if s.r.random() < 0.091:
                        continue
                    cx = pos + (k - (num - 1) / 2.0) * width
                    if num >= 4 and (row + lot) % 3 == 0:
                        s.cyl(
                            cx,
                            4.85,
                            z + 0.414 * height + 0.02,
                            0.43 * width,
                            height * 0.807,
                            0x67331F,
                            "lacquer",
                            12,
                        )
                        s.cyl(
                            cx,
                            4.85,
                            z + 0.399 * height + 0.02,
                            0.445 * width,
                            height * 0.539,
                            WHITE,
                            "satin",
                            12,
                        )
                        s.cyl(
                            cx,
                            4.85,
                            z + 0.924 * height + 0.02,
                            0.442 * width,
                            height * 0.209,
                            color,
                            "paint",
                            12,
                        )
                    else:
                        box(
                            cx,
                            4.911,
                            z + 0.021 + height / 2,
                            width * 0.933,
                            0.228,
                            height,
                            WHITE,
                        )
                        box(
                            cx,
                            4.795,
                            z + 0.021 + height * 0.317,
                            width * 0.923,
                            0.006,
                            height * 0.456,
                            color,
                        )
                        box(
                            cx,
                            4.795,
                            z + 0.021 + height * 0.813,
                            width * 0.688,
                            0.006,
                            0.012,
                            colour(color, 0.55),
                        )
                box(pos, 4.69, z, 0.12, 0.023, 0.032, 0xDECE92, "paint")
    for side in (1, -1):
        for j, text in enumerate(("야간", "상담", "복약")):
            poster(
                s,
                side,
                1.22 + j * 1.193,
                text,
                ("22시까지", "마주 보고", "기록은 로컬에")[j],
                "#E2DBBF",
                "#14493B",
            )
    s.section = "counter"
    credenza(s, 0.125, 3.19, 5.141, 1.04, 0.781, 0xA49A84, 0xE1E6D6)
    box(0.125, 2.781, 0.553, 5.12, 0.069, 0.756, 0x195F56, "satin", 0.016)
    s.print(
        0.125,
        2.734,
        0.56,
        2.02,
        0.57,
        notice("미래약국", "채움 의료 협동조합", "#0B544A", "#C3EBD2"),
        "sign",
    )
    for x, word in ((-1.52, "접수"), (1.77, "수령")):
        kiosk(s, x + 0.24, 3.021, 1.041)
        box(x - 0.255, 3.07, 1.119, 0.411, 0.39, 0.147, WHITE, "paint", 0.026)
        box(x - 0.255, 3.07, 1.194, 0.309, 0.021, 0.016, INK)
        for e in (-1, 1):
            s.cyl(x + e * 0.32, 3.138, 2.917, 0.006, 0.514, INK)
        box(x, 3.138, 2.533, 0.934, 0.047, 0.342, JADE, "satin", 0.013)
        s.print(
            x,
            3.105,
            2.533,
            0.888,
            0.307,
            notice(word, paper="#063D36", ink="#CBEEDA", size=(448, 167)),
            "lightbox",
        )
    plant(s, -3.433, 3.018, 0, 1.88, WHITE)
    plant(s, 2.311, 3.236, 1.043, 0.646, 0x735E4C)
    box(3.518, 3.128, 0.964, 0.891, 0.721, 1.94, 0x7A938A, "satin", 0.05)
    for k in range(7):
        for side in (-1, 1):
            a = 3.518 + side * 0.213
            box(a, 2.76, 0.242 + k * 0.243, 0.417, 0.03, 0.235, WHITE, "paint", 0.006)
            box(a + 0.127, 2.738, 0.274 + k * 0.243, 0.051, 0.014, 0.072, JADE)
    s.section = "near"
    for i in range(3):
        seat(s, 1.714 + i * 0.61, 1.261, 0x327466, 0.562, False)
    plant(s, 3.756, 0.951, 0, 1.538, 0xD7C6AE)
    x = -3.185
    box(x, 1.103, 0.718, 0.731, 0.49, 1.436, 0xD7DFD4, "satin", 0.05)
    box(x, 1.103, 1.365, 0.69, 0.528, 0.842, 0x1E302F, "satin", 0.037)
    s.print(
        x,
        0.829,
        1.39,
        0.605,
        0.697,
        notice("처방전", "직접 접수  /  AI 접수", "#185546", "#BDE9D5", (411, 485)),
        "lightbox",
    )
    box(x, 0.818, 0.875, 0.47, 0.033, 0.052, INK, "satin", 0.01)
    # Folded translucent cross, suspended from the ceiling.
    for d in (-1, 1):
        s.cyl(-3.202 + d * 0.067, 1.049, 2.929, 0.006, 0.595, INK)
    for a, b in ((0.279, 0.816), (0.816, 0.279)):
        box(-3.202, 1.049, 2.36, a, 0.089, b, 0x21865C, "satin", 0.014)
        box(
            -3.202,
            0.994,
            2.36,
            a - 0.038,
            0.024,
            b - 0.038,
            0x369F63,
            "lightbox",
            0.011,
        )
    s.area((-3.202, 0.903, 2.361), (-3.202, 0.034, 2.241), 0.7, 0.7, 12, 0x72DBAA)


def door(s, x, label, tint=NAVY, w=1.29):
    s.box(x, 5.051, 1.295, w, 0.22, 2.59, 0x433E34, "satin", 0.019)
    s.box(x, 4.919, 1.232, w - 0.138, 0.05, 2.452, tint, "lacquer", 0.008)
    s.box(x, 4.878, 1.476, w - 0.248, 0.048, 0.94, 0x7E9696, "lacquer", 0.002)
    for i in range(9):
        s.box(x, 4.842, 1.225 + i * 0.064, w - 0.249, 0.042, 0.042, 0xBEC6BF)
    s.rod((x - w * 0.312, 4.81, 0.784), (x - w * 0.312, 4.81, 1.573), 0.022, INOX)
    for h in (0.815, 1.555):
        s.rod((x - w * 0.312, 4.81, h), (x - w * 0.312, 4.89, h), 0.015, INOX)
    s.print(
        x,
        4.861,
        2.193,
        w - 0.316,
        0.31,
        notice(label, paper="#19303B", ink="#C3E7E5", size=(426, 121)),
        "sign",
    )


def dentist(s):
    room(s, 0xC7D9D2, 0x879997, 0xBEB29F)
    box = s.box
    s.section = "rear"
    for x, label in ((-3.32, "진료실  01"), (-1.767, "진료실  02"), (3.28, "상담실")):
        door(s, x, label)
    partition(s, 0.726, 5.001, 3.074, 3.171, 0x957A5D)
    box(0.726, 4.889, 1.91, 2.89, 0.124, 1.171, 0xCFC0AB, "satin", 0.023)
    s.print(
        0.726,
        4.812,
        1.917,
        2.832,
        1.073,
        notice(
            "하늘치과",
            "치 과 의 원     ·     H A N E U L",
            "#DBD1B5",
            "#172E41",
            style="R",
        ),
        "sign",
    )
    credenza(s, 0.743, 4.587, 3.131, 0.826, 0.618, 0x9A896D, WHITE)
    for a in range(13):
        x = -0.613 + a * 0.071
        h = s.r.uniform(0.239, 0.36)
        box(
            x,
            4.594,
            0.826 + h * 0.5,
            0.067,
            0.268,
            h,
            s.r.choice((AQUA, JADE, NAVY, BONE)),
            "satin",
            0.006,
        )
        box(x, 4.453, 0.882, 0.045, 0.008, 0.068, WHITE)
    plant(s, 1.829, 4.536, 0.826, 0.89, 0x364645)
    for k in (-1, 1):
        for i, (title, sub) in enumerate(
            (
                ("교정", "진료 예약"),
                ("검진", "연 1회 확인"),
                ("의료 기록", "전송 동의 확인"),
            )
        ):
            poster(s, k, 1.14 + 1.35 * i, title, sub, "#AFC6BF", "#183D4F", 1.12, 0.887)
    s.section = "counter"
    credenza(s, 0.807, 3.139, 3.874, 1.063, 0.947, 0xBBB7A9, WHITE)
    box(0.807, 2.665, 0.529, 3.796, 0.056, 0.779, 0x355161, "satin", 0.011)
    for j in range(32):
        box(
            0.807 + (j - 15.5) * 0.117,
            2.627,
            0.529,
            0.077,
            0.027,
            0.775,
            0x4E7178,
            "satin",
            0.008,
        )
    for z in (0.149, 0.909):
        box(0.807, 2.605, z, 3.796, 0.039, 0.026, BRONZE, "brass", 0.006)
    for x in (-0.596, 0.911):
        kiosk(s, x, 3.01, 1.063, NAVY)
        box(x + 0.359, 2.918, 1.139, 0.214, 0.05, 0.152, 0x46514C)
        s.print(
            x + 0.359,
            2.881,
            1.14,
            0.209,
            0.142,
            notice("접수" if x < 0 else "수납"),
            "sign",
        )
    plant(s, 2.249, 3.085, 1.064, 0.71, WHITE)
    plant(s, 3.609, 3.409, 0, 2.091, NAVY, 56)
    # A segmented halo over the desk, three suspension cables.
    for t in range(3):
        a = t * tau / 3
        s.cyl(
            0.799 + cos(a) * 1.408,
            3.006 + sin(a) * 0.451,
            2.907,
            0.006,
            0.557,
            INOX,
            "steel",
        )
    for i in range(36):
        p = i * tau / 36
        q = (i + 1) * tau / 36
        for z, c, m, r in (
            (2.613, 0xCEC7B7, "steel", 0.052),
            (2.564, 0xFFF2DB, "lamp", 0.035),
        ):
            s.rod(
                (0.799 + cos(p) * 1.408, 3.006 + sin(p) * 0.451, z),
                (0.799 + cos(q) * 1.408, 3.006 + sin(q) * 0.451, z),
                r,
                c,
                m,
            )
    s.area((0.79, 3.0, 2.524), (0.79, 2.824, 0.0), 1.747, 0.45, 27, 0xDAFEFF)
    box(-3.475, 3.232, 0.87, 0.492, 0.452, 1.74, WHITE, "satin", 0.041)
    box(-3.475, 3.005, 1.097, 0.409, 0.012, 0.498, INK, "lacquer", 0.006)
    for d in (-1, 1):
        box(
            -3.475 + d * 0.074,
            2.97,
            1.31,
            0.03,
            0.075,
            0.076,
            0xA64230 if d < 0 else NAVY,
        )
    s.print(
        -3.475, 2.971, 1.536, 0.364, 0.107, notice("마시는 물", size=(399, 100)), "sign"
    )
    seat(s, -2.746, 3.132, 0x666C5D)
    seat(s, -2.115, 3.132, 0x666C5D)
    s.section = "near"
    for i in range(4):
        seat(s, -3.667 + i * 0.635, 1.189, 0x475C64, 0.586, True)
    seat(s, 2.361, 1.062, 0x907D66, 0.679)
    seat(s, 3.108, 1.062, 0x907D66, 0.679)
    s.cyl(1.415, 1.207, 0.064, 0.207, 0.092, NAVY, "satin")
    s.cyl(1.415, 1.207, 0.334, 0.053, 0.563, 0x996632, "brass")
    s.cyl(1.415, 1.207, 0.616, 0.397, 0.072, WHITE, "satin", 48)
    for j in range(4):
        box(
            1.316,
            1.177,
            0.665 + j * 0.021,
            0.206,
            0.285,
            0.021,
            s.r.choice((JADE, NAVY, OAK, INK)),
            "paint",
            0.005,
            0.129 * j,
        )
    plant(s, 1.602, 1.28, 0.654, 0.487, 0x825E43)
    plant(s, 3.814, 1.274, 0, 1.609, WHITE)


def spectacles(s, x, y, z, color, style, scale=1.0):
    # Superellipses give a mix of panto, pilot and rectangular silhouettes.
    p = (0.98, 0.71, 0.54, 0.85)[style % 4]
    radius = 0.0039 * scale
    glass = style % 6 in (2, 5)
    for u in (-1, 1):
        contour = []
        for k in range(20):
            a = k * tau / 20
            v = sin(a)
            f = cos(a)
            dx = 0.032 * scale * (1 if f > 0 else -1) * abs(f) ** p
            dz = 0.024 * scale * (1 if v > 0 else -1) * abs(v) ** p
            contour.append(
                (
                    x + scale * u * 0.039 + dx,
                    y + u * dx * 0.057,
                    z + dz * (1.0 + u * f * 0.18),
                )
            )
        if glass:
            s.batch("disc").add(contour, [tuple(range(20))], 0x2D3533)
        for i, a in enumerate(contour):
            s.rod(
                a,
                contour[(i + 1) % len(contour)],
                radius,
                color,
                "brass" if color == BRONZE else "satin",
                6,
            )
        s.rod(
            (x + 0.07 * u * scale, y, z + 0.009 * scale),
            (x + 0.065 * u * scale, y + 0.135 * scale, z - 0.003 * scale),
            radius,
            color,
            "satin",
            6,
        )
    s.rod(
        (x - 0.01 * scale, y, z + 0.01 * scale),
        (x + 0.01 * scale, y, z + 0.01 * scale),
        radius,
        color,
        "steel",
        6,
    )


def optical(s):
    room(s, 0x806B52, 0x997957, 0x928570, night=True)
    s.section = "rear"
    box = s.box
    palette = (INK, 0x421D0D, NAVY, BRONZE, 0x744435)
    credenza(s, 0, 4.789, 8.342, 0.863, 0.796, 0x694932, BONE)
    for bay, x in enumerate((-3.034, -0.998, 1.034, 3.063)):
        box(x, 5.171, 1.93, 1.988, 0.202, 2.134, INK, "wood")
        box(x, 5.042, 1.883, 1.871, 0.095, 1.966, 0xC5A981, "satin")
        box(x, 4.839, 2.832, 2.004, 0.487, 0.237, 0x493525, "wood", 0.022)
        s.print(
            x,
            4.578,
            2.824,
            1.792,
            0.206,
            notice(
                (
                    "T I T A N I U M",
                    "A C E T A T E",
                    "S U N   /   U V",
                    "A R   L E N S",
                )[bay],
                paper="#251E18",
                ink="#BA9A6D",
                size=(732, 106),
            ),
            "lightbox",
        )
        for j in range(6):
            z = 0.962 + j * 0.293
            box(x, 4.802, z, 1.846, 0.343, 0.031, 0x6D5236, "wood", 0.004)
            box(x, 4.654, z - 0.019, 1.641, 0.029, 0.01, 0xF4D59E, "led")
            for i in range(6):
                cx = x + (i - 2.5) * 0.299
                n = i + bay * 13 + j
                box(cx, 4.804, z + 0.063, 0.049, 0.108, 0.104, 0xAA8F6D, "satin")
                spectacles(s, cx, 4.689, z + 0.139, palette[n % 5], n, 1.169)
        s.area((x, 4.676, 2.669), (x, 5.021, 1.241), 1.59, 0.153, 13, 0xFFD8AB)
    for t in (-1, 1):
        poster(s, t, 1.062, "빛", "시력과 초점", "#162B31", "#E8CDA0", 1.27, 0.872)
        poster(s, t, 2.519, "가벼움", "티타늄", "#BFA782", "#2C2118", 1.27, 0.872)
        poster(
            s,
            t,
            3.957,
            "시선",
            "시선 정보는 어디에?",
            "#422C23",
            "#EDDDC5",
            1.27,
            0.872,
        )
    s.section = "counter"
    credenza(s, -0.802, 3.22, 5.449, 0.967, 0.839, 0x422F20, 0xB99268)
    box(-0.804, 2.794, 0.511, 2.349, 0.035, 0.543, 0x171E20, "satin", 0.027)
    s.print(
        -0.804,
        2.765,
        0.511,
        2.249,
        0.477,
        notice("한 빛   안 경", paper="#13202A", ink="#DBC191", size=(743, 153)),
        "sign",
    )
    kiosk(s, -2.979, 3.18, 0.967)
    for x in (-1.774, -0.842, 0.093):
        pendant(s, x, 3.122, 2.278, 0.25, 0x886539)
        box(x, 3.078, 0.986, 0.599, 0.406, 0.038, BONE, "cloth", 0.008)
        for i in range(3):
            spectacles(
                s, x + (i - 1) * 0.187, 2.985, 1.04, palette[s.r.randrange(5)], i
            )
    seat(s, 2.428, 3.021, 0x603A25, 0.622)
    plant(s, 3.476, 3.071, 0, 2.108, 0x958955, 51)
    # Forehead rest and the moving objective of a tabletop refractometer.
    box(1.16, 3.133, 1.047, 0.689, 0.381, 0.159, WHITE, "satin", 0.042)
    box(1.344, 3.206, 1.384, 0.224, 0.29, 0.534, 0x978D7F, "satin", 0.034)
    box(1.238, 3.105, 1.607, 0.366, 0.382, 0.307, WHITE, "satin", 0.061)
    for rad, y, c in (
        (0.101, 2.902, INK),
        (0.08, 2.872, INOX),
        (0.065, 2.841, 0x123635),
    ):
        s.rod((1.199, y, 1.602), (1.199, y + 0.067, 1.602), rad, c, "lacquer", 24)
    for v in (-1, 1):
        s.cyl(1.201 + v * 0.155, 2.822, 1.423, 0.012, 0.679, INOX, "steel")
    for z in (1.342, 1.788):
        box(1.201, 2.818, z, 0.364, 0.063, 0.059, WHITE, "satin", 0.021)
    s.section = "near"
    for v in (-1, 1):
        x = 2.593 * v
        credenza(s, x, 1.148, 2.845, 0.66, 0.789, 0x6C4732, 0xCAB78F)
        for i in range(7):
            cx = x + (i - 3) * 0.375
            h = 0.158 + 0.433 * (i / 6 if v > 0 else 1.0 - i / 6)
            s.cyl(
                cx,
                1.116,
                0.661 + h / 2,
                0.12,
                h,
                0xADA28B if i % 2 else 0x2C3534,
                "satin",
                32,
            )
            s.cyl(cx, 1.116, 0.688 + h, 0.136, 0.021, BRONZE, "brass", 32)
            s.cyl(cx, 1.116, 0.76 + h, 0.009, 0.146, BRONZE, "brass")
            spectacles(
                s,
                cx,
                1.064,
                0.864 + h,
                palette[(i + 1) % 5],
                i if v > 0 else i % 2 * 3 + 2,
                1.48,
            )
        for a in (-1, 1):
            s.cyl(x + a * 0.645, 1.118, 2.88, 0.006, 0.718, INK)
        box(x, 1.118, 2.312, 1.804, 0.077, 0.589, NAVY, "satin", 0.014)
        s.print(
            x,
            1.066,
            2.311,
            1.731,
            0.517,
            notice(
                "초경량 티타늄" if v < 0 else "빛 조절 렌즈",
                "한빛  /  SEOUL   2035",
                "#14222A",
                "#D9B888",
                (712, 206),
                "S",
            ),
            "sign",
        )
