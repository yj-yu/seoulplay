"""Bake short-range hemispherical visibility, including the actor's own hair.

The offline rays sample the final mesh with a cosine distribution. World
lighting, specular, motion and long shadows are still evaluated per frame.
"""

import numpy as np
from materials import BRISTLE, BROW, ENAMEL, EYE, LASH, NECK, ROOT, SKIN, TEAR
from PIL import Image
from topology import normals


def visibility(points, normal, triangles, ids, count, distance=0.065):
    from embreex.mesh_construction import TriangleMesh
    from embreex.rtcore_scene import EmbreeScene

    scene = EmbreeScene()
    mesh = TriangleMesh(scene, points.astype("f"), triangles.astype("i"))
    output = np.ones(len(points))
    seq = np.arange(count) + 0.5
    r = np.sqrt(seq / count)
    phi = 2.399963229728653 * seq
    samples = np.array([np.cos(phi) * r, np.sin(phi) * r, np.sqrt(1.0 - r * r)], dtype="f").T
    for start in range(0, len(ids), 2048):
        take = ids[start : start + 2048]
        n = normal[take]
        u = np.cross(n, np.where((np.abs(n[:, 2:]) < 0.97), (0, 0, 1), (1, 0, 0)))
        u /= np.linalg.norm(u, axis=1)[:, None].clip(1e-10)
        basis = np.stack((u, np.cross(n, u), n), axis=1).astype("f")
        direction = (samples @ basis).reshape(-1, 3)
        offset = points[take] + n * 0.00055
        origin = np.repeat(offset.astype("f"), count, axis=0)
        depth = (
            scene.run(origin, direction, query="DISTANCE")
            .reshape(-1, count)
            .clip(0, distance)
        )
        output[take] = np.sqrt(depth / distance).mean(1)
    del mesh
    return output


def contact(head, hair, atlas, count=64):
    vertices, faces, fields = head
    locks, cards, tex = hair
    kind = fields["kind"]
    # The cornea, lashes and eyebrows are too close to the skin to include as
    # occluders. Use alpha coverage to avoid casting a hard rectangle per card.
    geometry = faces[np.isin(kind[faces[:, 0]], [SKIN, NECK])]
    centers = tex["st"][cards].mean(1) * (atlas.shape[0] / 65535.0)
    i, j = np.clip(centers.astype(int), 0, atlas.shape[0] - 1).T
    blockers = cards[atlas[j, i] >= 113]
    # Each section has local 16-bit indices. Dense roots can take their
    # combined size past 65535. Add the section offset in Embree's width.
    blocked = np.vstack([geometry, blockers.astype(np.int32) + len(vertices)])
    points = np.vstack([vertices, locks])
    n = face_normals(vertices, faces, fields)
    # Strands are two sided. Cast out from the scalp, not the back of a card.
    rad = locks - (-0.008, 0.0, 0.039)
    rad[:, 2] = np.maximum(rad[:, 2], -0.024)
    rad /= np.linalg.norm(rad, axis=1)[:, None].clip(1.0e-8)
    direction = np.vstack([n, rad])
    ids = np.unique(np.r_[fields["weld"][geometry.ravel()], np.arange(len(locks)) + len(vertices)])
    occ = visibility(points, direction, blocked, ids, count)
    face = occ[fields["weld"]]
    face = np.where(kind == EYE, 0.91, face)
    face = np.where(np.isin(kind, [BROW, BRISTLE, LASH, TEAR, ENAMEL]), 0.86, face)
    return ((0.24 + 0.76 * face**1.31) * 255).round().astype("u1"), (
        (0.36 + 0.64 * occ[len(vertices) :]) * 255
    ).round().astype("u1")


def face_normals(v, tri, fields):
    welded = fields["weld"]
    return normals(v, welded[tri])[welded]


def occlusion(shapes, rays):
    atlas = np.asarray(Image.open(ROOT / "Art/Cast/Portrait.png").getchannel("A"))
    for i, (head, hair, face_out, hair_out) in shapes.items():
        face_out[:], hair_out[:] = contact(head, hair, atlas, rays)
        print("  Lit", i, flush=True)
