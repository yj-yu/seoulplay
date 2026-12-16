"""Check the shipped linear skin detail tile and its bilinear mip behaviour."""

import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools/cast"))
from epidermis import tissue


def check_tile():
    with Image.open(ROOT / "Art/Cast/Epidermis.png") as sheet:
        assert sheet.mode == "RGBA" and sheet.size == (1024, 1024)
        data = np.asarray(sheet)
    baked = np.asarray(tissue())
    # The last code point may differ with SIMD rounding in the Gaussian.
    assert np.max(abs(data.astype(np.int16) - baked)) <= 1
    field = data.astype(np.float32) / 255 - 0.5
    assert np.max(abs(field.mean(axis=(0, 1)))) < 0.004
    assert np.max((abs(field) > 0.499).mean(axis=(0, 1))) < 0.005
    # Across either periodic boundary the change should resemble a
    # typical internal row, not a seam or a duplicated edge strip.
    for axis in (0, 1):
        delta = abs(field - np.roll(field, 1, axis)).swapaxes(axis, 0)
        ratio = delta[0].mean(axis=0) / delta.mean(axis=(0, 1))
        assert np.all((0.62 < ratio) & (ratio < 1.4)), ratio
    # Average linear channels independently, as on the GPU. The A channel
    # is a blood supply field. Premultiplying RGB by A would bias the slope.
    detail = field.std(axis=(0, 1))
    assert np.all((0.065 < detail) & (detail < 0.21)), detail
    for i in range(7):
        size = 512 >> i
        field = field.reshape(size, 2, size, 2, 4).mean(axis=(1, 3))
        spread = field.std(axis=(0, 1))
        assert np.all(spread[:2] < detail[:2])
        assert spread[3] > spread[2] > spread[0]
        detail = spread
    assert np.max(detail[:2]) < 0.006 and detail[3] > 0.055
    print("Verified linear skin channels, seamless repeat and seven mip levels.")


if __name__ == "__main__":
    check_tile()
