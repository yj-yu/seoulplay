"""Check the Korean HUD index and bitmap after baking, before a long play test."""

import struct
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Desktop"))
import lettering


def reject(folder, reason):
    try:
        lettering.check(folder)
    except ValueError as error:
        assert reason in str(error), error
    else:
        raise AssertionError(f"Invalid HUD data accepted: {reason}")


lettering.check()
index = (lettering.data / "glyphs.bin").read_bytes()
codes = [c for c, _ in struct.iter_unpack("<II", index)]
assert codes[0] == ord(" ")
bitmap = (lettering.data / "font.raw").read_bytes()
width, height = struct.unpack_from("<II", bitmap)
assert len(bitmap) == 8 + width * height
for c in "?돛":
    row, col = divmod(codes.index(ord(c)), lettering.columns)
    cell = lettering.cell
    start = 8 + row * cell * width + col * cell
    assert any(
        any(bitmap[i : i + cell]) for i in range(start, start + width * cell, width)
    ), f"Empty glyph {c}"

# Reproduce a pre-Jamsil installation. Removing one record need not
# change the dimensions of the bitmap, so checking row count alone fails.
with TemporaryDirectory() as tmp:
    path = Path(tmp)
    table = path / "glyphs.bin"
    (path / "font.raw").write_bytes(bitmap)
    i = 8 * codes.index(ord("돛"))
    table.write_bytes(index[:i] + index[i + 8 :])
    reject(path, "돛")
    table.write_bytes(index[:-1])
    reject(path, "Truncated")
    table.write_bytes(index)
    (path / "font.raw").write_bytes(bitmap[:-1])
    reject(path, "dimensions")

print(f"Verified {len(codes)} HUD glyphs, Jamsil guide, fallback and stale or incomplete font files")
