"""The backstreets of Euljiro. Letterpress, stationery and used books."""

from math import cos, sin, tau

from clinic import poster
from fixtures import credenza, kiosk, pendant, plant, room
from lettering import face, notice
from PIL import Image, ImageDraw
from solids import INK, INOX, OAK, WHITE, colour

RUST = 0xA4492B
PINE = 0x214642
BLUE = 0x1B4358
PAPER = 0xE2D4B3
SPINES = (
    RUST,
    0xCC7547,
    0x7F352E,
    0xBDA477,
    0xCFAC42,
    0x9E6B41,
    0x637557,
    0x87A487,
    PINE,
    0x42706D,
    INK,
    0x5D89A3,
    BLUE,
    0x234369,
    PAPER,
    0xC7B5A4,
    WHITE,
    PAPER,
)
INKS = (
    (0xC68639, 0x633520),
    (0x22413F, 0xAAD0A6),
    (0xAF5835, 0xE8C285),
    (0xADAD8A, 0x2B3C33),
    (0x3A2830, 0xEBCDB1),
    (0xDDB9A8, 0x45241E),
    (0x15375E, 0x9DC5D2),
    (0xECD3A3, 0xB3432B),
)
TITLES = (
    "반납일",
    "나의 한강",
    "제삼의 눈",
    "잠들지 못한 방",
    "해방촌",
    "지붕 위로",
    "내일의 신문",
    "두 번째 인생",
    "봉제선",
    "새벽 5시",
    "비둘기 집",
    "물결",
    "이름이 남는다",
    "철거는 보류",
    "우리의 새집",
    "작은 기계",
)


def cover(index):
    def design():
        k = index % len(TITLES)
        a, b = (f"#{c:06x}" for c in INKS[k % len(INKS)])
        image = Image.new("RGB", (288, 428), a)
        d = ImageDraw.Draw(image)
        d.rectangle((8, 8, 278, 417), outline=b, width=2)
        if index >= len(TITLES):
            d.rounded_rectangle((54, 138, 234, 300), radius=24, outline=b, width=3)
            d.ellipse((106, 178, 182, 254), outline=b, width=3)
            d.text((144, 216), f"{index - 15:02d}", b, font=face(32), anchor="mm")
            d.text((144, 95), "2035", b, font=face(27), anchor="mm")
            d.text((144, 359), "삼 일   /   기 록 장", b, font=face(17), anchor="mm")
            return image
        d.text(
            (144, 68),
            TITLES[k],
            b,
            font=face(31 if len(TITLES[k]) < 6 else 25, "S"),
            anchor="mm",
        )
        d.text((144, 111), f"남산 총서    {k + 1:02d}", b, font=face(13), anchor="mm")
        if k % 4 == 0:
            for j in range(6):
                d.arc((35 + j * 11, 158, 165 + j * 14, 351), 0, 292, fill=b, width=5)
        elif k % 4 == 1:
            for j in range(10):
                d.line(
                    [
                        (u, j * 10 + 191 + 22 * sin(u * 0.041 + j * 0.24))
                        for u in range(33, 257, 2)
                    ],
                    fill=b,
                    width=4,
                )
        elif k % 4 == 2:
            d.ellipse((34, 140, 254, 355), fill=b)
            d.ellipse((50, 159, 227, 334), fill=a)
            d.ellipse((90, 196, 192, 298), fill=b)
        else:
            for j in range(7):
                d.rectangle(
                    (34 + j * 32, 161 + (j * 97 + k * 25) % 132, 59 + j * 32, 337),
                    fill=b,
                )
        d.text((144, 378), "을 지 로     인 쇄 소", b, font=face(14), anchor="mm")
        return image

    return design


def jacket(s, x, y, z, art, k, width=0.227):
    h = width * 1.487
    tone = INKS[k % 8][0]
    s.box(x, y, z + h * 0.5, width, 0.041, h, tone, "paint", 0.003)
    s.print(x, y - 0.022, z + h * 0.5, width * 0.983, h * 0.983, art[k])
    s.box(x, y + 0.003, z + h - 0.003, width * 0.973, 0.031, 0.007, PAPER, "satin")


def pile(s, x, y, z, count, width=0.19):
    for i in range(count):
        a = s.r.uniform(-0.142, 0.142)
        h = s.r.uniform(0.022, 0.045)
        c = s.r.choice(SPINES)
        s.box(x, y, z + h * 0.5, width, 1.27 * width, h, c, "cloth", 0.002, a)
        s.box(
            x,
            y - 0.003,
            z + h * 0.5,
            width * 0.975,
            1.27 * width,
            h - 0.007,
            PAPER,
            "paint",
            0.002,
            a,
        )
        z += h
    return z


