"""Close-up heads in metres for 25 residents in district order and the player."""

from math import cos, sin


def portraits(loft, capsule, part):
    # Cut, hair colour, jaw width, skin tone, brow slant.
    profiles = [
        ("fringe", 0, 1, 1, 0.002),
        ("bun", 4, 1, 2, -0.001),
        ("side", 1, 0.95, 0, 0.003),
        ("bob", 2, 0.92, 1, 0.004),
        ("short", 4, 1.07, 2, -0.002),
        ("crop", 0, 1.02, 1, 0.002),
        ("bun", 3, 0.97, 1, 0.001),
        ("bob", 1, 0.95, 0, -0.002),
        ("wave", 2, 0.98, 1, 0.003),
        ("side", 3, 1.06, 2, 0.001),
        ("long", 0, 0.91, 1, 0.003),
        ("short", 3, 1.07, 2, 0.004),
        ("wave", 4, 1, 1, -0.001),
        ("bob", 3, 0.97, 2, 0.002),
        ("fringe", 2, 0.94, 0, 0.001),
        ("bun", 0, 0.94, 1, -0.001),
        ("long", 2, 0.95, 1, 0.003),
        ("crop", 1, 1.07, 2, 0.001),
        ("side", 2, 0.96, 1, 0.004),
        ("bob", 0, 0.98, 0, 0.003),
        ("short", 4, 1, 2, 0.002),
        ("bun", 1, 0.94, 0, 0.004),
        ("side", 4, 1.06, 2, -0.002),
        ("wave", 3, 0.96, 1, 0.001),
        ("crop", 0, 0.97, 2, 0.002),
    ]
    pivot = (0.039, 0, 1.552)

    def color(rgb, code=14):
        return (rgb >> 16, (rgb >> 8) & 255, rgb & 255, code)

    # Five player sculpts use separate pigment channels from the fixed cast.
    first_player = 9 + len(profiles)
    profiles += [
        ("fringe", 0, 1.02, 1, 0.001),
        ("bob", 0, 0.94, 1, 0.003),
        ("wave", 0, 0.99, 1, 0.002),
        ("bun", 0, 0.97, 1, 0.000),
        ("crop", 0, 1.07, 1, -0.002),
    ]
    # Pavement clients in Request::notes order. Duri uses a mechanical head.
    first_client = 9 + len(profiles)
    profiles += [
        ("short", 3, 1.03, 1, 0.003),
        ("fringe", 1, 0.94, 2, -0.002),
        ("bun", 1, 0.93, 0, 0.002),
        ("wave", 0, 1.06, 1, -0.001),
        ("crop", 4, 1.08, 2, 0.003),
        ("bob", 2, 0.98, 1, 0.001),
        None,
        ("side", 0, 0.96, 2, -0.001),
    ]
    first_shelter = 9 + len(profiles)
    profiles += [
        ("bob", 1, 0.97, 1, 0.001),
        ("crop", 3, 1.06, 2, 0.001),
    ]
    for index, profile in enumerate(profiles, 9):
        if profile is None:
            continue
        cut, tone, jaw, tint, slope = profile
        skin = color([0xFFC3A3, 0xEDAB85, 0xCA8B68][tint])
        hair = color([0x231D25, 0x3F2927, 0x773E2B, 0x534A46, 0xA59989][tone], 15)
        brow = color(0x49332D if tone < 3 else 0x554841, 15)
        shadow = color([0xD68573, 0xBD715B, 0x97503D][tint])
        player = first_player <= index < first_client
        if player:
            skin, shadow = color(0xFFFFFF, 16), color(0xBB8686, 16)
            hair, brow = color(0xFFFFFF, 17), color(0x998080, 17)
        loft(
            skin,
            [
                (-0.087, 0, 0, 0.060),
                (-0.081, 0.034, 0.032 * jaw, 0.063),
                (-0.062, 0.068, 0.059 * jaw, 0.039),
                (-0.035, 0.091, 0.078 * jaw, 0.018),
                (0.001, 0.102, 0.089 * jaw, 0.009),
                (0.024, 0.108, 0.095, 0.006),
                (0.050, 0.107, 0.095, 0.005),
                (0.076, 0.109, 0.093, 0.004),
                (0.12, 0.099, 0.085, 0.001),
                (0.16, 0.061, 0.057, 0),
                (0.176, 0, 0, 0),
            ],
            sides=32,
        )
        # Bridge, rounded tip and the small shadow below each nostril.
        loft(
            skin,
            [
                (-0.009, 0, 0, 0.112),
                (-0.005, 0.012, 0.015, 0.116),
                (0.004, 0.015, 0.013, 0.118),
                (0.021, 0.010, 0.011, 0.114),
                (0.055, 0.005, 0.008, 0.109),
            ],
            sides=14,
        )
        for k in (-1, 1):
            capsule(skin, 0.115, 0.011 * k, -0.003, 0.01, 0.007, 0.006)
            capsule(shadow, 0.124, 0.009 * k, -0.006, 0.003, 0.003, 0.002)
            capsule(skin, 0.008, 0.093 * k, 0.014, 0.017, 0.014, 0.031)
            capsule(shadow, 0.022, 0.097 * k, 0.013, 0.004, 0.009, 0.019)
            if cut in ("bob", "bun", "long"):
                capsule(color(0xFFC361), 0.027, 0.100 * k, -0.014, 0.006, 0.005, 0.008)
            for j in range(12):
                t = j / 11
                y = 0.016 + 0.045 * t
                capsule(
                    brow,
                    0.114 - 0.024 * t * t,
                    y * k,
                    0.061 + slope * t * 2 + 0.006 * sin(3.7 * t),
                    0.003,
                    0.004,
                    0.0016 + (0.0015 if j < 9 else 0.0009) * jaw,
                    6,
                )
        # The fringe curves from a parting towards the temple. Helmets sit above the crop.
        crown = 0.186 if index not in (26, 33) else 0.159
        loft(
            hair,
            [
                (-0.061, 0, 0, -0.067),
                (-0.025, 0.052, 0.085, -0.057),
                (0.072, 0.077, 0.103, -0.038),
                (0.095, 0.112, 0.107, 0.001),
                (crown - 0.059, 0.120, 0.105, -0.005),
                (crown - 0.015, 0.093, 0.076, -0.004),
                (crown, 0, 0, 0),
            ],
            sides=24,
        )
        for k in (-1, 1):
            capsule(hair, 0.028, 0.087 * k, 0.081, 0.042, 0.014, 0.061, 12)
            if cut in ("bob", "long"):
                h = 0.113 if cut == "bob" else 0.181
                capsule(hair, -0.036, 0.078 * k, 0.11 - h, 0.075, 0.037, h, 14)
                capsule(
                    hair, 0.037, 0.094 * k, 0.089 - h * 0.84, 0.029, 0.017, h * 0.85, 10
                )
        if cut == "bun":
            capsule(hair, -0.076, 0.02, 0.165, 0.068, 0.066, 0.072, 16)
            capsule(color(0x167074), -0.070, 0.02, 0.157, 0.069, 0.065, 0.012, 14)
        if index in (13, 18, 20, 31):
            for k in (-1, 1):
                for j in range(10):
                    t = j / 9
                    capsule(
                        brow,
                        0.115 - 0.007 * t * t,
                        (0.002 + 0.033 * t) * k,
                        -0.013 - 0.009 * t * t,
                        0.004,
                        0.005,
                        0.004 + 0.004 * sin(3 * t),
                        7,
                    )
        if cut not in ("short", "crop", "bun") or (player and cut == "bun"):
            direction = 1 if index % 2 else -1
            parting = {"bob": -0.2, "wave": 0.37, "fringe": -0.65, "long": 0.08}.get(
                cut, -0.48
            )
            for j in range(15):
                a = (j - 7) / 7
                slope = 1 if a > parting else -1
                low = 0.069 + 0.046 * max(0.0, 1 - abs(a - parting) * 2.4)
                if cut == "bun":
                    low = 0.084 + 0.036 * (1 - abs(a)) - 0.02 * sin(a * 2.2)
                if cut == "fringe":
                    low = 0.076 + 0.006 * sin(a * 4)
                if cut == "wave":
                    low -= 0.012 * cos(a * 8 + index)
                if cut == "long":
                    low += 0.018
                low += 0.003 * sin(2.15*j + index)
                rings = []
                sweep = []
                for t in (0, 0.09, 0.22, 0.40, 0.59, 0.78, 0.93, 1):
                    spread = 0.09 * a * (1 - 0.42 * t) + 0.042 * t * parting
                    curl = 0.014 * sin(t * 5) * slope if cut == "wave" else 0
                    y = spread + curl
                    x = (
                        0.117
                        - 0.056 * (y / 0.09) ** 2
                        + 0.009 * sin(3 * t)
                        - 0.081 * t**3
                    )
                    w = sin(t * 3.14) ** 0.55
                    rings.append(
                        (
                            low + (0.181 - low) * t,
                            0.002 + 0.018 * w,
                            0.002 + 0.015 * w,
                            x,
                        )
                    )
                    sweep.append(y * direction)
                loft(hair, rings, sides=12, sweep=sweep)
                # Narrow flyaways follow the curve, separating the tips.
                if j % 2:
                    locks = [(z-0.007, max(0.0003,0.14*r), w*0.16, x+r*0.85)
                             for z,r,w,x in rings]
                    loft(hair, locks, sides=5, sweep=[v+0.005 for v in sweep])
        else:
            for j in range(7):
                capsule(
                    hair,
                    0.066,
                    (j - 3) * 0.019,
                    0.130 - 0.004 * abs(j - 3),
                    0.042,
                    0.03,
                    0.038,
                )
        if player:
            # Combed sections from crown to nape. The bead sits above the collar.
            for section in range(19):
                a = (section - 9) / 9
                locks = []
                sweep = []
                for j in range(12):
                    t = j / 11
                    radius = 0.004 + 0.019 * sin(t * 3.14) ** 0.5
                    arc = -0.45 + t * 2.06
                    x = -0.124 * cos(arc) * (1 - 0.56 * a * a)
                    z = 0.064 + 0.124 * sin(arc) - 0.02 * a * a
                    sweep.append(0.089 * a * (1 - 0.8 * t * t) + 0.01 * sin(t * 4))
                    locks.append((z, radius * 0.53, radius, x))
                loft(hair, locks, sides=8, sweep=sweep)
            if cut == "bun":
                capsule(color(0xD4A15B), -0.11, 0.017, 0.161, 0.009, 0.109, 0.006)
                capsule(color(0x237669), -0.11, 0.118, 0.161, 0.013, 0.013, 0.013)
            part("Player" + str(index - first_player), pivot)
        elif index >= first_shelter:
            part("Shelter" + str(index - first_shelter), pivot)
        elif index >= first_client:
            part("Client" + str(index - first_client), pivot)
        else:
            part("Face" + str(index), pivot)

    # Separate eye and lip meshes allow eyelids and a small smile to move
    # without scaling the head, the spectacles or the nose.
    ink = color(0x241922, 15)
    for k in (-1, 1):
        capsule(color(0xFFEFE3, 20), 0.106, 0.038 * k, 0, 0.009, 0.021, 0.0075, 20)
        capsule(color(0x532E20, 20), 0.114, 0.037 * k, 0, 0.004, 0.0084, 0.0083, 16)
        capsule(color(0x241922, 20), 0.118, 0.037 * k, 0, 0.002, 0.005, 0.0056, 16)
        capsule(
            color(0xFFF6E6, 13), 0.120, 0.037 * k - 0.003, 0.004, 0.001, 0.0017, 0.0017
        )
        for j in range(11):
            t = j / 10
            capsule(
                ink,
                0.113 + 0.005 * sin(3.14 * t) - 0.008 * t * t,
                (0.017 + 0.045 * t) * k,
                0.001 + 0.007 * sin(2.93 * t),
                0.002,
                0.0037,
                0.0019,
                6,
            )
            # Lower lid and the softer crease above the lashes.
            for high in (False, True):
                arc = sin(3.14*t)
                capsule(color(0xA16050 if high else 0xC17B6A),
                        0.113 - 0.011*t*t + 0.001*arc, (0.018 + 0.04*t)*k,
                        (0.005+0.008*arc) if high else -0.007*arc, 0.001,
                        0.003, 0.0007, 6)
    part("Eyes", pivot)
    for smile in (0, 1):
        for j in range(15):
            a = (j - 7) / 7
            capsule(
                color(0x8C3932),
                0.112 - 0.005 * a * a,
                0.023 * a,
                -0.031 + a * a * (0.008 if smile else 0.001),
                0.0028,
                0.0036,
                0.0035 - 0.002 * abs(a),
                6,
            )
            if abs(a) < .94:
                capsule(color(0xCD7165), .111-.006*a*a, .023*a,
                        -.034+a*a*(.009 if smile else .003), .003, .003, .0025, 8)
        part("Smile" + str(smile), pivot)

    # An opening centred at the lip line. Animate it separately from the head.
    capsule(ink, 0.113, 0, 0, 0.0028, 0.021, 0.007, 16)
    capsule(color(0xAE6155), 0.113, 0, -0.006, 0.0024, 0.017, 0.0028, 12)
    part("Speaking", pivot)
