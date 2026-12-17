#pragma once
#include "StreetType.h"

// Haeon is a single continuous street interior. Both runtimes keep the
// footprint, planted beds and handrails in the walkable street scene.
namespace Metro::Haeon
{
namespace Detail
{
using namespace Furniture;
constexpr unsigned milk = 0xe9e4d3, linen = 0xcbbfa9, jade = 0x357474, ink = 0x203739, patina = 0x567873,
                   gold = 0xc69959, wood = 0xa76d45, glow = 0xffe7bd, cool = 0xabf3e1;
constexpr float tau = 6.28318531f;

struct Atelier
{
    Tile& site;
    StreetType::Collection& signs;
    Mesh mesh;
    Builder b{mesh, {}};
    explicit Atelier(Tile& t, StreetType::Collection& s) : site(t), signs(s) {}

    Point at(float x, float y, float z) const { return b.at(x, y, z); }
    Point world(Point v) const
    {
        const auto p = place(v.x, -v.z);
        return {float(p.x - site.east), float(-p.y - site.south), level + v.h};
    }
    void box(float l, float r, float f, float a, float low, float high, unsigned dye, Finish surface = Metal)
    {
        Point v[8];
        for (int i = 0; i < 8; i++)
            v[i] = at(i & 1 ? r : l, i & 2 ? a : f, i & 4 ? high : low);
        auto face = [&](int d, int e, int g, int h) { b.face(v[d], v[e], v[g], v[h], dye, surface); };
        face(0, 1, 5, 4);
        face(1, 3, 7, 5);
        face(3, 2, 6, 7);
        face(2, 0, 4, 6);
        face(0, 2, 3, 1);
        face(4, 5, 7, 6);
    }
    void lit(Point a, Point c, Point d, Point e, unsigned dye = glow) { mesh.quad(a, c, d, e, dye, 1, 1, -8); }
    void ribbon(float l, float r, float y, float bottom, float h, unsigned dye = glow)
    {
        lit(at(l, y, bottom), at(r, y, bottom), at(r, y, bottom + h), at(l, y, bottom + h), dye);
    }
    void panel(float x, float y, float z, float w, float h, unsigned type)
    {
        // Handed so Hangul reads from either side of the doorway.
        signs.print(world(at(x - w * .5f, y, z)), world(at(x + w * .5f, y, z)), h, StreetType::Stop, type, 255);
    }
    void blockWalk(float x, float y, float w, float d)
    {
        site.barriers.push_back({place(x, y), right, w * .5, d * .5, level});
    }

    void front()
    {
        box(-5.582f, 5.582f, -.08f, .21f, 3.02f, eave + .01f, ink);
        // Folded, double-height bronze fins shade the original office above.
        for (int j = -18; j <= 18; j++)
        {
            float x = j * .3f, touch = .31f + .38f * (.5f + .5f * std::sin(.38f * j));
            float top = 9.1f + touch * 2.4f + .079f * j;
            box(x - .026f, x + .026f, -touch, .014f, 5.27f, top, j % 3 ? patina : gold);
            box(x - .034f, x + .034f, -touch - .024f, -touch, 5.32f, top, gold);
        }
        b.slab(-5.614f, 5.614f, -1.431f, .025f, 3.94f, 5.37f, .24f, 0x263c3e);
        b.slab(-5.632f, 5.632f, -1.45f, -.127f, 5.265f, 5.35f, .261f, gold);
        panel(0, -1.441f, 4.012f, 9.768f, 1.189f, 24);
        b.slab(-5.71f, 5.71f, -1.583f, .142f, 3.764f, 4.004f, .322f, wood, Timber);
        b.slab(-5.727f, 5.727f, -1.605f, .146f, 3.714f, 3.802f, .308f, linen, Enamel);
        ribbon(-5.40f, 5.40f, -1.610f, 3.731f, .036f);
        for (int s : {-1, 1})
        {
            float x = s * 3.526f;
            box(x - 2.049f, x + 2.049f, -.007f, .202f, -.592f, 3.034f, jade, Glazing);
            b.slab(x - 1.987f, x + 1.987f, -.096f, .09f, -.511f, .365f, .081f, linen, Stone);
            b.slab(x - 2.025f, x + 2.025f, -.139f, .1f, .308f, .378f, .083f, gold);
            for (int i = -9; i <= 9; i++)
            {
                float f = x + .205f * i;
                float reach = .075f + .086f * std::cos(.311f * i) * std::cos(.311f * i);
                box(f - .017f, f + .017f, -reach, .004f, .373f, 3.762f, i % 3 ? patina : gold);
            }
            box(x - 1.512f, x + 1.512f, -.212f, -.044f, 1.07f, 1.862f, ink);
            panel(x, -.225f, 1.119f, 2.91f, .694f, s < 0 ? 28 : 29);
            float j = s * 1.584f;
            b.slab(j - .103f, j + .103f, -.32f, .203f, -.496f, 3.768f, .09f, linen, Enamel);
            ribbon(j - .021f, j + .021f, -.322f, -.326f, 3.848f, cool);
            float c = s * 5.427f;
            b.slab(c - .158f, c + .158f, -.248f, .231f, -.522f, 3.78f, .091f, patina);
            lit(at(j, -1.129f, 3.707f), at(c, -1.129f, 3.707f), at(c, -1.061f, 3.707f), at(j, -1.061f, 3.707f));
        }
        box(-1.566f, 1.566f, -.26f, .279f, 2.938f, 3.81f, ink);
        panel(0, -.272f, 3.08f, 2.51f, .584f, 30);
        lit(at(-1.47f, -.202f, 2.936f), at(1.47f, -.202f, 2.936f), at(1.47f, .16f, 2.936f),
            at(-1.47f, .16f, 2.936f));
    }

