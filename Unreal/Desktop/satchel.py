"""Waxed courier satchel and the lightweight field vest radio pack.

Torso coordinates are metres relative to the waist at 0.994 m. The receiver
envelope and souvenir clip attach at the existing player pin positions.
"""

from math import cos, sin, tau

from surfaces import Surface, curve

CORK = (147, 76, 46, 58)
BURNISH = (161, 89, 52, 58)
EDGE = (66, 40, 31, 58)
WELT = (100, 51, 35, 58)
FLAX = (200, 153, 103, 24)
BRONZE = (181, 129, 71, 21)
PIN = (201, 160, 104, 21)
BLACK = (34, 37, 39, 23)
TAPE = (50, 59, 64, 24)
STEEL = (104, 119, 120, 21)


def bag(data):
    mesh = Surface(data)
    rows = [
        # height, centre, depth, width
        (0.005, -0.177, 0.009, 0.040),
        (0.005, -0.177, 0.050, 0.142),
        (0.009, -0.177, 0.059, 0.161),
        (0.015, -0.177, 0.067, 0.176),
        (0.030, -0.177, 0.069, 0.181),
        (0.064, -0.177, 0.069, 0.179),
        (0.090, -0.177, 0.067, 0.181),
        (0.128, -0.177, 0.069, 0.183),
        (0.167, -0.177, 0.067, 0.184),
        (0.203, -0.177, 0.062, 0.182),
        (0.219, -0.177, 0.056, 0.178),
        (0.229, -0.177, 0.045, 0.174),
        (0.233, -0.177, 0.032, 0.163),
        (0.235, -0.177, 0.015, 0.151),
        (0.235, -0.177, 0.001, 0.001),
    ]
    steps = 48

    def skin(i, j):
        z, x, deep, wide = rows[j]
        a = tau * i / steps
        t = min(1, deep / 0.05)
        groove = 0.0045 * sin(tau * j / 7.0 + 0.8) * sin(2 * a) ** 4
        crease = 0.0018 * sin(11 * a + 9 * z) * t + 0.00084 * cos(17 * a - 22 * z) * t
        px = x + curve(cos(a), 0.515) * (deep + crease + groove)
        py = curve(sin(a), 0.538) * (wide + crease)
        pz = z + 0.0016 * sin(5 * a + z) * t
        return (px, py, pz), (i / steps, z)

    mesh.grid(
        steps, len(rows) - 1, skin, lambda i, j: EDGE if j <= 3 else CORK, wrap=True
    )
    for row in (3, 4, 11):
        mesh.tube([skin(i, row)[0] for i in range(steps + 1)], WELT, 0.002, sides=6)
    # Bound edges follow the folds and the rounded corners of the flap.
    flap = [
        # depth, height, half-width
        (-0.117, 0.195, 0.169),
        (-0.124, 0.228, 0.170),
        (-0.134, 0.238, 0.169),
        (-0.149, 0.242, 0.172),
        (-0.178, 0.243, 0.174),
        (-0.206, 0.242, 0.176),
        (-0.219, 0.239, 0.177),
        (-0.231, 0.232, 0.178),
        (-0.242, 0.222, 0.179),
        (-0.249, 0.210, 0.181),
        (-0.254, 0.183, 0.182),
        (-0.255, 0.146, 0.181),
        (-0.256, 0.126, 0.179),
        (-0.256, 0.117, 0.174),
        (-0.256, 0.111, 0.168),
        (-0.256, 0.107, 0.157),
    ]
    width = 36

    def cover(i, j):
        x, z, w = flap[j]
        f = i * 2 / width - 1
        # The leather rolls in around the top and folds back at the sides.
        x += 0.023 * abs(f) ** 5 * min(1, j / 8)
        x -= 0.00118 * cos(f * 13 + z * 12) + 0.00055 * sin(f * 28 + z * 17)
        z -= min(j / 5, 1) * (0.008 * abs(f) ** 7 + 0.002 * f)
        z -= min(1, (j / 13) ** 4) * 0.011 * (1.0 - f * f)
        return (x, w * f, z), (i / width, j / (len(flap) - 1))

    mesh.grid(width, len(flap) - 1, cover, BURNISH)
    last = len(flap) - 1
    path = [cover(0, j)[0] for j in range(last)]
    path += [cover(i, last)[0] for i in range(width)]
    path += [cover(width, j)[0] for j in range(last, -1, -1)]
    mesh.tube(path, EDGE, 0.0026, (-1.0, 0.0, 0.0))
    lip = [cover(i, last)[0] for i in range(width + 1)]
    mesh.tube([(x - 0.001, y, z + 0.004) for x, y, z in lip], WELT, 0.0014)
    for i, (x, y, z) in enumerate(lip[:-1]):
        if 15 <= i < 21:
            continue
        front = -0.0017
        a, b, c = lip[i + 1]
        mesh.tube(
            [
                (x + front, y, z + 0.009),
                (
                    0.37 * x + 0.63 * a + front,
                    0.37 * y + 0.63 * b,
                    0.37 * z + 0.63 * c + 0.009,
                ),
            ],
            FLAX,
            0.00059,
            sides=5,
        )

    # Reinforced tabs bridge both webbing ends and the side gussets.
    for side in (-1, 1):
        mesh.panel(
            (-0.155, 0.16 * side, 0.056 if side < 0 else 0.208),
            (0.032, 0.021, 0.029),
            0.008,
            WELT,
        )
        mesh.panel(
            (-0.155, 0.18 * side, 0.056 if side < 0 else 0.208),
            (0.025, 0.006, 0.018),
            0.007,
            EDGE,
        )
        mesh.panel(
            (-0.153, 0.186 * side, 0.055 if side < 0 else 0.207),
            (0.006, 0.003, 0.006),
            0.006,
            PIN,
        )
        welt = [(-0.169, side * 0.181, z) for z in (0.026, 0.055, 0.138, 0.185, 0.209)]
        mesh.tube(welt, WELT, 0.0028, (1.0, 0.0, 0.0))
        mesh.tube(
            [(-0.187, side * 0.181, z) for z in (0.034, 0.052, 0.142, 0.183, 0.209)],
            EDGE,
            0.002,
            (1.0, 0.0, 0.0),
        )

    # A low-profile brass clasp with a dark ceramic insert. Leave the
    # upper right corner clear for the player's articulated charm.
    mesh.panel((-0.251, 0.0, 0.078), (0.008, 0.024, 0.062), 0.012, EDGE)
    mesh.panel((-0.259, 0.0, 0.090), (0.004, 0.021, 0.051), 0.009, CORK)
    mesh.panel((-0.264, 0.0, 0.092), (0.005, 0.025, 0.018), 0.005, BRONZE)
    mesh.panel((-0.269, 0.0, 0.092), (0.003, 0.019, 0.013), 0.004, BLACK)
    mesh.panel((-0.272, 0.0, 0.090), (0.003, 0.015, 0.004), 0.002, PIN)
    for s in (-1, 1):
        mesh.panel((-0.264, s * 0.011, 0.052), (0.002, 0.003, 0.003), 0.003, PIN)
    # Folded carrying handle with leather foot caps.
    mesh.tube(
        [
            (-0.170, y, z)
            for y, z in (
                (-0.088, 0.23),
                (-0.08, 0.246),
                (-0.056, 0.263),
                (-0.045, 0.265),
                (0.042, 0.265),
                (0.056, 0.263),
                (0.08, 0.246),
                (0.088, 0.23),
            )
        ],
        EDGE,
        0.012,
        (1.0, 0.0, 0.0),
        depth=0.004,
        shape=0.48,
    )
    for s in (-1, 1):
        mesh.panel((-0.170, 0.082 * s, 0.244), (0.018, 0.013, 0.006), 0.005, WELT)

    # Three offset enamel strokes from the shoulder strap label.
    for k in range(3):
        y = -0.119 + 0.009 * k
        mesh.tube(
            [(-0.256, y, 0.154), (-0.255, y - 0.005, 0.164 + 0.003 * k)],
            BRONZE,
            0.0018,
            (-1.0, 0.0, 0.0),
            sides=7,
        )
    mesh.tube([(-0.255, -0.126, 0.149), (-0.256, -0.097, 0.149)], FLAX, 0.001)


