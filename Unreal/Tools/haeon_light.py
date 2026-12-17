"""Rebuild the clinic's soft area lights, diffuse bounce and occlusion.

Run python3 Tools/haeon_light.py in Unreal. Uses the same offline Embree
pipeline as the Gangnam concourse. No ray-tracing SDK is needed to play.
"""

import math

import numpy as np
from pavilion_light import ROOT, bake, extract, unit

# Keep rows as wide as the concourse field so both can share one GL sampler.
SIZE = np.array([176, 92, 52], dtype=np.int32)
STEP = np.float32(1 / 7.5)
START = np.array([-11.2, -46 * STEP, -0.8], dtype=np.float32)


def panels(triangles):
    lamps = []
    faces = triangles[triangles["source"] != 0]
    for one, two in faces.reshape(-1, 2):
        p, q, r = one["p"]
        s = two["p"][2]
        u = q - p
        v = s - p
        area = np.cross(u, v)
        if np.linalg.norm(area) < 1e-6:
            continue
        normal = -unit(area)
        dye = int(one["rgb"])
        code = int(one["source"])
        middle = 0.25 * (p + q + r + s)
        if code > 0:
            # Average luminance of the control glass and the backlit plaques.
            flux = {24: (0.31, 0.42, 0.36), 25: (1.18, 1.02, 0.78), 40: (0.84, 0.81, 0.59)}.get(
                code, (0.15, 0.34, 0.32)
            )
        elif code == -2:
            flux = (3.16, 2.32, 1.43)
        else:
            # Flip the mirrored half of paired downlights towards the room.
            if abs(normal[2]) > 0.61:
                normal *= -1 if normal[2] > 0 else 1
            elif abs(normal[1]) > 0.8:
                normal *= -1 if middle[1] * normal[1] > 0 else 1
            elif normal[0] > 0.8:
                normal *= -1
            c = np.array([(dye >> k) & 255 for k in (16, 8, 0)], "f") / 255
            flux = c**2.2 * (5.8 if middle[2] > 2.7 else 3.25)
            if middle[2] < 1.12 and abs(middle[1]) < 0.45:
                continue  # radial inlay, not a luminaire
        a, b = [max(1, math.ceil(np.linalg.norm(edge) * 2.65)) for edge in (u, v)]
        power = np.array(flux) * np.linalg.norm(area) / (a * b * math.pi)
        for i in range(a):
            t = (i + 0.5) / a
            for j in range(b):
                h = (j + 0.5) / b
                center = (p + t * u) * (1.0 - h) + (s + t * (r - s)) * h
                lamps.append((center + normal * 0.0016, normal, power))
    return np.array(lamps, "f")


if __name__ == "__main__":
    shell = extract("Tools/haeon_geometry.cpp")
    print(len(shell), "triangles", flush=True)
    field = bake(shell, samples=256, lamps=panels, size=SIZE, start=START, step=STEP)
    assert field.shape == (3, int(SIZE.prod()), 4)
    (ROOT / "Desktop/Haeon.vol").write_bytes(b"HCL1" + field.tobytes())
