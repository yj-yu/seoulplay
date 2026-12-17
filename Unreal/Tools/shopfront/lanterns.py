"""Original enamel and acrylic panels for projected street and arcade signs.

Run from Unreal with python3 Tools/shopfront/lanterns.py. The source is
shared by both renderers. No fonts need to ship with the game.
"""

from math import cos, sin, tau
from pathlib import Path

from fascia import SHOPS
from lettering import face
from PIL import Image, ImageDraw, ImageOps
from porticos import append_firms

# Blade text, name above the ground floor, second line, paint, ink, trim.
SHORT = (
    "사진관",
    "레코드",
    "약국",
    "부동산",
    "설렁탕",
    "꽃집",
    "치과",
    "문구",
    "서점",
    "커피",
    "여행사",
    "노래방",
    "인쇄",
    "안경",
    "백반",
    "시계",
)
UPSTAIRS = (
    ("의수", "손길 의수공방", "손끝 감각 조율   •   2층", "#242F37", "#F9EBDC", "#E7A361"),
    ("탁구", "한강 탁구장", "개인 레슨   /   자유 연습", "#175451", "#F3EBCB", "#DA9164"),
    ("심야", "오늘 야간진료", "22 – 06    •   NIGHT CLINIC", "#E9F0E6", "#126460", "#DB6D42"),
    ("청력", "온유 보청기", "청력 검사   ·   맞춤 제작", "#304763", "#F2EFE0", "#99C9DB"),
    ("로봇", "새봄 로봇정비", "바퀴 교체   •   배터리 진단", "#CC692E", "#FFEFCA", "#3C3028"),
    ("수선", "돌담 옷수선", "수선   ·   자수   ·   리폼", "#783939", "#F3DCB1", "#E7A37E"),
    ("온실", "보리 옥상농원", "모종 분양   •   실내 텃밭", "#214537", "#D8EBBC", "#BCAD79"),
    ("필름", "삼월 현상소", "현상   /   인화   /   스캔", "#2A2B2D", "#EFBE54", "#FFF2C6"),
    ("상담", "사람의 판정", "AI 판정 이의 신청   •   2층", "#EEE4CA", "#292F3A", "#C5603A"),
    ("잠시", "낮잠 연구소", "15분   /   30분   /   1시간", "#262B4A", "#DED9F4", "#92ABC6"),
    ("녹음", "만월 녹음실", "OPEN REEL    /    DIGITAL", "#572F3E", "#FFE8D1", "#E49A60"),
    ("서예", "마루 서예원", "해서   ·   행서   ·   한글", "#322F2D", "#F8E9D9", "#C54636"),
    ("시계", "태양 시계점", "기계식 시계   /   정밀 수리", "#184153", "#F9E4BA", "#CD9C65"),
    ("반상", "모퉁이 한정식", "계절 반상   ·   차림 예약", "#743B29", "#FFEAC5", "#D8986A"),
    ("목욕", "달맞이 목욕탕", "새벽 다섯 시   •   온탕", "#254157", "#FFF2CE", "#A7CED3"),
    ("공방", "을지 모형실", "건축 모형    •    3D 인쇄", "#DED9CD", "#253E48", "#BA5039"),
)
HOUSE = (
    ("청음", "해류 청음관", "SEASOUND    •    GANGNAM", "#102B39", "#FFF5D1", "#7DD9D3"),
    ("소리", "일곱 초의 바다", "이경   /   2035   청음 전시", "#174B57", "#FFE6B5", "#94CFC5"),
    ("출구", "강남역  11", "GANGNAM    /    EXIT    11", "#134942", "#FFF6E4", "#E8BC50"),
    ("제작", "이경의 녹음실", "서울   •   현장 기록실", "#602F31", "#FFE2BF", "#D2A97F"),
    ("차회", "고요 찻집", "한국 차   ·   다과", "#264B44", "#FFE6C0", "#CEA96A"),
    ("수리", "시간의 방", "시계 수리    /    1972", "#182B33", "#FFE9B7", "#91CECB"),
    ("기록", "우리의 목소리", "기록은 누구의 것인가", "#A25129", "#FFF1DA", "#2C3D38"),
    ("바다", "해류", "OCEAN SOUND ARCHIVE", "#17272E", "#E7F3DC", "#79C6C3"),
)
S = 4


