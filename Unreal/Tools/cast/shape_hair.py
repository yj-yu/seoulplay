"""Relax the fitted long locks and shape the outer volume above the part."""

import numpy as np
from scipy.interpolate import CubicSpline


def soften(cards):
    # Re-space the twelve spans of a long lock. They cover up to half
    # a metre. Regular arc samples spend too much resolution on the free
    # ends and too little where the hair turns over the crown.
    band = cards.reshape(-1, 13, 2, 3)
    center = band.mean(2)
    extent = np.linalg.norm(np.diff(center, axis=1), axis=2).sum(1)
    active = extent > 0.164
    line = band[active]
    if not len(line):
        return
    n = len(line)
    v = line.mean(2)
    for _ in range(2):
        mid = v[:, 1:-1]
        accel = 0.5 * (v[:, :-2] + v[:, 2:]) - mid
        k = np.minimum(0.25, 0.0027 / np.maximum(0.0001, np.linalg.norm(accel, axis=2)))
        mid += accel * k[..., None]
    old = np.linspace(0, 1, 13)
    t = old * (0.39 + 0.61 * old)
    # Slightly stagger the bends so adjacent clumps do not share a ridge.
    phase = np.arange(n)[:, None] * 2.3999632
    shift = 0.021 * np.sin(np.pi * old) * np.cos(phase)
    target = (t[None, :] + shift) * 12

    def sample(c):
        poly = CubicSpline(np.arange(13), c, axis=1, bc_type="natural")
        rows = np.arange(n)[:, None]
        k = target.astype(int).clip(0, 11)
        r = (target - k)[..., None]
        a, b, p, d = poly.c[:, k, rows]
        return ((a * r + b) * r + p) * r + d

    v = sample(v)
    lateral = sample(0.5 * (line[:, :, 1] - line[:, :, 0]))
    band[active] = np.stack((v - lateral, v + lateral), axis=2)


# Part, opening and fringe elevation in degrees, crown lift in mm,
# curl angle in degrees and side length in mm. The other residents keep
# their swept part with a lower crest.
LAYOUT = {
    9: (-16, 14, 6, 18, 16, 26),
    12: (7, 16, 8, 20, 5, 87),
    17: (-8, 3, 1, 19, -12, 94),
    22: (15, 20, 9, 22, 6, 111),
    23: (-12, 15, 7, 17, 7, 24),
    32: (-13, 10, 10, 20, -3, 73),
    34: (3, 3, 0, 16, -5, 23),
    40: (-3, 9, 2, 17, -8, 44),
    44: (2, 3, 2, 17, -3, 78),
    53: (3, 12, 9, 21, 4, 27),
    59: (21, 6, 4, 20, -11, 42),
    60: (11, 7, 2, 18, 8, 62),
    67: (-9, 17, 9, 18, -8, 29),
    76: (11, 5, 2, 16, 2, 47),
    78: (6, 11, 3, 16, 2, 26),
    81: (5, 19, 10, 21, 8, 80),
    88: (16, 5, 3, 19, 6, 53),
    94: (-18, 16, 9, 19, -5, 24),
}


def ease(x):
    u = np.clip(x, 0.0, 1.0)
    return u * u * (3.0 - 2.0 * u)


def finish(shell, cards, cut, key):
    if cut == 7:
        soften(cards)
    if cut in (2, 4) and key not in LAYOUT:
        for xyz in (shell, cards):
            x, y, z = xyz.T.copy()
            high = ease((z - 0.123) / 0.06)
            peak = np.exp(-(((x + 0.001) / 0.079) ** 2) - ((y + 0.016) / 0.049) ** 2)
            xyz[:, 2] -= high * (0.003 + (0.015 if cut == 4 else 0.012) * peak)


