"""Compile a sparse engineering layer from the original terrain and road surveys.

Roads are matched in integer decimetres across pack boundaries. Deck observations
are kept separate from overpasses. Elevations in the output are centimetres.
"""

import math
from collections import defaultdict
from heapq import heapify, heappop, heappush
from itertools import pairwise
from pathlib import Path
from struct import iter_unpack, pack
from struct import unpack_from as unpack

import numpy as np

folder = Path(__file__).resolve().parents[1] / "Content/Seoul/Metro"


def cells():
    for f in sorted(folder.glob("m_*.bin")):
        buf = f.read_bytes()
        table = unpack("<65I", buf, 4)
        for lo, hi in pairwise(table):
            if lo == hi:
                continue
            x, z, nb, nr = unpack("<hhHH", buf, lo)
            off = lo + 8 + 2601 * 3
            for _ in range(nb):
                n, k = unpack("<HH", buf, off + 8)
                off += 12 + n * 4 + k * (1 if n <= 256 else 2)
            segments = []
            for _ in range(nr):
                c, f, w, n = unpack("<BBHH", buf, off)
                off += 6
                path = [
                    (x * 5000 + i, z * 5000 + j, h)
                    for i, j, h in iter_unpack("<hhh", buf[off : off + 6 * n])
                ]
                off += n * 6
                for a, b in pairwise(path):
                    segments.append((c, f, w, a, b))
            assert off == hi and len(segments) < 65535
            yield (x, z), segments


decks = defaultdict(list)
elevated = []
ends = defaultdict(list)
nodes = {}
height = []


def node(p):
    if p not in nodes:
        nodes[p] = len(nodes)
        height.append(p[2] * 0.1)
        ends[p[:2]].append(nodes[p])
    return nodes[p]


