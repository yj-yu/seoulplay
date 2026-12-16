#pragma once
#include "CastGeometry.h"

// Split selected clumps into narrow curved filaments. A guide is the
// centreline between the two edges authored by Tools/cast/strands.py.
// The street mesh, collision, indices and on-disk art remain unchanged.
namespace SeoulCast::Fibres
{
struct Sample
{
    Point center, tangent, radial;
    float age, radius, shade, ambient;
    uint16_t source;
};
struct Random
{
    uint32_t state;
    float choose(float a, float b)
    {
        state = state * 1664525u + 1013904223u;
        return a + (b - a) * float(state >> 8) * (1.f / 16777216.f);
    }
};
inline Point curve(Point a, Point b, Point c, Point d, float f)
{
    Point v = (c - a) * .5f, w = (d - b) * .5f;
    Point p = b;
    p += (c - b) * (f * f * (3.f - 2.f * f));
    p += v * (f * (1.f - f) * (1.f - f));
    p += w * (f * f * (f - 1.f));
    return p;
}
inline float length(Point p)
{
    return std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
}

constexpr int Spans = 12;
constexpr int MaxSamples = 31;
inline bool guide(std::span<const Vertex> vertices, size_t start)
{
    if (start + Spans * 2 + 1 >= vertices.size())
        return false;
    const auto& a = vertices[start];
    const auto& b = vertices[start + 1];
    const auto& end = vertices[start + Spans * 2];
    if (int(a.kind) != Hair || std::abs(a.v - b.v) > .00001f)
        return false;
    if (a.u > .542f && std::abs(a.v * 4096.f - 944.5f) < .12f)
        return std::abs((b.u - a.u) * 4096.f - 111.f) < .14f && std::abs(end.v * 4096.f - 1023.5f) < .12f;
    return a.u > .003f && a.u < .504f && std::abs(a.v * 4096.f - 3948.5f) < .12f &&
           std::abs(a.v - b.v) < .00001f && std::abs((b.u - a.u) * 4096.f - 127.f) < .14f &&
           std::abs(end.v * 4096.f - 4075.5f) < .12f;
}

// Greying is local rather than a uniform dye. The temple, crown and an
// optional white forelock have distinct densities. Coarse sheets carry the
// local average. At close range the locks and filaments resolve into separate
// dark and silver hairs. Evaluate only on the fitted, unposed head.
struct Greying
{
    float crown{}, temple{}, part{}, plume{};

    static Greying pattern(unsigned id)
    {
        switch (id)
        {
        case 10:
            return {.44f, .91f, -.030f, .21f};
        case 13:
            return {.69f, .93f, .041f, .13f};
        case 21:
            return {.56f, .76f, -.027f, .31f};
        case 29:
            return {.13f, .86f, .028f, .10f};
        case 31:
            return {.22f, .74f, -.018f, .43f};
        case 43:
            return {.34f, .55f, .033f, .31f};
        case 52:
            return {.095f, .59f, -.036f, .14f};
        case 61:
            return {.46f, .78f, -.016f, .39f};
        case 71:
            return {.26f, .48f, .027f, .54f};
        case 75:
            return {.81f, .98f, .011f, .12f};
        case 80:
            return {.094f, .69f, .021f, .19f};
        case 89:
            return {.53f, .82f, -.023f, .12f};
        default:
            return {};
        }
    }

    float density(Point p) const
    {
        auto ramp = [](float t) {
            t = std::clamp(t, 0.f, 1.f);
            return t * t * (3.f - 2.f * t);
        };
        const float side = ramp((std::abs(p.y) - .048f) * 33.f);
        const float front = ramp((p.x + .056f) * 10.f);
        const float low = ramp((.123f - p.z) * 16.f);
        const float temples = side * (.55f + .45f * low) * (.36f + .64f * front);
        const float line = (p.y - part + .188f * p.x - .007f) * 75.f;
        const float grey =
            std::min(.98f, crown + (temple - crown) * temples + plume * front / (1.f + line * line));
        // Shade groups of partially pigmented hairs in linear space.
        return grey * (.224f + .776f * grey);
    }

