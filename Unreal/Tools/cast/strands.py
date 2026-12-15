"""Additional tapered locks in head space. Control points are in millimetres.

A haircut has a shared index and UV stream. Individual lengths, parting and
curls are varied per person. Keep the large clumps in the street LOD, drop
the single flyaways and use every other point of the cubic for long shots.
"""

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter1d

ORIGIN = (16, 3948)
TILE = 128
STEPS = 12
COUNT = 16


def fibres(atlas):
    """Cover the last strip below the face islands with 16 locks of hair."""
    rng = np.random.default_rng(203508)
    t = np.linspace(0.0, 1.0, TILE)[:, None]
    x = np.linspace(-1.0, 1.0, TILE)[None, :]
    for k in range(COUNT):
        dense = k < 8
        n = rng.integers(70, 118) if dense else rng.integers(13, 39)
        coverage = np.zeros((TILE, TILE))
        tone = coverage + 122
        gap = rng.uniform(-0.18, 0.18)
        for i in range(n):
            root = rng.uniform(-0.82, 0.82)
            length = rng.uniform(0.72, 1.04) - abs(root) * rng.uniform(0.0, 0.35)
            if i % 5 == 0:
                length = rng.uniform(0.92, 1.08)
            rise = np.sin(t * np.pi)
            fan = root * (1 - 0.24 * t) + gap * (t - 0.5)
            fan += rise * (rng.uniform(-0.09, 0.09) + 0.08 * np.cos(10 * root + 2 * t))
            radius = rng.uniform(0.017, 0.052) * (1.0 - 0.43 * t)
            line = np.exp(-(((x - fan) / radius) ** 2))
            line *= np.clip((length - t) * 15, 0, 1)
            coverage += line * (1.9 if dense else 1.47)
            light = rng.uniform(92, 204) * (1.0 + 0.09 * rise)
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
        self.scale = 1000.0 * points.max(0)[2] / [169, 164, 158, 154, 174, 158, 162, 162][cut]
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
        half = width * (0.46 + 0.12 * np.sin(t * np.pi) - 0.40 * t**3)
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
        uv = np.stack([u, v / STEPS], axis=-1).reshape(-1, 2) * (TILE - 1) + ORIGIN + 0.5
        uv[:, 0] += offset.ravel()

        def faces(grid):
            a, b = grid[:, :-1, 0], grid[:, :-1, 1]
            c, d = grid[:, 1:, 0], grid[:, 1:, 1]
            return np.stack([a, b, d, d, c, a], axis=-1).reshape(-1, 3)

        return verts, uv, faces(i), faces(i[self.coarse, ::2])

    def bangs(self, seed):
        # A soft, off-centre Korean see-through fringe. Layers diverge around
        # the part and reconnect slightly at their ends. The inner rows cast
        # a broken shadow instead of a continuous horizontal bar.
        r = self.rng.uniform
        shift = {16: -16, 21: 10, 28: -5, 35: 8, 47: -12}[seed]
        short = {16: -1, 21: 6, 28: 3, 35: 1, 47: 0}[seed]
        for layer, count in enumerate((22, 24, 64)):
            for j in range(count):
                y = (2 * (j + r(0.0, 0.8)) / (count - 1) - 1.0) * 60
                side = np.tanh((y - shift) / 10.0)
                part = np.exp(-(((y - shift) / 9.0) ** 2))
                tip = y + side * (part * 5.8 + r(-1.4, 2.8))
                low = (
                    52
                    + short
                    + 8.0 * part
                    - 20.0 * (abs(y) / 60) ** 5
                    + 2.6 * np.cos(y * 0.32)
                    + r(-1, 4)
                )
                if layer == 0:
                    low += 5
                elif layer == 2:
                    low += r(-5, 3)
                spring = (y - shift) * 0.32 + shift

                def wrap(h):
                    return h * h / 185.0

                start = (r(48, 67), spring, r(123, 138))
                curl = -side * r(2, 8) + 5.5 * np.cos(y * 0.082)
                p = (109 - wrap(y * 0.6), 0.74 * y + shift * 0.26 + curl, 121)
                q = (115 - wrap(tip), tip + curl, low + r(10, 21))
                end = (r(97, 102) - wrap(tip), tip, low)
                width = (r(14, 21), r(6, 13), r(1.1, 3.6))[layer]
                self.add([start, p, q, end], width, layer == 2, r(-0.2, 4) + layer, twist=r(-0.49, 0.49))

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
        # The short crop and two asymmetric bobs each sweep over a different
        # temple. Fit tips to the silhouette of each underlying groom.
        for layer, count in enumerate((24, 39)):
            for j in range(count):
                a = (j + r(-0.5, 0.5)) / (count - 1)
                if self.cut == 1:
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
                else:
                    bob = self.cut == 4
                    y = 34 - 132 * a
                    z = (92 if bob else 101) - a * (72 if bob else 69)
                    x = (121 if bob else 110) - 0.0046 * (y + 18) ** 2
                    root = (59, 46 + r(-7, 11), 110 + r(0, 13))
                    p = (113, 29 + r(-4, 13), 121 + 14 * a)
                    q = (x + 18 + 28 * a, y + 23, z - 3 + r(0, 14))
                    path = [root, p, q, (x - 3.0, y, z + r(-4, 4))]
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
            for j in range(16 if self.cut == 6 else 57):
                thin = j >= 23 or self.cut == 6
                a = (j % 23 + r(-0.3, 0.4)) / 23
                x = 82 - 154 * a
                k = np.sqrt(1.0 - (x / 111) ** 2)
                if self.cut == 5:
                    low = -140 + a * 73 + r(-10, 8)
                    end = (x + 14 + r(-6, 5), side * (k * 95 - 13), low)
                    c = (x - 1, side * (k * 111 + r(-2, 7)), low + 51)
                    b = (x + 4, side * k * 122, 95)
                    root = (x * 0.54, side * 56, 111)
                elif self.cut == 7:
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
                    r(1.45, 3.9) if thin else r(8, 17),
                    thin,
                    r(-1, 5.2),
                    twist=r(-0.66, 0.66),
                )

    def hairline(self, points):
        # Fine baby hairs leave an irregular transition at the temples and
        # parting. Follow the closest edge of this person's own hairline.
        r = self.rng.uniform
        x, y, z = (points * 1000.0 / self.scale).T
        for yp in np.linspace(-40, 40, 51):
            use = (x > 42) & (z > 82)
            idx = np.argmin(np.where(use, z + 3.1 * abs(y - yp), 1.0e4))
            q = np.array([x[idx], y[idx], z[idx]])
            sign = np.sign(yp + 8)
            root = q + [-9, sign * r(1, 7), r(6, 12)]
            mid = q + [3, sign * r(1, 6), r(0, 9)]
            down = q + [1, sign * r(-4, 4), -r(2, 6)]
            tip = q + [-1, sign * r(-5, 4), -r(2, 4)]
            self.add([root, mid, down, tip], r(1.23, 2.1), True, r(-0.6, 1.1))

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
        q = np.stack([np.cos(phi) * np.cos(theta), np.cos(phi) * np.sin(theta), np.sin(phi)], axis=-1)
        distance, index = tree.query(q, k=6)
        weights = np.exp(-np.minimum(40.0, 16.0 * distance))
        depth = (length[index] * weights).sum(2) / weights.sum(2)
        depth = gaussian_filter1d(depth, 0.59, axis=1)
        depth += np.array([-4, 5, 5, -3])
        curves = center + q * depth[..., None]
        for i, path in enumerate(curves):
            self.add(path, r(1.3, 3.0), True, r(-0.9, 4.2), twist=r(-1, 1))


