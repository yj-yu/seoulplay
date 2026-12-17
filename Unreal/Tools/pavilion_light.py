"""Bake the Gangnam concourse lights from the shared game mesh.

Run python3 Tools/pavilion_light.py in Unreal after changing the pavilion.
Requires a C++20 compiler, numpy and embreex only at authoring time.
The PC build filters three RGBA slices per cell in one 3D texture. The
sky, sun, moving people and specular response remain live.
"""

import math
import subprocess
import tempfile
from pathlib import Path

import numpy as np
from embreex.mesh_construction import TriangleMesh
from embreex.rtcore_scene import EmbreeScene

ROOT = Path(__file__).resolve().parents[1]
# Metres east, south, up relative to the door. Centre samples in each cell.
SIZE = np.array([176, 92, 28], dtype=np.int32)
START = np.array([-11.2, -8.0, -0.6], dtype=np.float32)
STEP = np.float32(0.2)
TRIANGLE = np.dtype([("p", "<f4", (3, 3)), ("rgb", "<u4"), ("source", "<i4")])


def extract(source="Tools/pavilion_geometry.cpp"):
    with tempfile.TemporaryDirectory() as work:
        exe = Path(work) / "geometry"
        path = Path(work) / "shelter.tri"
        subprocess.run(
            ["c++", "-std=c++20", "-O2", "-ISource/SeoulPlay", source, "-o", exe],
            cwd=ROOT,
            check=True,
        )
        subprocess.run([exe, path], cwd=ROOT, check=True)
        return np.fromfile(path, dtype=TRIANGLE)


def dot(a, b):
    return np.einsum("...i,...i->...", a, b)


def unit(d):
    return d / np.sqrt(dot(d, d)).clip(1.0e-9)[..., None]


def lights(triangles):
    # Calibrated panel averages remain steady during a story/weather update.
    screens = {
        10: (0.47, 0.29, 0.41),
        12: (0.18, 0.31, 0.42),
        14: (0.21, 0.34, 0.39),
        16: (0.30, 0.43, 0.45),
        18: (0.36, 0.204, 0.108),
        20: (0.42, 0.36, 0.30),
        22: (0.27, 0.51, 0.43),
    }
    # Select the exposed side of the actual emitter quads. Ignore thin
    # returns, hidden sides, inlays and trim covered by the sign frames.
    collection = []
    for one, two in triangles[triangles["source"] != 0].reshape(-1, 2):
        p, q, r = one["p"]
        u, v = q - p, r - q
        area = np.cross(u, v)
        normal = -unit(area)
        tint = int(one["rgb"])
        if one["source"] > 0:
            flux = screens[int(one["source"])]
            if one["source"] != 18 or abs(normal[0]) < 0.9:
                normal = (0.0, 1.0, 0.0)
        elif tint in (0xFFE4BB, 0xFFE8BE, 0xFFCA89):
            if abs(normal[2]) < 0.8 or (tint != 0xFFCA89 and normal[2] > 0):
                continue
            if tint == 0xFFCA89:
                normal, flux = unit(np.array([0.0, -0.12, -1.0], "f")), (8.6, 5.5, 2.84)
            elif tint == 0xFFE4BB:
                flux = (6.65, 5.55, 4.08)
            else:
                flux = (6.09, 4.98, 3.11)
        elif tint in (0xFFDFA6, 0xFFDFAC, 0xFFDA8B):
            if normal[2] > 0.5:
                continue
            flux = (8.0, 5.05, 2.9) if tint == 0xFFDFA6 else (4.0, 2.73, 1.37)
        elif tint == 0xFFDFA2:
            if normal[2] > 0.5:
                continue
            flux = (5.1, 3.41, 1.62)
        elif tint in (0xF8C989, 0xFFCE81, 0xFFDE95):
            if normal[1] < 0.9:
                continue
            flux = (3.05, 1.89, 0.91)
        else:
            continue
        # Stratified quadrature keeps narrow, metre-long strips in the integral.
        a, b = [max(1, math.ceil(np.linalg.norm(e) * 2.5)) for e in (u, v)]
        patch = np.linalg.norm(area) / (a * b * math.pi)
        for j in range(b):
            for i in range(a):
                center = p + u * ((i + 0.5) / a) + v * ((j + 0.5) / b)
                collection.append((center, normal, np.array(flux) * patch))
    return np.array(collection, "f")


