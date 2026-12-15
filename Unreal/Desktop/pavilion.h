#pragma once
#include "shelter.h"
#include "civic.h"
inline void pavilion(Tile& tile, Mesh& signs, Mesh& trees)
{
    if (tileOf(Shelter::door) != tile.key)
        return;
    auto& m = tile.meshes[Solid];
    float x = float(Shelter::door.x - tile.east), z = float(-Shelter::door.y - tile.south);
    float h = tile.sample(x, z);
    auto at = [&](float u, float v, float y) { return Point{x + u, z - v, h + y}; };
    auto box = [&](float l, float r, float a, float b, float low, float high, uint32_t shade,
                   bool solid = false, bool lit = false) {
        Point floor[] = {at(l, a, low), at(r, a, low), at(r, b, low), at(l, b, low)};
        Point top[] = {at(l, a, high), at(r, a, high), at(r, b, high), at(l, b, high)};
        float phase = lit ? -8.f : 0.f;
        for (int i = 0; i < 4; ++i)
        {
            int j = (i + 1) % 4;
            m.quad(floor[i], floor[j], top[j], top[i], shade, 1, 1, phase);
        }
        m.quad(top[0], top[1], top[2], top[3], shade, 1, 1, phase);
        m.quad(floor[3], floor[2], floor[1], floor[0], shade, 1, 1, phase);
        if (solid)
        {
            Parcel p{};
            p.x0 = x + l;
            p.x1 = x + r;
            p.z0 = z - b;
            p.z1 = z - a;
            p.ring.assign(floor, floor + 4);
            tile.buildings.push_back(std::move(p));
        }
    };
    const uint32_t steel = 0x203843, oak = 0xbb8152, tileWhite = 0xe7dfcc;
    // Recessed timber lobby and two waiting benches. Leave both paths to the desk clear.
    box(-5, 5, 5.8, 6, -1, 3.6, steel, true);
    for (int sign : {-1, 1})
    {
        float edge = sign * 4.9f;
        box(edge - .1f, edge + .1f, 0, 5.8, -1, 3.6, steel, true);
        float wall = sign * 3.25f;
        box(wall - 1.55f, wall + 1.55f, 0, .24f, -1, 3.6, 0x296266, true);
        for (int k = 0; k < 10; k++)
        {
            float u = sign * (1.82f + .315f * k);
            box(u - .057f, u + .057f, -.11f, 0, .1f, 3.45f, oak);
        }
        box(wall - 1.53f, wall + 1.53f, -.15f, -.1f, 2.35f, 2.42f, 0xffcc91, false, true);
        box(wall - .95f, wall + .95f, 3.3f, 3.85f, -.6f, .5f, oak, true);
        box(wall - .95f, wall + .95f, 3.83f, 3.92f, .5f, .99f, oak);
        box(wall - .95f, wall + .95f, 3.26f, 3.87f, .47f, .55f, 0x549fa0);
        for (int i = 0; i < 6; ++i)
        {
            float u = sign * (1.7f + .51f * i);
            box(u - .22f, u + .22f, 5.52f, 5.8f, .15f, 2.42f, i % 2 ? 0x85a3a3 : tileWhite);
            box(u - .11f, u + .11f, 5.48f, 5.52f, 1.25f, 1.29f, steel);
        }
    }
    // Laminated timber ribs under a photovoltaic canopy. The two sweeps
    // lift the corners of the eaves and meet along a raised central ridge.
    auto canopy = [&](float u, float v, float lift) {
        float across = u / 7.5f, ridge = std::abs(v - 2.25f) / 5.f;
        float flare = across * across;
        float raised = .96f * flare * flare * (.4f + .6f * ridge);
        return at(u, v, 3.64f + raised + 1.32f * (1 - ridge) * (1 - ridge) + lift);
    };
    box(-5, 5, 0, 6, 3.49f, 3.6f, steel);
    for (int i = 0; i < 60; ++i)
    {
        float l = -7.5f + .25f * i, r = l + .25f;
        for (int j = 0; j < 16; ++j)
        {
            float a = -2.75f + j * .625f, b = a + .625f;
            auto surface = [&](float lo, float hi, float floor, uint32_t color) {
                m.quad(canopy(lo, a, floor), canopy(hi, a, floor), canopy(hi, b, floor), canopy(lo, b, floor),
                       color, 1, 1, floor < 0 ? -18.f : 0.f);
            };
            surface(l, r, 0, 0x2b464b);
            surface(l, r, .27f, 0x475a64);
            surface(l + .009f, r - .009f, .29f, (i + j) % 3 == 0 ? 0x2b4456 : 0x23394c);
            surface(l + .027f, r - .027f, -.07f, i % 3 == 0 ? 0xaa734a : 0xc68d58);
            for (float edge : {l + .027f, r - .027f})
                m.quad(canopy(edge, a, -.07f), canopy(edge, b, -.07f), canopy(edge, b, 0), canopy(edge, a, 0),
                       0x765039);
            if (i == 0 || i == 59)
            {
                float edge = i == 0 ? l : r;
                m.quad(canopy(edge, a, -.08f), canopy(edge, b, -.08f), canopy(edge, b, .29f),
                       canopy(edge, a, .29f), steel);
            }
        }
        for (float edge : {-2.75f, 7.25f})
        {
            auto rim = [&](float lo, float hi, uint32_t color, bool lit = false) {
                m.quad(canopy(l, edge, lo), canopy(r, edge, lo), canopy(r, edge, hi), canopy(l, edge, hi),
                       color, 1, 1, lit ? -8.f : 0.f);
            };
            rim(-.08f, .08f, 0x21484a);
            rim(.08f, .124f, 0xffcf85, true);
            rim(.124f, .265f, 0x142f3d);
            rim(.265f, .305f, 0xc9b59a);
        }
    }
    // Recessed warm task lights follow the underside of the outer timber ribs.
    for (int i = 0; i < 56; ++i)
    {
        float u = -7.f + .25f * i;
        m.quad(canopy(u, -2.39f, -.085f), canopy(u + .25f, -2.39f, -.085f), canopy(u + .25f, -2.34f, -.085f),
               canopy(u, -2.34f, -.085f), 0xffca89, 1, 1, -8);
    }

    // Brass ripples set into the granite, sampled against the exact terrain
    // triangles. The pairs of inlaid lamps trace the way back to the lobby.
    auto paving = [&](float u, float v, float dh) {
        return Point{x + u, z - v, tile.sample(x + u, z - v) + dh};
    };
    auto ring = [&](float cx, float cy, float radius, float width, int count, uint32_t shade, bool dots) {
        auto polar = [&](float t, float r) {
            float a = t * 6.2831853f / count;
            return paving(cx + r * std::cos(a), cy + r * std::sin(a), dots ? .008f : .004f);
        };
        for (int i = 0; i < count; ++i)
        {
            float b = i + (dots ? .36f : 1.f);
            m.quad(polar(i, radius), polar(b, radius), polar(b, radius + width), polar(i, radius + width),
                   Mesh::Inlay | shade, 1, 1, dots ? -8.f : 0.f);
        }
    };
    for (float r : {6.62f, 7.95f, 8.2f})
    {
        ring(0, 1.35f, r, .084f, 192, 0xbe9463, false);
    }
    ring(0, 1.35f, 8.06f, .063f, 144, 0xf7d096, true);
    for (float s : {-1.f, 1.f})
    {
        for (int i = 0; i < 19; ++i)
        {
            float v = -.54f * i, q = s * 1.48f;
            m.quad(paving(q, v, .006f), paving(q + .095f, v, .006f), paving(q + .095f, v - .53f, .006f),
                   paving(q, v - .53f, .006f), Mesh::Inlay | 0xb9996d);
            float a = s * 1.29f;
            m.quad(paving(a, v, .009f), paving(a + .043f, v, .009f), paving(a + .043f, v - .16f, .009f),
                   paving(a, v - .16f, .009f), Mesh::Inlay | 0xffde96, 1, 1, -8);
        }
    }
    for (int side : {-1, 1})
    {
        float u = side * 4.89f;
        box(u - .13f, u + .13f, -.24f, .26f, -.5f, 3.79f, steel);
        box(u - .08f, u + .08f, -.25f, -.24f, .18f, 3.52f, 0xf8c989, false, true);
        // A row of pendant lanterns under each wing.
        for (int j = 0; j < 3; ++j)
        {
            float q = side * (5.42f + j * .65f), top = 3.07f + .12f * j;
            box(q - .014f, q + .014f, -1.53f, -1.5f, top, 4.08f, steel);
            box(q - .118f, q + .118f, -1.63f, -1.41f, top - .4f, top, 0xffdfa2, false, true);
            for (float z0 : {top - .44f, top - .028f})
                box(q - .13f, q + .13f, -1.65f, -1.39f, z0, z0 + .057f, steel);
        }
        // Raised rain gardens stay beside the entrance. Collision follows
        // the granite basin, leaving the counter, door and side paths open.
        float x0 = u * .71f;
        box(x0 - 1.35f, x0 + 1.35f, -1.12f, -.19f, -.5f, .42f, 0x536361, true);
        box(x0 - 1.4f, x0 + 1.4f, -1.17f, -.18f, .41f, .49f, 0xb7b3a1);
        box(x0 - 1.29f, x0 + 1.29f, -1.08f, -.26f, .49f, .5f, 0x382e26);
        box(x0 - 1.28f, x0 + 1.28f, -1.14f, -1.12f, .29f, .318f, 0xffce81, false, true);
        for (int k = 0; k < 265; ++k)
        {
            float a = x0 - 1.22f + 2.44f * ((k * 173) % 263) / 263.f;
            float b = -1.02f + .69f * ((k * 53) % 197) / 197.f;
            float rise = .18f + .29f * ((k * 47) % 131) / 131.f;
            float dx = .15f * std::sin(1.71f * k), dz = .17f * std::cos(1.71f * k);
            uint32_t palette[] = {0x547a42, 0xaabb51, 0x36735b, 0x89a957};
            auto p = m.add(at(a - .034f, b, .49f), palette[k % 4]);
            m.add(at(a + .034f, b + .045f, .49f), palette[k % 4]);
            m.add(at(a + dx, b + dz, .49f + rise), palette[(k + 1) % 4]);
            m.tri(p, p + 1, p + 2);
        }
        // Two overlapping trees form a green frame against the office walls.
        for (int j = 0; j < 2; ++j)
        {
            float x1 = side * (7.55f + j * 1.93f), y1 = 1.2f + j * 3.4f, tall = 7.6f + j * 1.44f;
            float bottom = tile.sample(x + x1, z - y1) - h - .18f;
            box(x1 - .16f, x1 + .16f, y1 - .16f, y1 + .16f, bottom, bottom + .45f, 0x5f503e, true);
            ring(x1, y1, .22f, .5f, 48, 0x37474a, false);
            ring(x1, y1, .72f, .045f, 48, 0xa78960, false);
            ring(x1, y1, .61f, .035f, 16, 0xffd58e, true);
            for (int plane = 0; plane < 3; ++plane)
            {
                float angle = .23f + plane * 1.0472f;
                float dx = std::cos(angle) * tall * .34f, dz = std::sin(angle) * tall * .34f;
                float start = .25f * (j + (side > 0 ? 2 : 0));
                auto k = trees.add(at(x1 - dx, y1 - dz, bottom), 0xffffff, start + .001f, 1);
                trees.add(at(x1 + dx, y1 + dz, bottom), 0xffffff, start + .249f, 1);
                trees.add(at(x1 + dx, y1 + dz, bottom + tall), 0xffffff, start + .249f, 0);
                trees.add(at(x1 - dx, y1 - dz, bottom + tall), 0xffffff, start + .001f, 0);
                trees.tri(k, k + 1, k + 2);
                trees.tri(k, k + 2, k + 3);
            }
        }
        tile.bulbs.push_back(at(side * 2.9f, -1.5f, 3.07f));
    }
    // Mount the station marker inside the left planter's existing footprint.
    // The column and its light strips leave the walking and collision paths intact.
    constexpr float mast = -4.38f;
    box(mast - .397f, mast + .397f, -1.105f, -.81f, .45f, 3.56f, 0x26373b);
    box(mast - .41f, mast + .41f, -1.118f, -.79f, .5f, .825f, 0x73827e);
    box(mast - .413f, mast + .413f, -1.12f, -.79f, 3.55f, 3.61f, 0xbda785);
    for (float edge : {mast - .372f, mast + .372f})
        box(edge - .009f, edge + .009f, -1.12f, -1.104f, .86f, 3.52f, 0xffde95, false, true);
    Civic::face(signs, at(mast - .332f, -1.11f, .86f), at(mast + .332f, -1.11f, .86f),
                at(mast + .332f, -1.11f, 3.516f), at(mast - .332f, -1.11f, 3.516f), Civic::Station, 3584,
                128);
    tile.bulbs.push_back(at(0, 2.6f, 3.31f));
    for (int j = 0; j < 4; ++j)
        box(-4.65f, 4.65f, j * 1.5f, j * 1.5f + .1f, 3.46f, 3.53f, 0xffe4bb, false, true);
    box(-1.38f, 1.38f, 4.7f, 5.5f, -.5f, 1.02f, steel, true);
    box(-1.4f, 1.4f, 4.66f, 5.55f, 1.02f, 1.1f, oak);
    box(-.38f, .38f, 4.7f, 5.23f, 1.1f, 1.16f, tileWhite);
    box(-.012f, .012f, 4.7f, 5.23f, 1.16f, 1.17f, steel);
    // Ruled pages, cover, pen and an under-cabinet reading light.
    box(-.4f, .4f, 4.68f, 5.25f, 1.1f, 1.115f, 0x8e3726);
    for (int i = 0; i < 7; ++i)
    {
        float v = 4.76f + i * .061f;
        box(-.32f, -.06f, v, v + .009f, 1.16f, 1.163f, steel);
        box(.06f, .30f - .04f * (i % 3), v, v + .009f, 1.16f, 1.163f, 0x326283);
    }
    box(.45f, .48f, 4.79f, 5.09f, 1.1f, 1.13f, 0x2e4955);
    box(-1.51f, 1.51f, 5.76f, 5.8f, 1.13f, 2.55f, 0x568488);
    box(-1.53f, 1.53f, 5.37f, 5.8f, 2.5f, 2.62f, oak);
    box(-1.43f, 1.43f, 5.4f, 5.51f, 2.46f, 2.51f, 0xffe8be, false, true);
    for (int i = 0; i < 4; ++i)
    {
        float u = -.98f + i * .64f;
        box(u - .23f, u + .23f, 5.74f, 5.76f, 1.4f, 2.11f, i == 2 ? 0xebba69 : tileWhite);
        box(u - .17f, u + .17f, 5.73f, 5.74f, 1.97f, 2.f, steel);
        for (int k = 0; k < 5; ++k)
            box(u - .17f, u + .14f, 5.73f, 5.74f, 1.55f + .07f * k, 1.56f + .07f * k, 0x536071);
    }
    auto display = [&](float l, float r, float y0, float y1, Civic::Display type, int row, int height) {
        box(l - .055f, r + .055f, -.31f, .06f, y0 - .055f, y1 + .055f, 0x122732);
        Civic::face(signs, at(l, -.325f, y0), at(r, -.325f, y0), at(r, -.325f, y1), at(l, -.325f, y1), type,
                    row, height);
    };
    display(-1.78f, 1.78f, 2.44f, 3.49f, Civic::Name, 3584, 192);
    display(-4.27f, -2.98f, .72f, 2.91f, Civic::Audit, 0, 896);
    display(-2.89f, -1.94f, .72f, 2.38f, Civic::Print, 896, 896);
    display(2.03f, 4.54f, .85f, 2.78f, Civic::Notice, 1792, 448);
    display(2.03f, 4.54f, 2.89f, 3.28f, Civic::Forecast, 3776, 80);
}
