"""Pocket commuter pass. The fitted object is 70 by 148 by 9.3 mm.
The cover glass faces -X and the two rear lenses sit above the index finger.
"""

from math import cos, sin, tau

from surfaces import Surface


def build(data, part):
    mesh = Surface(data)
    steel = (144, 139, 126, 21)
    satin = (76, 73, 70, 21)
    ceramic = (182, 184, 178, 59)
    gasket = (23, 25, 28, 23)
    black = (13, 16, 17, 28)
    optic = (44, 85, 99, 29)
    flash = (219, 198, 159, 23)
    screen = (14, 21, 29, 60)
    # The glass is pressed into a continuous, anodised perimeter.
    mesh.panel((0, 0, 0), (0.00379, 0.035, 0.074), 0.009, steel, 4)
    mesh.panel((0.00376, 0, 0), (0.00089, 0.0346, 0.0735), 0.0088, ceramic, 4)
    mesh.panel((-0.00376, 0, 0), (0.00066, 0.0346, 0.0735), 0.0088, gasket, 4)
    mesh.panel((-0.00437, 0, 0), (0.00028, 0.0328, 0.0717), 0.0077, screen, 5)

    # Index both lens barrels to the same raised metal rail.
    mesh.panel((0.00476, 0, 0.054), (0.00108, 0.03, 0.0115), 0.011, black, 4)

    def lens(y, z, profile, paint, sides=20):
        def sample(i, j):
            x, radius, nx, nr = profile[j]
            a = tau * i / sides
            u, v = cos(a), sin(a)
            xy = radius * 0.001
            return (
                (0.001 * x, y + xy * u, z + xy * v),
                (u * radius / 5.6, v * radius / 5.6),
                (nx, nr * u, nr * v),
            )

        mesh.grid(sides, len(profile) - 1, sample, paint, wrap=True)

    rim = [
        (5.6, 8.0, 0, 1),
        (6.6, 8.0, 0, 1),
        (7.2, 7.4, 1, 0.5),
        (7.24, 7.0, 1, 0),
        (7.24, 6.5, 1, 0),
        (6.8, 6.13, 0.35, -1),
    ]
    for center in (-0.017, 0.0021):
        lens(center, 0.054, rim, satin)
        lens(
            center,
            0.054,
            [(6.72, 6.24, 0, 1), (7.02, 6.13, 1, 0.6), (7.02, 5.39, 1, 0)],
            steel,
        )
        lens(
            center,
            0.054,
            [(6.77, 5.56, 1, 0.26), (7.06, 4.24, 1, 0.12), (7.23, 0, 1, 0)],
            optic,
        )
    lens(
        0.020,
        0.056,
        [(5.67, 3.1, 0.2, 1), (6.2, 2.83, 1, 0.45), (6.25, 0, 1, 0)],
        flash,
        12,
    )
    lens(
        0.020,
        0.048,
        [(5.7, 1.71, 0.2, 1), (6.03, 1.5, 1, 0.45), (6.08, 0, 1, 0)],
        satin,
        10,
    )

    # Recessed speaker slot. Frame breaks flank a slim rocker switch.
    mesh.panel((-0.00472, 0, 0.0699), (0.00021, 0.0051, 0.00069), 0.00063, black, 2)
    for side in (-1, 1):
        axes = ((0, side, 0), (-side, 0, 0), (0, 0, 1))
        for z in (-0.051, 0.051):
            mesh.panel(
                (0, 0.0349 * side, z),
                (0.00021, 0.00294, 0.00081),
                0.00045,
                gasket,
                1,
                axes,
            )
        mesh.panel(
            (0, 0.0349 * side, 0.018 * side),
            (0.00062, 0.00116, 0.0084),
            0.0011,
            satin,
            2,
            axes,
        )
    axes = ((0, 0, -1), (0, 1, 0), (1, 0, 0))
    mesh.panel((0, 0, -0.07396), (0.00022, 0.0053, 0.00147), 0.00115, black, 2, axes)
    for i in range(4):
        mesh.panel(
            (0, 0.014 + i * 0.0026, -0.07396),
            (0.00022, 0.00064, 0.00064),
            0.00059,
            gasket,
            1,
            axes,
        )
    part("Handset", (0, 0, 0))
