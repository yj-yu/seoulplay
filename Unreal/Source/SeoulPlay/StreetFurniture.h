#pragma once
#include "Metro.h"

// Finish codes occupy pairs of UV columns. Vertex colours remain usable
// without a material reimport. All dimensions are metres in the builder's
// local east, north, up frame.
namespace Metro::Furniture
{
enum Finish
{
    Timber = 90,
    Metal = 92,
    Glazing = 94,
    Stone = 96,
    Weave = 98,
    Enamel = 100,
    Paper = 102,
    Foliage = 104,
    Broth = 106,
    Noodles = 108,
    Garnish = 110
};

struct Builder
{
    Mesh& mesh;
    Point origin;

    Point at(float x, float north, float h) const { return {origin.x + x, origin.z - north, origin.h + h}; }

    void face(Point a, Point b, Point c, Point d, uint32_t dye, Finish finish) const
    {
        mesh.quad(a, b, c, d, dye, 1, 1, float(finish));
    }

    // A rounded footprint and a second, much smaller bevel at the lip.
    // The edge is actual geometry, so it reads in side light and in mirrors.
    void slab(float l, float r, float front, float back, float lo, float hi, float radius, uint32_t dye,
              Finish finish = Metal) const
    {
        constexpr int PerCorner = 4, Segments = 4 * PerCorner;
        radius = std::min({radius, (r - l) * .48f, (back - front) * .48f});
        float bevel = std::min({radius * .52f, (hi - lo) * .28f, .018f});
        auto loop = [&](float inset, float level) {
            std::array<Point, Segments> points;
            for (int i = 0; i < Segments; i++)
            {
                int k = i / PerCorner;
                float angle = (k + float(i % PerCorner) / (PerCorner - 1)) * 1.57079633f;
                float u = k == 0 || k == 3 ? r - radius : l + radius;
                float v = k < 2 ? back - radius : front + radius;
                points[i] =
                    at(u + (radius - inset) * std::cos(angle), v + (radius - inset) * std::sin(angle), level);
            }
            return points;
        };
        auto foot = loop(bevel, lo), lower = loop(0, lo + bevel), upper = loop(0, hi - bevel),
             lip = loop(bevel, hi);
        for (int i = 0; i < Segments; i++)
        {
            int j = (i + 1) % Segments;
            face(foot[i], foot[j], lower[j], lower[i], dye, finish);
            face(lower[i], lower[j], upper[j], upper[i], dye, finish);
            face(upper[i], upper[j], lip[j], lip[i], dye, finish);
        }
        cap(foot, dye, finish, true);
        cap(lip, dye, finish, false);
    }
    template <size_t N>
    void cap(const std::array<Point, N>& ring, uint32_t dye, Finish finish, bool reverse) const
    {
        auto first = uint32_t(mesh.vertices.size());
        for (auto p : ring)
            mesh.add(p, dye, float(finish) + .5f, .5f);
        for (uint32_t i = 2; i < N; i++)
            mesh.tri(first, first + i - uint32_t(!reverse), first + i - uint32_t(reverse));
    }

    // Turn a hollow strip about the vertical axis. Adjacent rings may use
    // different radii so a turned brass finial needs no overlapping caps.
    void ring(float x, float north, float z0, float z1, float r0, float r1, uint32_t color,
              Finish finish = Metal, int sides = 16) const
    {
        auto vertex = [&](int i, float r, float z) {
            float angle = (i % sides) * 6.28318531f / sides;
            return at(x + r * std::cos(angle), north + r * std::sin(angle), z);
        };
        for (int i = 0; i < sides; i++)
            face(vertex(i, r0, z0), vertex(i + 1, r0, z0), vertex(i + 1, r1, z1), vertex(i, r1, z1), color,
                 finish);
    }

    void pendant(float x, float v, float top) const
    {
        const uint32_t shade = 0xffdfa2, bronze = 0xbe8e51, dark = 0x203033;
        auto band = [&](float a, float b, float r0, float r1, uint32_t dye, Finish finish = Metal) {
            ring(x, v, top + a, top + b, r0, r1, dye, finish);
        };
        band(-.067f, .03f, .18f, .048f, dark);
        band(-.08f, -.061f, .182f, .184f, bronze);
        band(.03f, .09f, .047f, .026f, bronze);
        band(-.153f, -.08f, .191f, .163f, shade, Paper);
        band(-.34f, -.153f, .191f, .191f, shade, Paper);
        band(-.407f, -.34f, .158f, .191f, shade, Paper);
        band(-.423f, -.403f, .163f, .17f, bronze);
        band(-.454f, -.423f, .046f, .166f, dark);
        band(-.503f, -.453f, .013f, .044f, bronze);
        for (int j = 0; j < 8; j++)
        {
            float a = j * .78539816f;
            auto rib = [&](float r, float z, float angle) {
                return at(x + r * std::cos(angle), v + r * std::sin(angle), top + z);
            };
            face(rib(.194f, -.34f, a), rib(.194f, -.34f, a + .037f), rib(.194f, -.154f, a + .037f),
                 rib(.194f, -.154f, a), 0x674128, Metal);
        }
    }