def fit_support(sheet, xyz):
    from partings import directions
    from root_hairs import ORIGIN
    from scipy.ndimage import map_coordinates

    p = xyz * 1000.0 - ORIGIN
    x, y, z = p.T
    radius_3d = np.linalg.norm(p, axis=1)
    a = np.rad2deg(np.arctan2(y, np.hypot(x, z)))
    e = np.rad2deg(np.arctan2(z, x))
    e = np.where(e < -90, e + 360, e)
    ridge = ease((x - 12.0) / 55.0) * (1.0 - ease((np.abs(a) - 27.0) / 33.0))
    e = e + ridge * (1.0 - ease((e + 2.0) / 54.0)) * 16.0 * ease((z + 37.0) / 26.0)
    skin = map_coordinates(
        sheet.skin, np.stack([e.clip(2, 210) + 38, a + 90]), mode="nearest", order=1
    )
    bob = sheet.cut == 4
    taper = ease((x + 70.0) / 55.0) * ease((z + (50 if bob else 5)) / 55.0)
    padding = (3.5 if bob else 1.35) + (1.0 - ease((z + 27.0) / 49.0)) * (
        9.0 if bob else 0.0
    )
    target = np.minimum(radius_3d, skin + padding)
    distance = radius_3d * (1.0 - taper) + target * taper
    result = ORIGIN + directions(a, e) * distance[:, None]
    radius = np.abs(result[:, 1])
    side = ease((x + 87.0) / 61.0) * (1.0 - ease((z - 6.0) / 70.0))
    limit = (87.0 if bob else 80.0) + 6.0 * ease((-x - 17.0) / 64.0)
    result[:, 1] -= np.sign(y) * np.maximum(0.0, radius - limit) * side
    if not bob:
        mullet = (1.0 - ease((result[:, 0] + 84.0) / 63.0)) * (
            1.0 - ease((result[:, 2] + 48.0) / 58.0)
        )
        result[:, 2] += mullet * 18.0
    xyz[:] = result * 0.001


