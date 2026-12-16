"""Original fascias in the same order as Metro::streetLevel."""

from math import cos, sin, tau

from lettering import face
from PIL import Image, ImageDraw, ImageFilter

# Korean name, second line, enamel, raised face, keyline and type.
SHOPS = (
    (
        "오후사진관",
        "O H U     /     P H O T O     S T U D I O",
        "#173544",
        "#F6E5C4",
        "#BD9D66",
        "S",
    ),
    (
        "빈티지 레코드",
        "V I N Y L    &    A U D I O      ·      S I N C E   1 9 8 7",
        "#4A2423",
        "#FFDC9A",
        "#CA8254",
        "S",
    ),
    (
        "미래약국",
        "처방 조제    ·    심야 상담    /    PHARMACY",
        "#006659",
        "#FBFFF5",
        "#A6EBD1",
        "B",
    ),
    (
        "중앙 부동산",
        "공인중개사사무소     /     02   0000   2035",
        "#205083",
        "#FAF3D9",
        "#D7A35C",
        "B",
    ),
    (
        "서울 설렁탕",
        "서울식 사골 육수    ·    SINCE  1976",
        "#772C21",
        "#FFE9BA",
        "#E6B673",
        "S",
    ),
    (
        "유리꽃집",
        "Y U R I      F L O W E R S     /     꽃과 화분",
        "#E9DCC1",
        "#753E37",
        "#A56157",
        "S",
    ),
    (
        "하늘치과",
        "H A N E U L     /     D E N T A L     C L I N I C",
        "#28455C",
        "#F1FFFF",
        "#90D8E1",
        "R",
    ),
    (
        "삼일문구",
        "문구   ·   사무 용품   ·   화방",
        "#CF641C",
        "#FFF0B9",
        "#572E2D",
        "B",
    ),
    (
        "남산서점",
        "헌책   ·   새책   /   NAMSAN   BOOKS",
        "#253831",
        "#F6E6CC",
        "#BDA074",
        "S",
    ),
    (
        "해담 커피",
        "H A E D A M      /      C O F F E E     R O A S T E R S",
        "#2D302F",
        "#E5D3B1",
        "#A67E5A",
        "R",
    ),
    (
        "한강 여행사",
        "H A N G A N G    T R A V E L     /     서울",
        "#194782",
        "#EBF5F4",
        "#73BADF",
        "B",
    ),
    (
        "노래연습장",
        "사 운 드   룸      ·      개 인 실   완 비",
        "#502340",
        "#F9CBAB",
        "#E88C73",
        "B",
    ),
    (
        "을지인쇄",
        "독립출판    ·    제본    ·    디지털 출력",
        "#124940",
        "#F2EACE",
        "#F2AB6D",
        "B",
    ),
    (
        "한빛 안경",
        "시력 검사     /     H A N B I T    O P T I C A L",
        "#1D313C",
        "#E0E8DC",
        "#DABA83",
        "R",
    ),
    (
        "고향식당",
        "가정식 백반    ·    매일 바뀌는 밥상",
        "#86382A",
        "#FFF1D5",
        "#DEA478",
        "S",
    ),
    (
        "시간의 방",
        "시계 수리     /     A T E L I E R    1 9 7 2",
        "#26292F",
        "#F3CE8B",
        "#B19770",
        "S",
    ),
)


