#pragma once
#include "Metro.h"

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
            if (i % 6 == 0)
            {
                auto post = [&](float l, float r, float bot, float top, uint32_t c) {
                    solid.quad(at(a, l, bot), at(a, r, bot), at(a, r, top), at(a, l, top), c);
                };
                post(x, x + side * .29f, -1, 7.4f, 0x49536c);
                post(x, x - side * 3, 7.15f, 7.54f, 0x445369);
                neon(at(a, x, 7.14f), at(a, x - side * 3, 7.14f), at(a, x - side * 3, 7.31f), at(a, x, 7.31f),
                     0xb5efff);
                t.bulbs.push_back(at(a, x - side * 2, 7));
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
    // Start gantry, illuminated bridges and marker fins.
    for (size_t i = 0; i < path.size(); i++)
    {
        const auto& a = path[i];
        if (i != 12 && i % 74 != 47)
            continue;
        auto beam = [&](float l, float r, float low, float high, uint32_t color) {
            solid.quad(at(a, l, low), at(a, r, low), at(a, r, high), at(a, l, high), color);
        };
        for (float side : {-1.f, 1.f})
        {
            beam(side * 10.9f, side * 12.1f, -2, 12, 0x303749);
            neon(at(a, side * 10.88f, 1), at(a, side * 11.12f, 1), at(a, side * 11.12f, 11),
                 at(a, side * 10.88f, 11), 0x25efff);
        }
        beam(-12, 12, 8, 12, 0x152038);
        Rail front = a;
        front.p.x -= a.z * .1f;
        front.p.z += a.x * .1f;
        neon(at(front, -12, 8), at(front, 12, 8), at(front, 12, 8.16f), at(front, -12, 8.16f), 0xffab58);
        screen(at(front, -7, 8.35f), at(front, 7, 8.35f), 3.5f, i == 12 ? 6 : int(i % 5));
    }
    auto& pool = t.meshes[Water];
    pool.quad({-900, -900, 0}, {1400, -900, 0}, {1400, 1400, 0}, {-900, 1400, 0}, 0x0e2744);
}
} // namespace Metro::Neon
