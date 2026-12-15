"""Seoul 2035 service chassis. All dimensions in metres, X forward.
The attendant and the courier share their armature and optics. Only the
courier is fitted with the sealed medicine compartment.
"""

from math import cos, sin, tau

from surfaces import Surface, curve

case = (217, 213, 196, 23)
edge = (149, 158, 158, 21)
bone = (245, 243, 226, 23)
alloy = (96, 106, 112, 21)
titanium = (51, 61, 66, 21)
rubber = (26, 32, 34, 0)
recess = (13, 18, 23, 0)
glass = (23, 38, 41, 28)
orange = (220, 101, 45, 27)
lit = (141, 213, 211, 13)
amber = (246, 154, 66, 13)
X = (1, 0, 0)
Y = (0, 1, 0)
Z = (0, 0, 1)


class Housing(Surface):
    def molded(self, center, axis, profile, material, sides=32, shape=1.0):
        # Cross-section normals are shared only within a single finish.
        # End faces have explicit axial normals. UVs on a glass objective
        # are planar so the internal rings stay concentric when it tilts.
        rx = max(entry[1] for entry in profile)
        rz = max(entry[2] for entry in profile)

        def orient(d, u, v):
            return (d, u, v) if axis == X else (v, d, u) if axis == Y else (u, v, d)

        def vertex(i, j):
            d, w, h = profile[j]
            a = tau * i / sides
            u = w * curve(cos(a), shape)
            v = h * curve(sin(a), shape)
            p = tuple(a + b for a, b in zip(center, orient(d, u, v)))
            uv = u / rx, v / rz
            if w == 0 and h == 0:
                return p, uv, orient(1 if j else -1, 0, 0)
            return p, uv

        self.grid(sides, len(profile) - 1, vertex, material, wrap=True)

    def disk(self, center, axis, h, r, material, sides=20):
        bevel = min(0.0032, h * 0.54, r * 0.25)
        b = r - bevel
        self.molded(
            center,
            axis,
            [(-h, 0, 0), (-h, b, b), (-h + bevel, r, r), (h - bevel, r, r), (h, b, b), (h, 0, 0)],
            material,
            sides,
        )

    def display(self, location, w, h, code):
        # Compression seal, thin brushed lip and a single continuous curved
        # cover. Its UVs describe the projection of the physical LCD.
        for x, k, paint in (
            (-0.017, 1.14, rubber),
            (-0.01, 1.085, edge),
            (-0.004, 1.06, titanium),
            (0, 1, (15, 30, 38, code)),
        ):
            self.molded(
                location,
                X,
                [
                    (x - 0.06, k * w * 0.89, k * h * 0.95),
                    (x - 0.018, k * w, k * h),
                    (x - 0.008, k * w * 0.986, k * h * 0.971),
                    (x - 0.003, k * w * 0.921, k * h * 0.907),
                    (x, k * w * 0.73, k * h * 0.77),
                    (x + 0.003, k * w * 0.42, k * h * 0.46),
                    (x + 0.004, 0, 0),
                ],
                paint,
                64,
                0.48,
            )


