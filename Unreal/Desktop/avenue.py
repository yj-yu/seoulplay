"""Handheld documents, transport and noodle bar panels. Shop windows now use Art/Shoprooms.png."""

from PIL import Image, ImageDraw


def avenue(signs, kr, folios):
    atlas = Image.new("RGBA", (1024, 4096), "#17222b")
    atlas.paste(signs)
    if folios.size != (512, 3072):
        raise ValueError("Unexpected retail sheet size")
    atlas.paste(folios, (512, 0))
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
