#pragma once
#include "CastFibres.h"

// Short, individually rooted facial hair. The same follicles follow the
// cheeks, mouth corners and jaw in the close meshes of both renderers.
namespace SeoulCast::Whiskers
{
struct Trim
{
    // Maximum free length (mm), follicles per square mm and fraction of grey.
    float upper{}, chin{}, jaw{}, density{}, silver{};
};
constexpr Trim cut(unsigned id)
{
    switch (id)
    {
    case 11:
        return {.85f, 1.45f, .95f, .33f, 0.f};
    case 13:
        return {6.5f, 4.1f, 1.8f, .68f, .77f};
    case 14:
        return {.64f, 1.06f, .68f, .34f, .08f};
    case 18:
        return {3.4f, 5.7f, 2.6f, .56f, .14f};
    case 23:
        return {1.2f, 1.4f, 1.f, .36f, 0.f};
    case 26:
        return {4.8f, 8.6f, 1.05f, .66f, .12f};
    case 29:
        return {2.4f, 2.2f, 1.66f, .50f, .52f};
    case 31:
        return {5.3f, 12.4f, 6.8f, .74f, .84f};
    case 38:
        return {1.3f, 2.2f, 1.5f, .46f, .02f};
    case 39:
        return {1.6f, 2.4f, 1.75f, .41f, .15f};
    case 43:
        return {6.2f, 8.7f, 1.4f, .62f, .74f};
    case 48:
        return {5.6f, 7.9f, 4.5f, .77f, .09f};
    case 49:
        return {.89f, 1.52f, .93f, .47f, 0.f};
    case 52:
        return {4.7f, 1.86f, 1.15f, .60f, .56f};
    case 55:
        return {3.7f, 6.4f, 4.3f, .66f, .20f};
    case 57:
        return {1.98f, 2.78f, 1.15f, .39f, .04f};
    case 59:
        return {4.85f, 2.44f, .86f, .58f, .05f};
    case 64:
        return {3.2f, 4.8f, 2.17f, .54f, .03f};
    case 66:
        return {1.1f, 1.7f, .83f, .47f, .08f};
    case 69:
        return {6.8f, 11.7f, 7.8f, .79f, .14f};
    case 74:
        return {4.3f, 5.2f, 2.8f, .56f, .38f};
    case 77:
        return {1.24f, 1.37f, 1.02f, .41f, .07f};
    case 80:
        return {5.4f, 10.6f, 2.6f, .74f, .64f};
    case 84:
        return {7.4f, 14.7f, 8.7f, .75f, .21f};
    case 85:
        return {4.8f, 6.9f, 1.7f, .68f, .24f};
    case 89:
        return {1.85f, 2.76f, 1.22f, .52f, .61f};
    case 92:
        return {4.2f, 5.1f, 3.17f, .61f, .04f};
    case 94:
        return {3.45f, 2.77f, 1.21f, .49f, .12f};
    default:
        return {};
    }
}

struct Rig
{
    Blend speech{};
    Inflection expression{};
};

struct Strand
{
    Point root, normal, tip, bow;
    float radius, grey, shade, ambient;
    Point center(float t) const { return root + tip * t + bow * (4.f * t * (1.f - t)); }
    Point tangent(float t) const { return (tip + bow * (4.f - 8.f * t)).unit(); }
    float width(float t) const { return radius * (1.f - .81f * t * t); }
};

inline float fade(float x, float a, float b)
{
    float h = std::clamp((x - a) / (b - a), 0.f, 1.f);
    return h * h * (3.f - 2.f * h);
}

struct Patch
{
    float upper, chin, jaw;
};
// Locate the lip edges in the unshifted face island. Work in the chart for
// placement and in physical space for direction, taper and strand density.
inline Patch region(float u, float v)
{
    v = std::abs(v);
    const float a = std::min(1.f, v / 42.f), arch = a * a;
    const float lip = 530.f + 23.f * arch - 6.f * std::exp(-std::pow(std::abs(a * 4.f - 1.f), 2.f));
    float upper = fade(u, 488.f + v * .42f, 502.f + v * .42f) * fade(u, lip - 1.7f, lip - 9.f) *
                  fade(v, 49.f, 33.f) * (.26f + .74f * fade(v, 0, 10));
    float under = fade(u, 589.f - 24.f * arch, 599.f - 24.f * arch);
    float tuft = fade(v, 24.f, 10.f) * fade(u, 592.f, 600.f) * fade(u, 632.f, 610.f);
    float chin =
        under * fade(u, 601.f - v * .34f, 616.f - v * .31f) * fade(v, 85.f, 39.f) * fade(u, 689.f, 659.f);
    float high = 571.f - v * .55f - 54.f * fade(v, 133.f, 177.f);
    float jaw = fade(u, high - 14.f, high + 19.f) * fade(u, 686.f - v * .33f, 654.f - v * .39f) *
                fade(v, 29.f, 65.f) * fade(v, 244.f, 196.f) * std::max(under, fade(v, 42.f, 63.f));
    return {upper, std::max(chin, tuft), jaw};
}

// A short falloff around the roots attenuates the specular layer and
// keeps some of the beard's value in the street mesh between close-ups.
inline void shade(std::span<Vertex> skin, const Shape& look)
{
    const auto trim = cut(look.id);
    if (!trim.density)
        return;
    for (auto& x : skin)
    {
        if (x.kind != float(Skin) || x.p.x < .005f || x.p.z > .047f)
            continue;
        const float u = x.u * 4096.f - 736.f * (look.skin % 3);
        float v = x.v * 4096.f - 1392.f * (look.skin / 3) - 696.5f;
        if (u < 409.f || u > 690.f || std::abs(v) > 230.f)
            continue;
        auto m = region(u, v);
        const float length = std::max({m.upper * trim.upper, m.chin * trim.chin, m.jaw * trim.jaw});
        float density = trim.density * (1.f - .52f * trim.silver);
        float coverage = 1.f - std::exp(-.114f * length);
        x.ambient *= 1.f - .80f * density * coverage * fade(x.p.x, .005f, .035f);
    }
}

struct Weights
{
    float a, b, c;
    float mix(float x, float y, float z) const { return a * x + b * y + c * z; }
    Point mix(Point x, Point y, Point z) const { return x * a + y * b + z * c; }
    Delta mix(const Delta& x, const Delta& y, const Delta& z) const
    {
        Delta result{};
        for (int d = 0; d < 3; ++d)
        {
            result.move[d] = int8_t(std::lround(mix(x.move[d], y.move[d], z.move[d])));
            result.slope[d] = int8_t(std::lround(mix(x.slope[d], y.slope[d], z.slope[d])));
        }
        return result;
    }
};

constexpr unsigned Limit = 7600;
template <class Emit>
void grow(const Surface& head, std::span<const Vertex> vertices, const Shape& look, Emit emit)
{
    const auto trim = cut(look.id);
    if (!trim.density || vertices.size() != head.poses.size())
        return;
    const float start = 736.f * (look.skin % 3), side = 1392.f * (look.skin / 3) + 696.5f;
    unsigned used = 0;
    const auto& triangles = head.detail;
    for (size_t t = 0; t < triangles.size(); t += 3)
    {
        const auto i = triangles[t], j = triangles[t + 1], k = triangles[t + 2];
        const auto& a = vertices[i];
        if (a.kind != float(Skin) || a.p.z > .044f || a.p.x < -.031f)
            continue;
        const auto& b = vertices[j];
        const auto& c = vertices[k];
        const auto area = (b.p - a.p).cross(c.p - a.p);
        float mm2 = 500000.f * std::sqrt(area.x * area.x + area.y * area.y + area.z * area.z);
        // Key placement by the actual triangle. Splitting the render list
        // into opaque and coverage passes must not move an existing root.
        Fibres::Random rng{(i * 2246822519u) ^ (j * 3266489917u) ^ (k * 374761393u) ^ (look.id * 2654435761u)};
        const auto roll = [&](float lo = 0, float hi = 1) { return rng.choose(lo, hi); };
        const int count = int(std::min(64.f, mm2 * trim.density) + roll());
        for (int l = 0; l < count; ++l)
        {
            float x = std::sqrt(roll()), y = x * roll();
            Weights w{1.f - x, y, x - y};
            float u = w.mix(a.u, b.u, c.u) * 4096.f - start, v = w.mix(a.v, b.v, c.v) * 4096.f - side;
            if (u < 407.f || u > 690.f || std::abs(v) > 230.f)
                continue;
            const auto zone = region(u, v);
            const bool upper = zone.upper > .01f;
            float density = std::max({zone.upper, zone.chin, zone.jaw});
            if (density < .01f)
                continue;
            const auto p = w.mix(a.p, b.p, c.p);
            const auto n = w.mix(a.normal, b.normal, c.normal).unit();
            if (p.x < .008f || n.x < -.54f || p.z < -.107f)
                continue;
            const float s = p.y > 0.f ? 1.f : -1.f;
            float flow = std::sin(196.f * p.y + 73.f * p.z + float(look.id));
            float length = std::max({trim.upper * zone.upper, trim.chin * zone.chin, trim.jaw * zone.jaw});
            if (!upper && zone.chin < zone.jaw)
                density *= .59f;
            if (roll() > density * (.86f + .12f * flow) || length < .48f)
                continue;
            Point d{.04f + roll(-.17f, .13f), s * (upper ? .64f : -.28f) + roll(-.34f, .34f) + flow * .14f,
                    -1.f};
            d = (d - n * (d.x * n.x + d.y * n.y + d.z * n.z)).unit();
            const auto across = d.cross(n).unit();
            float lift = roll(.29f, .84f) + (upper ? .04f : .13f);
            float size = .001f * length * roll(.61f, 1.11f);
            Point end = (d + n * lift).unit() * size;
            const float arc = roll(.06f, .16f);
            Point bow = (n * arc + across * roll(-.13f, .13f)) * size;
            const float grey = roll() < trim.silver ? roll(.46f, 1.f) : 0.f;
            Strand blade{p - n * .000055f,
                         n,
                         end,
                         bow,
                         roll(.000046f, .000092f),
                         grey,
                         roll(.49f, 1.29f),
                         w.mix(a.ambient, b.ambient, c.ambient)};
            Rig rig;
            for (size_t q = 1; q < ActionCount; ++q)
                rig.speech[q] = w.mix(head.poses[i][q], head.poses[j][q], head.poses[k][q]);
            const auto& poses = head.muscles.poses;
            if (!poses.empty())
                for (size_t q = 0; q < AccentCount; ++q)
                    rig.expression[q] = w.mix(poses[i][q], poses[j][q], poses[k][q]);
            emit(blade, rig);
            if (++used >= Limit)
                return;
        }
    }
}
} // namespace SeoulCast::Whiskers
