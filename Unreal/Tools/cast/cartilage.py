"""Nasal aperture, alar fold and philtrum in the original face chart.

Some of the weighted base targets flatten the underside of the nose almost
completely. Recess the two nasal floors at control-mesh resolution, before
subdivision and the visibility bake. Dimensions of the offsets are mm.
"""

import numpy as np
from landmarks import eye_frame
from materials import SKIN, texcoords


def chart(skin):
    mask = (skin.kind == SKIN) & (skin.source < len(skin.ids))
    grid = np.zeros((len(skin.ids), 2))
    grid[skin.source[mask]] = texcoords(SKIN, skin.coords[mask]) * 4096 - (0, 696.5)
    return grid


def relief(grid, height, look):
    down, cross = grid.T
    side = np.sign(cross)
    lateral = np.abs(cross)
    offsets = np.zeros((len(grid), 3))
    forward, out, up = offsets.T

    def patch(v, u, height, width):
        return np.exp(-(((down - v) / height) ** 2 + ((lateral - u) / width) ** 2))

    # Use the real depth of each side relative to the base of its rim.
    # The outer strip and the central septum stay outside the opening.
    for half in (-1, 1):
        active = side == half

        def level(v, mask=active):
            w = patch(v, 16.6, 1.85, 3.45) * mask
            return np.average(height, weights=w)

        floor = level(493) - 0.5 * (level(486) + level(500))
        depth = 4.36 + 0.69 * look.masculine + 0.48 * look.nose
        depth += 0.34 * half * look.asymmetry
        vertical = down - 493.25 - 0.117 * (lateral - 16)
        across = lateral - 16.82 - 0.083 * (down - 493)
        radius = (vertical / (4.93 - 0.33 * look.age)) ** 2
        radius += (across / (6.43 + 0.65 * look.nose)) ** 2
        lift = np.clip(depth - floor, 0, 5.4) * np.exp(-(radius**1.56))
        up += active * lift

    # Keep a bulbous moving wing above the opening. Roll the alar crease
    # towards the cheek as the surface turns towards the upper lip.
    wing = patch(483, 25.6, 9.2, 6.9)
    groove = patch(481, 32.3 - 0.0147 * (down - 483) ** 2, 11.0, 3.6)
    forward += 0.81 * wing - (0.72 + 0.19 * look.age) * groove
    out += 0.58 * wing - 0.26 * groove
    up -= 0.29 * patch(486, 17.3, 2.7, 9)
    # Define the middle channel between the philtral ridges. Blend out
    # before the moving upper lip seam and the moustache contact loops.
    forward += 0.39 * patch(515.4, 6.55, 10, 3.8) - 0.42 * patch(514.8, 0, 9, 4.5)
    fade = np.clip((535 - down) * 0.1, 0.0, 1.0)
    offsets *= (fade * fade * (3.0 - 2.0 * fade))[:, None]
    offsets[(down < 440) | (lateral > 52)] = 0.0
    out *= -side
    return offsets


def sculpt(archive, cage, skin, look):
    _, scale = eye_frame(archive, cage, look)
    mm = scale * 1000
    movement = relief(chart(skin), cage[skin.ids, 1] * mm, look)
    cage[skin.ids] += movement[:, [1, 2, 0]] / mm


def lining(skin, ao, look):
    # The broad skin diffusion kernel brightens deep pits. Reduce the
    # bounced light from the lining without darkening the cartilage rim.
    region = skin.kind == SKIN
    uv = texcoords(SKIN, skin.coords[region]) * 4096 - (0, 696.5)
    down, cross = uv.T
    lateral = np.abs(cross)
    h = (down - 493.6 - 0.103 * (lateral - 16)) / (5.0 - 0.27 * look.age)
    w = (lateral - 16.4 - 0.113 * (down - 493)) / (6.7 + 0.56 * look.nose)
    radius = h * h + w * w
    weight = np.clip((1.66 - radius) / 1.03, 0.0, 1.0)
    shaded = 1.0 - 0.734 * weight * weight * (3.0 - 2.0 * weight)
    local = ao[: len(region)]
    local[region] = np.maximum(29, np.rint(local[region] * shaded)).astype("u1")