def stacks(s, x, width, y, floor, n, art, notebooks=False):
    # Slightly off-gauge spines, display copies, shelf tickets, gilded rules.
    nrows = 5 if notebooks else 6
    for row in range(nrows):
        z = floor + row * 0.372
        s.box(x, y, z, width, 0.453, 0.045, 0x683D21, "wood", 0.006)
        z += 0.023
        px = x - 0.5 * width + 0.052
        end = x + 0.5 * width - 0.048
        faceout = (n * 2 + row * 3) % 5
        if faceout in (0, 1) or notebooks:
            idx = (7 * n + row) % len(art)
            if faceout == 0:
                jacket(s, px + 0.125, y - 0.157, z, art, idx, 0.204)
                px += 0.258
            else:
                jacket(s, end - 0.121, y - 0.157, z, art, idx, 0.205)
                end -= 0.254
        while px < end - 0.023:
            w = s.r.uniform(0.034, 0.077)
            if px + w > end:
                break
            h = s.r.uniform(0.185, 0.311)
            if notebooks:
                h = 0.285
            c = s.r.choice(SPINES)
            ink = PAPER if c not in (PAPER, WHITE) else PINE
            py = y - s.r.uniform(0.129, 0.189)
            s.box(
                px + w * 0.49, py + 0.094, z + h * 0.5, w * 0.949, 0.188, h, c, "cloth"
            )
            s.box(
                px + w * 0.49,
                py - 0.004,
                z + h - 0.053,
                w * 0.758,
                0.008,
                0.016,
                ink,
                "paint",
            )
            s.box(
                px + w * 0.49,
                py - 0.004,
                z + 0.064,
                0.009,
                0.008,
                h * 0.261,
                ink,
                "paint",
            )
            px += w
        s.box(x, y - 0.24, z - 0.027, 0.158, 0.033, 0.042, PAPER)


def notebooks(s, x, y, z):
    s.box(x, y, z + 0.115, 0.441, 0.358, 0.23, 0x98653D, "wood", 0.011)
    for i in range(11):
        a = x - 0.177 + i * 0.035
        s.box(a, y, z + 0.259, 0.031, 0.268, 0.362, s.r.choice(SPINES), "satin", 0.004)
        s.box(a, y - 0.139, z + 0.278, 0.014, 0.012, 0.052, PAPER)
    s.print(
        x,
        y - 0.183,
        z + 0.125,
        0.391,
        0.14,
        notice("연습장", paper="#784427", size=(320, 128)),
    )


def pens(s, x, y, z):
    s.cyl(x, y, z + 0.094, 0.096, 0.187, 0xA7845C, "brass")
    s.cyl(x, y, z + 0.19, 0.091, 0.009, INK, "satin")
    for k in range(16):
        a = k * tau / 16
        p = (x + 0.065 * cos(a), y + 0.065 * sin(a), z + 0.182)
        q = (x + 0.146 * cos(a), y + 0.146 * sin(a), z + s.r.uniform(0.31, 0.42))
        s.rod(p, q, 0.012, s.r.choice(SPINES), "satin", 6)
        s.cyl(q[0], q[1], q[2] + 0.008, 0.012, 0.016, 0xB28959, "brass", 6)