    // 0 is the original silver, 1 a fully pigmented strand.
    float filament(const Sample& first, unsigned key) const
    {
        if (crown == 0.f)
            return 0.f;
        Random roll{uint32_t(first.source * 2654435769u + key * 2246822519u)};
        const float chance = density(first.center);
        return roll.choose(0.f, 1.f) < chance ? roll.choose(.0f, .22f) : roll.choose(.86f, 1.f);
    }

    std::vector<float> fit(std::span<const Vertex> vertices, unsigned key) const
    {
        if (crown == 0.f || vertices.empty() || int(vertices.front().kind) != Hair)
            return {};
        std::vector<float> out(vertices.size());
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (!guide(vertices, i))
            {
                out[i] = .978f * (1.f - density(vertices[i].p));
                continue;
            }
            Random roll{uint32_t(i * 3266489917u + key * 668265263u)};
            const float tone = roll.choose(0.f, 1.f);
            constexpr int count = (Spans + 1) * 2;
            // Keep one random draw along the entire guide and give both
            // sides equal density to avoid a stripe between its two edges.
            const auto mid = (vertices[i + 6].p + vertices[i + 7].p) * .5f;
            const float chance = density(mid);
            for (int s = 0; s < count; s += 2)
            {
                const auto p = (vertices[i + s].p + vertices[i + s + 1].p) * .5f;
                const float local = .47f * chance + .53f * density(p);
                const float dark = .805f * (1.f - local) + .195f * float(tone >= chance);
                out[i + s] = out[i + s + 1] = dark;
            }
            i += count - 1;
        }
        return out;
    }

    static Point grade(Point dye, float dark) { return dye * (1.f - dark) + Point{.018f, .015f, .014f} * dark; }
};

