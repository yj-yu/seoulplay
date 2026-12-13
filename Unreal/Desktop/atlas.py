"""Bake the Korean glyph set, sign material and existing textures for the native build."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import os, struct

here = Path(__file__).resolve().parent
out = here / "data"
out.mkdir(exist_ok=True)


def save(im, name):
    (out / (name + ".raw")).write_bytes(struct.pack("<II", *im.size) + im.tobytes())


for key in ("SeoulWall", "SeoulOffice", "Plate", "SeoulMap"):
    save(Image.open(here.parent / "Art" / (key + ".png")).convert("RGBA"), key)
save(Image.open(here.parents[1] / "assets/asphalt_02_Diffuse.jpg").convert("RGBA"), "asphalt")


def kr(size):
    return ImageFont.truetype(
        os.environ.get("SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"),
        size,
        index=int(os.environ.get("SEOUL_FONT_INDEX", 1)),
    )


shops = [
    ("오후사진관", "193c4c"),
    ("빈티지 레코드", "603642"),
    ("미래약국", "037e77"),
    ("중앙 부동산", "17478a"),
    ("서울 설렁탕", "942e27"),
    ("유리꽃집", "c66353"),
    ("하늘치과", "345588"),
    ("삼일문구", "e87e1b"),
    ("남산서점", "382e34"),
    ("해담 커피", "222a30"),
    ("한강 여행사", "144883"),
    ("노래연습장", "742159"),
    ("을지인쇄", "147165"),
    ("한빛 안경", "14415a"),
    ("고향식당", "8a272a"),
    ("시간의 방", "323842"),
]
img = Image.new("RGBA", (512, 2048))
draw = ImageDraw.Draw(img)
for i, (name, tone) in enumerate(shops):
    y = i * 128
    draw.rectangle((0, y, 512, y + 127), "#" + tone)
    draw.line((20, y + 11, 492, y + 11), fill="white", width=2)
    draw.text((256, y + 60), name, font=kr(65), anchor="mm", fill="#fff1d5")
save(img, "signs")
en = ImageFont.truetype(
    os.environ.get("LATIN_FONT", "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf"), 54
)
ko = kr(51)
chars = set(chr(c) for c in range(32, 127))
for file in list(here.glob("*.h")) + list(here.glob("*.cpp")):
    chars.update(c for c in file.read_text(encoding="utf8") if ord(c) > 127)
img = Image.new("L", (2048, 64 * ((len(chars) + 31) // 32)))
draw = ImageDraw.Draw(img)
with (out / "glyphs.bin").open("wb") as file:
    for i, c in enumerate(sorted(chars)):
        f = en if ord(c) < 127 else ko
        x = i % 32 * 64
        y = i // 32 * 64
        draw.text((x + 32, y + 50), c, font=f, anchor="ms", fill=255)
        file.write(struct.pack("<II", ord(c), round(f.getlength(c))))
save(img, "font")
from foliage import grove

save(grove(), "trees")
