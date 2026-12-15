"""Fitted eyewear and work equipment in the shared face joint's local space."""

import struct
from math import cos, hypot, sin, tau


def build(loft, capsule, ring, part, data):
    pivot = (0.039, 0, 1.552)
    ink = (31, 35, 41, 21)
    rubber = (21, 23, 29, 0)
    alloy = (96, 105, 113, 21)
    copper = (177, 116, 72, 21)
    ceramic = (218, 215, 201, 21)

    def tube(points, shade, up=(0.0, 0.0, 1.0), sides=8):
        def unit(v):
            mag = hypot(*v)
            return [a / mag for a in v]

        def cross(a, b):
            return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]

        previous = []
        for i, p in enumerate(points):
            lo, hi = points[max(0, i - 1)], points[min(i + 1, len(points) - 1)]
            forward = unit([hi[k] - lo[k] for k in range(3)])
            axis = unit(cross(forward, up))
            up = unit(cross(axis, forward))
            row = []
            for j in range(sides):
                t = tau * j / sides
                n = [up[k] * cos(t) + axis[k] * sin(t) for k in range(3)]
                xyz = [p[k] + p[3] * n[k] for k in range(3)]
                row.append(struct.pack("<8f4B", *xyz, *n, j / sides, i / len(points), *shade))
            if previous:
                for j in range(sides):
                    for v in [previous[j - 1], previous[j], row[j], row[j], row[j - 1], previous[j - 1]]:
                        data.extend(v)
            previous = row

    # Three frame silhouettes, with the centre of each opening over the pupil.
    for name, metal, h, radius, shape in [
        ("Round", ink, 0.023, 0.00135, 1.0),
        ("Lens", copper, 0.018, 0.00122, 0.68),
        ("Specs", ink, 0.0195, 0.00165, 0.80),
    ]:
        for k in (-1, 1):
            ring(0.110, 0.0335 * k, 0.0345, 0.026, h, radius, metal, shape)
            tube(
                [
                    (0.110, 0.059 * k, 0.039, 0.0017),
                    (0.109, 0.066 * k, 0.039, 0.0018),
                    (0.100, 0.071 * k, 0.039, 0.0016),
                    (0.018, 0.077 * k, 0.038, 0.0014),
                    (-0.006, 0.077 * k, 0.036, 0.0016),
                    (-0.020, 0.078 * k, 0.019, 0.0021),
                ],
                metal,
            )
            capsule(alloy, 0.108, 0.065 * k, 0.039, 0.003, 0.0035, 0.002, 10)
            capsule(copper, 0.094, 0.072 * k, 0.039, 0.006, 0.0019, 0.0019, 8)
            capsule(alloy, 0.104, 0.009 * k, 0.032, 0.002, 0.0015, 0.004, 10)
        tube(
            [
                (0.110, -0.0095, 0.040, 0.0014),
                (0.111, -0.005, 0.042, 0.0012),
                (0.111, 0.005, 0.042, 0.0012),
                (0.110, 0.0095, 0.040, 0.0014),
            ],
            metal,
        )
        part(name, pivot)

    # Oval padded band, inset drivers and brushed metal yokes.
    for shift in (-0.006, 0.006):
        tube(
            [
                (shift - 0.008, 0.096 * cos(tau * i / 96), 0.032 + 0.145 * sin(tau * i / 96), 0.0071)
                for i in range(49)
            ],
            rubber,
            (1.0, 0.0, 0.0),
            12,
        )
    for k in (-1, 1):
        capsule(rubber, -0.002, 0.090 * k, 0.018, 0.044, 0.019, 0.056, 24)
        capsule(ink, -0.002, 0.102 * k, 0.018, 0.042, 0.017, 0.052, 24)
        capsule(alloy, -0.002, 0.111 * k, 0.018, 0.037, 0.009, 0.046, 24)
        capsule(ink, -0.002, 0.116 * k, 0.018, 0.032, 0.006, 0.040, 24)
        capsule(copper, -0.002, 0.122 * k, 0.018, 0.012, 0.0016, 0.012, 16)
        tube(
            [
                (-0.008, 0.091 * k, 0.088, 0.004),
                (-0.008, 0.103 * k, 0.071, 0.004),
                (-0.008, 0.104 * k, 0.056, 0.004),
            ],
            alloy,
            (1.0, 0.0, 0.0),
        )
    part("Phones", pivot)

    # The brim follows the brow. A liner closes the gap between temple and shell.
    amber = (230, 153, 53, 21)
    loft(
        rubber,
        [(0.064, 0.101, 0.097, -0.008), (0.071, 0.110, 0.100, -0.008), (0.082, 0.107, 0.097, -0.008)],
        sides=48,
    )
    loft(
        amber,
        [
            (0.066, 0.138, 0.106, 0.014),
            (0.070, 0.142, 0.107, 0.014),
            (0.077, 0.123, 0.107, -0.003),
            (0.083, 0.119, 0.105, -0.008),
            (0.095, 0.115, 0.102, -0.009),
            (0.121, 0.109, 0.096, -0.011),
            (0.146, 0.094, 0.086, -0.013),
            (0.163, 0.074, 0.066, -0.013),
            (0.175, 0.046, 0.040, -0.013),
            (0.181, 0.022, 0.016, -0.013),
            (0.182, 0, 0, -0.013),
        ],
        sides=48,
    )
    loft(ceramic, [(0.086, 0.118, 0.105, -0.008), (0.091, 0.117, 0.104, -0.008)], sides=48)
    for k in (-1, 1):
        for j in range(4):
            capsule(ink, -0.031 + 0.015 * j, 0.097 * k, 0.106, 0.005, 0.0032, 0.003, 10)
        capsule(ink, 0.015, 0.102 * k, 0.079, 0.011, 0.005, 0.015, 16)
        capsule(alloy, 0.015, 0.106 * k, 0.079, 0.005, 0.004, 0.005, 12)
    for y in (-0.032, 0.0, 0.032):
        t = 1 - abs(y)
        tube(
            [
                (-0.012 + 0.111 * t * cos(tau * i / 80), y, 0.089 + 0.094 * t * sin(tau * i / 80), 0.005)
                for i in range(1, 40)
            ],
            amber,
            (0.0, 1.0, 0.0),
        )
    part("Helmet", pivot)
