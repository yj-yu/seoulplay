"""Rooted brush strokes on a measured scalp. Distances in millimetres.

The frame uses an ear-to-ear angle and a second angle that starts at
the forehead, passes through the crown and ends at the nape. There is no
polar singularity at the part. Each cut shares indices between its actors.
"""

import numpy as np
from root_hairs import ORIGIN, trace
from scipy.interpolate import CubicSpline
from scipy.ndimage import (
    gaussian_filter,
    gaussian_filter1d,
    map_coordinates,
    maximum_filter,
)


def directions(a, e):
    a, e = np.deg2rad(a), np.deg2rad(e)
    return np.stack([np.cos(a) * np.cos(e), np.sin(a), np.cos(a) * np.sin(e)], axis=-1)


def unit(x):
    return x / np.linalg.norm(x, axis=-1, keepdims=True).clip(1.0e-9)


class Parting:
    def __init__(self, comb, head, hair, alpha, seed):
        from materials import SKIN
        from strands import STEPS

        self.comb = comb
        self.number = seed
        self.cut = comb.cut
        self.rng = np.random.default_rng(6851 + 72 * seed)
        self.rand = self.rng.uniform
        # Trace the real hair silhouette and the skin beneath it. Ignore
        # clear texels on the broad supporting mesh. Fill the holes between
        # adjacent strips and remove isolated discontinuities at UV seams.
        a, e = np.meshgrid(np.arange(-90, 91), np.arange(-38, 221))
        d = directions(a, e)
        pts, tri, meta = head
        root = trace(pts * 1000, tri[meta["kind"][tri[:, 0]] == SKIN], ORIGIN, d)
        pts, tri, meta = hair
        shell = 194 - trace(
            pts * 1000, tri, ORIGIN + d * 194, -d, meta["st"] / 65535, alpha
        )
        base = np.where(root < 160, root, 87.0)
        self.skin = gaussian_filter(base, 1)
        crest = np.maximum(base + 1.0, shell.clip(60, 151))
        self.cap = gaussian_filter(maximum_filter(crest, 3), 2.3)
        self.t = np.linspace(0.0, 1.0, STEPS + 1)[None, :]
        self.bundle = np.sin(self.t * np.pi)

    def cast(self, a, e, h, width, light, bias=0.0):
        # Sweep flat ribbons over the traced envelope. Changing the local
        # torsion catches the rim light and separates adjacent clumps.
        norm = directions(a, e)
        at = np.stack([e + 38, a + 90])
        depth = map_coordinates(self.cap, at, mode="nearest", order=1)
        scalp = map_coordinates(self.skin, at, mode="nearest", order=1)
        depth = depth + h + bias
        # Roots are always inside the corresponding mass. A few long,
        # finer filaments lift away while the rest fall back among the locks.
        depth = np.maximum(depth, scalp + 0.7)
        depth[:, 0] = np.minimum(
            depth[:, 0], map_coordinates(self.cap, at[:, :, 0], order=1) - 4.0
        )
        if self.number in (26, 33):
            # Retain the original clearance for the two helmet liners.
            depth = np.minimum(
                depth,
                np.maximum(
                    scalp, map_coordinates(self.cap, at, mode="nearest", order=1) - 5
                ),
            )
        center = ORIGIN + norm * depth[..., None]
        self.ribbons(center, norm, width, light)

    def ribbons(self, center, norm, width, light, twist=1.0):
        n = len(center)
        t = self.t
        r = lambda x, y: self.rand(x, y, (n, 1))
        direction = unit(np.gradient(center, axis=1))
        lateral = unit(np.cross(direction, norm))
        angle = twist * ((2 * t - 1) * r(-0.55, 0.55) + r(-0.25, 0.25))
        side = np.cos(angle)[..., None] * lateral + np.sin(angle)[..., None] * np.cross(
            direction, lateral
        )
        size = width * (0.36 + 0.17 * self.bundle - 0.31 * t**3)
        edge = side * size[..., None]
        strips = np.stack([center + edge, center - edge], axis=2)
        start = len(self.comb.locks)
        self.comb.locks.extend(strips * 0.001)
        for i in range(n):
            self.comb.swatches.append((i * 3 + start + i // 17) % 8 + 8 * light)
            if not light and i % 2 == 0:
                self.comb.coarse.append(start + i)

    def bob(self, head, hair, alpha):
        # A bob turns inward below the jaw. Probe horizontal sections
        # separately so the long ends never project back onto the cheek.
        from root_hairs import rays
        from scipy.ndimage import distance_transform_edt

        pts, tri, meta = hair
        az, height = np.meshgrid(np.arange(-180, 181), np.arange(-166, 161, 2))
        axis = rays(az, height * 0)
        start = np.stack([az * 0 - 7, az * 0, height], axis=-1)
        radial = 184 - trace(
            pts * 1000, tri, start + axis * 184, -axis, meta["st"] / 65535, alpha
        )
        samples = distance_transform_edt(
            radial < 10, return_distances=False, return_indices=True
        )
        # Only the outermost opaque fibre should determine the silhouette.
        radial = gaussian_filter(
            maximum_filter(radial[tuple(samples)], (2, 3)), (1.3, 1.7)
        )
        split = (self.number * 13) % 23 - 11
        for side in (-1, 1):
            for layer, n in enumerate((165, 292)):

                def r(x, y, n=n):
                    return self.rand(x, y, n)

                s = (np.arange(n) + r(0.0, 1.0)) / n
                phi = 38.6 + 142 * s
                roll = np.cos(phi * 0.226 + side)
                flare = np.sin(phi * 0.545)
                angle = phi + r(-0.47, 0.47)
                bias = r(-1.35, 1.35) + 0.9 * roll
                # Break up groups of tips with slightly uneven curls.
                drop = -147 + 86 * s + r(-8.0, 8.0) + 5.4 * flare
                crease = np.exp(-2.47 * s)
                a = np.array(
                    [
                        angle + 6 * roll,
                        angle - 8 * crease,
                        angle + bias - 4 * crease,
                        angle - 2 + 0.56 * roll,
                        angle - 1.2 + 1.3 * roll,
                        angle - 5 * crease + 1.8 * flare,
                        angle - 15 * crease + 3 * bias,
                    ]
                )
                z = np.array(
                    [
                        s * 0 + 153,
                        s * 0 + 143,
                        s * 0 + 115,
                        s * 0 + 69,
                        s * 0 + 9,
                        s * 0 - 38,
                        drop,
                    ]
                )
                coordinates = np.stack([(z + 166) * 0.5, 180 + side * a])
                width = map_coordinates(radial, coordinates, order=1, mode="nearest")
                lift = r(1.3, 4.1) + layer * 1.2 + 1.75 * roll + 0.71 * flare
                width += lift
                width[-1] += 1.7 * roll + 2 * flare + r(-3.0, 2.0) - 6 * s
                points = np.stack(
                    [
                        -7 + width * np.cos(np.deg2rad(a)),
                        side * width * np.sin(np.deg2rad(a)),
                        z,
                    ],
                    axis=-1,
                )
                points[0, :, 1] = split + side * r(-1.1, 1.9)
                points[1, :, 1] *= 0.77
                points[1, :, 2] += 10.7 + lift
                points[2, :, 2] += 3.0 + 1.48 * roll
                lengths = np.linalg.norm(np.diff(points, axis=0), axis=-1).mean(1)
                knots = np.cumsum([0.0, *lengths])
                center = CubicSpline(knots / knots[-1], points, bc_type="natural")(
                    self.t[0]
                ).swapaxes(0, 1)
                center = self.fall(center, side * bias, bias * 0.85)
                normal = center - ORIGIN
                normal[..., 2] = np.maximum(-30.0, normal[..., 2])
                w = r(0.67, 2.5) if layer else r(4.46, 8.73)
                self.ribbons(center, unit(normal), w[:, None], layer, 0.64)
            # Shorter face-framing pieces arc over the cheek and return
            # towards the neck. Stagger the ends to leave single flyaways.
            for layer, n in enumerate((39, 86)):

                def r(x, y, n=n):
                    return self.rand(x, y, n)

                s = (np.arange(n) + r(0.0, 1.0)) / n
                phase = np.sin(s * 20.7)
                group = np.cos(s * 34.1)
                loft = r(-1.23, 1.23) + 2.11 * phase
                roll = s - 0.5
                end = -131 + 98 * s + 11 * group + r(-13.0, 11.0)
                pull = r(0.0, 1.0) ** 4 * layer

                def key(x, y, z, n=n, side=side):
                    return np.stack(
                        np.broadcast_arrays(x, side * y, z, np.zeros(n))[:3], axis=-1
                    )

                curve = np.array(
                    [
                        key(18 - 32 * roll, side * split + 2.0, 149),
                        key(48 - 20 * roll, 39 + 9 * roll, 148 + loft),
                        key(76 - 15 * roll, 59 + 18 * roll, 107 + loft),
                        key(
                            85 - 16 * roll + loft, 66 + 27 * roll + loft, 56 + phase * 4
                        ),
                        key(
                            85 - 15 * roll,
                            68 + 28 * roll + loft - 4 * pull,
                            17 + 3 * group,
                        ),
                        key(
                            79 - 20 * roll + loft + 6 * pull,
                            68 + 29 * roll + 2 * phase - 6 * pull,
                            end * 0.43,
                        ),
                        key(
                            84 - 42 * roll + 2 * loft + 7 * pull,
                            34 + 42 * s + loft - 6 * pull,
                            end,
                        ),
                    ]
                )
                knots = np.array([0, 0.139, 0.31, 0.478, 0.61, 0.774, 1.0])
                center = CubicSpline(knots, curve, bc_type="natural")(
                    self.t[0]
                ).swapaxes(0, 1)
                center = gaussian_filter1d(center, 0.52, axis=1, mode="nearest")
                norm = center - ORIGIN
                norm[..., 2] = np.maximum(-20.0, norm[..., 2])
                w = r(0.49, 2.16) if layer else r(3.45, 6.72)
                self.ribbons(center, unit(norm), w[:, None], layer, 0.58)
        # Fringe texture flows from the same part over the curved brow.
        for layer, n in enumerate((99, 137)):

            def r(x, y, n=n):
                return self.rand(x, y, (n, 1))

            t = self.t
            stop = (np.arange(n)[:, None] + r(0.0, 1.0)) / n * 80 - 40
            lock = np.sin(stop * 0.57)
            turn = (stop * 0.21 + split * 0.48) * (1.0 - t)
            a = turn + stop * t + self.bundle * (2.7 * lock - 5 + r(-1.0, 1.0))
            height = 10.1 + r(-3.0, 2.1) - 0.004 * stop**2 + 3.0 * lock
            e = (78.0 + r(-9.0, 6.0)) * (1.0 - t) + height * t
            lift = self.bundle * (r(2.0, 5.0) + layer * 1.3 + lock) - 4.0 * t**4
            w = r(0.7, 2.26) if layer else r(4.0, 7.1)
            self.cast(a, e, lift, w, layer)

        self.cheek(head, hair)

    def cheek(self, head, hair):
        # The outer cheekbone can sit ahead of the narrowest part of the
        # bob. Fit every layer (including the supporting sheet) to the
        # same smoothed profile, allowing space for smiles and hair sway.
        from materials import SKIN

        pts, tri, meta = head
        x = np.arange(-160.0, 161.0, 2.0)
        y, z = np.meshgrid(x, x)
        start = np.stack([0 * y + 190, y, z], axis=-1)
        d = np.broadcast_to([-1.0, 0.0, 0.0], start.shape)
        skin = 190 - trace(pts * 1000, tri[meta["kind"][tri[:, 0]] == SKIN], start, d)
        surface = gaussian_filter(
            maximum_filter(skin.clip(0.0, 121.0), size=(6, 6)), (4.0, 3.0)
        )
        guide = 82.0 - 0.53 * (np.abs(y) - 58.0)
        profile = gaussian_filter(np.maximum(0.0, surface + 12.0 - guide), (5.0, 4.0))

        def fit(points):
            x, y, z = np.moveaxis(points * 1000.0, -1, 0)
            distance = map_coordinates(
                profile, np.stack([80 + z * 0.5, 80 + y * 0.5]), order=1, mode="nearest"
            )
            weight = np.clip((x - 27.0) / 32.0, 0.0, 1.0) * np.clip(
                (95.0 - z) / 41.0, 0.0, 1.0
            )
            weight *= np.clip((z + 98.0) / 48.0, 0.0, 1.0)
            points[..., 0] += 0.001 * distance * weight

        fit(hair[0])
        cards = np.asarray(self.comb.locks)
        fit(cards)
        self.comb.locks = list(cards)

    def fall(self, center, tight, roll):
        # The long upper layer binds tightly along the part then releases
        # at the cheekbone. Smooth in section space before shaping the tips.
        k = gaussian_filter1d(center, 0.85, axis=1, mode="nearest")
        k[:, 4:9] = gaussian_filter1d(center, 1.49, axis=1, mode="nearest")[:, 4:9]
        k = gaussian_filter1d(k, 0.47, axis=1, mode="nearest")
        k[:, 0] = center[:, 0]
        k[:, 1, 2] = 0.35 * center[:, 1, 2] + 0.65 * k[:, 1, 2]
        k[:, 1:-1, 0] += roll[:, None] * np.sin((self.t[:, 1:-1] - 0.2) * 7.5)
        k[:, 1:-1, 1] += tight[:, None] * np.sin((self.t[:, 1:-1] + 0.1) * 8.6)
        return k

    def curtain(self):
        # A narrow central division, a forward curl over the forehead, then
        # two fans of hair breaking at the temples. The lowest locks sit in
        # front of the existing long side curtains.
        part = {19: -6, 25: 9, 50: 16, 64: -12, 73: 3, 90: -6}.get(self.number, 7)
        for side in (-1, 1):
            for layer, n in enumerate([98, 142]):

                def r(x, y, n=n):
                    return self.rand(x, y, n)

                s = (np.arange(n) + r(0, 1)) / n
                lock = np.cos(s * 94 + side)
                root = part + r(-1.6, 0.6) * side + np.sin(9 * s)
                crown = 20 + 151 * s + r(-2, 2)
                mouth = 15 * np.exp(-s * 10)
                bend = 2 * lock + r(-1.7, 1.7)
                drop = r(-5, 5)
                ease = np.minimum(1.0, s * 3.3)
                a = [
                    root,
                    root + side * (6 + 9 * s),
                    side * (17 + 22 * s) + part * 0.55 + bend * 0.42,
                    side * (31 + 31 * s) + part * 0.25 + bend * 0.37,
                    side * (43 + 27 * ease) + bend,
                    side * (46 + 24 * ease) + bend,
                ]
                e = [
                    crown,
                    crown + 3 - mouth * 0.1,
                    crown - 3 - 10 * s,
                    crown - 16 - 13 * s + 1.6 * lock,
                    crown - 32 - 13 * s + drop * 0.5,
                    crown - 43 - 13 * s + drop,
                ]
                keys = [0, 0.151, 0.386, 0.576, 0.77, 1.0]
                a = CubicSpline(keys, np.array(a).T, axis=1)(self.t[0])
                e = CubicSpline(keys, np.array(e).T, axis=1)(self.t[0])
                lift = r(0.2 + layer, 4.3 + layer) + 1.25 * lock
                bias = (
                    6 * np.exp(-s[:, None] * 10) * np.exp(-(((self.t - 0.21) * 6) ** 2))
                )
                h = lift[:, None] * self.bundle - 7 * self.t**6 + bias
                size = r(0.65, 1.95) if layer else r(5.0, 10.0)
                self.cast(a, e, h, size[:, None], layer)
            self.temples(side, part)
        self.nape(part)

    def nape(self, part):
        # Follow the rounded back of the skull down past the collar with
        # wavy outer strands. Strands spread out towards the nape.
        for layer, n in enumerate([128, 218]):

            def r(x, y, n=n):
                return self.rand(x, y, n)

            u = (np.arange(n) + r(0.0, 1.0)) / n
            phi = (u - 0.5) * 3.28
            bend = np.sin(phi * 13.0)
            wave = np.cos(phi * 18.0)
            lift = r(0.64, 2.4) + layer * 1.94 + wave * 1.54
            turn = phi + r(-0.025, 0.025)
            sn = np.sin(turn)
            down = -196 + r(-23.0, 22.0) - 64 * np.cos(phi) + 30 * bend
            x = -np.cos(turn)

            def section(dx, dy, h, n=n):
                return np.stack([dx, dy, np.zeros(n) + h], axis=1)

            t = np.array(
                [
                    section(-32 + 6 * bend, part + 13 * sn, 148 + 3 * bend),
                    section(
                        -32 + x * 34 + 11 * sn**2,
                        (44 + lift) * sn,
                        156 + lift - 8 * x**2,
                    ),
                    section(-27 + (74 + lift) * x, (81 + lift) * sn, 118 + lift),
                    section(-15 + (104 + lift) * x, (96 + lift) * sn, 51 + 4 * wave),
                    section(-17 + (105 + lift) * x, (101 + lift) * sn, -39 + 6 * wave),
                    section(
                        -36 + (112 + lift) * x,
                        (109 + lift) * sn + 8 * wave,
                        down * 0.61,
                    ),
                    section(
                        -60 + (128 + lift) * x + 16 * bend,
                        (113 + lift) * sn + 17 * bend,
                        down,
                    ),
                ]
            )
            center = CubicSpline([0, 0.093, 0.19, 0.34, 0.533, 0.74, 1.0], t)(
                self.t[0]
            ).swapaxes(0, 1)
            center = gaussian_filter1d(center, 0.54, axis=1, mode="nearest")
            norm = center - ORIGIN
            norm[..., 2] = np.maximum(-28, norm[..., 2])
            width = r(0.7, 2.74) if layer else r(6.0, 12.5)
            self.ribbons(center, unit(norm), width[:, None], layer, 0.7)

    def temples(self, side, part):
        for layer, n in enumerate([119, 216]):

            def r(x, y, n=n):
                return self.rand(x, y, n)

            u = (np.arange(n) + r(0.0, 1.0)) / n
            hi = np.sin(u * 86 + side * 1.51)
            roll = np.sin(u * 31.0 + side)
            flare = 2.1 * hi + r(-1.0, 1.0)
            loose = np.exp(-3.1 * u) * r(0.1, 1.0) * (layer * 0.37 + 0.18)
            point = 21.0 + 150 * u + r(-1.3, 1.3)
            bend = np.minimum(1.0, u * 4.0)
            a = [
                part + r(-1.2, 1.25) * side + np.sin(u * 7.8),
                part + side * (5 + 4 * u) + flare * 0.44,
                part * 0.74 + side * (12 + 12 * bend) + flare * 0.44,
                part * 0.36 + side * (23 + 15 * bend) + flare * 0.50,
                part * 0.16 + side * (32 + 17 * bend) + flare * 0.72,
            ]
            e = [
                point,
                point + 1,
                point - 1 - 9 * loose,
                point - 12 - 13 * loose,
                point - 22 - 15 * loose,
            ]
            a = np.array(a).T
            e = np.array(e).T
            d = directions(a, e)
            depth = map_coordinates(self.cap, [e + 38, a + 90], order=1)
            height = r(0.0, 4.0) + 1.8 * layer + 1.65 * hi
            depth += np.array([-3.2, 3.2, 7.5, 8.5, 10.0])
            depth[:, 1:] += (height[:, None] + loose[:, None] * 4.2) * np.array(
                [0.28, 0.71, 1.0, 1.0]
            )
            pts = ORIGIN + d * depth[..., None]
            # Continue through to the jaw. Curl the longest strands behind
            # the shoulders and break the edge with shorter face-framing arcs.
            x = 86.0 - u * 183.0 + roll * 7 + flare
            reach = 108 - 31 * (x / 82.0) ** 2 + 0.75 * height
            y = side * reach
            lead = np.maximum(0.0, 1.0 - u * 5.0)
            sway = r(-7.0, 7.0) + 7.0 * roll
            down = -125 - 96 * u + 24 * hi + r(-23.0, 22.0) + 86 * loose
            v = np.stack([x + 9 * lead, y - side * 3, 9 + 30 * u + 4 * hi], -1)
            w = np.stack(
                [
                    x + 5 * lead - 10 + sway,
                    y + side * (3.0 + 11 * u + flare),
                    0.52 * down,
                ],
                -1,
            )
            tip = np.stack(
                [x - 12 + sway + 4 * lead, y + side * (12 * u + 22 * roll), down], -1
            )
            knots = [0.0, 0.087, 0.17, 0.258, 0.35, 0.496, 0.724, 1.0]
            guide = np.concatenate([pts, np.stack([v, w, tip], axis=1)], axis=1)
            center = CubicSpline(knots, guide, axis=1)(self.t[0])
            center = self.fall(
                center, side * (3.4 * roll + 2 * hi + 5 * loose), 3.7 * hi + 2 * roll
            )
            norm = center - ORIGIN
            norm[..., 2] = np.maximum(norm[..., 2], -22)
            width = r(0.56, 2.1) if layer else r(4.0, 7.0)
            self.ribbons(center, unit(norm), width[:, None], layer, 0.65)

    def swept(self):
        # Layer overlapping bangs from an offset part. Thick ribbons
        # terminate above the brow. Only a few flyaways carry through to
        # the eyebrow and the lengths over the ear.
        bob = self.cut == 4
        short = self.cut == 1
        phase = self.rand(0, 6.28)
        part = 20.0 + 4.0 * np.sin(phase)
        for layer, n in enumerate([181, 311, 193]):

            def r(x, y, n=n):
                return self.rand(x, y, (n, 1))

            s = (np.arange(n)[:, None] + r(0.0, 1.0)) / n
            t = self.t
            group = np.cos(42.0 * s + phase) + 0.64 * np.sin(79.0 * s + phase)
            loose = r(-1.0, 1.0) * (1.0 if not layer else 3.0)
            if short:
                start = 52.0 - 111.0 * s + 0.55 * loose
                stop = 52 - 105 * s + loose
                front = 15.0 + r(-4.0, 3.0) + 2 * group - abs(s - 0.50) * 13.0
                tip = front + 1.4 * loose
                e = 88 + r(-14.0, 14.0)
                if layer == 2:
                    stop = start + r(-6, 6)
                    tip = front + r(18.0, 32.0)
                a = (1.0 - t) * start + t * stop + self.bundle * (2.1 * group - 4)
                e = (1.0 - t) * e + t * tip
                h = (
                    (r(1.0, 3.4) + layer + 1.2 * group) * self.bundle
                    - 8 * (1.0 - t) ** 3
                    - 3 * t**7
                )
            elif layer == 2:
                # A few curved arcs going the other way, returning to
                # the small of the temple before reaching the crown.
                start = part + 1.0 + r(-1.0, 1.0) - s * 13.0
                stop = 34.0 + 34 * s + loose
                height = 32 + 107 * s
                a = start + (stop - start) * (t + 0.13 * self.bundle)
                e = height - t * (13 + 101 * np.sin(1.5 * s)) + loose + 2.0 * group
                h = (1.4 + group + r(-1.0, 1.0)) * self.bundle - 9.0 * (
                    (1.0 - t) ** 9 + t**4
                )
            else:
                start = part + r(-2.2, 0.72) - s * 16.0
                stop = 10.0 - 79.0 * s**0.82 + 1.44 * group + loose
                shortfall = np.clip(1.0 - s * 1.96, 0.0, 1.0)
                root = 36.0 + 103.0 * s + 1.12 * loose
                # The tips fan across the forehead. Form a soft curl
                # at the temples as they disappear behind the cheek.
                brow = 17.0 - 21.0 * np.sqrt(s) + 3.6 * np.sin(phase + 5.0 * s)
                slope = (2.5 if bob else 2.9) * group + loose
                end = brow + slope + (44.0 if bob else 78.0) * np.maximum(0, s - 0.64)
                a = (
                    start
                    + (stop - start) * (t - 0.13 * self.bundle)
                    + group * 0.84 * self.bundle
                )
                guide = t + (0.1 + 0.062 * shortfall) * self.bundle
                e = root - (root - end) * guide
                if layer:
                    e -= np.maximum(0, loose) * 3.2 * t**3
                    a -= s * (1.0 - s) * t * 14.0
                h = (2.21 + 1.43 * group + layer * 2.3 + 0.52 * loose) * self.bundle
                h += (1.7 + 1.76 * layer) * np.sin(t**1.68 * np.pi)
                h -= 9.0 * (1.0 - t) ** 8 + 1.33 * t**10
            width = r(5.4, 9.8) if layer == 0 else r(0.61, 3.04)
            if layer == 2:
                width = r(2.0, 7.0)
            self.cast(a, e, h, width, int(layer == 1))

        if short:
            self.clip()
        else:
            self.overhang(part)

    def overhang(self, part):
        # Blend the fringe into the temples. Ease the free tips toward an
        # ellipsoid, rather than following every edge on the underlying cap.
        bob = self.cut == 4
        height = 1.0 if bob else 0.71
        phase = self.rand(-1.0, 1.0)
        for side in [-1, 1]:
            for layer, n in enumerate([101, 175]):

                def r(x, y, n=n):
                    return self.rand(x, y, (n, 1))

                s = (np.arange(n)[:, None] + r(0.0, 1.0)) / n
                t = self.t
                wave = np.sin(s * 51 + phase * 5)
                tips = 0.89 * wave + 0.58 * np.cos(91 * s)
                wisp = r(-1.0, 1.0)
                start = part + r(-1.3, 1.4) - s * 7
                if side < 0:
                    root = 28 + 110 * s + wave * 2.0
                    along = -(68.0 * s**0.79) + 11 + tips + 1.2 * wisp
                    a = start + (along - start) * t + self.bundle * (0.4 + 1.57 * wave)
                    target = (
                        16.0
                        + 4.0 * phase
                        - 19 * np.sqrt(s)
                        + r(-2.0, 1.0)
                        + 1.35 * tips
                        + wisp * layer * 4.0
                    )
                    target += np.maximum(0.0, s - 0.61) ** 2 * (222 if bob else 315)
                    e = root + (target - root) * (t + 0.16 * self.bundle)
                else:
                    root = 28.0 + 109 * s + wave
                    along = 38 + s * 29
                    target = 18.0 - s * 37.0 + np.maximum(0.0, s - 0.48) ** 2 * 252
                    a = (
                        start
                        + (along - start) * (t + 0.132 * self.bundle)
                        + 1.3 * tips
                        + wisp
                    )
                    e = root + (target - root) * t + tips + wisp * layer * 3.0
                h = (
                    height * (9.0 + 2.4 * layer) + 0.8 * wave + 1.4 * wisp
                ) * self.bundle
                h -= (7.0 - 2 * layer) * (1.0 - t) ** 7
                norm = directions(a, e)
                at = np.stack([e + 38, a + 90])
                depth = map_coordinates(self.cap, at, mode="nearest", order=1)
                cap = np.sqrt(
                    (norm[..., 0] * 116.0) ** 2
                    + (norm[..., 1] * 97.0) ** 2
                    + (norm[..., 2] * 112.0) ** 2
                )
                if bob:
                    cap += 7
                weight = np.clip(t * 3.1, 0, 1)
                depth = depth * (1.0 - weight) + cap * weight + h
                center = ORIGIN + norm * depth[..., None]
                width = r(3.8, 7.5) if not layer else r(0.71, 2.07)
                self.ribbons(center, norm, width, layer)

    def clip(self):
        # Thin the raised ridge into a broken wave above the fringe.
        q = np.asarray(self.comb.locks)
        z = q[..., 2]
        rise = np.clip((z - 0.114) / 0.073, 0.0, 1.0)
        z[:] -= 0.021 * rise**2
        self.comb.locks = list(q)

    def brushed(self):
        # A break to one side, a short uneven brush, or a smooth tied bun.
        # The front guide follows the actual temples. Each neighbour leans
        # in the same direction but emerges from a slightly different point.
        k = self.cut
        soft = k == 6
        short = k == 3
        sign = 1 if self.number in (20, 38, 61, 68, 74, 14, 85, 69, 55, 24) else -1
        phase = self.rand(-2, 2)
        for layer, n in enumerate([216, 248, 236]):

            def r(x, y, n=n):
                return self.rand(x, y, (n, 1))

            t = self.t
            s = (np.arange(n)[:, None] + r(0, 1)) / n
            line = (s - 0.5) * 120.0
            drift = sign * np.cos(4.9 * line + phase)
            tuft = np.sin(line * 0.385 + phase) + 0.35 * np.cos(line * 0.859)
            edge = np.abs(line)
            brow = np.interp(
                edge,
                [0, 23, 34, 39, 46, 54, 60],
                [32, 32, 31, 29, 23, 9, -12]
                if short
                else [31, 29, 26, 23, 17, 8, -7]
                if soft
                else [29, 26, 22, 16, 10, 1, -16],
            )
            front = brow + r(-3.8, -0.2) + tuft * 0.74
            arc = np.cos(line * 0.0245)
            if short:
                # A close fade over the ear and short curved clumps on top.
                comb = 2.4 * sign + 6.4 * np.sin(line * 0.026 + phase) + r(-2.1, 2.1)
                length = 28.0 + r(-6.0, 14.0) + 9 * arc
                lift = (2.7 + 0.86 * tuft + r(-0.3, 1.8)) * arc
                heel = 1.8
            elif soft:
                # Pull the edges up and away from the face into the bun.
                comb = np.sin(line * 0.043) * 7.0 + r(-2.1, 2.1)
                length = 109 + r(-7.0, 11.0) - 4 * arc
                lift = r(0.7, 2.75) + 0.54 * tuft
                heel = 2.1
            else:
                # The roll is fullest over the outer eyebrow and opens
                # along a short part that changes sides between wearers.
                comb = sign * (19.0 + tuft) * np.tanh((sign * line + 23.0) * 0.18) + r(
                    -3, 3
                )
                length = 62.0 + 20 * arc + r(-6.0, 13.0)
                lift = (7.0 + r(-1.6, 1.6) + 1.54 * tuft) * arc + 1.0
                heel = 4.2
            if layer == 1:
                lift += r(0.0, 1.65)
            if layer == 2:
                front += length * r(0.26, 0.91)
                length *= r(0.6, 0.99)
            flow = np.sin(t * np.pi)
            a = (
                line
                + comb * flow * np.maximum(0.21, arc * 0.55 + 0.34)
                + drift * flow**2
            )
            e = front + t * length - heel * flow * arc
            a -= line * (t**2 * 0.61 if soft else t * 0.02)
            h = (lift + 0.83 * np.cos(t * 8.0 + phase)) * np.sin(
                t**0.76 * np.pi
            ) - 7 * t**5
            h += 2.0 * np.sin(9 * t + tuft) * flow * arc
            width = r(4.4, 7.2) if layer == 0 else r(0.82, 2.6)
            if layer != 2:
                h -= np.maximum(0, 1.0 - t * 0.52 * length) * 8.0
            self.cast(a, e, h, width, int(layer != 0))
        self.forelock(sign, soft, short, phase)

    def forelock(self, sign, soft, short, phase):
        # Wisps cross the hairline in irregular groups. Their tips return
        # to within millimetres of the skin at the forehead.
        for layer, n in enumerate([94, 179]):

            def r(x, y, n=n):
                return self.rand(x, y, (n, 1))

            s = (np.arange(n)[:, None] + r(0, 1)) / n
            line = (s - 0.5) * 93
            arc = np.clip(np.cos(0.031 * line), 0, 1)
            t = self.t
            tuft = np.sin(line * 0.44 + phase)
            if soft:
                base = np.interp(abs(line), [0, 24, 36, 41, 46], [27, 24, 20, 16, 9])
                tilt = -11.0 * np.sin(line * 0.045) + 3.0 * tuft
                bend = 1.2
                release = 34.0
            elif short:
                base = np.interp(abs(line), [0, 24, 36, 41, 46], [25, 25, 24, 22, 19])
                tilt = (12.0 + 7.0 * np.sin(phase)) * arc * sign + 1.5 * tuft
                base += (
                    np.sin(2.4 * phase) * 5.4 * arc - np.sin(line * 0.12 + phase) * 1.7
                )
                bend = 1.7
                release = 21.0
            else:
                base = np.interp(abs(line), [0, 24, 36, 41, 46], [23, 21, 17, 11, 5])
                tilt = (18.0 + 7.0 * np.sin(phase)) * sign * arc + 2 * tuft
                base += 3.8 * arc * np.cos(line * 0.077 + phase)
                bend = 6.4
                release = 39.0
            root = line - tilt + r(-1.6, 1.6)
            target = base + r(-1.34, 1.5) + tuft * (1.15 if soft else 1.52)
            curve = self.bundle
            a = root + tilt * t + bend * curve * sign
            e = target + (1.0 - t) * (release + r(-6.0, 6.0))
            h = (3.0 + r(1.0, 3.5) + tuft * 0.92) * curve - 8 * (1.0 - t) ** 6
            if soft:
                h -= 1.6 * curve + 0.7 * t
            width = r(3.9, 6.34) if not layer else r(0.7, 2.36)
            self.cast(a, e, h, width, layer)


def pigment_mask(head, positions):
    """Coverage close to the growing root, measured against bare skin.

    Use the shared corner byte previously filled with 255. Per-character
    visibility stays in the individual member streams. No format change.
    """
    from materials import SKIN

    points, tri, meta = head
    scalp = tri[meta["kind"][tri[:, 0]] == SKIN]
    q = positions * 1000.0 - ORIGIN
    d = np.linalg.norm(q, axis=1)
    base = trace(points * 1000, scalp, ORIGIN, unit(q))
    # Confine the transition to the forehead and temples. Hair over the
    # ears or falling onto the neck should retain its normal pigment.
    across = np.clip((q[:, 0] - 2.0) / 42.0, 0.0, 1.0) * np.clip(
        (q[:, 2] + 54.0) / 48.0, 0.0, 1.0
    )
    fibre = np.clip((d - base + 0.6) / 5.4, 0.0, 1.0)
    return 1.0 - (1.0 - fibre) ** 1.39 * across


def finish(comb, head, hair, alpha, seed):
    if comb.cut == 7:
        Parting(comb, head, hair, alpha, seed).curtain()
    elif comb.cut == 5:
        Parting(comb, head, hair, alpha, seed).bob(head, hair, alpha)
    elif comb.cut in (0, 3, 6):
        Parting(comb, head, hair, alpha, seed).brushed()
    elif comb.cut in (1, 2, 4):
        import shape_hair

        parting = Parting(comb, head, hair, alpha, seed)
        if seed in shape_hair.LAYOUT:
            shape_hair.layers(parting, hair[0])
        else:
            parting.swept()
