"""Additional tapered locks in head space. Control points are in millimetres.

A haircut has a shared index and UV stream. Individual lengths, parting and
curls are varied per person. Keep the large clumps in the street LOD, drop
the single flyaways and use every other point of the cubic for long shots.
"""

import numpy as np
import partings
import root_hairs
import shape_hair
from PIL import Image
from scipy.ndimage import gaussian_filter1d

ORIGIN = (16, 3948)
TILE = 128
STEPS = 12
COUNT = 16


def fibres(atlas):
    """Cover the last strip below the face islands with 16 locks of hair."""
    root_hairs.fibres(atlas)
    rng = np.random.default_rng(203508)
    t = np.linspace(0.0, 1.0, TILE)[:, None]
    x = np.linspace(-1.0, 1.0, TILE)[None, :]
    for k in range(COUNT):
        dense = k < 8
        n = rng.integers(45, 79) if dense else rng.integers(9, 25)
        coverage = np.zeros((TILE, TILE))
        tone = coverage + 122
        gap = rng.uniform(-0.18, 0.18)
        for i in range(n):
            root = rng.uniform(-0.82, 0.82)
            length = rng.uniform(0.73, 1.05) - abs(root) * rng.uniform(0.0, 0.28)
            if i % 5 == 0:
                length = rng.uniform(0.92, 1.08)
            rise = np.sin(t * np.pi)
            fan = root * (1 - 0.09 * t) + gap * (t - 0.5)
            fan += rise * (rng.uniform(-0.09, 0.09) + 0.08 * np.cos(10 * root + 2 * t))
            radius = rng.uniform(0.017, 0.043) * (1.0 - 0.37 * t)
            line = np.exp(-(((x - fan) / radius) ** 2))
            line *= np.clip((length - t) * 13, 0, 1)
            line *= np.clip((t - rng.uniform(0.0, 0.19)) * 15, 0, 1)
            coverage += line * (1.9 if dense else 1.47)
            light = rng.uniform(79, 194) * (1.0 + 0.07 * rise)
            tone = tone * (1.0 - line) + light * line
        alpha = np.clip(coverage, 0, 1) * np.clip(np.minimum(t, 1 - t) * 21, 0, 1)
        alpha *= np.clip((0.966 - abs(x)) * 18.0, 0.0, 1.0)
        tile = np.dstack([tone, tone, tone, 255.0 * alpha]).clip(0, 255).astype("u1")
        atlas.paste(Image.fromarray(tile), (ORIGIN[0] + TILE * k, ORIGIN[1]))


