"""Street griddle, local +X faces the serving window. All dimensions in metres."""

from math import cos, sin, tau


def build_cart(panel, part, drum, capsule):
    origin = (0, 0, 0)
    ink = (27, 34, 39, 0)
    iron = (61, 66, 67, 6)
    steel = (158, 156, 138, 6)
    enamel = (19, 75, 80, 0)
    oak = (172, 95, 47, 0)
    paper = (254, 224, 173, 0)
    red = (171, 52, 29, 0)
    light = (255, 183, 99, 13)
    white = (255, 239, 189, 13)
    sea = (114, 222, 209, 13)
    # Powder-coated chassis, casters, pegboard, timber rack.
    for side in (-1, 1):
        for x in (-0.29, 0.29):
            capsule(ink, x, side * 0.78, 0.109, 0.108, 0.046, 0.106, 20)
            capsule(iron, x, side * 0.811, 0.109, 0.069, 0.023, 0.067, 16)
            panel(steel, x, side * 0.78, 0.206, 0.077, 0.055, 0.146)
        panel(ink, 0, side * 0.865, 0.535, 0.77, 0.068, 0.688)
        drum(iron, 0.88, 2.13, 0.023, 0.023, -0.248, side * 0.864)
        drum(steel, 1.15, 2.04, 0.016, 0.016, 0.254, side * 0.864)
    panel(enamel, 0, 0, 0.54, 0.723, 1.72, 0.63, 0.061)
    for i in range(23):
        panel(oak, 0.372, (i - 11) * 0.071, 0.521, 0.035, 0.06, 0.446)
    for z in (0.286, 0.742):
        panel(ink, 0.39, 0, z, 0.044, 1.66, 0.034)
    panel(steel, 0, 0, 0.85, 0.873, 1.894, 0.083, 0.043)
    panel(oak, 0.411, 0, 0.89, 0.079, 1.88, 0.032)
    panel(light, 0.393, 0, 0.792, 0.021, 1.78, 0.019)
    panel(enamel, 0.416, 0, 0.535, 0.056, 1.01, 0.324)

    # Hangul is built from raised enamel strokes on both fascias.
    def sign(x, z, s, tint):
        def bar(y, h, w, d):
            panel(tint, x, y * s, z + h * s, 0.012, w * s, d * s, 0.004)

        bar(0.46, 0.41, 0.23, 0.061)
        bar(0.46, 0.305, 0.63, 0.071)
        for j in range(24):
            a = j * tau / 24
            bar(0.46 + 0.201 * cos(a), 0.072 + 0.132 * sin(a), 0.078, 0.067)
        bar(0.46, -0.203, 0.085, 0.17)
        bar(0.46, -0.304, 0.78, 0.077)
        for y in (-0.148, -0.407):
            bar(y, 0.313, 0.221, 0.069)
            bar(y + 0.078, 0.131, 0.068, 0.39)
            bar(y, -0.042, 0.214, 0.074)
        bar(-0.74, 0.128, 0.077, 0.627)
        bar(-0.626, 0.116, 0.236, 0.074)
        bar(-0.469, -0.223, 0.617, 0.075)
        bar(-0.742, -0.326, 0.077, 0.253)

    sign(0.452, 0.532, 0.29, white)
    # Striped canvas with a rigid, front-lit valance.
    for i in range(11):
        y = (i - 5) * 0.185
        color = red if i % 2 == 0 else paper
        panel(color, 0, y, 2.116, 1.026, 0.187, 0.112, 0.044)
        panel(color, 0.477, y, 1.998, 0.043, 0.183, 0.189)
        capsule(color, 0.477, y, 1.91, 0.022, 0.091, 0.055, 12)
    panel(ink, 0.498, 0, 2.052, 0.067, 0.992, 0.456, 0.014)
    panel(enamel, 0.534, 0, 2.052, 0.015, 0.956, 0.417)
    sign(0.55, 2.052, 0.41, white)
    for side in (-1, 1):
        y = side * 0.745
        drum(ink, 1.81, 2.074, 0.012, 0.012, -0.187, y)
        capsule(light, -0.187, y, 1.666, 0.108, 0.108, 0.163, 20)
        for j in range(-3, 4):
            radius = 0.112 - abs(j) ** 2 * 0.0047
            drum(red, 1.666 + j * 0.041, 1.673 + j * 0.041, radius, radius, -0.187, y)
        for z in (1.49, 1.816):
            drum(iron, z, z + 0.027, 0.067, 0.067, -0.187, y)
    panel(white, -0.11, 0, 2.044, 0.116, 1.29, 0.027)
    # Three induction rings, a rolled lip and the cook's tools.
    panel(ink, 0, 0, 0.934, 0.713, 1.35, 0.082, 0.038)
    for y in (-0.421, 0, 0.421):
        drum(steel, 0.974, 0.986, 0.201, 0.201, 0, y)
        drum(iron, 0.986, 0.999, 0.19, 0.19, 0, y)
        drum(ink, 0.999, 1.004, 0.18, 0.18, 0, y)
        panel(light, 0.309, y, 0.984, 0.016, 0.12, 0.009)
    for j in range(8):
        drum(paper, 0.892 + j * 0.022, 0.923 + j * 0.022, 0.069, 0.079, 0.154, -0.781)
    for j, t in enumerate((oak, enamel)):
        y = 0.733 + j * 0.106
        drum(t, 0.892, 1.073, 0.048, 0.048, 0.152, y)
        drum(paper, 1.073, 1.095, 0.05, 0.05, 0.152, y)
        drum(steel, 1.095, 1.15, 0.013, 0.008, 0.152, y)
    for y in (-0.775, 0.78):
        drum(steel, 0.892, 1.115, 0.108, 0.108, -0.163, y)
        drum(ink, 1.115, 1.119, 0.09, 0.09, -0.163, y)
        for i in range(4):
            drum(
                oak,
                1.11,
                1.21 + 0.031 * i,
                0.014,
                0.014,
                -0.191 + 0.026 * i,
                y + 0.036 * (i % 2),
            )
    # A copper splash rail and enamel backsplash shadow the back edge.
    panel(enamel, -0.39, 0, 1.117, 0.036, 1.761, 0.466)
    panel(oak, -0.387, 0, 1.35, 0.044, 1.78, 0.035)
    for i in range(22):
        panel(steel, -0.369, (i - 10.5) * 0.075, 1.055, 0.009, 0.004, 0.29)
    panel(light, -0.361, 0, 1.324, 0.01, 1.62, 0.01)
    part("Griddle", origin)
    # LED slot vs. three walk-up bags. Changes persist in the street.
    for y in (-0.38, 0.38):
        drum(iron, 0.974, 1.252, 0.012, 0.012, -0.289, y)
    panel(ink, -0.289, 0, 1.305, 0.056, 0.85, 0.208)
    for i in range(3):
        panel(sea, -0.254, (i - 1) * 0.268, 1.306, 0.014, 0.194, 0.081)
    part("Orders", origin)
    panel(oak, -0.29, 0, 0.99, 0.146, 0.86, 0.029)
    for i in range(3):
        y = (i - 1) * 0.266
        panel((203, 142, 73, 0), -0.289, y, 1.143, 0.115, 0.199, 0.301)
        panel(paper, -0.289, y, 1.285, 0.128, 0.217, 0.049)
        panel(red, -0.223, y, 1.192, 0.009, 0.105, 0.082)
    part("CounterBags", origin)
    for i in range(4):
        crust = [
            (254, 216, 141, 19),
            (224, 138, 53, 19),
            (150, 70, 19, 19),
            (55, 31, 18, 19),
        ][i]
        capsule(crust, 0, 0, 0, 0.149, 0.144, 0.037, 40)
        part("Cake" + str(i), origin)
    panel(steel, 0, 0, 0, 0.189, 0.172, 0.008, 0.034)
    panel(steel, 0.149, 0, 0.017, 0.141, 0.034, 0.012)
    panel(oak, 0.295, 0, 0.042, 0.194, 0.056, 0.044, 0.024)
    part("Turner", origin)
