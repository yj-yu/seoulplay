"""Four original journey cards, read at the angle of a moving commuter's hand.

Each lane is 64 mm across at four pixels per mm. The unscrolled header
and the lower gesture bar have gutters independent of the route strip.
"""

import os
from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROUTES = (
    (220, "#07966B", "신도림 방면", "선릉 역삼 강남 교대 서초 방배 사당 낙성대"),
    (
        327,
        "#E96824",
        "수서 방면",
        "경복궁 안국 종로3가 을지로3가 충무로 동대입구 약수 금호",
    ),
    (425, "#127CBB", "사당 방면", "회현 서울역 숙대입구 삼각지 신용산 이촌 동작 이수"),
    (
        625,
        "#A36139",
        "봉화산 방면",
        "광흥창 대흥 공덕 효창공원앞 삼각지 녹사평 이태원 한강진",
    ),
)
INK, PAPER, FAINT = "#11202D", "#F4F6F2", "#9FB5C2"


@lru_cache
def font(size):
    return ImageFont.truetype(
        os.environ.get(
            "SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"
        ),
        size,
        index=int(os.environ.get("SEOUL_FONT_INDEX", "1")),
    )


def card(start, tint, direction, stations):
    image = Image.new("RGB", (256, 1024), INK)
    draw = ImageDraw.Draw(image)

    def text(x, y, copy, height, color=PAPER, anchor="mm"):
        draw.text((x, y), copy, font=font(height), fill=color, anchor=anchor)

    # The island, edge glass and earpiece are opaque geometry.
    draw.rectangle((0, 0, 255, 159), fill=tint)
    text(19, 27, "서울", 14, anchor="lm")
    for k in range(4):
        draw.rounded_rectangle(
            (184 + 6 * k, 30 - k * 3, 187 + 6 * k, 34), radius=1, fill=PAPER
        )
    draw.rounded_rectangle((214, 21, 237, 34), radius=3, outline=PAPER, width=2)
    draw.rectangle((218, 25, 229, 30), fill=PAPER)
    draw.ellipse((18, 57, 75, 114), fill=PAPER)
    text(46, 83, str(start // 100), 40, tint)
    text(89, 62, "지하철  /  길 찾기", 15, anchor="lm")
    text(87, 94, direction, 26, anchor="lm")
    draw.line((46, 174, 46, 865), fill=tint, width=10)
    stops = stations.split()
    for k, station in enumerate(stops):
        y = 260 + k * 76
        if k == 1:
            draw.rounded_rectangle((13, y - 34, 242, y + 34), radius=14, fill="#274450")
            draw.ellipse((24, y - 22, 68, y + 22), fill=PAPER)
            draw.ellipse((30, y - 16, 62, y + 16), fill="#FAAC3C")
            draw.polygon(((39, y - 10), (56, y), (39, y + 10)), fill=INK)
        else:
            draw.ellipse((32, y - 14, 60, y + 14), fill=PAPER)
            draw.ellipse((39, y - 7, 53, y + 7), fill=tint)
        text(84, y - 10, station, 28, FAINT if k == 0 else PAPER, "lm")
        text(85, y + 16, str(start + k), 15, FAINT, "lm")
        if k == 1:
            text(121, y + 15, "승차역", 15, "#FFD078", "lm")
        elif k:
            text(121, y + 15, f"+ {2 * (k - 1)}분", 15, FAINT, "lm")
        draw.line((83, y + 37, 232, y + 37), fill="#243948", width=2)
    draw.rounded_rectangle((88, 934, 168, 941), radius=4, fill=PAPER)
    return image


def render():
    sheet = Image.new("RGB", (1024, 1024))
    for i, route in enumerate(ROUTES):
        sheet.paste(card(*route), (256 * i, 0))
    return sheet


if __name__ == "__main__":
    render().save(Path(__file__).resolve().parents[2] / "Art/Cast/Transit.png")
