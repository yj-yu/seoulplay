#pragma once
#include "StreetFurniture.h"
#include "CivicDisplay.h"

namespace Metro
{
inline constexpr Pos KitchenDoor{4427, -7563};
// Each skein is a narrow tube. The ends dip below the broth, and the
// centre folds back over itself at a different angle in each of the two
// bowls. UVs retain the strand number and travel along it for serving.
inline void somyeon(const Furniture::Builder& craft, float u, float v, float side)
{
    constexpr int Strands = 56, Segments = 36, Facets = 5;
    constexpr float tau = 6.28318531f;
    auto& mesh = craft.mesh;
    for (int i = 0; i < Strands; i++)
    {
        const float phase = i * 2.399963f + .71f * side;
        const float turn = i * 1.30341f - .38f * side;
        const float angle = phase + .32f * std::sin(turn);
        const float radius = .00176f + .00031f * std::sin(i * 4.9f + side);
        const float base = .036f + .059f * (float((i * 17) % Strands) / Strands);
        const float lead = .025f * std::sin(phase * 2.f);
        const float span = (i % 7) * .45f + 3.61f;
        const float cx = .017f * std::cos(phase), cy = .018f * std::sin(turn);
        const uint32_t dye = i % 5 == 0 ? 0xd4aa62 : i % 3 == 0 ? 0xebcc8b : 0xe1bd76;
        auto first = uint32_t(mesh.vertices.size());
        for (int j = 0; j <= Segments; j++)
        {
            float t = float(j) / Segments;
            float a = angle + t * span;
            float f = .012f * std::sin(2.6f * a + turn) + .0054f * std::sin(5.2f * a + phase);
            float r = base + f + lead * (t - .5f);
            float h = .9349f + .0051f * std::sin(3.87f * a + phase) + .0031f * std::cos(a + turn);
            float end = std::max(0.f, 1.f - std::min(t, 1.f - t) * 7.f);
            h -= .018f * end * end;
            for (int k = 0; k < Facets; k++)
            {
                float phi = tau * k / Facets;
                float q = r + radius * std::cos(phi);
                float x = q * std::cos(a) + cx, y = q * std::sin(a) + cy;
                if (i % 3 == 0)
                {
                    // The loose ends laid across the bundle.
                    float s = (t - .5f) * .212f;
                    float across = f + 1.65f * lead + radius * std::cos(phi);
                    x = s * std::cos(angle) - across * std::sin(angle);
                    y = s * std::sin(angle) + across * std::cos(angle);
                }
                mesh.add(craft.at(u + x, v + y, h + radius * std::sin(phi)), dye,
                         float(Furniture::Noodles) + (float(i) + .5f) / Strands, t);
            }
        }
        for (int j = 0; j < Segments; j++)
            for (int k = 0; k < Facets; k++)
            {
                auto a = first + j * Facets + k, b = first + j * Facets + (k + 1) % Facets;
                if (i % 3 == 0)
                    std::swap(a, b);
                mesh.tri(a, b, b + Facets);
                mesh.tri(a, b + Facets, a + Facets);
            }
    }
}

inline void placeSetting(const Furniture::Builder& craft, float u, float v, float side)
{
    using namespace Furniture;
    auto disc = [&](float x, float y, float h, float r, uint32_t dye, Finish finish) {
        std::array<Point, 28> ring;
        for (size_t i = 0; i < ring.size(); i++)
        {
            float angle = i * 6.2831853f / ring.size();
            ring[i] = craft.at(x + r * std::cos(angle), y + r * std::sin(angle), h);
        }
        craft.cap(ring, dye, finish, false);
    };
    // Celadon stoneware, exposed foot, lip and glazed inner wall.
    constexpr uint32_t body = 0x51807b, cream = 0xd6d8c6;
    auto bowl = [&](float lo, float hi, float a, float b, uint32_t color) {
        craft.ring(u, v, lo, hi, a, b, color, Enamel, 32);
    };
    bowl(.815f, .832f, .061f, .062f, 0xa18768);
    bowl(.83f, .858f, .06f, .107f, body);
    bowl(.858f, .9f, .107f, .139f, body);
    bowl(.9f, .946f, .139f, .157f, 0x7a9a92);
    bowl(.946f, .953f, .157f, .151f, 0xd2bb88);
    bowl(.953f, .948f, .151f, .146f, cream);
    bowl(.948f, .914f, .146f, .134f, cream);
    bowl(.914f, .86f, .134f, .088f, 0xabbab1);
    disc(u, v, .86f, .088f, 0x96aba4, Enamel);

    // The three courses keep their own finish, so steam, oily broth
    // highlights and the cooking visibility all advance at the same beat.
    disc(u, v, .932f, .141f, 0x865325, Broth);
    somyeon(craft, u, v, side);
    // Every vertex on one piece travels together, even across the seam
    // between the outer ring and the cut face of a spring onion.
    size_t tagged = craft.mesh.vertices.size();
    auto mark = [&](float ordinal) {
        for (; tagged < craft.mesh.vertices.size(); ++tagged)
            craft.mesh.vertices[tagged].v = ordinal;
    };
    float egg = u - .048f, top = v + .019f * side;
    craft.ring(egg, top, .938f, .954f, .039f, .047f, 0xefe2bd, Garnish, 28);
    craft.ring(egg, top, .954f, .963f, .047f, .041f, 0xfff0ce, Garnish, 28);
    disc(egg, top, .963f, .041f, 0xffedc3, Garnish);
    craft.ring(egg, top, .963f, .971f, .027f, .023f, 0xe89922, Garnish, 28);
    disc(egg, top, .971f, .023f, 0xe9a12d, Garnish);
    mark(0.f);
    for (int i = 0; i < 22; ++i)
    {
        float angle = i * 2.399963f, r = .0109f * std::sqrt(float(i));
        float a = u + .057f + std::cos(angle) * r, b = v + .012f * side + std::sin(angle) * r;
        float h = .947f + .005f * std::cos(angle);
        auto dye = i % 5 == 0 ? 0x9d3526 : i % 3 ? 0x598b43 : 0x92a948;
        craft.ring(a, b, h - .009f, h, .009f, .009f, dye, Garnish, 9);
        craft.ring(a, b, h, h + .002f, .009f, .0045f, i % 5 ? 0xa9be56 : 0xe1602e, Garnish, 9);
        mark((i + 1) / 33.f);
    }
    for (int i = 0; i < 11; i++)
    {
        float a = u + .036f * std::sin(i * 2.1f), b = v + .059f * side + .019f * std::cos(i * 1.773f);
        float x = .027f * std::sin(.728f * i), y = .024f * std::cos(.728f * i);
        craft.face(craft.at(a - x, b - y, .942f), craft.at(a + x, b + y, .948f),
                   craft.at(a + x + .004f, b + y - .004f, .951f), craft.at(a - x + .004f, b - y - .004f, .947f),
                   0x243a27, Garnish);
        mark((i + 23) / 33.f);
    }
    // A pair of stainless chopsticks on a ceramic rest and a tea cup.
    craft.slab(u + .18f, u + .266f, v + .073f, v + .101f, .815f, .833f, .008f, 0x819992, Enamel);
    for (float dx : {.203f, .226f})
        craft.slab(u + dx, u + dx + .009f, v - .131f, v + .147f, .833f, .842f, .004f, 0xc1b6a3, Metal);
    float cup = u - .446f * side;
    craft.ring(cup, v, .801f, .926f, .048f, .066f, 0x718987, Enamel, 24);
    craft.ring(cup, v, .926f, .931f, .066f, .062f, 0xe1c08b, Metal, 24);
    craft.ring(cup, v, .931f, .917f, .062f, .059f, cream, Enamel, 24);
    disc(cup, v, .917f, .059f, 0x714225, Enamel);
}

inline void stationKitchen(Tile& tile, Mesh& signs, bool live = false)
{
    if (tile.key != tileOf(KitchenDoor))
        return;
    float x = float(KitchenDoor.x - tile.east), z = float(-KitchenDoor.y - tile.south);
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
            m.quad(p[f[3]], p[f[2]], p[f[1]], p[f[0]], color, 1, 1, lit ? -8.f : 0.f);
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
    // Three-sided counter with sliding side shutters rolled up. The
    // existing wall footprints still stop walkers below the open sills.
    constexpr uint32_t brass = 0xcc9859;
    const Furniture::Builder craft{m, point(0, 0, 0)};
    using namespace Furniture;
    box(-3.35f, 3.35f, 4.37f, 4.55f, -.7f, 3.35f, 0x214e4c, true);
    craft.slab(-3.61f, 3.61f, -.897f, 4.72f, 3.135f, 3.32f, .124f, iron);
    craft.slab(-3.65f, 3.65f, -.926f, 4.73f, 3.317f, 3.365f, .138f, brass);
    craft.slab(-3.598f, 3.598f, -.879f, 4.71f, 3.36f, 3.495f, .127f, red, Enamel);
    craft.slab(-3.22f, 3.22f, -.56f, 4.42f, 3.48f, 3.58f, .163f, 0x29414c, Glazing);
    for (int k = -5; k <= 5; ++k)
    {
        float crossbeam = k * .579f;
        box(crossbeam - .028f, crossbeam + .028f, -.515f, 4.41f, 3.576f, 3.622f, iron);
        box(crossbeam - .061f, crossbeam + .061f, -.83f, 4.35f, 3.054f, 3.13f, k % 2 ? 0x71472f : 0x825132);
    }
    box(-3.51f, 3.51f, -.866f, -.75f, 3.03f, 3.099f, cream, false, true);
    for (int i = 0; i < 3; ++i)
    {
        float v = .28f + 1.43f * i;
        box(-3.04f, 3.04f, v, v + .091f, 3.003f, 3.059f, 0xffe4bb, false, true);
    }
    auto header = [&](float a, float b) {
        craft.slab(a - .074f, b + .074f, -.395f, .134f, 2.361f, 3.16f, .063f, iron);
        craft.slab(a - .042f, b + .042f, -.431f, -.387f, 2.425f, 3.133f, .016f, brass);
        board(a, b, -.442f, 2.449f, 3.111f, 3456, 128);
    };
    header(-2.003f, 2.003f);
    // The dark grout continues behind the two menu cards.
    for (int row = 0; row < 12; row++)
        for (int col = -10; col < 10; col++)
        {
            float px = .303f * (col + (row % 2) * .5f), py = .875f + .173f * row;
            auto dye = (row * 53 + col * 13) % 5 ? 0x43716f : 0x56817b;
            craft.face(point(px, 4.353f, py), point(px + .297f, 4.353f, py),
                       point(px + .297f, 4.353f, py + .166f), point(px, 4.353f, py + .166f), dye, Enamel);
        }
    for (float s : {-1.f, 1.f})
    {
        float a = s * 3.24f;
        box(a - .105f, a + .105f, 0, 4.4f, -.75f, .982f, 0x672f23, true);
        craft.slab(a - .152f, a + .152f, -.022f, 4.383f, .969f, 1.063f, .054f, cedar, Timber);
        craft.slab(a - .123f, a + .123f, -.019f, 4.417f, 2.307f, 3.179f, .041f, red, Enamel);
        // Long, low side sign visible from the station.
        float edge = s * 3.386f;
        craft.slab(edge - .043f, edge + .043f, .65f, 3.935f, 2.401f, 3.026f, .025f, brass);
        float start = s < 0 ? 3.901f : .684f, end = s < 0 ? .684f : 3.901f;
        auto panel = [&](float v, float y) { return point(s * 3.441f, v, y); };
        Civic::face(signs, panel(start, 2.426f), panel(end, 2.426f), panel(end, 3.001f), panel(start, 3.001f),
                    Civic::Diner, 3456, 128);
        for (int k = 0; k < 5; ++k)
        {
            float v = k * 1.059f + .068f;
            craft.slab(a - .122f, a + .122f, v - .071f, v + .071f, -.445f, 3.161f, .032f, iron);
            box(a - .137f, a + .137f, v - .081f, v + .081f, 1.064f, 1.116f, brass);
            if (k < 4)
            {
                for (int l = 0; l < 6; ++l)
                {
                    float b = v + .095f + l * .151f;
                    float side = a + s * .112f;
                    box(side - .018f, side + .018f, b, b + .112f, .204f, .926f, l % 2 ? 0x8b5436 : 0x6e422f);
                }
                box(a - .092f, a + .092f, v + .076f, v + .974f, 2.263f, 2.308f, 0xffdfac, false, true);
            }
        }
        float wing = s * 2.39f;
        box(wing - .79f, wing + .79f, 0, .13f, -.6f, 1.08f, 0x683621, true);
        craft.slab(wing - .818f, wing + .818f, -.072f, .179f, 1.055f, 1.119f, .066f, cedar, Timber);
        for (int i = 0; i < 11; ++i)
        {
            float k = wing - .763f + i * .138f;
            box(k, k + .1f, -.033f, .008f, .111f, .984f, i % 3 ? 0x9b6446 : 0xb67642);
        }
        // Rope-bound scalloped cloth, folded across each bay with a narrow hem.
        for (int flap = 0; flap < 5; ++flap)
        {
            float from = wing - .78f + flap * .312f;
            auto drape = [&](int j, float drop) {
                float f = j * .125f;
                float v = -.119f - .049f * std::sin(6.2832f * f + flap * .86f) * (.66f + drop * .34f);
                float hem = 1.947f + .104f * s * std::cos(flap + .23f) - .044f * std::sin(f * 3.14159f);
                return point(from + f * .296f, v, hem + (3.043f - hem) * drop);
            };
            for (int j = 0; j < 8; ++j)
                for (int band = 0; band < 3; band++)
                {
                    constexpr float levels[] = {0, .069f, .099f, 1};
                    float lo = levels[band], hi = levels[band + 1];
                    craft.face(drape(j, lo), drape(j + 1, lo), drape(j + 1, hi), drape(j, hi),
                               band == 1  ? 0xf1d4a2
                               : flap % 2 ? 0xb3462f
                                          : 0xd55131,
                               Weave);
                }
        }
        for (int i = 0; i < 3; ++i)
        {
            float u = s * (2.25f + i * .476f);
            box(u - .012f, u + .012f, -.703f, -.679f, 2.752f, 3.19f, iron);
            craft.pendant(u, -.691f, 2.825f - .046f * i);
        }
        // Glazed pantry jars alternate with stacks of bowls and steel flasks.
        float shelf = s * 1.87f;
        box(shelf - 1.15f, shelf + 1.15f, 3.86f, 4.36f, -.3f, .85f, 0x41271e, true);
        for (float level : {.86f, 1.36f, 2.13f})
        {
            craft.slab(shelf - 1.17f, shelf + 1.17f, 3.9f, 4.34f, level, level + .06f, .027f, cedar, Timber);
            box(shelf - 1.1f, shelf + 1.1f, 3.892f, 3.92f, level - .016f, level, 0xffda8b, false, true);
        }
        for (int i = 0; i < 5; i++)
        {
            float u = s * (1.01f + i * .419f);
            craft.slab(u - .186f, u + .186f, 3.819f, 3.87f, .076f, .83f, .021f, i % 2 ? 0x79533a : 0x60402c,
                       Timber);
            box(u + .084f, u + .123f, 3.784f, 3.821f, .37f, .567f, brass);
        }
        for (int i = 0; i < 10; i++)
        {
            float u = s * (.933f + i * .205f);
            constexpr uint32_t tones[] = {0x267064, 0xad4d28, 0xded4b4, 0x517673, 0x242f35, 0x923c24};
            uint32_t tone = tones[(i + (s < 0 ? 1 : 4)) % 6];
            float cap = 1.041f + .047f * ((i * 13) % 4);
            if (i % 3 == 2)
            {
                for (int j = 0; j < 4; j++)
                    craft.ring(u, 4.08f, .92f + j * .041f, 1.0f + j * .041f, .047f, .092f, 0xd7cdb8, Enamel);
            }
            else
            {
                craft.ring(u, 4.08f, .92f, .97f, .058f, .08f, tone, Enamel);
                craft.ring(u, 4.08f, .97f, cap, .08f, .076f, tone, Enamel);
                craft.ring(u, 4.08f, cap, cap + .031f, .076f, .044f, tone, Enamel);
                craft.ring(u, 4.08f, cap + .031f, cap + .069f, .044f, .033f, 0xb5966d);
                craft.ring(u, 4.08f, .978f, 1.014f, .081f, .081f, 0xe3d9b8, Weave);
            }
            if (i % 4 == 0 || i >= 7)
            {
                float v = i >= 7 ? 1.42f : 2.19f;
                float r = i >= 7 ? .091f : .109f;
                craft.ring(u, 4.13f, v, v + .209f, r * .67f, r, 0x86513d, Enamel);
                craft.ring(u, 4.13f, v + .209f, v + .264f, r, r * .57f, 0xa56c45, Enamel);
                vessel(u, 4.13f, v + .263f, v + .299f, r * .67f, r * .62f, 0x39291e);
            }
        }
        float u = s * 1.39f;
        craft.slab(u - .484f, u + .484f, 4.18f, 4.26f, 1.503f, 2.051f, .026f, iron);
        board(u - .45f, u + .45f, 4.15f, 1.53f, 2.02f, s < 0 ? 3584 : 3840, 256);
        const float pin = s * 1.15f;
        box(pin - .009f, pin + .009f, 2.68f, 2.7f, 2.28f, 3.19f, iron);
        craft.ring(pin, 2.69f, 2.25f, 2.44f, .227f, .051f, 0x814334, Enamel, 24);
        craft.ring(pin, 2.69f, 2.22f, 2.25f, .237f, .227f, brass, Metal, 24);
        vessel(pin, 2.69f, 2.156f, 2.219f, .109f, .144f, 0xffdfa6, true);
    }
    // Two places at one table. Retain the same sitting and collision points.
    box(-1.23f, 1.23f, 1.49f, 2.42f, -.42f, .74f, 0x3f2c25, true);
    craft.slab(-1.309f, 1.309f, 1.42f, 2.49f, .726f, .787f, .092f, 0x69432d, Timber);
    craft.slab(-1.304f, 1.304f, 1.427f, 2.482f, .77f, .791f, .091f, 0xdaab72);
    craft.slab(-1.308f, 1.308f, 1.422f, 2.485f, .79f, .80f, .09f, 0x925332, Timber);
    box(-1.08f, 1.08f, 2.62f, 3.1f, -.5f, .46f, 0x522d24, true);
    craft.slab(-1.10f, 1.1f, 2.61f, 3.14f, .429f, .51f, .067f, 0xaa5943, Weave);
    for (int k = 0; k < 16; k++)
    {
        float u = k * .147f - 1.154f;
        box(u - .022f, u + .022f, 1.453f, 1.50f, .052f, .711f, 0x9f714e);
    }
    for (float s : {-1.f, 1.f})
    {
        float u = s * .19f, v = 1.96f + s * .244f;
        craft.slab(u - .31f, u + .31f, v - .208f, v + .208f, .801f, .813f, .027f, 0x4f3028, Timber);
        craft.slab(u - .295f, u + .295f, v - .193f, v + .193f, .812f, .815f, .021f, 0x80614a, Weave);
        placeSetting(craft, u, v, s);
    }
    if (!live)
        tile.bulbs.push_back(point(-.46f, 1.12f, 3.06f));
}
} // namespace Metro