def build(data, part):
    surface = Housing(data)
    panel, tube, molded, disk = surface.panel, surface.tube, surface.molded, surface.disk

    # Three separable shells: the rear processor, camera sled and brow.
    # Keep the lower rim above the throat throughout the full scan arc.
    molded(
        (-0.008, 0, 0.009),
        X,
        [
            (-0.132, 0, 0),
            (-0.132, 0.066, 0.067),
            (-0.118, 0.104, 0.087),
            (-0.086, 0.127, 0.103),
            (-0.029, 0.141, 0.110),
            (0.044, 0.139, 0.106),
            (0.094, 0.121, 0.091),
            (0.119, 0.088, 0.068),
            (0.126, 0, 0),
        ],
        titanium,
        40,
        0.70,
    )
    molded(
        (0, 0, 0),
        Z,
        [
            (-0.114, 0, 0),
            (-0.114, 0.084, 0.087),
            (-0.109, 0.111, 0.116),
            (-0.089, 0.129, 0.132),
            (-0.071, 0.135, 0.136),
            (-0.064, 0.131, 0.133),
        ],
        case,
        44,
        0.59,
    )
    molded(
        (0, 0, 0.003),
        Z,
        [
            (0.075, 0.129, 0.139),
            (0.079, 0.138, 0.141),
            (0.101, 0.136, 0.140),
            (0.119, 0.121, 0.126),
            (0.127, 0.101, 0.111),
            (0.130, 0.060, 0.077),
            (0.130, 0, 0),
        ],
        case,
        48,
        0.63,
    )
    molded(
        (0, 0, 0.003),
        Z,
        [(0.068, 0.129, 0.132), (0.071, 0.135, 0.138), (0.076, 0.132, 0.138), (0.079, 0.131, 0.134)],
        rubber,
        44,
        0.63,
    )
    molded((0, 0, 0.003), Z, [(0.082, 0.139, 0.142), (0.086, 0.139, 0.142)], orange, 48, 0.63)
    # Dark panoramic cover. Rounded visor corners hold reflected street light.
    for x, w, h, shade in [
        (0.095, 0.137, 0.079, rubber),
        (0.105, 0.132, 0.073, alloy),
        (0.110, 0.129, 0.070, glass),
    ]:
        molded(
            (x, 0, 0.007),
            X,
            [
                (-0.058, w * 0.94, h * 0.85),
                (-0.017, w, h),
                (0.006, w, h * 0.99),
                (0.022, w * 0.94, h * 0.92),
                (0.033, w * 0.74, h * 0.85),
                (0.039, w * 0.36, h * 0.51),
                (0.040, 0, 0),
            ],
            shade,
            48,
            0.53,
        )

    # A large stabilised colour camera, a second wide angle lens and a
    # separate depth sensor. Deliberately break the face's mirror symmetry.
    for y, z, radius in ((0.049, 0.009, 0.049), (-0.047, 0.024, 0.025), (-0.089, 0.021, 0.013)):

        def lens(steps, finish, y=y, z=z, radius=radius):
            molded((0, y, z), X, [(d, r * radius, r * radius) for d, r in steps], finish, 48)

        lens([(0.126, 0.76), (0.142, 1.0), (0.151, 0.98), (0.156, 0.90), (0.156, 0.80)], titanium)
        lens([(0.155, 0.88), (0.157, 0.86), (0.157, 0.83)], edge)
        lens([(0.155, 0.83), (0.156, 0.82), (0.156, 0.64)], recess)
        lens([(0.156, 0.725), (0.157, 0.70), (0.157, 0.68)], lit if y > 0 else alloy)
        lens([(0.155, 0.66), (0.157, 0.61), (0.159, 0.44), (0.161, 0.21), (0.1615, 0)], (28, 54, 76, 29))
    panel((0.147, -0.052, -0.024), (0.005, 0.042, 0.008), 0.007, recess, 2)
    for j in range(3):
        panel((0.152, -0.033 - j * 0.014, -0.024), (0.001, 0.004, 0.0017), 0.0013, lit if j == 0 else edge, 2)
    for sign in (-1, 1):
        # Two vents, a recessed fastener and a yaw bearing on each side.
        for i in range(3):
            panel((0.071, sign * 0.134, 0.101 - i * 0.006), (0.012, 0.002, 0.0015), 0.001, recess, 2)
        for radius, depth, finish in [
            (0.067, 0.129, rubber),
            (0.061, 0.137, edge),
            (0.058, 0.144, case),
            (0.044, 0.148, titanium),
            (0.036, 0.150, orange),
            (0.031, 0.152, alloy),
        ]:
            disk((-0.023, sign * depth, 0.009), Y, 0.006, radius, finish, 24)
        for j in range(4):
            a = tau * (j + 0.5) / 4
            disk(
                (-0.023 + 0.049 * cos(a), sign * 0.151, 0.009 + 0.049 * sin(a)),
                Y,
                0.0018,
                0.003,
                titanium,
                10,
            )
        panel((0.125, sign * 0.087, -0.079), (0.005, 0.008, 0.0034), 0.002, edge, 2)

    # Lower grille, paired microphones, inspection notch and cooling fins.
    disk((0.153, -0.079, -0.024), X, 0.001, 0.0026, amber, 14)
    for j in range(-7, 8):
        panel((0.134 - 0.004 * (j / 7) ** 2, j * 0.008, -0.084), (0.002, 0.0016, 0.004), 0.0013, recess, 1)
    for j in range(7):
        panel((-0.139, 0, 0.057 - j * 0.014), (0.003, 0.069, 0.0036), 0.0028, recess, 2)
    panel((-0.144, 0, -0.041), (0.002, 0.024, 0.003), 0.002, lit, 2)
    part("BotHead", (0.039, 0, 1.582))

    # Torso. Bellows flex under the floating breastplate. Shoulder pivots
    # remain at the same heights used by the skin rig and photo poses.
    disk((0, 0, 0.464), Z, 0.083, 0.068, titanium, 24)
    for i in range(4):
        disk((0, 0, 0.438 + i * 0.02), Z, 0.005, 0.077, rubber)
    molded(
        (-0.009, 0, 0),
        Z,
        [
            (-0.105, 0.101, 0.125),
            (-0.049, 0.117, 0.137),
            (0.082, 0.094, 0.109),
            (0.173, 0.102, 0.117),
            (0.28, 0.135, 0.159),
            (0.375, 0.119, 0.179),
            (0.411, 0.092, 0.107),
            (0.429, 0.072, 0.086),
        ],
        titanium,
        32,
        0.62,
    )
    molded(
        (-0.009, 0, 0),
        Z,
        [
            (-0.123, 0.078, 0.085),
            (-0.099, 0.123, 0.146),
            (-0.07, 0.131, 0.152),
            (-0.026, 0.128, 0.147),
            (-0.015, 0.122, 0.146),
        ],
        case,
        32,
        0.61,
    )
    for i in range(4):
        z = 0.008 + 0.031 * i
        molded(
            (-0.006, 0, z),
            Z,
            [(-0.009, 0.114, 0.126), (-0.004, 0.121, 0.132), (0.005, 0.123, 0.131), (0.012, 0.111, 0.126)],
            rubber,
            24,
            0.63,
        )
    molded(
        (0.001, 0, 0),
        Z,
        [
            (0.108, 0.114, 0.131),
            (0.115, 0.134, 0.139),
            (0.159, 0.156, 0.157),
            (0.225, 0.161, 0.165),
            (0.345, 0.155, 0.174),
            (0.379, 0.143, 0.171),
            (0.402, 0.116, 0.144),
            (0.408, 0.071, 0.095),
        ],
        case,
        40,
        0.63,
    )
    molded((0.001, 0, 0), Z, [(0.139, 0.15, 0.154), (0.157, 0.158, 0.159)], orange, 40, 0.63)
    molded((0.001, 0, 0), Z, [(0.167, 0.160, 0.161), (0.171, 0.160, 0.161)], alloy, 40, 0.63)
    # Stamped service plate, air intake and charge reader.
    panel((0.154, 0.009, 0.273), (0.011, 0.113, 0.076), 0.025, alloy)
    panel((0.165, 0.009, 0.273), (0.004, 0.110, 0.073), 0.022, bone)
    panel((0.169, -0.046, 0.27), (0.003, 0.042, 0.057), 0.012, titanium)
    for j in range(9):
        panel((0.172, -0.046, 0.312 - j * 0.010), (0.001, 0.032, 0.0021), 0.0014, recess, 1)
    panel((0.169, 0.057, 0.235), (0.002, 0.045, 0.013), 0.006, rubber, 2)
    for j in range(6):
        panel((0.171, 0.090 - 0.013 * j, 0.235), (0.002, 0.0045, 0.006), 0.0016, lit if j < 4 else rubber, 1)
    for y in (-0.085, 0.103):
        for z in (0.216, 0.33):
            disk((0.169, y, z), X, 0.0016, 0.0033, alloy, 8)
    for sign in (-1, 1):
        disk((0.007, 0.181 * sign, 0.361), Y, 0.018, 0.085, titanium)
        disk((0.007, 0.201 * sign, 0.361), Y, 0.009, 0.071, alloy)
        tube(
            [
                (-0.048, 0.124 * sign, 0.138),
                (-0.049, 0.137 * sign, 0.091),
                (-0.041, 0.133 * sign, 0.033),
                (-0.011, 0.111 * sign, -0.027),
            ],
            orange,
            0.006,
            X,
        )
    part("BotBody", (0, 0, 0.994))

    # Cut vinyl numerals. Use the same piece for the two renderers so
    # these remain readable in a photo even when the HUD is hidden.
    for digit in (3, 7):

        def stroke(path):
            tube(
                [(0.1694, 0.078 - 0.018 * x, 0.29 + 0.025 * y) for x, y in path],
                titanium,
                0.0007,
                X,
                depth=0.0044,
                sides=8,
                shape=0.42,
            )

        def arc(t):
            return curve(cos(t), 0.72) * 0.8, curve(sin(t), 0.72)

        stroke([arc(tau * i / 32) for i in range(33)])
        if digit == 7:
            stroke([(1.54, 1), (3.27, 1)])
            stroke([(3.04, 0.98), (2.03, -1.09)])
        else:
            for half in (-1, 1):
                stroke(
                    [
                        (2.38 + 0.81 * cos(t), half * (0.5 + 0.5 * sin(t)))
                        for t in (tau * (0.441 - 0.691 * i / 20) for i in range(21))
                    ]
                )
        part("BotID0" + str(digit), (0, 0, 0.994))

    # Duri's removable cargo case. The shelter attendant wears no case.
    panel((-0.244, 0, 0.165), (0.124, 0.208, 0.276), 0.042, titanium, 4)
    panel((-0.241, 0, 0.399), (0.131, 0.214, 0.062), 0.027, orange)
    panel((-0.368, 0, 0.127), (0.009, 0.182, 0.195), 0.026, alloy)
    panel((-0.379, 0, 0.114), (0.005, 0.163, 0.162), 0.019, case)
    for j in (-1, 1):
        panel((-0.379, j * 0.122, 0.346), (0.014, 0.028, 0.043), 0.005, rubber)
        panel((-0.391, j * 0.122, 0.336), (0.006, 0.022, 0.02), 0.005, edge)
        panel((-0.379, j * 0.164, -0.057), (0.009, 0.025, 0.006), 0.004, amber)
    for j in range(3):
        panel((-0.386, 0, 0.054 + 0.034 * j), (0.004, 0.107, 0.007), 0.004, orange)
    part("BotCargo", (0, 0, 0.994))

    # Gearbox, ram, and the removable covers for each arm and leg. The
    # bearing belongs to the child joint. Keep the inner face flat to
    # leave enough room for the arms to swing alongside the case.
    for sign, side in [(-1, "L"), (1, "R")]:
        for name, x, y, z, span, r in (
            ("Hip", 0, 0.092, 0.946, 0.432, 0.079),
            ("Knee", 0.012, 0.092, 0.514, 0.415, 0.068),
            ("Arm", 0.01, 0.211, 1.39, 0.262, 0.063),
            ("Hand", 0.006, 0.216, 1.128, 0.245, 0.054),
        ):
            lower = name in ("Knee", "Hand")
            upper = name == "Arm"
            depth = r * 0.92
            disk((0, 0, 0), Y, depth * 0.81, r, rubber)
            if upper:
                molded(
                    (0, 0, 0),
                    Z,
                    [
                        (-0.036, 0.068, 0.058),
                        (-0.029, 0.077, 0.064),
                        (0.011, 0.080, 0.069),
                        (0.041, 0.072, 0.062),
                        (0.06, 0.054, 0.05),
                        (0.073, 0.029, 0.029),
                        (0.075, 0, 0),
                    ],
                    case,
                    24,
                    0.72,
                )
                molded((0, 0, 0), Z, [(-0.022, 0.0785, 0.066), (-0.009, 0.08, 0.068)], orange, 24, 0.72)
                panel((0.078, 0, 0.014), (0.004, 0.035, 0.016), 0.006, alloy, 2)
                panel((0.082, 0, 0.014), (0.002, 0.031, 0.011), 0.005, titanium, 2)
                for index in range(3):
                    panel((0.085, -0.017 + 0.017 * index, 0.014), (0.001, 0.005, 0.005), 0.002, edge, 1)
            for factor, rad, finish in [
                (0.82, 0.78, alloy),
                (0.94, 0.61, edge),
                (1.03, 0.5, titanium),
                (1.11, 0.27, orange if upper else alloy),
            ]:
                disk((0, sign * depth * factor, 0), Y, 0.006, rad * r, finish, 16)
            disk((0, sign * (depth * 1.11 + 0.007), 0), Y, 0.0024, r * 0.12, recess, 8)
            disk((0, 0, -span * 0.5), Z, span * 0.5, r * 0.55, titanium, 14)
            for i in (-1, 1):
                disk((i * 0.57 * r, 0, -span * 0.5), Z, span * 0.4, r * 0.14, edge, 10)
            # The cuff and its expansion joint are narrower at the wrist.
            a = -span + 0.64 * r
            b = -0.9 * r
            t = 0.77 if lower else 0.88
            molded(
                (0, 0, 0),
                Z,
                [
                    (a, 0.64 * r, 0.64 * r),
                    (a + 0.006, t * r, t * r),
                    (a + 0.019, t * r, t * r),
                    (b - 0.037, 1.05 * r, r * 0.98),
                    (b - 0.014, 1.11 * r, r),
                    (b, 1.04 * r, 0.93 * r),
                    (b + 0.006, r * 0.66, r * 0.65),
                ],
                case if lower or upper else alloy,
                20,
                0.70,
            )
            molded(
                (0, 0, 0),
                Z,
                [(a + 0.009, (t + 0.031) * r, (t + 0.03) * r), (a + 0.028, (t + 0.056) * r, (t + 0.06) * r)],
                orange if lower else rubber,
                20,
                0.70,
            )
            panel((0.98 * r, 0, b - 0.036), (0.011, 0.53 * r, 0.033), 0.01, titanium, 2)
            for j in range(3):
                panel((1.11 * r, 0, b - 0.05 + 0.014 * j), (0.0015, 0.37 * r, 0.0023), 0.001, edge, 1)
            if name == "Hand":
                # Opposed thumb and four paired segments. The edges of
                # the graphite pads meet in the neutral gripping pose.
                disk((0, 0, -0.243), Z, 0.016, 0.036, rubber, 16)
                panel((0, 0, -0.285), (0.043, 0.025, 0.037), 0.014, titanium, 2)
                panel((0, 0.023 * sign, -0.283), (0.038, 0.005, 0.025), 0.008, case, 2)
                for k in range(4):
                    fx = 0.03 - 0.02 * k
                    tip = -0.373 + 0.004 * abs(k - 1) + 0.007 * (k == 3)
                    tube(
                        [
                            (fx, 0.006 * sign, -0.311),
                            (fx, 0.009 * sign, -0.329),
                            (fx, 0.002 * sign, -0.352),
                            (fx, -0.014 * sign, tip),
                        ],
                        alloy,
                        0.008,
                        X,
                        depth=0.009,
                        sides=8,
                        shape=0.68,
                    )
                    disk((fx, 0.008 * sign, -0.329), Y, 0.010, 0.0085, rubber, 10)
                    panel((fx, -0.014 * sign, tip), (0.008, 0.009, 0.010), 0.005, rubber, 1)
                tube(
                    [
                        (0.024, -0.016 * sign, -0.273),
                        (0.043, -0.029 * sign, -0.291),
                        (0.046, -0.037 * sign, -0.314),
                        (0.034, -0.041 * sign, -0.329),
                    ],
                    edge,
                    0.011,
                    X,
                )
            part("Bot" + name + side, (x, y * sign, z))

        # Shock-isolated ankle and a two-piece rocker sole. The lowest
        # tread is 117 mm below the pivot, per Motion::sole in CastMotion.h.
        disk((0, 0, 0), Y, 0.051, 0.049, titanium, 16)
        disk((0, 0.053 * sign, 0), Y, 0.007, 0.036, edge, 16)
        molded(
            (0.059, 0, 0),
            Z,
            [
                (-0.102, 0.11, 0.055),
                (-0.094, 0.133, 0.069),
                (-0.065, 0.133, 0.068),
                (-0.052, 0.122, 0.066),
                (-0.034, 0.087, 0.061),
                (-0.018, 0.066, 0.044),
                (-0.01, 0.042, 0.031),
            ],
            case,
            24,
            0.58,
        )
        molded(
            (0.056, 0, 0),
            Z,
            [
                (-0.111, 0, 0),
                (-0.111, 0.117, 0.058),
                (-0.105, 0.136, 0.069),
                (-0.081, 0.14, 0.071),
                (-0.076, 0.135, 0.067),
            ],
            rubber,
            24,
            0.57,
        )
        for j in range(7):
            panel(
                (-0.048 + 0.034 * j, 0, -0.11),
                (0.012, 0.057 if j in (0, 6) else 0.063, 0.007),
                0.004,
                alloy,
                1,
            )
        part("BotBoot" + side, (-0.007, 0.092 * sign, 0.099))


