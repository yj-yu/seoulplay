"""Original Seoul 2035 transit markings for the mid-size low-floor fleet.
Run python3 Tools/night_letters.py with Pillow and Noto Sans CJK installed.
The rectangles are also used by Blender, which does not need Pillow.
"""

from pathlib import Path

SIZE = 2048
LINES = (
    ("N42", "은평", "을지로", "강남역", "EUNPYEONG    ›    EULJIRO    ›    GANGNAM STN", "#ffae47"),
    ("318", "마포", "서울역", "성수", "MAPO    ›    SEOUL STATION    ›    SEONGSU", "#a3eeae"),
    ("706", "망원", "여의도", "잠실", "MANGWON    ›    YEOUIDO    ›    JAMSIL", "#ffcd64"),
    ("N16", "노원", "종로", "신림", "NOWON    ›    JONGNO    ›    SILLIM", "#a4e8ff"),
)
FIELDS = {
    "route": (0, 0, 2048, 256),
    "number": (0, 0, 576, 256),
    "fleet": (0, 1024, 1344, 1280),
    "permit": (1344, 1024, 2048, 1280),
    "board": (0, 1280, 768, 1536),
    "leave": (768, 1280, 1536, 1536),
    "chair": (1536, 1280, 1792, 1536),
    "access": (1792, 1280, 2048, 1536),
    "model": (0, 1536, 1152, 1728),
    "call": (1152, 1536, 2048, 1728),
    "record": (0, 1728, 1344, 2048),
    "trim": (1344, 1728, 2048, 2048),
}


def paint():
    from PIL import Image, ImageDraw, ImageFont

    navy = "#0c1a2b"
    dark = "#05080d"
    cream = "#f1efe7"
    silver = "#d3e6ee"
    teal = "#32d4c4"
    blue = "#164b96"
    amber = "#ffc445"
    src = Path("/usr/share/fonts/opentype/noto")
    atlas = Image.new("RGB", (SIZE, SIZE), navy)
    canvas = ImageDraw.Draw(atlas)

    def field(key, color):
        x, y, w, h = FIELDS[key]
        canvas.rectangle((x, y, w - 1, h - 1), color)

    def words(x, y, value, size, ink, limit=4096, weight="Bold"):
        font = ImageFont.truetype(str(src / f"NotoSansCJK-{weight}.ttc"), size, index=1)
        l, t, r, b = canvas.textbbox((0, 0), value, font=font)
        tile = Image.new("RGBA", (r - l + 4, b - t + 4))
        ImageDraw.Draw(tile).text((2 - l, 2 - t), value, font=font, fill=ink)
        if tile.width > limit:
            tile = tile.resize((limit, tile.height), Image.Resampling.LANCZOS)
        atlas.paste(tile, (int(x - tile.width / 2), int(y - tile.height / 2)), tile)

    canvas.rectangle((0, 0, SIZE - 1, 1023), dark)
    for index, (number, first, via, last, english, ink) in enumerate(LINES):
        y = 256 * index
        words(288, y + 128, number, 222, ink, 497)
        canvas.rounded_rectangle((574, y + 37, 579, y + 219), 2, "#384540")
        for i, text in enumerate((first, via, last)):
            x = 813 + i * 473
            words(x, y + 93, text, 131, ink if i == 2 else cream, 372)
            if i != 2:
                canvas.line((x + 210, y + 53, x + 250, y + 93, x + 210, y + 133), ink, 14, "curve")
        words(1298, y + 203, english, 43, "#93cac3", 1294)

    field("fleet", cream)
    # Shared symbol: two river bends in negative space.
    for x in (55, 118):
        canvas.arc((x, 1068, x + 120, 1189), 194, 360, blue, 24)
        canvas.arc((x + 95, 1107, x + 215, 1228), 14, 180, blue, 24)
    words(825, 1152, "한강순환   /   SEOUL  E-LINE", 96, navy, 933)
    field("permit", amber)
    canvas.rounded_rectangle((1360, 1038, 2031, 1265), 19, outline=navy, width=8)
    words(1696, 1152, "서울 74사 2035", 115, "#161912", 602)

    for i, (ko, en, color) in enumerate((("승차", "BOARD", teal), ("하차", "EXIT", amber))):
        x = 768 * i
        y = 1408
        canvas.ellipse((x + 38, y - 78, x + 194, y + 78), color)
        u = x + 116
        s = 1 - i * 2
        canvas.line((u, y + s * 45, u, y - s * 42), navy, 16)
        canvas.line((u - 39, y, u, y - s * 42, u + 39, y), navy, 16, "curve")
        words(x + 352, y, ko, 113, cream)
        words(x + 597, y + 5, en, 57, color, 210)
    field("chair", blue)
    canvas.ellipse((1627, 1300, 1665, 1338), cream)
    canvas.arc((1581, 1370, 1717, 1506), -5, 248, cream, 15)
    canvas.line((1645, 1342, 1658, 1412, 1712, 1412, 1733, 1471, 1754, 1468), cream, 17, "curve")
    canvas.line((1651, 1376, 1701, 1376), cream, 12)
    field("access", navy)
    for r in (34, 62, 90):
        canvas.arc((1898 - r, 1408 - r, 1898 + r, 1408 + r), -64, 64, teal, 14)
    canvas.ellipse((1874, 1396, 1898, 1420), cream)
    words(576, 1632, "강   물     /     R I V E R L I N E     9 . 5", 71, silver, 1056)
    field("call", amber)
    words(1600, 1632, "문이 닫힙니다   STAND CLEAR", 62, navy, 820)
    field("record", "#102e47")
    for i in range(28):
        u = 43 + i * 12
        h = (9 + ((i * 37) % 67)) * (1 if 3 < i < 24 else 0.42)
        canvas.rounded_rectangle((u, 1888 - h, u + 6, 1888 + h), 3, teal)
    words(812, 1847, "발밑의 서울", 102, cream, 800)
    words(820, 1965, "해류 청음관  ㅣ  GANGNAM  SOUND  HALL", 39, "#90dedd", 835)
    field("trim", "#183a52")
    words(1696, 1857, "저상 전기버스", 76, cream, 604)
    words(1696, 1961, "100% ELECTRIC", 44, teal)
    atlas.save(Path(__file__).resolve().parents[1] / "Art" / "CoachAtlas.png", optimize=True)


if __name__ == "__main__":
    paint()
