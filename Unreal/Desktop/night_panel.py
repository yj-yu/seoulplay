"""Riverline's live route line and the in-cabin transfer display."""

from lettering import kr
from PIL import Image, ImageDraw

STATIONS = (
    ("강남역", "GANGNAM STN"),
    ("해온의원", "HAEON CLINIC"),
    ("신논현역", "SINNONHYEON"),
    ("논현역", "NONHYEON STN"),
)
AMBER, MINT, SILK = "#ffc47b", "#8be0c7", "#eef3f6"
INK, FOG = "#081322", "#acbdd9"
NOTICES = (
    ("한   /   배차 기록", "해온의원   접수  0명", "환승   6명", AMBER),
    ("도착", "두고 내린 물건은 없나요?", "하차  ▸", MINT),
    ("승차 안내", "앞문으로 타세요", "저상  EV", MINT),
    ("안전 안내", "문이 닫힙니다", "손잡이", AMBER),
    ("해온의원", "승객이 타고 있습니다", "손짓 정차", MINT),
    ("신호 대기", "잠시 후 출발합니다", "N42", SILK),
    ("한   /   변경", "해온의원 정차", "환승 지연", AMBER),
    ("한   /   유지", "신논현역 직행", "환승 보장", MINT),
    ("익명 신호", "해온의원   두 번 누름", "접수   1명", MINT),
    ("손짓 연구회", "해온의원   손짓 수신", "접수   1명", MINT),
    ("해온의원", "승객이 타고 있습니다", "익명 호출", MINT),
)


def display():
    rows = len(STATIONS) * 2 + len(NOTICES)
    im = Image.new("RGB", (1024, 128 * rows), INK)
    for i in range(rows):
        tile = Image.new("RGB", (2048, 256), INK)
        pen = ImageDraw.Draw(tile)

        def label(x, y, txt, size, ink, limit, anchor="mm", pen=pen):
            font = kr(2 * size)
            while font.getlength(txt) > 2 * limit:
                size -= 1
                font = kr(2 * size)
            pen.text((2 * x, 2 * y), txt, fill=ink, font=font, anchor=anchor)

        if i < 8:
            name, en = STATIONS[i % 4]
            reverse = i >= 4
            last = i == 3 or i == 4
            sign = "종점" if last else "강남역 방면" if reverse else "논현역 방면"
            hue = AMBER if last else MINT
            pen.rounded_rectangle((26, 25, 383, 231), radius=22, fill="#176abe")
            label(103, 62, "N42", 71, SILK, 151)
            label(235, 55, name, 64, SILK, 396, "lm")
            label(238, 96, en, 17, FOG, 391, "lm")
            label(827, 48, sign, 42, hue, 312)
            label(827, 93, "NIGHT   /   RIVERLINE", 17, FOG, 304)
            pen.line((1316, 48, 1316, 204), fill="#35516b", width=4)
        else:
            left, body, right, hue = NOTICES[i - 8]
            pen.rounded_rectangle((22, 31, 430, 225), radius=14, fill="#112e45")
            label(113, 63, left, 31, hue, 176)
            label(505, 61, body, 56, SILK, 515)
            pen.line((1578, 45, 1578, 204), fill="#35516b", width=4)
            label(899, 62, right, 41, hue, 183)
            pen.line((44, 230, 425, 230), fill=hue, width=5)
        im.paste(tile.resize((1024, 128), Image.Resampling.LANCZOS), (0, 128 * i))
    return im