def recorder(data, part):
    """MOA field recorder. Foam-suspended stereo capsules above the ducts."""
    m = Housing(data)
    panel, disk, tube, molded = m.panel, m.disk, m.tube, m.molded
    zero = (0, 0, 0)
    warning = (228, 90, 37, 23)
    molded(
        zero,
        Z,
        [
            (-0.196, 0, 0),
            (-0.186, 0.131, 0.147),
            (-0.152, 0.176, 0.196),
            (-0.106, 0.195, 0.217),
            (0.023, 0.209, 0.229),
            (0.103, 0.196, 0.218),
            (0.159, 0.161, 0.184),
            (0.178, 0.108, 0.125),
            (0.178, 0, 0),
        ],
        case,
        48,
        0.7,
    )
    molded(
        zero,
        Z,
        [
            (-0.182, 0.145, 0.167),
            (-0.17, 0.175, 0.192),
            (-0.133, 0.196, 0.213),
            (-0.122, 0.196, 0.219),
            (-0.116, 0.192, 0.215),
        ],
        warning,
        44,
        0.7,
    )
    disk(zero, Z, 0.201, 0.116, rubber, 32)
    for z, r, finish in (
        (0.177, 0.121, alloy),
        (0.184, 0.12, rubber),
        (0.193, 0.109, warning),
        (0.20, 0.093, bone),
        (0.207, 0.081, titanium),
    ):
        disk((0, 0, z), Z, 0.006, r, finish)
    # Roof antenna, elastomer base and a dim amber locator.
    disk((-0.043, 0, 0.251), Z, 0.046, 0.008, alloy, 12)
    disk((-0.043, 0, 0.215), Z, 0.011, 0.019, rubber, 16)
    disk((-0.043, 0, 0.292), Z, 0.008, 0.013, amber, 16)
    disk((-0.043, 0, 0.303), Z, 0.004, 0.013, titanium, 16)
    m.display((0.245, 0, 0.014), 0.183, 0.101, 31)
    panel((0.202, 0, -0.121), (0.014, 0.093, 0.018), 0.013, rubber)
    for i in range(-6, 7):
        panel((0.216, 0.012 * i, -0.121), (0.002, 0.0033, 0.01), 0.002, alloy, 2)
    for sign in (-1, 1):
        # Two outward facing microphones on a pair of shock rings.
        cy = sign * 0.253
        disk((0.01, sign * 0.215, 0.06), Y, 0.023, 0.072, titanium)
        disk((0.01, sign * 0.232, 0.06), Y, 0.012, 0.057, warning)
        disk((0.01, sign * 0.244, 0.06), Y, 0.014, 0.035, rubber)
        disk((0.01, cy, 0.129), Z, 0.065, 0.018, alloy)
        for z in (0.138, 0.167):
            disk((0.01, cy, z), Z, 0.006, 0.029, rubber)
        molded(
            (0.01, cy, 0.222),
            Z,
            [
                (-0.064, 0.022, 0.022),
                (-0.058, 0.033, 0.033),
                (-0.042, 0.045, 0.045),
                (-0.021, 0.05, 0.05),
                (0.023, 0.05, 0.05),
                (0.044, 0.041, 0.041),
                (0.058, 0.022, 0.022),
                (0.062, 0, 0),
            ],
            (49, 57, 59, 24),
            24,
        )
        for z in (-0.036, -0.019, 0, 0.019, 0.036):
            disk((0.01, cy, 0.222 + z), Z, 0.0025, 0.052 - 0.006 * int(abs(z) > 0.03), titanium, 24)
        for j in range(6):
            a = tau * j / 6
            tube(
                [
                    (0.01 + r * cos(a), cy + r * sin(a), z)
                    for r, z in (
                        (0.021, 0.159),
                        (0.047, 0.187),
                        (0.053, 0.216),
                        (0.051, 0.247),
                        (0.04, 0.268),
                        (0.01, 0.282),
                    )
                ],
                alloy,
                0.0026,
                X if j % 3 else Y,
                sides=6,
            )
        panel((0.005, cy, 0.168), (0.044, 0.044, 0.006), 0.01, edge, 2)

        # Fan fairings. The blades pivot about these exact points.
        center = (-0.036, sign * 0.354, -0.063)
        panel((-0.044, sign * 0.225, -0.067), (0.067, 0.084, 0.026), 0.014, alloy)
        molded(
            center,
            Z,
            [
                (-0.028, 0.102, 0.102),
                (-0.026, 0.115, 0.115),
                (-0.022, 0.121, 0.121),
                (0.015, 0.121, 0.121),
                (0.022, 0.115, 0.115),
                (0.023, 0.109, 0.109),
                (0.017, 0.103, 0.103),
                (-0.028, 0.102, 0.102),
            ],
            bone,
            48,
        )
        molded(center, Z, [(-0.021, 0.1215, 0.1215), (-0.009, 0.1215, 0.1215)], warning, 48)
        disk(center, Z, 0.030, 0.031, alloy)
        disk((center[0], center[1], -0.034), Z, 0.007, 0.025, titanium)
        disk((center[0], center[1], -0.026), Z, 0.003, 0.012, lit)
        for j in range(6):
            a = tau * j / 6
            p, q = cos(a), sin(a)
            tube(
                [
                    (-0.036 + 0.024 * p, sign * 0.354 + 0.024 * q, -0.044),
                    (-0.036 + 0.107 * p, sign * 0.354 + 0.107 * q, -0.046),
                ],
                alloy,
                0.0028,
                sides=6,
            )
    part("Moa", zero)
    # Each blade is a closed twisted ribbon with a swept tip.
    for j in range(7):
        a = tau * j / 7

        def blade(i, k, a=a):
            s = k / 6
            t = tau * i / 8
            x = 0.024 + 0.076 * s
            y = 0.017 * s * s + 0.010 * cos(t)
            z = 0.006 * (0.94 - s) * cos(t) + 0.0017 * sin(t)
            return (x * cos(a) - y * sin(a), x * sin(a) + y * cos(a), z), (s, i / 8)

        m.grid(8, 6, blade, alloy, wrap=True)
    part("MoaFan", zero)