    // A line of tactile brass bars finishes at a domed warning strip on
    // either end of the 1:13.33 ramp. The floor under the feet uses the
    // very same function as the vertices, without a collision seam.
    void approach()
    {
        auto strip = [&](float l, float r, float p, float q, float h, unsigned dye, Finish surface) {
            auto ground = [&](float x, float y) { return at(x, y, h + rise(y)); };
            b.face(ground(l, p), ground(r, p), ground(r, q), ground(l, q), dye, surface);
        };
        box(-width, width, run, end, -.418f, -.006f, 0x635f54, Stone);
        for (int i = -6; i < 6; i++)
            for (int j = 0; j < 7; j++)
            {
                float x = i * .85f, y = run + j * .847f;
                box(x, x + .846f, y, y + .843f, -.008f, 0, ((i + 3 * j) & 4) ? 0xc1baaa : 0xcac2b5, Stone);
            }
        auto threshold = [&](float x, float y) { return at(x, y, sill(x, y) + .001f); };
        for (float s : {-1.f, 1.f})
        {
            for (int i = 0; i < 3; ++i)
            {
                const float a = i * .74f, b0 = i == 2 ? throat + flare : a + .74f;
                const float l = s > 0 ? a : -b0, r = s > 0 ? b0 : -a;
                for (int j = 0; j < 6; ++j)
                {
                    float p = -apron * (1.f - j / 6.f), q = -apron * (1.f - (j + 1) / 6.f);
                    b.face(threshold(l, p), threshold(r, p), threshold(r, q), threshold(l, q),
                           i == 2 ? 0x625c53 : j == 5 ? gold : 0xa99f90, j == 5 ? Metal : Stone);
                }
            }
        }
        strip(-throat, throat, 0, run, -.004f, 0x8c8276, Stone);
        for (int i = -2; i < 2; i++)
            for (int j = 0; j < 8; j++)
                strip(i * .74f + .002f, (i + 1) * .74f - .002f, j * .685f + .002f, (j + 1) * .685f - .002f, 0,
                      j % 3 == 0 ? 0xb3a598 : 0xb9aba0, Stone);
        for (int i = -2; i <= 2; i++)
            for (int j = 0; j < 9; j++)
                strip(i * .061f - .013f, i * .061f + .013f, .422f + .514f * j, .907f + .514f * j, .006f, gold,
                      Metal);
        for (float p : {.16f, run - .302f})
            for (int j = -6; j <= 6; j++)
                for (int i = 0; i < 4; i++)
                {
                    float y = p + .061f * i;
                    b.ring(.061f * j, y, rise(y) - .002f, rise(y) + .006f, .021f, .013f, gold, Metal, 8);
                    b.ring(.061f * j, y, rise(y) + .006f, rise(y) + .007f, .013f, 0, gold, Metal, 8);
                }
        strip(-1.49f, 1.49f, -.218f, .05f, .004f, gold, Metal);
        for (float s : {-1.f, 1.f})
        {
            const float x = 3.286f * s, rail = 1.441f * s;
            blockWalk(x, run * .5f, 3.61f, run);
            b.slab(x - 1.809f, x + 1.809f, .101f, run, -.484f, .403f, .251f, 0xbba893, Stone);
            b.slab(x - 1.81f, x + 1.81f, .107f, run, .365f, .436f, .254f, gold);
            b.slab(x - 1.747f, x + 1.747f, .189f, run - .081f, .431f, .447f, .213f, 0x34382a, Stone);
            for (int i = 0; i < 5; i++)
            {
                float y = .42f + i * 1.156f;
                b.ring(rail, y, rise(y) + .024f, .845f + rise(y), .025f, .025f, gold);
            }
            for (int j = 0; j < 16; j++)
            {
                auto post = [&](int n, float y) {
                    float a = tau * n / 16;
                    return at(rail + .045f * std::cos(a), y, .845f + .045f * std::sin(a) + rise(y));
                };
                b.face(post(j, .312f), post(j, 5.19f), post(j + 1, 5.19f), post(j + 1, .312f), wood, Timber);
            }
            auto guide = [&](float y, float z) { return at(s * 1.469f, y, rise(y) + z); };
            lit(guide(.34f, .088f), guide(run - .26f, .088f), guide(run - .26f, .117f), guide(.34f, .117f),
                cool);
        }
    }

