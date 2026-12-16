"""Everyday equipment for the 2035 cast. Dimensions are in metres.

Fit webbing over the *finished* shoulder of each cut, including its lapels.
The backpack, postal satchel and jacket stay separate for the keepsake pins.
"""

import os

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter, maximum_filter
from topology import normals

# Right hand strip below the four shoes in the clothing atlas.
OX, OY = 3584, 2048
STRAP, HARDWARE, GLASS, PRINT = range(4, 8)
PASS, CAMERA, APRON, PACK, SLING, VEST = range(1, 7)
SHADE = {
    "carbon": "#222831",
    "edge": "#10161a",
    "anodized": "#444f51",
    "reflect": "#dbd6be",
    "copper": "#a87a4b",
    "glass": "#18313b",
    "ring": "#8a948e",
    "signal": "#57b5aa",
    "lining": "#573628",
    "leather": "#7f4a31",
    "teal": "#204542",
    "wax": "#383834",
    "red": "#a13d2c",
    "brass": "#b79361",
    "steel": "#737d81",
    "label": "#ecdcbf",
}
PATCH = {
    "loop": (6, 6, 120, 636),
    "strap": (134, 6, 248, 636),
    "harness": (262, 6, 376, 636),
    "hide": (390, 6, 504, 636),
    "badge": (8, 652, 318, 1134),
    "tab": (334, 652, 502, 776),
    "lens": (334, 792, 502, 960),
    "field": (334, 976, 502, 1134),
    "bib": (8, 1152, 504, 1776),
}


