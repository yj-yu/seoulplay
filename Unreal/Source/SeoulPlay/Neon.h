#pragma once
#include "Metro.h"
#include "Skyline.h"

namespace Metro::Neon
{
// Isolate the fictional district from geographic tiles and navigation data.
inline constexpr Key key{48, 48};
inline constexpr float origin = 24000;
inline constexpr int id = 4, laps = 2;
inline Pos world(Point p)
{
    return {origin + p.x, -origin - p.z};
}
struct Rail
{
    Point p;
    float x, z, run;
};
inline const std::vector<Rail>& road()
{
    static const auto result = []() {
        // Closed Catmull-Rom centre line. The western grid straight rises to the north bend.
        constexpr Point knots[] = {
            {58, 349, 38},  {58, 230, 39},  {58, 115, 42},  {84, 59, 44},   {154, 44, 45},  {273, 44, 42},
            {399, 57, 38},  {450, 108, 36}, {440, 168, 36}, {380, 206, 38}, {298, 207, 42}, {233, 236, 43},
            {231, 302, 42}, {304, 338, 39}, {394, 338, 36}, {445, 376, 35}, {425, 436, 34}, {327, 454, 35},
            {205, 454, 36}, {112, 443, 37}, {67, 409, 38}};
        constexpr int n = sizeof(knots) / sizeof(*knots);
        std::vector<Rail> out;
        float run = 0;
        for (int i = 0; i < n; ++i)
        {
            auto a = knots[(i + n - 1) % n], b = knots[i], c = knots[(i + 1) % n], d = knots[(i + 2) % n];
            int steps = int(std::ceil(std::hypot(c.x - b.x, c.z - b.z) / 4.f));
            for (int j = 0; j < steps; j++)
            {
                float t = float(j) / steps;
                auto cubic = [&](float v0, float v1, float v2, float v3) {
                    return v1 + .5f * t *
                                    ((v2 - v0) +
                                     t * ((2 * v0 - 5 * v1 + 4 * v2 - v3) + t * (-v0 + 3 * v1 - 3 * v2 + v3)));
                };
                Point p{cubic(a.x, b.x, c.x, d.x), cubic(a.z, b.z, c.z, d.z), cubic(a.h, b.h, c.h, d.h)};
                if (!out.empty())
                    run += std::hypot(p.x - out.back().p.x, p.z - out.back().p.z);
                out.push_back({p, 0, 0, run});
            }
        }
        for (size_t i = 0; i < out.size(); i++)
        {
            auto a = out[(i + out.size() - 1) % out.size()].p, b = out[(i + 1) % out.size()].p;
            float len = std::hypot(b.x - a.x, b.z - a.z);
            out[i].x = (a.z - b.z) / len;
            out[i].z = (b.x - a.x) / len;
        }
        return out;
    }();
    return result;
}
inline Point at(const Rail& a, float offset, float h)
{
    return {a.p.x + a.x * offset, a.p.z + a.z * offset, a.p.h + h};
}

// Closed cross-sections at road height. The local axis runs along the
// rail tangent. Positive u is to the driver's right, even at the hairpin.
struct Viaduct
{
    const Rail& rail;
    Mesh& solid;
    using M = Architecture::Envelope;
    Point point(float u, float h, float ahead) const
    {
        auto p = at(rail, u, h);
        return {p.x + rail.z * ahead, p.z - rail.x * ahead, p.h};
    }
    void box(float u, float h, float depth, float width, float high, float length, uint32_t paint,
             M::Surface finish = M::Enamel) const
    {
        auto p = [&](int s, int y, int f) {
            return point(u + width * .5f * s, h + high * .5f * y, depth + length * .5f * f);
        };
        auto face = [&](Point a, Point b, Point c, Point d) {
            solid.quad(a, b, c, d, paint | terraceTag, 0, 0, float(finish));
        };
        for (int d : {-1, 1})
        {
            face(p(-d, -1, d), p(d, -1, d), p(d, 1, d), p(-d, 1, d));
            face(p(-d, d, 1), p(d, d, 1), p(d, d, -1), p(-d, d, -1));
            face(p(d, -1, d), p(d, -1, -d), p(d, 1, -d), p(d, 1, d));
        }
    }
    void mast(float side) const
    {
        box(side * 11.14f, 3.28f, 0, .32f, 8.26f, .35f, 0x8295a3, M::Aluminium);
        box(side * 11.14f, .11f, 0, .59f, 3.22f, .68f, 0x475962);
        box(side * 9.46f, 7.42f, 0, 3.69f, .28f, .48f, 0xc5ceca, M::Aluminium);
        box(side * 9.16f, 7.252f, 0, 2.93f, .081f, .34f, 0xc4e5f5, M::Guide);
    }
    void support() const
    {
        for (float side : {-1.f, 1.f})
        {
            box(side * 5.42f, -rail.p.h * .5f, 0, 3.25f, rail.p.h - 2.06f, 4.06f, 0xa2a6a3, M::Porcelain);
            box(side * 5.42f, -3.56f, 0, 6.89f, 2.6f, 4.08f, 0xa2a6a3, M::Porcelain);
            box(side * 5.42f, 2 - rail.p.h, 0, 5.32f, 4.08f, 5.57f, 0x495568);
        }
        box(0, -2.11f, 0, 21.8f, 1.54f, 3.65f, 0x67717e, M::Aluminium);
    }
    void gantry() const
    {
        for (float side : {-1.f, 1.f})
        {
            box(side * 11.58f, 5.33f, 0, 1.41f, 14.6f, 1.71f, 0x35445a);
            for (float z : {-.82f, .82f})
            {
                box(side * 11.61f, 5.38f, z, 1.53f, 14.6f, .18f, 0xb4c7d2, M::Aluminium);
                box(side * 11.26f, 6.08f, z * 1.138f, .21f, 9.55f, .068f, 0xade7e7, M::Guide);
            }
        }
        box(0, 10.17f, 0, 21.8f, 4.1f, 1.52f, 0x1b2638);
        box(0, 12.33f, 0, 24.88f, .36f, 1.96f, 0xc4b7a8, M::Aluminium);
        box(0, 8.11f, 0, 21.93f, .31f, 1.67f, 0x777e88, M::Aluminium);
        box(0, 7.96f, -.831f, 21.86f, .144f, .14f, 0xffb979, M::Guide);
        for (int i = -4; i <= 4; ++i)
            box(i * 2.35f, 7.93f, 0, 1.21f, .098f, .43f, 0xffe6b2, M::Guide);
        // A narrow bezel around the same printed event board.
        box(0, 10.1f, -.78f, 14.35f, 3.75f, .15f, 0x536475, M::Aluminium);
        for (float side : {-1.f, 1.f})
            for (int k = 0; k < 6; ++k)
                box(side * 8.91f, 8.69f + .57f * k, -.83f, 2.68f, .14f, .29f, 0x718191, M::Recess);
    }
    // Three matched pairs sit below the SKYLINE board. The material
    // samples the actual event state, so pause and rewind stop the lamps.
    void grid() const
    {
        box(0, 7.43f, -.29f, 9.55f, 1.21f, 1.01f, 0x1f2734, M::Recess);
        for (float side : {-1.f, 1.f})
            for (int row = 0; row < 3; ++row)
            {
                float u = side * (1.02f + row * 1.47f);
                auto rim = [&](int step, float radius, float t) {
                    float angle = -step * M::tau / 20;
                    return point(u + radius * std::cos(angle), 7.42f + radius * std::sin(angle), t);
                };
                auto hub = solid.add(point(u, 7.42f, -1.12f), terraceTag | 0x251e1a, float(128 + row));
                for (int k = 0; k < 20; ++k)
                {
                    auto p = rim(k, .431f, -1.09f), q = rim(k + 1, .431f, -1.09f);
                    solid.quad(rim(k, .55f, -.79f), rim(k + 1, .55f, -.79f), q, p, terraceTag | 0x697889, 0, 0,
                               120);
                    auto edge = solid.add(p, terraceTag | 0x251e1a, float(128 + row));
                    solid.add(q, terraceTag | 0x251e1a, float(128 + row));
                    solid.tri(hub, edge, edge + 1);
                }
            }
    }
    void chevron(float side) const
    {
        // The forward tip faces the inside of the approaching bend.
        // Angle the panels into view without hanging over the track.
        box(side * 11.86f, 1.05f, 0, .22f, 2.46f, .34f, 0x98a9ba, M::Aluminium);
        box(side * 11.44f, 1.04f, 0, 1.18f, .27f, .43f, 0x546678);
        auto p = [&](float tip, float h, float depth) {
            return point(side * (11.86f - .754f * tip - .657f * depth), 2.62f + h, .657f * tip - .754f * depth);
        };
        auto face = [&](Point a, Point b, Point c, Point d, uint32_t paint, M::Surface trim) {
            if (side < 0)
                std::swap(b, d);
            solid.quad(a, b, c, d, paint | terraceTag, 0, 0, float(trim));
        };
        for (float s : {-1.f, 1.f})
        {
            face(p(-s, -.865f, .1f * s), p(s, -.865f, .1f * s), p(s, .865f, .1f * s), p(-s, .865f, .1f * s),
                 0x1c2130, M::Recess);
            face(p(-s, .865f * s, .1f), p(s, .865f * s, .1f), p(s, .865f * s, -.1f), p(-s, .865f * s, -.1f),
                 0xcdc5ad, M::Aluminium);
            face(p(s, .865f * s, .1f), p(s, -.865f * s, .1f), p(s, -.865f * s, -.1f), p(s, .865f * s, -.1f),
                 0x959fbd, M::Aluminium);
            for (float x : {-.075f, .744f})
                face(p(x, 0, .13f), p(x - .54f, s * .689f, .13f), p(x - .85f, s * .689f, .13f),
                     p(x - .31f, 0, .13f), 0xffad39, M::Guide);
        }
    }
};

inline void district(Tile& t, Mesh& signs)
{
    t.key = key;
    t.east = t.south = origin;
    t.height.fill(0);
    t.cover.fill(3);
    auto& solid = t.meshes[Solid];
    auto& asphalt = t.meshes[Asphalt];
    auto& path = road();
    auto neon = [&](Point a, Point b, Point c, Point d, uint32_t color) {
        solid.quad(a, b, c, d, color, 1, 1, -8);
    };
    for (size_t i = 0; i < path.size(); i++)
    {
        auto a = path[i], b = path[(i + 1) % path.size()];
        t.roads.push_back({a.p, b.p, 10.6f, 1, 3});
        auto strip = [&](Mesh& m, float l, float r, float rise, uint32_t color) {
            m.quad(at(a, l, rise), at(b, l, rise), at(b, r, rise), at(a, r, rise), color, 1, (r - l) / 5.3f);
        };
        strip(asphalt, -11, 11, 0, 0x454953);
        strip(solid, 10.9f, -10.9f, -1.72f, 0x435062);
        Viaduct pier{a, solid};
        if (i % 14 == 0)
            pier.support();
        const auto& exit = path[(i + 4) % path.size()];
        const auto& approach = path[(i + path.size() - 4) % path.size()];
        float curvature = approach.x * exit.z - approach.z * exit.x;
        if (i % 3 == 0)
            for (float l : {-5.3f, 0.f, 5.3f})
                strip(solid, l - .077f, l + .077f, .028f, 0xe2edf3);
        float bend = a.x * b.z - a.z * b.x;
        for (float side : {-1.f, 1.f})
        {
            float x = side * 10.8f;
            uint32_t color = side * bend < -.033f ? 0xff982e : (side < 0 ? 0x7ec2cd : 0xddd2bc);
            strip(solid, side * 9.36f, side * 9.53f, .035f, 0xf2f4fc);
            strip(solid, side * 9.67f, side * 10.78f, .03f, i % 2 ? 0x272a38 : color);
            solid.quad(at(a, x, -1.2f), at(b, x, -1.2f), at(b, x, 1.22f), at(a, x, 1.22f), 0x303447);
            if (i % 4 == 0 || side * bend < -.033f)
                neon(at(a, x - side * .04f, .78f), at(b, x - side * .04f, .78f), at(b, x - side * .04f, .92f),
                     at(a, x - side * .04f, .92f), color);
            strip(solid, x, x + side * .52f, 1.22f, 0x879bb1);
            auto casing = [&](float u, float low, float v, float high, uint32_t paint) {
                solid.quad(at(a, side * u, low), at(b, side * u, low), at(b, side * v, high),
                           at(a, side * v, high), paint | terraceTag, 0, 0, float(Viaduct::M::Aluminium));
            };
            casing(11.32f, 1.22f, 11.32f, -1.24f, 0x8392a3);
            casing(11.32f, -1.24f, 10.9f, -1.72f, 0xc5cdd7);
            casing(10.8f, 1.23f, 10.71f, 1.16f, 0xcad8de);
            // Keep gate posts and lamp bases out of the arrow panels.
            if (i % 3 == 1 && side * curvature < -.196f && i % 74 != 47)
                pier.chevron(side);
            if (i % 6 == 0)
            {
                if (i != 12 && i % 74 != 47)
                {
                    pier.mast(side);
                    t.bulbs.push_back(at(a, x - side * 2, 7));
                }
                else
                    t.bulbs.push_back(at(a, side * 9.4f, 7.82f));
            }
        }
    }
    // Starting grid and painted finish line.
    auto start = path[0];
    auto rect = [&](float l, float r, float from, float to) {
        auto p = [&](float x, float f) {
            return Point{start.p.x + x, start.p.z - f, start.p.h + .055f + f * .005f};
        };
        solid.quad(p(l, from), p(r, from), p(r, to), p(l, to), 0xf8fafa);
    };
    for (int j = -16; j < 16; j++)
        rect(j * .6f, (j + 1) * .6f, .6f * (j & 1), .6f * (1 + (j & 1)));
    for (float x : {-6.f, 0.f, 6.f})
    {
        rect(x - 1.55f, x + 1.55f, 3, 3.18f);
        for (float side : {-1.f, 1.f})
            rect(x + side * 1.55f, x + side * 1.71f, 3, 5);
    }
    // Chamfered glass towers and podiums around the expressway. Keep the
    // full bounding cylinder clear of the roadway, including at the hairpin.
    auto screen = [&](Point a, Point b, float h, int ad) {
        float v = (25 + ad) / 32.f;
        auto k = signs.add(a, 0xffffff, .002f, v + .03095f);
        signs.add(b, 0xffffff, .998f, v + .03095f);
        b.h += h;
        a.h += h;
        signs.add(b, 0xffffff, .998f, v + .0003f);
        signs.add(a, 0xffffff, .002f, v + .0003f);
        signs.tri(k, k + 1, k + 2);
        signs.tri(k, k + 2, k + 3);
    };
    constexpr uint32_t colors[] = {0x82c6ce, 0xf4d2a4, 0x829fc3, 0xc69052, 0xbad4c6, 0xc9d6dd};
    unsigned state = 2035;
    auto randomUnit = [&]() {
        state = state * 1664525u + 1013904223u;
        return float(state >> 8) / 16777216.f;
    };
    auto& glass = t.meshes[Office];
    for (int i = -12; i <= 12; i++)
        for (int j = -12; j <= 12; j++)
        {
            float x = 250 + 51 * i, z = 250 + 51 * j;
            float distance = 1e6f;
            for (auto& a : path)
                distance = std::min(distance, std::hypot(x - a.p.x, z - a.p.z));
            if (distance < 32 || distance > 580)
                continue;
            float radius = std::min(14.f + randomUnit() * 9, (distance - 16) * .7f);
            float top = 56 + randomUnit() * randomUnit() * 205;
            if (distance < 70)
                top = std::min(127.f, top);
            if (i == -4 && j == -5)
                top = 226;
            int theme = int(randomUnit() * 6);
            bool host = false;
            for (auto& hall : galleries)
                host |= hall.meets(i, j);
            bool beacon =
                (i == -4 && j == -5) || (i == 5 && j == -4) || (i == 4 && j == 1) || (i == -2 && j == 5);
            int mix = (i * 19 + j * 13 + 400) & 7;
            if (host || beacon || (distance < 120 && mix < 5))
            {
                // Fixed host sites connect both ends of each concourse.
                // Preserve an outer clearance cylinder even on the tight bend.
                float reach = std::min({radius, 19.6f, (distance - 14) * .674f});
                int type = beacon ? 0 : (i * 31 + j * 7 + theme + 800) % 4;
                if (host)
                    top = std::max(top, 96.f);
                if (beacon)
                    top = (j == -5 ? 226.f : 171.f);
                Terraces{{solid, glass, terraceTag, x, z}}.tower(reach, top, type, beacon);
                continue;
            }
            auto accent = colors[theme];
            float notch = radius * (.15f + .42f * randomUnit());
            float cut = radius - notch;
            float corners[][2] = {{-cut, -radius}, {cut, -radius}, {radius, -cut}, {radius, cut},
                                  {cut, radius},   {-cut, radius}, {-radius, cut}, {-radius, -cut}};
            auto tier = [&](float bot, float roof, float scale, bool crown) {
                for (int n = 0; n < 8; n++)
                {
                    auto pt = [&](int e, float h, float s) {
                        return Point{x + corners[e % 8][0] * s, z + corners[e % 8][1] * s, h};
                    };
                    Point a = pt(n, bot, scale), b = pt(n + 1, bot, scale);
                    float span = std::hypot(b.x - a.x, b.z - a.z);
                    glass.quad(a, b, pt(n + 1, roof, scale), pt(n, roof, scale),
                               theme % 2 ? 0x91a9c4 : 0x7d96b7, span / 18, (roof - bot) / 14, theme * 3.f);
                    uint32_t lid = solid.add({x, z, roof}, 0x222937);
                    solid.add(pt(n, roof, scale), 0x293448);
                    solid.add(pt(n + 1, roof, scale), 0x293448);
                    solid.tri(lid, lid + 1, lid + 2);
                    auto band = [&](float base, float height, float outset, bool glow) {
                        auto p = pt(n, base, scale + outset), q = pt(n + 1, base, scale + outset);
                        auto r = pt(n + 1, base + height, scale + outset),
                             s = pt(n, base + height, scale + outset);
                        if (glow)
                            neon(p, q, r, s, accent);
                        else
                            solid.quad(p, q, r, s, 0x203048);
                    };
                    band(roof - 1.6f, 1.6f, .006f, false);
                    if (crown && theme % 2 == 0)
                        band(roof - 1.1f, .23f, .009f, true);
                    for (float h = bot + 12; h < roof - 5; h += 16)
                        band(h, .76f, .004f, false);
                    if (n % 2 == 0 && distance < 250)
                    {
                        float s = scale + .005f;
                        auto line = [&](float f, float h) {
                            auto p = pt(n, h, s), q = pt(n + 1, h, s);
                            return Point{p.x + (q.x - p.x) * f, p.z + (q.z - p.z) * f, h};
                        };
                        for (float f : {.02f, .97f})
                        {
                            if (theme == 0 && crown)
                                neon(line(f, bot), line(f + .012f, bot), line(f + .012f, roof), line(f, roof),
                                     accent);
                        }
                        if (bot == 0 && roof > 55 && span > 14 && randomUnit() < .19f)
                            screen(pt(n + 1, 41, scale + .016f), pt(n, 41, scale + .016f), span * .31f,
                                   int(randomUnit() * 6));
                    }
                }
            };
            tier(0, top * .81f, 1, false);
            tier(top * .81f, top, .79f, true);
            if (theme % 2 == 0)
            {
                tier(top, top + 6, .43f, false);
                neon({x, z, top + 6}, {x + .36f, z, top + 6}, {x + .36f, z, top + 23}, {x, z, top + 23},
                     accent);
            }
        }
    for (auto& span : galleries)
        Terraces{{solid, glass, terraceTag, 0, 0}}.crossing(span);
    // Start gantry, illuminated bridges and marker fins.
    for (size_t i = 0; i < path.size(); i++)
    {
        const auto& a = path[i];
        if (i != 12 && i % 74 != 47)
            continue;
        Viaduct{a, solid}.gantry();
        if (i == 12)
            Viaduct{a, solid}.grid();
        Rail front = a;
        front.p.x -= a.z * .88f;
        front.p.z += a.x * .88f;
        screen(at(front, -7, 8.35f), at(front, 7, 8.35f), 3.5f, i == 12 ? 6 : int(i % 5));
    }
    auto& pool = t.meshes[Water];
    pool.quad({-900, -900, 0}, {1400, -900, 0}, {1400, 1400, 0}, {-900, 1400, 0}, 0x0e2744);
}
} // namespace Metro::Neon
