"""Saebyeok FM. Timber recording room, mixing desk and control lamps."""

from PIL import Image, ImageDraw


def air_sign(font):
    panel = Image.new("RGBA", (1024, 256), "#12232b")
    d = ImageDraw.Draw(panel)
    for i, h in enumerate([18, 40, 68, 37, 59, 19]):
        x = 45 + i * 23
        d.rounded_rectangle((x, 128 - h, x + 12, 128 + h), 6, fill="#ff9952")
    d.text((224, 114), "새벽주파수", font=font(103), fill="#ffe4bc", anchor="lm")
    d.text(
        (236, 201),
        "S A E B Y E O K    /    S E O U L",
        font=font(27),
        fill="#ffa565",
        anchor="lm",
    )
    d.text((986, 114), "FM", font=font(95), fill="#86d6cc", anchor="rm")
    d.text((990, 201), "STUDIO  08", font=font(29), fill="#d6f9eb", anchor="rm")
    return panel


def booth(face, box, pot, finish):
    oak, walnut, ink, brass, chalk = 0xCA8859, 0x64352A, 0x17202A, 0xC39358, 0xF7E1C0
    teal, coral, cream = 0x4FE0CE, 0xFE723E, 0xFFD48E
    box(0, -0.5, -0.07, 8.4, 7.6, 0.14, 0xAC805E, 40)
    box(0, -0.5, 3.56, 8.4, 7.6, 0.14, 0x403B3C, 41)
    box(0, 3.26, 1.75, 8.4, 0.15, 3.5, ink, 41)
    box(0, -4.24, 1.75, 8.4, 0.15, 3.5, 0x2B4445, 41)
    box(0, -4.1, 1.14, 1.36, 0.09, 2.28, walnut, 1)
    box(0, -4.04, 1.53, 0.7, 0.03, 0.68, ink)
    box(0.47, -4.0, 1.1, 0.04, 0.04, 0.32, brass, 42)
    for i in range(-23, 24):
        box(i * 0.18, -0.5, 3.43, 0.062, 7.53, 0.16, oak if i % 3 else walnut, 1)
        if abs(i) in (1, 16):
            box(i * 0.18, -0.5, 3.33, 0.032, 6.4, 0.028, cream, 2)
    for sign in (-1, 1):
        x = sign * 4.08
        if sign == 1:
            box(x, -0.5, 1.74, 0.16, 7.6, 3.5, ink, 43)
        else:
            # Absorbers along the left wall and five lacquer records.
            box(x, -0.5, 1.74, 0.16, 7.6, 3.5, 0x294649, 41)
            for j in range(5):
                y = -3.3 + j * 1.4
                for i in range(11):
                    box(
                        -3.966,
                        y + (i - 5) * 0.117,
                        1.74,
                        0.096,
                        0.046,
                        2.23,
                        walnut if i % 2 else oak,
                        1,
                    )
                box(-3.882, y, 1.8, 0.058, 0.99, 0.99, ink)
                box(-3.848, y, 1.8, 0.014, 0.951, 0.951, brass, 42)
                face(
                    [
                        (-3.835, y - 0.46, 1.34),
                        (-3.835, y + 0.46, 1.34),
                        (-3.835, y + 0.46, 2.26),
                        (-3.835, y - 0.46, 2.26),
                    ],
                    ink,
                    47,
                )
                box(-3.86, y, 2.52, 0.18, 0.72, 0.045, ink)
                box(-3.826, y, 2.485, 0.081, 0.68, 0.027, cream, 2)
        for j in range(6):
            box(sign * 3.98, -4 + j * 1.4, 1.75, 0.12, 0.062, 3.5, walnut, 1)
        for z in (0.63, 2.92):
            box(sign * 3.94, -0.5, z, 0.27, 7.57, 0.13, oak, 1)
        box(sign * 3.98, -0.5, 0.29, 0.14, 7.54, 0.6, walnut, 1)
        # Diffusers and a softly lit shelf of master tapes.
        for j in range(14):
            box(
                sign * (2.1 + j * 0.146),
                3.08,
                1.78,
                0.088,
                0.19 + (j % 4) * 0.04,
                3.48,
                oak,
                1,
            )
        for z in (0.72, 1.56, 2.4):
            box(sign * 3.1, 2.86, z, 1.46, 0.42, 0.063, walnut, 1)
            box(sign * 3.1, 2.84, z - 0.04, 1.39, 0.013, 0.012, cream, 2)
            for i in range(12):
                x = sign * 3.1 + (i - 5.5) * 0.093
                h = 0.31 + 0.04 * ((5 * i + sign) % 4)
                box(
                    x,
                    2.84,
                    z + 0.032 + h / 2,
                    0.085,
                    0.31,
                    h,
                    [ink, walnut, 0x446664, 0x99543B][i % 4],
                )
                box(x, 2.678, z + 0.13, 0.06, 0.009, 0.04, chalk)
    box(0, 3.07, 1.75, 4.06, 0.1, 3.44, 0x234748, 41)
    for i in range(-8, 9):
        box(0.236 * i, 2.98, 1.63, 0.012, 0.13, 3.2, ink)
    box(0, 2.91, 2.37, 3.71, 0.15, 1.04, brass, 42)
    box(0, 2.81, 2.37, 3.68, 0.08, 1.0, ink)
    face(
        [
            (-1.78, 2.76, 1.925),
            (1.78, 2.76, 1.925),
            (1.78, 2.76, 2.815),
            (-1.78, 2.76, 2.815),
        ],
        chalk,
        44,
    )
    for i in range(8):
        box((i - 3.5) * 0.35, 2.93, 1.36, 0.26, 0.17, 0.1, teal, 50 + i)
    for x in (-1.64, 1.38):
        # Bell pendants, suspended power and brass ferrules.
        pot(x, 0.29, 2.98, 0.01, 0.01, 0.54, ink)
        pot(x, 0.29, 2.91, 0.052, 0.052, 0.116, brass, 42)
        pot(x, 0.29, 2.72, 0.303, 0.066, 0.2, 0x2A4342)
        pot(x, 0.29, 2.716, 0.304, 0.304, 0.019, brass, 42)
        pot(x, 0.29, 2.699, 0.274, 0.274, 0.02, cream, 2)
        w = 2.03 if x < 0 else 2.62
        box(x, 0.62, 0.827, w, 1.02, 0.104, oak, 1)
        box(x, 0.62, 0.756, w - 0.08, 0.94, 0.044, walnut, 1)
        for leg in (-1, 1):
            box(x + leg * (w / 2 - 0.17), 0.62, 0.374, 0.09, 0.81, 0.75, ink)
            box(x + leg * (w / 2 - 0.17), 0.62, 0.06, 0.095, 0.86, 0.04, brass, 42)
    # Floor rug, microphone, script, coffee.
    box(-1.56, 0.94, 0.008, 2.46, 2.15, 0.016, 0x9B4330, 41)
    for i in range(2):
        box(-1.56, -0.058 + i * 0.047, 0.018, 2.43, 0.019, 0.004, chalk)
    pot(-2.08, 0.75, 0.88, 0.155, 0.137, 0.04, ink)
    pot(-2.08, 0.75, 0.91, 0.018, 0.018, 0.42, brass, 42)
    pot(-2.08, 0.75, 1.26, 0.063, 0.063, 0.24, ink)
    for i in range(11):
        pot(-2.08, 0.75, 1.39 + i * 0.011, 0.064, 0.064, 0.004, brass, 42)
    pot(-2.08, 0.75, 1.33, 0.064, 0.064, 0.018, coral, 2)
    box(-1.65, 0.72, 0.89, 0.31, 0.4, 0.018, chalk)
    for i in range(8):
        box(-1.65, 0.6 + i * 0.026, 0.901, 0.22, 0.006, 0.002, walnut)
    pot(-1.13, 0.49, 0.88, 0.052, 0.071, 0.152, 0x3E736B)
    pot(-1.13, 0.49, 1.032, 0.063, 0.063, 0.003, walnut)
    # Nearfield monitors and 12 physical faders.
    for x in (0.41, 2.35):
        box(x, 0.92, 1.19, 0.39, 0.35, 0.62, ink)
        box(x, 0.737, 1.19, 0.36, 0.022, 0.59, 0x28343B)
        for z, r in [(1.08, 0.14), (1.371, 0.076)]:
            face(
                [
                    (x - r, 0.721, z - r),
                    (x + r, 0.721, z - r),
                    (x + r, 0.721, z + r),
                    (x - r, 0.721, z + r),
                ],
                cream,
                45,
            )
    box(1.38, 0.88, 1.23, 1.27, 0.13, 0.625, ink)
    face(
        [
            (0.78, 0.81, 0.97),
            (1.98, 0.81, 0.97),
            (1.98, 0.81, 1.49),
            (0.78, 0.81, 1.49),
        ],
        teal,
        46,
    )
    box(1.38, 0.44, 0.929, 1.74, 0.59, 0.095, 0x28343A)
    for i in range(12):
        x = 0.65 + i * 0.132
        box(x, 0.36, 0.98, 0.012, 0.27, 0.012, ink)
        box(x, 0.27 + (i * 13 % 9) * 0.022, 1.0, 0.076, 0.047, 0.036, chalk)
        for j in range(2):
            pot(x, 0.556 + 0.083 * j, 0.98, 0.028, 0.028, 0.053, brass if j else ink)
        box(x, 0.198, 0.99, 0.063, 0.036, 0.021, [teal, coral, cream][i // 4], 2)
    finish("Saebyeok")