def station(data):
    """Rear of the pedestrian survey vest, facing the player's camera."""
    mesh = Surface(data)
    navy = (39, 57, 69, 24)
    ink = (37, 43, 48, 23)
    orange = (192, 89, 43, 24)
    strip = (195, 194, 173, 26)
    display = (73, 129, 118, 23)
    # The webbing sockets sit under the two padded shoulder returns.
    mesh.panel((-0.143, 0.0, 0.128), (0.046, 0.145, 0.100), 0.025, navy, sides=5)
    mesh.panel((-0.179, 0.0, 0.134), (0.027, 0.140, 0.095), 0.022, TAPE, sides=5)
    mesh.panel((-0.204, 0.0, 0.124), (0.008, 0.136, 0.079), 0.016, ink)
    for side in (-1, 1):
        y = 0.111 * side
        mesh.panel((-0.159, y, 0.208), (0.021, 0.034, 0.043), 0.009, BLACK)
        mesh.panel((-0.187, y, 0.218), (0.009, 0.032, 0.008), 0.004, STEEL)
        mesh.panel((-0.203, side * 0.104, 0.126), (0.014, 0.027, 0.061), 0.012, orange)
        for z in (0.075, 0.156):
            mesh.panel((-0.218, side * 0.104, z), (0.002, 0.026, 0.005), 0.002, strip)
    mesh.panel((-0.205, 0.0, 0.123), (0.018, 0.072, 0.064), 0.013, BLACK)
    mesh.panel((-0.222, 0.0, 0.137), (0.006, 0.061, 0.037), 0.008, STEEL)
    mesh.panel((-0.227, 0.0, 0.137), (0.004, 0.058, 0.034), 0.007, ink)
    mesh.panel((-0.231, 0.0, 0.137), (0.001, 0.051, 0.026), 0.004, display)
    # The air survey readout has a physical tick scale and three sensor ports.
    for i, h in enumerate((8, 11, 16, 13, 13, 15, 9, 7, 10, 13, 9, 11)):
        mesh.panel(
            (-0.2325, (i - 5.5) * 0.0075, 0.122 + 0.0009 * h),
            (0.00065, 0.0022, 0.0009 * h),
            0.0007,
            strip,
            sides=1,
        )
    for j in (-1, 0, 1):
        mesh.panel((-0.223, j * 0.038, 0.080), (0.003, 0.013, 0.009), 0.005, STEEL)
        mesh.panel((-0.227, j * 0.038, 0.080), (0.002, 0.010, 0.006), 0.003, ink)
    # Keep the upper lip clear of the ticket and its spring clip.
    mesh.panel((-0.196, 0.0, 0.207), (0.016, 0.127, 0.014), 0.006, orange)
    mesh.panel((-0.213, 0.0, 0.207), (0.002, 0.124, 0.004), 0.002, strip)
