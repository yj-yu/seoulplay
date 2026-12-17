"""Pixel contract for the sixteen retail cells shared by Windows and Unreal."""

from hashlib import sha256
from pathlib import Path
from struct import pack

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
BANDS = {
    "rear": (0, 0, 1024, 384),
    "counter": (0, 384, 1024, 384),
    "near": (0, 768, 1024, 384),
    "left": (0, 1152, 512, 320),
    "right": (512, 1152, 512, 320),
    "floor": (0, 1472, 512, 320),
    "roof": (512, 1472, 512, 320),
    "fascia": (0, 1792, 1024, 256),
}


def check_shoprooms():
    digests = set()
    with Image.open(ROOT / "Art/Shoprooms.png") as image:
        assert image.size == (4096, 8192) and image.mode == "RGBA"
        data = np.asarray(image)
    for index in range(16):
        x, y = index % 4 * 1024, index // 4 * 2048
        for role, (u, v, w, h) in BANDS.items():
            pixels = data[y + v : y + v + h, x + u : x + u + w]
            label = (index, role)
            for axis in (0, 1):
                scan = pixels.swapaxes(0, axis)
                assert (scan[:8] == scan[8]).all(), label
                assert (scan[-8:] == scan[-9]).all(), label
            rgb = pixels[:, :, :3]
            alpha = pixels[:, :, 3]
            if role in {"counter", "near"}:
                assert 0.005 < alpha.mean() / 255 < 0.99, label
                assert (rgb <= alpha[..., None]).all(), label
            else:
                assert alpha.min() == 255, label
            if role in {"rear", "counter", "near", "fascia"}:
                assert rgb.std() > 5, label
                signature = sha256(pixels.tobytes()).digest()
                assert signature not in digests, label
                digests.add(signature)
    print("Verified 128 padded cells, cutout alpha and 16 distinct sets and signs.")

    with Image.open(ROOT / "Art/Folios.png") as paper:
        assert paper.size == (512, 3072) and paper.mode == "RGB"
        proofs = np.asarray(paper.convert("RGBA"))
        ids = {
            sha256(proofs[y : y + 384, x : x + 256].tobytes()).digest()
            for y in range(0, 3072, 384)
            for x in range(0, 512, 256)
        }
        assert len(ids) == 16
    signs = ROOT / "Desktop/data/signs.raw"
    if signs.exists():
        with signs.open("rb") as stream:
            assert stream.read(8) == pack("<II", 2048, 4096)
            for row in proofs:
                assert stream.read(2048 * 4)[512 * 4 : 1024 * 4] == row.tobytes()
        print("Verified all sixteen handouts in the street atlas.")

    # Desktop/data is generated locally. Verify its exact GPU upload order
    # when following the build instructions or testing a staged binary.
    path = ROOT / "Desktop/data/Shoprooms.raw"
    if path.exists():
        with path.open("rb") as raw:
            assert raw.read(8) == pack("<II", 4096, 8192)
            for rows in np.split(data, 32):
                assert raw.read(rows.nbytes) == rows.tobytes()
            assert not raw.read(1)
        print("Windows upload and Unreal source atlas match byte for byte.")


def check_boards():
    with Image.open(ROOT / "Art/QuarterSigns.png") as sheet:
        assert sheet.size == (2048, 4096) and sheet.mode == "RGB"
        cards = np.asarray(sheet.convert("RGBA"))
    regions = set()
    for left, top, width, height, cols, count in (
        (0, 0, 128, 512, 16, 32),
        (0, 1024, 512, 128, 4, 16),
        (0, 1536, 128, 128, 8, 32),
        (1024, 1536, 512, 128, 2, 8),
        (0, 2048, 1024, 256, 2, 8),
        (0, 3072, 256, 1024, 8, 8),
    ):
        for index in range(count):
            x = left + index % cols * width
            y = top + index // cols * height
            cell = cards[y : y + height, x : x + width]
            assert cell.shape == (height, width, 4)
            for axis in (0, 1):
                rows = cell.swapaxes(0, axis)
                assert (rows[:5] == rows[0, 0]).all()
                assert (rows[-5:] == rows[0, 0]).all()
            assert cell[:, :, :3].std() > 20
            regions.add(sha256(cell.tobytes()).digest())
    assert len(regions) == 104
    path = ROOT / "Desktop/data/QuarterSigns.raw"
    if path.exists():
        with path.open("rb") as raw:
            assert raw.read(8) == pack("<II", 2048, 4096)
            assert raw.read() == cards.tobytes()
    print("Verified 104 unique ads, lettering and pictogram cells with five texels of padding.")


def check_stops():
    with Image.open(ROOT / "Art/NightStops.png") as sheet:
        assert sheet.size == (2048, 4096) and sheet.mode == "RGB"
        pixels = np.asarray(sheet.convert("RGBA"))
    designs = set()
    for top, width, height, cols, count in (
        (0, 1024, 192, 2, 8),
        (768, 512, 384, 4, 8),
        (1536, 512, 256, 4, 8),
        (2048, 2048, 256, 1, 4),
        (3072, 512, 128, 4, 8),
        (3328, 512, 256, 4, 4),
        (3584, 512, 512, 4, 4),
    ):
        for i in range(count):
            x, y = width * (i % cols), top + height * (i // cols)
            rect = pixels[y : y + height, x : x + width]
            assert rect.shape == (height, width, 4)
            assert rect[:, :, :3].std() > 20
            for axis in (0, 1):
                rows = rect.swapaxes(0, axis)
                assert (rows[:5] == rows[0, 0]).all()
                assert (rows[-5:] == rows[0, 0]).all()
            designs.add(sha256(rect.tobytes()).digest())
    assert len(designs) == 44
    path = ROOT / "Desktop/data/NightStops.raw"
    if path.exists():
        with path.open("rb") as raw:
            assert raw.read(8) == pack("<II", 2048, 4096)
            assert raw.read() == pixels.tobytes()
    print("Verified 24 N42 transit panels and 20 Haeon Clinic panels, including gutters.")


if __name__ == "__main__":
    check_stops()
    check_boards()
    check_shoprooms()
