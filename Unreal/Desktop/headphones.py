"""Closed-back studio headphones with a padded bridge and sprung ear cups."""

from math import cos, sin, tau

from surfaces import curve


def headphones(mesh):
    padding = (45, 43, 41, 58)
    seam = (27, 28, 29, 24)
    shell = (48, 55, 59, 23)
    recess = (18, 22, 26, 23)
    titanium = (140, 145, 142, 21)
    chestnut = (162, 99, 59, 21)
    edge = (72, 76, 81, 21)

    def arc(r, h, x):
        for i in range(49):
            phi = tau * (0.034 + i * 0.432 / 48)
            yield x, r * curve(cos(phi), 0.89), 0.044 + h * curve(sin(phi), 0.89)

    forward = (1, 0, 0)
    mesh.tube(
        list(arc(0.101, 0.131, -0.008)),
        padding,
        0.0146,
        forward,
        depth=0.008,
        sides=16,
        shape=0.64,
    )
    mesh.tube(
        list(arc(0.1054, 0.137, -0.008)),
        shell,
        0.0139,
        forward,
        depth=0.0038,
        sides=16,
        shape=0.53,
    )
    for side in (-1, 1):
        mesh.tube(list(arc(0.105, 0.135, -0.008 + side * 0.0136)), edge, 0.00087)

    for k in (-1, 1):
        # Each row sets the distance from the head and the two radii in mm.
        # Roll the bottom of the seal back towards the jaw. Tilt the oval
        # slightly to match the incline of the ear. No poles at the chin.
        def contour(rows, finish, leather=False, steps=48, k=k):
            def point(i, j):
                a = tau * i / steps
                y, w, h = rows[j]
                scale = 0.91
                if not w:
                    return (-0.003, k * y * 0.001, 0.018), (i / steps, j), (0, k, 0)
                x, z = w * curve(cos(a), scale), h * curve(sin(a), scale)
                if leather:
                    wrinkle = 0.4 * sin(17 * a + 0.044 * y) + 0.2 * sin(11 * a - 0.39)
                    x += wrinkle * cos(a)
                    z += wrinkle * sin(a)
                depth = y + min(z, 0) * 0.107 + z * 0.029
                x, z = x - 0.104 * z, z + 0.104 * x
                return ((x - 3) * 0.001, k * depth * 0.001, (18 + z) * 0.001), (
                    i / steps,
                    j,
                )

            mesh.grid(steps, len(rows) - 1, point, finish, wrap=True, flip=k > 0)

        contour(
            [
                (99, 23, 33),
                (90, 21, 31),
                (82, 20, 30),
                (77, 22, 32),
                (74, 26, 36),
                (73, 31, 41),
                (74, 35.5, 45.5),
                (77, 39, 49),
                (82, 41, 51),
                (90, 41.5, 51.5),
                (95, 41, 51),
                (98, 39.5, 49.5),
                (100, 36, 46),
            ],
            padding,
            True,
        )
        contour(
            [(93, 41, 51), (94, 41.85, 51.9), (95, 41.9, 51.8), (96, 40, 50)],
            seam,
            True,
        )
        contour(
            [(97, 39.6, 49.6), (98, 40.6, 50.6), (100, 40.5, 50.5), (101, 38.5, 48.5)],
            recess,
        )
        contour(
            [(99.5, 39, 49), (101, 41.4, 51.4), (103, 41.3, 51.3), (104, 40, 50)], edge
        )
        contour(
            [
                (103.1, 40.8, 50.8),
                (105, 41.4, 51.4),
                (109, 40.9, 50.9),
                (111.5, 39, 49),
                (114.2, 35, 45),
                (116, 31, 41),
                (116.2, 29, 39),
            ],
            shell,
        )
        contour(
            [
                (115.2, 32, 42),
                (116, 31.8, 41.8),
                (117, 30.8, 40.8),
                (117.4, 29.7, 39.7),
                (116, 28.8, 38.8),
            ],
            titanium,
        )
        contour(
            [
                (116, 30, 40),
                (117, 29, 39),
                (117.3, 27.6, 37.6),
                (118, 18, 24),
                (118.4, 6, 9),
                (118.5, 0, 0),
            ],
            edge,
        )
        # A short pair of polished slides join the cushioned headband
        # to the floating outer plate. The yoke turns on the inset pivot.
        mesh.panel((-0.008, k * 0.101, 0.080), (0.0153, 0.00934, 0.0067), 0.003, shell)
        mesh.panel(
            (-0.008, k * 0.1018, 0.0759), (0.0155, 0.0097, 0.00085), 0.00058, titanium
        )
        for shift in (-0.0058, 0.0058):
            mesh.tube(
                [
                    (-0.008 + shift, y * k, z)
                    for y, z in [
                        (0.096, 0.104),
                        (0.103, 0.092),
                        (0.109, 0.081),
                        (0.112, 0.062),
                    ]
                ],
                titanium,
                0.00232,
                forward,
                depth=0.0018,
                sides=10,
            )
        mesh.tube(
            [
                (-0.008, 0.111 * k, 0.073),
                (-0.008, 0.114 * k, 0.066),
                (-0.008, 0.117 * k, 0.054),
                (-0.007, 0.120 * k, 0.047),
                (-0.0045, 0.121 * k, 0.035),
                (-0.003, 0.121 * k, 0.018),
            ],
            shell,
            0.0098,
            forward,
            depth=0.0032,
            sides=12,
            shape=0.56,
        )
        contour(
            [(117, 11, 11), (119, 12.1, 12.1), (123, 11.8, 11.8), (124.3, 10.5, 10.5)],
            shell,
            steps=28,
        )
        contour(
            [(124, 10.9, 10.9), (125, 10, 10), (125.3, 9.3, 9.3), (124.6, 8.7, 8.7)],
            chestnut,
            steps=28,
        )
        contour([(124.5, 9, 9), (125, 8.4, 8.4), (125, 0, 0)], recess, steps=28)
        for mark in range(3):
            w = 0.0028 if mark == 1 else 0.0016
            mesh.panel(
                (-0.003 + (mark - 1) * 0.0031, 0.1251 * k, 0.018),
                (0.00072, 0.00047, w),
                0.00037,
                titanium,
                2,
            )
