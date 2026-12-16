#pragma once
#include "Spire.h"

// New build around the elevated circuit. Metres in the local east/south
// plane, with the circuit's own water level at zero. No extra physics map.
namespace Metro::Neon
{
struct Gallery
{
    // Connection runs between the centres of two guaranteed anchor towers.
    int i, j;
    bool northSouth;
    float sill;
    bool meets(int column, int row) const
    {
        return (column == i && row == j) ||
               (column == i + (northSouth ? 0 : 2) && row == j + (northSouth ? 2 : 0));
    }
};
constexpr Gallery galleries[] = {{-5, 0, false, 59}, {-1, -5, true, 64}, {1, -2, true, 60}, {0, 3, true, 55}};
constexpr uint32_t terraceTag = 15u << 24;
struct Terraces : Architecture::Envelope
{
    static constexpr uint32_t ivory = 0xede7d5, basalt = 0x384253, bronze = 0xd9a16d, light = 0xffdda0;
    static constexpr uint32_t tint[] = {0x839dae, 0x828d99, 0x678691, 0x9e9c91};
    static Point lerp(Point a, Point b, float t)
    {
        return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, a.h + (b.h - a.h) * t};
    }
    // Four different tower sections. The offset and twist are shared by
    // stacked units so gaps cannot open at an intermediate mechanical floor.
    void tower(float width, float height, int style, bool beacon) const
    {
        constexpr int sides = 24;
        auto floors = std::max(13, int(std::round(height / 3.75f)));
        float storey = height / floors;
        float turn = beacon ? .93f : style == 0 ? .47f : style == 2 ? -.36f : 0.f;
        float shape = style == 0 ? .88f : style == 1 ? .45f : style == 2 ? .69f : .56f;
        auto at = [&](int n, float h, float lip) {
            float a = (n % sides) * tau / sides;
            auto radius = [&](float v) {
                return std::abs(v) < .0001f ? 0.f : std::copysign(std::pow(std::abs(v), shape), v);
            };
            float s = h / height;
            float taper = beacon ? 1 - .27f * s : 1 - .055f * s + .047f * std::cos(s * tau);
            float u = (width * taper + lip) * radius(std::cos(a));
            float v = (width * taper * (style == 0 ? .81f : .886f) + lip) * radius(std::sin(a));
            float cs = std::cos(s * turn), sn = std::sin(s * turn);
            return Point{x + u * cs - v * sn, z + u * sn + v * cs, h};
        };
        uint32_t apron = style == 0 || style == 3 ? ivory : style == 1 ? basalt : bronze;
        auto panel = style == 1 ? Enamel : style == 2 ? Brass : Porcelain;
        // Curtain panels are recessed behind a folded sill. Project the
        // vertical fins on the same glass edge and expose both returns.
        int step = beacon ? 2 : style == 2 ? 4 : 3;
        for (int floor = 0; floor < floors; floor += step)
        {
            int level = std::min(floors, floor + step);
            float a = storey * floor, b = storey * level;
            bool roof = level == floors;
            bool terrace = roof || (level % (step * 3) == 0);
            float cap = roof ? 1.8f : terrace ? 1.21f : .49f;
            float out = terrace ? 1.15f : .36f;
            float shelf = b - cap;
            float u = style * 11.f + std::floor(x * .19f + z * .31f);
            for (int n = 0; n < sides; ++n)
            {
                int m = n + 1;
                auto p = at(n, a, 0), q = at(m, a, 0), r = at(m, shelf, 0), s = at(n, shelf, 0);
                auto bays = std::max(1.f, std::round(std::hypot(q.x - p.x, q.z - p.z) / 2.3f));
                bool back = style == 1 && n % 6 < 2;
                if (back)
                    skin(p, q, r, s, 0x576171, Enamel);
                else
                    window(p, q, r, s, u, u + bays, float(floor), float(level - floor), tint[style]);
                u += bays;
                auto f = at(n, shelf, out), g = at(m, shelf, out), h = at(m, b, out), k = at(n, b, out);
                if (!terrace)
                    skin(s, r, g, f, basalt, Recess);
                skin(f, g, h, k, terrace ? apron : style == 1 ? bronze : 0x738697, terrace ? panel : Aluminium);
                if (terrace)
                {
                    auto p0 = at(n, shelf, .34f), p1 = at(m, shelf, .34f);
                    auto q0 = at(n, shelf, .73f), q1 = at(m, shelf, .73f);
                    skin(s, r, p1, p0, 0x726355, Recess);
                    skin(p0, p1, q1, q0, light, Guide);
                    skin(q0, q1, g, f, 0x726355, Recess);
                    // Visible from above: close the parapet against the next tier.
                    if (roof)
                    {
                        auto v = frame.add({x, z, b}, site | basalt, Recess);
                        frame.add(k, site | basalt, Recess);
                        frame.add(h, site | basalt, Recess);
                        frame.tri(v, v + 1, v + 2);
                    }
                }
                if (!roof)
                    skin(k, h, at(m, b, 0), at(n, b, 0), basalt, Recess);
                if (n % (beacon || style == 1 ? 1 : 2) == 0)
                {
                    float depth = style == 1 ? 1.18f : beacon ? .96f : .51f;
                    auto p0 = lerp(p, q, .072f), s0 = lerp(s, r, .072f);
                    auto e = at(n, a, depth), j = at(n, shelf, depth);
                    auto f0 = lerp(e, at(m, a, depth), .072f), j0 = lerp(j, at(m, shelf, depth), .072f);
                    fold(p, p0, s0, s, e, f0, j0, j, apron, panel);
                    if (beacon && n % 4 == 0)
                    {
                        auto lo = at(n, a, depth + .018f), hi = at(n, shelf, depth + .018f);
                        skin(lo, lerp(lo, f0, .61f), lerp(hi, j0, .61f), hi, light, Guide);
                    }
                }
            }
        }
        // Recessed mechanical lantern and raised fins at the roofline.
        int fins = beacon ? 24 : 12;
        for (int i = 0; i < fins; ++i)
        {
            auto top = [&](int j, float h, float scale) {
                auto p = at(j * (sides / fins), height, 0);
                return Point{x + (p.x - x) * scale, z + (p.z - z) * scale, height + h};
            };
            auto crown = [&](int j) { return beacon ? 13.f + 9.f * std::cos(2 * tau * j / fins) : 3.3f; };
            auto p = top(i, 0, .55f), q = top(i + 1, 0, .55f);
            auto s = top(i, crown(i), .55f), r = top(i + 1, crown(i + 1), .55f);
            skin(p, q, r, s, 0x536373, Recess);
            skin(s, r, top(i + 1, crown(i + 1) + .42f, .55f), top(i, crown(i) + .42f, .55f),
                 beacon ? light : ivory, beacon ? Guide : Porcelain);
            auto hub = frame.add({x, z, height + 3.72f}, site | basalt, Recess);
            frame.add(top(i, crown(i) + .42f, .55f), site | basalt, Recess);
            frame.add(top(i + 1, crown(i + 1) + .42f, .55f), site | basalt, Recess);
            frame.tri(hub, hub + 1, hub + 2);
            if (beacon)
            {
                auto a = top(i, 0, .875f), b = top(i, crown(i) + 1.3f, .8f);
                skin(a, b, s, p, ivory, Porcelain);
                skin(a, lerp(a, top(i + 1, 0, .875f), .17f), lerp(b, top(i + 1, crown(i) + 1.3f, .8f), .17f), b,
                     bronze, Brass);
            }
        }
    }
    // Raised glazed concourse linking the two hosts. Follow the shallow
    // camber with short sections for the light trough and clerestory.
    void crossing(const Gallery& span) const
    {
        auto point = [&](float t, float u, float h) {
            float z0 = span.sill + 1.56f * std::cos((t - 51) * tau / 102.f);
            float w = u + .8f * std::sin(t * tau / 102.f);
            float e = 250 + span.i * 51.f, s = 250 + span.j * 51.f;
            return span.northSouth ? Point{e - w, s + t, z0 + h} : Point{e + t, s + w, z0 + h};
        };
        for (int i = 0; i < 34; ++i)
        {
            float a = i * 3.f, b = a + 3.f;
            auto layer = [&](float l, float low, float r, float high, uint32_t color, Surface trim) {
                skin(point(a, l, low), point(b, l, low), point(b, r, high), point(a, r, high), color, trim);
            };
            layer(-4.23f, 6.74f, 4.23f, 6.74f, 0x85919b, Enamel);
            layer(3.86f, -1.42f, -3.86f, -1.42f, 0x675042, Enamel);
            for (float d : {-1.f, 1.f})
            {
                layer(d * 3.62f, 5.76f, d * 4.23f, 6.74f, ivory, Porcelain);
                layer(d * 3.62f, 5.57f, d * 3.62f, 5.76f, light, Guide);
                layer(d * 3.69f, 0, d * 3.62f, 1.12f, basalt, Recess);
                layer(d * 3.86f, -1.42f, d * 3.69f, 0, ivory, Porcelain);
                layer(d * 3.52f, -1.43f, d * 3.22f, -1.43f, light, Guide);
                for (float u : {.48f, 1.37f, 2.26f})
                {
                    layer(d * u, -1.43f, d * u, -1.81f, bronze, Brass);
                    layer(d * u, -1.81f, d * (u + .13f), -1.81f, basalt, Aluminium);
                    layer(d * (u + .13f), -1.81f, d * (u + .13f), -1.43f, bronze, Brass);
                }
                float u = 3.58f * d;
                window(point(a, u, 1.12f), point(b, u, 1.12f), point(b, u, 5.57f), point(a, u, 5.57f), i * 2.f,
                       (i + 1) * 2.f, 14, 1, 0xf8d8b4);
                layer(d * 3.74f, 1, d * 3.74f, 1.18f, bronze, Brass);
                bool odd = i % 2 == 0;
                float bottom = odd ? a : b, high = odd ? b : a;
                float v = 3.67f * d;
                skin(point(bottom - .155f, v, 1), point(bottom + .155f, v, 1), point(high + .155f, v, 5.69f),
                     point(high - .155f, v, 5.69f), ivory, Porcelain);
            }
        }
    }
};
} // namespace Metro::Neon
