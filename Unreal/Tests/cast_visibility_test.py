"""Run with the art bake dependencies. No archive or game installation needed."""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools/cast"))
from materials import SKIN
from partings import pigment_mask
from visibility import contact

CORNER = np.dtype([("st", "<u2", 2), ("weld", "<u2"), ("kind", "u1")])


def test_cross_section_occlusion():
    # Both sections still fit in 16 bits. Only their combined visibility
    # mesh needs a wider offset. Put the blocker entirely above index 65535.
    points = np.zeros((65534, 3))
    points[:3, :2] = [(-0.002, -0.002), (0.002, -0.002), (0.0, 0.002)]
    tri = np.array([[0, 1, 2]], dtype="<u2")
    fields = np.zeros(len(points), dtype=CORNER)
    fields["weld"] = np.arange(len(points))
    fields["kind"] = SKIN
    head = points, tri, fields
    locks = np.zeros((6, 3))
    locks[3:] = [(-0.12, -0.12, 0.003), (0.12, -0.12, 0.003), (0.0, 0.12, 0.003)]
    hair = locks, tri + 3, np.zeros(6, dtype=CORNER)
    clear, _ = contact(head, hair, np.zeros((1, 1)), 32)
    shaded, _ = contact(head, hair, np.full((1, 1), 255), 32)
    assert np.all(clear[:3] == 255)
    assert np.all(shaded[:3] < 140)


def test_root_dye():
    points = np.array([[0.081, -0.11, -0.05], [0.081, 0.11, -0.05], [0.081, 0.0, 0.17]])
    fields = np.zeros(3, dtype=CORNER)
    fields["kind"] = SKIN
    head = points, np.array([[0, 1, 2]]), fields
    locks = np.array([[x, 0.0, 0.058] for x in (0.081, 0.084, 0.089, -0.05)])
    root, mid, end, back = pigment_mask(head, locks)
    assert 0 < root < mid < end == back == 1


if __name__ == "__main__":
    test_cross_section_occlusion()
    test_root_dye()
    print("Cross-section visibility and root pigment passed.")