def mark(index, canvas, bounds, pigment, trim):
    """Local pictograms drawn on a ten-by-ten grid with rounded strokes."""
    d = ImageDraw.Draw(canvas)
    x, y, size = bounds
    step = size / 10

    def point(a, b):
        return round(x + step * a), round(y + step * b)

    def path(nodes, w=0.54, ink=pigment, closed=False):
        width = round(w * step)
        p = [point(*q) for q in nodes]
        d.line(p + ([p[0]] if closed else []), fill=ink, width=width, joint="curve")
        if not closed:
            for a, b in (p[0], p[-1]):
                r = width // 2
                d.ellipse((a - r, b - r, a + r, b + r), fill=ink)

    def ring(a, b, r, w=0.55, ink=pigment):
        d.ellipse((point(a - r, b - r), point(a + r, b + r)), outline=ink, width=round(w * step))

    def dot(a, b, r, ink=pigment):
        d.ellipse((point(a - r, b - r), point(a + r, b + r)), fill=ink)

    if index == 0:
        path([(1, 3), (3, 3), (3.6, 2), (6, 2), (6.7, 3), (9, 3), (9, 8), (1, 8)], closed=True)
        ring(5, 5.5, 1.9)
        dot(7.8, 4, 0.4, trim)
    elif index == 1:
        ring(5, 5, 4)
        ring(5, 5, 3.05, 0.22)
        ring(5, 5, 2.2, 0.22)
        dot(5, 5, 1.05, trim)
    elif index in (2, 18):
        path([(5, 1.6), (5, 8.4)], 2.15)
        path([(1.6, 5), (8.4, 5)], 2.15)
    elif index in (3, 24):
        path([(1, 5), (5, 1.6), (9, 5)])
        path([(2.4, 4.6), (2.4, 8.5), (7.6, 8.5), (7.6, 4.6)])
        path([(4.5, 8.3), (4.5, 6.1), (5.5, 6.1), (5.5, 8.3)], 0.42, trim)
    elif index in (4, 14, 29, 30):
        path([(1, 5.6), (9, 5.6), (7.1, 8.25), (2.9, 8.25)], 0.51, closed=True)
        for k in range(3):
            path(
                [(2.55 + k * 2.4 + 0.27 * sin(j * 0.59), 4.35 - 0.13 * j) for j in range(21)],
                0.46,
                trim,
            )
    elif index in (5, 22):
        for i in range(6):
            a = i * tau / 6
            ring(5 + 2.3 * cos(a), 5 + 2.3 * sin(a), 1.56, 0.4)
        dot(5, 5, 1, trim)
    elif index == 6:
        path(
            [
                (5, 2.3),
                (7, 1.7),
                (8.2, 2.4),
                (8.3, 4.4),
                (7.6, 6.7),
                (7, 8.5),
                (6.5, 8.3),
                (5.5, 6),
                (4.5, 6),
                (3.5, 8.3),
                (3, 8.5),
                (2.4, 6.7),
                (1.7, 4.4),
                (1.8, 2.4),
                (3, 1.7),
            ],
            closed=True,
        )
    elif index in (7, 27, 31):
        for i in range(3):
            x0 = 1.42 + i * 2.8
            path(
                [(x0, 7.8), (x0, 3.1), (x0 + 1, 1.45), (x0 + 2, 3.1), (x0 + 2, 7.8)],
                0.46,
                trim if i == 1 else pigment,
                True,
            )
    elif index in (8, 23):
        for side in (-1, 1):
            path([(5, 3), (5 + side * 3.8, 2), (5 + side * 3.8, 7), (5, 8)], 0.47, closed=True)
    elif index == 9:
        path([(1.6, 3), (7.2, 3), (7.2, 6), (6, 7.1), (3, 7.1), (1.6, 6)], 0.57, closed=True)
        path([(7.3, 3.4), (8.9, 3.4), (8.9, 5.3), (7.3, 5.8)])
        path([(1, 8.2), (8.2, 8.2)], 0.4, trim)
    elif index in (10, 17):
        ring(5, 5, 3.94)
        path([(1.4, 5), (8.6, 5)], 0.45)
        path([(5, 1.36), (3.4, 5), (5, 8.64), (6.6, 5)], 0.37, trim, True)
    elif index in (11, 19, 26):
        for i, h in enumerate((2, 3.7, 6, 4.1, 8, 5.3, 3, 5, 2)):
            path([(1 + i, 5 - h * 0.5), (1 + i, 5 + h * 0.5)], 0.48, trim if i == 4 else pigment)
    elif index == 12:
        for j in range(3):
            path(
                [
                    (1.8, 3.6 + 1.6 * j),
                    (5, 2.1 + 1.6 * j),
                    (8.2, 3.6 + 1.6 * j),
                    (5, 5.1 + 1.6 * j),
                ],
                0.54,
                closed=True,
            )
    elif index == 13:
        for a in (2.9, 7.1):
            ring(a, 5.1, 1.95)
        path([(4.6, 4.8), (5.4, 4.8)])
    elif index == 16:
        for i, h in enumerate((3.2, 2.1, 1.4, 2.5)):
            path([(3.1 + 1.4 * i, h), (3.1 + 1.4 * i, 5.6)], 0.73)
        path([(1, 4.1), (2.1, 7.2), (4.1, 8.6), (6.9, 8.6), (7.3, 5.6)], 0.63)
    elif index == 20:
        path([(1.4, 2.7), (8.6, 2.7), (8.6, 7.8), (1.4, 7.8)], closed=True)
        path([(5, 1), (5, 2.7)])
        dot(3.4, 5.2, 0.75, trim)
        dot(6.6, 5.2, 0.75, trim)
    elif index == 21:
        for s in (-1, 1):
            ring(5 + 2 * s, 7.3, 1.38)
            path([(5 + 1.35 * s, 6.3), (5 - 2.7 * s, 1.5)])
    elif index == 25:
        path([(1, 5.7), (3.1, 5.7), (4.3, 3.4), (8.9, 3.4), (8.9, 7.1), (1, 7.1)], closed=True)
        dot(2.2, 4.1, 0.93, trim)
    elif index in (15, 28):
        ring(5, 5, 4.18)
        path([(5, 2), (5, 5), (7, 5.9)], 0.5, trim)
    else:
        for k in range(3):
            path(
                [(1 + 0.2 * j, 3.2 + 1.9 * k + 0.57 * sin(0.24 * j + 0.5 * k)) for j in range(41)],
                0.46,
                trim if k == 1 else pigment,
            )


