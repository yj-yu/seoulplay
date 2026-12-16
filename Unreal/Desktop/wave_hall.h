#pragma once
#include "gl.h"

// The old footprint has 21 sides. The public screen follows the rounded
// south-west corner as one continuous strip, independent of those UV seams.
namespace WaveHall
{
constexpr Key tile{8, 15};
constexpr int parcel = 97;
constexpr int sections = 96;
constexpr float base = 40.44f, height = 16.51f;
constexpr V centre{4411., 7538., base + .5 * height};
struct Edge
{
    V p, n;
};
inline Edge section(int i)
{
    // Local metres from the doorway at Gangnam exit 11.
    constexpr V a{-10.798, -36.25, 0}, b{-10.444, -25.19, 0}, c{2.71, -22.24, 0}, d{14.01, -18.731, 0};
    double t = double(i) / sections, s = 1. - t;
    V p = a * (s * s * s) + b * (3. * s * s * t) + c * (3. * s * t * t) + d * (t * t * t);
    V tangent = (b - a) * (s * s) + (c - b) * (2. * s * t) + (d - c) * (t * t);
    return {p + V{4412., 7563., base}, Up.cross(tangent).norm()};
}

inline Point pin(const Edge& frame, double y, double outset, double x0 = 0, double z0 = 0)
{
    V p = frame.p + frame.n * outset;
    return {float(p.x - x0), float(p.y - z0), float(p.z + y)};
}

inline Mesh glass()
{
    Mesh panel;
    std::array<double, sections + 1> distance{};
    for (int i = 1; i <= sections; ++i)
    {
        V gap = section(i).p - section(i - 1).p;
        distance[i] = distance[i - 1] + std::sqrt(gap.dot(gap));
    }
    for (int i = 0; i <= sections; ++i)
    {
        Edge hit = section(i);
        float u = float(distance[i] / distance[sections]);
        auto k = panel.add(pin(hit, 0, 0), 0xffffff, u, 0);
        panel.add(pin(hit, height, 0), 0xffffff, u, 1);
        if (i)
        {
            panel.tri(k - 2, k, k + 1);
            panel.tri(k - 2, k + 1, k - 1);
        }
    }
    return panel;
}

inline void bezel(Tile& block)
{
    if (block.key != tile)
        return;
    auto& m = block.meshes[Solid];
    for (int i = 0; i < sections; i++)
    {
        Edge left = section(i), right = section(i + 1);
        auto p = [&](Edge edge, double y, double depth) {
            return pin(edge, y, depth, block.east, block.south);
        };
        auto rail = [&](double y0, double y1, double d0, double d1, uint32_t color, bool lamp = false) {
            m.quad(p(left, y0, d0), p(right, y0, d0), p(right, y1, d1), p(left, y1, d1), color, 1, 1,
                   lamp ? -8.f : 0.f);
        };
        // An inset weather seal, anodized ribs and a recessed liner.
        // Back pan is deep enough to avoid z fighting at road distance.
        rail(-.62, height + .62, -.684, -.684, 0x122631);
        for (int s : {-1, 1})
        {
            double end = s < 0 ? 0. : height;
            auto band = [&](double lo, double hi, double a, double b, uint32_t color, bool lamp = false) {
                rail(end + lo * s, end + hi * s, a, b, color, lamp);
            };
            band(.0, .095, 0, .136, 0x0b141a);
            band(.095, .122, .136, .228, 0x6e907f);
            band(.122, .41, .228, .228, 0x203444);
            band(.41, .452, .228, .12, 0x678596);
            band(.452, .538, .12, .12, i % 12 ? 0x8ab8bb : 0x172532, true);
            band(.538, .624, .12, .16, 0xb0966f);
            band(.624, .645, .16, -.692, 0x48535a);
            band(.645, .712, -.692, -2.98, 0x243137);
            if (i % 4 == 0)
                m.quad(p(left, end + .636 * s, -.714), p(left, end + .636 * s, -3.88),
                       p(left, end + 2.48 * s, -3.88), p(left, end + .771 * s, -.714), 0x53616a);
        }
        if (i == 0 || i == sections - 1)
        {
            auto edge = i == 0 ? left : right;
            m.quad(p(edge, -.624, -4.1), p(edge, -.624, .116), p(edge, height + .624, .116),
                   p(edge, height + .624, -4.1), 0x172534);
            for (int j = 0; j < 14; j++)
            {
                double y = -.3 + j * 1.236;
                m.quad(p(edge, y, .14), p(edge, y, .36), p(edge, y + .962, .36), p(edge, y + .962, .14),
                       0x99aeb2);
            }
        }
        // Ventilation grille above the lobby, curved to the same radius.
        rail(-1.65, -.62, -.77, -.74, 0x121d28);
        for (int j = 0; j < 5; j++)
            rail(-1.6 + .175 * j, -1.501 + .175 * j, -.69, -.484, 0x546368);
        if (i % 4 == 1)
            rail(-.34, -.18, .234, .234, 0x624d3e);
    }
}
} // namespace WaveHall
