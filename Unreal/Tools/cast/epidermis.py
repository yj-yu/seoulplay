"""A periodic epidermal relief shared by the PC and Unreal face materials.

Each tile covers about 9 cm of cheek. R/G carry tangent slopes, B combines
occluded pores with changes in surface oil, and A is the perfusion field.
No lighting or demographic skin colour is baked into these linear channels.
"""

from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
from scipy.spatial import cKDTree


def tissue(size=1024):
    rng = np.random.default_rng(20350518)
    dim = (size, size)
    y, x = np.indices(dim, dtype=np.float32)

    def field(radius):
        values = gaussian_filter(
            rng.standard_normal(dim, dtype=np.float32), radius, mode="wrap"
        )
        return (values - values.mean()) / values.std()

    # Pores are small bowls with a raised shoulder. Vary both density and
    # size along the curving furrows between groups of flattened cells.
    density = np.clip(0.88 + 0.21 * field(18.0), 0.31, 1.39)
    points = rng.random((size * size // 102, 2)) * size
    lookup = cKDTree(points, boxsize=size)
    grid = np.stack((x + field(22.0) * 2.65, y + field(15.0) * 1.82), axis=-1)
    dist, index = lookup.query((grid.astype(float) % size), k=2)
    dist = dist.astype(np.float32)
    radius = rng.uniform(0.83, 2.26, len(points)).astype(np.float32)[index[:, :, 0]]
    r = dist[:, :, 0] / radius
    bowl = np.exp(-r * r)
    shoulder = np.exp(-4.2 * (r - 1.29) ** 2)
    pore = (bowl - 0.18 * shoulder) * density
    furrow = np.exp(-0.64 * (dist[:, :, 1] - dist[:, :, 0]) ** 2)
    furrow *= np.clip(0.64 + 0.29 * field(9.0), 0.0, 1.0)
    oil = 0.66 * field(8.4) + 0.53 * field(3.0) + 0.44 * field(26.0)
    blood = (
        0.59 * field(41.0) + 0.47 * field(16.3) + 0.45 * field(4.6) + 0.27 * field(1.34)
    )
    height = 0.032 * field(0.73) + 0.052 * field(2.1) + 0.11 * field(6.1)
    height -= 0.28 * pore + 0.122 * furrow

    def slope(axis):
        return 0.5 * (np.roll(height, -1, axis) - np.roll(height, 1, axis))

    # The atlas rows run down the image. Store green-up slopes as for
    # SkinNormal. Flip G in the shader for the Unreal tangent basis.
    cavity = 0.456 + 0.46 * pore + 0.134 * furrow - 0.104 * oil
    rgba = np.stack(
        (0.5 - 2.4 * slope(1), 0.5 + 2.4 * slope(0), cavity, 0.5 + 0.179 * blood), -1
    )
    return Image.fromarray(np.rint(np.clip(rgba, 0, 1) * 255).astype(np.uint8))


if __name__ == "__main__":
    art = Path(__file__).resolve().parents[2] / "Art/Cast"
    tissue().save(art / "Epidermis.png")
