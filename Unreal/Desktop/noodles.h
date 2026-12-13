#pragma once
#include "supper.h"
#include "civic.h"

inline void noodles(Tile& tile, Mesh& signs)
{
    if (tile.key != tileOf(Supper::door))
        return;
    float x = float(Supper::door.x - tile.east), z = float(-Supper::door.y - tile.south);
    float h = tile.sample(x, z);
    auto point = [&](float u, float v, float y) { return Point{x + u, z - v, h + y}; };
    Mesh& m = tile.meshes[Solid];
    auto box = [&](float l, float r, float a, float b, float low, float high, uint32_t color,
                   bool solid = false, bool lit = false) {
        Point p[8];
        for (int i = 0; i < 8; i++)
            p[i] = point(i & 1 ? r : l, i & 2 ? b : a, i & 4 ? high : low);
        for (auto f : std::array<std::array<int, 4>, 6>{
                 {{0, 1, 3, 2}, {4, 6, 7, 5}, {0, 4, 5, 1}, {3, 7, 6, 2}, {0, 2, 6, 4}, {1, 5, 7, 3}}})
            m.quad(p[f[0]], p[f[1]], p[f[2]], p[f[3]], color, 1, 1, lit ? -8.f : 0.f);
        if (solid)
        {
            Parcel wall{};
            wall.x0 = x + l;
            wall.x1 = x + r;
            wall.z0 = z - b;
            wall.z1 = z - a;
            wall.ring = {p[0], p[1], p[3], p[2]};
            tile.buildings.push_back(std::move(wall));
        }
    };
    auto board = [&](float l, float r, float v, float lo, float hi, int row, int size) {
        Civic::face(signs, point(l, v, lo), point(r, v, lo), point(r, v, hi), point(l, v, hi), Civic::Diner,
                    row, size);
    };
    auto vessel = [&](float u, float v, float y0, float y1, float r0, float r1, uint32_t color,
                      bool lit = false) {
        auto edge = [&](int i, float r, float height) {
            double angle = i * .2617993878;
            return point(u + r * float(std::cos(angle)), v + r * float(std::sin(angle)), height);
        };
        for (int i = 0; i < 24; i++)
        {
            m.quad(edge(i, r0, y0), edge(i + 1, r0, y0), edge(i + 1, r1, y1), edge(i, r1, y1), color, 1, 1,
                   lit ? -8.f : 0.f);
            auto k = m.add(edge(i, r1, y1), color);
            m.add(edge(i + 1, r1, y1), color);
            m.add(point(u, v, y1), color);
            m.tri(k, k + 1, k + 2);
        }
    };
    constexpr uint32_t iron = 0x21353a, red = 0xaa4431, cedar = 0xb76736, cream = 0xffdfa6;
    // Open street frontage with a folded red awning and paper lamps.
    box(-3.35, 3.35, 4.37, 4.55, -.7, 3.35, 0x214e4c, true);
    box(-3.57, 3.57, -.84, 4.68, 3.18, 3.41, iron);
    box(-3.58, 3.58, -.87, 4.68, 3.4, 3.47, red);
    box(-3.53, 3.53, -.84, -.75, 3.07, 3.13, cream, false, true);
    box(-2.06, 2.06, -.29, .09, 2.45, 3.18, iron);
    board(-2.01, 2.01, -.33, 2.49, 3.14, 3456, 128);
    for (float s : {-1.f, 1.f})
    {
        float a = s * 3.24f;
        box(a - .105, a + .105, 0, 4.4, -.75, 3.26, red, true);
        float wing = s * 2.39f;
        box(wing - .79, wing + .79, 0, .13, -.6, 1.08, cedar, true);
        for (int i = 0; i < 5; i++)
        {
            float k = wing - .76f + i * .31f;
            box(k, k + .27, -.11, -.03, 1.75 + i % 2 * .1, 3.19, i % 2 ? 0xb74e31 : 0xc95839);
            box(k, k + .27, -.125, -.11, 1.89 + i % 2 * .1, 1.93 + i % 2 * .1, 0xffdcaa);
        }
        for (int i = 0; i < 3; i++)
        {
            float u = s * (2.16f + i * .48f);
            box(u - .012, u + .012, -.5, -.47, 2.57, 3.21, iron);
            vessel(u, -.5, 2.21, 2.67, .17, .17, cream, true);
            for (float y : {2.16f, 2.67f})
                vessel(u, -.5, y, y + .05, .13, .13, iron);
        }
        for (int i = 0; i < 5; i++)
        {
            float u = s * (.8f + i * .54f);
            box(u - .032, u + .032, 4.29, 4.37, .15, 3.2, cedar);
        }
        box(s * 1.87 - 1.15, s * 1.87 + 1.15, 3.86, 4.36, -.3, .85, 0x572f26, true);
        for (float y : {.86f, 1.36f, 2.13f})
        {
            box(s * 1.87 - 1.15, s * 1.87 + 1.15, 3.91, 4.34, y, y + .06, cedar);
            box(s * 1.87 - 1.1, s * 1.87 + 1.1, 3.9, 3.95, y - .016, y, 0xffda8b, false, true);
        }
        for (int i = 0; i < 11; i++)
        {
            float u = s * (.91f + i * .18f);
            uint32_t tone = i % 3 == 0 ? 0x316b58 : i % 3 == 1 ? 0xba5c2d : 0xe9dcbb;
            vessel(u, 4.08, .92, 1.1, .065, .066, tone);
            vessel(u, 4.08, 1.1, 1.2, .035, .024, tone);
        }
        float u = s * 1.39f;
        box(u - .47, u + .47, 4.18, 4.26, 1.51, 2.04, iron);
        board(u - .45, u + .45, 4.15, 1.53, 2.02, s < 0 ? 3584 : 3840, 256);
        box(s * 1.15 - .009, s * 1.15 + .009, 2.68, 2.7, 2.28, 3.19, iron);
        vessel(s * 1.15, 2.69, 2.17, 2.45, .23, .07, red);
        vessel(s * 1.15, 2.69, 2.09, 2.18, .13, .15, cream, true);
    }
    // One table, two portions. The player can approach from the open front.
    box(-1.23, 1.23, 1.49, 2.42, -.42, .74, 0x573529, true);
    box(-1.31, 1.31, 1.42, 2.49, .73, .8, 0x87462b);
    box(-1.08, 1.08, 2.62, 3.1, -.5, .46, 0x5b3e32, true);
    box(-1.1, 1.1, 2.61, 3.14, .46, .51, 0x9d4033);
    for (float s : {-1.f, 1.f})
    {
        float u = s * .19f, v = 1.96f + s * .244f;
        box(u - .31, u + .31, v - .2, v + .2, .801, .813, 0x472e25);
        vessel(u, v, .813, .933, .076, .159, 0x78918e);
        // Reserve solid-layer U values -30..-32 for the cooking stages.
        auto first = m.vertices.size();
        auto ingredient = [&](int step) {
            while (first < m.vertices.size())
                m.vertices[first++].u = -29.f - step;
        };
        vessel(u, v, .933, .94, .144, .144, 0x934c1e);
        ingredient(1);
        for (int i = 0; i < 8; i++)
        {
            float a = v - .08f + .021f * i;
            float end = .109f - .003f * (i - 4) * (i - 4);
            for (int j = 0; j < 12; ++j)
            {
                auto thread = [&](int k, float offset) {
                    float wave = .013f * std::sin(.9f * k + .49f * i);
                    return point(u + end * (k / 6.f - 1), a + wave + offset, .944f);
                };
                m.quad(thread(j, 0), thread(j + 1, 0), thread(j + 1, .012), thread(j, .012), 0xc59956);
            }
        }
        ingredient(2);
        vessel(u - .044, v, .949, .962, .047, .047, 0xfff4db);
        vessel(u - .044, v, .963, .968, .026, .025, 0xea9114);
        for (int j = 0; j < 9; ++j)
        {
            float a = u + .065f + .024f * std::cos(j * 4.f);
            float b = v + .049f * std::sin(j * 2.3f);
            vessel(a, b, .946, .952f + .001f * j, .012, .011, j % 3 ? 0x316b38 : 0x7da52c);
        }
        ingredient(3);
        for (float dx : {.192f, .213f})
            box(u + dx, u + dx + .009, v - .134, v + .134, .813, .823, 0xbd8648);
        vessel(-s * .55, 1.99, .803, .87, .07, .104, 0x809699);
        vessel(-s * .55, 1.99, .87, .881, .09, .09, 0xcd4527);
    }
    tile.bulbs.push_back(point(-.46, 1.12, 3.06));
}