def groom_cards(points, cut, seed):
    comb = Comb(cut, seed, points)
    if cut == 5:
        comb.bangs(seed)
    elif cut in (1, 2, 4):
        comb.sweep()
    if cut in (5, 6, 7):
        comb.sides()
    if cut in (0, 6):
        comb.hairline(points)
    comb.halo(points)
    return comb.mesh()


def eyebrows(index):
    """Comb two independent brows, changing the growth direction at the arch."""
    from PIL import ImageDraw
    from scipy.ndimage import gaussian_filter

    rng = np.random.default_rng(804 + 7 * index)
    rand = rng.uniform
    width = 1504
    # Height of arch, length of tail, maximum width, direction and density.
    arch, drop, thick, turn, dense = [
        (0.038, 0.046, 0.055, 0.62, 570),
        (0.027, 0.046, 0.088, 0.51, 842),
        (0.020, 0.026, 0.058, 0.48, 628),
        (0.052, 0.046, 0.073, 0.66, 731),
    ][index]
    canvas = Image.new("L", (width, width))
    draw = ImageDraw.Draw(canvas)
    for side, y in enumerate([0.36, 0.66]):
        peak = turn + rand(-0.025, 0.025)

        def stroke(t, offset, peak=peak, side=side, y=y):
            # Cubic bends soften the tail and leave the inner brow wispy.
            x = 0.061 + 0.88 * t
            ht = arch * np.sin(np.pi * (t * 0.50 / peak) ** 0.935)
            ht -= drop * max(0.0, (t - peak) / (1.0 - peak)) ** 1.7
            ht *= 0.87 if side == 1 else 1.0
            taper = (1.0 - np.clip(t, 0, 1) ** 1.65) ** 0.75
            return (x if not side else 1.0 - x) * width, (y - ht + offset * thick * taper) * width

        for _ in range(dense):
            at = rand(0.0, 0.935)
            strand = rand(0.041, 0.186) * min(1.0, (1.0 - at) * 5.0)
            row = np.clip(0.21 * rng.normal(), -0.55, 0.55)
            slope = rand(-0.22, 0.03) - 0.37 * np.exp(-8.0 * at) - 0.37 * row
            shade = int(rand(89, 226))
            prev = stroke(at, row)
            for j in range(1, 7):
                t = j / 6.0
                pos = stroke(min(1.0, at + t * strand), row + t * slope - 0.105 * np.sin(t * np.pi))
                draw.line([prev, pos], shade, width=3 if j < 4 else (2 if j < 6 else 1))
                prev = pos
    alpha = np.asarray(canvas, float)
    density = gaussian_filter(alpha, 5.0)
    coverage = np.minimum(250.0, 0.84 * alpha + 0.61 * density)
    alpha = Image.fromarray(coverage.astype("u1"))
    value = Image.fromarray((74.0 + density * 0.41).astype("u1"))
    return Image.merge("RGBA", (value, value, value, alpha))
