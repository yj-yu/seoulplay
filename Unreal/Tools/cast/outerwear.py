"""Cut and fit four original outer garments for the street cast.

Metres, X forward, Y to the wearer's right. A shared bind pose drives both
levels of each garment. The lower strip of the 4K cloth atlas holds dyeable
swatches, ribbing, fastenings and four Korean makers' marks.
"""

import os

import numpy as np
import streetwear
from PIL import Image, ImageDraw, ImageFont
from scipy.interpolate import PchipInterpolator
from scipy.ndimage import gaussian_filter
from streetwear import HARDWARE, PRINT, Gear, normalized

HOOD, DOWN, WIND, KNIT = range(4)
CLOTH = 0
TAU = 2 * np.pi
SLOTS = ("fleece", "nylon", "plain", "cable", "rib", "tape")


def atlas(diffuse, relief):
    rng = np.random.default_rng(112035)
    y, x = np.mgrid[0:512, 0:512] * TAU / 512
    for i, name in enumerate(SLOTS):
        white = rng.standard_normal(x.shape)
        fibre = (
            np.sin(134 * x + 0.2 * np.sin(y * 76)) * np.cos(178 * y) + white
        ) * 0.37
        nap = gaussian_filter(white, sigma=(2.3, 0.39))
        wrinkle = np.sin(x * 7 + y * 3) + np.cos(x * 9 - 2.6 * np.sin(5 * y + x * 2))
        dye = np.asarray([87.0, 89.0, 92.0])
        if name == "fleece":
            height = 0.48 * fibre + 0.73 * nap + 1.3 * wrinkle
        elif name == "nylon":
            # Square ripstop threads on a slightly crushed shell.
            rip = np.cos(56 * x) ** 28 + np.cos(39 * y) ** 32
            height = (
                0.12 * fibre
                + 0.071 * rip
                + 0.96 * wrinkle
                + 0.33 * np.sin(39 * y + 13 * x)
            )
        elif name == "plain":
            height = 0.22 * fibre + 0.39 * nap + wrinkle * 0.69
        elif name == "cable":
            phase = x * 26
            plies = np.cos(phase * 2 + 1.35 * np.cos(y * 17))
            braid = np.sin(44 * y + 1.24 * np.cos(phase))
            height = (
                plies * 0.79 + braid * 0.30 + fibre * 0.28 + nap * 0.19 + 1.02 * wrinkle
            )
        elif name == "rib":
            height = np.cos(x * 124) * 0.57 + nap * 0.39 + 0.14 * fibre + 0.45 * wrinkle
        else:
            # A full-height tape with paired rows of zipper teeth.
            center = abs(x - np.pi)
            teeth = ((np.cos(91 * y + np.sign(x - np.pi) * 1.57) + 1) * 0.5) ** 0.37
            track = (center < 0.81) * teeth
            height = 0.24 * nap + 0.11 * fibre + track * 1.6
            dye = np.array([33.0, 36.0, 41.0]) + track[..., None] * np.array(
                [70.0, 74.0, 79.0]
            )
        value = height * 3.1 + fibre * 4 + nap * 5
        color = dye + value[..., None]
        gx, gy = [gaussian_filter(v, 0.62) for v in np.gradient(height)]
        n = normalized(np.stack([-gy, -gx, np.full_like(gx, 1.9)], axis=-1))
        loc = (i * 512, 3584)
        diffuse.paste(Image.fromarray(color.clip(0, 255).astype("u1")), loc)
        relief.paste(
            Image.fromarray(np.rint(127.5 + 127.5 * n).clip(0, 255).astype("u1")), loc
        )

    def font(size):
        return ImageFont.truetype(
            os.environ.get(
                "SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"
            ),
            size,
            index=int(os.environ.get("SEOUL_FONT_INDEX", "1")),
        )

    for i, (label, code, ink, cloth) in enumerate(
        [
            ("마실", "SEOUL", "#edd8b5", "#873c2d"),
            ("백운", "SEOUL", "#dfe9e4", "#1d2932"),
            ("한강", "H-35", "#dae7da", "#2a4742"),
            ("새봄", "1935", "#3e4647", "#d8c6ad"),
        ]
    ):
        block = Image.new("RGB", (512, 128), cloth)
        drawing = ImageDraw.Draw(block)
        drawing.rounded_rectangle((10, 9, 501, 119), radius=8, outline=ink, width=3)
        for j in range(3):
            drawing.line((44 + 19 * j, 92, 59 + 19 * j, 41), ink, 9)
        drawing.text((207, 59), label, fill=ink, font=font(78), anchor="mm")
        drawing.line((307, 31, 307, 97), ink, 3)
        drawing.text((394, 63), code, fill=ink, font=font(37), anchor="mm")
        diffuse.paste(block, (3072, 3584 + i * 128))


