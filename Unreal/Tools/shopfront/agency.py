"""The portrait studio, neighbourhood realty office and travel desk."""

from math import cos, sin, tau
from pathlib import Path
from random import Random

from clinic import seat
from fixtures import credenza, kiosk, partition, pendant, plant, room
from lettering import face, notice
from PIL import Image, ImageDraw
from press import pens, pile
from solids import INK, INOX, OAK, WHITE, colour

CREAM = 0xD9CBAF
BLUE = 0x204264
BRASS = 0xB79057


def picture(s, x, y, z, w, h, image, side=0, border=0x423727):
    a = 0.0 if not side else -side * tau * 0.25
    s.box(x, y, z, w + 0.062, 0.061, h + 0.062, border, "wood", 0.006, a)
    s.box(
        x - side * 0.033, y - 0.033 * (not side), z, w, 0.009, h, CREAM, "paint", 0.0, a
    )
    s.print(
        x - side * 0.041,
        y - 0.041 * (not side),
        z,
        w * 0.95,
        h - 0.05 * w,
        image,
        "print",
        rot=a,
    )


def stand(s, x, y, h):
    for i in range(3):
        a = tau * (i + 0.75) / 3
        q = (x + 0.394 * cos(a), y + 0.394 * sin(a), 0.023)
        s.rod((x, y, h * 0.45), q, 0.017, INK)
        s.ball(*q, 0.031, 0.031, 0.019, INK)
        s.rod(
            (x, y, 0.153),
            (x + 0.208 * cos(a), y + 0.208 * sin(a), 0.277 * h),
            0.009,
            INK,
        )
    s.cyl(x, y, (h + 0.12) / 2, 0.02, h - 0.12, INOX, "steel")
    for t in (0.297, 0.419, 0.745):
        s.cyl(x, y, h * t, 0.032, 0.051, INK, "satin")


def softbox(s, x, y, h, u):
    stand(s, x, y, h)
    # Eight-sided shallow folding diffusion box with ribs and a rear strobe.
    p = (x, y, h)
    q = (x + 0.291 * u, y - 0.362, h - 0.137)
    s.profile(p, q, [(0, 0.164), (0.831, 0.656), (1, 0.659)], INK, "cloth", 8)
    s.rod(q, (q[0] + 0.014 * u, q[1] - 0.016, q[2] - 0.007), 0.592, 0xF1DBBC, "sign", 8)
    s.cyl(x, y, h, 0.161, 0.166, INK, "steel", 24)
    s.area(
        (q[0] + u * 0.169, q[1] - 0.236, h - 0.231),
        (u * 0.595, y - 1.804, 1.19),
        0.94,
        0.826,
        36,
        0xFFE9D8,
    )


def camera(s, x, y, z, scale=1.0):
    def p(dx, dy, dz):
        return x + scale * dx, y + scale * dy, z + scale * dz

    s.box(x, y, z, 0.222 * scale, 0.104 * scale, 0.146 * scale, INK, "satin", 0.016)
    s.box(
        *p(0, 0, 0.084),
        0.083 * scale,
        0.081 * scale,
        0.055 * scale,
        0x544537,
        "steel",
        0.008,
    )
    s.cyl(*p(0.075, 0, 0.084), 0.023 * scale, 0.031 * scale, INOX, "steel")
    for k, (r, c) in enumerate(
        (
            (0.071, INOX),
            (0.069, INK),
            (0.059, 0x393434),
            (0.076, INK),
            (0.061, 0x283C46),
            (0.042, 0x071720),
        )
    ):
        s.rod(
            p(0, -0.051 - 0.033 * k, 0),
            p(0, -0.079 - 0.033 * k, 0),
            r * scale,
            c,
            "lacquer",
            32,
        )