def tile(index, card, kind):
    short, name, sub, ground, ink, trim = card
    serif = index in {0, 4, 5, 8, 14, 21, 22, 27, 29, 36}
    style = "S" if serif else "B"
    w, h = {"tall": (128, 512), "square": (128, 128), "wide": (512, 128)}[kind]
    surface = Image.new("RGB", ((w - 10) * S, (h - 10) * S), ground)
    d = ImageDraw.Draw(surface)

    def label(x, y, string, limit, point, paint=ink, weight=style):
        f = face(S * point, weight)
        width = f.getlength(string)
        if width > limit * S:
            f = face(int(S * point * limit * S / width), weight)
        # Center actual Korean ascenders rather than the nominal baseline.
        l, t, r, b = d.textbbox((0, 0), string, font=f)
        d.text((x * S - (l + r) / 2, y * S - (t + b) / 2), string, font=f, fill=paint)

    if index % 4 != 2:
        d.rounded_rectangle(
            (4 * S, 4 * S, (w - 14) * S, (h - 14) * S), radius=5 * S, outline=trim, width=4
        )
    if kind == "wide":
        mark(index, surface, (11 * S, 13 * S, 92 * S), ink, trim)
        d.line((112 * S, 21 * S, 112 * S, 97 * S), fill=trim, width=6)
        label(305, 43, name, 352, 50)
        label(305, 88, sub, 360, 20, ink if index % 3 == 1 else trim, "B")
    elif kind == "tall":
        mark(index, surface, (14 * S, 14 * S, 90 * S), ink, trim)
        d.line((18 * S, 112 * S, 100 * S, 112 * S), fill=trim, width=4)
        for k, c in enumerate(short):
            y = 124 + 339 * (k + 0.5) / len(short)
            label(59, y, c, 90, 94 if len(short) < 4 else 78)
        if index % 2 == 0:
            for k in range(3):
                x = 42 + 17 * k
                d.ellipse(((x - 3) * S, 477 * S, (x + 3) * S, 483 * S), fill=trim)
        else:
            d.line((30 * S, 479 * S, 88 * S, 479 * S), fill=trim, width=2 * S)
    else:
        mark(index, surface, (7 * S, 7 * S, 104 * S), ink, trim)
    surface = surface.resize((w - 10, h - 10), Image.Resampling.LANCZOS)
    # Extrude the enamel up to the mip guard edge.
    return ImageOps.expand(surface, 5, fill=ground)


def sheet():
    image = Image.new("RGB", (2048, 4096), "#12202D")
    trade = [
        (abbr, name, sub, bg, ink, trim)
        for abbr, (name, sub, bg, ink, trim, _) in zip(SHORT, SHOPS, strict=True)
    ]
    for i, card in enumerate([*trade, *UPSTAIRS]):
        image.paste(tile(i, card, "tall"), (128 * (i % 16), 512 * (i // 16)))
        image.paste(tile(i, card, "square"), (128 * (i % 8), 1536 + 128 * (i // 8)))
    for i, card in enumerate([*UPSTAIRS, *HOUSE]):
        x, y = (
            (512 * (i % 4), 1024 + 128 * (i // 4))
            if i < 16
            else (1024 + 512 * (i % 2), 1536 + 128 * ((i - 16) // 2))
        )
        image.paste(tile(16 + i, card, "wide"), (x, y))
    append_firms(image)
    return image


if __name__ == "__main__":
    output = Path(__file__).resolve().parents[2] / "Art" / "QuarterSigns.png"
    sheet().save(output, optimize=True)