    void bench(float center) const
    {
        const uint32_t base = 0x263236, bronze = 0xbd976a;
        for (int side : {-1, 1})
        {
            float post = center + side * .708f;
            slab(post - .049f, post + .049f, 3.34f, 3.81f, -.27f, .466f, .02f, base);
            slab(post - .077f, post + .077f, 3.32f, 3.84f, .14f, .181f, .029f, bronze);
        }
        slab(center - .963f, center + .963f, 3.27f, 3.907f, .393f, .483f, .086f, 0x865233, Timber);
        slab(center - .955f, center + .955f, 3.309f, 3.877f, .477f, .494f, .057f, bronze);
        slab(center - .948f, center + .948f, 3.785f, 3.912f, .411f, .992f, .059f, base);
        for (int i = 0; i < 3; i++)
        {
            float u = center + (i - 1) * .615f;
            uint32_t dye = i == 1 ? 0x4b9992 : 0x437977;
            slab(u - .296f, u + .296f, 3.273f, 3.797f, .484f, .564f, .083f, dye, Weave);
            slab(u - .296f, u + .296f, 3.719f, 3.809f, .56f, .96f, .044f, dye, Weave);
        }
        for (int s : {-1, 1})
        {
            float side = center + s * .942f;
            slab(side - .022f, side + .022f, 3.321f, 3.412f, .458f, .677f, .018f, base);
            slab(side - .036f, side + .036f, 3.311f, 3.792f, .677f, .724f, .031f, bronze);
        }
    }

    void basin(float x) const
    {
        slab(x - 1.264f, x + 1.264f, -1.049f, -.218f, -.52f, .196f, .115f, 0x2c3335, Stone);
        slab(x - 1.358f, x + 1.358f, -1.111f, -.203f, .171f, .212f, .124f, 0xbc925c);
        slab(x - 1.37f, x + 1.37f, -1.12f, -.19f, .21f, .444f, .126f, 0x43575a, Stone);
        slab(x - 1.39f, x + 1.39f, -1.154f, -.162f, .417f, .49f, .134f, 0xbcb7a2, Stone);
        slab(x - 1.287f, x + 1.287f, -1.048f, -.285f, .478f, .496f, .102f, 0x403627, Stone);
        // Bunch grasses under the sign. Three folded segments droop outward
        // from a common root, with a pale tip above the darker inner fibres.
        static constexpr uint32_t colors[] = {0x3b6d45, 0x879554, 0x276953, 0x76a660, 0x367868, 0x9c9e51};
        for (int plant = 0; plant < 49; plant++)
        {
            float a = x - 1.192f + 2.384f * ((plant * 19) % 49) / 48.f;
            float b = -.993f + .632f * ((plant * 41) % 73) / 72.f;
            float height = .225f + .253f * ((plant * 97) % 131) / 130.f;
            for (int leaf = 0; leaf < 10; leaf++)
            {
                float angle = plant * 1.73f + leaf * 2.39996f;
                float dx = std::cos(angle), dy = std::sin(angle);
                float length = height * (1.10f - .048f * leaf);
                float reach = .067f + .017f * leaf;
                float width = leaf % 3 == 0 ? .03f : .017f;
                uint32_t dye = colors[(plant + leaf / 4) % 6];
                auto strip = [&](float t, float s) {
                    float ext = t * reach, side = s * width * (1.03f - t * t);
                    return at(a + dx * ext + dy * side, b + dy * ext - dx * side,
                              .495f + length * (1.46f * t - .48f * t * t) - reach * t * t * t * .6f);
                };
                for (int j = 0; j < 3; j++)
                {
                    float t = j / 3.f, end = (j + 1) / 3.f;
                    auto k = mesh.add(strip(t, -1), dye, Foliage, t);
                    mesh.add(strip(t, 1), dye, Foliage + 1, t);
                    mesh.add(strip(end, 1), dye, Foliage + 1, end);
                    mesh.add(strip(end, -1), dye, Foliage, end);
                    mesh.tri(k, k + 1, k + 2);
                    mesh.tri(k, k + 2, k + 3);
                }
            }
        }
    }
};
} // namespace Metro::Furniture