    // The two rain gardens double as guards. Blades are folded along a
    // vein, fan out at the base and droop under their own weight.
    void gardens()
    {
        unsigned seed = 14703;
        auto uniform = [&]() {
            seed = seed * 1664525u + 1013904223u;
            return float(seed >> 8) / 16777216.f;
        };
        for (float s : {-1.f, 1.f})
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 6; j++)
                {
                    float x = s * (2.121f + i * .792f + .306f * (uniform() - .5f));
                    float y = .781f + j * .812f + .253f * (uniform() - .5f);
                    float scale = .29f + .126f * i + .31f * uniform();
                    b.ring(x, y, .441f, .524f, scale * .381f, scale * .248f, 0x6e695e, Stone, 9);
                    b.ring(x, y, .524f, .586f, scale * .248f, .018f, 0xa39986, Stone, 9);
                    constexpr unsigned fern[] = {0x274f47, 0x444e36, 0x5a7a5f, 0x688459, 0x295953, 0x839167};
                    for (int leaf = 0; leaf < 11; leaf++)
                    {
                        float angle = leaf * 2.39996f + uniform() * .71f;
                        float c = std::cos(angle), sn = std::sin(angle);
                        float reach = (.46f + .61f * uniform()) * scale;
                        float tall = scale * (.86f + uniform()) * (1.65f - .084f * leaf);
                        float breadth = .064f + .12f * scale * uniform();
                        unsigned tint = fern[(seed >> 4) % 6];
                        auto blade = [&](int k, int v) {
                            float u = k / 12.f, d = reach * u * (.41f + .59f * u);
                            float w = v * breadth * (.027f + std::sin(3.105f * u)) *
                                      (.84f + .16f * std::sin(u * 23.f + j));
                            float z =
                                .481f + tall * u * (1.71f - (.67f + .038f * leaf) * u * u) - std::abs(w) * .35f;
                            return at(x + d * c - w * sn, y + d * sn + w * c, z);
                        };
                        for (int k = 0; k < 12; k++)
                            for (int m = -1; m < 1; m++)
                                b.face(blade(k, m), blade(k + 1, m), blade(k + 1, m + 1), blade(k, m + 1),
                                       m ? tint : tint + 0x0c0c04, Foliage);
                    }
                }
        // Small folded ground cover clumps hide the singular roots of
        // the taller leaves. Keep the edges shy of the handrail.
        for (float s : {-1.f, 1.f})
            for (int i = 0; i < 210; i++)
            {
                float x = (1.88f + uniform() * 2.858f) * s, y = .521f + uniform() * 4.54f;
                for (int j = 0; j < 6; j++)
                {
                    float a = uniform() * tau, r = .083f + .19f * uniform(), w = .024f + .049f * uniform(),
                          h = .086f + .32f * uniform();
                    auto p = [&](float t, float side, float z) {
                        return at(x + t * std::cos(a) - side * std::sin(a),
                                  y + t * std::sin(a) + side * std::cos(a), .435f + z);
                    };
                    auto dye = j % 3 ? 0x577451 : 0x7d8d61;
                    b.face(p(0, 0, 0), p(.51f * r, -w, h * .91f), p(r, 0, h), p(.49f * r, .015f * w, h), dye,
                           Foliage);
                    b.face(p(0, 0, 0), p(.49f * r, .015f * w, h), p(r, 0, h), p(.51f * r, w, h * .91f),
                           dye + 0x090d0a, Foliage);
                }
            }
        for (float s : {-1.f, 1.f})
            for (float y : {1.38f, 3.82f})
            {
                float x = s * 2.375f;
                b.ring(x, y, .454f, 1.06f, .022f, .022f, ink);
                b.ring(x, y, 1.06f, 1.086f, .072f, .086f, gold);
                b.ring(x, y, 1.086f, 1.239f, .078f, .078f, glow, Paper);
                b.ring(x, y, 1.239f, 1.284f, .099f, .015f, ink);
            }
    }

