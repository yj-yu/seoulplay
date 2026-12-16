"""Long cuts. A fitted underlayer and independent locks in millimetres.

Use the same shoulder curve for the silhouette, overlay and flyaways. The
curve describes a relaxed pose, runtime makes contact with the actual outfit.
"""

from dataclasses import dataclass

import numpy as np
from scipy.interpolate import CubicSpline


@dataclass(frozen=True)
class Fall:
    length: float
    depth: float
    width: float
    wave: float
    sweep: float
    part: float
    bias: float
    left: float
    right: float

    def line(self, depth, u, phase=0):
        # u is the signed position across the head (-1 to 1). Clumps
        # fall in overlapping waves and turn inward just past the shoulder.
        down = ease((depth - 12.0) / 188.0)
        low = ease((depth - 72.0) / (self.length - 72.0))
        drape = ease((depth - 158.0) / 156.0)
        arc = u * u
        a = self.bias + u * 4.6 + 1.16 * np.sin(u * 9.8)
        b = depth * 0.029 + a + phase
        side = (self.width - 104.0) * down + 103.0 - low * 12.0
        back = -115.0 + 49.0 * arc - down * (self.depth - 115.0 + 29.0 * arc)
        back += drape * (7.0 - 10.0 * arc)
        x = back + down * self.wave * (
            0.64 * np.sin(b) + 0.36 * np.sin(1.46 * b - 2.0 * a)
        )
        y = side * u + self.sweep * low + down * self.wave * np.sin(b * 0.87 + 1.55)
        return x, y

    def hem(self, u):
        return (
            self.length
            - 66.0 * u * u
            + 10.0 * np.sin(u * 9.0 + self.bias)
            + 6.0 * np.sin(u * 21.0 + self.bias * 1.4)
        )

    def body(self, shell):
        # The source cap has a flat, deep lower block. Preserve the roots
        # and a little of the thickness, but tuck the ends inside the outer
        # layers. Avoid a perfectly level horizontal edge on the nape.
        x, y, z = shell.T.copy() * 1000.0
        h = -z
        t = ease((h - 30.0) / 96.0)
        u = np.clip(
            y
            / np.interp(
                h, [0.0, 96.0, 165.0, 230.0, 375.0], [118.0, 130.0, 140.0, 139.0, 118.0]
            ),
            -1.0,
            1.0,
        )
        length = self.hem(u) - 36.0 - 6.0 * np.cos(13 * u)
        depth = h + (length - 372.0) * ease((h - 68.0) / 304.0)
        back, side = self.line(depth, u)
        center = np.interp(
            h,
            [0.0, 60.0, 90.0, 120.0, 165.0, 208.0, 304.0, 390.0],
            [-111.0, -117.0, -119.0, -164.0, -211.0, -210.0, -201.0, -207.0],
        )
        residual = np.clip(x - center - 13.0 * u * u, -33.0, 33.0)
        shell[:, 0] = (x + t * (back + 3.5 + 0.51 * residual - x)) * 0.001
        shell[:, 1] = (y + t * (side * 0.972 - y)) * 0.001
        shell[:, 2] = -0.001 * depth

    def ends(self, cards):
        # Sweep the temple lengths away from the centre of each shoulder.
        # Across the divide, stagger the shorter locks between the two fans.
        v = cards.reshape(-1, 13, 2, 3)
        center = v.mean(axis=2) * 1000.0
        active = (center[:, -1, 2] < -58.0) & (np.abs(center[:, -1, 1]) > 35.0)
        line = center[active]
        if not len(line):
            return
        x, y, z = line.transpose(2, 0, 1)
        lowest = -z[:, -1:]
        index = np.argmin(abs(z + 44.0), axis=1)
        at = x[np.arange(len(line)), index, None]
        side = np.sign(y[:, -1:])
        front = ease((at + 27.0 - self.part) / 62.0)
        flare = 4.0 * front * (1.0 - front)
        a = np.arange(len(line))[:, None] * 2.399963
        curl = np.sin(a + side * self.bias)
        reach = lowest - flare * np.maximum(lowest - 98.0, 0.0) * 0.82 + curl * 4.0
        tail = np.where(side < 0, self.left, self.right)
        extent = front * (0.75 + 0.19 * curl + 0.13 * np.sin(32.0 * at * 0.014))
        reach += extent * tail
        h = -z + ease((-z - 25.0) / np.maximum(1.0, lowest - 25.0)) * (reach - lowest)
        shoulder = ease((h - 15.0) / 143.0)
        fall = ease((h - 6.0) / 120.0)
        u = side * np.clip(
            0.94 + 0.048 * curl + 0.032 * np.sin(a * 0.38) + 0.003 * at, 0.52, 1.0
        )
        rear, lateral = self.line(h, u, curl * 0.35)
        w = np.clip(abs(y), 66.0, 114.0)
        fx = (
            34.0
            + 67.0 * shoulder
            + 0.31 * at
            + 6.0 * np.sin(a - h * 0.028)
            + 0.20 * self.wave * np.sin(a + 0.028 * h)
        )
        fy = side * (
            w * 0.77
            + 32.0
            - 0.054 * h
            + 5.0 * np.sin(a + 0.04 * h)
            + self.wave * np.sin(0.024 * h + 1.6 + at * 0.054)
        )
        weight = fall * (0.84 + 0.11 * shoulder)
        line[..., 0] += weight * (rear * (1 - front) + fx * front - x)
        line[..., 1] += weight * (lateral * (1 - front) + fy * front - y)
        line[..., 2] = -h
        edges = 0.5 * (v[active, :, 0] - v[active, :, 1])
        front_axis = np.stack(
            [0.72 * front + 0.08, side * (1.0 - front * 0.67), side * 0], axis=-1
        )
        aim = np.cross(np.gradient(line, axis=1), front_axis)
        aim /= np.maximum(1.0e-10, np.linalg.norm(aim, axis=-1, keepdims=True))
        aligned = np.sign(np.sum(aim * edges, axis=-1, keepdims=True))
        change = fall[..., None]
        width = np.linalg.norm(edges, axis=-1, keepdims=True)
        wing = edges * (1.0 - change) + change * aim * aligned * width * (
            1.0 + 0.55 * front[..., None]
        )
        v[active] = np.stack([line * 0.001 + wing, line * 0.001 - wing], axis=2)


