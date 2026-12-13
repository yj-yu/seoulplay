#pragma once
#include "studio.h"

// The storefront faces east. Local coordinates run right, into the shop, then up.
inline void photoShop(Tile& tile, Mesh& signs)
{
    if (tile.key != tileOf(Studio::door))
        return;
    auto& m = tile.meshes[Solid];
    float x = float(Studio::door.x - tile.east), z = float(-Studio::door.y - tile.south);
    float h = tile.sample(x, z);
    auto point = [&](float u, float v, float y) { return Point{x - v, z - u, h + y}; };
    auto box = [&](float l, float r, float a, float b, float low, float top, uint32_t color, bool solid = false,
                   bool lit = false) {
        Point p[] = {point(l, a, low), point(r, a, low), point(r, b, low), point(l, b, low)};
        Point q[] = {point(l, a, top), point(r, a, top), point(r, b, top), point(l, b, top)};
        float uv = lit ? -8.f : 0.f;
        for (int i = 0; i < 4; i++)
        {
            int j = (i + 1) % 4;
            m.quad(p[i], p[j], q[j], q[i], color, 1, 1, uv);
        }
        m.quad(q[0], q[1], q[2], q[3], color, 1, 1, uv);
        m.quad(p[3], p[2], p[1], p[0], color, 1, 1, uv);
        if (solid)
        {
            Parcel wall{};
            wall.x0 = x - b;
            wall.x1 = x - a;
            wall.z0 = z - r;
            wall.z1 = z - l;
            wall.ring.assign(p, p + 4);
            tile.buildings.push_back(std::move(wall));
        }
    };
    auto picture = [&](float l, float r, float v, float low, float high, int panel) {
        // Atlas row zero is the sign. The display and night bus use separate UV ranges.
        float u = panel, bottom = panel ? .998f : .0306f;
        auto id = signs.add(point(l, v, low), 0xffffff, u + .002f, bottom);
        signs.add(point(r, v, low), 0xffffff, u + .998f, bottom);
        signs.add(point(r, v, high), 0xffffff, u + .998f, .001f);
        signs.add(point(l, v, high), 0xffffff, u + .002f, .001f);
        signs.tri(id, id + 1, id + 2);
        signs.tri(id, id + 2, id + 3);
    };
    constexpr uint32_t ink = 0x192f38, clay = 0xb86547, pine = 0xc89964, cream = 0xf1dfbc, lamp = 0xffd78a;
    box(-5, 5, 6, 6.23, -1, 4, 0x305255, true);
    for (float side : {-1.f, 1.f})
    {
        float edge = side * 4.9f, center = side * 3.22f;
        box(edge - .1f, edge + .1f, 0, 6, -1, 4, ink, true);
        box(center - 1.67f, center + 1.67f, 0, .32f, -1, 3.39f, clay, true);
        for (int k = 0; k < 16; k++)
        {
            float u = side * (1.6f + .21f * k);
            box(u - .03f, u + .03f, -.05f, 0, -.5f, 3.35f, 0x8f4b37);
        }
        box(side * 1.54f - .065f, side * 1.54f + .065f, -.07f, .32f, -.4f, 3.3f, ink);
        box(center - 1.45f, center + 1.45f, -.13f, -.05f, .59f, 2.69f, ink);
        box(center - 1.37f, center + 1.37f, -.15f, -.13f, .67f, 2.61f, cream);
        picture(center - 1.26f, center + 1.26f, -.16f, .80f, 2.48f, side > 0 ? 2 : 6);
        box(center - 1.23f, center + 1.23f, -.34f, -.14f, 2.76f, 2.82f, lamp, false, true);
        // Flat files, shelving and archival paper boxes.
        box(center - 1.32f, center + 1.32f, 5.1f, 6, -.4f, .93f, pine, true);
        for (int k = 0; k < 4; k++)
        {
            float y = .11f + .2f * k;
            box(center - 1.25f, center + 1.25f, 5.07f, 5.1f, y, y + .17f, 0x754336);
            box(center - .24f, center + .24f, 5.03f, 5.07f, y + .08f, y + .11f, cream);
        }
        for (int j = 0; j < 3; ++j)
        {
            float y = 1.f + .48f * j;
            box(center - 1.35f, center + 1.35f, 5.45f, 6, y, y + .06f, pine);
            for (int k = 0; k < 6; ++k)
            {
                float u = center - 1.12f + .439f * k;
                box(u - .2f, u + .2f, 5.5f, 5.93f, y + .06f, y + .35f, (k + j) % 3 ? 0xb79c73 : 0x497d80);
                box(u - .11f, u + .11f, 5.48f, 5.5f, y + .17f, y + .23f, cream);
            }
        }
        box(center - 1.32f, center + 1.32f, 1.55f, 2.22f, -.4f, .42f, ink, true);
        box(center - 1.34f, center + 1.34f, 1.52f, 2.24f, .42f, .54f, pine);
    }
    box(-5.15f, 5.15f, -.28f, 6.38f, 3.32f, 4.5f, ink);
    box(-5.27f, 5.27f, -.45f, 6.46f, 4.49f, 4.62f, pine);
    box(-5.2f, 5.2f, -1.18f, .2f, 3.14f, 3.33f, ink);
    box(-5.16f, 5.16f, -1.19f, -1.16f, 3.17f, 3.22f, lamp, false, true);
    picture(-2.08f, 2.08f, -.30f, 3.38f, 4.42f, 0);
    for (int i = 0; i < 4; i++)
        box(-4.54f, 4.54f, .6f + i * 1.52f, .72f + i * 1.52f, 3.25f, 3.32f, lamp, false, true);
    box(-1.55f, 1.55f, 5.88f, 6, 1.28f, 3.18f, pine);
    picture(-1.34f, 1.34f, 5.86f, 1.34f, 3.13f, 2);
    box(-1.46f, 1.46f, 4.76f, 5.86f, -.45f, 1.03f, ink, true);
    box(-1.5f, 1.5f, 4.72f, 5.91f, 1.03f, 1.11f, pine);
    box(-1.15f, 1.15f, 4.84f, 5.74f, 1.11f, 1.15f, 0xd2f2ee, false, true);
    for (int k = 0; k < 4; k++)
    {
        float u = -.8f + .53f * k;
        box(u - .19f, u + .19f, 4.96f, 5.62f, 1.15f, 1.16f, 0x614437);
        for (int j = 0; j < 3; j++)
            box(u - .15f, u + .15f, 5 + j * .2f, 5.15f + j * .2f, 1.16f, 1.17f, 0xd49465);
    }
}