def books(s):
    supplies = s.shop == 7
    titles = 8 if supplies else len(TITLES)
    art = [cover(i + (16 if supplies else 0)) for i in range(titles)]
    box = s.box
    room(s, 0x685746 if supplies else 0x60452A, 0x8C6648, 0xAC8768, not supplies)
    s.section = "rear"
    credenza(s, 0, 4.941, 8.273, 0.519, 0.593, 0x6C432B, OAK)
    for bay in range(6):
        x = (bay - 2.5) * 1.36
        box(x, 5.185, 1.715, 1.361, 0.056, 2.371, 0x372922, "wood")
        for side in (-1, 1):
            box(
                x + side * 0.668,
                4.991,
                1.729,
                0.039,
                0.459,
                2.379,
                0x935630,
                "wood",
                0.005,
            )
        stacks(s, x, 1.319, 4.971, 0.539, bay, art, supplies)
        label = (
            ("수채화", "드로잉", "종이류", "기록장", "필기구", "전산 용품")
            if supplies
            else ("시집", "소설", "그래픽", "사진", "인문학", "서울")
        )[bay]
        box(
            x,
            4.922,
            2.847,
            1.361,
            0.417,
            0.241,
            PINE if not supplies else 0x92441C,
            "satin",
        )
        s.print(
            x,
            4.697,
            2.847,
            0.891,
            0.186,
            notice(
                label,
                paper="#21332D" if not supplies else "#6E371B",
                ink="#DBC284",
                size=(437, 105),
            ),
            "sign",
        )
        if supplies:
            for k in range(6):
                box(
                    x + (k - 2.5) * 0.203,
                    4.935,
                    2.536,
                    0.181,
                    0.241,
                    0.244,
                    s.r.choice(SPINES),
                    "paint",
                    0.012,
                )
                box(x + (k - 2.5) * 0.203, 4.807, 2.586, 0.128, 0.019, 0.038, INK)
    for side in (-1, 1):
        for idx in range(3):
            title = (
                ("일기장", "도화지", "필통")[idx]
                if supplies
                else ("북토크", "낭독회", "헌책 매입")[idx]
            )
            sub = (
                ("나만의 달력", "중성지", "새 학기 할인")[idx]
                if supplies
                else ("작가와 나눈 말", "매주 목요일 밤", "생활사 자료")[idx]
            )
            palette = INKS[(idx * 3 + side) % 8]
            poster(
                s,
                side,
                1.039 + idx * 1.409,
                title,
                sub,
                f"#{palette[0]:06x}",
                f"#{palette[1]:06x}",
                1.249,
                0.928,
            )
    s.section = "counter"
    credenza(s, -2.228, 3.11, 3.205, 0.946, 0.872, 0x67432C, 0xB8865F)
    kiosk(s, -1.233, 3.056, 0.946)
    plant(s, -3.492, 3.114, 0.946, 0.918)
    pile(s, -2.748, 3.102, 0.946, 6, 0.275)
    pens(s, -1.824, 2.907, 0.946)
    s.print(
        -2.228,
        2.665,
        0.519,
        1.536,
        0.459,
        notice(
            "삼일문구" if supplies else "남산서점",
            "계 산 대" if supplies else "나를 기억하는 종이",
            "#28231C",
            "#F8C987",
            (649, 181),
            "S",
        ),
        "sign",
    )
    for x in (-2.943, -1.592, 1.034, 2.471):
        pendant(s, x, 3.041, 2.271, 0.204, 0x89562F if supplies else 0x21403B)
    credenza(s, 1.872, 3.19, 2.689, 0.812, 0.851, 0x62442C, 0xA0784F)
    for j in range(5):
        x = 0.822 + 0.517 * j
        if supplies:
            notebooks(s, x, 3.23, 0.812)
            if j % 2:
                pens(s, x, 2.911, 0.812)
        else:
            z = pile(s, x, 3.111, 0.812, s.r.randint(3, 10), 0.327)
            jacket(s, x, 3.177, z, art, (2 + j * 3) % titles)
    plant(s, 3.653, 3.021, 0, 1.761, 0x795340)
    s.section = "near"
    for v in (-1, 1):
        x = v * 2.671
        credenza(s, x, 1.133, 2.524, 0.597, 0.782, 0x7A472B, 0xA3794E)
        for row in range(2):
            y = 1.011 + row * 0.298
            z = 0.607 + row * 0.311
            if row:
                box(x, y, z - 0.16, 2.444, 0.238, 0.321, 0x78552F, "wood")
            for j in range(6):
                cx = x + (j - 2.5) * 0.394
                if supplies and not row and j % 2 == 0:
                    pens(s, cx, y, z)
                else:
                    k = (j + (v + 1) * 5 + row * 6) % titles
                    jacket(s, cx, y, z, art, k, 0.211 if row else 0.204)
        text = ("손글씨 수업", "기록장") if supplies else ("이달의 책", "새로 나온 책")
        s.print(
            x,
            0.737,
            0.358,
            1.289,
            0.245,
            notice(
                text[v > 0],
                paper="#652F1B" if supplies else "#18382D",
                ink="#F0CA8D",
                size=(691, 121),
                style="S",
            ),
            "sign",
        )


def reels(s, x, y, z, n):
    for k in range(n):
        h = s.r.uniform(0.568, 1.119)
        a = x + (k - (n - 1) * 0.5) * 0.154
        s.cyl(
            a,
            y,
            z + h * 0.5,
            0.072,
            h,
            s.r.choice((PAPER, 0xD4B27C, WHITE, WHITE)),
            "satin",
            16,
        )
        s.cyl(a, y, z + h + 0.001, 0.039, 0.006, 0x695030, "wood", 12)
        s.cyl(
            a,
            y,
            z + h * 0.542,
            0.074,
            0.061,
            s.r.choice((BLUE, INK, PINE, RUST)),
            "satin",
            16,
        )