def studio(s):
    room(s, 0x655647, 0x716153, 0x745846, True)
    box = s.box
    proofs = Image.open(Path(__file__).with_name("proofs.jpg")).convert("RGB")
    frames = [
        lambda k=k: proofs.crop((224 * k, 0, 224 * (k + 1), 288)) for k in range(6)
    ]
    s.section = "rear"
    partition(s, 1.923, 5.118, 4.37, 3.167, 0x6D482F)
    for k in range(3):
        picture(
            s, 0.664 + k * 1.274, 4.954, 1.839, 1.071, 1.365, frames[k], border=0x211A18
        )
    s.print(
        1.96,
        5.016,
        2.829,
        2.361,
        0.397,
        notice(
            "서 울 의   얼 굴",
            "",
            paper="#2A2119",
            ink="#ECD7A7",
            size=(811, 157),
            style="S",
        ),
        "sign",
    )
    credenza(s, 1.934, 4.682, 4.361, 0.846, 0.657, 0x513326, 0x936341)
    for j in range(7):
        x = 0.218 + j * 0.528
        if j in (0, 3, 4, 6):
            camera(s, x, 4.677, 0.974, 1.47)
        else:
            for v in (-1, 1):
                s.cyl(
                    x + 0.084 * v,
                    4.601,
                    0.978,
                    0.068,
                    0.26 if v < 0 else 0.186,
                    INK,
                    "satin",
                )
    # The hanging paper rolls stop just behind the posing stool.
    for i, c in enumerate((0x9D8070, 0x43566E, 0xD5CCC1)):
        s.rod(
            (-4.019, 4.845, 3.044 - i * 0.207),
            (-0.567, 4.845, 3.044 - i * 0.207),
            0.093,
            c,
            "paint",
            32,
        )
    for x in (-4.026, -0.559):
        box(x, 4.873, 2.851, 0.043, 0.31, 0.627, INK, "steel", 0.012)
    box(-2.291, 4.932, 1.323, 3.289, 0.026, 2.678, 0xC5B7A8, "cloth")
    s.cyl(-2.269, 4.516, 0.29, 0.055, 0.581, INK, "steel")
    s.cyl(-2.269, 4.516, 0.067, 0.225, 0.098, INOX, "steel")
    s.cyl(-2.269, 4.516, 0.628, 0.248, 0.096, 0x654333, "cloth")
    for side in (-1, 1):
        s.section = "left" if side < 0 else "right"
        for j in range(3):
            picture(
                s,
                side * 4.174,
                0.917 + j * 1.377,
                1.744,
                1.024,
                1.319,
                frames[j + (3 if side > 0 else 0)],
                side,
            )
    s.section = "counter"
    softbox(s, -3.613, 3.371, 1.911, 1)
    softbox(s, -0.914, 3.051, 2.173, -1)
    stand(s, -2.111, 2.764, 1.292)
    camera(s, -2.111, 2.764, 1.419, 1.614)
    credenza(s, 2.106, 3.201, 3.656, 0.932, 0.827, 0x73412B, 0x996141)
    box(1.018, 3.162, 1.246, 0.067, 0.092, 0.513, INK, "steel")
    box(1.018, 3.107, 1.439, 1.062, 0.087, 0.689, INK, "satin", 0.019)
    for i, k in enumerate((3, 0, 5)):
        s.print(0.682 + i * 0.336, 3.059, 1.439, 0.322, 0.42, frames[k], "lightbox")
    s.print(
        1.863,
        2.775,
        0.484,
        1.926,
        0.526,
        notice(
            "오 후 사 진 관",
            "초상 사진   ·   필름 현상",
            "#1C2A2A",
            "#FDE6B2",
            (724, 224),
            "S",
        ),
        "sign",
    )
    kiosk(s, 2.388, 3.075, 0.932)
    plant(s, 3.491, 3.142, 0.932, 1.039)
    box(3.056, 3.093, 1.088, 0.556, 0.452, 0.309, WHITE, "satin", 0.028)
    box(3.056, 2.862, 1.089, 0.427, 0.024, 0.086, INK, "satin")
    pendant(s, 2.443, 3.033, 2.306, 0.253, 0x563D2B)
    s.section = "near"
    plant(s, -3.746, 1.127, 0.0, 1.557, 0xAC8868)
    for j, k in enumerate((4, 3, 5)):
        x = 1.683 + j * 0.909
        for v in (-1, 1):
            s.cyl(x + 0.223 * v, 1.126, 2.629, 0.005, 1.178, INK)
        picture(s, x, 1.127, 1.546, 0.797, 1.021, frames[k], border=0x513620)
        s.area((x, 0.673, 2.612), (x, 1.09, 1.447), 0.486, 0.173, 7, 0xFFE7C4)
    credenza(s, 2.592, 1.173, 2.89, 0.612, 0.513, 0x413021, OAK)
    for j in range(6):
        x = 1.48 + j * 0.436
        if j % 2:
            camera(s, x, 1.174, 0.736, 1.387)
        else:
            for v in (-1, 1):
                s.cyl(x + 0.079 * v, 1.067, 0.712, 0.063, 0.189, INK, "lacquer")
    box(-2.284, 1.106, 0.848, 1.165, 0.362, 1.661, 0x3E281A, "wood", 0.022)
    s.print(
        -2.284,
        0.913,
        0.847,
        1.054,
        1.547,
        notice("보정 전", "원본도 드립니다", "#1B2D39", "#E6C490", (514, 761), "S"),
        "sign",
    )