    // A folded oak vault runs from the transit side of the building
    // towards three offset, elliptical pendants over the fitting bench.
    void ceiling()
    {
        box(-5.51f, 5.51f, .05f, 11.91f, 5.812f, eave, 0x2b393a, Stone);
        for (int i = -21; i <= 21; i++)
        {
            auto rib = [&](int j, int k) {
                float y = .06f + j * .711f, x = i * .241f;
                float dip =
                    .79f + .405f * std::sin(y * .65f + x * .63f) + .29f * std::cos(y * .394f - x * .661f);
                return at(x + ((k & 1) ? .042f : -.042f), y, (k & 2) ? 5.873f : 5.683f - dip);
            };
            for (int j = 0; j < 16; j++)
            {
                unsigned dye = (i % 3) ? wood : 0xbe8659;
                b.face(rib(j, 0), rib(j, 2), rib(j + 1, 2), rib(j + 1, 0), dye, Timber);
                b.face(rib(j, 3), rib(j, 1), rib(j + 1, 1), rib(j + 1, 3), dye, Timber);
                if (i % 6 == 0)
                    lit(rib(j, 1), rib(j, 0), rib(j + 1, 0), rib(j + 1, 1));
                else
                    b.face(rib(j, 1), rib(j, 0), rib(j + 1, 0), rib(j + 1, 1), dye, Timber);
            }
        }
        for (int i = 0; i < 3; i++)
        {
            auto rim = [&](int j, float t, float dz) {
                float a = tau * (j % 96) / 96.f;
                float x = (2.426f - .53f * i + t) * std::cos(a), y = (1.998f - .429f * i + t) * std::sin(a);
                float z = 3.87f - i * .319f + x * .124f * (i - 1) + y * .149f * (1 - i % 2) - y * .077f + dz;
                return at(x, 8.016f + y, z);
            };
            for (int j = 0; j < 96; j++)
            {
                if (j % 32 == 0)
                {
                    auto p = rim(j, 0, .067f);
                    b.ring(p.x, -p.z, p.h, 5.821f, .007f, .007f, ink, Metal, 6);
                }
                for (float d : {-.069f, .069f})
                    b.face(rim(j, d, -.038f), rim(j + 1, d, -.038f), rim(j + 1, d, .081f), rim(j, d, .081f),
                           gold, Metal);
                b.face(rim(j, -.069f, .081f), rim(j, .069f, .081f), rim(j + 1, .069f, .081f),
                       rim(j + 1, -.069f, .081f), patina, Metal);
                lit(rim(j, .069f, -.038f), rim(j, -.069f, -.038f), rim(j + 1, -.069f, -.038f),
                    rim(j + 1, .069f, -.038f), i == 2 ? cool : glow);
            }
        }
    }