# Total length, shoulder depth, breadth, wave amplitude, fall, front break and phase.
STYLES = {
    19: Fall(326.0, 171.0, 121.0, 8.0, -11.0, -3.0, 0.75, 35.0, 105.0),
    25: Fall(385.0, 176.0, 124.0, 14.0, 18.0, 8.0, 2.7, 148.0, -22.0),
    50: Fall(266.0, 173.0, 108.0, 6.0, -5.0, -8.0, 1.82, 9.0, 4.0),
    64: Fall(316.0, 186.0, 127.0, 15.0, 21.0, -4.0, 4.3, 68.0, 125.0),
    70: Fall(351.0, 178.0, 115.0, 9.0, -23.0, 10.0, 3.9, 7.0, 68.0),
    73: Fall(303.0, 199.0, 114.0, 9.0, 13.0, 3.0, 1.28, 92.0, -28.0),
    90: Fall(259.0, 222.0, 119.0, 14.0, -12.0, 11.0, 2.2, -10.0, -26.0),
}


def ease(x):
    k = np.clip(x, 0.0, 1.0)
    return k * k * (3.0 - 2.0 * k)


def nape(hair, part):
    style = STYLES[hair.number]
    # Full locks cross the crown. Shorter supporting ribbons start inside
    # the mass at the nape so they can spend more spans on the free ends.
    for layer, n in enumerate((148, 198, 130, 95)):

        def r(a, b, n=n):
            return hair.rand(a, b, n)

        u = (np.arange(n) + r(0.04, 0.96)) * 2 / n - 1.0
        t = hair.t
        phase = r(-0.28, 0.28)
        clump = np.sin(42.0 * u + style.bias)
        sn = np.sin(u * 1.49)
        cs = np.cos(u * 1.49)
        fine = layer % 2
        separation = r(-4.0, 4.0) + clump * 3.0 + fine * 3.6
        down = style.hem(u) + r(-31.0, 20.0) + 11.0 * clump + fine * 6.0
        if layer < 2:

            def key(x, y, z, n=n):
                return np.stack(np.broadcast_arrays(x, y, z, np.zeros(n))[:3], axis=-1)

            sections = [
                key(-33.0 + 6.0 * clump, part + 13.0 * sn, 149.0 + 3.0 * clump),
                key(
                    -34.0 - 31.0 * cs + 9.0 * sn**2,
                    (45.0 + separation * 0.33) * sn,
                    157.0 + clump - 7.0 * cs**2,
                ),
                key(
                    -27.0 - (76.0 + separation * 0.35) * cs,
                    83.0 * sn,
                    117.0 + 3.0 * clump,
                ),
                key(
                    -15.0 - (105.0 + separation * 0.43) * cs,
                    99.0 * sn,
                    46.0 + 3.0 * clump,
                ),
            ]
            for h in (down * 0.095, down * 0.36, down * 0.70, down):
                x, y = style.line(h, u, phase)
                surface = separation + 8.4
                sections.append(key(x - surface, y + u * surface * 0.67, -h))
            curve = CubicSpline(
                [0.0, 0.073, 0.162, 0.29, 0.408, 0.586, 0.81, 1.0], np.stack(sections)
            )
            center = curve(t[0]).swapaxes(0, 1)
        else:
            start = r(-25.0, 40.0)
            h = start[:, None] + (down - start)[:, None] * t
            x, y = style.line(h, u[:, None], phase[:, None])
            surface = -42.0 + ease(t / 0.32) * (
                55.0 + separation[:, None] + 2.0 * np.sin(t * 9.0 + u[:, None] * 16.0)
            )
            center = np.stack([x - surface, y + u[:, None] * surface * 0.45, -h], -1)
        # A consistent outward direction avoids a normal flip at the ends.
        direction = np.stack([-0.48 - 0.52 * cs, sn * 1.11, 0.1 * sn], -1)
        direction = direction / np.linalg.norm(direction, axis=-1, keepdims=True)
        width = r(0.7, 2.65) if fine else r(7.0, 12.5)
        hair.ribbons(
            center,
            np.broadcast_to(direction[:, None, :], center.shape),
            width[:, None],
            fine,
            0.76,
        )
