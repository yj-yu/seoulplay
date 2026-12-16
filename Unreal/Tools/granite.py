"""Bake SeoulPlay's repeating 1.5625 m flamed grey granite.

The four channels are linear diffuse gain / 2, encoded east and south slopes
and dry roughness. The tile is continuous across each 500 m district seam.
Rebuild with numpy, scipy and Pillow. No external material libraries.
"""

from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree

SIDE = 1024


def quarry():
    rng = np.random.default_rng(20350419)
    y, x = np.indices((SIDE, SIDE), dtype=np.float32)

    def noise(sigma):
        data = rng.standard_normal((SIDE, SIDE), dtype=np.float32)
        if sigma:
            data = gaussian_filter(data, sigma, mode="wrap")
        return (data - data.mean()) / data.std()

    def flake(size):
        # Broken mineral boundaries at two scales. Domain warp and point
        # searches both wrap, including the shared corners of the normal map.
        count = round((SIDE / size) ** 2)
        sites = cKDTree(rng.uniform(0, SIDE, size=(count, 2)), boxsize=SIDE)
        q = np.dstack([p + size * (0.11 * noise(1) + 0.135 * noise(3)) for p in (x, y)])
        d, idx = sites.query(q, k=2, workers=2)
        ids = idx[..., 0]
        edge = np.clip(1 - (d[..., 1] - d[..., 0]) / 0.86, 0, 1)
        return rng.uniform(size=count)[ids], rng.normal(size=count)[ids], edge

    feldspar, tilt, seam = flake(6.1)
    mica, chip, splits = flake(2.65)
    quartz = (feldspar > 0.75).astype(float)
    black = np.maximum((feldspar < 0.125) * 0.82, (mica < 0.113) * 0.62)
    flake_height = quartz * 0.12 + tilt * 0.17 + chip * 0.136
    grain, saw, soot, bed = noise(0), noise(0.87), noise(5.2), noise(26)
    pits = np.clip((saw + 0.38 * chip - 1.54) * 1.1, 0, 1)
    relief = flake_height - 0.29 * pits + 0.075 * grain - 0.06 * seam - 0.04 * splits
    relief += 0.108 * saw + 0.21 * soot - 0.035 * black
    facing = gaussian_filter(relief, 0.55, mode="wrap")
    slopes = [
        0.5 + 0.25 * (np.roll(facing, 1, axis) - np.roll(facing, -1, axis))
        for axis in (1, 0)
    ]
    value = 1 + 0.158 * tilt + 0.242 * quartz + 0.102 * chip + 0.122 * grain
    value += 0.058 * saw + 0.089 * soot + 0.069 * bed + 0.07 * noise(63)
    value *= 1 - black * 0.88
    value *= 1 - 0.39 * pits - 0.064 * seam - 0.049 * splits
    roughness = (
        0.717
        - 0.12 * quartz
        - 0.067 * chip
        + 0.08 * grain
        + 0.114 * pits
        + 0.046 * soot
    )
    tile = np.dstack((value / (2 * value.mean()), *slopes, roughness))
    return np.uint8(np.clip(np.rint(tile * 255), 0, 255))


if __name__ == "__main__":
    Image.fromarray(quarry()).save(
        Path(__file__).resolve().parents[1] / "Art/Granite.png"
    )
