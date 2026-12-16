"""Bake three signboards to a small set of opaque gold leaf patches.

The letters follow the street-facing reading order at the three gates.
Only their shapes are baked. No font is loaded at game startup.
"""
import argparse
import os
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT = "/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc"
# Local axes face the passer-by, left-to-right and top-to-bottom.
SIGNS = {"Light": ["門化光"], "Rites": ["崇", "禮", "門"], "Benevolence": ["之興", "門仁"]}
CELL = 84


def board(rows, font):
    plate = Image.new("L", (len(rows[0]) * CELL, len(rows) * CELL))
    for j, row in enumerate(rows):
        for i, char in enumerate(row):
            ink = Image.new("L", (CELL * 6, CELL * 6))
            ImageDraw.Draw(ink).text(
                (CELL * 3, CELL * 3), char, fill=255, font=font, anchor="mm"
            )
            ink = ink.crop(ink.getbbox())
            glyph = ink.resize((CELL - 9, CELL - 8), Image.Resampling.LANCZOS)
            plate.paste(glyph, (i * CELL + 4, j * CELL + 4))
    return plate.point(lambda value: int(value > 94) * 255)


def patches(plate):
    # Open a strip on the first row of a stroke, close it when it changes.
    # Rectangles are half-open, with a shared edge and no duplicate pixels.
    active = {}
    for y in range(plate.height + 1):
        spans = {}
        left = None
        for x in range(plate.width + 1):
            if x < plate.width and y < plate.height and plate.getpixel((x, y)):
                if left is None:
                    left = x
            elif left is not None:
                spans[left, x] = active.pop((left, x), y)
                left = None
        for (x0, x1), y0 in active.items():
            yield x0, y0, x1, y
        active = spans


def bake():
    face = ImageFont.truetype(os.environ.get("SEOUL_GATE_FONT", FONT), CELL * 5, index=1)
    lines = [
        "// Baked by Tools/gate_letters.py from Noto Serif CJK KR Bold (OFL).",
        "// Each patch covers [left, right) by [top, bottom) in sign coordinates.",
        "// clang-format off",
    ]
    for name, rows in SIGNS.items():
        plate = board(rows, face)
        assert max(plate.size) <= 255
        proof = Image.new("L", plate.size)
        codes = []
        for x, y, u, v in patches(plate):
            assert proof.crop((x, y, u, v)).getbbox() is None
            proof.paste(255, (x, y, u, v))
            codes.append(f"0x{x:02x}{y:02x}{u:02x}{v:02x}u,")
        assert proof.tobytes() == plate.tobytes() and codes
        lines.append(f"inline constexpr uint32_t {name}[] = {{")
        for i in range(0, len(codes), 8):
            lines.append("    " + " ".join(codes[i : i + 8]))
        lines.append("};")
    lines.append("// clang-format on")
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    target = ROOT / "Source/SeoulPlay/PalaceScript.inl"
    source = bake()
    if args.check:
        if target.read_text(encoding="utf-8") != source:
            raise SystemExit("Signboard geometry has changed")
    else:
        target.write_text(source, encoding="utf-8")