    void waiting()
    {
        box(-5.472f, 5.472f, end, 11.792f, -.532f, 5.883f, 0xbfb4a2, Stone);
        for (float s : {-1.f, 1.f})
        {
            float x = s * 5.236f;
            box(x - .136f, x + .136f, .098f, end, -.57f, 5.881f, 0xdcd8ca, Stone);
            // Fluted membrane behind the planters, then padded window seats.
            for (int i = 0; i < 21; i++)
            {
                float y = .295f + .251f * i;
                box(x - .199f, x + .199f, y, y + .126f, .331f, 5.217f, i % 4 ? wood : gold, Timber);
            }
            for (int i = 0; i < 5; i++)
            {
                float y = 5.592f + i * 1.109f;
                float f = 5.061f * s;
                box(f - .053f, f + .053f, y, y + 1.082f, .153f, 4.606f, i == 2 ? ink : patina, Glazing);
                f = s * 4.997f;
                lit(at(f, y, .38f), at(f, y + .034f, .38f), at(f, y + .034f, 4.57f), at(f, y, 4.57f), cool);
            }
            float seat = s * 4.683f;
            blockWalk(seat, 8.378f, .798f, 4.638f);
            b.slab(seat - .364f, seat + .364f, 6.101f, 10.665f, .013f, .386f, .126f, 0x4a372d, Timber);
            b.slab(seat - .39f, seat + .39f, 6.042f, 10.727f, .326f, .417f, .139f, gold);
            for (int i = 0; i < 6; i++)
            {
                float y = 6.117f + i * .761f, arm = seat + s * .251f;
                b.slab(seat - .381f, seat + .381f, y, y + .715f, .402f, .506f, .133f, i % 2 ? jade : patina,
                       Weave);
                b.slab(arm - .083f, arm + .083f, y, y + .715f, .477f, 1.19f, .081f, i % 2 ? jade : patina,
                       Weave);
            }
            for (int j = 0; j <= 3; j++)
            {
                float y = 6.089f + j * 1.521f;
                b.slab(seat - .318f, seat + .328f, y - .025f, y + .025f, .336f, .726f, .021f, ink);
                b.slab(seat - .365f, seat + .364f, y - .052f, y + .052f, .722f, .756f, .049f, wood, Timber);
            }
            float u = 4.929f * s;
            box(u - .079f, u + .079f, 7.28f, 9.463f, 1.392f, 3.618f, ink);
            float d = 4.838f * s;
            signs.print(world(at(d, 8.361f + s * 1.038f, 1.466f)), world(at(d, 8.361f - s * 1.038f, 1.466f)),
                        2.076f, StreetType::Stop, s < 0 ? 40 : 41, 255);
            float locker = s * 3.704f;
            blockWalk(locker, 11.069f, 2.562f, .642f);
            b.slab(locker - 1.25f, locker + 1.25f, 10.765f, 11.397f, .0f, 3.157f, .112f, ink);
            for (int j = -2; j <= 2; j++)
                for (int k = 0; k < 6; k++)
                {
                    float p = locker + j * .481f, q = .145f + k * .424f;
                    unsigned tint = (j + 2 * k) % 4 == 0 ? patina : linen;
                    box(p - .232f, p + .232f, 10.727f, 10.828f, q, q + .406f, tint, Enamel);
                    box(p + .105f, p + .207f, 10.696f, 10.752f, q + .162f, q + .301f, ink);
                    ribbon(p + .119f, p + .19f, 10.695f, q + .249f, .018f, tint == linen ? cool : glow);
                }
            panel(locker, 10.751f, 2.738f, 1.748f, .413f, s < 0 ? 31 : 32);
            float o = 2.398f * s;
            ribbon(o - .019f, o + .019f, 11.047f, .012f, 4.129f);
        }
        b.slab(-2.341f, 2.341f, 11.048f, 11.422f, -.269f, 4.718f, .178f, 0x235054, Enamel);
        blockWalk(0, 11.214f, 4.805f, .36f);
        for (int j = -14; j <= 14; j++)
            box(j * .154f - .021f, j * .154f + .021f, 11.015f, 11.136f, .093f, 4.583f, patina);
        for (int i = 0; i < 2; i++)
        {
            float z = 2.589f - 1.017f * i;
            b.slab(-2.16f, 2.16f, 10.962f, 11.083f, z - .058f, z + .567f, .059f, ink);
            panel(0, 10.955f, z, 4.161f, .5f, 25 + i);
        }
        b.slab(-2.049f, 2.049f, 10.91f, 11.082f, .625f, 1.26f, .074f, ink);
        panel(0, 10.898f, .684f, 3.954f, .492f, 27);
    }

