#pragma once
#include "CivicDisplay.h"
#include "StreetFurniture.h"

// Shared street geometry. The desktop uses its live story atlas for the six
// panels. The Unreal stream sends the same chart to its own material layer.
namespace Metro
{
inline constexpr Pos ShelterDoor{4412, -7563};
inline void pavilion(Tile& tile, Mesh& signs, Mesh& trees, bool pointLights = true,
                     std::vector<Arbor::Tree>* planted = nullptr)
{
    if (tileOf(ShelterDoor) != tile.key)
        return;
    auto& m = tile.meshes[Solid];
    float x = float(ShelterDoor.x - tile.east), z = float(-ShelterDoor.y - tile.south);
    float h = tile.sample(x, z);
    auto at = [&](float u, float v, float y) { return Point{x + u, z - v, h + y}; };
    const Furniture::Builder craft{m, at(0, 0, 0)};
    auto barrier = [&](float l, float r, float a, float b) {
        Parcel p{};
        p.x0 = x + l;
        p.x1 = x + r;
        p.z0 = z - b;
        p.z1 = z - a;
        p.ring = {at(l, a, 0), at(r, a, 0), at(r, b, 0), at(l, b, 0)};
        tile.buildings.push_back(std::move(p));
    };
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
            barrier(l, r, a, b);
    };
    const uint32_t steel = 0x203843, oak = 0xbb8152, tileWhite = 0xe7dfcc;
    // Recessed timber lobby and two waiting benches. Leave both paths to the desk clear.
    box(-5, 5, 5.8, 6, -1, 3.6, steel, true);
    for (int sign : {-1, 1})
    {
        float edge = sign * 4.9f;
        box(edge - .1f, edge + .1f, 0, 5.8, -1, 3.6, steel, true);
        // A steel reveal protects each laminated side pane. Set the outside
        // glass and the inside joinery on opposite faces of the same firewall.
        for (int pane = 0; pane < 5; ++pane)
        {
            float a = .294f + pane * 1.057f, b = a + 1.026f;
            auto wallFace = [&](float depth, float low, float high, uint32_t color, Furniture::Finish finish) {
                float u = sign * depth;
                craft.face(at(u, a, low), at(u, b, low), at(u, b, high), at(u, a, high), color, finish);
            };
            wallFace(5.016f, .19f, .795f, 0x59696c, Furniture::Stone);
            wallFace(5.018f, .805f, 3.10f, 0x345260, Furniture::Glazing);
            wallFace(5.023f, .78f, .826f, 0xccaa7b, Furniture::Metal);
            wallFace(4.791f, .08f, .751f, 0xa37352, Furniture::Timber);
            wallFace(4.789f, .769f, 3.113f, 0x405155, Furniture::Glazing);
            for (float t : {a, b})
            {
                float u = sign * 5.045f;
                box(u - .03f, u + .03f, t - .022f, t + .022f, .093f, 3.2f, 0x876b4f);
            }
            for (int bar = 0; bar < 4; bar++)
            {
                float u = sign * 5.052f, t = a + .12f + bar * .258f;
                box(u - .032f, u + .032f, t - .025f, t + .025f, .82f,
                    1.84f - .22f * std::cos(pane * .93f + bar * .23f), 0xab7646);
            }
        }
        float lintel = sign * 5.03f;
        box(lintel - .073f, lintel + .073f, .145f, 5.79f, 3.084f, 3.12f, 0xffdb98, false, true);
        box(lintel - .088f, lintel + .088f, .125f, 5.81f, 3.124f, 3.27f, 0x344347);
        float wall = sign * 3.25f;
        box(wall - 1.55f, wall + 1.55f, 0, .24f, -1, 3.6, 0x296266, true);
        for (int k = 0; k < 10; k++)
        {
            float u = sign * (1.82f + .315f * k);
            box(u - .057f, u + .057f, -.11f, 0, .1f, 3.45f, oak);
        }
        box(wall - 1.53f, wall + 1.53f, -.15f, -.1f, 2.35f, 2.42f, 0xffcc91, false, true);
        barrier(wall - .95f, wall + .95f, 3.3f, 3.85f);
        craft.bench(wall);
        for (int i = 0; i < 6; ++i)
        {
            float u = sign * (1.7f + .51f * i);
            craft.slab(u - .235f, u + .235f, 5.52f, 5.797f, .11f, 2.392f, .03f, i % 2 ? 0x85a3a3 : tileWhite,
                       Furniture::Enamel);
            craft.slab(u - .112f, u + .112f, 5.491f, 5.53f, 1.24f, 1.316f, .012f, 0x122532);
            craft.slab(u - .086f, u + .086f, 5.478f, 5.506f, 1.251f, 1.28f, .011f, 0xb39c70);
            for (int k = 0; k < 5; ++k)
            {
                float vent = 2.102f + k * .031f;
                box(u - .129f, u + .129f, 5.513f, 5.521f, vent, vent + .014f, 0x26363f);
            }
            box(u - .088f, u - .029f, 5.486f, 5.492f, 1.291f, 1.301f, (i + sign) % 3 ? 0xc9844a : 0x69bba5,
                false, true);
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
            float q = side * (6.022f + j * .55f), top = 3.19f + .148f * j;
            box(q - .014f, q + .014f, -1.53f, -1.5f, top, canopy(q, -1.52f, .031f).h - h, steel);
            craft.pendant(q, -1.52f, top);
        }
        // Raised rain gardens stay beside the entrance. Collision follows
        // the granite basin, leaving the counter, door and side paths open.
        float x0 = u * .71f;
        barrier(x0 - 1.35f, x0 + 1.35f, -1.12f, -.19f);
        craft.basin(x0);
        box(x0 - 1.24f, x0 + 1.24f, -1.14f, -1.119f, .29f, .313f, 0xffce81, false, true);
        // Two overlapping trees form a green frame against the office walls.
        for (int j = 0; j < 2; ++j)
        {
            float x1 = side * (7.55f + j * 1.93f), y1 = 1.2f + j * 3.4f, tall = 7.6f + j * 1.44f;
            float bottom = tile.sample(x + x1, z - y1) - h - .18f;
            box(x1 - .16f, x1 + .16f, y1 - .16f, y1 + .16f, bottom, bottom + .45f, 0x5f503e, true);
            ring(x1, y1, .22f, .5f, 48, 0x37474a, false);
            ring(x1, y1, .72f, .045f, 48, 0xa78960, false);
            ring(x1, y1, .61f, .035f, 16, 0xffd58e, true);
            const Point root = at(x1, y1, bottom + .18f);
            float atlas = .25f * (j + (side > 0 ? 2 : 0));
            const Arbor::Tree tree{root, tall, .23f + j * 1.473f, atlas, true};
            tree.grow(m, trees);
            if (planted)
                planted->push_back(tree);
        }
        if (pointLights)
            tile.bulbs.push_back(at(side * 2.9f, -1.5f, 3.07f));
    }
    // The exit marker has its own pedestal beside the rain garden. Keep
    // the audit graphic legible on a diagonal approach from the avenue.
    constexpr float mast = -5.42f;
    barrier(mast - .405f, mast + .405f, -.594f, -.226f);
    craft.slab(mast - .411f, mast + .411f, -.596f, -.222f, -.417f, .492f, .105f, 0x354443, Furniture::Stone);
    craft.slab(mast - .378f, mast + .378f, -.556f, -.25f, .469f, 3.576f, .071f, 0x20353d);
    craft.slab(mast - .39f, mast + .39f, -.564f, -.235f, .49f, .825f, .073f, 0x73827e);
    craft.slab(mast - .38f, mast + .38f, -.561f, -.241f, 3.55f, 3.61f, .075f, 0xcaa97b);
    for (float edge : {mast - .337f, mast + .337f})
        box(edge - .009f, edge + .009f, -.575f, -.553f, .85f, 3.532f, 0xffde95, false, true);
    Civic::face(signs, at(mast - .329f, -.564f, .86f), at(mast + .329f, -.564f, .86f),
                at(mast + .329f, -.564f, 3.516f), at(mast - .329f, -.564f, 3.516f), Civic::Station, 3584, 128);
    if (pointLights)
        tile.bulbs.push_back(at(0, 2.6f, 3.31f));
    for (int j = 0; j < 4; ++j)
        box(-4.65f, 4.65f, j * 1.5f, j * 1.5f + .1f, 3.46f, 3.53f, 0xffe4bb, false, true);
    barrier(-1.38f, 1.38f, 4.7f, 5.5f);
    craft.slab(-1.38f, 1.38f, 4.7f, 5.5f, -.5f, 1.02f, .116f, steel, Furniture::Stone);
    craft.slab(-1.4f, 1.4f, 4.66f, 5.55f, 1.02f, 1.10f, .111f, oak, Furniture::Timber);
    craft.slab(-1.391f, 1.391f, 4.674f, 5.531f, .998f, 1.02f, .11f, 0xeac87e);
    for (int i = -17; i <= 17; ++i)
    {
        float u = i * .071f;
        box(u - .024f, u + .024f, 4.672f, 4.709f, .131f, .971f, i % 5 ? 0x915b40 : 0xad6c45);
    }
    box(-1.23f, 1.23f, 4.662f, 4.697f, .964f, .982f, 0xeeb667, false, true);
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
        craft.slab(l - .059f, r + .059f, -.294f, .06f, y0 - .057f, y1 + .057f, .045f, 0x253840);
        craft.slab(l - .033f, r + .033f, -.304f, -.283f, y0 - .033f, y1 + .033f, .007f, 0xab9061);
        craft.slab(l - .023f, r + .023f, -.32f, -.299f, y0 - .023f, y1 + .023f, .007f, 0x0f1c25);
        Civic::face(signs, at(l, -.325f, y0), at(r, -.325f, y0), at(r, -.325f, y1), at(l, -.325f, y1), type,
                    row, height);
    };
    display(-1.78f, 1.78f, 2.44f, 3.49f, Civic::Name, 3584, 192);
    display(-4.27f, -2.98f, .72f, 2.91f, Civic::Audit, 0, 896);
    display(-2.89f, -1.94f, .72f, 2.38f, Civic::Print, 896, 896);
    display(2.03f, 4.54f, .85f, 2.78f, Civic::Notice, 1792, 448);
    display(2.03f, 4.54f, 2.89f, 3.28f, Civic::Forecast, 3776, 80);
}
} // namespace Metro