for k, segments in cells():
    for i, (c, flags, w, a, b) in enumerate(segments):
        if c in (16, 18):
            decks[a[0] // 400, a[1] // 400].append((a, b, w))
        elif c <= 4 and flags & 1 and a[:2] != b[:2]:
            elevated.append((k, i, node(a), node(b), a, b, w))
# Ground roads which meet a flyover at an actual endpoint are ramp anchors.
anchors = defaultdict(list)
for k, segments in cells():
    for c, flags, w, a, b in segments:
        if c > 4 or flags & 1:
            continue
        for p in (a, b):
            if p[:2] in ends:
                anchors[p[:2]].append(p[2] * 0.1)


def deck_match(a, b):
    x, z = (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5
    dx, dz = b[0] - a[0], b[1] - a[1]
    best = 1e9
    result = None
    for i in range(int(x // 400) - 1, int(x // 400) + 2):
        for j in range(int(z // 400) - 1, int(z // 400) + 2):
            for u, v, width in decks.get((i, j), ()):
                ux, uz = v[0] - u[0], v[1] - u[1]
                l2 = ux * ux + uz * uz
                if l2 == 0 or (dx * ux + dz * uz) ** 2 < 0.89 * (dx * dx + dz * dz) * l2:
                    continue
                t = ((x - u[0]) * ux + (z - u[1]) * uz) / l2
                if t < -0.01 or t > 1.01:
                    continue
                d = math.hypot(x - u[0] - ux * t, z - u[1] - uz * t)
                if d >= width * 0.5 + 9 or d >= best:
                    continue

                def project(p, u=u, v=v, ux=ux, uz=uz, l2=l2):
                    return 0.1 * (u[2] + ((p[0] - u[0]) * ux + (p[1] - u[1]) * uz) / l2 * (v[2] - u[2]))

                ha, hb = project(a), project(b)
                if abs((ha + hb) * 0.5 - (a[2] + b[2]) * 0.05) > 3:
                    continue
                result = (ha, hb)
                best = d
    return result


fixed = {}
removed = set()
links = []
for key, i, ia, ib, a, b, w in elevated:
    match = deck_match(a, b)
    if match:
        removed.add((key, i))
        fixed[ia], fixed[ib] = match
        continue
    links.append((ia, ib, math.dist(a[:2], b[:2]) * 0.1))
for xy, ids in ends.items():
    if xy in anchors:
        for idx in ids:
            if idx not in fixed:
                fixed[idx] = min(anchors[xy], key=lambda h: abs(h - height[idx]))
    # Join connected bridge fragments, preserving genuine stacked decks.
    for j, a in enumerate(ids):
        for b in ids[:j]:
            if abs(height[a] - height[b]) < 2.1:
                links.append((a, b, 0.0))
h = np.array(height)
initial = h.copy()
idx = np.array(list(fixed))
p, q, length = np.array(links).T
p = p.astype(int)
q = q.astype(int)
limit = 0.115 * length + 0.018
degree = np.maximum(1, np.bincount(np.r_[p, q], minlength=len(h)))


def peaks(x):
    return int(np.sum(np.abs(x[q] - x[p]) > limit + 0.15))


before = peaks(h)
h[idx] = list(fixed.values())
for _ in range(85):
    # Diffusion is gentle on the original survey but strongly favours continuous approaches.
    diff = h[q] - h[p]
    adjust = (diff - np.clip(diff, -limit, limit)) * 0.88 + 0.065 * diff
    h += (
        0.78
        * (np.bincount(p, adjust, minlength=len(h)) - np.bincount(q, adjust, minlength=len(h)))
        / degree
    )
    h += 0.0015 * (initial - h)
    h[idx] = list(fixed.values())
# On each connected overpass, compute both Lipschitz envelopes with a multi-source
# shortest-path pass. Project the smoothed survey between feasible endpoint bounds.
# This keeps all compatible abutments fixed and bounds gradients even on very short links.
adj = [[] for _ in h]
for a, b, l in links:
    weight = 0.115 * l
    adj[a].append((b, weight))
    adj[b].append((a, weight))


def envelope(values):
    d = values.copy()
    heap = [(x, i) for i, x in enumerate(d) if np.isfinite(x)]
    heapify(heap)
    while heap:
        cost, i = heappop(heap)
        if cost > d[i]:
            continue
        for j, w in adj[i]:
            if cost + w < d[j]:
                d[j] = cost + w
                heappush(heap, (d[j], j))
    return d


# Short steep hillside crossings need their own grade. Relax only the affected
# connected component, by the minimum required amount to meet both street ends.
checked = set()
hills = {}


def path_distances(start):
    d = {start: 0.0}
    heap = [(0.0, start)]
    while heap:
        cost, i = heappop(heap)
        if cost > d[i]:
            continue
        for j, w in adj[i]:
            if cost + w < d.get(j, math.inf):
                d[j] = cost + w
                heappush(heap, (cost + w, j))
    return d


for i in idx:
    if i in checked:
        continue
    component = path_distances(i)
    checked.update(component)
    locked = [j for j in component if j in fixed]
    required = 1.0
    for k, a in enumerate(locked[:-1]):
        distances = path_distances(a)
        for b in locked[k + 1 :]:
            if distances[b] > 0.001:
                required = max(required, abs(fixed[a] - fixed[b]) / distances[b])
    if required > 1.00001:
        for j in component:
            hills[j] = required
            adj[j] = [(k, w * required) for k, w in adj[j]]
print("Hillside links", len(hills), "peak permitted grade", round(11.5 * max(hills.values()), 2))
h = (envelope(h) - envelope(-h)) * 0.5
bounds = np.full_like(h, np.inf)
bounds[idx] = list(fixed.values())
hi = envelope(bounds)
bounds[idx] *= -1
lo = -envelope(bounds)
h = (np.minimum(np.maximum(h, lo), hi) + np.maximum(np.minimum(h, hi), lo)) * 0.5
print(
    "Anchor mismatches above 0.5m", sum(abs(h[i] - v) > 0.5 for i, v in fixed.items()), "of", len(fixed)
)
for point, i in nodes.items():
    if i in fixed and abs(h[i] - fixed[i]) > 0.5:
        print("check", point, round(h[i], 2), round(fixed[i], 2), anchors.get(point[:2]))
assert max(abs(h[i] - v) for i, v in fixed.items()) < 0.015
assert all(abs(h[i] - h[j]) <= w + 0.002 for i, row in enumerate(adj) for j, w in row)
updates = defaultdict(list)
for k, i, ia, ib, a, b, w in elevated:
    discard = (k, i) in removed
    h1, h2 = round(h[ia] * 100), round(h[ib] * 100)
    if discard or (h1, h2) != (a[2] * 10, b[2] * 10):
        updates[k].append((i, h1, h2, int(discard)))
remaining = peaks(h)
# A terrain triangle can extend 14.15 m from a road sample. Reserve enough
# clearance for its three vertices. Store only actual cuts on the global lattice.
ceiling = {}


def bench(a, b, width, level):
    r = width * 0.5 + 142
    low = math.floor(level * 100)
    for x in range(math.ceil((min(a[0], b[0]) - r) / 100), math.floor((max(a[0], b[0]) + r) / 100) + 1):
        for z in range(
            math.ceil((min(a[1], b[1]) - r) / 100), math.floor((max(a[1], b[1]) + r) / 100) + 1
        ):
            # Test the road endpoints and midpoint, padded for a 9 m chord.
            if (
                min(
                    math.hypot(100 * x - u, 100 * z - v)
                    for u, v in (a[:2], b[:2], ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2))
                )
                <= r + 2
            ):
                ceiling[x, z] = min(ceiling.get((x, z), low), low)


for key, i, ia, ib, a, b, w in elevated:
    if (key, i) not in removed:
        bench(a, b, w, min(h[ia], h[ib]))
for paths in decks.values():
    for a, b, w in paths:
        bench(a, b, w, min(a[2], b[2]) * 0.1)

cuts = {}
for f in sorted(folder.glob("m_*.bin")):
    buf = f.read_bytes()
    table = unpack("<65I", buf, 4)
    for begin, end in pairwise(table):
        if begin == end:
            continue
        x, z = unpack("<hh", buf, begin)
        for i, (level, _) in enumerate(iter_unpack("<hB", buf[begin + 8 : begin + 7811])):
            node_id = (50 * x + i % 51, 50 * z + i // 51)
            maximum = ceiling.get(node_id)
            if maximum is not None and level * 10 > maximum:
                cuts[node_id] = maximum
print("Terrain vertices cut under viaducts", len(cuts))
ceiling.clear()

# Recover both ends of each contiguous river deck. Pick a directed attachment
# to the next usable lane. A return loop keeps an out-of-map end traversable.
tips = {}
for paths in decks.values():
    for a, b, w in paths:
        for pnt, other in [(a, b), (b, a)]:
            if pnt in tips:
                del tips[pnt]
            else:
                tips[pnt] = (other, w)
assert len(tips) == 46
near_tips = {
    (pt[0] // 1000 + i, pt[1] // 1000 + j) for pt in tips for i in range(-3, 4) for j in range(-3, 4)
}
candidates = defaultdict(list)
for k, segments in cells():
    for i, (c, flags, w, a, b) in enumerate(segments):
        if c > 3 or w < 62 or a[:2] == b[:2] or (k, i) in removed:
            continue
        dx, dz = b[0] - a[0], b[1] - a[1]
        size = math.hypot(dx, dz)
        if size < 12:
            continue
        for pnt, direction in [(a, 1), (b, -1)]:
            cell = pnt[0] // 1000, pnt[1] // 1000
            if cell not in near_tips:
                continue
            level = h[nodes[pnt]] if flags & 1 else pnt[2] * 0.1
            candidates[cell].append(
                (pnt[0] * 0.1, pnt[1] * 0.1, level, dx / size, dz / size, w * 0.05, c, flags, direction)
            )
ramps = []
loops = []
for tip, (inner, width) in sorted(tips.items()):
    x, z, y = [v * 0.1 for v in tip]
    nx, nz = tip[0] - inner[0], tip[1] - inner[1]
    nx, nz = nx / math.hypot(nx, nz), nz / math.hypot(nx, nz)
    half = width * 0.025
    choices = []
    for sign in (1, -1):
        options = []
        for i in range(tip[0] // 1000 - 3, tip[0] // 1000 + 4):
            for j in range(tip[1] // 1000 - 3, tip[1] // 1000 + 4):
                for u, v, level, dx, dz, w, kind, flags, direction in candidates[i, j]:
                    if flags & 2 and sign != direction:
                        continue
                    along = (u - x) * nx + (v - z) * nz
                    side = (nx * (v - z) - nz * (u - x)) * sign
                    side_err = abs(side - half)
                    dot = direction * (nx * dx + nz * dz)
                    # The southern end at Yeongdong meets two parallel eastbound
                    # roads. Bring the inbound slip road from the next westbound
                    # carriageway to the east, away from the departing lanes.
                    if tip[:2] == (74559, 50840) and sign == -1:
                        if (round(u * 10), round(v * 10)) == (76144, 51710) and dot > 0.5:
                            options.append(
                                (0, u, v, level, dx * direction, dz * direction, min(half, w), along)
                            )
                        continue
                    if (
                        along < 6
                        or along > 275
                        or side_err > 12 + 0.6 * along
                        or dot < 0.04
                        or abs(level - y) > 0.16 * along + 0.14
                    ):
                        continue
                    tight = (
                        side_err > 3 + 0.33 * along or dot < 0.44 or abs(level - y) > 0.14 * along + 0.14
                    )
                    if side < -1 or abs(side) > half * 2.4 + 32:
                        continue
                    score = (
                        tight * 55
                        + along * 0.26
                        + side_err * 0.9
                        + (1 - dot) * 28
                        + abs(level - y) * 1.3
                        + kind
                    )
                    options.append(
                        (score, u, v, level, dx * direction, dz * direction, min(half, w), along)
                    )
        if options:
            choices.append((sign, min(options)))
    if len(choices) < 2:
        loops.append((x, z, y, nx, nz, half))
        print("Turnaround", round(x), round(z))
    else:
        for sign, (_, u, v, level, dx, dz, w, along) in choices:
            ramps.append(
                (
                    x - nz * half * sign,
                    z + nx * half * sign,
                    y + 0.25,
                    nx,
                    nz,
                    u,
                    v,
                    level + 0.14,
                    dx,
                    dz,
                    half,
                    w,
                    sign,
                )
            )
print("New directed ramps", len(ramps), "turnarounds", len(loops))
with (folder.parents[2] / "Source/SeoulPlay/Approaches.inl").open("w") as code:
    print("// Generated by Tools/roadworks.py. East, south, elevation in metres.", file=code)
    print("static constexpr Link links[]={", file=code)
    for line in ramps:
        print("    {" + ", ".join(f"{x:.6f}f" for x in line) + "},", file=code)
    print("};\nstatic constexpr Loop loops[]={", file=code)
    for line in loops:
        print("    {" + ", ".join(f"{x:.6f}f" for x in line) + "},", file=code)
    print("};", file=code)
del candidates

# Reconstruct intersection footprints before dividing the network into render tiles.
# Use the entire city graph so neighbouring cells clip the same approach markings.
road_nodes = defaultdict(list)
for k, segments in cells():
    for c, flags, w, a, b in segments:
        if c > 3 or flags & 1 or w < 65 or a[:2] == b[:2]:
            continue
        dx, dz = b[0] - a[0], b[1] - a[1]
        length = math.hypot(dx, dz)
        info = (dx / length, dz / length, w * 0.05, c)
        for pnt in (a, b):
            road_nodes[pnt[:2]].append((*info, pnt[2] * 0.1))
crossings = []
for (x, z), edges in road_nodes.items():
    if len(edges) < 3:
        continue
    dx, dz, half, kind, alt = max(edges, key=lambda e: e[2] if e[3] <= 2 else -1)
    if kind > 2 or half < 4.4:
        continue
    other = max(
        (w for u, v, w, c, y in edges if abs(y - alt) < 1 and abs(dx * v - dz * u) > 0.72), default=0.0
    )
    if other >= 3.4:
        crossings.append((x / 10, z / 10, alt, dx, dz, other, half))
del road_nodes
centres = []
bins = defaultdict(list)
for x, z, h, fx, fz, cross, half in sorted(crossings, key=lambda c: -c[6]):
    i, j = math.floor(x / 85), math.floor(z / 85)
    options = [n for a in range(i - 1, i + 2) for b in range(j - 1, j + 2) for n in bins[a, b]]
    for index in options:
        cx, cz, y, ax, az, width, depth, large = centres[index]
        if abs(y - h) > 2.8 or math.hypot(cx - x, cz - z) > min(61.0, 15.0 + 4.6 * half):
            continue
        tx = (x - cx) * ax + (z - cz) * az
        tz = (x - cx) * az - (z - cz) * ax
        u, v = (cross, half) if abs(fx * ax + fz * az) > 0.72 else (half, cross)
        l, r = min(-width, tx - u), max(width, tx + u)
        top, bottom = min(-depth, tz - v), max(depth, tz + v)
        if r - l > 87 or bottom - top > 87:
            continue
        cx += 0.5 * ((l + r) * ax + (top + bottom) * az)
        cz += 0.5 * ((l + r) * az - (top + bottom) * ax)
        centres[index] = (cx, cz, y, ax, az, (r - l) / 2, (bottom - top) / 2, large or half > 6)
        break
    else:
        bins[i, j].append(len(centres))
        centres.append((x, z, h, fx, fz, cross, half, half > 6))
out = bytearray(b"SPR3") + pack("<I", len(cuts))
for (i, j), cap in sorted(cuts.items()):
    out += pack("<hhh", i, j, cap)
out += pack("<I", len(centres))
for x, z, y, dx, dz, a, b, large in centres:
    out += pack(
        "<iihhhHHB",
        round(x * 100),
        round(z * 100),
        round(y * 10),
        round(dx * 30000),
        round(dz * 30000),
        round(a * 100),
        round(b * 100),
        int(large),
    )
print(len(centres), "merged junctions from", len(crossings), "nodes")

for (x, z), rows in sorted(updates.items()):
    out += pack("<hhH", x, z, len(rows))
    for row in rows:
        out += pack("<HhhB", *row)
(folder / "roadwork.bin").write_bytes(out)
print(
    len(elevated),
    "overpass segments,",
    len(removed),
    "superseded by river decks,",
    sum(map(len, updates.values())) - len(removed),
    "regraded",
)
print("Steep ramp steps", before, "->", remaining, "in", len(updates), "tiles, bytes", len(out))
