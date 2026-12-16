"""Overtime. A clock repairer's atelier and the neighbourhood singing rooms."""

from math import cos, sin, tau

from clinic import poster, seat
from fixtures import credenza, kiosk, partition, pendant, plant, room
from lettering import face, notice
from PIL import Image, ImageDraw
from solids import INK, INOX, OAK, WHITE, colour

COPPER = 0xB77739
BRASS = 0xBF9C6B
WINE = 0x733535
FRAME = 0x583321


def clockface(k):
    def print_dial():
        ivory = k % 2 == 0
        ground = "#F8E8BE" if ivory else "#24231F"
        pigment = "#28231C" if ivory else "#FCDDA1"
        image = Image.new("RGB", (480, 480), ground)
        d = ImageDraw.Draw(image)
        d.ellipse((5, 5, 474, 474), outline=pigment, width=6)
        for i in range(60):
            a = tau * i / 60
            x, y = sin(a), -cos(a)
            h = 204 if i % 5 == 0 else 216
            d.line(
                (240 + x * h, 240 + y * h, 240 + x * 225, 240 + y * 225),
                fill=pigment,
                width=5 if i % 5 == 0 else 2,
            )
            if i % 5 == 0 and k % 3 != 2:
                d.text(
                    (240 + x * 169, 238 + y * 169),
                    str(i // 5 or 12),
                    fill=pigment,
                    anchor="mm",
                    font=face(39, "S"),
                )
        d.text((240, 325), "시간의 방", fill=pigment, font=face(21, "S"), anchor="mm")
        for a, r, w, c in (
            ((10 + k) * tau / 12 + 0.121, 110, 16, pigment),
            (0.15 + 0.147 * k, 192, 10, pigment),
            (1.926 + 0.512 * k, 174, 5, "#A84932"),
        ):
            x, y = sin(a), -cos(a)
            d.line(
                (240 - x * 18, 240 + y * 18, 240 + x * r, 240 - y * r), fill=c, width=w
            )
        d.ellipse((229, 229, 251, 251), fill=pigment)
        return image

    return print_dial


def timepiece(s, x, y, z, r, dial, c=COPPER, turn=0.0):
    # Print on an actual circular face using radial UVs, leaving the
    # turned case visible between the enamel and its catchlight.
    u, v = cos(turn), sin(turn)

    def p(depth, dx=0.0, dz=0.0):
        return x + depth * v + dx * u, y - depth * u + dx * v, z + dz

    s.profile(
        p(0.0),
        p(0.15),
        [(0.0, r * 0.94), (0.14, r), (0.81, r), (0.93, r * 0.986), (1.0, r * 0.886)],
        c,
        "brass",
        48,
    )
    size = r * 0.894
    s.rod(p(0.145), p(0.152), r * 0.94, 0x31261E, "satin", 48)
    geom = s.batch("sign:" + s.graphic(dial))
    edge = [(cos(tau * i / 48), sin(tau * i / 48)) for i in range(48)]
    points = [p(0.156, a * size, b * size) for a, b in edge]
    geom.add(
        points,
        [tuple(range(48))],
        WHITE,
        [(0.5 + 0.5 * a, 0.5 + 0.5 * b) for a, b in edge],
    )


def cogs(s, x, y, z, r, c, teeth=19):
    s.rod((x, y, z), (x, y + 0.046, z), r, c, "brass", 48)
    s.rod((x, y - 0.018, z), (x, y, z), 0.842 * r, 0x312215, "wood", 36)
    for j in range(teeth):
        a = tau * j / teeth
        u, v = cos(a), sin(a)
        s.rod(
            (x + r * 0.966 * u, y + 0.013, z + r * 0.966 * v),
            (x + r * 1.121 * u, y + 0.013, z + r * 1.121 * v),
            r * 0.078,
            c,
            "brass",
            6,
        )
    for j in range(6):
        a = tau * j / 6
        s.rod(
            (x, y - 0.026, z),
            (x + r * 0.938 * cos(a), y - 0.026, z + r * 0.938 * sin(a)),
            r * 0.036,
            c,
            "brass",
            8,
        )
    s.rod((x, y - 0.039, z), (x, y, z), r * 0.126, BRASS, "brass", 18)


def workshop(s):
    room(s, 0x60422C, 0x65462B, 0x806144, True)
    box = s.box
    dials = [clockface(k) for k in range(9)]
    s.section = "rear"
    partition(s, 0, 5.187, 8.426, 3.16, 0x71472B)
    credenza(s, 0, 4.774, 8.239, 0.839, 0.661, FRAME, 0x926636)
    for bay in (-1, 1):
        for i in range(4):
            x = bay * (1.508 + i * 0.726)
            for j in range(2):
                timepiece(
                    s,
                    x,
                    5.069,
                    1.375 + j * 0.89,
                    0.287 + 0.052 * ((i + j) % 2),
                    dials[(i * 2 + j + bay) % 9],
                    (INK, BRASS, 0x895526)[(j + i) % 3],
                )
        box(bay * 2.682, 4.976, 2.834, 3.014, 0.246, 0.279, 0x332419, "wood", 0.022)
        label = "태엽과 톱니" if bay < 0 else "기계식 시계"
        s.print(
            bay * 2.682,
            4.842,
            2.836,
            2.071,
            0.223,
            notice(label, paper="#231915", ink="#E1AB63", size=(873, 104), style="S"),
            "lightbox",
        )
    box(0, 4.953, 1.874, 1.768, 0.281, 2.111, 0x2F1E16, "wood", 0.054)
    timepiece(s, 0, 4.713, 2.103, 0.695, dials[0], BRASS)
    for i in range(3):
        cogs(
            s,
            (i - 1) * 0.463,
            4.612,
            1.179,
            0.219 if i % 2 else 0.152,
            COPPER if i == 1 else BRASS,
        )
    for u in (-1, 1):
        s.section = "left" if u < 0 else "right"
        for j in range(3):
            timepiece(
                s,
                4.18 * u,
                0.922 + 1.453 * j,
                1.939,
                0.482,
                dials[(3 + j + u) % 9],
                BRASS,
                -u * tau * 0.25,
            )
    s.section = "counter"
    credenza(s, 0, 3.18, 5.281, 1.012, 0.863, FRAME, OAK)
    for i in range(16):
        x = (i - 7.5) * 0.316
        box(
            x,
            2.737,
            0.526,
            0.295,
            0.034,
            0.747,
            colour(FRAME, s.r.uniform(0.88, 1.156)),
            "wood",
            0.014,
        )
        box(x, 2.711, 0.811, 0.086, 0.011, 0.026, BRASS, "brass")
    box(0, 2.681, 0.552, 2.101, 0.043, 0.496, 0x302516, "satin", 0.013)
    s.print(
        0,
        2.651,
        0.552,
        1.982,
        0.438,
        notice(
            "시 간 의   방",
            "을지로  /  수리와 복원",
            "#36241D",
            "#ECC587",
            (761, 181),
            "S",
        ),
        "sign",
    )
    kiosk(s, -2.09, 3.119, 1.012)
    for j in range(5):
        a = (j - 2) * 0.641
        box(a, 3.203, 1.052, 0.524, 0.411, 0.078, 0x443321, "wood", 0.011)
        timepiece(s, a, 3.146, 1.284, 0.178, dials[(7 + j) % 9], COPPER)
    plant(s, 2.207, 3.131, 1.012, 0.734, 0x805F38)
    for x in (-1.267, 0.0, 1.267):
        pendant(s, x, 3.048, 2.272, 0.203, 0x99531C)
    for v in (-1, 1):
        x = 3.455 * v
        # A pair of longcase clocks. Mirrored pendulums sit behind turned columns.
        for z, h, w in (
            (0.182, 0.362, 1.011),
            (1.299, 1.996, 0.868),
            (2.724, 0.134, 1.017),
            (2.827, 0.072, 0.906),
        ):
            box(x, 3.161, z, w, 0.563, h, 0x6B3B1D, "wood", 0.022)
        box(x, 2.871, 1.229, 0.644, 0.071, 1.659, 0x281D16, "satin", 0.011)
        for side in (-1, 1):
            a = x + side * 0.369
            s.profile(
                (a, 2.841, 0.308),
                (a, 2.841, 2.68),
                [
                    (0, 0.069),
                    (0.076, 0.069),
                    (0.119, 0.042),
                    (0.871, 0.042),
                    (0.932, 0.072),
                    (1, 0.072),
                ],
                BRASS,
                "brass",
            )
            s.cyl(x + 0.211 * side, 2.813, 1.423, 0.008, 1.063, BRASS, "brass")
            s.cyl(x + 0.211 * side, 2.813, 1.038, 0.063, 0.416, COPPER, "brass")
        s.cyl(x, 2.791, 1.243, 0.021, 1.476, BRASS, "brass")
        s.rod((x, 2.721, 0.738), (x, 2.809, 0.738), 0.216, BRASS, "brass", 36)
        box(x, 3.002, 2.271, 0.793, 0.289, 0.792, FRAME, "wood", 0.011)
        timepiece(s, x, 2.847, 2.279, 0.363, dials[2 + v], BRASS)
    s.section = "near"
    for sign in (-1, 1):
        x = sign * 2.536
        credenza(s, x, 1.154, 2.261, 0.791, 0.689, 0x4F2D1F, 0x835330)
        for j in range(6):
            cx = x + (j - 2.5) * 0.335
            h = 0.33 - 0.062 * abs(j - 2.5)
            box(cx, 1.142, 0.79 + h / 2, 0.241, 0.291, h, 0x32221B, "cloth", 0.014)
            timepiece(s, cx, 1.173, 0.933 + h, 0.129, dials[(j + sign) % 9], BRASS)
        for i in range(3):
            a = x + 0.668 * (i - 1)
            z = 2.197 + 0.18 * sin(i + sign)
            s.cyl(a, 1.113, (3.184 + z) / 2, 0.004, 3.189 - z, INK)
            timepiece(
                s,
                a,
                1.116,
                z,
                0.277,
                dials[(i * 3 + sign) % 9],
                COPPER if i == 1 else INK,
            )


def machine(s, x, y):
    box = s.box
    box(x, y, 0.103, 1.224, 0.698, 0.206, INK, "satin", 0.022)
    box(x, y, 0.643, 1.062, 0.617, 1.064, 0x2E2035, "satin", 0.017)
    for v in (-1, 1):
        box(
            x + v * 0.563,
            y - 0.004,
            0.661,
            0.098,
            0.681,
            1.096,
            0x9E7248,
            "brass",
            0.014,
        )
    for k, (z, c) in enumerate(
        ((0.451, 0xDA6935), (0.749, 0x3A8889), (0.955, 0xBD7556))
    ):
        box(x, y - 0.325, z, 1.045, 0.147, 0.218, INK, "satin", 0.016)
        for sign in (-1, 1):
            a = x + 0.433 * sign
            s.rod((a, y - 0.418, z), (a, y - 0.388, z), 0.079, INOX, "steel", 16)
            s.rod((a, y - 0.438, z), (a, y - 0.414, z), 0.056, INK, "satin", 16)
        for j in range(13):
            h = s.r.uniform(0.03, 0.114)
            box(
                x + (j - 6) * 0.047,
                y - 0.409,
                z - 0.059 + h * 0.5,
                0.024,
                0.016,
                h,
                c,
                "led",
            )
    box(x, y, 1.328, 0.119, 0.123, 0.731, INK, "steel", 0.018)
    box(x, y - 0.061, 1.805, 1.657, 0.124, 0.976, INK, "satin", 0.037)
    s.print(
        x,
        y - 0.139,
        1.811,
        1.564,
        0.872,
        notice(
            "한 곡 더",
            "03     :     51     /     남은 시간",
            "#331E38",
            "#DF9961",
            (717, 397),
        ),
        "lightbox",
    )
    for u in (-1, 1):
        a = x + 0.444 * u
        s.rod(
            (a, y - 0.136, 1.021),
            (a + 0.118 * u, y - 0.286, 1.376),
            0.042,
            INK,
            "satin",
            12,
            0.063,
        )
        s.ball(a + 0.132 * u, y - 0.301, 1.418, 0.084, 0.087, 0.091, INOX, "steel", 16)


def karaoke(s):
    room(s, 0x5D3245, 0x462735, 0x4C3630, True)
    box = s.box
    s.section = "rear"
    # A baffle wall with five different occupied / free status plates.
    for k in range(51):
        box(
            (k - 25) * 0.164,
            5.181,
            1.59,
            0.134,
            0.18,
            3.18,
            0x592E34 if k % 2 else 0x502330,
            "cloth",
            0.028,
        )
    for i, x in enumerate((-3.207, -1.61, 0, 1.61, 3.207)):
        c = 0x2F504F if i in (0, 3) else 0x613344
        box(x, 4.983, 1.249, 1.318, 0.246, 2.527, 0x231921, "satin", 0.019)
        box(x, 4.837, 1.196, 1.135, 0.048, 2.384, c, "lacquer", 0.022)
        for z in (0.426, 0.759, 1.928, 2.253):
            box(x, 4.804, z, 1.046, 0.027, 0.026, BRASS, "brass", 0.006)
        box(x, 4.76, 1.366, 0.583, 0.083, 0.922, 0x1C131A, "satin", 0.071)
        box(x, 4.704, 1.366, 0.518, 0.043, 0.834, 0x44363C, "lacquer", 0.066)
        box(x - 0.434, 4.781, 1.198, 0.049, 0.12, 0.619, COPPER, "brass", 0.018)
        for j in range(6):
            box(x, 4.677, 1.164 + j * 0.065, 0.462, 0.013, 0.023, 0x8D736E, "satin")
        box(x, 4.967, 2.789, 0.958, 0.183, 0.394, INK, "satin", 0.022)
        s.print(
            x,
            4.862,
            2.789,
            0.922,
            0.36,
            notice(
                f"0{i + 1}  {'비어 있음' if i in (0, 3) else '이용 중'}",
                paper="#0D3030" if i in (0, 3) else "#441D27",
                ink="#B3DAAE" if i in (0, 3) else "#EBA583",
                size=(477, 191),
            ),
            "lightbox",
        )
        s.area(
            (x, 4.148, 2.7),
            (x, 4.811, 1.481),
            1.0,
            0.147,
            28,
            0xD37451 if i % 2 else 0xB46A69,
        )
    for side in (-1, 1):
        for j in range(3):
            poster(
                s,
                side,
                1.161 + 1.441 * j,
                ("발라드", "인디", "트로트")[j],
                "금 주 의   신 곡",
                "#44202A",
                "#E5A476",
                1.011,
                0.824,
            )
    s.section = "counter"
    machine(s, -2.698, 3.088)
    credenza(s, 1.719, 3.101, 3.916, 1.041, 0.887, 0x492732, 0xA4724F)
    for k in range(5):
        box(
            1.719,
            2.621,
            0.275 + k * 0.128,
            3.844,
            0.077,
            0.092,
            0x633340,
            "cloth",
            0.026,
        )
    box(1.719, 2.543, 0.552, 1.957, 0.161, 0.528, 0x201820, "satin", 0.021)
    s.print(
        1.719,
        2.449,
        0.551,
        1.837,
        0.439,
        notice("사 운 드   룸", "녹음은 본인만", "#371B2C", "#DD9F72", (712, 168)),
        "lightbox",
    )
    kiosk(s, 1.286, 3.038, 1.041)
    for j in range(5):
        x = 2.292 + 0.224 * j
        box(x, 3.098, 1.166, 0.195, 0.271, 0.266, INK, "satin", 0.017)
        s.cyl(x, 3.088, 1.516, 0.051, 0.436, INK, "satin", 16)
        s.ball(x, 3.088, 1.745, 0.083, 0.079, 0.106, INOX, "steel", 12)
        s.cyl(x, 3.088, 1.653, 0.064, 0.037, WINE if j % 2 else 0x358877, "satin", 16)
    plant(s, 0.327, 3.114, 1.042, 0.873)
    for x in (0.618, 1.713, 2.853):
        s.cyl(x, 3.112, 2.831, 0.007, 0.664, INK)
        s.ball(x, 3.112, 2.437, 0.191, 0.191, 0.191, 0xE5AB78, "lightbox", 24)
        s.area((x, 3.11, 2.221), (x, 3.003, 1.018), 0.341, 0.285, 14, 0xFEB26E)
    s.section = "near"
    for v in (-1, 1):
        x = 2.631 * v
        for j in range(3):
            a = x + 0.618 * (j - 1)
            seat(s, a, 1.173, 0x672532, 0.628, False)
        for u in (-1, 1):
            a = x + u * 1.153
            box(a, 1.179, 0.642, 0.393, 0.576, 1.282, INK, "satin", 0.026)
            for z, r in ((0.31, 0.168), (0.672, 0.154), (0.978, 0.124)):
                for k, c in enumerate((0x9A6240, 0x202028, 0x393133)):
                    s.rod(
                        (a, 0.896 - 0.025 * k, z),
                        (a, 0.878 - 0.026 * k, z),
                        r * (1.0 - 0.298 * k),
                        c,
                        "satin",
                        24,
                    )
        for d in (-1, 1):
            s.cyl(x + d * 0.576, 1.163, 2.897, 0.006, 0.597, INK)
        box(x, 1.163, 2.339, 1.897, 0.074, 0.613, 0x201621, "satin", 0.031)
        s.print(
            x,
            1.117,
            2.338,
            1.804,
            0.519,
            notice(
                "시간제" if v < 0 else "한 곡 500원",
                "혼자서도 편하게" if v < 0 else "입장은 자유",
                "#351C2C",
                "#D7A778",
                (678, 198),
            ),
            "lightbox",
        )
