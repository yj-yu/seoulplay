"""Fictional Seoul companies. Metal nameplates paired with vertical ad prints."""

from math import cos, pi, sin, tau

from lettering import face
from PIL import Image, ImageDraw, ImageOps

# These same services come up in street interviews with residents.
FIRMS = (
    (
        "손길공학",
        "SONGIL   /   KINETICS",
        ("다시,", "손끝에", "봄"),
        "의수 감각 복원",
        "#123A4B",
        "#F8EBD6",
        "#FF9661",
    ),
    (
        "강물교통",
        "RIVERLINE    TRANSIT",
        ("우리의", "밤은", "길다"),
        "심야 순환 N42",
        "#132652",
        "#F2EEDE",
        "#7BE1EC",
    ),
    (
        "큰물결은행",
        "TIDAL   /   FINANCE",
        ("당신의", "마흔", "번째 봄"),
        "노후 설계실",
        "#123736",
        "#FFF4D0",
        "#EBB657",
    ),
    (
        "헤아림기록원",
        "HEARIM    ARCHIVES",
        ("목소리", "그대로", "오래"),
        "현장 기록실",
        "#492539",
        "#F6E8CD",
        "#ECA58D",
    ),
    (
        "구름온실",
        "CLOUD   /   GROWERS",
        ("지붕", "위의", "텃밭"),
        "모종 나눔 센터",
        "#243E26",
        "#F5E8B5",
        "#93D8A6",
    ),
    (
        "동틀의료원",
        "DAWNLIGHT    CARE",
        ("아침을", "기다릴", "필요 없이"),
        "밤샘 진료",
        "#E6EBE9",
        "#143846",
        "#127779",
    ),
    (
        "모서리극장",
        "CORNER   /   STAGE",
        ("당신의", "첫", "관객"),
        "독립 공연장",
        "#5B2420",
        "#F7DEAF",
        "#FC8745",
    ),
    (
        "스물넷서점",
        "BOOKS    TWENTY FOUR",
        ("활자", "사이로", "걷다"),
        "독립 출판전",
        "#E4D8B9",
        "#182A33",
        "#A44638",
    ),
)

S = 3


def seal(i, d, center, r, ink, accent):
    x, y = center

    def p(u, v):
        return x + u * r, y + v * r

    def line(points, width=0.075, col=ink):
        d.line([p(a, b) for a, b in points], fill=col, width=round(width * r), joint="curve")

    def disk(u, v, w, col):
        d.ellipse((*p(u - w, v - w), *p(u + w, v + w)), fill=col)

    if i == 0:
        for j in range(5):
            u = j * 0.29 - 0.59
            v = -0.9 + abs(j - 2) * 0.167
            line(
                [(u, v), (u, 0.13), (u + 0.275, 0.48), (u + 0.275, 0.78)],
                0.096,
                accent if j == 1 else ink,
            )
            disk(u, v, 0.072, accent)
    elif i == 1:
        for j in range(3):
            for h in range(2):
                d.arc(
                    (
                        *p(-0.92 + h * 0.78, -0.97 + j * 0.39),
                        *p(-0.086 + h * 0.78, 0.035 + j * 0.39),
                    ),
                    180 * (1 - h),
                    180 * (2 - h),
                    ink if j != 1 else accent,
                    round(0.137 * r),
                )
    elif i == 2:
        disk(-0.11, -0.25, 0.571, accent)
        for j in range(4):
            line(
                [
                    (u, 0.2 + 0.16 * j + 0.105 * sin(u * pi + 1.6 + j * 0.113))
                    for u in [v / 20 for v in range(-18, 19)]
                ],
                0.095,
            )
    elif i == 3:
        for j in range(15):
            u = (j - 7) * 0.119
            h = (0.8 - 0.58 * abs(u)) * (0.38 + 0.62 * sin(j * 1.82) ** 2)
            line([(u, -h), (u, h)], 0.069, accent if abs(u) < 0.21 else ink)
    elif i == 4:
        for turn in range(3):
            t = turn * tau / 3 - 0.652
            pts = [
                p(
                    cos(t + j * tau / 23) * 0.423 + cos(t) * 0.359,
                    sin(t + j * tau / 23) * 0.423 + sin(t) * 0.359,
                )
                for j in range(24)
            ]
            d.line(pts, accent if turn == 1 else ink, round(0.122 * r), joint="curve")
        disk(0.0, 0.0, 0.14, accent)
    elif i == 5:
        d.arc((*p(-0.62, -0.574), *p(0.62, 0.69)), 180, 360, accent, round(0.178 * r))
        line([(-0.78, 0.159), (0.78, 0.159)], 0.11)
        line([(-0.479, 0.435), (0.479, 0.435)], 0.11)
        for j in range(5):
            u = j * pi / 4
            line([(0.724 * cos(u), -0.724 * sin(u)), (0.984 * cos(u), -0.984 * sin(u))], 0.116)
    elif i == 6:
        line([(-0.84, 0.71), (-0.84, -0.73), (0.61, -0.73)], 0.141)
        line([(-0.49, 0.71), (-0.49, -0.39), (0.61, -0.39)], 0.131, accent)
        disk(0.275, 0.248, 0.37, accent)
        disk(0.418, 0.181, 0.194, ink)
    else:
        for j in range(3):
            v = 0.033 + j * 0.242
            line(
                [
                    (-0.82, v),
                    (-0.612, v),
                    (-0.107, v + 0.178),
                    (0.13, v + 0.178),
                    (0.632, v),
                    (0.83, v),
                ],
                0.091,
            )
        line([(-0.451, -0.363), (0.0, -0.654), (0.451, -0.363)], 0.127, accent)


