"""Offline art bake. Input archives are optional for players and UE packaging."""

import argparse
import hashlib
import struct

import cartilage
import dentition
import eyelids
import numpy as np
import partings
from groom import brow_patch, fit_brows, guard_patch, guard_seeds, hair
from landmarks import eye_frame
from materials import (
    ALTERNATE,
    BRISTLE,
    BROW,
    CUTS,
    ENAMEL,
    EYE,
    HAIR,
    INNER,
    LASH,
    NECK,
    ROOT,
    SKIN,
    TONGUE,
    bake_materials,
    texcoords,
)
from PIL import Image
from profiles import DYES, PEOPLE, SKINS, sculpt
from source import Archive, Attachment
from strands import groom_cards
from topology import Patch, normals
from visibility import occlusion

# Keep this layout in sync with CastGeometry.h.
ACTIONS = 6
POS = 50000.0
MOTION = 6400.0
REF = 47


def actions(a):
    def pair(name):
        return a.target(name + "Left") + a.target(name + "Right")

    contact = dentition.lip_contact(a)
    # Shape bases, not canned frame sequences. The runtime blends the six
    # channels throughout conversation, idle movement and portrait photography.
    return [
        0.88 * pair("eyeBlink"),
        0.305 * a.target("jawOpen")
        + 0.40 * pair("mouthLowerDown")
        + 0.43 * pair("mouthUpperUp")
        - contact,
        0.52 * pair("mouthSmile")
        + 0.20 * pair("cheekSquint")
        + 0.12 * pair("mouthDimple")
        + 0.36 * contact,
        0.58 * a.target("mouthPucker") + 0.22 * a.target("mouthFunnel"),
        0.84 * a.target("browInnerUp") + 0.55 * pair("browOuterUp") + 0.13 * pair("eyeWide"),
        # Bilabial consonants roll both edges of the lips inward.
        0.39 * pair("mouthPress")
        + 0.14 * a.target("mouthRollUpper")
        + 0.19 * a.target("mouthRollLower")
        + 0.045 * a.target("mouthClose")
        + 0.26 * contact,
    ]


def rig(a, cage, look):
    eye, scale = eye_frame(a, cage, look)

    def convert(points):
        return (points - eye)[:, [2, 0, 1]] * scale + (0.075, 0.0, 0.035)

    return convert


def skin_patch(a):
    quads = np.array(a.groups["body"])
    quads = quads[(a.base[quads[:, :, 0], 1] > 5.90).all(1)]
    uv = a.uv[quads[:, :, 1]].mean(1)
    kind = np.where(
        uv[:, 0] < 0.55,
        np.where(uv[:, 1] > 0.86, NECK, INNER),
        np.where(uv[:, 1] < 0.14, INNER, SKIN),
    )
    return Patch(quads, a.uv, kind, subdivide=True)


def accessory(a, path, mat, high=False, index=0):
    part = Attachment(a, path)
    q = part.quads
    if mat == EYE:
        # Drop the transparent overlay. The runtime shades the corneal film
        # and its reflection on the eye itself, including when the gaze shifts.
        uv = part.uv[q[:, :, 1]].mean(1)
        q = q[(uv[:, 0] < 0.82) | (uv[:, 1] > 0.18)]
    patch = Patch(q, part.uv, mat, high, mat != TONGUE)
    patch.slot = index
    return patch, part.fit


