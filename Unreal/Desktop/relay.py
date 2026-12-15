"""I-eum pavement locker, receipt and messenger pouch in local metres."""

import struct
from math import cos, sin, tau

from hotteok import build_cart
from service_robot import Housing, X, Y, Z, alloy, case, edge, titanium


def build(data, part, drum, capsule):
    ink = (24, 33, 42, 0)
    rubber = (36, 43, 50, 0)
    ivory = (227, 218, 191, 23)
    steel = (93, 107, 108, 21)
    orange = (215, 89, 33, 23)
    brass = (241, 164, 61, 0)
    glow = (147, 232, 206, 13)
    teal = (21, 101, 100, 0)
    origin = (0, 0, 0)

    def panel(color, x, y, z, depth, width, height, bevel=0.008):
        # Rounded plan with a bevel between the lid and side panels.
        a, b, h = depth / 2, width / 2, height / 2
        r = min(bevel, a * 0.86, b * 0.86)
        lip = min(h * 0.67, r * 0.4)
        rings = [[], [], [], []]
        for k in range(4):
            u = x + (a - r) * (1 if k in (0, 3) else -1)
            v = y + (b - r) * (1 if k < 2 else -1)
            for j in range(5):
                angle = (k + j / 4) * tau / 4
                c, s = cos(angle), sin(angle)
                for ring, radius, dz in zip(
                    rings,
                    (r - lip, r, r, r - lip),
                    (-h, lip - h, h - lip, h),
                    strict=True,
                ):
                    ring.append((u + radius * c, v + radius * s, z + dz))

        def triangle(p, q, v):
            d = [q[i] - p[i] for i in range(3)]
            e = [v[i] - p[i] for i in range(3)]
            n = [d[i - 2] * e[i - 1] - d[i - 1] * e[i - 2] for i in range(3)]
            length = sum(t * t for t in n) ** 0.5
            normal = [t / length for t in n]
            for point in (p, q, v):
                data.extend(struct.pack("<8f4B", *point, *normal, 0, 0, *color))

        for i in range(20):
            for j in range(3):
                a0, a1 = rings[j], rings[j + 1]
                triangle(a0[i - 1], a0[i], a1[i])
                triangle(a0[i - 1], a1[i], a1[i - 1])
            triangle((x, y, z + h), rings[3][i - 1], rings[3][i])
            triangle((x, y, z - h), rings[0][i], rings[0][i - 1])

    # Wide electric wheelbase with recessed axles, rubber skirts and corner reflectors.
    panel(ink, 0, 0, 0.203, 0.83, 0.62, 0.183, 0.125)
    for sign in (-1, 1):
        for x in (-0.245, 0.245):
            capsule(rubber, x, sign * 0.307, 0.134, 0.141, 0.079, 0.139, 20)
            capsule(steel, x, sign * 0.37, 0.134, 0.091, 0.021, 0.089, 16)
            capsule(orange, x, sign * 0.39, 0.134, 0.056, 0.01, 0.055, 12)
        panel(ivory, 0, sign * 0.311, 0.299, 0.793, 0.044, 0.068, 0.021)
        panel(brass, 0.274, sign * 0.336, 0.298, 0.122, 0.01, 0.025)
    panel(teal, 0, 0, 0.494, 0.722, 0.622, 0.414, 0.081)
    panel(ink, 0, 0, 0.668, 0.751, 0.638, 0.035, 0.092)
    panel(ivory, 0, 0, 0.728, 0.75, 0.64, 0.099, 0.095)
    panel(ink, 0.358, 0, 0.494, 0.041, 0.522, 0.292)
    panel(orange, 0.382, 0, 0.493, 0.038, 0.497, 0.265)
    panel(ink, 0.404, 0, 0.552, 0.011, 0.32, 0.056)
    panel(steel, 0.414, 0, 0.535, 0.012, 0.279, 0.016)
    for s in (-1, 1):
        panel(glow, 0.377, s * 0.277, 0.62, 0.023, 0.032, 0.071)
        for k in range(5):
            panel(ink, -0.213 + 0.032 * k, s * 0.312, 0.46, 0.012, 0.009, 0.082, 0.004)
        panel(brass, 0.143, s * 0.314, 0.516, 0.128, 0.008, 0.093)
        panel(teal, 0.145, s * 0.319, 0.52, 0.069, 0.007, 0.04)
    # Tactile reader, bumper inserts, rubber bellows and receipt tray.
    m = Housing(data)
    for sign in (-1, 1):
        m.panel((0.379, sign * 0.285, 0.738), (0.008, 0.015, 0.028), 0.006, titanium)
        m.disk((0.389, sign * 0.285, 0.739), X, 0.005, 0.011, edge)
        m.panel((0.403, sign * 0.201, 0.49), (0.014, 0.023, 0.103), 0.014, alloy)
        m.panel((0.414, sign * 0.201, 0.49), (0.007, 0.017, 0.097), 0.009, rubber)
        for k in range(3):
            m.panel((0.42, sign * 0.201, 0.52 + 0.019 * k), (0.004, 0.011, 0.003), 0.002, edge, 2)
    m.panel((0.418, 0, 0.525), (0.018, 0.157, 0.008), 0.006, alloy)
    m.disk((0, 0, 0.847), Z, 0.076, 0.094, steel, 32)
    for k in range(5):
        m.disk((0, 0, 0.792 + 0.022 * k), Z, 0.008, 0.11, rubber, 32)
    part("Relay", origin)

    # I-eum 08 swivels a single laminated display towards the visitor.
    m.molded(
        origin,
        X,
        [
            (-0.184, 0, 0),
            (-0.181, 0.189, 0.091),
            (-0.151, 0.247, 0.136),
            (-0.104, 0.264, 0.155),
            (0.089, 0.272, 0.16),
            (0.123, 0.266, 0.153),
            (0.162, 0.241, 0.131),
            (0.17, 0, 0),
        ],
        case,
        48,
        0.52,
    )
    m.display((0.211, 0, 0.006), 0.217, 0.113, 30)
    for sign in (-1, 1):
        for i, (r, tone) in enumerate(
            ((0.096, titanium), (0.083, steel), (0.067, orange), (0.039, alloy), (0.014, edge))
        ):
            m.disk((0, sign * (0.264 + 0.007 * i), 0), Y, 0.008, r, tone, 24)
        for i in range(4):
            m.panel((0.156, sign * (0.183 + 0.012 * i), -0.119), (0.011, 0.003, 0.014), 0.003, rubber, 2)
    m.panel((0, 0, 0.158), (0.082, 0.166, 0.011), 0.009, titanium, 2)
    m.panel((0.012, 0, 0.169), (0.066, 0.162, 0.006), 0.005, teal, 2)
    m.panel((0.074, 0, 0.167), (0.006, 0.096, 0.004), 0.004, glow, 2)
    m.disk((-0.047, -0.171, 0.164), Z, 0.023, 0.038, titanium)
    m.disk((-0.047, -0.171, 0.191), Z, 0.009, 0.03, (241, 142, 48, 13))
    m.disk((-0.047, -0.171, 0.202), Z, 0.005, 0.03, edge)
    part("RelayHead", origin)
    # Two ticket stubs wait in the printer throat.
    panel(ivory, 0.433, 0, 0, 0.078, 0.198, 0.006)
    panel(teal, 0.455, 0, 0.004, 0.009, 0.182, 0.003)
    for i in range(15):
        m.panel((0.445, 0.010 * (i - 7), 0.004), (0.006, 0.0025 if i % 3 else 0.0035, 0.0008), 0.0005, ink, 1)
    part("RelaySlip", origin)
    # Worn on top of the regular backpack, with the slip facing out.
    panel(orange, 0, 0, 0, 0.061, 0.274, 0.182, 0.023)
    panel(ink, -0.03, 0, 0.034, 0.007, 0.26, 0.026)
    panel(ivory, -0.036, -0.052, -0.012, 0.008, 0.108, 0.078)
    for k in range(4):
        panel(ink, -0.042, -0.085 + 0.014 * k, -0.012, 0.006, 0.007, 0.05)
    part("RelayPouch", origin)
    panel(ivory, 0, 0, 0, 0.012, 0.123, 0.19)
    for i in range(5):
        panel(ink, -0.007, 0, 0.064 - 0.015 * i, 0.004, 0.092, 0.005)
    panel(orange, -0.007, 0, -0.054, 0.004, 0.083, 0.036)
    part("RelayTicket", origin)
    # Brass route chevron. Project each pair onto the underlying ground in the renderer.
    for side in (-1, 1):
        for i in range(6):
            panel(
                (253, 177, 73, 13),
                0.105 - i * 0.039,
                side * (0.022 + i * 0.039),
                0,
                0.067,
                0.067,
                0.01,
            )
    part("RelayArrow", origin)
    # Eight positions on the front pocket of the everyday backpack.
    for name, color in (("PinPaper", brass), ("PinAI", glow)):
        capsule(ink, 0, 0, 0, 0.008, 0.023, 0.023, 12)
        capsule(color, -0.007, 0, 0, 0.006, 0.018, 0.018, 12)
        panel(teal, -0.013, 0, 0.002, 0.003, 0.024, 0.005)
        part(name, origin)
    build_cart(panel, part, drum, capsule)