// Loose ends around the temples and the blunt underside of the swept bob.
// Only use open boundaries of the original shell. An interior UV seam has
// two incident triangles even when the artist split its texture corners.
struct Boundary
{
    struct Edge
    {
        uint16_t a, b;
        uint32_t tag;
    };
    std::vector<Edge> tips, diagonal;
    std::vector<float> falloff;
    float edge(size_t i) const { return falloff.empty() ? 0.f : falloff[i]; }
    Boundary(const Surface& surface, std::span<const Vertex> vertices, const Shape& look)
    {
        const bool bob = look.cut == 4;
        if ((!bob && look.cut != 2 && look.cut != 1) || look.id == 26 || look.id == 33)
            return;
        falloff.resize(vertices.size());
        std::vector<Edge> edges;
        for (size_t i = 0; i < surface.detail.size(); i += 3)
        {
            const auto& v = vertices[surface.detail[i]];
            if (v.u * 4096.f < 2215.f || v.v * 4096.f < 8.f + 1024 * (look.cut / 2) - 1.f ||
                v.v * 4096.f > 937.f + 1024 * (look.cut / 2))
                continue;
            for (int j = 0; j < 3; ++j)
            {
                auto a = surface.detail[i + j], b = surface.detail[i + (j + 1) % 3];
                auto x = surface.corners[a].weld, y = surface.corners[b].weld;
                uint32_t tag = (uint32_t(std::min(x, y)) << 16) | uint32_t(std::max(x, y));
                edges.push_back({a, b, tag});
            }
        }
        std::sort(edges.begin(), edges.end(), [](auto& a, auto& b) { return a.tag < b.tag; });
        for (size_t i = 0; i < edges.size();)
        {
            auto edge = edges[i++];
            const size_t first = i;
            while (i < edges.size() && edges[i].tag == edge.tag)
                ++i;
            if (i != first)
                continue;
            const auto a = vertices[edge.a].p;
            const auto d = vertices[edge.b].p - a;
            const float lengthM = length(d);
            if (lengthM < .0003f || lengthM > .026f)
                continue;
            Point p = a;
            p += d * .5f;
            // Only thin the leading side of the swept bob. The full mesh
            // includes transparent faces that can extend below the ear.
            // Grow the visible roots from the traced contour in root_hairs.py.
            if (bob && p.z >= -.004f && p.z <= .092f && p.x >= .048f && std::abs(p.y) >= .032f)
            {
                if (std::abs(d.z) > .54f * lengthM)
                    diagonal.push_back(edge);
                falloff[edge.a] = falloff[edge.b] = 1.f;
                continue;
            }
            if (std::abs(d.z) > .89f * lengthM)
                continue;
            if (bob)
            {
                if (p.z > -.004f || p.z < -.11f || std::abs(p.y) < .032f)
                    continue;
            }
            else if (p.z < .026f || p.z > .074f || std::abs(p.y) < .059f || p.x < .002f)
                continue;
            tips.push_back(edge);
            falloff[edge.a] = falloff[edge.b] = 1.f;
        }
        // Propagate the open hem over short paths along the actual hair. Close
        // surfaces behind it must not inherit opacity from the foreground lock.
        for (int pass = 0; pass < 3; ++pass)
        {
            for (const auto& edge : edges)
            {
                auto& a = falloff[edge.a];
                auto& b = falloff[edge.b];
                if (a == b)
                    continue;
                float cost = length(vertices[edge.a].p - vertices[edge.b].p) / (bob ? .012f : .009f);
                a = std::max(a, b - cost);
                b = std::max(b, a - cost);
            }
        }
    }
    // Feather the front edge of the swept bob along its actual diagonal.
    // Each short arc grows from within a lock, never down a screen-space axis.
    template <class Emit> void sweep(std::span<const Vertex> vertices, const Shape& look, Emit emit) const
    {
        for (auto edge : diagonal)
        {
            auto a = vertices[edge.a].p;
            auto d = vertices[edge.b].p - a;
            auto r = Random{edge.tag * 72864121u + look.id * 7489u};
            const auto tangent = d.unit() * (d.z < 0.f ? 1.f : -1.f);
            const int count = int(237.f * length(d) + r.choose(0.f, 1.f));
            for (int j = 0; j < count; ++j)
            {
                auto p = a + d * ((j + r.choose(0.f, 1.f)) / count);
                const auto out = Point{p.x + .006f, 1.1f * p.y, p.z - .034f}.unit();
                const auto side = out.cross(tangent).unit();
                const float wave = r.choose(-.0013f, .0013f);
                const float curl = r.choose(.0003f, .0016f);
                const float span = r.choose(.010f, .026f);
                const float scatter = r.choose(-.21f, .21f);
                const float shade = r.choose(.46f, 1.15f);
                const float width = r.choose(.000059f, .000128f);
                const float ambient = std::max(.16f, vertices[edge.a].ambient);
                std::array<Sample, 8> strand;
                for (int i = 0; i <= 7; ++i)
                {
                    const float t = float(i) / 7.f;
                    const float arc = 4.f * (1.f - t) * t;
                    auto q = p + tangent * ((t - .51f) * span);
                    q += out * (arc * curl + .0034f * t - .0029f) + side * (scatter * span * t + arc * wave);
                    q.z -= .0027f * t * t;
                    strand[i] = {q, {}, out, t, width * (1.f - .85f * t * t), shade, ambient, edge.a};
                }
                finish(strand, out);
                emit(std::span<const Sample>(strand));
            }
        }
    }
    template <size_t Count> static void finish(std::array<Sample, Count>& strand, Point out)
    {
        for (size_t i = 0; i < Count; ++i)
        {
            auto& p = strand[i];
            const auto before = i > 0 ? i - 1 : 0;
            p.tangent = (strand[std::min(Count - 1, i + 1)].center - strand[before].center).unit();
            p.radial = p.tangent.cross(out).cross(p.tangent).unit();
        }
    }
    template <class Emit> void extend(std::span<const Vertex> vertices, const Shape& look, Emit emit) const
    {
        const bool bob = look.cut == 4;
        sweep(vertices, look, emit);
        for (auto edge : tips)
        {
            const auto a = vertices[edge.a].p;
            const auto d = vertices[edge.b].p - a;
            const auto lengthM = length(d);
            Random r{edge.tag * 3726751u + look.id * 64891u};
            int strands = int(lengthM * (bob ? 1460.f : 3430.f) + r.choose(0, 1));
            for (int j = 0; j < strands; ++j)
            {
                const float along = (j + r.choose(.0f, 1.f)) / strands;
                Point center = a;
                center += d * along;
                Point out = Point{center.x + .007f, center.y, .0f}.unit();
                Point side = Point{-out.y, out.x, 0};
                const float sign = out.y < 0 ? -1.f : 1.f;
                const float end =
                    r.choose(.001f, .015f) + (bob ? .0035f * std::sin(center.y * 181.f) : -.0035f);
                const float drift = sign * (r.choose(-.0065f, .0055f) + (bob ? -.007f : -.014f));
                const float lift = r.choose(.0007f, .0056f);
                const float wave = r.choose(.00045f, .00185f);
                const float phase = r.choose(-3.f, 3.f);
                const float shade = r.choose(.43f, 1.16f);
                const float width = r.choose(.000075f, .000172f) * (bob ? 1.f : .62f);
                const float root = r.choose(.015f, .026f);
                constexpr int steps = 10;
                std::array<Sample, steps + 1> strand;
                for (int h = 0; h <= steps; ++h)
                {
                    const float t = float(h) / steps;
                    Point q = center;
                    q.z += root - (root + end) * t;
                    q += side * ((t - .63f) * drift + wave * std::sin(phase + 4.f * t));
                    q += out * ((-1.f + t) * .008f + lift * std::sin(3.f * t) + .0015f * t);
                    strand[h] = {q, {}, out, t, width * (1.f - .9f * t * t), shade, .84f, edge.a};
                }
                finish(strand, out);
                emit(std::span<const Sample>(strand));
            }
        }
    }
};

