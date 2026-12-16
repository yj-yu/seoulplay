"""Build and check the two files used by HUD::text, including incremental builds."""

import os
import struct
from pathlib import Path

here = Path(__file__).resolve().parent
data = here / "data"
cell, columns = 64, 32


def kr(size):
    from PIL import ImageFont

    return ImageFont.truetype(
        os.environ.get("SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"),
        size,
        index=int(os.environ.get("SEOUL_FONT_INDEX", "1")),
    )


def characters():
    # Slot zero is always a space. HUD::text advances over it without drawing.
    chars = set(range(32, 127))
    sources = [p for ext in ("*.h", "*.cpp", "*.inl") for p in here.glob(ext)]
    for source in sources + [here.parent / "Source/SeoulPlay/Casebook.h"]:
        chars.update(ord(c) for c in source.read_text(encoding="utf8") if ord(c) > 127)
    return sorted(chars)


def size(count):
    return columns * cell, ((count + columns - 1) // columns) * cell


def bake():
    from PIL import Image, ImageDraw, ImageFont

    en = ImageFont.truetype(
        os.environ.get("LATIN_FONT", "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed-Bold.ttf"), 54
    )
    ko = kr(51)
    codes = characters()
    image = Image.new("L", size(len(codes)))
    draw = ImageDraw.Draw(image)
    table = bytearray()
    for i, code in enumerate(codes):
        c = chr(code)
        font = en if code < 127 else ko
        x, y = i % columns * cell, i // columns * cell
        draw.text((x + 32, y + 50), c, font=font, anchor="ms", fill=255)
        table.extend(struct.pack("<II", code, round(font.getlength(c))))
    data.mkdir(exist_ok=True)
    (data / "font.raw").write_bytes(struct.pack("<II", *image.size) + image.tobytes())
    (data / "glyphs.bin").write_bytes(table)


def check(folder=data):
    # Run before opening an output ZIP, even if the package step was invoked
    # separately. No font installation or image library is needed to check it.
    table = (folder / "glyphs.bin").read_bytes()
    bitmap = folder / "font.raw"
    remedy = "Run python3 Desktop/lettering.py from Unreal to rebuild the HUD font."
    if not table or len(table) % 8:
        raise ValueError(f"Truncated HUD glyph index. {remedy}")
    codes = [code for code, _ in struct.iter_unpack("<II", table)]
    expected = characters()
    if codes != expected:
        missing = "".join(map(chr, sorted(set(expected).difference(codes))))
        reason = f"Missing glyphs {missing}" if missing else "Stale HUD glyph index"
        raise ValueError(f"{reason}. {remedy}")
    w, h = size(len(codes))
    with bitmap.open("rb") as file:
        if file.read(8) != struct.pack("<II", w, h) or bitmap.stat().st_size != 8 + w * h:
            raise ValueError(f"Incorrect HUD font dimensions. {remedy}")


if __name__ == "__main__":
    bake()
    check()
