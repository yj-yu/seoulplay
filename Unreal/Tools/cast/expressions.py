"""Fit five expression targets to the shipped cast topology.

Run after bake.py. Only uses the same pinned CC0 source data as Heads.bin.
The output stores sparse motion and normal changes, never a person's state.
"""

import argparse
import struct

import bake
import eyelids
import numpy as np
from groom import brow_patch, fit_brows, fit_guards, guard_patch
from materials import ROOT
from scipy.spatial import cKDTree
from source import Archive
from topology import normals


def actions(a):
    def both(name):
        return a.target(name + "Left") + a.target(name + "Right")

    # Inner brow compression, distress, raised cheeks, lip depressors and
    # dimples. Absolute corner displacement stays independent of jaw opening.
    return [
        0.75 * both("browDown") + 0.15 * both("noseSneer"),
        1.06 * a.target("browInnerUp")
        - 0.43 * both("browOuterUp")
        + 0.17 * both("browDown"),
        0.62 * both("eyeSquint")
        + 0.44 * both("cheekSquint")
        + 0.09 * both("noseSneer"),
        0.9 * both("mouthFrown")
        + 0.21 * a.target("mouthShrugLower")
        + 0.13 * both("mouthStretch"),
        0.59 * both("mouthDimple") + 0.21 * both("mouthSmile"),
    ]


def follow(face, nodes):
    # The hair roots use independent charts. Bind to the nearby facial
    # surface at rest so the hairs move with the animated brow ridge.
    distance, index = cKDTree(face).query(nodes, k=8)
    strength = 1 / (distance**2 + 0.0012**2)
    strength /= strength.sum(axis=1, keepdims=True)

    def project(delta):
        return nodes + np.einsum("ij,ijk->ik", strength, delta[index])

    return project


def pack(patch, poses):
    rest = poses[0]
    normal = normals(rest, patch.tri)
    channels = []
    for pose in poses[1:]:
        move = (pose - rest) * bake.MOTION
        tilt = (normals(pose, patch.tri) - normal) * 63
        channels.append(np.column_stack([move, tilt])[patch.source])
    return np.rint(np.stack(channels, axis=1)).clip(-127, 127).astype("i1")


def generate(archive):
    look = bake.PEOPLE[bake.REF]
    base = bake.sculpt(archive, look)
    rig = bake.rig(archive, base, look)
    skin = bake.skin_patch(archive)
    bake.sculpt_features(archive, base, skin, rig, look)
    axes = actions(archive)
    face = rig(skin.points(base))
    frames = [face] + [rig(skin.points(base + axis)) for axis in axes]
    brow, _ = brow_patch()
    lashes, fit_lash = eyelids.patch()
    guards, _ = guard_patch()
    follow_brow = follow(face, fit_brows(brow, skin, face, look, False))
    follow_guards = follow(face, fit_guards(skin, face, look, False))
    # Never displace the globe, teeth, cavity floor or tongue with the cheeks.
    rigged = {
        bake.SKIN: (skin, frames),
        bake.BROW: (brow, [follow_brow(p - face) for p in frames]),
        bake.LASH: (lashes, [fit_lash(skin, p, look, False) for p in frames]),
        bake.BRISTLE: (guards, [follow_guards(p - face) for p in frames]),
    }
    folder = ROOT / "Content/Seoul/Cast"
    with (folder / "Heads.bin").open("rb") as file:
        tag, _, group, n, *_ = struct.unpack("<4s6I", file.read(28))
        assert tag in (b"SPH4", b"SPH5") and group == 0 and n <= 65535
        corners = file.read(n * 8)
    table = np.frombuffer(corners, "u1").reshape(-1, 8)
    deltas = np.zeros((n, len(axes), 6), dtype="i1")
    for key, (part, poses) in rigged.items():
        start = (
            np.flatnonzero(table[:, 6] == key)[0] - np.flatnonzero(part.kind == key)[0]
        )
        section = slice(start, start + len(part.kind))
        assert np.array_equal(part.kind, table[section, 6])
        weld = np.frombuffer(corners, "<u2").reshape(-1, 4)[section, 2]
        assert np.array_equal(part.weld + start, weld)
        deltas[section] = pack(part, poses)
    indices = np.flatnonzero(deltas.any(axis=(1, 2)))
    signature = 2166136261
    for octet in corners:
        signature = ((signature ^ octet) * 16777619) & 0xFFFFFFFF
    with (folder / "Expressions.bin").open("wb") as file:
        file.write(struct.pack("<4s4I", b"SPX1", n, len(axes), len(indices), signature))
        file.write(indices.astype("<u2").tobytes())
        file.write(deltas[indices].tobytes())
    print(len(indices), "affected vertices on", n, "corners")
    print(
        "peak movement in mm",
        np.linalg.norm(deltas[:, :, :3], axis=2).max(0) * 1000 / bake.MOTION,
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder")
    generate(Archive(parser.parse_args().folder))
