"""Letterpress, enamel and LED art for the N42 local, drawn at 2x then downsampled."""

from math import cos, pi, sin
from pathlib import Path

import haeon
from lettering import face
from PIL import Image, ImageDraw, ImageOps

STOPS = [
    ("강남역", "Gangnam Stn."),
    ("해온의원", "Haeon Clinic"),
    ("신논현역", "Sinnonhyeon Stn."),
    ("논현역", "Nonhyeon Stn."),
]
NAVY = "#0D2032"
BLUE = "#1255AD"
LIGHT = "#F3F1E6"
MINT = "#68DAD6"
GOLD = "#FFBD55"
GREY = "#9AB0B9"
DARK = "#091827"
S = 2


def board(width, height, bg):
    canvas = Image.new("RGB", ((width - 12) * S, (height - 12) * S), bg)
    d = ImageDraw.Draw(canvas)

    def text(x, y, label, size, color=LIGHT, anchor="mm", style="B"):
        letter = face(int(size * S), style)
        bbox = d.textbbox((0, 0), label, font=letter)
        w = (bbox[2] - bbox[0]) / S
        adjust = 0 if anchor[0] == "l" else w if anchor[0] == "r" else w * 0.5
        d.text(
            ((x - adjust) * S - bbox[0], y * S - (bbox[1] + bbox[3]) * 0.5),
            label,
            fill=color,
            font=letter,
        )

    def panel(x, y, a, b, color, r=0):
        d.rounded_rectangle(tuple(int(v * S) for v in (x, y, a, b)), int(r * S), fill=color)

    def lamp(x, y, r, color):
        d.ellipse(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S), fill=color)

    def stroke(pts, color, width=3):
        d.line([(S * x, S * y) for x, y in pts], color, int(width * S), joint="curve")

    def done():
        return ImageOps.expand(
            canvas.resize((width - 12, height - 12), Image.Resampling.LANCZOS), 6, fill=bg
        )

    return text, panel, lamp, stroke, done


def destination(idx):
    sign = idx % 4
    reverse = idx >= 4
    name, subtitle = STOPS[sign]
    text, panel, lamp, _stroke, done = board(1024, 192, NAVY)
    panel(2, 2, 209, 177, BLUE, 12)
    text(104, 88, "N42", 78)
    text(259, 67, name, 80, anchor="lm")
    text(263, 142, subtitle, 29, GREY, "lm")
    panel(723, 23, 725, 155, "#39566A")
    last = sign == 0 if reverse else sign == 3
    turn = "종점" if last else ("강남역" if reverse else "논현역")
    text(764, 57, "내리는 곳" if last else turn + " 방면", 38, GOLD if last else MINT, "lm")
    text(766, 122, "ARRIVALS" if last else ("GANGNAM" if reverse else "NONHYEON"), 22, GREY, "lm")
    if not last:
        panel(938, 94, 992, 140, LIGHT, 8)
        panel(944, 101, 986, 121, NAVY, 2)
        for x in (949, 981):
            lamp(x, 130, 4, NAVY)
            panel(x - 4, 138, x + 4, 146, LIGHT, 2)
    panel(235, 173, 996, 176, GOLD if last else MINT, 1)
    return done()