def uv(name, u, v):
    if name in streetwear.SHADE:
        return streetwear.uv(name, u, v)
    if isinstance(name, int):
        x, y = 3072, 3584 + 128 * name
        w, h = 512, 128
    else:
        x, y = SLOTS.index(name) * 512, 3584
        w, h = 512, 512
    return (
        np.stack(
            [
                x + 4 + (1 - u if isinstance(name, int) else u) * (w - 8),
                y + 4 + (1 - v) * (h - 8),
            ],
            -1,
        )
        / 4096.0
    )


def ease(x):
    x = np.clip(x, 0.0, 1.0)
    return x * x * (3.0 - 2.0 * x)


def sweep(z, keys):
    data = np.asarray(keys)
    return PchipInterpolator(data[:, 0], data[:, 1:])(z)


def sgn(x, p):
    return np.sign(x) * np.abs(x) ** p


def lattice(nx, ny):
    return np.meshgrid(np.linspace(0.0, 1.0, nx + 1), np.linspace(0.0, 1.0, ny + 1))


def torso_weights(p):
    w = np.zeros((*p.shape[:-1], 12))
    z = p[..., 2]
    y = p[..., 1]
    w[..., 1] = ease((z - 0.965) * 7.6)
    w[..., 0] = 1.0 - w[..., 1]
    leg = ease((0.976 - z) * 7.3) * 0.83
    side = ease(0.5 - y * 5.2)
    w[..., 2] = leg * side
    w[..., 7] = leg * (1.0 - side)
    w[..., :2] *= 1.0 - leg[..., None]
    return w


def arm_weights(p, side):
    h = p[..., 2]
    w = np.zeros((*p.shape[:-1], 12))
    start = 5 if side < 0 else 10
    loose = ease((h - 1.065) / 0.136)
    shoulder = ease((h - 1.354) / 0.117) * (
        0.36 + 0.55 * ease((0.232 - abs(p[..., 1])) / 0.099)
    )
    w[..., 1] = shoulder
    w[..., start] = loose * (1.0 - shoulder)
    w[..., start + 1] = (1.0 - loose) * (1.0 - shoulder)
    return w


