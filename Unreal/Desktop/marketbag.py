"""A gusseted market tote and a paid courier's document case.

Both origins sit in the closed palm. Dimensions are in metres, with the
printed face on the outward side of the left leg.
"""

from math import cos, pi, sin, tau

from surfaces import Surface, add, curve

WEBBING = (76, 58, 44, 24)
LEATHER = (103, 63, 43, 23)
EDGE = (39, 28, 24, 23)
BINDING = (60, 100, 80, 24)
CANVAS = (216, 201, 164, 24)
PIPING = (170, 144, 106, 24)
SNAP = (171, 121, 65, 21)
OUTSIDE = (0.0, -1.0, 0.0)
FRONT = (1.0, 0.0, 0.0)
UP = (0.0, 0.0, 1.0)


def build(data, part):
    mesh = Surface(data)
    face = (OUTSIDE, FRONT, UP)

    def stitch(points, color, r=0.0015):
        mesh.tube(points, color, r, OUTSIDE, sides=5)

    # Cross-section stretches around the contents. Draw both walls as
    # continuous rings so the low, open lip is visible from a high camera.
    def wall(a, t, inset=0.0):
        x = curve(cos(a), 0.32)
        y = curve(sin(a), 0.27)
        tension = 0.007 * (sin(6.0 * a + 2.0) + 0.62 * cos(3.0 * a))
        depth = 0.079 - 0.012 * t + 0.0064 * sin(t * pi) + tension * t**2
        crease = sin(11.0 * a + t * 6.0) * sin(2.2 + t * 11.0 + 2.0 * x)
        rim = 0.0042 * cos(4.0 * a) + 0.0117 * sin(2.0 * a - 0.7)
        return (
            x * (0.128 + 0.022 * t - inset + 0.003 * crease),
            y * (depth - inset + 0.0036 * crease),
            -0.442 + 0.272 * t - rim * t**4 + 0.004 * x,
        )

    for inside in (False, True):
        high = 9 if inside else 19

        def sample(i, j, high=high, inside=inside):
            t = j / high
            p = wall(tau * i / 44, t, 0.003 if inside else 0.0)
            return p, (i / 44, t)

        mesh.grid(
            44,
            high,
            sample,
            (139, 121, 96, 24) if inside else CANVAS,
            wrap=True,
            flip=inside,
        )
    mesh.panel((0, 0, -0.438), (0.127, 0.079, 0.009), 0.008, WEBBING)
    for t in (0.006, 0.958, 1.0):
        rim = [wall(tau * i / 44, t) for i in range(45)]
        mesh.tube(
            rim,
            PIPING if t < 0.99 else BINDING,
            0.0013 if t < 0.99 else 0.0027,
            UP,
            sides=6,
        )

    # Twin handle loops, folded together at the grip, flare to the seams.
    for side in (-1.0, 1.0):
        for end in (-1.0, 1.0):
            path = [
                (0.0, side * 0.004, 0),
                (0.045 * end, side * 0.005, 0),
                (0.056 * end, side * 0.009, -0.012),
                (0.066 * end, side * 0.034, -0.067),
                (0.083 * end, side * 0.061, -0.137),
                (0.086 * end, side * 0.074, -0.193),
                (0.087 * end, side * 0.086, -0.354),
                (0.088 * end, side * 0.081, -0.407),
                (0.084 * end, side * 0.075, -0.431),
            ]
            mesh.tube(path, BINDING, 0.005, OUTSIDE, depth=0.010, sides=8, shape=0.34)
            mesh.panel(
                (0.086 * end, side * 0.080, -0.201),
                (0.0023, 0.0042, 0.0042),
                0.004,
                SNAP,
                sides=2,
                axes=face,
            )
    mesh.tube([(-0.053, 0, 0), (0.053, 0, 0)], LEATHER, 0.011, OUTSIDE, sides=10)
    # Outside patch, border thread, a two-colour sprout mark and care tab.
    mesh.panel((0, -0.084, -0.319), (0.006, 0.072, 0.068), 0.008, BINDING, axes=face)
    for k in (-1, 1):
        stitch(
            [(0.066 * k, -0.090, -0.379), (0.066 * k, -0.090, -0.258)], PIPING, 0.0009
        )
        stitch(
            [
                (0, -0.092, -0.329),
                (k * 0.022, -0.092, -0.297),
                (k * 0.035, -0.092, -0.292),
                (k * 0.030, -0.092, -0.311),
                (k * 0.017, -0.092, -0.325),
                (0, -0.092, -0.329),
            ],
            CANVAS,
        )
    stitch([(0, -0.092, -0.310), (0, -0.092, -0.351)], CANVAS, 0.002)
    stitch([(-0.024, -0.092, -0.351), (0.024, -0.092, -0.351)], CANVAS)
    mesh.panel(
        (0.106, -0.084, -0.354), (0.0032, 0.010, 0.024), 0.001, LEATHER, axes=face
    )

    # A folded paper packet and three slightly bent bunches of green onions.
    mesh.panel((-0.060, -0.002, -0.193), (0.063, 0.045, 0.096), 0.009, PIPING)
    mesh.panel((-0.060, -0.002, -0.107), (0.067, 0.049, 0.009), 0.004, CANVAS)
    for k in range(3):
        p = (0.088 - 0.017 * k, 0.028 * k - 0.030, -0.161)
        mesh.tube(
            [add(p, (-0.024, 0, -0.078)), p, add(p, (0.019, 0, 0.043))],
            (201, 208, 142, 0),
            0.013,
            FRONT,
            sides=7,
        )
        for j in range(3):
            length = 0.167 + 0.02 * sin(2 * k + j)
            dx, dy = 0.087 + 0.032 * j, 0.017 * k - 0.026 * j
            leaf = [
                (
                    p[0] + t * dx,
                    p[1] + t * t * dy,
                    p[2] + length * t * (1.21 - t * 0.32),
                )
                for t in (0.18, 0.43, 0.7, 1.0)
            ]
            mesh.tube(
                leaf,
                (65 + 19 * j, 105 + 8 * k, 60, 0),
                0.0072,
                FRONT,
                depth=0.0051,
                sides=6,
            )
    mesh.tube(
        [
            (0.105 + 0.021 * cos(tau * i / 14), 0.043 * sin(tau * i / 14), -0.127)
            for i in range(15)
        ],
        PIPING,
        0.0040,
        UP,
        depth=0.0016,
        sides=5,
    )
    part("MarketBag", (0, 0, 0))

    # Rigid sample case. The front panel, hand roll and both zipper pulls
    # remain separate at grazing angles. No lighting is baked into the metal.
    navy = (46, 55, 63, 24)
    for s in (-1, 1):
        mesh.tube(
            [
                (-0.084, 0.026 * s, -0.110),
                (-0.068, 0.012 * s, -0.013),
                (-0.052, 0.006 * s, 0),
                (0.052, 0.006 * s, 0),
                (0.068, 0.012 * s, -0.013),
                (0.084, 0.026 * s, -0.110),
            ],
            LEATHER,
            0.008,
            OUTSIDE,
            shape=0.45,
        )
        mesh.panel((0.083 * s, 0, -0.106), (0.019, 0.041, 0.009), 0.006, SNAP, sides=2)
    mesh.panel((0, 0, -0.239), (0.057, 0.193, 0.132), 0.016, navy, axes=face)
    mesh.panel((0, 0, -0.239), (0.007, 0.196, 0.135), 0.014, EDGE, axes=face)
    mesh.panel((0, -0.059, -0.265), (0.009, 0.17, 0.074), 0.008, navy, axes=face)
    stitch([(-0.159, -0.069, -0.205), (0.159, -0.069, -0.205)], EDGE, 0.0032)
    mesh.panel((-0.104, -0.071, -0.211), (0.004, 0.008, 0.006), 0.002, SNAP, axes=face)
    mesh.panel(
        (-0.109, -0.073, -0.229), (0.002, 0.006, 0.017), 0.004, LEATHER, axes=face
    )
    mesh.panel(
        (0.097, -0.069, -0.308), (0.001, 0.043, 0.011), 0.002, WEBBING, axes=face
    )
    part("Case", (0, 0, 0))
