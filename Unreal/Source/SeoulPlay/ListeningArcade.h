#pragma once
#include "Shopfront.h"

// The public listening room faces the pedestrian forecourt at Exit 11.
// Keep its portal, the fluted gallery above and the windows on the two
// rising side streets in the same frame as the surveyed footprints.
namespace Metro::ListeningArcade
{
using StreetType::Collection;
using StreetType::Frame;
constexpr Key cell{8, 15};
constexpr int address = 97;
constexpr Pos threshold{4417.06, -7540.22};
constexpr Pos inward{.4103646773, .9119215052};
constexpr uint32_t brass = 0xc59a64, dark = 0x193636, bronze = 0x956235, sea = 0x287277, cream = 0xffdda2;
constexpr float Tau = 6.283185307f;

inline void frontage(Mesh& metal, Mesh& rooms, Collection& street, const Tile& tile, const Frame& wall,
                     float mid, float width, unsigned set, unsigned letter, unsigned seed, bool marquee)
{
    // Streets rise by almost three metres to the north. Sink both ends
    // into the lower flagstone so the shop cannot float above the hill.
    float half = width * .5f;
    auto sill = [&](float x) {
        auto p = wall.at(mid + x, .13f, 0);
        return tile.sample(p.x, p.z);
    };
    float h = std::min({sill(-half), sill(0), sill(half)});
    auto at = [&](float x) {
        Point p = wall.at(mid + x, .13f, 0);
        p.h = h + 3.12f;
        return p;
    };
    Frame f = wall;
    f.origin = at(0);
    Shopfront::append(rooms, metal, at(-half), at(half), width * .195f, set, seed);
    street.plate(metal, f, 0, .158f, width + .052f, -.009f, letter, seed);
    const float top = width * .25f;
    if (!marquee)
    {
        const float signSide = (seed % 2u ? 1.f : -1.f) * (half - .35f);
        street.project(metal, f, signSide, .448f, .82f, set % 3u == 1u, set, seed);
    }
    constexpr unsigned finishes[] = {0x7a3e23, 0xad8660, 0x116566, 0x384969, 0x7b5441};
    const auto dye = marquee ? sea : finishes[set % 5u];
    // Shallow reveals around the acrylic and double glass doors. The
    // broad steel band holds a set of narrow square-section light baffles.
    for (int side : {-1, 1})
    {
        float x = side * (half + .14f);
        f.sleeve(metal, x - .102f, x + .102f, -.15f, .11f, -3.34f, top + .13f, dye);
        for (int i = -2; i <= 2; i++)
        {
            float u = x + i * .041f;
            f.sleeve(metal, u - .011f, u + .011f, .11f, .149f, -3.31f, top + .129f, i == 0 ? brass : bronze);
        }
        f.sleeve(metal, x - .11f, x + .11f, -.108f, .16f, -3.32f, -2.68f, 0x2e3940, Furniture::Stone);
        if (marquee)
        {
            float post = side * .963f;
            f.sleeve(metal, post - .033f, post + .033f, 0, .085f, -3.19f, -.07f, brass);
            f.sleeve(metal, post - .012f, post + .012f, .087f, .096f, -2.9f, -.2f, cream, Furniture::Paper);
            float handle = side * .16f;
            f.sleeve(metal, handle - .021f, handle + .021f, .054f, .106f, -2.54f, -1.49f, brass);
            for (float y : {-2.46f, -1.57f})
                f.sleeve(metal, handle - .017f, handle + .017f, -.02f, .054f, y - .024f, y + .024f, bronze);
        }
    }
    f.sleeve(metal, -half - .25f, half + .25f, -.14f, .4f, top + .07f, top + .19f, dye);
    f.sleeve(metal, -half - .25f, half + .25f, .2f, .443f, top + .16f, top + .209f, brass);
    // Elliptic cover made from bent, separate metal slats. Each has a
    // lit return and a dark underside so the silhouette survives at night.
    int n = int(width * 13);
    auto cut = [&](float a) { return .59f + .46f * std::sqrt(std::max(0.f, 1.f - a * a)); };
    for (int i = 0; i < n; i++)
    {
        float u = (i + .5f) / n;
        float x = width * (u - .5f);
        float d = cut(2 * u - 1.f) * (marquee ? 1.763f : 1.f);
        f.sleeve(metal, x - .031f, x + .031f, .092f, d, .099f, .156f, i % 4u == 0 ? brass : bronze);
        metal.quad(f.at(x - .023f, d + .006f, .102f), f.at(x + .023f, d + .006f, .102f),
                   f.at(x + .023f, d + .006f, .15f), f.at(x - .023f, d + .006f, .15f), cream, 1, 1, -5);
    }
}

inline void frieze(Mesh& metal)
{
    // A continuous curled ribbon turns from the hotel to the side street.
    // The two Bezier joins share a tangent. Corner fins turn with the facade
    // and rise in a double wave, lit on the inner arris.
    struct Station
    {
        Point p;
        float x, z;
    };
    auto station = [](int i) {
        constexpr int first = 48;
        Point a{404.05f, 27.2f, 0}, b{401.83f, 33.78f, 0}, c{405.05f, 35.55f, 0}, d{411.7f, 38.0f, 0};
        Point e{415.94f, 39.56f, 0}, g{420.56f, 42.45f, 0}, j{425.82f, 43.15f, 0};
        if (i > first)
        {
            a = d;
            b = e;
            c = g;
            d = j;
        }
        float u = i <= first ? float(i) / first : float(i - first) / first;
        float v = 1 - u;
        auto curve = [&](float p, float q, float r, float s) {
            return v * v * v * p + 3 * v * v * u * q + 3 * v * u * u * r + u * u * u * s;
        };
        auto diff = [&](float p, float q, float r, float s) {
            return v * v * (q - p) + 2 * v * u * (r - q) + u * u * (s - r);
        };
        float x = diff(a.x, b.x, c.x, d.x), z = diff(a.z, b.z, c.z, d.z);
        float len = std::hypot(x, z);
        return Station{{curve(a.x, b.x, c.x, d.x), curve(a.z, b.z, c.z, d.z), 0}, x / len, z / len};
    };
    constexpr int count = 96;
    constexpr float at = 39.80f;
    auto low = [](float i) {
        return 36.12f + 1.05f * std::sin((i / 96.f + .09f) * Tau) + .38f * std::sin((i / 48.f + .31f) * Tau);
    };
    auto high = [](float i) { return 39.24f + .36f * std::sin((i / 48.f + .19f) * Tau); };
    for (int i = 0; i < count; i++)
    {
        Station a = station(i), b = station(i + 1);
        float u = i + .5f;
        Frame f{{.5f * (a.p.x + b.p.x), .5f * (a.p.z + b.p.z), 0}, a.x, a.z};
        float width = std::hypot(a.p.x - b.p.x, a.p.z - b.p.z);
        float down = low(u), up = high(u);
        // Thin continuous soffits and a folded backing behind the columns.
        auto p = [](Station q, float out, float height) {
            return Point{q.p.x - q.z * out, q.p.z + q.x * out, height};
        };
        auto ribbon = [&](float d0, float d1, float y0, float y1, float y2, float y3, unsigned dye,
                          float finish = Furniture::Metal) {
            metal.quad(p(a, d0, y0), p(b, d0, y1), p(b, d1, y2), p(a, d1, y3), dye, 1, 1, finish);
        };
        ribbon(-.055f, -.055f, low(i), low(i + 1), at, at, 0x172833, Furniture::Glazing);
        ribbon(-3.7f, .14f, low(i) + .015f, low(i + 1) + .015f, low(i + 1), low(i), dark);
        ribbon(-3.7f, .23f, at, at, at, at, dark);
        ribbon(.14f, .14f, low(i), low(i + 1), low(i + 1) + .074f, low(i) + .074f, brass);
        ribbon(.142f, .142f, low(i) + .09f, low(i + 1) + .09f, low(i + 1) + .143f, low(i) + .143f, cream, -5.f);
        ribbon(.23f, .23f, at - .205f, at - .205f, at, at, brass);
        float step = .24f + .24f * (.5f + .5f * std::cos(u * .183f));
        f.sleeve(metal, -width * .36f, width * .36f, -.13f, step, down + .175f, up, i % 4 == 0 ? bronze : dark);
        f.sleeve(metal, width * .25f, width * .36f, step, step + .025f, down + .17f, up, brass);
        float gleam = .4f + .77f * (.5f + .5f * std::sin(Tau * u / 34));
        metal.quad(f.at(-width * .17f, step + .01f, down + .18f),
                   f.at(-width * .046f, step + .01f, down + .18f),
                   f.at(-width * .046f, step + .01f, down + gleam),
                   f.at(-width * .17f, step + .01f, down + gleam), i % 7 == 0 ? cream : 0x77dcc8, 1, 1, -8.f);
    }
}
inline void install(Tile& tile, Mesh& rooms, Collection& street)
{
    if (tile.key != cell)
        return;
    Mesh& m = tile.meshes[Solid];
    for (const auto& b : tile.buildings)
    {
        // Leave other revisions of the survey at their original grade.
        if (b.id == address && b.ring.size() == 21)
        {
            Point a = b.ring[2], c = b.ring[1];
            float span = std::hypot(c.x - a.x, c.z - a.z);
            if (std::abs(span - 13.159f) > .025f)
                continue;
            auto wall = Frame::from(a, c, span);
            frontage(m, rooms, street, tile, wall, .5f * span, 8.74f, 1, 16, 0x71b4u, true);
            for (int side : {-1, 1})
            {
                auto panel = wall;
                panel.origin = wall.at(.5f * span + 5.468f * side, .071f, 0);
                panel.origin.h = tile.sample(panel.origin.x, panel.origin.z);
                panel.sleeve(m, -.83f, .83f, -.11f, .139f, -.28f, 5.52f, dark);
                for (int col = 0; col < 21; col++)
                {
                    float x = -.78f + .078f * col;
                    float level = 1.33f + .56f * std::sin(Tau * col / 21 + .224f * side);
                    panel.sleeve(m, x - .021f, x + .021f, .139f, .168f, -.165f, 5.574f, brass);
                    panel.sleeve(m, x - .011f, x + .011f, .17f, .185f, level, level + .625f, cream,
                                 Furniture::Paper);
                }
                street.project(m, panel, 0, 2.95f, .912f, true, side == 1 ? 26 : 1, 0x26b1u);
            }
            frieze(m);
        }
        if (b.id == 96 && b.ring.size() == 30)
        {
            Point a = b.ring[13], c = b.ring[12];
            float span = std::hypot(c.x - a.x, c.z - a.z);
            if (span < 14.f || span > 14.5f)
                continue;
            auto wall = Frame::from(a, c, span);
            frontage(m, rooms, street, tile, wall, .244f * span, 6.23f, 0, 7, 0xc391u, false);
            frontage(m, rooms, street, tile, wall, .752f * span, 6.23f, 12, 22, 0x149au, false);
        }
        if (b.id == 98 && b.ring.size() == 11)
        {
            Point a = b.ring[8], c = b.ring[7];
            float span = std::hypot(c.x - a.x, c.z - a.z);
            if (span < 32.7f || span > 33.f)
                continue;
            auto wall = Frame::from(a, c, span);
            constexpr int style[] = {11, 8, 9, 15};
            constexpr int shop[] = {19, 17, 20, 21};
            for (int i = 0; i < 4; i++)
                frontage(m, rooms, street, tile, wall, (i + .5f) * span * .25f, 7.08f, style[i], shop[i],
                         0x78adu + i * 167, false);
        }
    }
}
} // namespace Metro::ListeningArcade
