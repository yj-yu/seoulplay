"""Typeset the shopfronts in Korean. No live map imagery or logos."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import os, random

ART = Path(__file__).resolve().parents[1] / "Art"
FONT = os.environ.get("SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc")


def font(size):
    return ImageFont.truetype(FONT, size, index=int(os.environ.get("SEOUL_FONT_INDEX", 1)))


def label(img, rect, text, fill, s, stroke=0):
    x, y, w, h = rect
    f = font(s)
    buff = Image.new("RGBA", (max(10, int(f.getlength(text)) + 12), s * 2))
    ImageDraw.Draw(buff).text(
        (buff.width / 2, s), text, font=f, fill=fill, anchor="mm", stroke_width=stroke
    )
    buff = buff.crop(buff.getbbox())
    scale = min(w / buff.width, h / buff.height)
    size = (max(1, int(buff.width * scale)), max(1, int(buff.height * scale)))
    b = buff.resize(size, Image.Resampling.LANCZOS)
    img.paste(b, (int(x + (w - b.width) / 2), int(y + (h - b.height) / 2)), b)


SHOPS = [
    ("을 지 인 쇄", "명함   복사   제본     /     2 2 7 4   0 1 7 8", "#003054", "#c3ffff"),
    ("산호약국", "처방 조제    +    의약품", "#edf4db", "#126850"),
    ("충무로 사진관", "35 MM      /      FILM     &     PRINT", "#5f0907", "#ffeac0"),
    ("원 조   국 밥", "1968년부터    한결같은 맛", "#cb2e12", "#ffecd4"),
    ("청계전기", "전기 자재  |  수리  |  조명", "#062830", "#d8e1b5"),
    ("을지  레코드", "STEREO      /      SEOUL", "#160e32", "#ffa5ca"),
    ("다방     목련", "COFFEE      &      TEA", "#23140c", "#ffb864"),
    ("인 현 철 물", "공구   볼트   베어링     도소매", "#f3b826", "#1c2137"),
    ("낙원 노래연습장", "B1     /    24시 영업", "#200637", "#ff67bd"),
    ("동명 카메라", "중고매매     |     수리전문", "#0e1822", "#fafafa"),
    ("삼일상회", "식품  /  담배  /  주류", "#ddf1e1", "#123c78"),
    ("을지로극장", "오늘 상영    19:30   22:00", "#071219", "#ff7637"),
    ("을지로3가   ③", "Euljiro 3(sam)-ga", "#067a55", "#fffdef"),
    ("↑ 종로    시청 →", "Jongno      /      City Hall", "#004c42", "#f4f5ed"),
    ("← 을지로    동대문 →", "Eulji-ro         Dongdaemun", "#03476c", "#f4f5ed"),
    ("정  차  금  지", "주차금지   24시간 견인구역", "#501206", "#ffdc83"),
]


def make():
    ART.mkdir(exist_ok=True)
    img = Image.new("RGB", (4096, 2048))
    for i, (title, sub, bg, fg) in enumerate(SHOPS):
        x = (i % 4) * 1024
        y = i // 4 * 512
        board = Image.new("RGB", (1024, 256), bg)
        d = ImageDraw.Draw(board)
        d.rounded_rectangle((9, 9, 1014, 246), radius=15, outline=fg, width=3)
        label(board, (34, 32, 956, 128), title, fg, 144, 1)
        label(board, (37, 184, 950, 37), sub, fg, 44)
        img.paste(board, (x, y))
        upright = Image.new("RGB", (256, 1024), bg)
        d = ImageDraw.Draw(upright)
        d.rectangle((12, 12, 243, 1011), outline=fg, width=4)
        letters = title.replace(" ", "")[:6]
        for j, g in enumerate(letters):
            step = 940 / len(letters)
            label(upright, (36, 42 + j * step, 184, step * 0.82), g, fg, 184, 2)
        img.paste(upright.transpose(Image.Transpose.ROTATE_90), (x, y + 256))
    img.save(ART / "Neon.png")
    plate = Image.new("RGB", (672, 156), "#e9f0e5")
    ImageDraw.Draw(plate).rectangle((0, 0, 38, 156), fill="#075cad")
    label(plate, (47, 8, 611, 140), "37가 0301", "#101519", 128)
    plate.save(ART / "Plate.png")
    # Glazing atlas with warm office partitions, blinds and fluorescent strips.
    rand = random.Random(4703)
    img = Image.new("RGB", (2048, 2048), "#11141c")
    d = ImageDraw.Draw(img)
    for x in range(0, 2048, 256):
        for y in range(0, 2048, 128):
            col = (
                rand.choice([(255, 193, 119), (234, 219, 198), (167, 212, 236), (247, 144, 87)])
                if rand.random() < 0.36
                else (14, 25, 35)
            )

            def shade(t):
                return tuple(min(255, int(k * t)) for k in col)

            d.rectangle((x, y, x + 255, y + 127), fill=shade(0.69))
            d.rectangle((x, y, x + 255, y + 23), fill=shade(0.9))
            for j in range(3):
                d.rectangle((x + j * 83 + 11, y + 10, x + j * 83 + 72, y + 14), fill=shade(1.68))
            for j in range(18):
                u = x + rand.randrange(228)
                d.rectangle(
                    (u, y + rand.randrange(70, 105), u + rand.randrange(4, 28), y + 127),
                    fill=shade(0.12),
                )
            for n in range(rand.randrange(0, 17)):
                d.rectangle((x, y + 6 * n, x + 255, y + 6 * n + 3), fill=shade(0.44))
            for n in range(4):
                d.rectangle((x + 64 * n, y, x + 64 * n + 3, y + 127), fill="#091018")
            d.rectangle((x, y, x + 255, y + 127), outline="#091018", width=5)
    img.save(ART / "Office.png")
    # One replaceable art surface for the cinema billboard.
    img = Image.new("RGB", (1024, 1536), "#0a1927")
    d = ImageDraw.Draw(img)
    for y in range(1536):
        b = max(0, 1 - abs(y - 910) / 800)
        d.line((0, y, 1024, y), fill=(int(6 + b**2 * 226), int(27 + b * 66), int(52 + b * 34)))
    d.ellipse((220, 376, 804, 960), fill="#ffcca0")
    for band in range(5):
        x = -10
        while x < 1024:
            w = rand.randint(20, 108)
            y = 840 + band * 117 - rand.randint(18, 227)
            d.rectangle((x, y, x + w, 1536), fill=(75 - 15 * band, 55 - 9 * band, 70 - 10 * band))
            for k in range(32):
                px = x + rand.randrange(w)
                py = y + rand.randrange(255)
                d.rectangle((px, py, px + 3, py + 7), fill="#fab980")
            x += w
    label(img, (92, 98, 840, 119), "비 온 뒤의 서울", "#fcf5dc", 130)
    label(img, (164, 1342, 696, 72), "A F T E R     R A I N", "#f8ddb3", 76)
    img.save(ART / "Film.png")


if __name__ == "__main__":
    make()
