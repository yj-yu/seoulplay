"""Fitted eyewear and work equipment in the shared face joint's local space."""

from math import cos, sin, tau

from headphones import headphones
from safetywear import helmet
from surfaces import Surface, curve


def build(loft, capsule, ring, part, data):
    pivot = (0.039, 0, 1.552)
    ink = (31, 35, 41, 21)
    rubber = (21, 23, 29, 0)
    alloy = (96, 105, 113, 21)
    copper = (177, 116, 72, 21)

    mesh = Surface(data)

    def tube(points, shade, up=(0.0, 0.0, 1.0), sides=8):
        mesh.tube([p[:3] for p in points], shade, points[0][3], up, sides=sides)

    # Three frame silhouettes, with the centre of each opening over the pupil.
    for name, metal, h, radius, shape in [
        ("Round", (59, 46, 41, 21), 0.023, 0.00135, 1.0),
        ("Lens", copper, 0.018, 0.00122, 0.68),
        ("Specs", ink, 0.0195, 0.00165, 0.80),
    ]:
        for k in (-1, 1):
            ring(0.110, 0.0335 * k, 0.0345, 0.026, h, radius, metal, shape)
            # A clasp and the two rolled spring leaves sit outside the glass.
            # The arm is wide and flat at the hinge and wraps behind the ear.
            mesh.tube(
                [
                    (0.110, 0.0585 * k, 0.039),
                    (0.109, 0.0615 * k, 0.0395),
                    (0.1067, 0.0632 * k, 0.0395),
                    (0.098, 0.0663 * k, 0.0395),
                    (0.094, 0.0682 * k, 0.0395),
                    (0.090, 0.0713 * k, 0.0395),
                ],
                metal,
                radius * 1.25,
                depth=radius,
                shape=0.74,
            )
            mesh.panel(
                (0.0921, 0.0703 * k, 0.0395), (0.0042, 0.00189, 0.0025), 0.00075, metal
            )
            capsule(alloy, 0.0917, 0.0708 * k, 0.0395, 0.00146, 0.00168, 0.00303, 12)
            mesh.tube(
                [
                    (0.0922, 0.0715 * k, 0.0395),
                    (0.085, 0.0736 * k, 0.0395),
                    (0.074, 0.076 * k, 0.0397),
                    (0.059, 0.0779 * k, 0.0399),
                    (0.04, 0.079 * k, 0.0397),
                    (0.0225, 0.0795 * k, 0.0392),
                    (0.014, 0.080 * k, 0.039),
                ],
                metal,
                0.00143 if name == "Lens" else 0.00192,
                depth=0.00102,
                shape=0.60,
                sides=12,
            )
            mesh.tube(
                [
                    (0.031, 0.0792 * k, 0.0395),
                    (0.017, 0.07975 * k, 0.0391),
                    (0.007, 0.0804 * k, 0.0385),
                    (-0.002, 0.0806 * k, 0.0364),
                    (-0.009, 0.0804 * k, 0.0327),
                    (-0.0165, 0.0795 * k, 0.025),
                    (-0.021, 0.0781 * k, 0.015),
                ],
                rubber,
                0.00210,
                depth=0.00148,
                shape=0.74,
                sides=12,
            )
            capsule(rubber, -0.021, 0.0781 * k, 0.015, 0.0021, 0.0015, 0.0021, 10)
            # A small end piece and two flush rivets.
            pin = alloy if name == "Lens" else copper
            for x, y in ((0.0898, 0.07204), (0.0933, 0.07204)):
                capsule(pin, x, y * k, 0.0395, 0.00057, 0.00046, 0.00057, 8)
            mesh.tube(
                [
                    (0.087, 0.074 * k, 0.0395),
                    (0.084, 0.0748 * k, 0.0395),
                    (0.074, 0.077 * k, 0.0397),
                ],
                pin,
                0.00072,
                depth=0.00042,
            )
            # Floating pad on a bent metal support. Its contact point is
            # measured against each nose by HeadgearFit.
            mesh.tube(
                [
                    (0.1097, 0.0080 * k, 0.0369),
                    (0.1064, 0.0071 * k, 0.0365),
                    (0.1048, 0.0072 * k, 0.035),
                    (0.102, 0.0089 * k, 0.032),
                ],
                pin,
                0.00072,
            )
            capsule(
                (143, 131, 117, 23),
                0.10155,
                0.0089 * k,
                0.032,
                0.00185,
                0.0016,
                0.00465,
                14,
            )
            capsule(pin, 0.10299, 0.0089 * k, 0.032, 0.00068, 0.00117, 0.00216, 10)
        tube(
            [
                (0.110, -0.0095, 0.040, 0.0014),
                (0.111, -0.005, 0.042, 0.0012),
                (0.111, 0.005, 0.042, 0.0012),
                (0.110, 0.0095, 0.040, 0.0014),
            ],
            metal,
        )
        part(name, pivot)

        # A low-power convex lens is a separate translucent draw. The
        # frame still casts a distinct shadow across the bridge.
        for k in (-1, 1):

            def glass(i, j, shape=shape, h=h, k=k):
                angle, r = tau * i / 48, j / 7
                y = 0.026 * r * curve(cos(angle), shape)
                z = h * r * curve(sin(angle), shape)
                x = 0.112 - (y * y + z * z) / 0.294
                n = (1, y / 0.147, z / 0.147)
                return (x, 0.0335 * k + y, 0.0345 + z), (y / 0.026, z / h), n

            mesh.grid(48, 7, glass, (201, 233, 237, 22), flip=True)
        part(name + "Glass", pivot)

    headphones(mesh)
    part("Phones", pivot)

    helmet(data, capsule, part, pivot)
    helmet(data, capsule, part, pivot, slim=True)