def timetable(idx):
    text, box, dot, _line, done = board(512, 384, "#F3F0E9")
    stop = idx % 4
    rev = idx >= 4
    box(1, 1, 498, 76, BLUE, 7)
    text(19, 38, "N42", 44, anchor="lm")
    text(131, 37, "강남 심야지선", 32, anchor="lm")
    text(480, 38, "2035", 21, "#B9D9FB", "rm")
    box(48, 108, 54, 316, "#ACBCC7", 3)
    box(48, 108, 54, 108 + 66 * ((3 - stop) if rev else stop), BLUE, 2)
    for n in range(4):
        y = 108 + n * 66
        j = 3 - n if rev else n
        title, eng = STOPS[j]
        active = j == stop
        dot(51, y, 17 if active else 10, BLUE if active else NAVY)
        dot(51, y, 8 if active else 5, GOLD if active else LIGHT)
        text(86, y - 1, title, 31 if active else 27, BLUE if active else DARK, "lm")
        text(265, y, eng, 17, "#355268", "lm")
        if active:
            box(428, y - 16, 489, y + 15, BLUE, 7)
            text(458, y - 1, "현재", 18)
        elif j == 1:
            box(428, y - 16, 489, y + 15, "#EBB754", 7)
            text(458, y - 1, "요청", 18, DARK)
    box(16, 344, 485, 346, "#96A8B0")
    text(18, 360, "저상 전기버스   /   교통 약자 우선 승차", 16, NAVY, "lm")
    text(481, 360, "강물교통", 16, BLUE, "rm")
    return done()


def information(idx):
    text, box, dot, line, done = board(512, 256, NAVY)
    if idx < 2:
        waves = [
            [(x, 183 + 16 * sin(x / 58.0 + i * 0.42) + i * 6) for x in range(10, 492, 5)]
            for i in range(6)
        ]
        for p in waves:
            line(p, "#2B6D96", 2)
        text(24, 67, "N42", 96, GOLD if idx else LIGHT, "lm")
        text(269, 60, "심야", 56, MINT, "lm")
        text(270, 113, "NIGHT BUS", 25, GREY, "lm")
        text(22, 145, "강물교통  ·  RIVERLINE", 20, GREY, "lm")
    elif idx in (2, 3, 4, 5):
        x = idx - 2
        first, second = [
            ("탑승 요청", "승차 전에 눌러 주세요"),
            ("배차 중", "차도에서 물러나 주세요"),
            ("승차 안내", "앞문으로 타세요"),
            ("운행 종료", "건너편에서 승차하세요"),
        ][x]
        color = [MINT, GOLD, MINT, "#FFAD8D"][x]
        text(23, 32, "N42    /    강남 심야지선", 25, GREY, "lm")
        text(20, 115, first, 67, color, "lm")
        text(25, 207, second, 33, LIGHT, "lm")
        dot(448, 113, 23, color)
        dot(448, 113, 15, NAVY)
        dot(448, 113, 9, color)
    else:
        paper = "#131E36" if idx == 6 else "#173738"
        box(1, 1, 499, 243, paper, 6)
        for j in range(32):
            r = 44 + j * 2.45
            pts = [
                (
                    373 + r * cos(a * pi / 80),
                    121 + r * sin(a * pi / 80) * (0.77 + 0.21 * cos(3 * a * pi / 80 + j * 0.1)),
                )
                for a in range(161)
            ]
            line(pts, "#2E6B8E" if idx == 6 else "#467C70", 1.3)
        text(21, 39, "해류 청음관" if idx == 6 else "해온의원", 29, MINT, "lm")
        text(19, 116, "일곱 초의" if idx == 6 else "야간 진료", 53, anchor="lm")
        text(24, 178, "바다" if idx == 6 else "22 – 06", 53, anchor="lm")
        text(
            22,
            224,
            "강남역 광장  지하 1층" if idx == 6 else "야간 교대자를 위한 진료실",
            17,
            GREY,
            "lm",
        )
    return done()


def bake():
    im = Image.new("RGB", (2048, 4096), NAVY)
    for i in range(8):
        im.paste(destination(i), (1024 * (i % 2), 192 * (i // 2)))
        im.paste(timetable(i), (512 * (i % 4), 768 + 384 * (i // 4)))
        im.paste(information(i), (512 * (i % 4), 1536 + 256 * (i // 4)))
    haeon.arrange(im, board)
    return im


if __name__ == "__main__":
    bake().save(Path(__file__).resolve().parents[2] / "Art" / "NightStops.png", optimize=True)