def trip(index):
    def print_ad():
        rnd = Random(index + 1)
        title = ("제주", "강릉", "부산", "여수", "서울", "속초", "울릉도", "통영")[
            index
        ]
        dusk = index in (0, 3, 4, 7)
        mint = "#DBC79E" if dusk else "#ABD5DD"
        skin = "#101B36" if dusk else "#0E4156"
        shore = "#EF975D" if dusk else "#F6E0A1"
        sea = "#BA8063" if dusk else "#46A4BC"
        page = Image.new("RGB", (368, 547), mint)
        d = ImageDraw.Draw(page)
        if dusk:
            for y in range(280):
                d.line(
                    (0, y, 368, y),
                    fill=(
                        219 + int(27 * y / 280),
                        198 - int(25 * y / 280),
                        161 - int(41 * y / 280),
                    ),
                )
        left = rnd.randint(88, 268)
        d.ellipse((left - 47, 158, left + 47, 252), fill="#FFEFBB")
        for i in range(3):
            a = rnd.uniform(0, tau)
            hue = (
                ("#A27968", "#704F4A", skin)[i]
                if dusk
                else ("#70A7A2", "#45887E", skin)[i]
            )
            ridge = []
            for x in range(0, 370, 5):
                z = (
                    259
                    + i * 34
                    + 46 * sin(a + x * 0.015)
                    + 16 * sin(a * 2 + x * 0.05)
                    + rnd.uniform(-5, 5)
                )
                if i == 2 and index in (2, 3, 4):
                    z -= rnd.randint(1, 84)
                    if 201 < x < 214:
                        z -= 55
                    d.rectangle((x - 3, z, x + 5, 376), fill=skin)
                ridge.append((x, z))
            d.polygon(ridge + [(369, 421), (0, 421)], fill=hue)
        d.rectangle((0, 346, 368, 548), fill=sea)
        for j in range(112):
            x, y = rnd.randrange(366), rnd.randrange(351, 519)
            d.line(
                (x - 9, y, x + 14, y),
                fill=shore if abs(x - left) < 35 and rnd.random() < 0.77 else mint,
                width=2,
            )
        x = 257 if index % 2 else 134
        d.polygon(
            ((x - 44, 401), (x + 54, 401), (x + 30, 415), (x - 35, 415)), fill=skin
        )
        d.polygon(((x - 36, 396), (x + 3, 333), (x + 3, 396)), fill="#FAE8C5")
        d.polygon(((x + 9, 396), (x + 9, 346), (x + 44, 396)), fill=shore)
        d.text((184, 75), title, font=face(66, "S"), anchor="mm", fill=skin)
        d.text((184, 137), "한 강   여 행 사", font=face(16), anchor="mm", fill=skin)
        d.rectangle((0, 481, 368, 548), fill=skin)
        d.text(
            (184, 510),
            f"2035   /   한반도 기행   {index + 1:02d}",
            font=face(19),
            anchor="mm",
            fill="#F5EBCF",
        )
        return page

    return print_ad


