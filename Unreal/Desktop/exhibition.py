"""Mulgyeol, a riverside print gallery in local metres."""

from math import cos, sin

from PIL import Image, ImageDraw


def signage(font):
    sheet = Image.new("RGBA", (1024, 320), "#263941")
    draw = ImageDraw.Draw(sheet)
    for i in range(4):
        points = [(x, 82 + 17 * i + 19 * sin(x / 27)) for x in range(37, 187)]
        draw.line(points, fill="#e3b476", width=7)
    draw.text((230, 109), "물결 전시관", font=font(91), fill="#f6ead7", anchor="lm")
    draw.text((963, 83), "MULGYEOL", font=font(40), fill="#efbd8b", anchor="rm")
    draw.text((963, 143), "SEOUL    2035", font=font(30), fill="#fff3da", anchor="rm")
    draw.rectangle((0, 220, 1023, 319), fill="#eddfc3")
    for i, title in enumerate(("도착", "머무름", "귀가")):
        draw.text(
            (170 + i * 341, 265),
            f"0{i + 1}    /    {title}",
            font=font(49),
            fill="#233a41",
            anchor="mm",
        )
    return sheet


def build_gallery(face, box, pot, finish):
    oak, walnut, ink, brass, chalk = 0xAF785B, 0x704433, 0x253338, 0xCCA069, 0xE9E0CD

    def print_face(x, y, z, w, h, material):
        face(
            [
                (x - w / 2, y, z - h / 2),
                (x + w / 2, y, z - h / 2),
                (x + w / 2, y, z + h / 2),
                (x - w / 2, y, z + h / 2),
            ],
            chalk,
            material,
        )

    # Terrazzo with flush bronze thresholds and floating skirting.
    box(0, -1, -0.06, 11, 8.6, 0.12, 0xA49381, 30)
    box(0, 3.27, 2.32, 11, 0.19, 4.7, 0x384847, 31)
    box(0, -5.28, 2.32, 11, 0.19, 4.7, ink, 31)
    box(0, -1, 4.65, 11, 8.6, 0.18, 0x41342F, 31)
    for x in (-1.64, 1.64):
        box(x, -1, 0.002, 0.013, 8.5, 0.004, brass, 32)
    for y in (3.03, -5.1):
        box(0, y, 0.14, 10.78, 0.17, 0.22, walnut, 1)
        box(0, y, 0.052, 10.78, 0.2, 0.023, 0xFFD0A0, 2)
    # Skylight fins, acoustic baffles and three tracks of recessed lamps.
    for j in range(-22, 23):
        x = j * 0.241
        h = 0.17 + 0.48 * (abs(j) / 22) ** 2
        box(x, -1, 4.55 - h * 0.5, 0.087, 8.46, h, oak if j % 4 else walnut, 1)
        if j % 7 == 0:
            box(x, -1, 4.54 - h, 0.041, 7.92, 0.024, 0xFFE0AD, 2)
    for y in (-3.5, 0.88):
        box(0, y, 3.85, 10.72, 0.07, 0.075, ink)
        for j in range(-2, 3):
            pot(j * 1.64, y, 3.58, 0.098, 0.083, 0.25, ink)
            pot(j * 1.64, y, 3.56, 0.084, 0.084, 0.021, 0xFFE9B9, 2)

    for k in range(3):
        x = (k - 1) * 3.28
        box(x, 3.112, 1.64, 3.196, 0.12, 2.8, chalk, 31)
        for d in (-1, 1):
            box(x + d * 1.546, 3.037, 1.648, 0.018, 0.028, 2.73, brass, 32)
        box(x, 2.999, 1.65, 2.89, 0.126, 1.765, walnut, 1)
        box(x, 2.927, 1.65, 2.849, 0.022, 1.723, brass, 32)
        box(x, 2.911, 1.65, 2.833, 0.019, 1.709, 0xFFFAEF, 31)
        print_face(x, 2.898, 1.65, 2.68, 1.5075, 34 + k)
        box(x, 3.019, 0.566, 0.665, 0.058, 0.218, ink)
        print_face(x, 2.986, 0.566, 0.637, 0.188, 38 + k)
        box(x, 2.91, 2.79, 2.55, 0.22, 0.043, brass, 32)
        box(x, 2.85, 2.761, 2.48, 0.079, 0.018, 0xFFE6B0, 2)
    box(0, 3.054, 3.462, 3.36, 0.11, 0.758, brass, 32)
    print_face(0, 2.991, 3.462, 3.32, 0.718, 37)
    for sign in (-1, 1):
        for j in range(15):
            box(sign * (1.82 + j * 0.23), 3.09, 3.47, 0.092, 0.16, 0.727, walnut, 1)
        x = sign * 5.35
        box(x, -1, 0.294, 0.14, 8.45, 0.58, ink)
        box(x, -1, 0.6, 0.27, 8.45, 0.075, oak, 1)
        box(x, -1, 2.58, 0.028, 8.45, 4, 0x8FAAAB, 33)
        for j in range(7):
            box(x - sign * 0.058, -5.15 + j * 1.38, 2.5, 0.13, 0.063, 4.05, ink)
        for j in range(8):
            box(sign * (4.96 + 0.041 * j), 3.07, 1.63, 0.028, 0.19, 3.21, oak, 1)
        for y in (2.42, -4.48):
            px = sign * 4.78
            pot(px, y, 0.01, 0.228, 0.31, 0.568, ink, 31)
            pot(px, y, 0.539, 0.318, 0.318, 0.044, brass, 32)
            for j in range(29):
                a = j * 2.4
                ux, uy = cos(a), sin(a)
                reach = 0.23 + 0.19 * cos(j * 0.72) ** 2
                top = 1.12 + 0.65 * sin(j * 0.55) ** 2
                mid = (top + 0.62) * 0.52
                dx, dy = px + reach * ux * 0.56, y + reach * uy * 0.56
                face(
                    [
                        (px, y, 0.54),
                        (dx + uy * 0.088, dy - ux * 0.088, mid),
                        (px + ux * reach, y + uy * reach, top),
                        (dx - uy * 0.088, dy + ux * 0.088, mid),
                    ],
                    [0x527653, 0x839551, 0x487158][j % 3],
                    31,
                )
    # Reading bench, catalogue and service desk.
    for x in (-3.54, -2):
        box(x, -2.98, 0.21, 0.116, 0.56, 0.42, walnut, 1)
    for j in range(6):
        box(-2.77, -3.26 + j * 0.111, 0.434, 2.07, 0.102, 0.085, oak, 1)
    box(3.44, -2.51, 0.452, 2.02, 0.618, 0.9, walnut, 1)
    for j in range(30):
        box(2.49 + j * 0.065, -2.84, 0.447, 0.044, 0.102, 0.85, oak, 1)
    box(3.44, -2.51, 0.921, 2.11, 0.824, 0.089, chalk, 30)
    box(3.44, -2.922, 0.887, 2.09, 0.018, 0.024, 0xFFDFAB, 2)
    print_face(3.44, -2.907, 0.533, 1.51, 0.324, 37)
    for j in range(5):
        box(
            2.8 + 0.02 * sin(j),
            -2.47,
            0.982 + j * 0.033,
            0.356,
            0.272,
            0.031,
            [ink, brass, chalk][j % 3],
        )
    pot(4.11, -2.55, 0.97, 0.1, 0.081, 0.037, brass)
    pot(4.11, -2.55, 1, 0.019, 0.019, 0.37, brass)
    pot(4.11, -2.55, 1.29, 0.171, 0.109, 0.152, 0xFFCD94, 2)
    # Double doors in the rear wall.
    for d in (-1, 1):
        box(d * 0.58, -5.1, 1.33, 1.134, 0.152, 2.66, oak, 1)
        box(d * 0.152, -4.99, 1.25, 0.036, 0.081, 0.7, brass, 32)
    box(0, -5.112, 2.74, 2.43, 0.17, 0.043, 0xFFD690, 2)
    finish("Mulgyeol")