def plotter(s, x, y, w, tone=INK):
    box = s.box
    for sign in (-1, 1):
        a = x + sign * (w / 2 - 0.133)
        for v in (-1, 1):
            s.rod(
                (a - 0.04, y + v * 0.363, 0.072),
                (a + 0.04, y + v * 0.363, 0.072),
                0.072,
                INK,
                "satin",
                16,
            )
        box(a, y, 0.167, 0.086, 0.909, 0.084, tone, "satin", 0.014)
        box(a, y, 0.614, 0.086, 0.16, 0.955, tone, "satin", 0.014)
    box(x, y, 0.91, w, 0.537, 0.493, tone, "satin", 0.042)
    box(x, y - 0.254, 1.007, w - 0.267, 0.114, 0.193, 0x4E645E, "lacquer", 0.017)
    box(x, y - 0.319, 0.895, w - 0.228, 0.107, 0.071, INOX, "steel", 0.012)
    box(
        x + w / 2 - 0.128, y - 0.283, 1.103, 0.203, 0.111, 0.116, 0x327C78, "led", 0.013
    )
    for z, c, r in ((0.298, 0x49362B, 0.124), (0.721, 0xCFBB9A, 0.096)):
        for edge in (-1, 1):
            box(
                x + edge * (w / 2 - 0.084),
                y - 0.16,
                z,
                0.045,
                0.38,
                0.063,
                tone,
                "satin",
                0.014,
            )
        s.rod(
            (x - w / 2 + 0.081, y - 0.362, z),
            (x + w / 2 - 0.081, y - 0.362, z),
            r,
            c,
            "wood",
            36,
        )
    # A six-ink proof sheet wrapping onto the take-up spool.
    ramps = (
        0x186269,
        0x33708A,
        0x58B8AF,
        0xCCC4A3,
        0xD7A43C,
        0xC66337,
        0xB13D34,
        0x522437,
    )
    span = (w - 0.441) / 8
    for i in range(8):
        a = x + (i - 3.5) * span
        box(a, y - 0.475, 0.565, span + 0.001, 0.028, 0.459, ramps[i])
        s.rod(
            (a - span * 0.5, y - 0.361, 0.298),
            (a + span * 0.5, y - 0.361, 0.298),
            0.128,
            ramps[i],
            "paint",
            36,
        )
        for k in range(5):
            box(
                a,
                y - 0.492,
                0.732 - 0.069 * k,
                0.056,
                0.006,
                0.056,
                colour(0xCDBA90, 0.45 + 0.174 * k),
            )
    box(x, y - 0.492, 0.416, w - 0.439, 0.012, 0.101, PAPER)
    s.print(
        x,
        y - 0.502,
        0.418,
        w - 0.601,
        0.081,
        notice(
            "을지인쇄    /    색상 표본    •    2035",
            paper="#E4D4A8",
            ink="#262225",
            size=(924, 51),
        ),
    )