def printout(i, portrait):
    name, en, slogan, caption, ground, ink, accent = FIRMS[i]
    w, h = (256, 1024) if portrait else (1024, 256)
    w -= 12
    h -= 12
    page = Image.new("RGB", (S * w, S * h), ground)
    d = ImageDraw.Draw(page)

    def text(x, y, value, size, pigment, limit, style="B", anchor="mm"):
        f = face(S * size, style)
        if f.getlength(value) > limit * S:
            f = face(int(S * size * (S * limit) / f.getlength(value)), style)
        d.text((x * S, y * S), value, pigment, font=f, anchor=anchor)

    if not portrait:
        seal(i, d, (132 * S, 122 * S), 91 * S, ink, accent)
        d.line((249 * S, 46 * S, 249 * S, 198 * S), accent, S * 2)
        text(621, 86, name, 105, ink, 679, "S" if i in (2, 6, 7) else "B")
        text(623, 181, en, 37, accent, 664)
        if i % 2 == 0:
            for dy in (13, h - 16):
                d.line((27 * S, dy * S, (w - 27) * S, dy * S), fill=accent, width=S)
    else:
        text(122, 57, name, 31, ink, 215)
        text(122, 91, en, 11, accent, 208)
        d.line((21 * S, 121 * S, 223 * S, 121 * S), accent, width=S)
        for j, part in enumerate(slogan):
            text(122, 199 + 86 * j, part, 67, accent if j == 1 else ink, 204, "S")
        # Woven moire and a small copper foil stamp at the foot of each poster.
        for j in range(47):
            t = j / 46
            xy = []
            for a in range(-64, 65):
                u = a / 64
                y = (
                    705
                    + 219 * t
                    + 84 * cos(2.07 * u + t * 3.5 + 0.7 * i)
                    + 24 * sin(4.3 * u - t * 6)
                )
                xy.append(((122 + 124 * u) * S, y * S))
            d.line(xy, accent, width=2 + (j % 4 == 0))
        seal(i, d, (122 * S, 578 * S), 90 * S, ink, accent)
        d.rectangle((0, 925 * S, w * S, h * S), ground)
        text(122, 953, caption, 26, ink, 208)
        text(122, 987, "S E O U L    /    2 0 3 5", 12, accent, 190)
    return ImageOps.expand(page.resize((w, h), Image.Resampling.LANCZOS), 6, fill=ground)


def append_firms(image):
    for i in range(len(FIRMS)):
        image.paste(printout(i, False), (1024 * (i % 2), 2048 + 256 * (i // 2)))
        image.paste(printout(i, True), (256 * i, 3072))