class Tailor(Gear):
    def __init__(self, slim, cut):
        super().__init__(None)
        self.slim = slim
        self.cut = cut
        self.thread = SLOTS[cut]
        self.cover = []
        self.weights = []
        self.high = 1.464
        self.low = (0.854, 0.889, 0.834, 0.903)[cut]
        self.depth = (0.004, 0.014, 0.010, 0.001)[cut]
        self.phase = (2.2, 1.41, 0.66, 0.37)[cut] + slim * 0.35

    def sheet(
        self,
        p,
        u,
        v,
        swatch,
        dye=1.0,
        side=0,
        step=2,
        repeat=False,
        kind=CLOTH,
        outward=None,
    ):
        # Normalized central differences respond to the actual panel folds.
        n = normalized(np.cross(np.gradient(p, axis=1), np.gradient(p, axis=0)))
        if repeat:
            # The duplicate vertices must coincide on the wrap, even when
            # folds are evaluated with different phases on the two sides.
            assert np.max(np.abs(p[:, 0] - p[:, -1])) < 0.00001
            n[:, 0] = n[:, -1] = normalized(n[:, 0] + n[:, -1])
        self.grid(p, uv(swatch, u, v), kind, n, outward, step=step)
        w = arm_weights(p, side) if side else torso_weights(p)
        # The storm flap spans the armhole. Different bone blends between
        # layers let a folded sleeve break through it during a gesture.
        # Fade all three layers into the same continuous skin field here.
        if self.cut in (DOWN, WIND) and np.max(p[..., 2]) > 1.19:
            h = ease((p[..., 2] - 1.19) / 0.09)
            w += h[..., None] * (self.yoke_weights(p) - w)
        self.weights.append(w.reshape(-1, 12))
        self.cover.append(np.broadcast_to(dye, p.shape[:-1]).ravel())

    def path(self, points, radius, color="carbon", steps=8, kind=HARDWARE):
        # Round binding, piping or cords. Keep the material independent
        # of shoulder dye. Caps finish inside the attached panel.
        d = normalized(np.gradient(points, axis=0))
        up = normalized(np.cross(d, [1, 0, 0]))
        out = normalized(np.cross(up, d))
        t, h = lattice(steps, len(points) - 1)
        p = points[:, None] + radius * (
            np.cos(t * TAU)[..., None] * up[:, None]
            + np.sin(t * TAU)[..., None] * out[:, None]
        )
        self.sheet(p, t, h, color, 0.0, repeat=True, step=2, kind=kind)

    def torso(self, u, v, add=0.0):
        # Forward extent, back extent and half-girth trace the sewn shell.
        # The junction at the hips overlaps the trousers as the legs separate.
        theta = (u - 0.5) * TAU
        c, s = np.cos(theta), np.sin(theta)
        high = self.high
        z = self.low + (high - self.low) * v
        profile = sweep(
            z,
            [
                (0.80, 0.158, 0.154, 0.205),
                (0.90, 0.153, 0.147, 0.204),
                (0.97, 0.166, 0.134, 0.197),
                (1.04, 0.169, 0.127, 0.183),
                (1.13, 0.154, 0.120, 0.174),
                (1.235, 0.158, 0.126, 0.186),
                (1.32, 0.149, 0.132, 0.190),
                (1.39, 0.125, 0.128, 0.187),
                (1.425, 0.097, 0.111, 0.157),
                (1.447, 0.075, 0.089, 0.114),
                (high, 0.051, 0.059, 0.055),
            ],
        )
        front, back, wide = np.moveaxis(profile, -1, 0)
        fit = ease((z - 0.87) * 8) * ease((1.413 - z) * 16)
        wide -= 0.017 * fit
        front -= 0.021 * fit
        back -= 0.011 * fit
        if self.slim:
            lift = np.exp(-(((z - 1.243) / 0.081) ** 2))
            front += 0.011 * lift - 0.017 * np.exp(-(((z - 0.97) / 0.09) ** 2))
            back -= 0.018 * lift
            wide -= 0.014 * ease((z - 0.974) * 13.2) * ease((1.46 - z) * 12.0)
        # Compress pleats at the waistband and into the side seams.
        smooth = ease(v * 15) * ease((1 - v) * 12)
        slack = 1.0 - ease((v - 0.28) * 3.0)
        side = np.abs(s)
        bias = theta + self.phase
        fold = 0.0043 * np.sin(theta * 9 + v * 3.4 + 0.63 * np.sin(v * 12 + theta))
        fold += 0.0037 * np.sin(
            theta * 13 + 2.3 * np.cos(theta * 4 + 3.6 * v) + v * 5.3
        )
        fold += slack * 0.0072 * np.sin(v * 38 + theta * 2 + 1.65 * np.sin(theta * 3.0))
        fold += side**3 * 0.0048 * np.sin(48 * v + theta * 5 + np.sin(6 * bias))
        fold += 0.0018 * np.cos(theta * 19 + v * 26)
        fold += 0.0031 * np.sin(18 * v + 0.62 * np.sin(theta * 2 + v * 11))
        fold *= 0.71
        if self.cut == DOWN:
            t = 8 * v + 0.044 * np.sin(theta * 3) + 0.016 * np.sin(theta * 7.0 + 1.6)
            fold = (
                0.56 * fold + 0.018 * np.power(np.abs(np.sin(np.pi * t)), 0.48) - 0.010
            )
        if self.cut == WIND:
            fold += 0.0042 * np.cos(5 * theta + v * 4.7) + 0.003 * np.sin(
                23 * theta + 7.0 * v
            )
        lower = 1.0 - ease(v * 10)
        slack_hem = (0.011 if self.cut in (HOOD, KNIT) else 0.003) * lower
        bulge = self.depth * (1.0 - ease((v - 0.883) * 9.0)) + add
        fold *= smooth * (0.61 + 0.39 * ease(abs(theta) * 5.0))
        wide += bulge + fold - slack_hem
        front += bulge + fold - slack_hem
        back += bulge + fold - slack_hem
        x = 0.5 * (front - back) + 0.5 * (front + back) * sgn(c, 0.86)
        y = wide * sgn(s, 0.89)
        z += smooth * (0.005 * np.sin(bias * 4) + 0.003 * np.sin(2 * theta + 5 * v))
        z += lower * 0.006 * np.sin(theta * 3 + self.phase)
        return np.stack([x, y, z], -1)

    def arm(self, u, v, side, add=0.0):
        theta = u * TAU
        c, s = np.cos(theta), np.sin(theta)
        z = 0.852 + v * (1.473 - 0.852)
        # Forearm, elbow, bicep and the curved head of each sleeve.
        profile = sweep(
            z,
            [
                (0.852, 0.042, 0.036, 0.236),
                (0.874, 0.047, 0.039, 0.236),
                (0.906, 0.049, 0.045, 0.235),
                (0.939, 0.055, 0.046, 0.230),
                (1.004, 0.059, 0.046, 0.226),
                (1.094, 0.055, 0.044, 0.224),
                (1.155, 0.058, 0.049, 0.218),
                (1.238, 0.067, 0.054, 0.211),
                (1.337, 0.082, 0.058, 0.204),
                (1.392, 0.089, 0.062, 0.191),
                (1.417, 0.085, 0.063, 0.177),
                (1.447, 0.065, 0.054, 0.159),
                (1.461, 0.039, 0.033, 0.145),
                (1.473, 0.003, 0.003, 0.133),
            ],
        )
        radius, depth, y = np.moveaxis(profile, -1, 0)
        if self.slim:
            y -= 0.016
            depth *= 0.947
            radius *= 0.949
        y += self.depth * 0.76 * ease(v * 4) * ease((1.0 - v) * 7)
        bias = self.phase + 1.43 * side
        fold = side * 0.0033 * np.sin(4 * theta + v * 11 + 2.2 * np.sin(4 * v + theta))
        fold += 0.0037 * np.sin(theta * 7 + v * 5.3)
        # Tension and gathering at the inner elbow and rib-knit cuff.
        elbow = np.exp(-(((z - 1.116) / 0.084) ** 2))
        fold += (0.0026 + 0.009 * elbow) * np.sin(
            v * 53 + theta * 2 + 1.47 * np.cos(theta * 2.0 + bias)
        )
        fold += 0.0033 * np.sin(12 * theta + v * 7.4 + 0.7 * np.sin(5 * theta))
        fold *= 0.47 + 0.29 * elbow
        extra = self.depth + 0.002
        if self.cut == DOWN:
            t = 7.6 * v + 0.043 * np.sin(theta * 2 + self.phase)
            fold = 0.76 * fold + 0.016 * abs(np.sin(np.pi * t)) ** 0.47 - 0.009
            extra += 0.004
        stretch = ease((v - 0.06) * 17.0) * ease((1 - v) * 6.1)
        radius += (fold + extra) * stretch + add
        depth += (fold + extra) * stretch + add
        x = 0.006 + 0.004 * ease((v - 0.42) * 3.0) + radius * c
        # Bury the inner half of the sleeve head in the armhole.
        y = y * side + depth * s
        z += stretch * (
            0.006 * np.cos(theta + side * bias) + 0.011 * np.cos(2.8 * v + theta * 2)
        )
        # The sleeve cap falls away from the neck, tucked under the yoke.
        z -= (0.034 + 0.20 * (abs(y) - 0.16)) * ease((v - 0.59) * 2.63)
        return np.stack([x, y, z], -1)

    def sleeves(self):
        for side in [-1, 1]:
            u, v = lattice(36, 64 if self.cut == DOWN else 48)
            x = self.arm(u, v, side)
            self.sheet(x, u, v, self.thread, side=side, repeat=True)
            # Gather the wrist into its own hem. A small inward return
            # covers the opening where the hand and the sleeve intersect.
            u, v = lattice(36, 8)
            fold = (0.003 + np.sin(v * np.pi) * 0.0018) - 0.017 * ease((0.18 - v) * 7)
            cuff = self.arm(u, 0.089 * v, side, fold)
            self.sheet(cuff, u, v, "rib", 0.64, side=side, repeat=True)
            for offset in ((0.583, 0.612), (0.635, 0.650)) if self.cut == WIND else ():
                u, v = lattice(36, 4)
                panel = self.arm(
                    u, offset[0] + v * (offset[1] - offset[0]), side, 0.0053
                )
                self.sheet(panel, u, v, "reflect", 0.0, side, repeat=True, kind=PRINT)
            if self.cut in (WIND, DOWN):
                # Elastic cuff with a tab and small reflective pull.
                u, v = lattice(20, 6)
                angle = (0.25 if side > 0 else 0.75) + 0.39 * (u - 0.5)
                flap = self.arm(angle, 0.026 + v * 0.035, side, 0.007)
                self.sheet(flap, u, v, "nylon", 0.32, side)
                tab = self.arm(angle[:, :3], 0.026 + v[:, :3] * 0.035, side, 0.0085)
                self.sheet(tab, u[:, :3], v[:, :3], "steel", 0.0, side, kind=PRINT)
            if self.cut in (KNIT, HOOD):
                u, v = lattice(36, 2)
                self.sheet(
                    self.arm(u, 0.055 + 0.009 * v, side, 0.0058),
                    u,
                    v,
                    "rib",
                    0.40,
                    side,
                    repeat=True,
                )

    def bottom(self):
        u, v = lattice(60, 8)
        lip = 0.076 if self.cut in (KNIT, HOOD) else 0.036
        edge = 0.004 + 0.004 * np.sin(v * np.pi) - 0.012 * ease((0.16 - v) * 7.0)
        vv = v * lip
        shade = "rib" if self.cut in (KNIT, HOOD) else "nylon"
        self.sheet(self.torso(u, vv, edge), u, v, shade, 0.76, repeat=True)

    def front(self, lo, hi, half, nx, ny, center=0.5, raise_by=0.006):
        u, v = lattice(nx, ny)
        p = self.torso(center + half * (u - 0.5) * 2, lo + (hi - lo) * v, raise_by)
        return p, u, v

    def fastening(self):
        # The tape bends over the chest into the stand. Sample both
        # surfaces on the centre line, in the same frame as the slider.
        b = 0.932
        u, v = lattice(10, 88)
        x = self.torso(
            np.full_like(v, 0.5),
            0.039 + (b - 0.039) * v,
            0.010 if self.cut == DOWN else 0.013,
        )
        _, h = lattice(10, 22)
        up = self.stand(np.full_like(h, 0.5), 0.039 + 0.742 * h)
        up[..., 0] += 0.007
        x = np.concatenate([x[:-1], up], axis=0)
        x[..., 0] = gaussian_filter(x[..., 0], (1.31, 0), mode="nearest")
        x[..., 2] = gaussian_filter(x[..., 2], (1.05, 0), mode="nearest")
        u, v = lattice(10, len(x) - 1)
        x[..., 0] += 0.0021 * np.sin(u * np.pi)
        x[..., 1] += 0.015 * (u - 0.5)
        self.sheet(x, u, v, "tape", 0.0, kind=HARDWARE)
        for side in (-1, 1):
            p = x[:, 5:6].copy()
            p = np.broadcast_to(p, u.shape + (3,)).copy()
            p[..., 1] += side * (0.0048 + u * 0.010)
            p[..., 0] += (
                0.0006 + 0.0017 * np.sin(np.pi * u) - 0.010 * ease((u - 0.74) * 4.0)
            )
            self.sheet(p, u, v, "nylon", 0.72, outward=[1, 0, 0])
            # Narrow topstitched seam down the placket.
            q = p[:, :3].copy()
            q[..., 0] += 0.00041
            self.sheet(q, u[:, :3], v[:, :3], "rib", 0.36, outward=[1, 0, 0])
        self.slider(x[-6, 5])

    def slider(self, tip):
        # Small die-cast slider over a waterproof zip. Hardware is
        # attached to the same pose weights as the centre placket.
        def block(offset, size, name, bevel=0.0014):
            start = self.start
            self.block(tip + offset, size, name, bevel)
            self.weights.append(np.tile(np.eye(12)[1], (self.start - start, 1)))
            self.cover.append(np.zeros(self.start - start))

        block([0.0044, 0.0, 0.0], [0.009, 0.017, 0.023], "carbon", 0.0017)
        block([0.0098, 0.0, 0.0], [0.0045, 0.013, 0.018], "anodized")
        block([0.0121, 0.0, 0.002], [0.006, 0.005, 0.011], "steel")
        # Open pull, curved corners and a dipped textured tongue.
        phi = np.linspace(0.0, TAU, 25)
        loop = np.stack(
            [
                0.015 - 0.0028 * np.cos(phi),
                0.0058 * np.sin(phi),
                -0.007 + 0.0083 * np.cos(phi),
            ],
            -1,
        )
        self.path(tip + loop, 0.00144, "anodized")
        path = np.array(
            [
                [0.0146, 0.0, -0.014],
                [0.0165, 0.0, -0.019],
                [0.019, 0.001, -0.023],
                [0.0205, 0.002, -0.027],
                [0.021, 0.002, -0.030],
            ]
        )
        self.path(tip + path, 0.00262, "edge")
        block([0.021, 0.002, -0.039], [0.0058, 0.012, 0.027], "carbon")
        block(
            [0.0214, 0.002, -0.048],
            [0.0062, 0.0125, 0.0051],
            "signal" if self.cut == WIND else "brass",
        )
        block([0.0243, 0.002, -0.038], [0.0018, 0.004, 0.009], "anodized", 0.0004)

    def hood(self):
        # A folded, lined hood resting against the back and shoulders.
        # Sweep its opening around the neck, dropping into a pouch behind
        # the nape. The rim thickens and turns inwards onto the lining.
        u, v = lattice(64, 24)
        a = TAU * (u - 0.5)
        c, s = np.cos(a), np.sin(a)
        behind = 0.5 - 0.5 * c
        zbase = 1.399 - 0.148 * behind**2
        ztop = 1.436 + 0.081 * behind + 0.033 * s * s
        z = zbase + v * (ztop - zbase)
        ridge = (
            0.029 * np.sin(v * np.pi)
            + 0.010 * np.sin(4.5 * np.pi * v + 1.96 * s)
            + 0.005 * np.cos(5 * a - 4 * v)
        )
        rx = 0.101 + 0.015 * c - 0.04 * ease((v - 0.78) * 5)
        x = (rx + ridge) * c - 0.038 * behind
        y = (0.114 + 0.026 * behind + ridge) * s
        coords = np.stack([x, y, z], -1)
        self.sheet(coords, u, v, self.thread, repeat=True)
        # Closed turned edge. The dark lining is also double-layered at
        # the neck, where the head turns independently of the body.
        edge = coords[-1].copy()
        inner = np.stack([0.058 * c[-1], 0.07 * s[-1], 1.451 + 0.011 * c[-1]], -1)
        u, v = lattice(64, 6)
        bridge = (1.0 - v[..., None]) * edge + v[..., None] * inner
        bridge[..., 2] += 0.008 * np.sin(v * np.pi)
        self.sheet(bridge, u, v, "fleece", 0.42, repeat=True)
        u, v = lattice(64, 2)
        self.sheet(bridge[:3] + [0.0, 0.0, 0.002], u, v, "rib", 0.81, repeat=True)

    @staticmethod
    def yoke_weights(p):
        binder = ease((np.abs(p[..., 1]) - 0.088) / 0.139)[..., None]
        sleeve = np.where(
            (p[..., 1] < 0)[..., None], arm_weights(p, -1), arm_weights(p, 1)
        )
        return torso_weights(p) * (1 - binder) + sleeve * binder

    def yoke(self):
        # The yoke crosses the chest and wraps over the sleeve. Probe
        # both shells so it bridges their join without following every
        # crease of the armhole underneath.
        from scipy.ndimage import grey_closing

        shell = streetwear.Shell(np.vstack(self.point), np.vstack(self.near))
        u, v = lattice(50, 52)
        cuff = self.cut == DOWN
        y = (0.251 if self.slim else 0.266) * u
        slope = ease((u - 0.32) * 1.38)
        seam = (
            0.396
            + 0.142 * np.sin(np.pi * u)
            - 0.702 * slope
            + 0.16 * ease((u - 0.76) * 5.0)
        )
        back = np.pi - 0.33 + 0.45 * slope
        angle = seam + (back - seam) * v
        axis = np.stack([np.cos(angle), angle * 0, np.sin(angle)], -1)
        for sign in (-1, 1):
            origin = np.stack([y * 0, sign * y, y * 0 + 1.292], -1)
            sample = shell.surface(origin, axis)
            bridge = gaussian_filter(grey_closing(sample, size=(3, 11)), (1.67, 3.85))
            radius = 0.5 * (bridge + sample + np.hypot(bridge - sample, 0.006))
            fade = ease((1.0 - u) * 4.1)
            radius = sample + (radius - sample) * fade
            tension = ease((u - 0.39) * 4.0) * ease((0.98 - u) * 4.0)
            bias = 1.0 - 0.81 * ease(np.sin(angle))
            radius += tension * bias * (0.005 if cuff else 0.009)
            edge = np.minimum(np.minimum(v, 1.0 - v), 1.0 - u)
            wrinkle = np.sin(19.0 * u + 8 * v + sign) + np.sin(
                8.0 * u - 19 * v + 3 * sign
            )
            radius += 0.0037 + 0.00105 * wrinkle * np.sin(np.pi * u)
            radius -= (0.0055 + np.maximum(0, bridge - sample)) * (
                1.0 - ease(edge * 27.0)
            )
            radius -= 0.0078 * (1.0 - ease((1.0 - u) * 6.5))
            # Bury the centre under the collar. The outer seam turns
            # back into the broad cloth at the side and on the chest.
            radius -= (
                0.012
                * ease((0.417 - u) * 7.0)
                * ease((radius * np.sin(angle) - 0.143) * 50.0)
            )
            p = origin + axis * radius[..., None]

            def attach(cloth, u, v, swatch, dye):
                self.sheet(cloth, u, v, swatch, dye, outward=[0, 0, 1])
                self.weights[-1] = self.yoke_weights(cloth).reshape(-1, 12)

            attach(
                p,
                u,
                v,
                "nylon",
                (0.943 if cuff else 0.958) + 0.04 * ease((u - 0.59) * 2.88),
            )
            # Folded seam with a narrow shaded lip.
            a, b = lattice(50, 4)
            line = p[1] + b[..., None] * 0.47 * (p[2] - p[1])
            lift = 0.0007 + 0.0015 * np.sin(b * np.pi)
            q = line + axis[1] * lift[..., None]
            attach(q, a, b, "rib", 0.54)
            edge = q[2:] + 0.00056 * axis[1]
            attach(edge, a[2:], b[2:], "nylon", 0.80)

    def stand(self, u, v):
        # Travel up the outside, over the rolled lip, then down the
        # lining. The body weld follows its own crumpled shoulder contour.
        down = self.cut == DOWN
        knit = self.cut == KNIT
        theta = (u - 0.5) * TAU
        c, s = np.cos(theta), np.sin(theta)
        base = (
            (0.967 if knit else 0.958)
            - 0.026 * c
            + 0.012 * (1.0 - c**2)
            + 0.006 * np.cos(3 * theta)
        )
        start = self.torso(u, base)
        front = 1.463 if knit else 1.482 if down else 1.476
        top = (
            front
            + (0.007 if knit else 0.016) * (1.0 - c)
            + 0.0023 * np.sin(3 * theta + self.phase)
        )
        fold = np.sin(8 * theta + 3.0 * v + self.phase) + 0.44 * np.cos(
            13 * theta - 1.48 * v
        )
        waviness = (0.00083 if knit else 0.0023) * fold
        hem = 1.0 - ease((v - 0.795) * 6.0)
        cross = 0.005 if knit else 0.009 if not down else 0.016
        lift = ease((v - 0.14) * 1.59)
        r = (0.060 if knit else 0.065) + cross * hem + waviness
        y = (0.060 if knit else 0.064) + cross * hem + waviness
        loft = np.sin(np.pi * np.clip(v / 0.75, 0.0, 1.0))
        r += (0.014 if down else 0.007) * loft
        y += (0.013 if down else 0.006) * loft
        x0 = 0.009 + 0.006 * c
        # The top curls inward by a few millimetres then drops away.
        height = np.minimum(v / 0.795, 1.0)
        z = start[..., 2] * (1.0 - height) + top * height + 0.0017 * fold * lift
        z += 0.0022 * np.sin(np.pi * ease((v - 0.751) / 0.11))
        z -= (0.035 if not knit else 0.018) * ease((v - 0.823) * 5.75)
        q = np.stack([x0 + r * c, y * s, z], axis=-1)
        # Sink the seam allowance under the yoke.
        lower = start.copy()
        outset = -0.005 + 0.011 * ease(v * 13.0)
        lower[..., 0] += outset * c
        lower[..., 1] += outset * s
        lower[..., 2] = z
        k = ease((v - 0.075) / 0.628)
        return lower + (q - lower) * k[..., None]

    def collar(self):
        u, v = lattice(80, 32)
        p = self.stand(u, v)
        cotton = self.cut == KNIT
        dye = 0.82 - 0.58 * ease((v - 0.813) * 12.0)
        self.sheet(p, u, v, "rib" if cotton else "nylon", dye, repeat=True)
        # Rolled outer edge, with a narrow dark seam under it.
        for start, depth, tone in [(0.716, 0.020, 0.28), (0.75, 0.079, 0.81)]:
            u, v = lattice(80, 4)
            a = (u - 0.5) * TAU
            q = self.stand(u, start + depth * v)
            lift = 0.00076 + 0.00084 * np.sin(v * np.pi)
            q[..., 0] += lift * np.cos(a)
            q[..., 1] += lift * np.sin(a)
            q[..., 2] += lift * (0.6 if tone > 0.5 else 0.0)
            self.sheet(q, u, v, "rib", tone, repeat=True)

    def pocket(self):
        u, v = lattice(32, 14)
        w = 0.138 - 0.064 * ease(0.1 + 1.42 * v)
        bulge = 0.010 + 0.008 * np.sin(v * np.pi) * np.sin(u * np.pi)
        p = self.torso(0.5 + w * (u - 0.5) * 2, 0.069 + v * 0.264, bulge)
        self.sheet(p, u, v, "fleece", 0.94)
        for side in [-1, 1]:
            self.path(p[:, 0 if side < 0 else -1], 0.0034, "edge", kind=PRINT)
        # Individual tubular drawstrings, metal end caps.
        for sign in [-1, 1]:
            length = 0.141 + 0.023 * sign
            t = np.linspace(0, 1, 19)
            line = self.torso(
                0.5 + sign * (0.047 + 0.004 * np.sin(6 * t)),
                0.928 - length * t / 0.58,
                0.017,
            )
            line[:, 0] += 0.014 * np.sin(t * np.pi * 0.5)
            self.path(line, 0.0029, "edge")
            self.path(line[-3:], 0.004, "steel")

    def make(self):
        u, v = lattice(64, 72 if self.cut == DOWN else 52)
        dye = (
            1.0 - 0.43 * ease((v - 0.61) * 39.0) * ease((0.747 - v) * 38.0)
            if self.cut == WIND
            else 1.0
        )
        self.sheet(self.torso(u, v), u, v, self.thread, dye, repeat=True)
        self.bottom()
        self.sleeves()
        if self.cut in (DOWN, WIND):
            self.yoke()
        if self.cut == HOOD:
            self.hood()
            self.pocket()
        else:
            self.collar()
        if self.cut in (DOWN, WIND):
            self.fastening()
        if self.cut == WIND:
            u, v = lattice(64, 16)
            lower = 0.608 - 0.049 * np.sin(u * TAU) ** 2
            p = self.torso(u, lower + 0.018 * v, 0.0052)
            self.sheet(p, u, v, "reflect", 0.0, repeat=True)
            for side in [-1, 1]:
                u, v = lattice(16, 12)
                p = self.torso(
                    0.5 + side * (0.096 + (0.065 - 0.02 * v) * (2 * u - 1)),
                    0.086 + 0.198 * v,
                    0.012,
                )
                self.sheet(p, u, v, "nylon", 0.82, outward=[1, 0, 0])
                flap = self.torso(
                    0.5 + side * (0.096 + 0.051 * (2 * u - 1)), 0.229 + 0.074 * v, 0.018
                )
                self.sheet(flap, u, v, "plain", 0.60, outward=[1, 0, 0])
            # The back vent overlaps the yoke and shadows a narrow
            # reflective welt. Sample both sides of the rear UV seam.
            u, v = lattice(32, 10)
            back = 0.33 * (u - 0.5)
            lo = 0.688 - 0.072 * np.sin(np.pi * u) ** 2
            seam = self.torso(back, lo - 0.008 + v * 0.011, 0.013)
            self.sheet(seam, u, v, "steel", 0.0, kind=PRINT)
            vent = self.torso(back, lo + v * 0.136, 0.011 + 0.013 * (1.0 - v))
            self.sheet(vent, u, v, "plain", 0.42)
        if self.cut == DOWN:
            for side in [-1, 1]:
                u, v = lattice(8, 16)
                opening = self.torso(
                    0.5 + side * (0.097 + 0.05 * v + 0.014 * u), 0.095 + 0.21 * v, 0.015
                )
                self.sheet(opening, u, v, "tape", 0.0, kind=HARDWARE, outward=[1, 0, 0])
        if self.cut in (KNIT, HOOD):
            # Paired raglan seams sit on top of the curved chest. Follow
            # the actual panel folds rather than drawing straight UV lines.
            u, v = lattice(4, 24)
            for side in [-1, 1]:
                seam = 0.164 - 0.078 * v + 0.0048 * u
                p = self.torso(0.5 + side * seam, 0.622 + v * 0.308, 0.0035)
                self.sheet(p, u, v, "rib", 0.70, outward=[1, 0, 0])
        center = 0.548 if self.cut == WIND else 0.55
        p, u, v = self.front(
            0.686, 0.717, 0.023, 12, 4, center, 0.0083 if self.cut == WIND else 0.0045
        )
        self.sheet(p, u, v, self.cut, 0.0, kind=PRINT)
        p = np.vstack(self.point)
        n = np.vstack(self.facing)
        w = np.vstack(self.weights)
        assert np.min(np.linalg.norm(n, axis=1)) > 0.98
        assert np.isfinite(p).all() and np.isfinite(w).all()
        assert np.allclose(w.sum(1), 1.0)
        return (
            p,
            n,
            np.vstack(self.tex),
            np.hstack(self.kind),
            w,
            np.vstack(self.near),
            np.vstack(self.far),
            np.hstack(self.cover),
        )
