"""Player accessories. Distances are in metres relative to the parent joint."""

import struct
import headgear
import packs
from math import cos, sin, tau


def build(loft, capsule, drum, part, data):
    iron = (39, 48, 56, 6)
    ink = (16, 25, 35, 0)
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

    headgear.build(loft, capsule, ring, part, data)

    packs.commuter(data, loft)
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
