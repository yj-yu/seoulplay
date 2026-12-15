// Included inside Tile. Convert the surveyed paths into joined road ribbons with
// marked approaches. The physical road layer and meshes share the same centreline.
struct Strip
{
    Point a, b;
    float half;
    int kind, flags;
    float run;
    bool drive() const
    {
        return kind < 5 || kind == 16 || kind == 18;
    }
    bool deck() const
    {
        return kind >= 16;
    }
    bool raised() const
    {
        return deck() || (flags & 1);
    }
    bool one() const
    {
        return !deck() && (flags & 2);
    }
};
static Key joint(Point p)
{
    return {int(std::round(p.x * 10)), int(std::round(p.z * 10))};
}
// Gangnam-daero x Teheran-ro. The survey stored several turning movements as
// full-width motorways on top of one another. Retain the eight measured ties
// outside the junction and build four new, lane-centred, continuous approaches.
void gangnam(std::vector<Strip>& strips, std::vector<Junction>& crossings)
{
    if (key != Key{8, 15})
        return;
    constexpr float cx = 377, cz = 105, dx = .93358f, dz = -.35837f;
    auto inner = [&](Point p) {
        float x = p.x - cx, z = p.z - cz;
        return std::max(std::abs(x * dx + z * dz), std::abs(z * dx - x * dz)) < 94;
    };
    strips.erase(std::remove_if(strips.begin(), strips.end(),
                                [&](const Strip& s) { return s.kind == 1 && (inner(s.a) || inner(s.b)); }),
                 strips.end());
    crossings.erase(
        std::remove_if(crossings.begin(), crossings.end(), [&](const Junction& j) { return inner(j.center); }),
        crossings.end());
    crossings.push_back({{cx, cz, 26.5f}, dx, dz, 20, 16, true});
    // Close both median slots through the turning area and pedestrian
    // crossings. Use short unmarked strips so tyre contact and the visible
    // asphalt agree on slopes. Stop before the carriageways start to bend.
    auto median = [&](float ux, float uz) {
        auto at = [&](float t) {
            float x = cx + ux * t, z = cz + uz * t;
            return Point{x, z, sample(x, z)};
        };
        for (int t = -45; t < 45; t += 5)
            strips.push_back({at(float(t)), at(float(t + 5)), .76f, 4, 0, float(t + 45)});
    };
    median(dx, dz);
    median(-dz, dx);
    auto approach = [&](Point tieA, Point tieB, float ux, float uz, float half) {
        Point a = tieA;
        float start = (tieA.x - cx) * ux + (tieA.z - cz) * uz, end = (tieB.x - cx) * ux + (tieB.z - cz) * uz;
        float run = 0;
        for (int i = 1; i <= 32; i++)
        {
            float t = float(i) / 32, along = start + (end - start) * t;
            float k = std::clamp((std::abs(along) - 47.f) / 45.f, 0.f, 1.f);
            float ease = k * k * (3 - 2 * k);
            float off = half + .44f;
            float x = cx + ux * along - uz * off, z = cz + uz * along + ux * off;
            x += (tieA.x + (tieB.x - tieA.x) * t - x) * ease;
            z += (tieA.z + (tieB.z - tieA.z) * t - z) * ease;
            Point b = i == 32 ? tieB : Point{x, z, sample(x, z)};
            strips.push_back({a, b, half, 1, 2, run});
            run += std::hypot(b.x - a.x, b.z - a.z);
            a = b;
        }
    };
    approach({332.6f, 15.2f, 26.7f}, {401.6f, 196.6f, 26.3f}, -dz, dx, 9.f);
    approach({420.8f, 196.6f, 26.3f}, {352.6f, 7.2f, 26.8f}, dz, -dx, 9.f);
    approach({284.6f, 147.5f, 22.9f}, {475.4f, 75.1f, 29.1f}, dx, dz, 7.1f);
    approach({463.4f, 64.2f, 28.6f}, {285.8f, 132.6f, 23.2f}, -dx, -dz, 7.1f);
}

