"""Check the two UV bands and the PNG-to-game byte path for all four trees."""

from pathlib import Path
from struct import pack

from PIL import Image


def check():
    root = Path(__file__).resolve().parents[1]
    with Image.open(root / "Art/SeoulTrees.png") as sheet:
        assert sheet.size == (2048, 2048) and sheet.mode == "RGBA"
        alpha = sheet.getchannel("A")
        for species in range(4):
            x = 512 * species
            for y in (0, 1024):
                coverage = alpha.crop((x, y, x + 512, y + 1024))
                left, top, right, bottom = coverage.getbbox()
                assert left >= 8 and right <= 504 and top >= 12 and bottom <= 1012
                # At the seam even if the visible tip is asymmetric, neither
                # the trunk nor the sprays may vanish from the mask.
                reduced = coverage.resize((32, 64), Image.Resampling.BOX)
                assert 100 < sum(reduced.histogram()[108:]) < 1580
                if y:
                    assert 0 < sum(coverage.crop((0, 960, 512, 966)).histogram()[108:]) < 280
        raw = root / "Desktop/data/trees.raw"
        if raw.exists():
            assert raw.read_bytes() == pack("<II", *sheet.size) + sheet.tobytes()
    print("Verified four branch masks and four skyline masks with UV gutters and filtered coverage")


if __name__ == "__main__":
    check()