def assemble(group, members, convert, pieces, poses, shapes, alpha=None):
    attrs, motions, surfaces, coarse = [], [], [], []
    coords = {i: [] for i in members}
    n = 0
    skin = pieces[0][0]
    for piece, fit in pieces:
        count = len(piece.kind)
        fields = np.zeros(
            count,
            dtype=[("st", "<u2", 2), ("weld", "<u2"), ("kind", "u1"), ("ao", "u1")],
        )
        for mat in np.unique(piece.kind):
            mask = piece.kind == mat
            st = texcoords(mat, piece.coords[mask], getattr(piece, "slot", 0))
            fields["st"][mask] = np.rint(st * 65535)
        fields["kind"] = piece.kind
        fields["weld"] = piece.weld + n
        fields["ao"] = guard_seeds(piece) if BRISTLE in piece.kind else 255

        def project(i, shape, which=-1, piece=piece, fit=fit):
            if ENAMEL in piece.kind:
                return fit(members[i], convert[i], PEOPLE[i], which == 1)
            if LASH in piece.kind:
                return fit(skin, convert[i](skin.points(shape)), PEOPLE[i], which == 0)
            if BRISTLE in piece.kind:
                return fit(skin, convert[i](skin.points(shape)), PEOPLE[i], which == 4)
            if BROW in piece.kind:
                face = convert[i](skin.points(shape))
                return fit_brows(piece, skin, face, PEOPLE[i], which == 4)
            return convert[i](piece.points(fit(shape)))

        for i, shape in members.items():
            points = project(i, shape)
            if group:
                points = hair(points, group - 1)
            coords[i].append(points[piece.source])
        if not group:
            base = members[REF]
            p = project(REF, base)
            norm = normals(p, piece.tri)
            deltas = np.zeros((count, ACTIONS, 6), dtype="i1")
            for j, delta in enumerate(poses):
                to = project(REF, base + delta, j)
                move = (to - p) * MOTION
                dnormal = (normals(to, piece.tri) - norm) * 63
                packed = np.column_stack([move, dnormal])[piece.source]
                deltas[:, j] = np.rint(packed).clip(-127, 127)
            motions.append(deltas)
        attrs.append(fields)
        surfaces.append(piece.near + n)
        coarse.append(piece.far + n)
        n += count

    if group:
        coverage = []
        # Add the same card topology to every face using this cut. Keep
        # the fine wisps out of the street index buffers.
        for i, arrays in coords.items():
            locks, uv, detail, street = groom_cards(
                (arrays[0], surfaces[0], attrs[0]), group - 1, i, shapes[i][0], alpha
            )
            arrays.append(locks)
            coverage.append(partings.pigment_mask(shapes[i][0], np.vstack(arrays)))
        fields = np.zeros(len(locks), dtype=attrs[0].dtype)
        fields["st"] = np.rint(uv * (65535.0 / 4096.0))
        fields["kind"] = HAIR
        fields["weld"] = np.arange(len(locks)) + n
        fields["ao"] = 255
        attrs.append(fields)
        surfaces.append(detail + n)
        coarse.append(street + n)
        n += len(locks)
    assert n < 65536
    near = np.vstack(surfaces).astype("<u2")
    street = np.vstack(coarse).astype("<u2")
    print(
        f"  Group {group}: {len(members)} shapes, {n} vertices, {len(near)} / {len(street)} triangles"
    )
    yield struct.pack("<5I", group, n, near.size, street.size, len(members))
    attributes = np.concatenate(attrs)
    if group:
        attributes["ao"] = np.rint(255 * np.mean(coverage, axis=0))
    yield attributes.tobytes()
    if motions:
        yield np.concatenate(motions).tobytes()
    yield near.tobytes()
    yield street.tobytes()
    for i, arrays in coords.items():
        profile = PEOPLE[i]
        p = np.rint(np.vstack(arrays) * POS)
        assert np.isfinite(p).all() and np.abs(p).max() <= 32767
        yield struct.pack(
            "<IBBBBII",
            i,
            profile.material,
            profile.brow,
            profile.cut,
            0,
            SKINS[profile.skin],
            DYES[profile.dye],
        )
        yield p.astype("<i2").tobytes()
        per_vertex = np.full(len(p), 255, "u1")
        binding = shapes.setdefault(i, [None] * 4)
        slot = int(group != 0)
        binding[slot] = (p / POS, near, attributes)
        binding[slot + 2] = per_vertex
        yield per_vertex


def sculpt_features(archive, cage, skin, convert, look):
    eyelids.open_rim(archive, cage, convert, skin)
    eyelids.sculpt_rim(cage, convert, skin, look)
    cartilage.sculpt(archive, cage, skin, look)


def write_cast(folder, head, styles, blink):
    """Separate high-detail hairstyles from the face and animation streams."""
    # If a running game reloads between writes, the shared generation tag
    # rejects the mismatched pair before any of the live actors are replaced.
    tag = hashlib.sha256(styles).digest()[:16]
    (folder / "Hair.bin").write_bytes(struct.pack("<4sI", b"SPG1", len(CUTS)) + tag + styles)
    header = struct.pack("<4sI", b"SPH5", len(CUTS) + 1)
    (folder / "Heads.bin").write_bytes(header + head + tag + blink)


def bake(archive, rays):
    members = {i: sculpt(archive, look) for i, look in PEOPLE.items()}
    rigging = {i: rig(archive, shape, PEOPLE[i]) for i, shape in members.items()}
    skin = skin_patch(archive)
    for key, cage in members.items():
        sculpt_features(archive, cage, skin, rigging[key], PEOPLE[key])
    poses = actions(archive)
    shapes = {}
    parts = [
        (skin, lambda p: p),
        accessory(archive, "eyes/high-poly", EYE, high=True),
        brow_patch(),
        eyelids.patch(),
        guard_patch(),
        dentition.arches(archive),
        accessory(archive, "tongue/tongue01", TONGUE, high=True),
    ]
    head = list(assemble(0, members, rigging, parts, poses, shapes))
    grooms = []
    total = sum(len(q.kind) for q, _ in parts[:4])
    channels = {}
    for key, rest in members.items():
        shut = eyelids.close(rest, poses[0], rigging[key])
        channels[key] = eyelids.channel(
            parts[0], parts[3], rest, shut, rigging[key], total, MOTION, PEOPLE[key]
        )
    alpha = np.asarray(Image.open(ROOT / "Art/Cast/Portrait.png").getchannel("A"))
    for i, name in enumerate(CUTS):
        style = ALTERNATE[i][0] if i in ALTERNATE else name
        hair = accessory(archive, "hair/" + style, HAIR, high=True, index=i)
        styles = {k: p for k, p in members.items() if PEOPLE[k].cut == i}
        assert styles
        grooms.extend(assemble(1 + i, styles, rigging, [hair], [], shapes, alpha))
    if rays:
        occlusion(shapes, rays)
    for key, (_, _, face_ao, _) in shapes.items():
        cartilage.lining(skin, face_ao, PEOPLE[key])
    write_cast(
        ROOT / "Content/Seoul/Cast", b"".join(head), b"".join(grooms), eyelids.pack(channels)
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", help="Folder containing the original CC0 ZIP files")
    parser.add_argument("--mesh-only", action="store_true")
    parser.add_argument("--rays", type=int, default=96, help="0 for a geometry preview")
    opts = parser.parse_args()
    source = Archive(opts.folder)
    if not opts.mesh_only:
        bake_materials(source)
    bake(source, opts.rays)
