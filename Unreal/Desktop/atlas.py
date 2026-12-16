"""Bake the Korean glyph set, sign material and existing textures for the native build."""

import os
import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
from exhibition import signage
from airwave import air_sign
from prints import print_roll
from avenue import avenue
from seoul_art import civic_atlas

here = Path(__file__).resolve().parent
out = here / "data"
out.mkdir(exist_ok=True)


def save(im, name):
    (out / (name + ".raw")).write_bytes(struct.pack("<II", *im.size) + im.tobytes())


for piece in ("Portrait", "SkinNormal", "Epidermis", "Cloth", "ClothNormal", "Transit"):
    save(Image.open(here.parent / "Art/Cast" / (piece + ".png")).convert("RGBA"), piece)

for key in ("SeoulWall", "SeoulOffice", "Plate", "SeoulMap", "Granite", "Shoprooms"):
    save(Image.open(here.parent / "Art" / (key + ".png")).convert("RGBA"), key)
save(Image.open(here.parents[1] / "assets/asphalt_02_Diffuse.jpg").convert("RGBA"), "asphalt")


save(Image.open(here.parents[1] / "assets/asphalt_02_nor_gl.jpg").convert("RGBA"), "roadNormal")
save(Image.open(here.parent / "Art/PhoneHud.png").getchannel("A"), "phone")


def kr(size):
    return ImageFont.truetype(
        os.environ.get("SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"),
        size,
        index=int(os.environ.get("SEOUL_FONT_INDEX", "1")),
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
img = Image.new("RGBA", (512, 4096))
draw = ImageDraw.Draw(img)
for i, (name, tone) in enumerate(shops):
    y = i * 128
    draw.rectangle((0, y, 512, y + 127), "#" + tone)
    draw.line((20, y + 11, 492, y + 11), fill="white", width=2)
    draw.text((256, y + 60), name, font=kr(65), anchor="mm", fill="#fff1d5")
for i, (name, english) in enumerate(
    [
        ("광화문", "Gwanghwamun"),
        ("을지로3가", "Euljiro 3-ga"),
        ("한남대교", "Hannam Bridge"),
        ("강남역", "Gangnam Station"),
        ("여의도", "Yeouido"),
        ("홍대입구", "Hongik Univ."),
        ("잠실역", "Jamsil Station"),
        ("성수", "Seongsu"),
        ("동대문", "Dongdaemun"),
    ]
):
    y = (i + 16) * 128
    draw.rectangle((0, y, 511, y + 127), "#103665")
    draw.rounded_rectangle(
        (6, y + 5, 505, y + 122), radius=12, fill="#155ca0", outline="#e3edff", width=4
    )
    draw.text((256, y + 36), name, font=kr(57), anchor="mm", fill="white")
    draw.text((256, y + 92), english, font=kr(29), anchor="mm", fill="white")
    for x in [22, 473]:
        draw.rectangle((x, y + 23, x + 16, y + 105), fill="#65c9ff")
for i,(name,tag,tone) in enumerate([
    ("서울  2035","HAN SYSTEMS","#96c0ce"),("입주 판정 AI","HAN   /   HOUSING","#edc892"),
    ("로봇 택배","D-07   /   LOGISTICS","#aabdd2"),("의수 정비소","REPAIR   /   24H","#edb783"),
    ("청람개발","CHEONGRAM","#a9d1be"),("서울 모터스","ELECTRIC","#bddfff"),
    ("서울  2035","SKYLINE    /    GT","#bedadd")]):
    y=(25+i)*128
    draw.rectangle((0,y,511,y+127),"#09152a")
    draw.rectangle((0,y,511,y+5),tone)
    draw.rectangle((0,y+122,511,y+127),tone)
    for k in range(3):
        x=21+k*13
        draw.polygon([(x,y+91),(x+16,y+33),(x+23,y+33),(x+7,y+91)],fill=tone)
    draw.text((277,y+46),name,font=kr(47),anchor="mm",fill="white")
    draw.text((277,y+94),tag,font=kr(24),anchor="mm",fill=tone)
with Image.open(here.parent / "Art/Folios.png") as folios:
    save(civic_atlas(avenue(img, kr, folios), kr), "signs")
# Bilingual line IDs and large Hangul destinations on the carriage end walls.
stations = (
    "관악구 강남구 서초구 송파구 영등포구 용산구 종로구 중구 마포구 성동구 동작구 광진구 "
    "동대문구 노원구 서대문구 성북구 강서구 구로구 금천구 양천구 은평구 강북구 도봉구 중랑구 강동구"
).split()
rail = Image.new("RGBA", (512, 128 * len(stations)), "#07181c")
draw = ImageDraw.Draw(rail)
for i, station in enumerate(stations):
    y = 128 * i
    draw.rounded_rectangle((16, y + 17, 110, y + 111), 45, "#84ebc9")
    draw.text((63, y + 61), f"{i+1:02d}", font=kr(42), anchor="mm", fill="#132433")
    draw.text((133, y + 36), "사잇선    /    SAIT   LINE", font=kr(24), anchor="lm", fill="#84ebc9")
    draw.text((131, y + 83), station, font=kr(54), anchor="lm", fill="white")
    draw.text((466, y + 67), "→", font=kr(61), anchor="mm", fill="#ffbe65")
save(signage(kr), "gallery")
save(air_sign(kr), "airwave")
save(rail, "rail")
save(print_roll(), "prints")
en = ImageFont.truetype(
    os.environ.get("LATIN_FONT", "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf"), 54
)
ko = kr(51)
chars = {chr(c) for c in range(32, 127)}
sources = [file for ext in ("*.h", "*.cpp", "*.inl") for file in here.glob(ext)]
for file in sources + [here.parent / "Source/SeoulPlay/Casebook.h"]:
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
