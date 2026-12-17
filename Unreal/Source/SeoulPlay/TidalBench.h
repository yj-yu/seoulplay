#pragma once
#include "StreetFurniture.h"

// An outdoor induction bench. Build in the tangent frame of the seat and
// turn the shell, instruments and footprint together towards the station.
namespace Metro::TidalBench
{
inline constexpr Pos location{4396.6, -7556.27};
inline constexpr float east = .8660254f, north = .5f;
inline constexpr float left = -1.2f, right = 3.2f;
inline constexpr float Tau = 6.283185307f;
inline constexpr uint32_t jade = 0x1d4248, ink = 0x152428, bronze = 0xc68e58, lip = 0xe4ba80;
inline constexpr uint32_t green = 0x86eedf, milk = 0xf6db9e;
inline float crest(float u)
{
    float x = u + .34f, y = u - 3.05f;
    return 1.027f + 1.72f * std::exp(-.52f * x * x) + .65f * std::exp(-3.22f * y * y);
}

inline void soundboard(const Furniture::Builder& b)
{
    using namespace Furniture;
    // Bend each stave up from the rolled front lip into the acoustic
    // back. Connecting both skins makes the underside visible as well.
    struct Node
    {
        float v, h;
    };
    auto strip = [&](float u) {
        constexpr int heel = 7, sweep = 11, top = heel + sweep + 2;
        std::array<Node, top + 1> q{};
        float head = crest(u);
        for (int i = 0; i <= heel; ++i)
        {
            float a = i * Tau / (4 * heel);
            q[i] = {-.211f - .12f * std::cos(a), .35f + .12f * std::sin(a)};
        }
        for (int i = 0; i <= sweep; ++i)
        {
            float a = i * Tau / (4 * sweep);
            q[heel + 1 + i] = {.25f + .308f * std::sin(a), .45f + .322f * (1.f - std::cos(a))};
        }
        q[top] = {.566f + .088f * head, head};
        return q;
    };
    constexpr uint32_t tones[] = {0x976037, 0xc1814e, 0xb17045, 0xb97943, 0xc78d56, 0xbf7c48, 0xab6940};
    constexpr int reeds = 44;
    for (int i = 0; i < reeds; ++i)
    {
        float u = left + .05f + .1f * i;
        auto p = strip(u);
        auto board = tones[(i * i + 3 * i + i / 3) % 7];
        auto corners = [&](size_t j) {
            auto before = p[j == 0 ? 0 : j - 1], after = p[std::min(j + 1, p.size() - 1)];
            float dh = after.h - before.h, dv = after.v - before.v;
            float k = .064f / std::hypot(dv, dh);
            auto a = p[j];
            return std::array<Point, 4>{b.at(u - .043f, a.v, a.h), b.at(u + .043f, a.v, a.h),
                                        b.at(u + .043f, a.v + k * dh, a.h - k * dv),
                                        b.at(u - .043f, a.v + k * dh, a.h - k * dv)};
        };
        auto c = corners(0);
        b.cap(c, board, Timber, true);
        for (size_t j = 1; j < p.size(); ++j)
        {
            auto d = corners(j);
            for (int side = 0; side < 4; ++side)
            {
                int after = (side + 1) % 4;
                b.face(c[side], c[after], d[after], d[side], board, Timber);
            }
            c = d;
        }
        b.cap(c, bronze, Metal, false);
    }
    // Continuous cast brass rim and recessed diffuser across all the ribs.
    for (int i = 0; i < 112; ++i)
    {
        auto point = [&](int j, float v, float h) {
            float u = left - .012f + (right - left + .024f) * j / 112;
            float high = crest(u);
            return b.at(u, .566f + .088f * high + v, high + h);
        };
        auto edge = [&](float a, float h, float d, float k, uint32_t color, float finish) {
            b.mesh.quad(point(i, a, h), point(i + 1, a, h), point(i + 1, d, k), point(i, d, k), color, 1, 1,
                        finish);
        };
        edge(-.026f, -.104f, -.026f, -.078f, bronze, Metal);
        edge(-.026f, -.078f, -.026f, -.055f, green, 112.f);
        edge(-.026f, -.055f, -.026f, .008f, jade, Enamel);
        edge(-.026f, .008f, -.012f, .022f, bronze, Metal);
        edge(-.012f, .022f, .09f, .022f, lip, Metal);
        edge(.09f, .022f, .097f, -.101f, jade, Metal);
        edge(.097f, -.101f, -.026f, -.104f, ink, Metal);
    }
}

inline void driver(const Furniture::Builder& b, float x, float z, float radius)
{
    using namespace Furniture;
    // Spin the rolled surround, cone and dust cap about a horizontal axis.
    auto polar = [&](float angle, float scale, float front) {
        return b.at(x + radius * scale * std::cos(angle), .52f - radius * front,
                    z + radius * scale * std::sin(angle));
    };
    constexpr int parts = 72;
    for (int i = 0; i < parts; ++i)
    {
        float lo = Tau * i / parts, hi = Tau * (i + 1) / parts;
        auto rim = [&](float r0, float f0, float r1, float f1, uint32_t color, float material) {
            b.mesh.quad(polar(lo, r0, f0), polar(hi, r0, f0), polar(hi, r1, f1), polar(lo, r1, f1), color, 1, 1,
                        material);
        };
        rim(1.f, -.89f, 1.f, .18f, jade, Metal);
        rim(1.f, .18f, .96f, .23f, lip, Metal);
        rim(.96f, .23f, .835f, .23f, ink, Metal);
        rim(.835f, .23f, .796f, .23f, bronze, Metal);
        rim(.796f, .23f, .762f, .23f, green, 112.f);
        rim(.762f, .23f, .69f, .245f, ink, Enamel);
        rim(.69f, .245f, .612f, .19f, 0x343a39, Enamel);
        rim(.612f, .19f, .282f, -.054f, 0x49504d, Weave);
        rim(.282f, -.054f, .253f, -.01f, ink, Metal);
        for (int j = 0; j < 7; ++j)
        {
            float a = Tau * j / 28, c = Tau * (j + 1) / 28;
            rim(.253f * std::cos(a), -.01f + .22f * std::sin(a), .253f * std::cos(c),
                -.01f + .22f * std::sin(c), bronze, Metal);
        }
        // Individual index marks, with a long one at each quadrant.
        auto tick = [&](float angle, float r) { return polar(angle, r, .235f); };
        b.face(tick(lo, .883f), tick(lo + .024f, .883f), tick(lo + .024f, i % 18 ? .917f : .948f),
               tick(lo, i % 18 ? .917f : .948f), i % 6 ? bronze : milk, i % 6 ? Metal : Paper);
    }
}

inline void console(const Furniture::Builder& b)
{
    using namespace Furniture;
    b.slab(-1.18f, .455f, -.255f, .44f, .425f, .885f, .11f, jade, Metal);
    b.slab(-1.193f, .469f, -.294f, .455f, .818f, .877f, .13f, bronze, Metal);
    b.slab(-1.205f, .48f, -.31f, .468f, .86f, .936f, .134f, ink, Enamel);
    b.slab(-1.04f, .315f, .24f, .422f, .91f, 1.36f, .072f, ink, Metal);
    b.slab(-1.017f, .292f, .21f, .436f, .969f, 1.334f, .055f, bronze, Metal);
    b.mesh.quad(b.at(-.986f, .208f, .989f), b.at(.26f, .208f, .989f), b.at(.26f, .208f, 1.312f),
                b.at(-.986f, .208f, 1.312f), 0x26767b, 1, 1, 114.f);
    for (int i = 0; i < 2; ++i)
    {
        float u = i ? .027f : -.757f;
        b.ring(u, -.038f, .936f, .973f, .195f, .181f, bronze, Metal, 40);
        b.ring(u, -.038f, .973f, .982f, .181f, .161f, ink, Metal, 40);
        b.ring(u, -.038f, .982f, .984f, .161f, .151f, green, Paper, 40);
        b.ring(u, -.038f, .984f, .99f, .151f, .023f, jade, Metal, 40);
        b.ring(u, -.038f, .99f, 1.013f, .023f, .022f, lip, Metal, 20);
        b.ring(u, -.038f, 1.013f, 1.015f, .022f, 0, lip, Metal, 20);
        for (int j = 0; j < 3; ++j)
        {
            float x = u - .091f + j * .091f;
            b.slab(x - .032f, x + .032f, -.258f, -.217f, .934f, .949f, .009f, j == i ? milk : 0x719795,
                   j == i ? Paper : Enamel);
        }
    }
    for (int i = 0; i < 4; ++i)
    {
        float u = -.475f + i * .073f, v = -.167f + ((i * 7) % 4) * .084f;
        b.slab(u - .006f, u + .006f, -.234f, .175f, .935f, .944f, .003f, bronze);
        b.slab(u - .028f, u + .028f, v - .012f, v + .012f, .942f, .972f, .007f, lip);
    }
    for (int i = 0; i < 23; ++i)
    {
        float u = -1.f + .058f * i;
        b.slab(u - .013f, u + .013f, -.263f, -.24f, .526f, .745f, .01f, bronze);
    }
}
inline void install(Tile& tile)
{
    using namespace Furniture;
    if (tile.key != tileOf(location))
        return;
    float x = float(location.x - tile.east), z = float(-location.y - tile.south);
    float ground = tile.sample(x, z);
    auto& m = tile.meshes[Solid];
    auto first = m.vertices.size();
    Builder b{m, {}};
    b.slab(left + .024f, right - .024f, -.227f, .623f, -.26f, .116f, .17f, ink, Stone);
    b.slab(left + .04f, right - .04f, -.242f, .61f, .116f, .138f, .155f, milk, Paper);
    b.slab(left, right, -.26f, .686f, .138f, .217f, .135f, jade, Metal);
    b.slab(left + .03f, right - .03f, -.18f, .586f, .217f, .415f, .125f, ink, Metal);
    b.slab(left + .03f, right - .03f, -.25f, .598f, .302f, .352f, .082f, bronze, Metal);
    soundboard(b);
    console(b);
    driver(b, -.389f, 1.972f, .474f);
    driver(b, 2.962f, 1.164f, .208f);
    // Vibration pads at hand height are independent of the timber slats.
    for (float u : {.566f, 1.62f, 2.673f})
    {
        int panels = (u > 1.f && u < 2.f) ? 2 : 1;
        b.slab(u - .037f, u + .037f, -.131f, .34f, .425f, .65f, .03f, jade, Metal);
        for (int side = 0; side < panels; ++side)
        {
            float pad = u + (panels == 1 ? 0.f : side ? .087f : -.087f);
            float v = panels == 1 ? -.24f : -.433f;
            b.slab(pad - .075f, pad + .075f, v, .455f, .649f, .673f, .065f, lip, Metal);
            b.slab(pad - .078f, pad + .078f, v - .004f, .45f, .67f, .683f, .063f, green, Paper);
            b.slab(pad - .081f, pad + .081f, v - .008f, .45f, .683f, .717f, .066f, ink, Enamel);
            for (int j = 0; j < 7; ++j)
            {
                float k = v + .129f + .052f * j;
                b.slab(pad - .048f, pad + .048f, k - .006f, k + .006f, .716f, .724f, .005f, bronze, Metal);
                if (panels == 2)
                {
                    float l = pad - .054f + j * .016f;
                    // The two seven-note strips have distinct coordinates
                    // along U. A static copper inlay remains on other hosts.
                    m.quad(b.at(l, v + .058f, .719f), b.at(l + .012f, v + .058f, .719f),
                           b.at(l + .012f, v + .085f, .719f), b.at(l, v + .085f, .719f), side ? milk : green,
                           .054f, 1.f, 116.f + side + .075f + j * .134f);
                }
            }
        }
    }
    auto place = [&](Point p) {
        return Point{x + east * p.x + north * p.z, z - north * p.x + east * p.z, ground + p.h};
    };
    for (size_t i = first; i < m.vertices.size(); ++i)
        m.vertices[i].p = place(m.vertices[i].p);
    Parcel wall{};
    wall.x0 = wall.x1 = x;
    wall.z0 = wall.z1 = z;
    for (auto p : {b.at(left, -.335f, 0), b.at(right, -.335f, 0), b.at(right, .855f, 0), b.at(left, .855f, 0)})
    {
        auto t = place(p);
        wall.ring.push_back(t);
        wall.x0 = std::min(wall.x0, t.x);
        wall.x1 = std::max(wall.x1, t.x);
        wall.z0 = std::min(wall.z0, t.z);
        wall.z1 = std::max(wall.z1, t.z);
    }
    tile.buildings.push_back(std::move(wall));
}
} // namespace Metro::TidalBench