class Comb:
    def __init__(self, cut, seed, points):
        self.cut = cut
        self.rng = np.random.default_rng(1771 * cut + seed)
        self.locks = []
        self.coarse = []
        self.swatches = []
        self.scale = (
            1000.0 * points.max(0)[2] / [169, 164, 158, 154, 174, 158, 162, 162][cut]
        )
        self.scale = np.array([1.0, 1.0, self.scale])

    def add(self, path, width, fine=False, lift=1.0, normal=None, twist=0.0):
        # Evaluate the cubic and then lay a narrow, twisted ribbon on its
        # tangent. Taper without sharing vertices at the tip, so the tangent
        # frame is still well defined even at the quantized endpoint.
        a, b, c, d = np.asarray(path, float)
        t = np.linspace(0, 1, STEPS + 1)[:, None]
        u = 1 - t
        line = u**3 * a + 3 * t * u**2 * b + 3 * t**2 * u * c + t**3 * d
        outward = line - (-6, 0, 38)
        outward[:, 2] = outward[:, 2].clip(-18) * 0.83
        if normal is not None:
            outward[:] = normal
        outward /= np.linalg.norm(outward, axis=1)[:, None].clip(1e-6)
        line += lift * np.sin(t * np.pi) * outward
        direction = np.gradient(line, axis=0)
        direction /= np.linalg.norm(direction, axis=1)[:, None].clip(1e-6)
        cross = np.cross(direction, outward)
        cross /= np.linalg.norm(cross, axis=1)[:, None].clip(1e-6)
        turn = (2 * t - 1) * twist
        cross = np.cos(turn) * cross + np.sin(turn) * np.cross(direction, cross)
        half = width * (0.42 + 0.14 * np.sin(t * np.pi) - 0.21 * t**3)
        if not fine:
            half *= 0.48 + 0.52 * np.clip(t * 4, 0, 1)
        ribbon = np.stack([line + cross * half, line - cross * half], axis=1)
        self.locks.append(ribbon * self.scale * 0.001)
        idx = len(self.locks) - 1
        self.swatches.append((8 if fine else 0) + (idx * 5 + idx // 19) % 8)
        if not fine:
            self.coarse.append(idx)

    def mesh(self):
        n = len(self.locks)
        verts = np.array(self.locks).reshape(-1, 3)
        i = np.arange(len(verts)).reshape(n, STEPS + 1, 2)
        k, v, u = np.indices(i.shape)
        offset = np.asarray(self.swatches)[k] * TILE
        uv = (
            np.stack([u, v / STEPS], axis=-1).reshape(-1, 2) * (TILE - 1) + ORIGIN + 0.5
        )
        uv[:, 0] += offset.ravel()
        root = np.asarray(self.swatches)[k] >= COUNT
        tile = np.asarray(self.swatches)[k][root] - COUNT
        local = np.stack([u[root], v[root] / STEPS], axis=-1)
        patch = local * (root_hairs.TILE - 1) + root_hairs.ORIGIN_UV + 0.5
        patch[:, 0] += tile * root_hairs.TILE[0]
        uv[root.ravel()] = patch

        def faces(grid):
            a, b = grid[:, :-1, 0], grid[:, :-1, 1]
            c, d = grid[:, 1:, 0], grid[:, 1:, 1]
            return np.stack([a, b, d, d, c, a], axis=-1).reshape(-1, 3)

        # Retain every bend of the few long guides left in the street LOD.
        # Skipping a bend would cut a chord through the hood below it.
        spacing = 1 if self.cut == 7 else 2
        return verts, uv, faces(i), faces(i[self.coarse, ::spacing])

    def bangs(self, seed):
        # A soft, off-centre Korean see-through fringe. Layers diverge around
        # the part and reconnect slightly at their ends. The inner rows cast
        # a broken shadow instead of a continuous horizontal bar.
        r = self.rng.uniform
        # Part, exposed brow, spread, sweep and tilt. The upper guide
        # continues over the crown so each lock has a buried root even
        # at grazing angles. The outer passes separate into finer ends.
        shift, short, gap, drift, tilt = {
            16: (-19.0, 4.0, 16.0, 10.0, 0.106),
            21: (16.0, 10.0, 8.0, -7.0, -0.077),
            28: (-4.0, 3.0, 13.0, 1.0, 0.011),
            35: (11.0, 1.0, 6.0, -7.0, -0.067),
            47: (-10.0, -2.0, 8.0, 9.0, -0.054),
            56: (23.0, 6.0, 16.5, -13.0, -0.121),
            63: (-22.0, 2.0, 10.0, 12.0, 0.115),
            72: (3.0, 8.5, 17.0, -2.0, -0.036),
            75: (-15.0, 12.0, 13.0, 9.0, 0.043),
            86: (19.0, 2.5, 18.0, -8.0, -0.09),
        }[seed]
        for layer, count in enumerate((21, 38, 108)):
            for j in range(count):
                y = ((j + r(0.07, 0.92)) / count - 0.5) * 136.0
                side = np.tanh((y - shift) / 7.0)
                part = np.exp(-(((y - shift) / (gap + 5.0)) ** 2))
                tip = y + side * part * gap + drift * 0.58 + r(-2.1, 2.1)
                if layer == 2:
                    tip -= 0.54 * side * part * gap
                low = (
                    53.0
                    + short
                    + 10.1 * part
                    + tilt * tip
                    - 26.0 * (abs(y) / 67.0) ** 5
                    + 1.8 * np.sin(0.16 * y)
                    + 1.1 * np.cos(0.40 * y + 2.1)
                    + r(-0.8, 2.0)
                )
                if layer == 0:
                    low += 6.0
                elif layer == 2:
                    low += r(-10.0, 2.0)
                rise = (y - shift) * 0.41 + shift
                if layer == 2:
                    rise += r(-7.0, 5.0)
                curl = -side * r(2.1, 6.6) + 4.1 * np.cos(y * 0.1) - drift * 0.82
                # Narrow the outer arc towards the temples. The largest
                # section is above the brow, just outside the solid mass.
                lift = r(-1.0, 1.6) + 0.59 * layer
                start = (r(6.0, 21.0), rise * 0.64, r(144.0, 154.0) - 0.002 * rise**2)
                p = (
                    104.0 - (y * 0.62) ** 2 / 145.0,
                    rise + curl,
                    168.0 - 0.0039 * y**2 + r(-3.0, 3.0),
                )
                q = (
                    132.0 - tip**2 / 145.0,
                    tip + curl,
                    94.0 + short * 0.76 - 0.0016 * y * y + r(-3.0, 4.0),
                )
                end = (r(98.0, 102.0) - tip**2 / 200.0, tip, low)
                width = (r(13.0, 19.0), r(6.3, 11.1), r(1.2, 3.6))[layer]
                self.add([start, p, q, end], width, layer == 2, lift, twist=r(-0.30, 0.30))

        # Connect the brow line to the cheek-length side panels.
        for side in (-1, 1):
            for i in range(28):
                a = i / 27
                self.add(
                    [
                        (64, side * 35, 111),
                        (99, side * (55 + a * 12), 92),
                        (76, side * (58 + a * 23), 43),
                        (77 + r(-6, 4), side * (63 + a * 14), r(-18, 28)),
                    ],
                    r(6.1, 11.0) if i % 4 == 0 else r(1.6, 4.3),
                    i % 4 != 0,
                    r(-3, 4.1),
                )

    def sweep(self):
        r = self.rng.uniform
        # Short crop tips sit just in front of the raised fringe.
        for layer, count in enumerate((24, 39)):
            for j in range(count):
                a = (j + r(-0.5, 0.5)) / (count - 1)
                y = -78 + 157 * a
                z = 65 + 5 * np.cos(a * 12) - 8 * abs(2 * a - 1)
                x = 103 - y**2 / 129.0
                curl = 13 + 3 * np.cos(a * 9.1) + r(-2, 2)
                path = [
                    (57, y * 0.53 - 12, 124),
                    (119 - y * y / 165, y * 0.67 - 14, 121),
                    (124 - y * y / 156, y - curl, z + 14),
                    (x, y, z + r(-8, 5)),
                ]
                self.add(
                    path,
                    r(1.5, 4.6) if layer else r(10, 19),
                    bool(layer),
                    r(0.3, 5.4),
                    twist=r(-0.72, 0.7),
                )

    def sides(self):
        r = self.rng.uniform
        for side in (-1, 1):
            for j in range({5: 114, 6: 16, 7: 72}[self.cut]):
                guides = 46 if self.cut == 5 else 23
                thin = j >= guides or self.cut == 6
                a = (j % guides + r(-0.30, 0.40)) / guides
                if self.cut == 5:
                    x = 79.0 - 162.0 * a
                    k = np.sqrt(1.0 - (x / 116.0) ** 2)
                    low = -146.0 + a * 76.0 - 15.0 * np.sin(a * np.pi) + r(-12.0, 7.0)
                    end = (
                        x + 16 + r(-7.0, 6.0),
                        side * (k * 109.0 - 15.0 + r(-3.0, 4.0)),
                        low,
                    )
                    c = (x - 4.0, side * (k * 132.0 + r(-4.0, 7.0)), low + 54.0)
                    b = (x + 10.0, side * k * 130.0, 153.0)
                    root = (x * 0.49, side * r(6.0, 19.0), 150.0 + r(-6.0, 4.0))
                elif self.cut == 7:
                    x = 82 - 154 * a
                    k = np.sqrt(1.0 - (x / 111) ** 2)
                    low = r(-198, -76) - 95 * a
                    end = (x - 30 + r(-17, 10), side * k * r(90, 128), low)
                    c = (x + r(-4, 12), side * k * 105, low + 101)
                    b = (x + 6, side * k * 123, 103)
                    root = (x * 0.42, side * 39, 129)
                else:
                    # Wisps in front of the ear on tied hair.
                    low = r(-9, 31) + 21 * a
                    x = 42 - a * 28
                    end = (x - 2, side * (69 + 17 * a + r(-2, 3)), low)
                    c = (x - 7, side * (78 + 14 * a), low + 11)
                    b = (x + 10, side * (68 + 27 * a), 81)
                    root = (x * 0.74, side * 55, 93)
                self.add(
                    [root, b, c, end],
                    r(1.45, 3.9) if thin else r(6.0, 13.0),
                    thin,
                    r(-1, 5.2),
                    twist=r(-0.66, 0.66),
                )

    def halo(self, points):
        # Lift loose arcs off the actual crown instead of scattering a noise
        # shell. Neighbouring strands share the dominant direction of the cut.
        r = self.rng.uniform
        center = np.array([-8.0, 0.0, 36.0])
        offset = 1000.0 * points / self.scale - center
        length = np.linalg.norm(offset, axis=1)
        angle = offset / length[:, None].clip(1e-6)
        from scipy.spatial import cKDTree

        tree = cKDTree(angle)
        az = r(-np.pi, np.pi, 98)[:, None]
        el = r(0.96 if self.cut in (6, 7) else 0.74, 1.44, 98)[:, None]
        u = np.linspace(0, 1, 4)
        if self.cut in (3, 6, 0):
            theta = az + u * 0.1
            phi = el + 0.54 * u * np.cos(az)
        else:
            theta = az - r(0.01, 0.37, (len(az), 1)) * u
            phi = el - r(0.09, 0.51, (len(az), 1)) * u
        q = np.stack(
            [np.cos(phi) * np.cos(theta), np.cos(phi) * np.sin(theta), np.sin(phi)],
            axis=-1,
        )
        distance, index = tree.query(q, k=6)
        weights = np.exp(-np.minimum(40.0, 16.0 * distance))
        depth = (length[index] * weights).sum(2) / weights.sum(2)
        depth = gaussian_filter1d(depth, 0.59, axis=1)
        depth += np.array([-4, 5, 5, -3])
        curves = center + q * depth[..., None]
        for i, path in enumerate(curves):
            self.add(path, r(1.3, 3.0), True, r(-0.9, 4.2), twist=r(-1, 1))


def groom_cards(hair, cut, seed, head, alpha):
    points = hair[0]
    comb = Comb(cut, seed, points)
    if cut == 5:
        comb.bangs(seed)
    elif cut == 1:
        comb.sweep()
    if cut in (5, 6, 7):
        comb.sides()
    comb.halo(points)
    root_hairs.hairline(comb, head, hair, alpha)
    partings.finish(comb, head, hair, alpha, seed)
    # Append these roots last. Their new random samples and control points
    # must leave the existing parting, fringe and long locks undisturbed.
    if cut in (1, 2, 4):
        root_hairs.hairline(comb, head, hair, alpha, far_temple=True)
    mesh = comb.mesh()
    shape_hair.finish(points, mesh[0], cut, seed)
    return mesh


BROW_GUIDES = [
    (0.038, 0.046, 0.055, 0.62, 570),
    (0.027, 0.046, 0.088, 0.51, 842),
    (0.020, 0.026, 0.058, 0.48, 628),
    (0.052, 0.046, 0.073, 0.66, 731),
]


def brow_line(t, side, guide):
    """Depth and width across one brow strip, in fractions of its atlas tile."""
    arch, drop, thick, peak, _ = guide
    # Long, almost horizontal medial section and a short turn onto the temple.
    # A rounded end leaves room for wispy terminals beyond the denser undercoat.
    u = np.clip(t, 0.0, 1.085)
    a = np.minimum(u / peak, 1.0)
    b = np.maximum((u - peak) / (1.0 - peak), 0.0)
    rise = arch * (1.0 - (1.0 - a) ** 1.45)
    rise -= (drop + arch * 0.30) * b**1.56
    rise *= 0.88 if side > 0 else 1.00
    width = np.clip(1.0 - (u * 0.976) ** 1.59, 0.04, 1.0) ** 0.59
    return -rise, thick * width


def eyebrows(index):
    """Comb two independent brows, changing the growth direction at the arch."""
    from PIL import ImageDraw
    from scipy.ndimage import gaussian_filter

    rng = np.random.default_rng(804 + 7 * index)
    rand = rng.uniform
    width = 1504
    # Height of arch, length of tail, maximum width, direction and density.
    arch, drop, thick, turn, dense = BROW_GUIDES[index]
    canvas = Image.new("L", (width, width))
    draw = ImageDraw.Draw(canvas)
    for side, y in enumerate([0.36, 0.66]):
        sign = -1 if not side else 1
        guide = (arch, drop, thick, turn + rand(-0.016, 0.016), dense)
        for _ in range(dense):
            at = rand(-0.046, 0.942)
            # The innermost roots grow nearly upright. At the bridge the two
            # rows converge and overlap, then spread into individual tips.
            bush = np.exp(-max(0.0, at) * 9.5)
            row = np.clip(0.286 * rng.normal(), -0.63, 0.62)
            if at < 0.02 and rand(0.0, 1.0) < 0.74:
                continue
            strand = rand(0.036, 0.161) * (1.0 - 0.64 * bush)
            slope = rand(-0.13, 0.148) - 0.66 * bush - 0.75 * row
            f = np.linspace(0.0, 1.0, 7)
            t = at + f * strand
            centre, depth = brow_line(t, sign, guide)
            curve = (row + f * slope - 0.074 * np.sin(f * np.pi)) * depth
            x = 0.061 + 0.88 * t
            path = width * np.column_stack([x if not side else 1.0 - x, y + centre + curve])
            shade = int(
                rand(89, 217)
                * np.interp(at, [-0.05, 0.09, 0.35, 0.82, 0.96], [0.46, 0.85, 1.0, 0.79, 0.54])
            )
            for j in range(1, len(path)):
                draw.line([tuple(path[j - 1]), tuple(path[j])], shade, width=3 if j < 4 else (2 if j < 6 else 1))
    alpha = np.asarray(canvas, float)
    density = gaussian_filter(alpha, 6.4)
    coverage = np.minimum(252.0, 0.89 * alpha + 0.31 * density)
    alpha = Image.fromarray(coverage.astype("u1"))
    value = Image.fromarray((74.0 + density * 0.41).astype("u1"))
    return Image.merge("RGBA", (value, value, value, alpha))