    void bench()
    {
        float y = float(counter.y);
        blockWalk(0, y, 3.774f, 1.422f);
        b.slab(-1.688f, 1.688f, y - .601f, y + .601f, -.07f, .203f, .442f, ink);
        b.slab(-1.818f, 1.818f, y - .651f, y + .651f, .159f, .771f, .592f, patina, Enamel);
        for (int i = 0; i < 41; i++)
        {
            float x = (i - 20) * .056f;
            box(x - .012f, x + .012f, y - .684f, y - .64f, .189f, .771f, i % 5 ? wood : gold, Timber);
        }
        b.slab(-1.851f, 1.851f, y - .701f, y + .701f, .737f, .811f, .581f, gold);
        b.slab(-1.91f, 1.91f, y - .732f, y + .732f, .803f, .92f, .618f, milk, Stone);
        ribbon(-1.163f, 1.163f, y - .706f, .754f, .026f);
        panel(0, y - .695f, .277f, 1.62f, .402f, 33);
        // The inspection spindle. The wrist cartridge docks in the top bore.
        float cy = float(spindle.y);
        auto spool = [&](float z, float top, float r, float t, unsigned dye, Finish f = Metal) {
            b.ring(0, cy, z, top, r, t, dye, f, 72);
        };
        spool(.919f, .942f, .384f, .384f, ink);
        spool(.942f, .954f, .384f, .357f, gold);
        spool(.954f, .955f, .357f, .283f, patina);
        spool(.955f, .986f, .283f, .281f, ink);
        spool(.986f, .991f, .281f, .223f, milk, Enamel);
        spool(.991f, 1.029f, .223f, .168f, 0x414a48);
        spool(1.029f, 1.031f, .168f, .118f, gold);
        spool(1.031f, 1.128f, .118f, .096f, ink);
        spool(1.128f, 1.13f, .096f, 0, 0x799187);
        for (int i = 0; i < 64; i++)
        {
            auto mark = [&](float d, float w) {
                float a = tau * i / 64;
                return at(d * std::cos(a) - w * std::sin(a), cy + d * std::sin(a) + w * std::cos(a), .958f);
            };
            float r = i % 4 ? .315f : .296f;
            lit(mark(r, -.003f), mark(.349f, -.003f), mark(.349f, .003f), mark(r, .003f), i % 4 ? cool : glow);
        }
        for (int s : {-1, 1})
        {
            float x = 1.072f * s;
            b.slab(x - .229f, x + .229f, y - .019f, y + .181f, .917f, .948f, .065f, ink);
            b.slab(x - .035f, x + .035f, y + .014f, y + .103f, .931f, 1.347f, .029f, gold);
            b.slab(x - .51f, x + .51f, y - .089f, y + .014f, 1.047f, 1.589f, .042f, 0x17272c);
            panel(x, y - .093f, 1.076f, .963f, .479f, s < 0 ? 36 : 37);
            panel(x, y + .018f, 1.359f, -.766f, .191f, s < 0 ? 34 : 35);
            b.slab(x - .353f, x + .353f, y - .539f, y - .21f, .918f, .961f, .064f, ink);
            for (int j = 0; j < 5; j++)
            {
                float v = x + (j - 2) * .114f;
                b.slab(v - .053f, v + .053f, y - .495f, y - .251f, .957f, .971f, .047f, j % 2 ? patina : linen,
                       Enamel);
            }
        }
    }

    void assemble(Parcel& p)
    {
        // Split only the ground-level collision ring, after generating
        // the original facade, rooftop, and the neighbouring shop rows.
        std::vector<Point> jamb;
        for (auto v : std::array<Pos, 8>{{{throat, 0},
                                          {throat, .18},
                                          {width, .18},
                                          {width, end},
                                          {-width, end},
                                          {-width, .18},
                                          {-throat, .18},
                                          {-throat, 0}}})
        {
            auto q = world(at(float(v.x), float(v.y), 0));
            q.h = p.ring[2].h;
            jamb.push_back(q);
        }
        p.ring.insert(p.ring.begin() + 3, jamb.begin(), jamb.end());
        site.clinic = true;
        front();
        approach();
        gardens();
        ceiling();
        waiting();
        bench();
        auto& shell = site.meshes[Solid];
        uint32_t base = uint32_t(shell.vertices.size());
        shell.vertices.reserve(shell.vertices.size() + mesh.vertices.size());
        for (auto v : mesh.vertices)
        {
            v.p = world(v.p);
            shell.vertices.push_back(v);
        }
        shell.indices.reserve(shell.indices.size() + mesh.indices.size());
        for (auto i : mesh.indices)
            shell.indices.push_back(base + i);
    }
};
} // namespace Detail

inline void install(Tile& site, StreetType::Collection& signs)
{
    if (site.key != block || site.clinic)
        return;
    for (auto& p : site.buildings)
        if (p.id == parcel && p.ring.size() == 10)
        {
            Detail::Atelier(site, signs).assemble(p);
            return;
        }
}
} // namespace Metro::Haeon