// The opaque outline of an atlas island need not be the boundary of the
// surface. Start temple wisps on the fitted forehead roots, not on the
// triangle rim. Each root may fall on a different part of a cheek.
template <class Emit> void temples(std::span<const Vertex> hair, size_t first, const Shape& look, Emit emit)
{
    auto center = [&](size_t segment) {
        return (hair[first + segment * 2].p + hair[first + segment * 2 + 1].p) * .5f;
    };
    const auto root = center(0);
    if (std::abs(root.y) < .057f || root.z > .068f || root.z < .008f || root.x < .010f)
        return;
    const auto back = center(7);
    const auto axis = root - back;
    if (length(axis) < .001f)
        return;
    Point out = Point{root.x + .006f, 1.19f * root.y, (root.z - .044f) * .52f}.unit();
    Point side = Point{out.y, -out.x, .0f} * (root.y < .0f ? -1.f : 1.f);
    const bool low = root.z < .039f;
    Random r{uint32_t(first * 2654435769u + look.id * 298471u)};
    const int count = low ? 5 : 3;
    for (int k = 0; k < count; ++k)
    {
        const auto offset = side * r.choose(-.0011f, .0011f);
        const float drop = r.choose(.0014f, .0047f) * (low ? 1.35f : .68f);
        const float sweep = r.choose(-.26f, .56f);
        const float arch = r.choose(.00065f, .0019f);
        const float width = r.choose(.000066f, .000136f);
        const float shade = r.choose(.58f, 1.22f);
        const float bend = r.choose(-.0007f, .0008f);
        const auto path = root + offset + side * (sweep * drop) + Point{0, 0, -drop};
        const uint16_t source = uint16_t(first + k * 2);
        const float ambient = std::clamp(.07f + hair[source].ambient, .37f, 1.f);
        std::array<Sample, 8> strand;
        for (int i = 0; i < 8; ++i)
        {
            const float t = float(i) / 7.f;
            const float arc = t * (1.f - t) * 4.f;
            Point point = (back - out * .0027f) * (1.f - t) + path * t;
            point += out * (arch * arc + .00088f * t) + side * (arc * bend);
            strand[i] = {point, {}, out, t, width * (1.f - .89f * t * t), shade, ambient, source};
        }
        Boundary::finish(strand, out);
        emit(std::span<const Sample>(strand));
    }
}