def direct(scene, probes, emitters):
    energy = np.zeros_like(probes)
    moment = np.zeros_like(probes)
    luma = np.array([0.2126, 0.7152, 0.0722], "f")
    for point, normal, power in emitters:
        delta = point - probes
        incidence = -dot(delta, normal)
        d2 = dot(delta, delta)
        take = np.flatnonzero((incidence > 0.001) & (d2 < 144.0))
        if not len(take):
            continue
        # A direction with length equal to the whole segment puts the light at t=1.
        depth = scene.run(probes[take], delta[take], query="DISTANCE")
        ids = take[depth >= 0.9985]
        ray = delta[ids]
        weight = incidence[ids] / ((d2[ids] + 0.022) * np.sqrt(d2[ids]))
        weight *= np.clip((144.0 - d2[ids]) / 84.0, 0.0, 1.0)
        energy[ids] += weight[:, None] * power
        moment[ids] += unit(ray) * (weight * dot(power, luma))[:, None]
    direction = moment / dot(energy, luma)[:, None].clip(0.00001)
    return energy, direction


def scatter(scene, triangles, probes, energy, direction, samples, size, start, step):
    # Equal solid-angle quadrature over the sphere. At a visible diffuse hit
    # evaluate the light field just outside its own surface, facing the probe.
    p = triangles["p"]
    normal = unit(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]))
    rgb = triangles["rgb"]
    color = np.stack([(rgb >> k) & 255 for k in (16, 8, 0)], axis=1)
    reflectance = (color.astype("f") / 255.0) ** 2.2
    reflectance[triangles["source"] != 0] = 0.0
    seq = np.arange(samples) + 0.5
    z = seq * (2.0 / samples) - 1.0
    radius = np.sqrt(1.0 - z * z)
    rays = np.stack([np.cos(2.3999632 * seq) * radius, np.sin(2.3999632 * seq) * radius, z], axis=1).astype(
        "f"
    )
    bounce = np.empty_like(probes)
    occlusion = np.empty(len(probes), "f")
    access = np.empty_like(occlusion)
    for first in range(0, len(probes), 1536):
        part = slice(first, first + 1536)
        count = len(probes[part])
        starts = np.repeat(probes[part], samples, axis=0)
        travel = np.tile(rays, (count, 1))
        hit = scene.run(starts, travel, output=1)
        dist = hit["tfar"]
        gap = dist.reshape(count, samples)
        occlusion[part] = (1.0 - gap.clip(0.0, 1.12) / 1.12).mean(1)
        access[part] = ((gap[:, samples // 2 :] > 8.0) * rays[None, samples // 2 :, 2]).mean(1) * 2.0
        select = np.flatnonzero(dist < 9.0)
        face = hit["primID"][select]
        ray = travel[select]
        n = normal[face]
        n[dot(n, ray) > 0.0] *= -1.0
        x = starts[select] + ray * dist[select, None] + n * (0.715 * float(step))
        cell = np.clip(np.floor((x - start) / step).astype("i"), 0, size - 1)
        idx = cell[:, 0] + size[0] * (cell[:, 1] + size[1] * cell[:, 2])
        axis = direction[idx]
        # Round-off in a nearly collimated beam can push the normalized
        # first moment just above one. The diffuse remainder is nonnegative.
        strength = np.minimum(np.linalg.norm(axis, axis=1), 1.0)
        diffuse = 0.25 * (1.0 - strength) + np.maximum(0.0, 0.91 * dot(axis, n) + 0.09 * strength)
        reflected = np.zeros_like(starts)
        reflected[select] = reflectance[face] * energy[idx] * diffuse[:, None]
        bounce[part] = reflected.reshape(count, samples, 3).mean(1)
    return bounce, occlusion, access


def bake(triangles, samples=192, *, lamps=lights, size=SIZE, start=START, step=STEP):
    scene = EmbreeScene()
    mesh = TriangleMesh(scene, np.ascontiguousarray(triangles["p"]))
    emitters = lamps(triangles)
    z, y, x = np.indices(tuple(size[::-1]), dtype="f")
    probes = np.stack([x, y, z], axis=-1).reshape(-1, 3)
    probes = start + (probes + 0.5) * step
    print(len(probes), "probes,", len(emitters), "emitting patches", flush=True)
    energy, direction = direct(scene, probes, emitters)
    print("Direct", energy.mean(0), energy.max(0), flush=True)
    bounce, occlusion, access = scatter(scene, triangles, probes, energy, direction, samples, size, start, step)
    del mesh
    print("Reflected", bounce.mean(0), bounce.max(0), flush=True)
    # A square-root curve keeps detail in low light. Three separately
    # filtered XYZ bricks are stacked along Z, using core GL 3.3 formats.
    volume = np.ones((3, len(probes), 4), dtype="f")
    volume[0, :, :3] = np.sqrt(energy * 0.125)
    volume[0, :, 3] = occlusion
    volume[1, :, :3] = 0.5 + 0.5 * direction
    volume[1, :, 3] = access
    volume[2, :, :3] = np.sqrt(bounce * 2.0)
    assert np.isfinite(volume).all()
    return np.rint(volume.clip(0.0, 1.0) * 255.0).astype("u1")


if __name__ == "__main__":
    out = ROOT / "Desktop/Concourse.vol"
    out.write_bytes(b"SPL1" + bake(extract()).tobytes())