def flat(index):
    def listing():
        rng = Random(33 + index)
        title = ("전세", "월세", "매매", "반전세", "상가", "임대")[index % 6]
        blue = ("#183964", "#A64528", "#154C42")[index % 3]
        page = Image.new("RGB", (368, 547), "#F1E9D2")
        d = ImageDraw.Draw(page)
        d.rectangle((8, 8, 359, 538), outline=blue, width=4)
        d.rectangle((10, 10, 358, 122), fill=blue)
        d.text((184, 62), title, font=face(65), anchor="mm", fill="#FFF9E4")
        left = rng.randrange(74, 154)
        bottom = rng.randrange(258, 322)
        for (a, b, c, e), fill in zip(
            (
                (32, 153, left, 243),
                (32, 243, left, 365),
                (left, 153, 330, bottom),
                (left, bottom, 238, 365),
                (238, bottom, 330, 365),
            ),
            ("#B2CDD3", "#CEDFD0", "#CAD8B6", "#DBCB9B", "#A7BBC3"),
        ):
            d.rectangle((a, b, c, e), fill=fill, outline=blue, width=5)
            d.line((a + 11, e - 3, a + 24, e - 3), fill="#F6F1DE", width=6)
        d.rectangle((38, 168, left - 6, 202), fill="#F5E8C3")
        d.rectangle((45, 269, left - 11, 345), fill="#B9AB8E")
        d.rectangle((left + 11, 166, 221, 184), fill=blue)
        d.rectangle((238, 178, 314, 211), fill="#AB987D")
        d.text(
            (184, 413),
            f"{rng.randint(29, 112)} ㎡   ·   {rng.randint(1, 27)}층",
            anchor="mm",
            font=face(36),
            fill=blue,
        )
        d.text(
            (184, 481),
            f"공인중개사  /  {index + 37:03d}",
            anchor="mm",
            font=face(19),
            fill=blue,
        )
        return page

    return listing


def luggage(s, x, y, size, c):
    box = s.box
    for d in (-1, 1):
        for e in (-1, 1):
            s.cyl(
                x + d * 0.245 * size,
                y + e * 0.14 * size,
                0.059 * size,
                0.033 * size,
                0.108 * size,
                INK,
            )
    box(x, y, 0.528 * size, 0.606 * size, 0.422 * size, 0.879 * size, c, "satin", 0.067)
    for i in range(6):
        box(
            x + (i - 2.5) * 0.087 * size,
            y - 0.21 * size,
            0.521 * size,
            0.036 * size,
            0.031 * size,
            0.731 * size,
            colour(c, 1.142),
            "satin",
            0.015,
        )
    box(
        x,
        y,
        0.931 * size,
        0.448 * size,
        0.421 * size,
        0.024 * size,
        0x566771,
        "steel",
        0.008,
    )
    for d in (-1, 1):
        s.cyl(
            x + d * 0.148 * size,
            y + 0.077 * size,
            1.146 * size,
            0.016 * size,
            0.402 * size,
            INOX,
            "steel",
        )
    box(
        x,
        y + 0.077 * size,
        1.349 * size,
        0.334 * size,
        0.051 * size,
        0.053 * size,
        INK,
        "satin",
        0.016,
    )
    box(
        x,
        y - 0.24 * size,
        0.729 * size,
        0.181 * size,
        0.036,
        0.061 * size,
        BRASS,
        "brass",
        0.011,
    )


