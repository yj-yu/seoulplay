"""Street-level shop windows and transport signage in the right half of the city atlas."""

import random
from PIL import Image, ImageDraw


def avenue(signs, shops, kr):
    atlas = Image.new("RGBA", (1024, 4096), "#17222b")
    atlas.paste(signs)
    rng = random.Random(2035)
    for row, (name, tone) in enumerate(shops):
        window = Image.new("RGB", (512, 192), "#131d27")
        d = ImageDraw.Draw(window)
        dining = row in (4, 9, 14, 15)
        lamp = "#ffe5b3" if dining else "#e2f8fa"
        d.polygon([(0, 8), (512, 8), (451, 44), (61, 44)], "#464648")
        d.polygon([(0, 192), (512, 192), (451, 138), (61, 138)], "#73685b")
        d.rectangle((61, 44, 451, 138), "#514033" if dining else "#425254")
        for x in range(24, 512, 64):
            d.line((x, 17, 256 + (x-256)*.79, 42), "#22242b", 3)
            d.line((x+8, 23, x+48, 23), lamp, 4)
            if dining:
                d.line((x, 18, x, 57), "#171a22", 2)
                d.ellipse((x-13, 53, x+13, 69), "#b57a42")
                d.ellipse((x-11, 62, x+11, 70), lamp)
                d.rectangle((x-22, 119, x+21, 154), "#7a513b")
                d.rectangle((x-26, 117, x+26, 122), "#eab97f")
            else:
                for y in (77, 104, 131):
                    for j in range(8):
                        left = x-28+j*7
                        color = rng.choice(["#925f48", "#d3ceb1", "#8daba7", "#deae66", "#503738", "#"+tone])
                        d.rectangle((left, y-rng.randint(8, 23), left+5, y), color)
                    d.rectangle((x-32, y, x+32, y+4), "#252934")
                    d.line((x-31, y, x+31, y), lamp)
        # A recessed entrance, an hours plaque, and reflected sky on the glazing.
        d.rectangle((205, 38, 308, 161), "#21323a")
        d.text((256, 63), name, font=kr(13), anchor="mm", fill=lamp)
        d.text((256, 86), "OPEN", font=kr(11), anchor="mm", fill=lamp)
        glass = ImageDraw.Draw(window, "RGBA")
        for x in (-50, 205, 325):
            glass.polygon([(x, 0), (x+90, 0), (x+21, 192), (x-69, 192)], "#97c4e634")
        for x in (4, 102, 193, 256, 319, 410, 508):
            d.line((x, 0, x, 192), "#131d24", 8)
            d.line((x+3, 0, x+3, 192), "#738183", 1)
        for x in (245, 267):
            d.line((x, 105, x, 134), "#d5cdbc", 3)
        d.rectangle((0, 0, 511, 8), "#222c34")
        d.rectangle((0, 164, 191, 192), "#232930")
        d.rectangle((321, 164, 511, 192), "#232930")
        d.rectangle((0, 182, 511, 192), "#171f23")
        atlas.paste(window, (512, row*192))
    d = ImageDraw.Draw(atlas)
    for i, (name, desc, color) in enumerate([
        ("중앙버스", "BUS ONLY", "#155994"),
        ("보행 우선", "SMART CROSSING", "#15554e"),
        ("도심 간선", "SEOUL  2035", "#244659"),
    ]):
        y = 3072 + i*128
        d.rounded_rectangle((518, y+5, 1017, y+122), 13, color, "#d9f3f2", 3)
        d.text((788, y+44), name, font=kr(49), anchor="mm", fill="white")
        d.text((788, y+94), desc, font=kr(23), anchor="mm", fill="#c9efec")
        d.line((590, y+29, 590, y+93), "#e1faf9", 10)
        d.line((557, y+62, 590, y+95, 623, y+62), "#e1faf9", 10)
        d.ellipse((893, y+21, 979, y+107), "white", "#e4453b", 8)
        d.text((936, y+62), "50", font=kr(39), anchor="mm", fill="#172530")
    # The last five rows below the transport panels are the noodle bar.
    d.rectangle((512, 3456, 1023, 3583), "#8b3528")
    d.text((768, 3505), "두  그릇", font=kr(58), anchor="mm", fill="#ffeccb")
    d.text((768, 3561), "강남역    /    심야 국수    /    2035", font=kr(19), anchor="mm", fill="#fed99c")
    for i, (title, detail, price) in enumerate([
        ("잔치국수", "멸치 육수   ·   달걀 고명", "2인   2,000원"),
        ("온기패스", "식사 시간과 동석자 기록", "2인   전액 지원"),
    ]):
        y = 3584 + i*256
        d.rectangle((512, y, 1023, y+255), "#752f25" if not i else "#133546")
        d.rounded_rectangle((523, y+10, 1011, y+245), 12, outline="#f4cd91", width=3)
        for j, (label, size) in enumerate([(title, 60), (detail, 33), (price, 37)]):
            d.text((768, y+65+j*67), label, font=kr(size), anchor="mm", fill="#ffe4bb")
    return atlas