def symbol(d, k, ink):
    def circle(x, y, r, fill=None, thick=6):
        d.ellipse((x - r, y - r, x + r, y + r), fill=fill, outline=ink, width=thick)

    def line(*pts, width=8):
        d.line(pts, fill=ink, width=width, joint="curve")

    if k in (0, 1, 15):
        circle(128, 128, 68)
        if k == 0:
            for j in range(6):
                a = tau * j / 6
                line(
                    (128 + 60 * cos(a), 128 + 60 * sin(a)),
                    (128 + 27 * cos(a + 1), 128 + 27 * sin(a + 1)),
                )
            circle(128, 128, 25)
        elif k == 1:
            circle(128, 128, 22)
            circle(128, 128, 6, ink)
            for r in (38, 48, 56):
                for offset in (0, 180):
                    d.arc(
                        (128 - r, 128 - r, 128 + r, 128 + r),
                        offset + 14,
                        offset + 81,
                        ink,
                        3,
                    )
        else:
            for j in range(12):
                a = tau * j / 12
                line(
                    (128 + 48 * cos(a), 128 + 48 * sin(a)),
                    (128 + 56 * cos(a), 128 + 56 * sin(a)),
                    width=4,
                )
            line((96, 105), (128, 128), (162, 82))
    elif k == 2:
        for rect in ((68, 109, 188, 147), (109, 68, 147, 188)):
            d.rounded_rectangle(rect, 4, fill=ink)
    elif k in (3, 8):
        for side in (-1, 1):
            x = 128 + side * 66
            if k == 3:
                line(
                    (x - 9 * side, 121),
                    (x - 9 * side, 184),
                    (128, 184),
                    (128, 136),
                    (128 + side * 21, 136),
                    (128 + side * 21, 180),
                )
                line((x + 12 * side, 129), (128, 72))
            else:
                line((128, 101), (x, 78), (x, 161), (128, 180), (128, 101))
                line((x - 14 * side, 110), (128 + 16 * side, 121), width=4)
    elif k == 5:
        circle(128, 128, 16, ink)
        for j in range(6):
            circle(128 + 42 * cos(tau * j / 6), 128 + 42 * sin(tau * j / 6), 21)
    elif k in (4, 9, 14):
        d.arc((71, 81, 185, 180), 0, 180, ink, 8)
        line((69, 130), (187, 130))
        line((94, 185), (162, 185), width=6)
        if k == 9:
            d.arc((158, 124, 203, 157), -99, 88, ink, 6)
        for x in (106, 128, 150):
            line((x, 116), (x - 5, 103), (x + 3, 93), (x, 77), width=5)
    elif k == 13:
        for side in (-1, 1):
            circle(128 + side * 41, 128, 32)
            line((128 + side * 72, 118), (128 + side * 83, 118))
        line((119, 118), (137, 118))
    elif k == 6:
        p = [
            (128, 89),
            (96, 75),
            (77, 97),
            (86, 131),
            (105, 184),
            (117, 180),
            (128, 140),
        ]
        line(*(p + [(256 - x, y) for x, y in reversed(p)]))
    elif k in (7, 11, 12):
        for i in range(7):
            h = [25, 46, 38, 63, 32, 54, 21][i] if k == 11 else 44 + 6 * (i % 3)
            x = 68 + 20 * i
            line((x, 128 - h), (x, 128 + h), width=11 if k != 12 else 6)
            if k == 7:
                d.polygon(((x - 6, 120 - h), (x + 6, 120 - h), (x, 104 - h)), ink)
    else:
        d.polygon(
            ((53, 104), (203, 66), (159, 192), (131, 140), (179, 87), (115, 128)), ink
        )


def fascia(index):
    title, sub, paper, pigment, keyline, style = SHOPS[index]
    panel = Image.new("RGB", (1024, 256), paper)
    d = ImageDraw.Draw(panel)
    if style == "S":
        for inset, width in ((17, 3), (25, 1)):
            d.rectangle(
                (inset, inset, 1023 - inset, 255 - inset), outline=keyline, width=width
            )
    else:
        d.line((31, 226, 993, 226), keyline, 3)
    d.line((247, 58, 247, 193), keyline, 2)
    # Reserve a clean margin for the aluminium returns and a small penumbra
    # under the raised Hangul letters.
    letters = Image.new("L", panel.size)
    d = ImageDraw.Draw(letters)
    symbol(d, index, 255)
    caption = face(121, style)
    if caption.getlength(title) > 683:
        caption = face(int(121 * 683 / caption.getlength(title)), style)
    d.text((617, 95), title, fill=255, font=caption, anchor="mm")
    trim = Image.new("L", panel.size)
    d = ImageDraw.Draw(trim)
    d.text((617, 189), sub, fill=255, font=face(25), anchor="mm")
    shadow = Image.new("L", panel.size)
    shadow.paste(letters, (5, 9))
    panel.paste(
        "#191815", (0, 0, *panel.size), shadow.filter(ImageFilter.GaussianBlur(6))
    )
    shadow.paste(letters, (1, 4))
    panel.paste(keyline, (0, 0, *panel.size), shadow)
    panel.paste(pigment, (0, 0, *panel.size), letters)
    panel.paste(pigment, (0, 0, *panel.size), trim)
    return panel
