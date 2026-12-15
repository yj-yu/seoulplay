"""Local height and contraction masks for the six face materials.

The source island is laid out on its side. Measurements below are in the
original pixel grid, before the island is offset into the atlas. Wrinkles
are shallow folds with raised edges and taper away towards the temples.
"""

import numpy as np
from scipy.ndimage import gaussian_filter

REGION = (slice(500, 880), slice(245, 645))


def folds(age, row):
    rng = np.random.default_rng(2041 + age + row * 5)
    cross, down = np.mgrid[500:880, 245:645].astype("f")
    cross -= 690.5
    down += 2
    far = abs(cross)
    grain = gaussian_filter(rng.normal(size=far.shape).astype("f"), 1.65)
    pressure = np.zeros_like(far)
    height = np.zeros_like(far)

    def furrow(distance, scale, envelope, amplitude, active=False):
        depth = distance / scale + grain * 0.34
        ridge = np.exp(-(depth**2))
        profile = ridge - 0.33 * np.exp(-((depth * 0.4) ** 2))
        height[:] -= amplitude * profile * envelope * (1 + 0.54 * grain)
        if active:
            pressure[:] = np.maximum(pressure, envelope * ridge)

    def ease(distance):
        return np.maximum(0.0, 1.0 - distance * distance) ** 2

    # Upper fold and infraorbital contour follow the measured opening.
    lateral = (far - 70) / 20
    top = 395 - lateral * 2 + 6.8 * lateral**2
    low = 431 + lateral - 6.4 * lateral**2
    furrow(down - top, 1.36, ease(lateral), 0.124)
    furrow(down - low, 1.68, ease(lateral * 0.84), 0.040 + age * 0.046, True)
    furrow(down - low - 7.7, 1.27, ease(lateral * 0.86), age * 0.036)
    for k in range(4):
        dx = far - 87
        slope = (-0.44 + 0.385 * k) + rng.uniform(-0.06, 0.06)
        y = 404 + k * 2 + dx * slope + np.sin(dx * 0.28 + k + row) * 0.77
        furrow(down - y, 1.08 + 0.13 * k, ease((dx - 12) / 16), 0.012 + 0.07 * age, True)

    # Three discontinuous forehead lines, two vertical folds between brows.
    for k in range(3):
        y = 304 + k * 19 + rng.uniform(-3, 3) - 0.00037 * cross**2
        y += np.cos(0.061 * cross + k * 1.3 + row) * 2.1 + np.sin(0.17 * cross) * 0.59
        mask = ease((cross + rng.uniform(-12, 12)) / (107 - 5 * k))
        furrow(down - y, 1.45, mask, 0.013 + 0.068 * age, True)
    furrow(far - 8 + (down - 371) * 0.17, 1.94, ease((down - 369) / 23), age * 0.052)

    # Cheek-to-mouth fold and short, divergent lines along the lip.
    t = (down - 480) / 80
    x = 25.5 + t * (72.2 - 42 * t) + row * 1.8
    furrow(far - x, 2.89, ease((t - 0.57) / 0.59), 0.038 + 0.11 * age, True)
    furrow(far - x - 4.8, 1.33, ease((t - 0.74) / 0.42), age * 0.053)
    for k in range(-9, 10):
        line = k * (3.34 + 0.019 * (down - 553))
        line += 0.68 * np.sin(down * 0.25 + k * 5.31) + rng.uniform(-0.66, 0.66)
        width = rng.uniform(0.62, 1.3)
        mask = ease((down - 556) / (32 - abs(k))) * ease(far / 43)
        furrow(cross - line, width, mask, rng.uniform(0.021, 0.082), True)
    return height, pressure


def pigment(pixels, age, row):
    elevation, pull = folds(age, row)
    rgb = pixels[REGION][:, :, :3]
    shadow = np.minimum(elevation, 0) * (0.29 + age * 0.073)
    rgb[:] = np.rint(rgb * (1 + shadow[:, :, None])).clip(0, 255).astype("u1")
    # Opaque skin is never cut out. Preserve a floor above the shadow pass
    # mask threshold. Only the close portrait shader interprets this data.
    pixels[REGION][:, :, 3] = np.rint(255 - 110 * pull).astype("u1")