// The callback sees one complete strand, root first. Lengths in metres.
// Work only on the current person's fitted hair. No world-space randomness
// or time integration, so cuts are stable over revisits and mesh streaming.
template <class Emit>
void trace(const Surface& surface, std::span<const Vertex> vertices, const Shape& look, Emit emit,
           const Boundary* hem = nullptr)
{
    if (look.id == 26 || look.id == 33)
        return;
    if (hem)
        hem->extend(vertices, look, emit);
    else
        Boundary(surface, vertices, look).extend(vertices, look, emit);
    const bool cropped = !HairMotion::loose(look.cut);
    for (size_t k = 0; k < vertices.size(); ++k)
    {
        if (!guide(vertices, k))
            continue;
        const size_t first = k;
        k += 2 * Spans + 1;
        const bool root = vertices[first].u > .542f;
        if (root)
            temples(vertices, first, look, emit);
        const bool light = vertices[first].u * 4096.f > 1040.f;
        Random r{uint32_t((first + 581u) * 2654435769u ^ (look.id + 3u) * 2246822519u)};
        const auto firstPoint = vertices[first].p;
        const bool hairPart =
            look.cut == 7 && firstPoint.z > .088f && std::abs(firstPoint.y) < .042f && firstPoint.x > .032f;
        if (!root && !hairPart && r.choose(0, 1) > (light ? .78f : .53f))
            continue;
        std::array<Point, Spans + 1> centers;
        std::array<float, Spans + 1> arc{};
        float distance = 0.f;
        const float lean = r.choose(-.46f, .46f);
        for (int j = 0; j <= Spans; ++j)
        {
            auto& left = vertices[first + j * 2];
            auto& right = vertices[first + j * 2 + 1];
            centers[j] = left.p;
            centers[j] += (right.p - left.p) * (.5f + lean);
            if (j)
                distance += length(centers[j] - centers[j - 1]);
            arc[j] = distance;
        }
        if (distance < (root ? .0045f : .011f) || distance > .70f)
            continue;
        const float scale = root ? .23f : std::min(1.f, distance / .106f);
        // Fill only the roots of a split part. Follow the actual direction
        // of each fitted lock instead of forcing symmetry across the skull.
        const bool onPart = hairPart && std::abs(centers[4].y - centers[0].y) > .019f;
        const bool loose = r.choose(0, 1) < (root ? .44f : cropped ? .21f : .29f);
        const float air = onPart ? r.choose(.004f, .0085f)
                                 : (loose ? r.choose(.0044f, .0122f) : r.choose(.0006f, .0051f)) * scale;
        const float swing =
            onPart ? r.choose(-.0017f, .0017f) : scale * r.choose(-1.f, 1.f) * (loose ? .0142f : .0057f);
        const float radius = r.choose(.000068f, .000147f) * (root ? .52f : onPart ? 1.55f : loose ? .86f : 1.f);
        const float brightness = r.choose(.38f, 1.49f);
        const float phase = r.choose(0, 6.2831853f);
        const float curl = r.choose(2.1f, 9.8f);
        const float wander = r.choose(-.0011f, .0011f) * scale;
        const float start = root || onPart ? 0.f : loose ? r.choose(.0f, .29f) : r.choose(.0f, .14f);
        const float finish = onPart  ? r.choose(.25f, .43f)
                             : root  ? r.choose(.53f, .92f)
                             : loose ? r.choose(.51f, 1.019f)
                                     : r.choose(.83f, 1.038f);
        const int steps = std::clamp(int(7. + distance * 68. * (finish - start)),
                                     root     ? 7
                                     : onPart ? 19
                                              : 12,
                                     MaxSamples - 1);
        std::array<Sample, MaxSamples> strand;
        for (int i = 0; i <= steps; ++i)
        {
            const float age = float(i) / steps;
            const float along = start + (finish - start) * age;
            float position = along * Spans;
            // The long guides spend several spans turning over the crown.
            // Sample their flyaways by distance so the shoulder bend and
            // the last few centimetres are not spanned by a single line.
            if (look.cut == 7 && distance > .18f && !onPart)
            {
                float target = along * distance;
                int a = 0;
                while (a + 1 < Spans && arc[a + 1] <= target)
                    ++a;
                float t = (target - arc[a]) / std::max(.0001f, arc[a + 1] - arc[a]);
                position = a + std::min(1.28f, t);
            }
            const int j = std::min(int(position), Spans - 1);
            auto point = curve(centers[std::max(0, j - 1)], centers[j], centers[j + 1],
                               centers[std::min(j + 2, Spans)], position - j);
            const auto scalp =
                Point{point.x + .006f, point.y * 1.12f, std::max(.0f, point.z - .041f) * .95f}.unit();
            const auto axis = (centers[j + 1] - centers[j]).unit();
            const auto side = axis.cross(scalp).unit();
            const auto normal = side.cross(axis).unit();
            const float phaseAt = phase + age * curl;
            const float bounce = std::sin(phaseAt);
            const float lift = std::sin(age * 2.95f);
            point += normal * (air * lift * (1.f + .19f * bounce) -
                               (root ? .00026f : .002f) * (1.f - age) * (1.f - age));
            point += side * (age * (swing * (.44f + .56f * bounce) + wander * std::sin(2.72f * phaseAt)));
            if (onPart)
            {
                float angle = std::sin(age * 3.14159265f);
                point += scalp * (.003f * angle + .0017f * (1.f - age));
                point.z += .0012f * std::cos(phaseAt);
            }
            if (root && !hairPart)
            {
                auto kick = (centers[0] - centers[3]).unit();
                point += kick * ((.0012f + .0012f * bounce) * (1.f - age));
            }
            const auto source = uint16_t(first + 2 * j);
            const float ambient = std::clamp(vertices[source].ambient + lift * .062f, .16f, 1.f);
            strand[i] = {point,
                         axis,
                         normal,
                         age,
                         radius * (1.f - .86f * age * age * age),
                         brightness * (1.f + .087f * bounce),
                         ambient,
                         source};
        }
        // Ease the direction changes where a guide bends sharply away
        // from a neighbouring lock. Preserve the two anchored endpoints.
        for (int pass = 0; pass < 2; ++pass)
        {
            auto previous = strand[0].center;
            for (int i = 1; i < steps; ++i)
            {
                auto& current = strand[i].center;
                auto a = current;
                current += (previous - current) * .162f;
                current += (strand[i + 1].center - a) * .162f;
                previous = a;
            }
        }
        for (int i = 0; i <= steps; ++i)
        {
            auto& v = strand[i];
            v.tangent = (strand[std::min(i + 1, steps)].center - strand[std::max(i - 1, 0)].center).unit();
            v.radial = v.tangent.cross(v.radial).cross(v.tangent).unit();
        }
        emit(std::span<const Sample>(strand.data(), steps + 1));
    }
}
} // namespace SeoulCast::Fibres
