"""Counter documents and media. Reuse the shop artwork at handheld scale."""

from math import cos, pi, sin
from pathlib import Path

import numpy as np
from agency import trip
from lettering import album, face
from PIL import Image, ImageDraw
from press import cover

# The panels fit in the 512 x 3072 region retired from the road signs.
HERE = Path(__file__).resolve().parent
FORMS = {
    2: ("조제 확인", "야간 수령", "약사 확인", "자동 분류", "#23745f"),
    3: ("입주 심사", "임대차 계약", "소명 대기", "자동 배정", "#295484"),
    4: ("주문표", "서울 설렁탕", "따로 담기", "포장", "#99352a"),
    5: ("꽃 주문서", "유리꽃집", "이름 비공개", "축하", "#a44459"),
    6: ("치과 예약", "하늘치과", "진료 상담", "영상 동의", "#376398"),
    9: ("원두 기록", "해담 커피", "로스팅", "온도", "#744730"),
    11: ("이용 내역", "보관 0일", "녹음 허용", "결제", "#733955"),
    13: ("렌즈 주문", "한빛 안경", "맞춤 가공", "시력 검사", "#2e626e"),
    14: ("오늘의 식단", "고향식당", "동네 배식", "온기패스", "#ad592d"),
    15: ("수리 장부", "시간의 방", "유리 교체", "태엽", "#855136"),
}


def form(index):
    title, label, a, b, accent = FORMS[index]
    image = Image.new("RGB", (448, 644), accent)
    d = ImageDraw.Draw(image)
    d.line((26, 34, 422, 34), "#e0d7cc", 2)
    d.text((26, 87), title, font=face(51), fill="white", anchor="lm")
    d.text((422, 87), f"{index:02}/35", font=face(24), fill="#fff7db", anchor="rm")
    d.rectangle((22, 142, 426, 575), "#fff7dc")
    d.text((46, 197), label, font=face(34, "S"), anchor="lm", fill=accent)
    d.line((46, 245, 402, 245), accent, 3)
    for j, row in enumerate((a, b)):
        y = 290 + 68 * j
        d.rectangle((46, y - 16, 78, y + 16), outline=accent, width=3)
        if j == index % 2:
            d.line((50, y - 5, 66, y + 8, 84, y - 21), fill="#233c59", width=5)
        d.text((103, y), row, font=face(28, "R"), anchor="lm", fill=accent)
    for i in range(3):
        y = 430 + 41 * i
        d.line((48, y, 324 - i * 31, y), "#ac9b81", 2)
    d.ellipse((312, 432, 404, 524), outline="#bd5745", width=4)
    d.text((358, 478), "확인", font=face(24), fill="#bd5745", anchor="mm")
    d.text((23, 610), "SEOUL    /    2035", font=face(22), fill="#fff7db", anchor="lm")
    return image


def artwork(i):
    if i == 0:
        proofs = Image.open(HERE / "proofs.jpg").convert("RGB")
        photos = Image.new("RGB", (484, 610), "#312f31")
        for j, frame in enumerate((0, 2, 3, 5)):
            photos.paste(
                proofs.crop((frame * 224, 0, frame * 224 + 224, 288)),
                (12 + (j % 2) * 236, 12 + (j // 2) * 298),
            )
        return photos
    if i == 1:
        return album(11)
    if i in (7, 8):
        return cover(19 if i == 7 else 5)()
    if i == 10:
        return trip(2)()
    if i == 12:
        poster = Image.new("RGB", (448, 552), "#f6dfbb")
        d = ImageDraw.Draw(poster)
        for j, ink in enumerate(("#8c4072", "#de703b", "#0a7d98")):
            xy = [
                (224 + 147 * cos(k * pi / 24 + j), 312 + 96 * sin(k * pi / 12 - j))
                for k in range(49)
            ]
            d.line(xy, fill=ink, width=18, joint="curve")
        d.text(
            (224, 64), "을지 인쇄전", font=face(57, "S"), fill="#223447", anchor="mm"
        )
        d.text(
            (224, 487),
            "PRINT    SEOUL    2035",
            font=face(25),
            fill="#223447",
            anchor="mm",
        )
        return poster
    return form(i)


def sheet():
    image = Image.new("RGB", (512, 3072))
    for i in range(16):
        art = artwork(i).resize((240, 368), Image.Resampling.LANCZOS)
        cell = np.pad(np.asarray(art), ((8, 8), (8, 8), (0, 0)), mode="edge")
        image.paste(Image.fromarray(cell), ((i % 2) * 256, (i // 2) * 384))
    return image


if __name__ == "__main__":
    sheet().save(HERE.parents[1] / "Art/Folios.png")
