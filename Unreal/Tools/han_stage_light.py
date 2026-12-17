"""Bake the Han River theatre's rib lights, benches and rail in local metres."""

import math

import numpy as np
from pavilion_light import ROOT, bake, extract, unit

SIZE = np.array([176, 92, 36], dtype=np.int32)
STEP = np.float32(0.2625)
START = np.array([-88 * STEP, -3.7, -0.53], dtype=np.float32)


def luminaires(triangles):
    lights = []
    for first, second in triangles[triangles["source"] != 0].reshape(-1, 2):
        a, b, c = first["p"]
        d = second["p"][2]
        assert np.array_equal(second["p"][:2], [a, c])
        mid = (a + b + c + d) * 0.25
        if abs(mid[0]) > 24 or mid[2] < 0.08:
            continue
        span = np.cross(b - a, d - a)
        area = np.linalg.norm(span)
        if area < 0.001:
            continue
        axis = unit(span)
        # Under the feathers, light leaves the diffuser from below.
        # Side lenses on the rail and benches shine inwards or outwards.
        if abs(axis[2]) > 0.47:
            if axis[2] > 0:
                axis *= -1
            strength = 14.9 if mid[2] > 4 else 6.1
        else:
            if mid[2] < 1.23 and (mid[1] < 0 or mid[1] > 19.0):
                axis *= -1 if (mid[1] - 8) * axis[1] > 0 else 1
            elif mid[2] < 0.46 and abs(mid[0]) < 10.0 and 4.3 < mid[1] < 9.2:
                axis *= -1 if (abs(mid[0]) - 6.58) * axis[0] * mid[0] < 0 else 1
            elif abs(mid[0] + 14.86) < 0.3:
                axis *= -1 if (mid[0] + 14.86) * axis[0] < 0 else 1
            strength = 6.6 if mid[2] > 0.51 else 4.75
        code = int(first["rgb"])
        tint = np.array([(code >> n) & 255 for n in (16, 8, 0)], dtype="f") / 255
        nx, ny = (max(1, math.ceil(np.linalg.norm(row) / 0.91)) for row in (b - a, d - a))
        power = tint**2.2 * strength * area / (math.pi * nx * ny)
        for i in range(nx):
            for j in range(ny):
                u, v = (i + 0.5) / nx, (j + 0.5) / ny
                point = (a + u * (b - a)) * (1 - v) + (d + u * (c - d)) * v
                lights.append((point + axis * 0.002, axis, power))
    return np.asarray(lights, "f")


if __name__ == "__main__":
    geom = extract("Tools/han_stage_geometry.cpp")
    field = bake(geom, samples=256, lamps=luminaires, size=SIZE, start=START, step=STEP)
    assert field.shape == (3, int(SIZE.prod()), 4)
    (ROOT / "Desktop/HanStage.vol").write_bytes(b"HST1" + field.tobytes())
