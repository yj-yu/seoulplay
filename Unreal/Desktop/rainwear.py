"""Eight-panel commuter umbrella. Local origin is the fist, distances in metres."""

from math import cos, pi, sin, tau

from surfaces import Surface, add

PANELS = 8
SPOKES = 12
ARC = 10
HEIGHT = 0.855
RADIUS = 0.662
SLEEVE = 0.433
CARBON = (48, 55, 61, 23)
TAPE = (92, 98, 105, 23)
STEEL = (155, 166, 173, 21)
BRASS = (191, 153, 89, 21)
RUBBER = (26, 29, 32, 23)
CORD = (125, 72, 46, 24)
REFLECTOR = (203, 206, 188, 26)
WATER = (144, 170, 189, 33)


def panel(side, u, v):
    # Rim scallops rise between the ferrules. Two shallow folds either side
    # of each rib relieve tension. All eight pieces meet on the same curve.
    a = tau * (side + u + 0.5) / PANELS
    scallop = sin(pi * u)
    radius = RADIUS * v * (1.0 - 0.066 * scallop * v**2)
    valley = -0.022 * sin(pi * v) * scallop**2
    fold = 0.0029 * sin(tau * 3 * u) * scallop * v**2
    z = HEIGHT - 0.245 * v**2 + 0.025 * scallop * v**4 + valley + fold
    return radius * cos(a), radius * sin(a), z


def build(data, part):
    surface = Surface(data)

    def spindle(center, profile, finish, sides=12):
        def sample(i, j):
            a = tau * i / sides
            z, radius = profile[j]
            p = add(center, (radius * cos(a), radius * sin(a), z))
            return p, (i / sides, z)

        surface.grid(sides, len(profile) - 1, sample, finish, wrap=True)

    # Black anodized shaft, cork grip, spring latch and locking collar.
    origin = (0.0, 0.0, 0.0)
    spindle(origin, [(-0.091, 0.0084), (0.24, 0.0084), (0.25, 0.0066), (0.855, 0.0066)], STEEL)
    spindle(
        origin,
        [
            (-0.113, 0.001),
            (-0.111, 0.015),
            (-0.105, 0.018),
            (-0.069, 0.017),
            (0.044, 0.016),
            (0.056, 0.018),
            (0.063, 0.016),
            (0.064, 0.008),
        ],
        RUBBER,
    )
    spindle(origin, [(-0.099, 0.0183), (-0.093, 0.0183)], BRASS)
    spindle(origin, [(0.036, 0.0165), (0.043, 0.0165)], BRASS)
    surface.panel((0.016, 0.0, 0.013), (0.0025, 0.007, 0.012), 0.0019, CARBON)
    surface.tube(
        [
            (0.0, 0.0, -0.088),
            (-0.011, 0.023, -0.138),
            (0.003, 0.035, -0.204),
            (0.02, 0.025, -0.222),
            (0.031, 0.007, -0.211),
            (0.013, -0.008, -0.134),
            (0.0, 0.0, -0.088),
        ],
        CORD,
        0.0037,
        (1.0, 0.0, 0.0),
        depth=0.0018,
        sides=5,
    )
    spindle(
        origin,
        [
            (SLEEVE - 0.085, 0.007),
            (SLEEVE - 0.081, 0.013),
            (SLEEVE - 0.016, 0.013),
            (SLEEVE - 0.01, 0.023),
            (SLEEVE + 0.006, 0.024),
            (SLEEVE + 0.012, 0.010),
        ],
        CARBON,
    )
    spindle(origin, [(SLEEVE - 0.052, 0.0135), (SLEEVE - 0.046, 0.0135)], BRASS)
    spindle(
        origin,
        [
            (0.803, 0.007),
            (0.811, 0.019),
            (0.838, 0.028),
            (0.852, 0.042),
            (0.862, 0.027),
            (0.865, 0.006),
        ],
        RUBBER,
    )
    spindle(origin, [(0.86, 0.008), (0.894, 0.007), (0.899, 0.004), (0.901, 0.0005)], STEEL)
    for side in range(PANELS):
        # The inner and outer surfaces share the same double-sided panel.
        def sample(i, j, side=side):
            u, v = i / ARC, 0.027 + 0.973 * j / SPOKES
            return panel(side, u, v), (u, v)

        shade = 251 if side % 2 else 229
        surface.grid(ARC, SPOKES, sample, (shade, shade, shade, 32), flip=True)
        # Double-needle binding and a beaded edge. Keep a separate narrow
        # strip so retroreflective tape survives in the UE vertex colours.
        rim = [panel(side, i / ARC, 1.0) for i in range(ARC + 1)]
        surface.tube(rim, TAPE, 0.0043, sides=5)

        def stripe(i, j, side=side):
            u, v = i / ARC, 0.967 + 0.012 * j
            return add(panel(side, u, v), (0.0, 0.0, 0.0014)), (u, v)

        surface.grid(ARC, 1, stripe, REFLECTOR, flip=True)

        # A sliding collar fans out to eight hinged stretchers. Each meets
        # the underside of a bowed rib exactly where its brass clevis sits.
        def rib(v, side=side):
            return add(panel(side, 0.0, v), (0.0, 0.0, -0.006))

        surface.tube(
            [rib(0.025 + 0.975 * i / SPOKES) for i in range(SPOKES + 1)], CARBON, 0.0044, sides=6
        )
        a = tau * (side + 0.5) / PANELS
        collar = (0.016 * cos(a), 0.016 * sin(a), SLEEVE)
        joint = rib(0.46)
        surface.tube([collar, joint], STEEL, 0.0036, depth=0.0053, sides=6, shape=0.66)
        spindle(joint, [(-0.011, 0.005), (-0.007, 0.010), (0.003, 0.010), (0.007, 0.006)], BRASS, 8)
        for attach in (0.68, 0.865):
            surface.tube([rib(attach - 0.006), rib(attach + 0.006)], TAPE, 0.0064, sides=6)
        tip = rib(1.0)
        surface.tube(
            [rib(0.964), add(tip, (0.008 * cos(a), 0.008 * sin(a), -0.004))], BRASS, 0.0064, sides=7
        )
        spindle(
            tip,
            [(-0.022, 0.0005), (-0.02, 0.0032), (-0.017, 0.0041), (-0.012, 0.003), (-0.003, 0.0014)],
            WATER,
            6,
        )

    part("Canopy", origin)
