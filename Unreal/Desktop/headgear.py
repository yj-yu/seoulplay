"""Fitted eyewear and work equipment in the shared face joint's local space."""

from math import cos, sin, tau

from safetywear import helmet
from surfaces import Surface, curve


def build(loft, capsule, ring, part, data):
    pivot = (0.039, 0, 1.552)
    ink = (31, 35, 41, 21)
    rubber = (21, 23, 29, 0)
    alloy = (96, 105, 113, 21)
    copper = (177, 116, 72, 21)

    mesh = Surface(data)

    def tube(points, shade, up=(0.0, 0.0, 1.0), sides=8):
        mesh.tube([p[:3] for p in points], shade, points[0][3], up, sides=sides)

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

        # A low-power convex lens is a separate translucent draw. The
        # frame still casts a distinct shadow across the bridge.
        for k in (-1, 1):

            def glass(i, j, shape=shape, h=h, k=k):
                angle, r = tau * i / 48, j / 7
                y = 0.026 * r * curve(cos(angle), shape)
                z = h * r * curve(sin(angle), shape)
                x = 0.112 - (y * y + z * z) / 0.294
                n = (1, y / 0.147, z / 0.147)
                return (x, 0.0335 * k + y, 0.0345 + z), (y / 0.026, z / h), n

            mesh.grid(48, 7, glass, (201, 233, 237, 22), flip=True)
        part(name + "Glass", pivot)

    # Oval padded band, inset drivers and brushed metal yokes.
    for shift in (-0.006, 0.006):
        tube(
            [
                (
                    shift - 0.008,
                    0.096 * cos(tau * i / 96),
                    0.032 + 0.145 * sin(tau * i / 96),
                    0.0071,
                )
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

    helmet(data, capsule, part, pivot)
    helmet(data, capsule, part, pivot, slim=True)
