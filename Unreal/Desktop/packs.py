"""Commuter roll-top in the torso frame, outer face towards -X.

The lower pocket uses the same curvature as the enamel pins on the
route ledger. Leave its central panel clear even when the bag is full.
"""

from math import cos, sin, tau

from surfaces import Surface, curve


def commuter(data, loft):
    mesh = Surface(data)
    cord = (39, 45, 49, 24)
    body = (72, 86, 95, 24)
    lighter = (82, 99, 107, 24)
    toe = (42, 48, 52, 23)
    tape = (38, 47, 53, 24)
    seam = (21, 29, 35, 24)
    brass = (177, 126, 75, 21)
    buckle = (53, 61, 65, 21)
    thread = (135, 145, 142, 24)
    reflector = (181, 188, 176, 26)
    vermilion = (202, 80, 43, 24)
    sides = 48

    def surround(profile, paint, pinch=1.0):
        def vertex(i, j):
            a = tau * i / sides
            z, x, rx, ry = profile[j]
            c, s = cos(a), sin(a)
            folds = (sin(9 * a + z * 43) * 0.00165 + sin(19 * a - z * 24) * 0.00084) * pinch
            folds *= min(1, 38 * min(rx, ry))
            x += curve(c, 0.63) * (rx + folds)
            y = curve(s, 0.63) * (ry + folds)
            z += 0.0026 * (s + cos(5 * a)) * pinch
            return (x, y, z), (i / sides, z)

        mesh.grid(sides, len(profile) - 1, vertex, paint, wrap=True)

    # Padded back, curved base and different fold tensions at each seam.
    surround(
        [
            (-0.034, -0.195, 0.008, 0.011),
            (-0.032, -0.195, 0.071, 0.117),
            (-0.018, -0.200, 0.101, 0.146),
            (0.016, -0.202, 0.110, 0.155),
            (0.053, -0.204, 0.108, 0.156),
            (0.108, -0.204, 0.113, 0.158),
            (0.196, -0.202, 0.108, 0.154),
            (0.254, -0.202, 0.112, 0.157),
            (0.294, -0.194, 0.112, 0.160),
            (0.323, -0.193, 0.101, 0.155),
            (0.351, -0.194, 0.099, 0.154),
            (0.377, -0.199, 0.094, 0.151),
            (0.397, -0.198, 0.069, 0.148),
            (0.400, -0.198, 0.042, 0.118),
            (0.401, -0.198, 0.006, 0.014),
        ],
        body,
    )
    surround(
        [
            (-0.040, -0.195, 0.005, 0.009),
            (-0.039, -0.199, 0.069, 0.110),
            (-0.036, -0.200, 0.095, 0.137),
            (-0.021, -0.201, 0.109, 0.150),
            (0.020, -0.202, 0.117, 0.160),
            (0.025, -0.202, 0.116, 0.160),
        ],
        toe,
        0.26,
    )
    surround(
        [
            (0.018, -0.202, 0.117, 0.160),
            (0.022, -0.202, 0.119, 0.162),
            (0.027, -0.202, 0.117, 0.161),
            (0.029, -0.202, 0.109, 0.158),
        ],
        seam,
        0.28,
    )
    # Folded throat and top grab loop. Strap returns disappear into the shell.
    surround(
        [
            (0.309, -0.197, 0.104, 0.156),
            (0.315, -0.201, 0.111, 0.164),
            (0.329, -0.206, 0.113, 0.166),
            (0.347, -0.208, 0.109, 0.161),
            (0.357, -0.208, 0.103, 0.153),
            (0.366, -0.207, 0.113, 0.160),
            (0.389, -0.208, 0.110, 0.155),
            (0.401, -0.211, 0.095, 0.149),
            (0.409, -0.213, 0.081, 0.142),
            (0.416, -0.212, 0.046, 0.127),
            (0.417, -0.210, 0.010, 0.104),
        ],
        lighter,
        0.8,
    )
    surround(
        [(0.316, -0.203, 0.109, 0.162), (0.320, -0.204, 0.115, 0.166), (0.324, -0.206, 0.114, 0.166)],
        seam,
        0.54,
    )
    surround(
        [(0.352, -0.207, 0.109, 0.160), (0.357, -0.208, 0.109, 0.160), (0.363, -0.207, 0.105, 0.157)],
        tape,
        0.83,
    )
    mesh.tube(
        [
            (-0.165, -0.080, 0.360),
            (-0.159, -0.074, 0.413),
            (-0.165, -0.052, 0.444),
            (-0.171, -0.030, 0.450),
            (-0.171, 0.031, 0.450),
            (-0.163, 0.054, 0.442),
            (-0.160, 0.071, 0.409),
            (-0.164, 0.078, 0.359),
        ],
        tape,
        0.012,
        (1, 0, 0),
        depth=0.0045,
        shape=0.50,
    )

    # Lower bellows pocket. Close the rear edges inside the main bag.
    def pocket(i, j):
        a = tau * i / sides
        z, x, rx, ry = [
            (0.020, -0.288, 0.019, 0.073),
            (0.025, -0.302, 0.038, 0.104),
            (0.034, -0.306, 0.044, 0.122),
            (0.053, -0.306, 0.047, 0.124),
            (0.086, -0.306, 0.047, 0.126),
            (0.125, -0.306, 0.047, 0.125),
            (0.150, -0.306, 0.048, 0.125),
            (0.173, -0.305, 0.044, 0.125),
            (0.181, -0.299, 0.042, 0.119),
            (0.188, -0.297, 0.038, 0.113),
            (0.193, -0.295, 0.027, 0.106),
            (0.195, -0.293, 0.009, 0.087),
        ][j]
        s, c = curve(sin(a), 0.60), curve(cos(a), 0.60)
        y = ry * s
        x += rx * c + 0.83 * y * y
        return (x, y, z + 0.0016 * sin(a * 9 + z * 70)), (i / sides, z)

    mesh.grid(sides, 11, pocket, lighter, wrap=True)

    # Piping and zipper. Arched flap conceals the top edge of the gusset.
    def arched(z, x, w, drop=0.0):
        return [(x + 1.28 * y * y, y, z - drop * (y / w) ** 4) for y in (w * j / 10 for j in range(-10, 11))]

    for z, x, color, r in [
        (0.037, -0.348, tape, 0.003),
        (0.162, -0.353, cord, 0.004),
        (0.170, -0.352, seam, 0.005),
        (0.187, -0.344, body, 0.011),
        (0.182, -0.355, reflector, 0.0024),
        (0.170, -0.357, buckle, 0.0016),
    ]:
        mesh.tube(arched(z, x, 0.113, 0.004), color, r)
    for k in (-1, 1):
        mesh.tube(
            [
                (-0.329, 0.114 * k, 0.036),
                (-0.331, 0.118 * k, 0.060),
                (-0.331, 0.120 * k, 0.143),
                (-0.329, 0.114 * k, 0.177),
            ],
            tape,
            0.005,
            (1, 0, 0),
            depth=0.004,
        )
    # The right eyelet sits behind the swinging keepsake anchor.
    for y, z, x in [(0.064, 0.198, -0.365), (-0.072, 0.163, -0.355)]:
        mesh.panel((x + 0.011, y, z), (0.014, 0.008, 0.005), 0.003, brass)
        mesh.tube(
            [
                (x + 0.012, y + 0.006, z),
                (x - 0.004, y + 0.006, z - 0.001),
                (x - 0.005, y, z - 0.003),
                (x - 0.004, y - 0.006, z - 0.001),
                (x + 0.012, y - 0.006, z),
            ],
            buckle,
            0.002,
        )
    mesh.tube(
        [(-0.358, -0.072, 0.165), (-0.361, -0.082, 0.154), (-0.355, -0.093, 0.122)],
        vermilion,
        0.005,
        (0, 1, 0),
        depth=0.002,
        shape=0.63,
    )
    # Flat patch with split-bridge enamel and an inspection label.
    mesh.panel((-0.314, 0, 0.269), (0.005, 0.048, 0.030), 0.009, tape)
    mesh.panel((-0.320, 0, 0.269), (0.0018, 0.043, 0.025), 0.005, body)
    for k in (-1, 1):
        mesh.tube(
            [(-0.323, k * 0.024, 0.267), (-0.323, k * 0.010, 0.282), (-0.323, k * 0.002, 0.282)],
            reflector,
            0.0025,
            (0, 0, 1),
            depth=0.0017,
        )
    for j in range(7):
        mesh.panel(
            (-0.323, -0.018 + j * 0.006, 0.259),
            (0.001, 0.0014, 0.0021 + 0.0012 * (j % 2)),
            0.00075,
            thread,
            sides=1,
        )
    for k in (-1, 1):
        # Compression straps follow the filled bag. Edge stitching continues
        # below the hardware instead of crossing the moving charm or pins.
        y = 0.088 * k
        band = [
            (-0.159, y, 0.404),
            (-0.207, y, 0.419),
            (-0.260, y, 0.410),
            (-0.294, y, 0.401),
            (-0.310, y, 0.390),
            (-0.317, y, 0.371),
            (-0.312, y, 0.350),
            (-0.318, y, 0.324),
            (-0.316, y, 0.309),
            (-0.312, y, 0.277),
            (-0.313, y, 0.254),
            (-0.304, y, 0.204),
            (-0.299, y, 0.180),
        ]
        mesh.tube(band, tape, 0.014, (0, 1, 0), depth=0.0031, sides=12, shape=0.37)
        for offset in (-0.011, 0.011):
            mesh.tube(
                [(x - 0.0028, b + offset, z + 0.001) for x, b, z in band[5:]],
                body,
                0.00085,
                sides=5,
                up=(0, 1, 0),
            )
        mesh.panel((-0.315, y, 0.289), (0.009, 0.021, 0.030), 0.006, buckle)
        mesh.panel((-0.324, y, 0.289), (0.003, 0.0155, 0.0235), 0.003, seam)
        mesh.panel((-0.328, y, 0.282), (0.003, 0.014, 0.009), 0.003, brass)
        mesh.panel((-0.328, y, 0.302), (0.002, 0.013, 0.0024), 0.002, thread, sides=2)
        mesh.panel((-0.312, y, 0.232), (0.005, 0.017, 0.011), 0.003, cord)
        mesh.panel((-0.317, y, 0.232), (0.002, 0.011, 0.003), 0.002, vermilion if k < 0 else reflector)
        # Pleated side pockets. One holds a refill flask, one a folded hood.
        depth = 0.144 * k

        def side(i, j, d=depth):
            a = tau * i / 28
            z, s = [
                (0.014, 0.35),
                (0.022, 0.78),
                (0.034, 0.98),
                (0.067, 1),
                (0.10, 0.94),
                (0.131, 1),
                (0.152, 0.98),
                (0.16, 0.94),
                (0.166, 0.96),
                (0.172, 0.95),
            ][j]
            x = -0.205 + curve(cos(a), 0.78) * 0.067 * s
            y = d + curve(sin(a), 0.74) * (0.047 * s + 0.002 * sin(a * 6 + z * 47))
            return (x, y, z + 0.009 * cos(a)), (i / 28, z)

        mesh.grid(28, 9, side, lambda i, j: tape if j < 2 or j >= 7 else body, wrap=True)
        if k > 0:
            loft(
                buckle,
                [
                    (0.086, 0.035, 0.035, -0.205),
                    (0.218, 0.035, 0.035, -0.205),
                    (0.232, 0.032, 0.032, -0.205),
                    (0.238, 0.024, 0.024, -0.205),
                ],
                dy=depth,
                sides=20,
            )
            loft(brass, [(0.236, 0.026, 0.026, -0.205), (0.241, 0.026, 0.026, -0.205)], dy=depth, sides=20)
            loft(
                toe,
                [
                    (0.240, 0.026, 0.026, -0.205),
                    (0.264, 0.026, 0.026, -0.205),
                    (0.267, 0.022, 0.022, -0.205),
                    (0.268, 0, 0, -0.205),
                ],
                dy=depth,
                sides=20,
            )
        else:
            for u in range(3):
                mesh.panel(
                    (-0.237 + 0.029 * u, depth, 0.158),
                    (0.017, 0.028, 0.053 + 0.008 * sin(4 * u)),
                    0.016,
                    lighter if u == 1 else cord,
                )