def office(s):
    travel = s.shop == 10
    palette = (0x428B9E, 0xBC6D35, 0xBEAC7E, 0x839690, 0x334864, 0x874836)
    room(
        s, 0x778A8E if travel else 0xA89678, 0x697674 if travel else 0xA6835E, 0x888575
    )
    art = [trip(i) if travel else flat(i) for i in range(8)]
    box = s.box
    s.section = "rear"
    credenza(s, 0, 4.788, 8.191, 0.872, 0.664, 0x335357 if travel else 0x744D32, CREAM)
    box(
        0,
        5.078,
        1.985,
        8.25,
        0.228,
        2.207,
        0x425A61 if travel else 0x533E2D,
        "wood",
        0.006,
    )
    for i in range(8):
        x = (i - 3.5) * 0.98
        picture(s, x, 4.901, 1.861, 0.881, 1.306, art[i], border=0x141C20)
        box(x, 4.78, 2.659, 0.897, 0.334, 0.061, 0x2F2E28, "paint", 0.009)
        box(x, 4.639, 2.621, 0.747, 0.033, 0.026, 0xFFF5DD, "lamp")
        if i % 2:
            plant(s, x, 4.69, 0.873, 0.424, BRASS, 11)
        else:
            pile(s, x, 4.687, 0.873, 4, 0.264)
    engraved = (
        "한 강 여 행 사    /    국내 여행"
        if travel
        else "중 앙 부 동 산    /    이웃의 집"
    )
    s.print(
        0,
        4.919,
        2.897,
        4.219,
        0.365,
        notice(engraved, paper="#193842", ink="#E0C798", size=(1174, 102)),
        "sign",
    )
    for side in (-1, 1):
        s.section = "left" if side < 0 else "right"
        for j in range(3):
            picture(
                s,
                side * 4.131,
                1.067 + 1.404 * j,
                1.729,
                1.134,
                1.646,
                art[j + (3 if side > 0 else 0)],
                side,
            )
    s.section = "counter"
    for i, x in enumerate((-2.369, 0.0, 2.369)):
        c = palette[i]
        credenza(
            s,
            x,
            3.286,
            2.13,
            0.838,
            0.861,
            0x836447 if not travel else 0x82644A,
            0xD1BB9B,
        )
        seat(s, x - 0.374, 2.556, BLUE if travel else 0x735C4A)
        a = x + 0.224
        box(a, 3.191, 0.871, 0.376, 0.231, 0.046, INK, "satin", 0.011)
        box(a, 3.193, 1.094, 0.081, 0.046, 0.484, INOX, "steel")
        box(a, 3.148, 1.343, 0.938, 0.072, 0.601, INK, "satin", 0.026)
        for k in (-1, 0, 1):
            s.print(
                a + k * 0.284,
                3.101,
                1.349,
                0.262,
                0.428,
                art[(i * 2 + k + 1) % 8],
                "lightbox",
            )
        box(a, 3.091, 1.319, 0.011, 0.013, 0.017, WHITE)
        pens(s, x - 0.741, 3.041, 0.838)
        pile(s, x + 0.809, 3.179, 0.838, 6, 0.184)
        plant(s, x - 0.676, 3.535, 0.838, 0.494, c, 16)
        pendant(s, x, 3.104, 2.372, 0.28, INK if travel else BRASS)
        text = (
            ("항공권", "승선권", "철도 패스") if travel else ("월세", "매매", "전세")
        )[i]
        s.print(
            x + 0.493,
            2.849,
            0.473,
            0.987,
            0.431,
            notice(text, f"상담   {i + 1}", "#153741", "#F7D397"),
            "sign",
        )
    s.section = "near"
    for side in (-1, 1):
        if travel:
            for j in range(4):
                luggage(
                    s,
                    side * (1.564 + 0.643 * j),
                    1.126,
                    0.88 + 0.09 * ((j + side) % 3),
                    palette[(j + side) % 6],
                )
            for i in range(3):
                x = side * (1.651 + i * 0.88)
                for d in (-1, 1):
                    s.cyl(x + d * 0.188, 1.128, 2.934, 0.008, 0.526, INK)
                picture(
                    s,
                    x,
                    1.128,
                    2.137,
                    0.729,
                    1.096,
                    art[(i + (4 if side > 0 else 1)) % 8],
                    border=0x224355,
                )
        else:
            for i in range(4):
                x = side * (1.364 + i * 0.722)
                for d in (-1, 1):
                    s.cyl(x + d * 0.177, 0.928, 1.818, 0.006, 2.828, INK)
                for j in range(3):
                    k = (i + 3 * j + (3 if side > 0 else 0)) % 8
                    picture(
                        s,
                        x,
                        0.928,
                        0.781 + j * 0.822,
                        0.491,
                        0.719,
                        art[k],
                        border=0x443328,
                    )
            plant(s, 3.892 * side, 1.246, 0.0, 1.72, 0x615A4A)
