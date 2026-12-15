"""Site-crew headwear in the neck frame. The crown, brim and rolled
rim share an oval section so the outer ribs cannot float over the shell.
"""

from math import cos, exp, sin, tau

from surfaces import Surface


def helmet(data, capsule, part, pivot, slim=False):
    mesh = Surface(data)
    shell = (232, 164, 61, 23)
    honey = (202, 126, 35, 23)
    trim = (248, 220, 162, 26)
    ink = (34, 40, 44, 0)
    web = (62, 64, 62, 24)
    alloy = (140, 143, 139, 21)
    seal = (24, 28, 33, 0)
    rubber = (46, 49, 49, 0)
    jade = (32, 79, 76, 23)
    ceramic = (235, 226, 203, 23)
    if slim:
        shell, honey, trim = (
            (229, 224, 209, 23),
            (171, 160, 132, 23),
            (232, 168, 75, 26),
        )
    # Rear fit band slopes below the temples, leaving the brows free.
    sides = 96

    def seat(a):
        # A round shell pinches the forehead at both ends of the brow.
        # Roll the front band out by up to 5 mm, preserving both hinges.
        c = max(0.0, cos(a))
        return 0.0028 * c**2 + 0.033 * sin(a)**2 * c**6

    def contour(color, profile):
        def ring(i, j):
            z, rx, ry, dx = profile[j]
            a = tau * i / sides
            c = cos(a)
            fit = seat(a) if color in (seal, rubber) else 0.0
            return (dx + rx * c + fit, ry * sin(a), z + 0.007 * c), (i / sides, z)

        mesh.grid(sides, len(profile) - 1, ring, color, wrap=True)

    contour(
        seal,
        [
            (0.063, 0.087, 0.072, 0),
            (0.054, 0.098, 0.081, -0.001),
            (0.053, 0.106, 0.090, -0.004),
            (0.057, 0.108, 0.091, -0.005),
            (0.071, 0.109, 0.092, -0.005),
        ],
    )
    contour(rubber, [(0.055, 0.108, 0.092, -0.005), (0.059, 0.110, 0.094, -0.005)])
    # Soft binding along the lower edge of the forehead pad.
    path = []
    for j in range(-18, 19):
        a = tau * j / sides
        path.append((-.004 + .106 * cos(a) + seat(a), .090 * sin(a), .053 + .007 * cos(a)))
    mesh.tube(path, web, .0012, depth=.0015, shape=.64)
    contour(
        honey,
        [
            (0.062, 0.102, 0.091, -0.004),
            (0.064, 0.112, 0.098, -0.004),
            (0.061, 0.135, 0.106, 0.012),
            (0.062, 0.137, 0.107, 0.012),
        ],
    )
    contour(
        shell,
        [
            (0.061, 0.135, 0.106, 0.012),
            (0.0615, 0.138, 0.108, 0.012),
            (0.064, 0.139, 0.108, 0.012),
            (0.065, 0.138, 0.108, 0.012),
            (0.066, 0.136, 0.107, 0.012),
            (0.069, 0.12, 0.103, -0.005),
            (0.070, 0.118, 0.102, -0.006),
            (0.076, 0.117, 0.101, -0.007),
        ],
    )
    contour(trim, [(0.072, 0.1186, 0.1026, -0.006), (0.076, 0.118, 0.102, -0.007)])
    contour(honey, [(0.076, 0.118, 0.102, -0.007), (0.078, 0.117, 0.101, -0.007)])

    def crown(i, j):
        a, b = tau * i / sides, 0.25 * tau * j / 24
        taper = 0.001 + 0.999 * cos(b)
        x = -0.007 - 0.004 * sin(b) + 0.117 * taper * cos(a)
        y = 0.101 * taper * sin(a)
        z = 0.077 + 0.100 * sin(b) + 0.007 * cos(a) * taper
        ridges = sum(exp(-(((y - d) / 0.0065) ** 4)) for d in (-0.031, 0, 0.031))
        z += 0.005 * ridges * sin(b) ** 1.5
        return (x, y, z), (i / sides, z)

    mesh.grid(sides, 24, crown, shell, wrap=True)
    capsule(shell, -0.011, 0, 0.1816, 0.005, 0.004, 0.0009, 12)

    # Enamel plate with a raised, split bridge mark on the front.
    tilt = ((0.940, 0, 0.342), (0, 1, 0), (-0.342, 0, 0.940))
    mesh.panel((0.1038, 0.0, 0.112), (0.0025, 0.023, 0.014), 0.005, jade, axes=tilt)
    for k in (-1, 1):
        mesh.tube(
            [
                (0.1095, k * 0.015, 0.106),
                (0.1055, k * 0.006, 0.117),
                (0.1055, k * 0.002, 0.117),
            ],
            ceramic,
            0.0019,
            (0, 0, 1),
            depth=0.0014,
        )
        # The grommet, short vent array and clip follow the slope of the
        # shell. The two webbing paths straddle the pinna at ear height.
        for i in range(5):
            x = -0.050 + i * 0.013
            r = 0.101 * (1 - ((x + 0.008) / 0.117) ** 2 - 0.29**2) ** 0.5
            capsule(honey, x, k * r, 0.104, 0.0056, 0.002, 0.0046, 10)
            capsule(seal, x, k * (r + 0.001), 0.105, 0.005, 0.002, 0.003, 10)

        side = ((0, k, 0), (-k, 0, 0), (0, 0, 1))
        for x in (-0.044, 0.025):
            mesh.panel(
                (x, k * 0.096, 0.069), (0.008, 0.011, 0.014), 0.004, rubber, axes=side
            )
            mesh.panel(
                (x, k * 0.103, 0.069), (0.002, 0.009, 0.011), 0.003, ink, axes=side
            )
            capsule(alloy, x, k * 0.1055, 0.071, 0.0052, 0.0016, 0.0052, 12)
            capsule(seal, x, k * 0.107, 0.071, 0.002, 0.0007, 0.002, 8)

        def fit(x, y, z, sign=k):
            pinch = min(1, max(0, -z / 0.059))
            if slim:
                y *= 1 - 0.155 * pinch
                z += 0.0055 * pinch
            return (x, sign * y, z)

        for stripe in (0, 1):
            shift = stripe * 0.00085
            strips = (
                [
                    (0.025, 0.091, 0.061),
                    (0.026, 0.080, 0.03),
                    (0.023, 0.078, -0.004),
                    (0.019, 0.074, -0.023),
                    (0.020, 0.072, -0.029),
                ],
                [
                    (-0.043, 0.091, 0.061),
                    (-0.041, 0.077, 0.014),
                    (-0.028, 0.073, -0.010),
                    (-0.005, 0.071, -0.023),
                    (0.020, 0.072, -0.031),
                ],
            )
            for path in strips:
                mesh.tube(
                    [fit(x, y + shift, z) for x, y, z in path],
                    web if stripe else seal,
                    0.005 if stripe else 0.007,
                    (1, 0, 0),
                    depth=0.0015,
                    shape=0.46,
                )
        mesh.panel(
            fit(0.023, 0.072, -0.030), (0.003, 0.012, 0.0115), 0.004, seal, axes=side
        )
        mesh.panel(
            fit(0.023, 0.075, -0.028), (0.0015, 0.006, 0.003), 0.001, honey, axes=side
        )
        mesh.tube(
            [
                fit(0.023, 0.072, -0.035),
                fit(0.036, 0.068, -0.057),
                fit(0.048, 0.053, -0.076),
                fit(0.054, 0.034, -0.090),
                fit(0.055, 0.023, -0.093),
                fit(0.055, 0, -0.096),
            ],
            ink,
            0.0085,
            (1, 0, 0.33),
            depth=0.0015,
            shape=0.48,
        )
    part("SlimHelmet" if slim else "Helmet", pivot)
