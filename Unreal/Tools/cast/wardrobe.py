"""Bind fully clothed street silhouettes to the existing metre-scale animation rig."""

import argparse
import json
import struct
from io import BytesIO
from itertools import pairwise

import numpy as np
import outerwear
import streetwear
from materials import ROOT
from PIL import Image, ImageDraw, ImageFilter
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import connected_components
from source import Archive, Attachment
from topology import Patch, normals
from visibility import visibility

# X points forward. Each side has thigh, calf, shoe, upper arm, forearm.
# Corresponding joint names and neutral bind locations live in Wardrobe.h.
JOINTS = 12
COATS = [
    "male_casualsuit01",
    "male_casualsuit05",
    "male_casualsuit03",
    "male_elegantsuit01",
]
SHOES = ["shoes05", "shoes04", "shoes01", "shoes02"]
CLOTH, SOLE, SKIN, KNIT = range(4)
CUTS = len(COATS) + 4
FITS = CUTS * 2
ATLAS = 4096
POSITION = 16000
TILE = 1792


def swatch(style, shoe):
    if shoe:
        return 3584, style * 1024, 512
    return TILE * (style % 2), TILE * (style // 2), TILE


def tailor(image, style, a, fit):
    # Replace the scarlet stripe on both cuts of the original shirt with
    # low-contrast yarn. Use the actual UV coverage to avoid the denim.
    mesh, points, _, tex = fit.clothing(a, style, False)
    panel = cloth_panels(mesh, points, style)
    mask = Image.new("L", image.size)
    draw = ImageDraw.Draw(mask)
    x, y, _ = swatch(style, False)
    xy = np.rint(tex * ATLAS - (x + 4, y + 4)).astype(int)
    face = mesh.far
    for tri in xy[face[abs(panel[face[:, 0]] - (0.12 if style == 1 else 1.0)) < 0.01]]:
        draw.polygon(tri.ravel().tolist(), fill=255)
    rgb = np.asarray(image, dtype=np.float32)
    tone = 1.0 + 0.23 * np.tanh((rgb[:, :, 0] - 31.0) / 51.0)
    # Pearl snaps are distinct even in low light.
    tone += 1.7 * np.clip((rgb[:, :, 1] - 144.0) / 86.0, 0.0, 1.0)
    tint = (42, 49, 54) if style == 1 else (67, 71, 77)
    shirt = Image.fromarray((tone[:, :, None] * tint).clip(0, 255).astype("u1"))
    return Image.composite(shirt, image, mask.filter(ImageFilter.MaxFilter(7)))


def fabrics(a, rig):
    # Keep the original fine fabric normal maps independent of pigmentation.
    diffuse = Image.new("RGB", (ATLAS, ATLAS), (48, 55, 68))
    relief = Image.new("RGB", (ATLAS, ATLAS), (128, 128, 255))
    for shoe, items in enumerate([COATS, SHOES]):
        for j, name in enumerate(items):
            x, y, size = swatch(j, shoe)
            path = f"clothes/{name}/{name}_"

            def image(key, path=path, size=size):
                src = Image.open(BytesIO(a.data(path + key + ".png")))
                return src.convert("RGB").resize(
                    (size - 8, size - 8), Image.Resampling.LANCZOS
                )

            color = np.asarray(image("diffuse"), float)
            if path + "ao.png" in a.assets.NameToInfo:
                occ = np.asarray(image("ao").convert("L"), float) / 255.0
                color *= 0.54 + 0.46 * occ[:, :, None]
            painted = Image.fromarray(color.clip(0, 255).astype("u1"))
            if not shoe and j in (1, 2):
                painted = tailor(painted, j, a, rig)
            diffuse.paste(painted, (x + 4, y + 4))
            if path + "normal.png" in a.assets.NameToInfo:
                relief.paste(image("normal"), (x + 4, y + 4))
    streetwear.atlas(diffuse)
    outerwear.atlas(diffuse, relief)
    diffuse.save(ROOT / "Art/Cast/Cloth.png")
    relief.save(ROOT / "Art/Cast/ClothNormal.png")


def unit(v):
    return v / max(np.linalg.norm(v), 1.0e-12)


def align(vector, direction):
    a = unit(vector)
    b = unit(direction)
    x, y, z = np.cross(a, b)
    skew = np.array([[0.0, -z, y], [z, 0.0, -x], [-y, x, 0.0]])
    return np.eye(3) + skew + (skew @ skew) / (1 + np.dot(a, b))


def source_weights(a, fingers=False):
    pack = a.archives["mpfb"]
    path = next(
        p for p in pack.namelist() if p.endswith("/standard/weights.game_engine.json")
    )
    raw = json.loads(pack.read(path))
    assert raw["license"] == "CC0"
    names = ["thumb", "index", "middle", "ring", "pinky"]
    weights = np.zeros((len(a.base), JOINTS + (32 if fingers else 0)))
    for key, entries in raw["weights"].items():
        if not entries:
            continue
        bone = 1
        if key == "pelvis":
            bone = 0
        elif key.endswith(("_r", "_l")) and not key.startswith("clavicle"):
            # MakeHuman names the subject's left. Source lateral +X is
            # local +Y after conversion, corresponding to the game's R side.
            bone = 2 if key.endswith("_r") else 7
            bone += {"thigh": 0, "calf": 1, "foot": 2, "ball": 2, "upperarm": 3}.get(
                key.split("_")[0], 4
            )
            if fingers:
                first = JOINTS if key.endswith("_r") else JOINTS + 16
                name, part, *_ = key.split("_")
                if name == "hand":
                    bone = first
                elif name in names:
                    bone = first + 3 * names.index(name) + int(part)
        indices, values = np.array(entries).T
        weights[indices.astype(int), bone] += values
    assert np.abs(weights.sum(1) - 1.0).max() < 0.001
    return weights


def hand_space(points, slim):
    """Settle the palm into the tailored cuff without shrinking fingertips."""
    sign = np.sign(points[:, 1])
    y = points[:, 1] * sign - (0.219 if slim else 0.235)
    x = points[:, 0] - 0.006
    t = np.clip((0.887 - points[:, 2]) / 0.098, 0.0, 1.0)
    t = t * t * (3 - 2 * t)
    angle = t * 0.47
    p = points.copy()
    p[:, 0] = 0.006 + x * np.cos(angle) - y * np.sin(angle) - 0.014 * t
    p[:, 1] += sign * (y * (np.cos(angle) - 1) + x * np.sin(angle) + 0.022 * t)
    p[:, 2] += (0.868 - points[:, 2]).clip(0) * 0.054
    return p


def open_hand(points, skin, bones, side, slim):
    """Uncurl the source pose one link at a time. The same bone lengths
    determine the runtime grip, so closing a hand cannot shorten a finger."""
    sign = 2 * side - 1
    straight = hand_space(bones.reshape(-1, 3), slim).reshape(5, 4, 3)
    rest = straight.copy()
    shift = np.zeros_like(points)
    start = JOINTS + side * 16 + 1
    for digit, chain in enumerate(rest):
        for k, (p, q) in enumerate(pairwise(chain)):
            idx = start + 3 * digit + k
            keep = skin[:, idx] > 0
            if digit == 0:
                direction = [
                    (0.46, -0.78, -0.55),
                    (0.24, -0.7, -0.72),
                    (-0.04, -0.598, -0.816),
                ][k]
            else:
                # A little natural flex remains at rest, increasing towards the small finger.
                inset = [0.062, 0.087, 0.12][k] + digit * 0.021
                direction = (0.16 * inset, -inset, -1.0)
            axis = unit(np.asarray(direction) * [1, sign, 1])
            a = straight[digit, k]
            straight[digit, k + 1] = a + axis * np.linalg.norm(q - p)
            move = (points[keep] - p) @ align(q - p, axis).T + a
            shift[keep] += (move - points[keep]) * skin[keep, idx, None]
    return straight, shift


class Fit:
    def __init__(self, a, weights, slim):
        self.weights = weights
        self.slim = slim
        self.cage = a.morph("female" if slim else "male", "young")
        self.scale = 0.113 if slim else 0.107
        self.limbs = []
        self.arms = []
        self.glove = source_weights(a, fingers=True)
        self.knuckles = np.empty((2, 16, 3))
        self.legs = []

        def anchor(name):
            return self.cage[a.group("joint-" + name)].mean(0)[[2, 0, 1]]

        self.pelvis = anchor("pelvis")
        self.shoulder = anchor("l-shoulder")
        for sign, prefix in [(-1, "r-"), (1, "l-")]:
            thigh, knee, ankle, shoulder, elbow, wrist = [
                anchor(prefix + key)
                for key in ["upper-leg", "knee", "ankle", "shoulder", "elbow", "hand"]
            ]
            self.arms.append((elbow, wrist))
            self.legs.append(ankle)
            hip = np.array([0, 0.092 * sign, 0.946])
            joint = np.array([0.012, 0.092 * sign, 0.514])
            foot = np.array([-0.007, 0.092 * sign, 0.099])
            arm = np.array([0.01, (0.171 if slim else 0.19) * sign, 1.39])
            forearm = np.array([0.006, (0.215 if slim else 0.228) * sign, 1.128])
            palm = np.array([0.006, (0.219 if slim else 0.235) * sign, 0.88])
            for start, end, target, tip in [
                (thigh, knee, hip, joint),
                (knee, ankle, joint, foot),
                (ankle, ankle + [1, 0, 0], foot, foot + [self.scale, 0, 0]),
                (shoulder, elbow, arm, forearm),
                (elbow, wrist, forearm, palm),
            ]:
                bone = end - start
                axis = unit(bone)
                along = np.linalg.norm(tip - target) / np.linalg.norm(bone)
                stretch = self.scale * np.eye(3) + (along - self.scale) * np.outer(
                    axis, axis
                )
                self.limbs.append((start, target, align(bone, tip - target) @ stretch))

    def bind(self, points, w):
        # Rest pose skinning removes the source model's bend at the elbow.
        src = points[:, [2, 0, 1]]
        offset = src - self.pelvis
        share = offset[:, 2] / (self.shoulder[2] - self.pelvis[2])
        centre = np.column_stack(
            [
                0.004
                + share * 0.006
                + (offset[:, 0] - (self.shoulder[0] - self.pelvis[0]) * share)
                * self.scale,
                offset[:, 1] * self.scale,
                0.949 + share * 0.441,
            ]
        )
        out = centre * w[:, :2].sum(1)[:, None]
        for index, (start, target, transform) in enumerate(self.limbs, 2):
            out += ((src - start) @ transform.T + target) * w[:, index, None]
        return out

    def clothing(self, a, style, boot):
        identifier = (SHOES if boot else COATS)[style]
        asset = Attachment(a, "clothes/" + identifier)
        mesh = Patch(asset.quads, asset.uv, SOLE if boot else CLOTH, True)
        nodes = asset.fit(self.cage)
        weights = (
            (self.weights[asset.indices] * asset.weight[:, :, None])
            .sum(1)
            .clip(0.0, 1.0)
        )
        weights /= weights.sum(1, keepdims=True).clip(0.00001)
        if boot:
            weights[:] = 0
            weights[np.arange(len(nodes)), np.where(nodes[:, 0] < 0, 4, 9)] = 1.0
        points = self.bind(nodes, weights)
        if boot:
            points[:, 2] -= points[:, 2].min() + 0.018
        geom = mesh.points(points)
        tex = mesh.coords * (1.0, -1.0) + (0.0, 1.0)
        x, y, width = swatch(style, boot)
        tex = (tex.clip(0, 1) * (width - 8) + (x + 4, y + 4)) / ATLAS
        return mesh, geom, mesh.points(weights), tex

    def hands(self, a):
        quads = np.array(a.groups["body"])
        mask = np.zeros(len(self.cage), bool)
        for i, (elbow, wrist) in enumerate(self.arms):
            offset = self.cage[:, [2, 0, 1]] - wrist
            finger = offset @ unit(wrist - elbow) > -0.74
            mask |= finger & (self.weights[:, 6 + i * 5] > 0.95)
        faces = quads[mask[quads[:, :, 0]].all(1)]
        mesh = Patch(faces, a.uv, SKIN, True)
        pts = self.bind(self.cage, self.weights)
        grip = hand_space(mesh.points(pts), self.slim)
        skin = mesh.points(self.glove)
        offset = np.zeros_like(grip)
        along = np.zeros(len(grip))
        nails = np.zeros(len(grip))
        nearest = np.full(len(grip), 1.0e5)
        for side, prefix in enumerate(["r", "l"]):
            finger = np.array(
                [
                    self.cage[a.group(f"joint-{prefix}-finger-{i}-{k}")].mean(0)
                    for i in range(1, 6)
                    for k in range(1, 5)
                ]
            )
            coeff = np.zeros((len(finger), JOINTS))
            coeff[:, 6 + side * 5] = 1.0
            source = self.bind(finger, coeff).reshape(5, 4, 3)
            bones, shift = open_hand(grip, skin, source, side, self.slim)
            offset += shift
            self.knuckles[side, 0] = (
                0.006,
                (side * 2 - 1) * (0.219 if self.slim else 0.235),
                0.877,
            )
            self.knuckles[side, 1:] = bones[:, :3].reshape(-1, 3)
            points = grip + shift
            for i, chain in enumerate(bones):
                for k, (p, q) in enumerate(pairwise(chain)):
                    t = np.clip(
                        ((points - p) @ (q - p)) / np.dot(q - p, q - p),
                        -1.0 if k == 0 else 0.0,
                        1.14,
                    )
                    delta = points - (p + (q - p) * t[:, None])
                    d = np.linalg.norm(delta, axis=1)
                    mask = d < nearest
                    nearest[mask] = d[mask]
                    along[mask] = (k + t[mask] + 1.0) / 4.14
                    if k == 2:
                        normal = (
                            np.array([-0.12, side * 2 - 1, 0.0])
                            if i
                            else np.array([1.0, 0.0, 0.0])
                        )
                        shell = np.maximum(np.linalg.norm(delta, axis=1), 0.0001)
                        across = np.abs(delta @ unit(np.cross(normal, q - p)))
                        plate = np.minimum(
                            delta @ normal / shell,
                            1.0 - 0.46 * (across / (0.006 if i else 0.008)) ** 2,
                        )
                        nails[mask] = np.clip((plate[mask] - 0.32) * 1.48, 0.0, 1.0)
        return (
            mesh,
            grip + offset,
            skin,
            np.stack([along, nails], axis=1)[mesh.source],
        )

    def collar(self):
        # Rib-knit undershirt. The closed neckline remains under the moving
        # neck even with a low, open jacket, a greeting or a head turn.
        rings = [
            (1.29, 0.042, 0.048, 0.006),
            (1.36, 0.046, 0.054, 0.004),
            (1.411, 0.048, 0.059, 0.004),
            (1.44, 0.05, 0.061, 0.004),
            (1.46, 0.055, 0.062, 0.003),
            (1.469, 0.055, 0.061, 0.003),
            (1.471, 0.052, 0.060, 0.003),
            (1.472, 0.047, 0.053, 0.003),
            (1.454, 0.031, 0.040, 0.003),
        ]
        n = 40
        angle = np.arange(n) * 2 * np.pi / n
        pts = np.vstack(
            [
                np.c_[x + r * np.cos(angle), w * np.sin(angle), np.full(n, z)]
                for z, r, w, x in rings
            ]
        )
        grid = np.arange(len(pts)).reshape(-1, n)
        faces = np.stack(
            [grid[:-1], np.roll(grid[:-1], -1, 1), np.roll(grid[1:], -1, 1), grid[1:]],
            axis=2,
        )
        faces = faces.reshape(-1, 4)
        mesh = Patch(np.stack([faces, faces], axis=2), np.zeros((len(pts), 2)), KNIT)
        weights = np.zeros((len(pts), JOINTS))
        weights[:, 1] = 1.0
        return mesh, pts, weights, mesh.coords


def cloth_panels(mesh, points, style):
    # UV islands isolate the tucked shirt from jeans even where they
    # share geometry at the belt. Keep the lining of the coat undyed.
    tri = mesh.near if style == 0 else mesh.tri
    n = len(mesh.source) if style == 0 else len(points)
    i, j = tri.ravel(), np.roll(tri, 1, axis=1).ravel()
    count, label = connected_components(
        csr_matrix((np.ones(len(i)), (i, j)), shape=(n, n)), directed=False
    )
    if style != 0:
        label = label[mesh.source]
    panels = np.zeros(len(label))
    for k in range(count):
        mask = label == k
        z = points[mesh.source[mask], 2]
        if z.max() < 1.21:
            continue
        panels[mask] = 0.12 if style == 1 and 0.89 < z.min() < 1.0 else 1.0
    return panels


def encode(fit, style, a, rays):
    extra = style >= len(COATS)
    cut = style - len(COATS)
    trousers = (2, 1, 3, 1)[cut] if extra else style
    shoe = (0, 2, 1, 3)[cut] if extra else style
    batches = [
        fit.clothing(a, trousers, False),
        fit.clothing(a, shoe, True),
        fit.hands(a),
        fit.collar(),
    ]
    pos, uv, normal, mat, weights, near, far = [], [], [], [], [], [], []
    total = 0
    cover = []
    for idx, (mesh, p, w, tex) in enumerate(batches):
        v = p[mesh.source]
        dye = cloth_panels(mesh, p, trousers) if idx == 0 else np.zeros(len(v))
        mask = dye < 0.01 if extra and idx == 0 else np.ones(len(v), bool)
        if extra and idx == 0:
            # Take in the hidden waistband under the closer-fitting uppers.
            # The shared trousers include pleats/belt loops above the hips.
            # Keep the visible thighs unchanged, including the hem overlap.
            take = outerwear.ease((p[:, 2] - 0.834) / 0.14)
            p[:, :2] *= 1.0 - (0.222 if fit.slim else 0.146) * take[:, None]
            v = p[mesh.source]
        # The trouser panel is a separate island with independent UVs.
        # Remap both LODs after removing the original shirt.
        addresses = np.cumsum(mask, dtype=np.int64) - 1
        for target, tri in [(near, mesh.near), (far, mesh.far)]:
            inside = mask[tri]
            assert np.all(inside == inside[:, :1])
            target.append(addresses[tri[inside[:, 0]]] + total)
        pos.append(v[mask])
        normal.append(normals(p, mesh.tri)[mesh.source][mask])
        weights.append(w[mesh.source][mask])
        uv.append(tex[mask])
        mat.append(mesh.kind[mask])
        cover.append(dye[mask])
        total += mask.sum()
    if extra:
        block = outerwear.Tailor(fit.slim, cut).make()
        for dest, src in zip(
            [pos, normal, uv, mat, weights, near, far, cover], block, strict=True
        ):
            dest.append(src + total if dest is near or dest is far else src)
    # The prosthesis is an optional shell. Keep it outside the common
    # occlusion solve so switching to a natural arm leaves no dark imprint.
    p = np.vstack(pos)
    n = np.vstack(normal)
    kind = np.concatenate(mat)
    # Keep the fingers on their source skin weights. The tailoring and
    # props continue to use the original twelve garment bones.
    w = np.vstack([np.pad(x, ((0, 0), (0, JOINTS + 32 - x.shape[1]))) for x in weights])
    detail = np.vstack(near)
    street = np.vstack(far)
    key = style * 2 + int(fit.slim)
    jacket = np.concatenate(cover)
    records = [
        pack(
            key,
            p,
            n,
            np.vstack(uv),
            kind,
            w,
            detail,
            street,
            rays,
            jacket,
            sleeve=streetwear.prosthesis(fit.slim, 1 if extra else style),
        )
    ]
    # Webbing must pass over stitched labels as well as the base coat.
    surface = kind[detail[:, 0]]
    shell = streetwear.Shell(p, detail[(surface == CLOTH) | (surface == streetwear.PRINT)])
    for kit in range(1, streetwear.VEST + 1):
        gear = streetwear.Gear(shell).finish(kit)
        records.append(pack(key + kit * FITS, *gear, rays, occluder=(p, detail)))
    return records


def pack(
    key, p, n, uv, kind, w, detail, street, rays, jacket=0.0, occluder=None, sleeve=None
):
    total = len(p)
    assert total < 65536 and np.isfinite(p).all() and np.max(np.abs(p)) < 2.0
    points, tri = p, detail
    if occluder is not None:
        points = np.vstack([p, occluder[0]])
        tri = np.vstack([detail, occluder[1] + total])
    ao = (
        visibility(points, n, tri, np.arange(total), rays, 0.105)[:total]
        if rays
        else np.ones(total)
    )
    if sleeve is not None:
        sp, sn, st, sd, sf = sleeve
        socket = np.zeros((len(sp), w.shape[1]))
        socket[:, 6] = 1.0
        p, n, uv, w = (
            np.vstack([l, r]) for l, r in [(p, sp), (n, sn), (uv, st), (w, socket)]
        )
        kind = np.r_[kind, np.full(len(sp), 8)]
        ao = np.r_[ao, np.full(len(sp), 0.88)]
        jacket = np.r_[jacket, np.zeros(len(sp))]
        detail, street = (
            np.vstack([detail, sd + total]),
            np.vstack([street, sf + total]),
        )
        total = len(p)
        assert total < 65536
    bones = np.argsort(-w, axis=1)[:, :4]
    score = np.take_along_axis(w, bones, axis=1)
    packed = np.rint(255 * score / score.sum(1)[:, None]).astype(int)
    packed[:, 0] += 255 - packed.sum(1)
    assert np.all(packed >= 0) and np.all(packed <= 255)
    values = np.zeros(
        total,
        dtype=[
            ("p", "<i2", 3),
            ("n", "<i2", 3),
            ("uv", "<u2", 2),
            ("bone", "u1", 4),
            ("amount", "u1", 4),
            ("kind", "u1"),
            ("shade", "u1"),
            ("dye", "u1"),
            ("pad", "u1"),
        ],
    )
    values["p"] = np.rint(p * POSITION)
    values["n"] = np.rint(n * 32767)
    values["uv"] = np.rint(np.vstack(uv) * 65535)
    values["bone"] = np.where(packed > 0, bones, 0)
    values["amount"] = packed
    values["kind"] = kind
    values["shade"] = np.rint((0.26 + 0.74 * ao) * 255)
    values["dye"] = np.rint(np.clip(jacket, 0, 1) * 255)
    if key < FITS:
        print(
            key,
            total,
            "vertices",
            len(detail),
            len(street),
            "triangles",
            p.min(0).round(3),
            p.max(0).round(3),
            flush=True,
        )
    return b"".join(
        [
            struct.pack("<4I", key, total, detail.size, street.size),
            values.tobytes(),
            detail.astype("<u2").tobytes(),
            street.astype("<u2").tobytes(),
        ]
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder")
    parser.add_argument("--mesh-only", action="store_true")
    parser.add_argument("--rays", type=int, default=64)
    args = parser.parse_args()
    archive = Archive(args.folder)
    rigs = [Fit(archive, source_weights(archive), slim) for slim in [False, True]]
    if not args.mesh_only:
        fabrics(archive, rigs[0])
    count = FITS * (streetwear.VEST + 1)
    records = [struct.pack("<4sI", b"SPW3", count)]
    wardrobes = [
        encode(rig, style, archive, args.rays) for style in range(CUTS) for rig in rigs
    ]
    for row in zip(*wardrobes, strict=True):
        records.extend(row)
    for rig in rigs:
        records.append(np.rint(rig.knuckles * POSITION).astype("<i2").tobytes())
    (ROOT / "Content/Seoul/Cast/Wardrobe.bin").write_bytes(b"".join(records))