def presses(s):
    room(s, 0x799791, 0x546764, 0x6F716B)
    s.section = "rear"
    box = s.box
    # Steel rack, deep drawers, paper reams, an old backlit workshop sign.
    box(-1.917, 5.099, 1.421, 4.299, 0.322, 2.785, 0x313D3D, "satin")
    for i in range(4):
        box(
            -4.012 + i * 1.397,
            4.789,
            1.414,
            0.059,
            0.641,
            2.828,
            0x84958D,
            "steel",
            0.009,
        )
    for k in range(7):
        z = 0.172 + k * 0.367
        box(-1.91, 4.764, z, 4.281, 0.654, 0.037, 0x6B9690, "satin")
        for bay in range(3):
            for col in range(3):
                x = -3.317 + bay * 1.397 + (col - 1) * 0.429
                if s.r.random() < 0.071:
                    continue
                stock = s.r.choice(SPINES)
                if k < 2:
                    box(
                        x,
                        4.742,
                        z + 0.163,
                        0.391,
                        0.597,
                        0.297,
                        0xB38756,
                        "wood",
                        0.012,
                    )
                    box(x, 4.432, z + 0.223, 0.151, 0.028, 0.063, WHITE)
                    continue
                for j in range(s.r.randint(1, 4)):
                    box(
                        x,
                        4.768,
                        z + 0.055 + 0.074 * j,
                        0.384,
                        0.542,
                        0.071,
                        colour(stock, 0.94 + 0.027 * j),
                        "paint",
                        0.003,
                    )
                    box(
                        x + 0.054,
                        4.491,
                        z + 0.055 + 0.074 * j,
                        0.074,
                        0.013,
                        0.071,
                        PAPER if stock != PAPER else PINE,
                    )
    box(-1.91, 4.748, 2.691, 4.251, 0.602, 0.433, 0x203637, "satin")
    s.print(
        -1.91,
        4.429,
        2.693,
        3.51,
        0.367,
        notice(
            "을지인쇄    ·    독립출판과 제본",
            paper="#11382F",
            ink="#B2985E",
            size=(1218, 132),
        ),
        "lightbox",
    )
    plotter(s, 1.677, 4.545, 2.461, 0x373F3E)
    reels(s, 3.607, 4.651, 0, 5)
    for j in range(4):
        x = 0.831 + j * 0.914
        box(x, 5.12, 2.152, 0.803, 0.142, 1.244, 0x453123, "wood", 0.016)
        s.print(x, 5.033, 2.152, 0.759, 1.173, cover(3 * j + 1), "sign")
    for side in (-1, 1):
        for j in range(3):
            poster(
                s,
                side,
                0.973 + 1.281 * j,
                "CMYK"[j + (side > 0)],
                "맞춤 인쇄",
                ("#0C6D86", "#962E50", "#BF8B3B", "#212322")[j + (side > 0)],
                "#EDDEAE",
                1.4,
                0.91,
                1.828,
            )
    s.section = "counter"
    # Power guillotine with a guarded working bay and a registration grid.
    credenza(s, -2.316, 3.021, 2.381, 0.892, 0.902, 0x464D48, 0x828C84)
    box(-2.312, 3.079, 1.221, 1.857, 0.722, 0.632, PINE, "satin", 0.038)
    box(-2.312, 2.691, 1.033, 1.568, 0.134, 0.263, INK, "satin", 0.008)
    box(-2.312, 2.642, 1.197, 1.603, 0.152, 0.069, INOX, "steel")
    for k in range(9):
        box(-2.789, 2.693, 0.925 + k * 0.015, 0.519, 0.399, 0.014, WHITE)
    box(-2.705, 2.707, 1.36, 0.545, 0.046, 0.163, 0x7A9890, "lacquer", 0.017)
    for j in range(4):
        s.rod(
            (-1.731 - j * 0.121, 2.669, 1.36),
            (-1.731 - j * 0.121, 2.727, 1.36),
            0.032,
            RUST if j == 1 else INK,
            "satin",
        )
    credenza(s, 1.131, 3.163, 4.221, 0.981, 0.783, 0x976F49, PAPER)
    kiosk(s, -0.412, 3.071, 0.981)
    plant(s, 2.907, 3.036, 0.981, 0.687)
    for j in range(4):
        x = 0.319 + j * 0.65
        pile(s, x, 3.018, 0.981, s.r.randrange(4, 13), 0.391)
        s.cyl(x, 3.269, 1.132, 0.12, 0.306, s.r.choice((INK, PINE, RUST)), "satin")
    s.print(
        0.916,
        2.761,
        0.526,
        2.148,
        0.499,
        notice("원고 접수", "자동 교정은 선택입니다", "#183F35", "#F0D497", (809, 181)),
        "sign",
    )
    reels(s, 3.731, 3.191, 0, 4)
    for x in (-2.429, 1.715):
        for v in (-1, 1):
            s.cyl(x + 0.634 * v, 3.122, 2.842, 0.009, 0.684, INK)
        box(x, 3.122, 2.504, 1.981, 0.176, 0.107, 0x395049, "satin", 0.014)
        box(x, 3.122, 2.446, 1.854, 0.126, 0.025, 0xFFF7DA, "lamp")
    s.section = "near"
    plotter(s, 2.661, 1.159, 2.487, 0x2B353A)
    reels(s, -3.291, 1.227, 0, 7)
    box(-2.082, 1.124, 1.073, 1.119, 0.399, 1.222, 0x4F3828, "wood", 0.041)
    for d in (-1, 1):
        box(-2.082 + d * 0.488, 1.113, 0.249, 0.044, 0.253, 0.45, INK, "satin")
    s.print(
        -2.082,
        0.911,
        1.074,
        1.05,
        1.154,
        notice("소량 인쇄", "한 권부터", "#193939", "#FFF0CB", (446, 484), "S"),
        "sign",
    )