// Links carry directional lane centres. A road ramp is a cubic Hermite curve
// in plan with a linear grade, sampled in arc-length order for the mesh.
struct Link
{
    float x, z, h, fx, fz, endX, endZ, endH, tx, tz, startWidth, endWidth, dir;
};
struct Loop
{
    float x, z, h, fx, fz, half;
};
#include "Approaches.inl"
void approaches(std::vector<Strip>& strips)
{
    auto add = [&](Point a, Point b, float width, float run, bool turn) {
        // Cut the embankment on both sides of a tile boundary. Work in
        // world coordinates so the two tiles produce identical shared samples.
        float r = width + 14.2f, cap = std::min(a.h, b.h) - .13f;
        int left = std::max(0, int(std::ceil((std::min(a.x, b.x) - east - r) / 10)));
        int right = std::min(50, int(std::floor((std::max(a.x, b.x) - east + r) / 10)));
        int top = std::max(0, int(std::ceil((std::min(a.z, b.z) - south - r) / 10)));
        int bottom = std::min(50, int(std::floor((std::max(a.z, b.z) - south + r) / 10)));
        for (int i = left; i <= right; i++)
            for (int j = top; j <= bottom; j++)
            {
                float t;
                if (dist2(east + 10 * i, south + 10 * j, a, b, t) <= r * r)
                {
                    auto& v = height[i + 51 * j];
                    v = std::min(v, cap);
                }
            }
        if (std::floor((a.x + b.x) / 1000) != key.first || std::floor((a.z + b.z) / 1000) != key.second)
            return;
        for (auto p : {&a, &b})
        {
            p->x -= east;
            p->z -= south;
            p->h -= .132f;
        }
        if (std::hypot(b.x - a.x, b.z - a.z) > .08f)
            strips.push_back({a, b, width, 1, turn ? 515 : 259, run});
    };
    for (const auto& l : links)
    {
        if (std::abs(l.x - east - 250) > 620 || std::abs(l.z - south - 250) > 620)
            continue;
        float d = std::hypot(l.endX - l.x, l.endZ - l.z);
        int count = std::max(3, int(std::ceil(d / 4.f)));
        auto eval = [&](float t) {
            float a = t * t * (3 - 2 * t), u = d * t * (1 - t) * (1 - t), v = d * t * t * (1 - t);
            return Point{l.x + (l.endX - l.x) * a + u * l.fx - v * l.tx,
                         l.z + (l.endZ - l.z) * a + u * l.fz - v * l.tz, l.h + (l.endH - l.h) * t};
        };
        float run = 0;
        for (int i = 0; i < count; i++)
        {
            float t = float(i) / count, u = float(i + 1) / count;
            Point p = eval(t), q = eval(u);
            if (l.dir < 0)
                std::swap(p, q);
            add(p, q, l.startWidth + (l.endWidth - l.startWidth) * (t + u) * .5f, run, false);
            run += std::hypot(q.x - p.x, q.z - p.z);
        }
    }
    // Unmapped or unpaired exits get a turning court instead of an open edge.
    for (const auto& l : loops)
    {
        if (std::abs(l.x - east - 250) > 330 || std::abs(l.z - south - 250) > 330)
            continue;
        auto p = [&](float along, float side) {
            return Point{l.x + l.fx * along - l.fz * side, l.z + l.fz * along + l.fx * side, l.h + .25f};
        };
        Point last = p(0, l.half);
        float run = 0;
        auto append = [&](Point q, float half) {
            add(last, q, half, run, true);
            run += std::hypot(q.x - last.x, q.z - last.z);
            last = q;
        };
        for (int i = 1; i <= 6; i++)
            append(p(4.f * i, l.half + (14 - l.half) * i / 6), l.half + (4 - l.half) * i / 6);
        for (int i = 1; i <= 18; i++)
        {
            float angle = i * 3.14159265f / 18;
            append(p(24 + 14 * std::sin(angle), 14 * std::cos(angle)), 4);
        }
        for (int i = 5; i >= 0; i--)
            append(p(4.f * i, -l.half - (14 - l.half) * i / 6), l.half + (4 - l.half) * i / 6);
    }
}
void pave(std::vector<Strip>& strips, std::vector<Junction> crossings)
{
    gangnam(strips, crossings);
    // Repave ordinary streets in whole lanes. Preserve the surveyed envelope at
    // tight alleys, bridge ties and grade-separated approaches.
    for (auto& strip : strips)
    {
        if (strip.raised() || strip.kind > 3 || strip.half < 2.9f)
            continue;
        int lanes = laneCount(strip.half, strip.one());
        float target = 1.775f * lanes;
        if (std::abs(target - strip.half) <= .65f)
            strip.half = target;
    }
    // A shared miter keeps the inner and outer kerbs watertight around bends.
    std::map<Key, std::vector<int>> adjacency;
    std::vector<Point> axis;
    axis.reserve(strips.size());
    for (int i = 0; i < int(strips.size()); ++i)
    {
        const auto& r = strips[i];
        float x = r.b.x - r.a.x, z = r.b.z - r.a.z, d = std::hypot(x, z);
        axis.push_back({x / d, z / d, 0});
        adjacency[joint(r.a)].push_back(i);
        adjacency[joint(r.b)].push_back(i);
    }
    // Join separately surveyed blocks before placing the dashes and studs.
    // Only an unbranched continuation can inherit its predecessor's phase.
    std::vector<int> successor(strips.size(), -1), previous(strips.size(), -1);
    for (auto& [node, edges] : adjacency)
    {
        if (edges.size() != 2)
            continue;
        int i = edges.front(), j = edges.back();
        if (joint(strips[i].b) != node)
            std::swap(i, j);
        auto& a = strips[i];
        auto& b = strips[j];
        if (a.kind > 3 || a.raised() || joint(a.b) != node || joint(b.a) != node || a.kind != b.kind ||
            a.flags != b.flags || std::abs(a.b.h - b.a.h) > .35f || std::abs(a.half - b.half) > .2f ||
            axis[i].x * axis[j].x + axis[i].z * axis[j].z < .93f)
            continue;
        successor[i] = j;
        previous[j] = i;
    }
    for (int i = 0; i < int(strips.size()); i++)
    {
        if (previous[i] >= 0)
            continue;
        for (int j = i; successor[j] >= 0; j = successor[j])
        {
            const auto& in = strips[j];
            strips[successor[j]].run = in.run + std::hypot(in.b.x - in.a.x, in.b.z - in.a.z);
        }
    }
    for (int i = 0; i < int(strips.size()); i++)
    {
        auto& s = strips[i];
        Point f = axis[i];
        auto miter = [&](Point p) {
            float best = .55f;
            Point other = f;
            for (int e : adjacency.find(joint(p))->second)
            {
                auto& l = strips[e];
                if (e == i || l.kind != s.kind || l.raised() != s.raised() || std::abs(l.half - s.half) > 2.f)
                    continue;
                auto u = axis[e];
                if ((joint(p) == joint(s.a)) == (joint(p) == joint(l.a)))
                {
                    u.x = -u.x;
                    u.z = -u.z;
                }
                float dot = u.x * f.x + u.z * f.z;
                if (dot > best)
                {
                    best = dot;
                    other = u;
                }
            }
            float w = 1.f / (1.f + other.x * f.x + other.z * f.z);
            return Point{-(f.z + other.z) * w, (f.x + other.x) * w, 0};
        };
        street(s, f, miter(s.a), miter(s.b), crossings);
    }
}
void signal(Point stop, Point dir, float width, bool eastWest, int phaseOffset, bool busLane)
{
    // Face an incoming driver. Local axes are forward, passenger side, height.
    auto location = [&](float along, float across, float lift) {
        return Point{stop.x + dir.x * along - dir.z * across, stop.z + dir.z * along + dir.x * across,
                     stop.h + lift};
    };
    Pos facing{dir.x, -dir.z};
    Pos centre{east + stop.x, -south - stop.z};
    for (auto& existing : signals)
        if ((existing.p - centre).length() < 8 && existing.axis.x * facing.x + existing.axis.y * facing.y > .83)
            return;
    signals.push_back({centre, facing, width * .5f, stop.h, eastWest, phaseOffset, busLane});
    const float timing = float(signals.back().start());
    auto& m = meshes[Solid];
    auto bar = [&](float depth, float l, float r, float low, float high, uint32_t color) {
        Point corners[8];
        for (int i = 0; i < 8; i++)
            corners[i] = location(1.4f + ((i & 1) ? depth : -depth), (i & 2) ? r : l, (i & 4) ? high : low);
        for (auto quad : std::array<std::array<int, 4>, 6>{
                 {{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 4, 6, 2}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 6, 7, 3}}})
            m.quad(corners[quad[0]], corners[quad[1]], corners[quad[2]], corners[quad[3]], color);
    };
    float pole = width * .5f + 1.06f;
    bar(.107f, pole - .11f, pole + .11f, -.7f, 7.03f, 0x56646a);
    bar(.145f, pole - .15f, pole + .15f, -.45f, 1.24f, 0x374248);
    bar(.082f, -width * .31f, pole + .1f, 6.76f, 6.93f, 0x47575b);
    int n = width >= 11 ? 2 : 1;
    for (int index = 0; index < n; ++index)
    {
        float center = n == 1 ? 0.f : (index ? 1 : -1) * width * .237f;
        bar(.04f, center - .04f, center + .04f, 6.2f, 6.8f, 0x223237);
        bar(.17f, center - 1.01f, center + 1.01f, 5.74f, 6.38f, 0x121920);
        bar(.31f, center - 1.04f, center + 1.04f, 6.38f, 6.44f, 0x27313a);
        bar(.18f, center - 1.02f, center + 1.02f, 5.71f, 5.75f, 0x9c9b87);
        for (int lens = 0; lens < 3; lens++)
        {
            float offset = center + float(lens - 1) * .61f;
            auto led = [&](float x, float z) {
                return m.add(location(1.218f, offset + x, 6.06f + z), 0x33383b, -20.f - lens, timing);
            };
            auto middle = led(0, 0);
            for (int k = 0; k < 12; k++)
                led(.214f * std::cos(k * .5235988f), .214f * std::sin(k * .5235988f));
            for (int k = 0; k < 12; k++)
                m.tri(middle, middle + 1 + k, middle + 1 + (k + 1) % 12);
        }
    }
}
void street(const Strip& s, Point axis, Point left, Point right, const std::vector<Junction>& junctions)
{
    const float d = std::hypot(s.a.x - s.b.x, s.a.z - s.b.z);
    float half = s.half, run = s.run;
    const bool deck = s.deck(), drive = s.drive();
    const int kind = s.kind, flags = s.flags;
    Point a = s.a, b = s.b;
    float shift = deck ? .25f : .14f - kind * .008f;
    a.h += shift;
    b.h += shift;
    if (drive)
        roads.push_back({a, b, half, kind, flags});
    // Build one cross section per end. Meet the terrain at the outer
    // shoulder, keep the carriageway flat, and lay paint on the exact
    // triangles that carry the asphalt instead of resampling a hillside.
    auto shoulder = [&](Point p, Point normal, float side) {
        float x = p.x + side * normal.x, z = p.z + side * normal.z;
        return s.raised() || x < 0 || x > 500 || z < 0 || z > 500 ? p.h
                                                                  : std::max(p.h, sample(x, z) + shift * .75f);
    };
    int subdivisions = drive && half > 3 ? 2 : 1;
    float edgeA[] = {shoulder(a, left, -half), a.h, shoulder(a, left, half)};
    float edgeB[] = {shoulder(b, right, -half), b.h, shoulder(b, right, half)};
    auto sampleStrip = [&](float t, float lateral, float raise = 0.f) {
        float w = std::clamp(t / d, 0.f, 1.f);
        float x = a.x + axis.x * t + lateral * (left.x + (right.x - left.x) * w);
        float z = a.z + axis.z * t + lateral * (left.z + (right.z - left.z) * w);
        int low = subdivisions == 2 && lateral > 0 ? 1 : 0;
        int high = subdivisions == 2 ? low + 1 : 2;
        float v = std::clamp((lateral + half) / std::max(.01f, half * 2) * subdivisions - low, 0.f, 1.f);
        float h = w >= v ? (1 - w) * edgeA[low] + (w - v) * edgeB[low] + v * edgeB[high]
                         : (1 - v) * edgeA[low] + (v - w) * edgeA[high] + w * edgeB[high];
        return Point{x, z, h + raise};
    };
    auto band = [&](Mesh& mesh, float lo, float hi, float l, float r, float rise, uint32_t color) {
        if (hi - lo < .002f || r - l < .002f)
            return;
        auto p = sampleStrip(lo, l, rise), q = sampleStrip(hi, l, rise);
        auto u = sampleStrip(hi, r, rise), v = sampleStrip(lo, r, rise);
        mesh.quad(p, q, u, v, color | (rise > 0 && rise < .1f ? Mesh::Inlay : 0u), (hi - lo) / 6.f, (r - l) / 6.f);
        if (r - l > .22f && rise > .02f)
            paving.add(p, q, u, v);
    };
    auto& asphalt = meshes[Asphalt];
    auto& solid = meshes[Solid];
    const int lanes = laneCount(half, s.one());
    for (int i = 0; i < subdivisions; i++)
    {
        float lo = half * (2.f * i / subdivisions - 1), hi = half * (2.f * (i + 1) / subdivisions - 1);
        // Across-road UV is expressed in lanes so tyre wear follows bends.
        float width = float(lanes) / subdivisions;
        float u = run / 6.f, v = (subdivisions - i) * width;
        uint32_t color = drive ? 0x454c57 : 0xaaa190;
        auto k = asphalt.add(sampleStrip(-.035f, lo), color, u, v);
        asphalt.add(sampleStrip(d + .035f, lo), color, u + d / 6, v);
        asphalt.add(sampleStrip(d + .035f, hi), color, u + d / 6, v - width);
        asphalt.add(sampleStrip(-.035f, hi), color, u, v - width);
        const auto& points = asphalt.vertices;
        paving.add(points[k].p, points[k+1].p, points[k+2].p, points[k+3].p);
        asphalt.tri(k, k + 1, k + 2);
        asphalt.tri(k, k + 2, k + 3);
    }
    if (!drive && !deck)
        return;
    // A segment can straddle an intersection boundary. Clip both the approach
    // markings and the crossing to distance along this exact road.
    float paintA = 0, paintB = d;
    bool inside = false;
    if (drive && !s.raised())
        for (auto& j : junctions)
        {
            float x = a.x - j.center.x, z = a.z - j.center.z;
            if (std::abs(x) > 84 || std::abs(z) > 84 || std::abs(a.h - j.center.h) > 5)
                continue;
            float ax = j.dx, az = j.dz, extent = j.width, breadth = j.depth;
            if (std::abs(ax * axis.x + az * axis.z) < .7071f)
            {
                ax = j.dz;
                az = -j.dx;
                std::swap(extent, breadth);
            }
            if (std::abs(x * az - z * ax) > breadth + half + 1)
                continue;
            float dir = axis.x * ax + axis.z * az, dist = x * ax + z * az;
            float sign = dist + dir * d * .5f > 0 ? 1.f : -1.f;
            float side = sign * dir;
            float boundary = (extent - sign * dist) / side;
            bool walk = kind <= 3 && half >= 3.35f && j.arterial;
            auto clip = [&](float start, float finish, float l, float r, float h, uint32_t shade) {
                float x0 = boundary + start / side, x1 = boundary + finish / side;
                band(solid, std::max(0.f, std::min(x0, x1)), std::min(d, std::max(x0, x1)), l, r, h, shade);
            };
            float end = boundary + (walk ? 7.1f : 1.3f) / side;
            if (side < 0)
                paintB = std::min(paintB, end);
            else
                paintA = std::max(paintA, end);
            if (paintA >= paintB)
                inside = true;
            if (!walk || std::abs(boundary) > d + 22)
                continue;
            bool horizontal = std::abs(ax) > std::abs(az) ||
                              (std::abs(ax) == std::abs(az) && az == j.dz && ax == j.dx);
            int delay = Signal::stagger(east + j.center.x, south + j.center.z);
            // Both halves share the junction clock, including the departing
            // strip, which has no signal mast of its own at this end.
            if (kind <= 2 && (s.one() || half > 5.42f))
            {
                float timing = float(Signal::startFor(horizontal, delay));
                for (float edge : {1.14f, 5.86f})
                {
                    float at = boundary + edge / side;
                    float lo = std::max(0.f, at - .095f), hi = std::min(d, at + .095f);
                    if (lo >= hi)
                        continue;
                    auto led = [&](float t, float lateral) { return sampleStrip(t, lateral, .078f); };
                    float w = half - .18f;
                    auto k = solid.add(led(lo, -w), Mesh::Inlay | 0x505b60, -12, timing);
                    solid.add(led(hi, -w), Mesh::Inlay | 0x505b60, -12, timing);
                    solid.add(led(hi, w), Mesh::Inlay | 0x505b60, -12, timing);
                    solid.add(led(lo, w), Mesh::Inlay | 0x505b60, -12, timing);
                    solid.tri(k, k + 1, k + 2);
                    solid.tri(k, k + 2, k + 3);
                }
            }
            // Fit a symmetric zebra to the kerbs. Every bar has the same gap.
            int bars = int(std::floor((half * 2 - .64f) / 1.06f));
            for (int i = 0; i < bars; i++)
            {
                float lane = 1.06f * (i - .5f * (bars - 1));
                clip(1.5f, 5.5f, lane - .275f, lane + .275f, .072f, 0xf7f7ef);
            }
            if (side < 0 || !s.one())
            {
                float l = s.one() ? -half + .26f : side < 0 ? .16f : -half + .26f;
                float r = side < 0 ? half - .26f : -.16f;
                clip(6.45f, 6.91f, l, r, .074f, 0xfbf9ed);
                float stopAt = boundary + 6.9f / side;
                if (stopAt >= 0 && stopAt < d && r - l > 5 && kind <= 2)
                {
                    float signIn = side < 0 ? 1.f : -1.f;
                    signal(sampleStrip(stopAt, (r + l) * .5f), {axis.x * signIn, axis.z * signIn, 0}, r - l,
                           horizontal, delay, transitLane(kind, s.one(), lanes));
                }
                int n = laneCount(half, s.one()) / (s.one() ? 1 : 2);
                for (int i = 0; i < n; ++i)
                {
                    float span = s.one() ? 2 * half : half;
                    float mid = (side < 0 && !s.one() ? 0.f : -half) + (i + .5f) * span / n;
                    clip(11, 14.6f, mid - .13f, mid + .13f, .081f, 0xeae8db);
                    // Clip a tapered arrowhead at segment boundaries without steps.
                    float tip = boundary + 9.48f / side, base = boundary + 11.f / side;
                    float p = std::clamp(tip, 0.f, d), q = std::clamp(base, 0.f, d);
                    if (std::abs(q - p) > .002f)
                    {
                        float w0 = .69f * (p - tip) / (base - tip), w1 = .69f * (q - tip) / (base - tip);
                        if (p > q)
                        {
                            std::swap(p, q);
                            std::swap(w0, w1);
                        }
                        solid.quad(sampleStrip(p, mid - w0, .081f), sampleStrip(q, mid - w1, .081f),
                                   sampleStrip(q, mid + w1, .081f), sampleStrip(p, mid + w0, .081f), Mesh::Inlay | 0xf6f6ef);
                    }
                }
            }
        }
    if (drive && half > 2.9f && !inside)
    {
        auto stripe = [&](float x, uint32_t c, float w = .073f) {
            band(solid, paintA, paintB, x - w, x + w, .05f, c);
        };

        for (int lane = 1; lane < lanes; lane++)
        {
            float offset = half * (2.f * lane / lanes - 1.f);
            if (!s.one() && lane * 2 == lanes)
            {
                if (half > 6)
                {
                    stripe(-.125f, 0xf1b843);
                    stripe(.125f, 0xf1b843);
                }
                else
                    stripe(0, 0xf1b843, .095f);
            }
            else if (transitLane(kind, s.one(), lanes) && lane == 1)
            {
                // Continuous blue transit guide along the median of divided boulevards.
                stripe(offset - .135f, 0x1985d9, .078f);
                stripe(offset + .135f, 0x1985d9, .078f);
            }
            else
            {
                for (float t = std::floor(run / 9.f) * 9.f - run; t < paintB; t += 9.f)
                    band(solid, std::max(t, paintA), std::min(t + 4.f, paintB), offset - .078f, offset + .078f,
                         .064f, 0xeeeade);
            }
        }
        for (float sign : {-1.f, 1.f})
        {
            bool median = sign < 0 && s.one();
            stripe(sign * (half - .24f), median ? 0xffbb21 : 0xf9f8ed, .085f);
            if (kind <= 2 || deck)
            {
                stripe(sign * (half - .075f), 0x29303a, .071f);
                // Recessed guidance modules use longitudinal metres so the
                // pulse stays continuous through bends and reverses with traffic.
                if (half >= 5.3f && paintB - paintA > .002f)
                {
                    float edge = sign * (half - .72f);
                    float dir = sign < 0 && !s.one() ? -1.f : 1.f;
                    auto inset = [&](float t, float sideOffset) {
                        return solid.add(sampleStrip(t, edge + sideOffset * .125f, .062f),
                                         Mesh::Inlay | (median ? 0xbe9850 : 0x93baba), (median ? -16.f : -14.f) + .5f * sideOffset,
                                         dir * (run + t));
                    };
                    auto first = inset(paintA, -1);
                    inset(paintB, -1);
                    inset(paintB, 1);
                    inset(paintA, 1);
                    solid.tri(first, first + 1, first + 2);
                    solid.tri(first, first + 2, first + 3);
                }
                // Retroreflective shoulder studs at six metre intervals.
                for (float t = std::ceil((run + paintA) / 6.f) * 6.f - run; t < paintB; t += 6.f)
                {
                    float edge = sign * (half - .43f);
                    band(solid, t, std::min(t + .22f, paintB), edge - .068f, edge + .068f, .075f,
                         median ? 0xffb322 : 0xb2d8e3);
                }
            }
            if (!s.raised() && kind <= 2 && (sign > 0 || !s.one()))
            {
                float side = sign * (half + .02f);
                solid.quad(sampleStrip(paintA, side, -.12f), sampleStrip(paintB, side, -.12f),
                           sampleStrip(paintB, side, .145f), sampleStrip(paintA, side, .145f), 0x85868a);
                band(solid, paintA, paintB, std::min(side, side + sign * .26f),
                     std::max(side, side + sign * .26f), .145f, 0xc1bcb3);
            }
        }
    }
    if (s.raised() && drive)
    {
        auto face = [&](float edge, float low, float high, uint32_t color) {
            solid.quad(sampleStrip(0, edge, low), sampleStrip(d, edge, low), sampleStrip(d, edge, high),
                       sampleStrip(0, edge, high), color);
        };
        for (float sign : {-1.f, 1.f})
        {
            float x = sign * half;
            if (flags == 515 && sign > 0)
            {
                face(x, .22f, .95f, 0x787d83);
                for (float t = 0; t < d; t += 1.55f)
                {
                    float to = std::min(d, t + .62f);
                    solid.quad(sampleStrip(t, x - .03f, .28f), sampleStrip(to, x - .03f, .28f),
                               sampleStrip(to, x - .03f, .9f), sampleStrip(t, x - .03f, .9f), 0xfec33c);
                }
            }
            face(x, deck ? -1.6f : -.82f, deck ? .68f : .22f, 0x95999e);
            if (deck)
            {
                face(x - sign * .04f, .76f, .845f, 0x444c58);
                face(x - sign * .04f, 1.01f, 1.12f, 0xa1abb3);
                float lo = std::min(x, x - sign * .29f), hi = std::max(x, x - sign * .29f);
                band(solid, 0, d, lo, hi, .68f, 0xdee1e0);
                for (float t = 0; t < d - .1f; t += 3.9f)
                {
                    float lift = sign * (half - .035f);
                    solid.quad(sampleStrip(t, lift, .61f), sampleStrip(t + .115f, lift, .61f),
                               sampleStrip(t + .115f, lift, 1.1f), sampleStrip(t, lift, 1.1f), 0x596370);
                }
                float into = sign * (half - .055f);
                solid.quad(sampleStrip(.2f, into, .31f), sampleStrip(.51f, into, .31f),
                           sampleStrip(.51f, into, .54f), sampleStrip(.2f, into, .54f), 0xffbc36);
            }
        }
        band(solid, 0, d, -half, half, deck ? -1.57f : -.81f, 0x51555b);
    }
    auto pos = [&](Point p, float side, float rise = 0.f) {
        return sampleStrip(p.x == a.x && p.z == a.z ? 0.f : d, side, rise);
    };
    if (deck)
    {
        if (int(run / 56) != int((run + d) / 56))
        {
            for (float side : {-half * .53f, half * .53f})
            {
                Point m = pos(a, side);
                for (int k = 0; k < 8; k++)
                {
                    auto p = [&](int j, float h) {
                        return Point{m.x + 2.2f * std::cos(.78539816f * j),
                                     m.z + 2.2f * std::sin(.78539816f * j), h};
                    };
                    solid.quad(p(k, -3), p(k + 1, -3), p(k + 1, a.h), p(k, a.h), 0xafaca4);
                }
            }
        }
    }
}