def atlas(diffuse):
    page = Image.new("RGB", (512, 2048), "#273739")
    rng = np.random.default_rng(2035)

    def font(size):
        return ImageFont.truetype(
            os.environ.get("SEOUL_FONT", "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"),
            size,
            index=int(os.environ.get("SEOUL_FONT_INDEX", "1")),
        )

    def mark(d, x, y, r, color):
        # Three narrowing strokes over the river. Also used on camera patches.
        for i in range(3):
            q = (i - 1) * r * 0.6
            d.line(
                (
                    x + q - r * 0.16,
                    y + r * (0.54 - 0.17 * i),
                    x + q + r * 0.18,
                    y - r * (0.82 - 0.17 * abs(i - 1)),
                ),
                color,
                max(1, int(0.22 * r)),
            )
        d.line((x - r, y + 0.86 * r, x + r, y + 0.86 * r), color, max(1, int(0.12 * r)))

    for name, (x, y, u, v) in PATCH.items():
        w, h = u - x + 1, v - y + 1
        item = Image.new("RGB", (w, h))
        d = ImageDraw.Draw(item)
        if name in ("strap", "loop", "harness", "hide", "bib"):
            paint = {
                "loop": (27, 63, 60),
                "strap": (32, 38, 45),
                "harness": (39, 53, 64),
                "hide": (86, 52, 38),
                "bib": (115, 75, 50),
            }[name]
            t, s = np.indices((h, w))
            fleck = rng.normal(0.0, 0.064, (h, w))
            grain = np.sin((s + np.sin(t * np.pi / 3.0)) * np.pi / 2.0) * 0.068 + 0.064 * np.cos(
                t * np.pi / 2.0
            )
            if name == "bib":
                grain = gaussian_filter(rng.normal(0.0, 0.54, (h, w)), 2.0) + 0.04 * np.cos(
                    s * 0.135 + t * 0.043
                )
                grain += 0.022 * np.sin(t * 1.5)
            item = Image.fromarray(((1.0 + grain + fleck)[:, :, None] * paint).clip(0, 255).astype("u1"))
            d = ImageDraw.Draw(item)
            for edge in (7, w - 8):
                d.line((edge, 0, edge, h), "#261d18" if name in ("hide", "bib") else "#17212a", 3)
                for q in range(0, h, 14):
                    d.line(
                        (edge, q, edge, q + 8), "#a67b4f" if name in ("hide", "bib") else "#768083", 1
                    )
            if name == "loop":
                for cy in (80, 280, 480):
                    mark(d, w // 2, cy, 24, "#c5d4bf")
                    d.text((w // 2, cy + 51), "S-35", fill="#afbaa9", font=font(22), anchor="mm")
                d.line((w - 22, 0, w - 22, h), "#5f9792", 3)
            if name == "bib":
                for q in (23, 145, 470, 598):
                    d.line((0, q, w, q), "#4a2c20", 2)
                    for i in range(0, w, 9):
                        d.line((i, q - 2, i + 6, q - 2), "#c29469", 1)
                mark(d, w // 2, 90, 26, "#d7b48d")
                d.rounded_rectangle((102, 192, 395, 356), 12, outline="#492a1a", width=4)
                d.line((105, 202, 392, 202), "#c89869", 4)
                d.line((321, 211, 321, 355), "#542b18", 2)
        elif name == "badge":
            item.paste("#e9e5d7", (0, 0, w, h))
            d.rectangle((0, 0, w, 104), "#193d3e")
            d.text((24, 51), "시민 연결망", font=font(35), anchor="lm", fill="#f4f3da")
            mark(d, w - 54, 52, 23, "#96d7bc")
            d.text((21, 126), "현장 활동증", font=font(43), anchor="lt", fill="#193235")
            d.text((24, 201), "SEOUL  /  2035", font=font(22), anchor="lm", fill="#526e6b")
            for j in range(23):
                line = [(i, int(298 + 2.9 * j + 26 * np.sin(i * 0.025 + j * 0.105))) for i in range(w)]
                d.line(line, fill="#509389", width=2)
            d.rectangle((0, h - 56, w, h), "#245653")
            d.text((20, h - 29), "CITY LINK   •   05", font=font(22), anchor="lm", fill="#edeed9")
            for rad in (18, 30, 42):
                d.arc(
                    (w - 65 - rad, 235 - rad, w - 65 + rad, 235 + rad), 310, 50, fill="#387371", width=6
                )
        elif name == "lens":
            t, s = np.indices((h, w))
            x0, y0 = s / w - 0.5, t / h - 0.5
            r = np.hypot(x0, y0)
            col = np.zeros((h, w, 3)) + [12, 22, 25]
            col += np.exp(-32.0 * (r - 0.35) ** 2)[:, :, None] * [19, 30, 32]
            col += np.exp(-370.0 * (r - 0.44) ** 2)[:, :, None] * [37, 13, 10]
            col += np.exp(-54.0 * ((x0 + 0.225) ** 2 + (y0 + 0.20) ** 2))[:, :, None] * [29, 72, 74]
            col[r < 0.182] *= 0.24
            item = Image.fromarray(col.astype("u1"))
            d = ImageDraw.Draw(item)
            d.ellipse((42, 40, 51, 49), fill="#afcbcc")
            d.ellipse((60, 61, 63, 64), fill="#cedeec")
        else:
            item.paste("#222d31", (0, 0, w, h))
            mark(d, w // 2, h // 2 - 15, 28, "#d4b47f" if name == "field" else "#d6dfda")
            d.text(
                (w // 2, h - 27),
                "마실" if name == "field" else "S35",
                anchor="mm",
                font=font(22),
                fill="#dedbcc",
            )
        page.paste(item, (x, y))
    d = ImageDraw.Draw(page)
    for i, c in enumerate(SHADE.values()):
        x, y = (i % 4) * 128, 1792 + (i // 4) * 64
        d.rectangle((x, y, x + 127, y + 63), c)
    diffuse.paste(page, (OX, OY))


def uv(name, s, t):
    if name in SHADE:
        i = list(SHADE).index(name)
        return np.broadcast_to(
            ((OX + 64 + 128 * (i % 4)) / 4096.0, (OY + 1824 + 64 * (i // 4)) / 4096.0), s.shape + (2,)
        )
    x, y, u, v = PATCH[name]
    return np.stack([OX + x + 1 + (u - x - 2) * s, OY + y + 1 + (v - y - 2) * t], axis=-1) / 4096.0


def normalized(p):
    return p / np.linalg.norm(p, axis=-1, keepdims=True).clip(1.0e-12)


class Shell:
    def __init__(self, points, tri, arm=None):
        from embreex.mesh_construction import TriangleMesh
        from embreex.rtcore_scene import EmbreeScene

        self.scene = EmbreeScene()
        self.mesh = TriangleMesh(self.scene, points.astype("f"), tri.astype("i"))

        if arm is not None:
            self.trunk = Shell(points, tri[arm[tri].mean(1) < 0.55])

    def surface(self, origin, axis):
        # Parallel rays for the chest, radial rays over the shoulder.
        start = origin + 0.64 * axis
        d = self.scene.run(
            start.reshape(-1, 3).astype("f"), -axis.reshape(-1, 3).astype("f"), query="DISTANCE"
        )
        return (0.64 - d.reshape(origin.shape[:-1])).clip(0.04, 0.25)

    def chest(self, y, z):
        y, z = np.broadcast_arrays(y, z)
        p = np.stack([y * 0.0, y, z], axis=-1)
        return self.surface(p, np.broadcast_to([1.0, 0.0, 0.0], p.shape))

    def tab(self, width=0.038, low=1.118, high=1.232):
        x = self.chest(np.linspace(-width, width, 7)[None, :], np.linspace(low, high, 12)[:, None])
        return x.max() + 0.004


class Gear:
    def __init__(self, shell):
        self.shell = shell
        self.point = []
        self.facing = []
        self.tex = []
        self.kind = []
        self.near = []
        self.far = []
        self.start = 0

    def grid(self, p, st, kind, n=None, outward=None, step=1):
        h, w = p.shape[:2]
        ids = np.arange(w * h).reshape(h, w)

        def tri(q):
            return np.stack(
                [q[:-1, :-1], q[:-1, 1:], q[1:, 1:], q[1:, 1:], q[1:, :-1], q[:-1, :-1]], axis=-1
            ).reshape(-1, 3)

        v = p.reshape(-1, 3)
        near = tri(ids)
        if n is None:
            n = normals(v, near)
        n = n.reshape(-1, 3)
        if outward is not None and n.mean(0) @ outward < 0:
            n = -n
            ids = ids[:, ::-1]
            near = tri(ids)
        if step > 1:
            assert (h - 1) % step == 0 and (w - 1) % step == 0
        self.point.append(v)
        self.facing.append(n)
        self.tex.append(st.reshape(-1, 2))
        self.kind.append(np.full(len(v), kind))
        self.near.append(near + self.start)
        self.far.append(tri(ids[::step, ::step]) + self.start)
        self.start += w * h

    def block(self, center, size, color, bevel=0.0015, kind=HARDWARE):
        # Round every edge of the box. The duplicate corners of the six
        # charts get identical normals at the fillet.
        r = min(bevel, min(size) * 0.49)
        half = np.array(size) * 0.5
        for i in range(3):
            j, k = (i + 1) % 3, (i + 2) % 3

            def axis(d):
                return np.array([-half[d], -half[d] + r, half[d] - r, half[d]])

            for sign in [-1.0, 1.0]:
                s, t = np.meshgrid(axis(j) * sign, axis(k))
                p = np.zeros(s.shape + (3,))
                p[:, :, i] = sign * half[i]
                p[:, :, j] = s
                p[:, :, k] = t
                corner = np.clip(p, -half + r, half - r)
                n = normalized(p - corner)
                self.grid(corner + center + n * r, uv(color, s, t), kind, n)

    def dial(self, x, y, z, rings, color, kind=HARDWARE, sides=20):
        # A turned rim or button. X is the bore axis.
        r = np.array(rings)[:, 1, None]
        angle = np.linspace(0, 2 * np.pi, sides + 1)[None, :]
        p = np.stack(
            [x + np.array(rings)[:, 0, None] + angle * 0, y + r * np.cos(angle), z + r * np.sin(angle)],
            axis=2,
        )
        vs, us = np.indices(p.shape[:2])
        n = normals(p.reshape(-1, 3), self.triangles(p)).reshape(p.shape)
        n[:, 0] = n[:, -1] = normalized(n[:, 0] + n[:, -1])
        self.grid(p, uv(color, us, vs), kind, n)

    @staticmethod
    def triangles(p):
        ids = np.arange(np.prod(p.shape[:2])).reshape(p.shape[:2])
        return np.stack(
            [ids[:-1, :-1], ids[:-1, 1:], ids[1:, 1:], ids[1:, 1:], ids[1:, :-1], ids[:-1, :-1]], axis=-1
        ).reshape(-1, 3)

    def patch(self, x, y, z, w, h, label, kind=PRINT):
        t, s = np.indices((2, 2))
        p = np.stack([x + 0 * s, y + (0.5 - s) * w, z + (0.5 - t) * h], axis=2)
        self.grid(p, uv(label, s, t), kind)

    def neck_loop(self, anchors, top, width, fabric, sweep):
        # On the shoulder, the pattern lies on a developed cylinder.
        # Rotate the cross-section through a quarter ellipse on either
        # side of the nape. Both halves share their centre row, including
        # the reduced mesh. A single strip runs from rivet to rivet.
        crown = 1.345
        radius = 0.115
        u = np.linspace(0.0, 1.0, 7)[None, :]
        across = width * (u - 0.5)
        quarter = np.pi * 0.5
        bend = np.linspace(0, quarter, 21)[:, None]
        extent = radius * sweep
        distance = extent * np.sin(bend)
        lateral = top * np.cos(bend)
        tx = extent * np.cos(bend)
        ty = -top * np.sin(bend)
        length = np.hypot(tx, ty)

        def run(start, sign):
            _, y, z = start
            count = 4 if z > 1.30 else 22
            angles = np.linspace(0.0, quarter, 21)[:-1]
            angle = np.r_[np.zeros(count), angles][:, None]
            arc = np.r_[np.linspace(0, crown - z, count + 1)[:-1], crown - z + radius * angles]
            height = np.r_[np.linspace(z, crown, count + 1)[:-1], np.full(len(angles), crown)]
            along = arc / (crown - z + radius * quarter)
            centre = sign * top + (y - sign * top) * (1 - along) ** 1.62
            theta = quarter + (distance - sign * across * ty / length) / radius
            lateral_back = sign * lateral + across * tx / length
            theta = np.vstack([angle + u * 0, theta])
            side = np.vstack([centre[:, None] + across, lateral_back])
            elev = np.r_[height, np.full(len(bend), crown)][:, None] + u * 0
            origins = np.stack([side * 0, side, elev], axis=-1)
            axes = np.stack([np.cos(theta), 0 * theta, np.sin(theta)], axis=-1)
            entry = np.clip(1 - np.arange(len(elev))[:, None] / min(count, 10), 0, 1) ** 2
            return origins, axes, entry

        # Reverse both axes to retain winding on the returning shoulder.
        left, right = run(anchors[0], -1), run(anchors[1], 1)
        origin, axis, entry = [
            np.vstack([a, b[-2::-1, ::-1]]) for a, b in zip(left, right, strict=True)
        ]
        depth = self.shell.surface(origin, axis)
        raw = depth + 0.001
        contour = gaussian_filter(maximum_filter(depth, (3, 3)), (1.35, 0.94))
        depth = np.maximum(contour, raw)
        ends = np.where(
            np.arange(len(depth))[:, None] < len(depth) // 2, anchors[0][0], anchors[1][0]
        )
        depth += entry * np.maximum(0.0, ends - depth)
        depth += 0.0014 + 0.0016 * (1 - 4 * (u - 0.5) ** 2)
        path = origin + axis * depth[:, :, None]
        middle = len(path) // 2
        travel = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path[:, 3], axis=0), axis=1))]
        from_seam = travel - travel[middle]
        t = np.abs(from_seam) / np.where(from_seam < 0, travel[middle], from_seam[-1])
        self.trim(path, axis, fabric, t)
        return path

    def trim(self, p, axis, fabric, along):
        s, t = np.meshgrid(np.linspace(0, 1, p.shape[1]), along)
        self.grid(p, uv(fabric, s, t), STRAP, outward=axis.mean((0, 1)), step=2)
        # The narrow returns keep the hem visible in profile.
        for edge in (0, -1):
            a = p[:, edge]
            b = a - 0.0034 * axis[:, edge]
            side = np.stack([a, b], axis=1)
            self.grid(side, uv("edge", s[:, :2], t[:, :2]), STRAP)

    def webbing(self, start, top, end, width, fabric, back=0.08):
        x, y, z = start
        # On a wide strap, sample across the width as well as along the seam.
        theta = np.linspace(0, np.pi, 33)
        rows = np.r_[np.zeros(24), theta, np.ones(12) * np.pi]
        rows = rows[:, None]
        z0 = 1.345
        elev = np.r_[
            np.linspace(z, z0, 25)[:-1], np.full(len(theta), z0), np.linspace(z0, z0 - back, 13)[1:]
        ]
        arc = np.r_[elev[:24] - z, z0 - z + 0.115 * theta, z0 - z + 0.115 * np.pi + z0 - elev[-12:]]
        crown = arc[40]
        u = np.clip(arc / crown, 0.0, 1.0)
        v = np.clip((arc - crown) / (arc[-1] - crown), 0.0, 1.0)
        lateral = y + (top - y) * (1.0 - (1.0 - u) ** 1.5) + (end - top) * v**2
        cols = np.linspace(0.0, 1.0, 7)[None, :]
        gy = lateral[:, None] + (cols - 0.5) * width
        p = np.stack([0.0 * gy, gy, elev[:, None] + gy * 0.0], axis=-1)
        axis = np.stack([np.cos(rows) + 0.0 * gy, gy * 0.0, np.sin(rows) + 0.0 * gy], axis=-1)
        depth = self.shell.surface(p, axis)
        # Tight against the loft but bridge narrow hollows between folds.
        contour = gaussian_filter(maximum_filter(depth, size=(3, 3)), (1.6, 1.0))
        depth = np.maximum(contour, depth + 0.001)
        fade = np.clip(1.0 - np.arange(len(elev))[:, None] / 12.0, 0.0, 1.0) ** 2
        depth += fade * np.maximum(0, x - depth)
        depth += 0.0018 + 0.0016 * (1.0 - 4.0 * (cols - 0.5) ** 2)
        p += axis * depth[:, :, None]
        # Fold the rear run into the load, even when the coat is thin.
        into_pack = np.clip((np.arange(len(elev)) - (len(elev) - 15)) / 12, 0, 1)
        p[:, :, 0] -= (0.162 - depth[-1]) * into_pack[:, None] ** 1.6
        self.trim(p, axis, fabric, np.linspace(1.0, 0.0, len(elev)))
        return p

    def pass_card(self):
        x = self.shell.tab(0.035, 1.124, 1.265)
        ends = [(x + 0.004, 0.008 * s, 1.251) for s in (-1, 1)]
        self.neck_loop(ends, 0.097, 0.017, "loop", 0.81)
        self.block((x + 0.004, 0, 1.25), (0.010, 0.032, 0.016), "anodized", 0.002)
        self.block((x + 0.010, 0, 1.251), (0.003, 0.024, 0.004), "ring", 0.001)
        self.block((x + 0.005, 0, 1.235), (0.007, 0.013, 0.018), "ring")
        self.block((x + 0.004, 0, 1.18), (0.007, 0.067, 0.105), "carbon", 0.003)
        self.patch(x + 0.0085, 0, 1.18, 0.060, 0.093, "badge")
        self.dial(x + 0.008, 0, 1.228, [(0, 0.004), (0.002, 0.004), (0.0025, 0.0001)], "anodized")

    def rangefinder(self):
        x = self.shell.tab(0.07, 1.084, 1.20)
        ends = [(x + 0.018, 0.071 * s, 1.154) for s in (-1, 1)]
        self.neck_loop(ends, 0.107, 0.021, "strap", 0.85)
        for s in (-1, 1):
            self.block((x + 0.016, 0.071 * s, 1.157), (0.012, 0.026, 0.014), "ring")
        self.block((x + 0.021, 0, 1.125), (0.050, 0.152, 0.09), "carbon", 0.007)
        self.block((x + 0.023, 0, 1.157), (0.054, 0.156, 0.022), "ring", 0.003)
        self.block((x + 0.047, 0.055, 1.117), (0.024, 0.034, 0.071), "edge", 0.007)
        self.block((x + 0.029, 0.006, 1.169), (0.045, 0.051, 0.024), "anodized", 0.004)
        self.block((x + 0.021, 0.046, 1.171), (0.026, 0.024, 0.013), "edge", 0.004)
        self.dial(
            x + 0.047,
            -0.007,
            1.122,
            [(0, 0.043), (0.006, 0.044), (0.009, 0.041)],
            "steel",
            sides=32,
        )
        self.dial(
            x + 0.056,
            -0.007,
            1.122,
            [
                (0, 0.041),
                (0.026, 0.041),
                (0.034, 0.043),
                (0.045, 0.044),
                (0.048, 0.041),
                (0.049, 0.037),
                (0.046, 0.032),
                (0.040, 0.032),
            ],
            "edge",
            sides=40,
        )
        for i in range(4):
            self.dial(
                x + 0.062 + i * 0.004,
                -0.007,
                1.122,
                [(0, 0.041), (0.001, 0.0425), (0.002, 0.041)],
                "anodized",
                sides=32,
            )
        self.dial(
            x + 0.090,
            -0.007,
            1.122,
            [(0, 0.043), (0.002, 0.044), (0.003, 0.043)],
            "copper",
            sides=32,
        )
        self.dial(
            x + 0.095,
            -0.007,
            1.122,
            [(0, 0.033), (0.006, 0.032), (0.006, 0.027), (0.002, 0.026)],
            "anodized",
            sides=40,
        )
        self.patch(x + 0.097, -0.007, 1.122, 0.053, 0.053, "lens", GLASS)
        self.dial(
            x + 0.05, -0.059, 1.156, [(0, 0.004), (0.002, 0.004), (0.002, 0.0001)], "red", sides=12
        )

    def apron(self):
        # A broad waxed canvas bib with stitched pockets and riveted straps.
        t, s = np.mgrid[0:1:33j, 0:1:29j]
        z = 1.345 - 0.492 * t
        w = np.interp(t, [0.0, 0.16, 0.48, 0.68, 1.0], [0.098, 0.104, 0.145, 0.144, 0.164])
        y = w * (1.0 - 2.0 * s)
        x = self.shell.chest(y, z)
        x = gaussian_filter(maximum_filter(x, (3, 3)), (1.6, 1.6)) + 0.008
        x = np.maximum(x, 0.145 - 0.038 * ((s - 0.5) * 2.0) ** 2 + 0.008 * np.sin(s * 24.0) * t) * (
            1.0 - t**3
        ) + t**3 * (0.177 - 0.04 * ((s - 0.5) * 2.0) ** 2)
        self.grid(np.stack([x, y, z], axis=2), uv("bib", s, t), STRAP, step=2)
        ends = [(x[1, i] + 0.002, y[1, i], z[1, i]) for i in (-4, 3)]
        self.neck_loop(ends, 0.112, 0.026, "hide", 0.93)
        for i in (3, -4):
            self.dial(
                x[1, i] + 0.004,
                y[1, i],
                z[1, i],
                [(0, 0.006), (0.002, 0.006), (0.003, 0.003), (0.003, 0.0001)],
                "brass",
            )

        # The waist tabs start just inside the canvas bib. Fasten them
        # across the back with a small rectangular brass slide.
        start, end = (np.array([x[19, i] - 0.001, y[19, i], z[19, i]]) for i in (1, -2))
        a = np.arctan2(start[1], start[0])
        b = 2 * np.pi + np.arctan2(end[1], end[0])
        waist = self.belt(
            lambda t: a + (b - a) * t,
            lambda t: start[2] + 0.022 * np.sin(np.pi * t),
            0.028,
            "hide",
            anchors=(start, end),
        )
        px, py, pz = waist[len(waist) // 2, 3]
        self.block((px - 0.001, py, pz), (0.010, 0.056, 0.036), "lining", 0.003)
        for offset in (-0.015, 0.015):
            self.block((px - 0.007, py, pz + offset), (0.006, 0.042, 0.005), "brass", 0.002)
        for offset in (-0.020, 0.0, 0.020):
            self.block((px - 0.007, py + offset, pz), (0.006, 0.005, 0.030), "brass", 0.002)

    def belt(self, angle, height, width, fabric, anchors=None):
        # Trace the horizontal part of the belt on the trunk. Exclude
        # sleeves so a moving forearm never drags a strap away from the hip.
        t, s = np.mgrid[0:1:41j, 0:1:7j]
        turn = np.broadcast_to(angle(t), t.shape)
        z = height(t) + width * (s - 0.5)
        x, y = np.cos(turn), np.sin(turn)
        axis = np.stack([x, y, 0 * z], axis=-1)
        start = np.stack([0 * z, 0 * z, z], axis=-1)
        raw = self.shell.trunk.surface(start, axis)
        floor = 0.099 + 0.027 * x
        base = np.maximum(raw, floor)
        contour = gaussian_filter(maximum_filter(base, (3, 3)), (1.5, 1.1))
        depth = np.maximum(contour, raw + 0.0014) + 0.0024 + 0.0019 * (1 - (2 * s - 1) ** 2)
        p = start + axis * depth[:, :, None]
        if anchors is not None:
            for i, anchor in enumerate(anchors):
                if anchor is None:
                    continue
                # Fold into a shared hardware loop or tuck under the pack.
                end = -1 if i else 0
                delta = anchor - p[end, 3]
                ramp = np.clip(1.0 - (1 - t if i else t) * 6, 0, 1)
                p += delta * (ramp * ramp * (3 - 2 * ramp))[:, :, None]
        self.trim(p, axis, fabric, np.linspace(0, 1, len(p)))
        return p

    def hip_strap(self, start, sign, leather):
        x, y, z = start
        angle = np.arctan2(y, x)
        size = 0.031 if leather else 0.026
        end = np.array([-0.148, sign * (0.161 if leather else 0.130), 1.047])
        to = np.arctan2(end[1], end[0])
        path = self.belt(
            lambda t: angle + (to - angle) * t,
            lambda t: z + (end[2] - z) * t - 0.015 * np.sin(t * np.pi),
            size,
            "hide" if leather else "strap",
            anchors=(start, end),
        )
        # A folded tab and keeper capture the shoulder and waist runs.
        tab = "lining" if leather else "carbon"
        metal = "brass" if leather else "anodized"
        self.block((x + 0.001, y, z + 0.005), (0.013, 0.049, 0.038), tab, 0.003)
        self.block((x + 0.008, y, z + 0.019), (0.006, 0.046, 0.006), metal, 0.002)
        self.block((x + 0.008, y, z - 0.006), (0.006, 0.046, 0.006), metal, 0.002)
        for edge in (-1, 1):
            self.block(
                (x + 0.008, y + 0.022 * edge, z + 0.0065), (0.006, 0.006, 0.028), metal, 0.002
            )
        return path

    def pack(self, utility):
        for s in (-1, 1):
            strap = self.webbing(
                (0.0, 0.122 * s, 1.039),
                0.124 * s,
                0.116 * s,
                0.052 if utility else 0.045,
                "harness",
                0.146,
            )
            if not utility:
                self.hip_strap(strap[0, 3], s, False)
            # Two ladder locks, raised edges and a brushed alloy keeper.
            x, y, z = strap[13, 3]
            self.block((x + 0.006, y, z), (0.011, 0.056, 0.042), "edge", 0.004)
            self.block((x + 0.012, y, z), (0.007, 0.048, 0.009), "ring", 0.001)
            self.block((x + 0.009, y, z - 0.018), (0.009, 0.048, 0.007), "anodized", 0.002)
            x, y, z = strap[8, 3]
            self.block((x + 0.004, y, z), (0.01, 0.044, 0.034), "carbon")
            self.patch(x + 0.010, y, z, 0.038, 0.028, "tab")
            if utility:
                x, y, z = strap[18, 3]
                self.block((x + 0.004, y, z), (0.009, 0.049, 0.016), "reflect", 0.002)
                self.block((x + 0.004, y, z - 0.026), (0.009, 0.049, 0.011), "reflect", 0.002)
                x, y, z = strap[4, 3]
                self.block((x + 0.019, y, z), (0.055, 0.092, 0.119), "teal", 0.008)
                self.block((x + 0.046, y, z + 0.031), (0.016, 0.093, 0.045), "carbon", 0.004)
                self.block((x + 0.055, y, z + 0.023), (0.004, 0.069, 0.007), "reflect")
                self.block((x + 0.050, y, z - 0.007), (0.007, 0.022, 0.034), "anodized")
        if utility:
            # One fitted reflective belt under both survey pouches. The
            # tape shares its sample positions to follow the same folds.
            waist = self.belt(
                lambda t: 2 * np.pi * t,
                lambda t: 1.054 + 0.003 * np.sin(t * 4 * np.pi),
                0.080,
                "harness",
            )
            strip = waist[:, 4:6].copy()
            strip[:, :, :2] *= 1.016
            s, t = np.meshgrid(np.arange(2), np.arange(len(strip)))
            self.grid(strip, uv("reflect", s, t), STRAP)
            x, y, z = waist[0, 3]
            self.block((x + 0.004, y, z), (0.017, 0.085, 0.062), "edge", 0.006)
            self.block((x + 0.013, y, z), (0.008, 0.062, 0.041), "anodized", 0.005)
            self.block((x + 0.018, y, z), (0.004, 0.044, 0.012), "steel", 0.002)

    def sling(self):
        strap = self.webbing((0.0, -0.128, 0.993), 0.129, 0.097, 0.039, "hide", 0.15)
        x, y, z = strap[11, 3]
        self.block((x + 0.004, y, z), (0.013, 0.053, 0.036), "lining", 0.004)
        self.block((x + 0.010, y, z + 0.006), (0.004, 0.048, 0.008), "brass")
        self.block((x + 0.010, y, z - 0.007), (0.004, 0.048, 0.008), "brass")
        self.hip_strap(strap[0, 3], -1, True)

    def finish(self, which):
        {
            PASS: self.pass_card,
            CAMERA: self.rangefinder,
            APRON: self.apron,
            PACK: lambda: self.pack(False),
            SLING: self.sling,
            VEST: lambda: self.pack(True),
        }[which]()
        point = np.vstack(self.point)
        n = np.vstack(self.facing)
        assert np.min(np.linalg.norm(n, axis=1)) > 0.98
        w = np.zeros((len(point), 12))
        w[:, 1] = np.clip((point[:, 2] - 0.98) * 8.0, 0.0, 1.0)
        w[:, 0] = 1.0 - w[:, 1]
        if which == APRON:
            # Fold the bottom of the apron over the lap when seated.
            move = np.clip((1.002 - point[:, 2]) * 7.0, 0.0, 1.0)
            left = np.clip(0.5 - point[:, 1] * 5.0, 0.0, 1.0)
            w[:, 2] = move * left
            w[:, 7] = move * (1.0 - left)
            w[:, :2] *= 1.0 - move[:, None]
        return (
            point,
            n,
            np.vstack(self.tex),
            np.hstack(self.kind),
            w,
            np.vstack(self.near),
            np.vstack(self.far),
        )


def prosthesis(slim, style):
    # Ceramic shells on a dark flexible liner. The wrist collar and two
    # split covers surround the same articulated hand used for bare skin.
    arm = Gear(None)

    def tube(color, profile, start=0.0, end=2.0 * np.pi):
        t, theta = np.meshgrid(
            np.linspace(0.0, 1.0, len(profile)), np.linspace(start, end, 33), indexing="ij"
        )
        z, r = np.array(profile).T[:, :, None]
        centre = -(0.219 if slim else 0.235) + (0.003 if slim else 0.010) * (z - 0.88) / 0.18
        x = 0.006 + r * np.cos(theta)
        y = centre + r * 0.915 * np.sin(theta)
        p = np.stack([x, y, 0.0 * theta + z], axis=-1)
        n = normals(p.reshape(-1, 3), Gear.triangles(p)).reshape(p.shape)
        if end - start > 6.28:
            n[:, 0] = n[:, -1] = normalized(n[:, 0] + n[:, -1])
        arm.grid(p, uv(color, theta, t), HARDWARE, n)

    tube(
        "edge",
        [(0.858, 0.025), (0.873, 0.037), (0.909, 0.038), (0.937, 0.045), (1.037, 0.053), (1.088, 0.046)],
    )
    tube("steel", [(0.865, 0.036), (0.869, 0.038), (0.876, 0.038), (0.878, 0.037)])
    tube("anodized", [(0.885, 0.038), (0.897, 0.041), (0.908, 0.041), (0.912, 0.039)])
    tube("signal", [(0.899, 0.0413), (0.902, 0.0413)])
    for i in range(3):
        lo = i * np.pi * 2.0 / 3.0
        tube(
            "reflect" if i != 1 else "steel",
            [
                (0.908, 0.039),
                (0.912, 0.042),
                (0.929, 0.0465),
                (1.007, 0.0548),
                (1.026, 0.054),
                (1.030, 0.052),
            ],
            lo + 0.045,
            lo + np.pi * 2.0 / 3.0 - 0.045,
        )
    tube("anodized", [(1.012, 0.055), (1.015, 0.056), (1.019, 0.056), (1.021, 0.055)])
    tube("copper", [(0.929, 0.0469), (0.936, 0.0477)])
    # Sleeve lock spans both the slim shirt and the loose canvas jacket.
    rim = (0.056, 0.074, 0.058, 0.062)[style] - (0.005 if slim else 0.0)
    tube(
        "carbon",
        [
            (1.024, 0.051),
            (1.026, rim),
            (1.031, rim + 0.003),
            (1.054, rim + 0.003),
            (1.059, rim),
            (1.060, 0.043),
        ],
    )
    tube("anodized", [(1.031, rim + 0.0034), (1.035, rim + 0.0034)])
    tube("ring", [(1.048, rim + 0.0034), (1.050, rim + 0.0034)])
    y = -0.223 if slim else -0.239
    arm.block((0.055, y, 0.977), (0.011, 0.034, 0.049), "edge", 0.004)
    arm.block((0.062, y, 0.987), (0.003, 0.021, 0.006), "signal", 0.001)
    for j in range(3):
        arm.block((0.061, y, 0.961 + 0.006 * j), (0.003, 0.016, 0.002), "ring", 0.001)
    return (
        np.vstack(arm.point),
        np.vstack(arm.facing),
        np.vstack(arm.tex),
        np.vstack(arm.near),
        np.vstack(arm.far),
    )
