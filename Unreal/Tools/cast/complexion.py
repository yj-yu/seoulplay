"""Tangent-space microrelief for the six face islands, aligned with Portrait.png."""

from pathlib import Path

import numpy as np
from dermis import REGION, folds
from materials import CELL, CUTS, FACE, ROOT, SIZE, hair_sheet
from PIL import Image
from scipy.ndimage import gaussian_filter


def surface_lobes(face, age, row, rng):
    # Preserve broad colour variation as pigmentation. Use only fine bands
    # for the relief, and avoid a ridge at the UV island boundary.
    base = np.asarray(face.convert("L"), dtype=np.float32) / 255.0
    small = gaussian_filter(base, 0.72)
    medium = gaussian_filter(base, 2.0)
    deep = gaussian_filter(base, 6.0)
    fine = (small - medium) * 2.25
    crease = (medium - deep) * (0.84 + age * 0.53)
    signal = np.clip(fine + crease, -0.18, 0.18)
    y, x = np.indices(base.shape, dtype=np.float32)
    mask = np.clip(np.minimum.reduce([x, y, x.max() - x, y.max() - y]) / 15.0, 0.0, 1.0)
    mask *= np.clip((deep - 0.08) * 5.0, 0.0, 1.0)
    # Vary pore spacing and local contrast. A slope of .04 corresponds
    # to a typical perturbation of about two degrees on the cheek.
    pores = rng.normal(size=base.shape).astype(np.float32)
    pores = gaussian_filter(pores, 0.51) - gaussian_filter(pores, 1.8)
    coarse = gaussian_filter(rng.normal(size=base.shape).astype(np.float32), 5.0)
    density = 0.034 + age * 0.007 + 0.018 * np.sin(29.0 * coarse)
    height = mask * (signal + pores * density)
    height[REGION] += folds(age, row)[0]
    dy, dx = np.gradient(height)
    # Atlas rows run downward. Author a green-up normal map. The Unreal
    # import path flips G, the OpenGL program changes the bitangent sign.
    n = np.stack([-dx, dy, np.ones_like(dx)], axis=2)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return Image.fromarray(np.rint((n * 0.5 + 0.5) * 255.0).clip(0, 255).astype("u1"))


def hair_normals(tile):
    """Soft cylindrical ridges, including the grain of the finer fibres."""
    color = np.asarray(tile.getchannel("R"), dtype=np.float32) / 255.0
    cover = np.asarray(tile.getchannel("A"), dtype=np.float32) / 255.0
    fine = gaussian_filter(color, 0.55)
    broad = gaussian_filter(color, 2.7)
    height = (fine * 1.6 + broad * 2.2) * np.clip(cover * 2.4, 0.0, 1.0)
    y, x = np.gradient(height)
    n = np.stack([-x, y, np.ones_like(y)], axis=2)
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return Image.fromarray(np.rint((n * 0.5 + 0.5) * 255.0).astype("u1"))


def bake(art: Path):
    rng = np.random.default_rng(203504)
    surface = Image.new("RGB", (SIZE, SIZE), (128, 128, 255))
    with Image.open(art / "Portrait.png") as source:
        for row in range(2):
            for age in range(3):
                x = age * CELL[0] + 2
                y = row * CELL[1] + 6
                region = source.crop((x, y, x + FACE[2] - FACE[0], y + FACE[3] - FACE[1]))
                surface.paste(surface_lobes(region, age, row, rng), (x, y))
        for cut in range(len(CUTS)):
            x, y = hair_sheet(cut)
            tile = source.crop((x, y, x + 928, y + 928))
            surface.paste(hair_normals(tile), (x, y))
    surface.save(art / "SkinNormal.png", compress_level=7)


if __name__ == "__main__":
    bake(ROOT / "Art/Cast")
