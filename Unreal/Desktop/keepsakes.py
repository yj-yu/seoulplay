"""Player accessories. Distances are in metres relative to the parent joint."""

import struct
from math import cos, sin, tau


def build(loft, capsule, drum, part, data):
    iron = (39, 48, 56, 6)
    ink = (16, 25, 35, 0)
    slate = (48, 67, 82, 0)
    linen = (226, 216, 191, 0)
    copper = (208, 131, 69, 6)
    jade = (36, 148, 128, 0)
    ice = (126, 204, 199, 13)
    poppy = (211, 70, 42, 0)

    def ring(x, y, z, ry, rz, r, color, shape=1.0):
        # Continuous tube around an ellipse or a rounded rectangular frame.
        def vertex(i, j):
            a = tau * i / 48
            b = tau * j / 8
            c, s = cos(a), sin(a)

            def curve(v):
                return abs(v) ** shape * (1 if v >= 0 else -1)

            nx, ny, nz = sin(b), cos(b) * c, cos(b) * s
            pos = x + nx * r, y + ry * curve(c) + ny * r, z + rz * curve(s) + nz * r
            return struct.pack("<8f4B", *pos, nx, ny, nz, i / 48, j / 8, *color)

        for i in range(48):
            for j in range(8):
                for a, b in ((0, 0), (1, 0), (1, 1), (0, 0), (1, 1), (0, 1)):
                    data.extend(vertex(i + a, j + b))

    # Open frames keep the gaze legible in shadow and during blinks.
    for rectangular in (False, True):
        color = copper if rectangular else ink
        for k in (-1, 1):
            ring(
                0.136,
                0.043 * k,
                0.039,
                0.035,
                0.024 if rectangular else 0.03,
                0.0026,
                color,
                0.64 if rectangular else 1.0,
            )
            capsule(iron, 0.067, 0.084 * k, 0.048, 0.078, 0.003, 0.003)
            capsule(copper, 0.096, 0.086 * k, 0.048, 0.024, 0.005, 0.006)
            capsule(ice, 0.098, 0.091 * k, 0.048, 0.013, 0.001, 0.002)
            capsule(color, 0.136, 0.079 * k, 0.047, 0.006, 0.009, 0.004)
        capsule(color, 0.136, 0, 0.046, 0.003, 0.013, 0.003)
        part("Lens" if rectangular else "Round", (0.039, 0, 1.552))

    # Rucksack with webbing, rolled top, pockets, zip pulls, and the thin
    # retroreflective line used to read the silhouette at night.
    drum(ink, -0.04, 0.402, 0.115, 0.174, -0.194)
    drum(slate, -0.004, 0.352, 0.114, 0.178, -0.203)
    drum(iron, 0.338, 0.411, 0.123, 0.171, -0.192)
    drum(slate, 0.374, 0.429, 0.106, 0.164, -0.194)
    drum(ink, 0.011, 0.224, 0.051, 0.146, -0.295)
    drum(slate, 0.041, 0.212, 0.053, 0.14, -0.3)
    drum(linen, 0.181, 0.193, 0.055, 0.145, -0.302)
    drum(ink, 0.233, 0.274, 0.018, 0.114, -0.309)
    for s in (-1, 1):
        y = s * 0.115
        drum(ink, 0.251, 0.402, 0.021, 0.021, -0.286, y)
        drum(copper, 0.269, 0.318, 0.018, 0.026, -0.305, y)
        drum(ink, 0.283, 0.308, 0.021, 0.018, -0.307, y)
        capsule(ink, 0.008, y, 0.469, 0.116, 0.027, 0.026)
        loft(
            ink,
            [
                (0.027, 0.018, 0.021, 0.103),
                (0.159, 0.021, 0.02, 0.13),
                (0.295, 0.019, 0.022, 0.15),
                (0.419, 0.018, 0.023, 0.118),
                (0.478, 0.029, 0.024, 0.07),
            ],
            dy=y,
        )
        drum(iron, 0.265, 0.317, 0.023, 0.027, 0.149, y)
        drum(copper, 0.283, 0.299, 0.024, 0.023, 0.154, y)
        drum(ink, 0.0, 0.177, 0.056, 0.036, -0.209, 0.164 * s)
        drum(iron, 0.158, 0.228, 0.044, 0.028, -0.209, 0.164 * s)
        drum(jade, 0.222, 0.259, 0.03, 0.022, -0.21, 0.164 * s)
    for j in range(3):
        drum(linen, 0.244, 0.251 + 0.006 * j, 0.005, 0.006, -0.328, -0.043 + 0.019 * j)
    part("CityPack", (0, 0, 0.994))

    # Miniatures face the rear camera. Their local origin is the hanging clip.
    def clip():
        ring(0, 0, -0.012, 0.012, 0.014, 0.003, copper)
        drum(ink, -0.052, -0.022, 0.006, 0.009)
        drum(copper, -0.051, -0.043, 0.008, 0.01)

    clip()
    drum(poppy, -0.151, -0.097, 0.041, 0.044)
    drum(copper, -0.119, -0.098, 0.044, 0.048)
    drum(iron, -0.103, -0.093, 0.042, 0.045)
    drum(jade, -0.104, -0.06, 0.004, 0.005)
    for s in (-1, 1):
        capsule((109, 183, 83, 0), 0, 0.024 * s, -0.067, 0.023, 0.03, 0.012)
    capsule(linen, -0.042, 0, -0.13, 0.006, 0.012, 0.01)
    part("Charm1", (0, 0, 0))

    clip()
    drum(linen, -0.142, -0.055, 0.048, 0.064)
    drum(poppy, -0.131, -0.117, 0.05, 0.065)
    capsule(ink, -0.035, 0, -0.09, 0.025, 0.059, 0.025)
    for s in (-1, 1):
        capsule(ice, -0.06, 0.021 * s, -0.09, 0.003, 0.005, 0.012)
        drum(iron, -0.105, -0.068, 0.022, 0.017, 0, s * 0.067)
        drum(copper, -0.07, -0.055, 0.024, 0.019, 0, s * 0.067)
    part("Charm2", (0, 0, 0))

    clip()
    # An open reel with a loose end, made from the recorder's retired spool.
    capsule(iron, 0, 0, -0.102, 0.02, 0.057, 0.057, 18)
    ring(-0.017, 0, -0.102, 0.052, 0.052, 0.006, copper)
    capsule(linen, -0.021, 0, -0.102, 0.009, 0.041, 0.041, 20)
    for i in range(5):
        a = tau * i / 5
        capsule(
            ink, -0.03, 0.026 * cos(a), -0.102 + 0.026 * sin(a), 0.006, 0.012, 0.012
        )
    capsule(copper, -0.033, 0, -0.102, 0.008, 0.01, 0.01)
    for i in range(12):
        capsule(
            poppy,
            0,
            0.047 + 0.011 * sin(i * 0.39),
            -0.125 - 0.006 * i,
            0.006,
            0.007,
            0.009,
            6,
        )
    part("Charm3", (0, 0, 0))

    clip()
    ring(0, -0.019, -0.086, 0.034, 0.039, 0.008, copper)
    ring(-0.009, 0.014, -0.125, 0.036, 0.041, 0.008, jade)
    for i in range(5):
        capsule(linen, -0.011, (i - 2) * 0.008, -0.177, 0.006, 0.007, 0.024)
    drum(copper, -0.166, -0.151, 0.014, 0.02, -0.008)
    part("Charm4", (0, 0, 0))