def layers(hair, shell):
    from partings import directions, unit
    from root_hairs import ORIGIN
    from scipy.ndimage import map_coordinates

    # Fit the supporting cap, baby hairs and short arcs generated from it
    # together. Moving the stock alone leaves detached tufts in profile.
    fit_support(hair, shell)
    base = np.asarray(hair.comb.locks)
    fit_support(hair, base.reshape(-1, 3))
    hair.comb.locks = list(base)
    part, gap, brow, volume, curl, drop = LAYOUT[hair.number]
    phase = hair.rand(0.0, 6.28)
    bob = hair.cut == 4
    t = hair.t
    # The layer sizes and dense/fine sequence match Parting.swept(). Each
    # cut shares topology across actors. Alternate sides in pairs so the
    # street LOD (even-numbered ribbons) retains both halves of the part.
    # The last four layers carry the temple lengths.
    for layer, n in enumerate((181, 311, 193, 101, 175, 101, 175)):

        def r(a, b, n=n):
            return hair.rand(a, b, (n, 1))

        fine = layer in (1, 4, 6)
        sideband = layer >= 3
        side = (
            (-1 if layer in (3, 4) else 1)
            if sideband
            else np.where((np.arange(n)[:, None] // 2) % 2, 1, -1)
        )
        s = (np.arange(n)[:, None] + r(0.0, 1.0)) / n
        clump = np.sin(s * 39 + phase) + 0.42 * np.cos(s * 71 + 1.52 * phase)
        drift = r(-1.0, 1.0) * (2.27 if fine else 0.94)
        tilt = part * (1.0 - 0.43 * s) + 0.18 * clump
        start = tilt + side * r(-0.16, 0.19) + drift * 0.074
        if sideband:
            # Distribute endpoints by horizontal bearing, including
            # space behind the ear where a straight fan folds in half.
            bearing = np.deg2rad(40.0 + 88.0 * s + 1.1 * clump + drift)
            down = np.deg2rad((21.0 if bob else 12.0) + 2.2 * clump)
            end = side * np.rad2deg(np.arcsin(np.sin(bearing) * np.cos(down)))
            tip = np.rad2deg(np.arctan2(np.sin(down), np.cos(down) * np.cos(bearing)))
            root = 27.0 + 130 * s + drift
            width = r(1.2, 4.65) if fine else r(6.7, 14.3)
        else:
            # Bend away from the part before dropping into the fringe.
            # Neighbouring locks share a curl, with a few crossing strands.
            w = s**0.94
            airy = ease((gap - 3.0) / 16.0)
            separation = airy * (2.56 + 1.2 * clump) * (1.0 - w)
            end = part * (1.0 - w) + side * (w * 59.0 + separation) + curl * 0.23
            root = 28.0 + 97.0 * s + drift + (16 if layer == 2 else 0)
            opening = (gap + 0.2) * np.exp(-s * 6.6)
            tip = brow + opening + 2.54 * clump + 1.21 * drift + 4.0 * s**4 - 4.35
            if layer == 2:
                start = side * (3.8 + 3.2 * s) + tilt
                end = 0.68 * end + side * 3.0
                tip += 8.66
            if layer == 1:
                tip -= r(-3.6, 7.29)
                tip -= 3.22 * (1.0 - s)
                end += r(-4.7, 4.2)
            width = r(0.49, 2.12) if fine else r(4.95, 9.21)
        progress = ease(t)
        a = (
            start
            + (end - start) * progress
            + hair.bundle * (1.74 * clump + side * 1.73)
        )
        a += drift * hair.bundle + drift * t
        if not sideband:
            a += hair.bundle * (side * (1.0 + 4.17 * airy) * (1.0 - s) + curl * 0.81)
            a += clump * (np.sin(6.88 * t) * 1.2 + 0.84 * t)
            a += np.sin(t * np.pi * 1.39) * side * drift * 0.92
            a += np.sin(t * np.pi * 0.79 + 1.1 * phase) * t * (2.2 * clump + drift)
            a -= curl * 0.41 * t
        else:
            a += hair.bundle * (1.6 + 2.1 * s) * side
        e = root + (tip - root) * (t + 0.015 * hair.bundle)
        radial = directions(a, e)
        skin = map_coordinates(
            hair.skin,
            np.stack([np.maximum(e, 2.0) + 38, a + 90]),
            mode="nearest",
            order=1,
        )
        height = volume + 2.41 * clump + drift * 0.72 + fine * 1.82
        crest = height * np.sin(np.pi * (0.145 + 0.68 * t))
        crest += 3.16 * np.sin(5.13 * t + clump + phase) * hair.bundle
        depth = skin + crest - (4.88 + fine) * (1.0 - t) ** 7
        if layer == 2:
            depth = skin + 2.1 + 4.2 * hair.bundle + 0.47 * clump
        if layer == 1:
            depth += 3.2 + 2.5 * np.cos(7.42 * t + clump + 2.63 * phase) * hair.bundle
        if sideband:
            depth += (
                (5.8 if bob else 0.5) * hair.bundle
                + (1.1 if bob else 0.7)
                + (3.2 if bob else -3.3) * t**3
            )
        line = ORIGIN + radial * depth[..., None]
        if sideband:
            vertical = ease((t - 0.25) / 0.75)
            wavelet = np.cos(36.0 * s + phase)
            length = drop + drift * 3.67 + 6.86 * clump
            if bob:
                length += 70.0 + (5.0 if side < 0 else 0.0) + 21.0 * s - 39.0 * s**4
                length += 9.0 * np.sin(8.0 * s + phase) + 5.0 * wavelet
                # The outside lengths comb over the ears, then turn back
                # inward at the tip. Lift the fine layer above the undercoat.
                wave = np.sin(2.1 * phase + 7.2 * s + 4.62 * vertical)
                arch = vertical**2
                line[..., 2] -= length * vertical**1.53
                width1 = 102.0 + 2.5 * s + 1.35 * drift + 2.15 * clump + 2.2 * wave
                keep = np.maximum(
                    0.0, width1 * np.sin(bearing) ** 0.77 - np.abs(line[..., 1])
                )
                line[..., 1] += side * keep * ease((vertical - 0.01) / 0.49)
                line[..., 1] += side * (3.4 * wavelet + 1.9 * wave) * vertical**3.0
                line[..., 1] -= side * (10.0 + 1.35 * clump + 1.8 * s) * vertical**6
                line[..., 0] -= (length * 0.041 + drift + 2.0 * clump) * arch
                line[..., 0] += (
                    4.11 * wave + 2.7 * clump + 5.2 * wavelet
                ) * vertical**1.85
                line[..., 0] += (
                    (5.0 + 0.32 * curl)
                    * np.sin(7.23 * t + phase + 0.3 * side + 5.2 * s)
                    * vertical
                )
                lean = ease((s - 0.32) / 0.41)
                line[..., 0] -= lean * 3.5 * vertical**0.97
                line[..., 1] -= side * lean * (18.0 + 2.0 * wave) * vertical**5.0
                line[..., 1] -= side * ease((s - 0.57) / 0.43) * 29.0 * vertical**2.8
                line[..., 0] += 36.0 * s**3 * vertical**2.65
            else:
                length += 7.0 - 9.0 * s + 5.2 * clump
                line[..., 2] -= length * vertical**2.0
                line[..., 0] -= (4.0 + drift + 1.7 * clump) * vertical**2.0
                line[..., 1] += side * (2.0 + 1.48 * clump) * np.sin(np.pi * vertical)

        norm = line - ORIGIN
        norm[..., 2] = np.maximum(norm[..., 2], -14)
        hair.ribbons(line, unit(norm), width, int(fine), 0.73)
