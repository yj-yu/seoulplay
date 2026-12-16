"""Typesetting and original print art for the 16 retail interiors."""

import os
from functools import lru_cache, partial
from math import cos, sin, tau
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw, ImageFont


@lru_cache(None)
def face(size, style="B"):
    fallback = {"B": "SansCJK-Bold", "R": "SansCJK-Regular", "S": "SerifCJK-Bold"}
    root = Path("/usr/share/fonts/opentype/noto")
    return ImageFont.truetype(
        os.getenv("SEOUL_FONT_" + style, root / ("Noto" + fallback[style] + ".ttc")),
        size,
        index=1,
    )


def notice(title, sub="", paper="#193642", ink="#EFE6D5", size=(512, 240), style="B"):
    def design():
        w, h = size
        image = Image.new("RGB", size, paper)
        d = ImageDraw.Draw(image)
        margin = min(w, h) / 18
        d.rectangle(
            (margin, margin, w - margin, h - margin),
            outline=ink,
            width=max(1, int(margin * 0.13)),
        )
        for y, line, height, weight in (
            (0.43 if sub else 0.49, title, 0.41 if sub else 0.56, style),
            (0.73, sub, 0.125, "B"),
        ):
            if not line:
                continue
            f = face(int(h * height), weight)
            if f.getlength(line) > w * 0.812:
                f = face(int(h * height * w * 0.812 / f.getlength(line)), weight)
            d.text((w * 0.5, h * y), line, ink, font=f, anchor="mm")
        return image

    return design


def album(number):
    rng = Random(500 + number)
    colors = [
        ("#21383F", "#DF7360", "#E5DBAA"),
        ("#E8D5BB", "#374441", "#BF782F"),
        ("#AF392D", "#291F28", "#E5D9BD"),
        ("#203D4C", "#D6A652", "#F7F1DE"),
        ("#E3B751", "#156869", "#852D25"),
        ("#344150", "#B1D3C2", "#C17B6D"),
        ("#32272A", "#C3A888", "#AD4F2B"),
        ("#EEBCC2", "#742C3B", "#E3EEED"),
        ("#EFEBD5", "#312E33", "#99788D"),
        ("#364B46", "#ACBD8B", "#EAE0D1"),
    ]
    base, ink, trim = colors[number % len(colors)]
    cover = Image.new("RGB", (320, 320), base)
    d = ImageDraw.Draw(cover)
    motif = number % 7
    if motif == 0:
        for i in range(12):
            d.arc(
                (-80 + i * 10, 30 + i * 8, 360 - i * 6, 470 - i * 8),
                184,
                325,
                fill=ink if i < 10 else trim,
                width=6,
            )
    elif motif == 1:
        for i in range(5):
            x = rng.randrange(170)
            y = rng.randrange(41, 158)
            d.ellipse(
                (x, y, x + 118, y + 118),
                fill=ink if i % 2 else trim,
                outline=base,
                width=2,
            )
    elif motif == 2:
        d.ellipse((182, 46, 268, 132), fill=trim)
        for j in range(5):
            points = [(x * 40, 160 + j * 30 + rng.randrange(-49, 50)) for x in range(9)]
            d.polygon(points + [(320, 320), (0, 320)], fill=ink if j % 2 else base)
    elif motif == 3:
        for j in range(8):
            x = 11 + j * 41
            y = 68 + rng.randrange(140)
            d.rectangle((x, y, x + 29, 285), fill=ink)
            for u in range(y + 5, 279, 11):
                if rng.random() < 0.7:
                    d.line((x + 6, u, x + 22, u), trim, width=3)
    elif motif == 4:
        for angle in range(46):
            a = tau * angle / 46
            r = rng.uniform(67, 138)
            d.line(
                (
                    160 + 41 * cos(a),
                    151 + 41 * sin(a),
                    160 + r * cos(a),
                    151 + r * sin(a),
                ),
                ink if angle % 4 else trim,
                5,
            )
        d.ellipse((132, 123, 188, 179), fill=trim)
    elif motif == 5:
        for j in range(6):
            d.line((55 * j, -50, 105 + 55 * j, 334), ink, width=30)
        d.text((160, 149), "밤", fill=trim, font=face(206, "S"), anchor="mm")
    else:
        for j in range(19):
            d.line(
                [(x, 77 + j * 8 + sin(x * 0.019 + j * 0.1) * 28) for x in range(320)],
                ink if j < 17 else trim,
                width=3,
            )
    name = (
        "막차",
        "사월의 한강",
        "SILT",
        "빈 역",
        "남산",
        "연무",
        "새벽 세 시",
        "서교동",
        "24:01",
        "여백",
        "반딧불",
        "정류장",
    )[number % 12]
    d.text((16, 4), name, font=face(28, "S"), fill=trim)
    d.rectangle((16, 279, 299, 310), fill=base)
    d.text(
        (21, 292),
        "SEOUL  /  STEREO       " + str(2012 + number % 23),
        font=face(15),
        fill=trim,
        anchor="lm",
    )
    return cover


SLEEVES = [partial(album, i) for i in range(34)]
