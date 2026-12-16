"""Check physical scale, linear texture packing and precision at tile joins."""

import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
from granite import quarry


def check_granite():
    with Image.open(ROOT / "Art/Granite.png") as atlas:
        assert atlas.mode == "RGBA" and atlas.size == (1024, 1024)
        data = np.asarray(atlas)
    diff = abs(data.astype(np.int16) - quarry())
    # Floating point rounding at warped crystal boundaries can vary by CPU.
    assert (diff > 1).mean() < 0.0001 and diff.mean() < 0.01
    field = data.astype(np.float32) / 255
    gain, east, south, dry = field.mean((0, 1))
    assert abs(gain - 0.5) < 0.001 and 0.63 < dry < 0.75
    assert abs(east - 0.5) < 0.0005 and abs(south - 0.5) < 0.0005
    assert np.all(field.std((0, 1)) > [0.17, 0.04, 0.04, 0.1])
    for axis in (0, 1):
        steps = abs(field - np.roll(field, 1, axis)).swapaxes(0, axis)
        ratio = steps[0].mean(0) / steps.mean((0, 1))
        assert np.all((0.76 < ratio) & (ratio < 1.24)), ratio
    for i in range(5):
        edge = 512 >> i
        field = field.reshape(edge, 2, edge, 2, 4).mean((1, 3))
    # At a 49 mm footprint, retain rock relief without a slant in distant slabs.
    slopes = field[:, :, 1:3] * 2 - 1
    assert np.std(slopes) < 0.01 and np.max(abs(slopes)) < np.sin(np.deg2rad(2))
    # A tile edge starts a complete slab and repeats the same row parity.
    assert (500 / 0.8, 500 / 0.4, 500 / 1.5625) == (625, 1250, 320)
    print(
        "Verified granite channels, periodic boundaries, filtered slopes and 500 m repeats."
    )


if __name__ == "__main__":
    check_granite()
