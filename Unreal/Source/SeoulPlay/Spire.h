#pragma once

#include "Metro.h"

// The streamed model and the distant silhouette have the same survey
// centre and height. Dimensions are metres. A ring starts on the east
// face and runs south. Its seam coincides with a vertical pressure cap.
namespace Metro::Architecture
{
// One face of the reveal. A constant chart index on metal keeps the
// physical profile separate from the four-storey repeats on the windows.
struct Envelope
{
    Mesh& frame;
    Mesh& glass;
    uint32_t site;
    float x, z;
    static constexpr float tau = 6.28318530718f;
    enum Surface
    {
        Aluminium = 120,
        Recess,
        Brass,
        Guide,
        Enamel,
        Beacon,
        Porcelain
    };
    void skin(Point a, Point b, Point c, Point d, uint32_t paint, Surface trim = Aluminium) const
    {
        frame.quad(a, b, c, d, site | paint, 0, 0, float(trim));
    }
    void window(Point a, Point b, Point c, Point d, float u0, float u1, float floor, float height,
                uint32_t color) const
    {
        auto i = glass.add(a, site | color, 32.f + u0 / 8.f, 32.f - floor * .25f);
        glass.add(b, site | color, 32.f + u1 / 8.f, 32.f - floor * .25f);
        glass.add(c, site | color, 32.f + u1 / 8.f, 32.f - (floor + height) * .25f);
        glass.add(d, site | color, 32.f + u0 / 8.f, 32.f - (floor + height) * .25f);
        glass.tri(i, i + 1, i + 2);
        glass.tri(i, i + 2, i + 3);
    }
    // Three sides of a folded section. No hidden back face against the glass.
    void fold(Point a, Point b, Point c, Point d, Point e, Point f, Point g, Point h, uint32_t face,
              Surface trim, uint32_t shadow = 0x596375) const
    {
        skin(a, b, f, e, shadow, Recess);
        skin(e, f, g, h, face, trim);
        skin(h, g, c, d, shadow, Recess);
    }
};

// The plaza is a continuous part of the walking surface. Four rounded
// lobby cores support the canopy, leaving a full cross aisle underneath.
// Give collision the same contour that the glazing follows, including
// the part of this footprint over the east and south cell borders.
struct Court : Envelope
{
    void quarter(Tile& tile, float cx, float cz) const
    {
        Parcel pier{};
        pier.kind = 1;
        constexpr float corner = 3.32f;
        constexpr float spread = 9.65f;
        constexpr int steps = 12;
        for (int side = 0; side < 4; ++side)
        {
            float turn = side * tau / 4;
            auto arc = [&](float a, float h, float out = 0.f) {
                float span = spread - corner;
                float angle = turn + a * tau / 4;
                float xe = side == 0 || side == 3 ? span : -span;
                float zs = side < 2 ? span : -span;
                return Point{cx + xe + (corner + out) * std::cos(angle),
                             cz + zs + (corner + out) * std::sin(angle), h};
            };
            auto bay = [&](Point a, Point b, float ux, float uz, float u, float count, bool straight) {
                auto at = [&](Point p, float h, float out = 0.f) {
                    return Point{p.x + ux * out, p.z + uz * out, h};
                };
                auto face = [&](float low, float high, float out, uint32_t tint, Surface material) {
                    skin(at(a, low, out), at(b, low, out), at(b, high, out), at(a, high, out), tint, material);
                };
                window(a, b, at(b, 22.54f), at(a, 22.54f), u, u + count, side * 12.f + 31.f, 1.5f, 0xdab890);
                face(22.54f, 26.6f, .0f, 0x253348, Recess);
                face(22.54f, 22.77f, .045f, 0xd2ad7d, Brass);
                face(22.57f, 22.64f, .054f, 0xffdfa8, Guide);
                for (int j = 0; j < 3; ++j)
                    face(23.04f + j * .23f, 23.16f + j * .23f, .054f, 0xbc996c, Brass);
                if (straight)
                    face(19.75f, 19.82f, .04f, 0x9ca4a2, Aluminium);
                int n = straight ? 24 : 1;
                for (int j = 0; j < n; ++j)
                {
                    auto p = [&](float d, float h, float out) {
                        float f = (j + d) / n;
                        return at({a.x + (b.x - a.x) * f, a.z + (b.z - a.z) * f, h}, h, out);
                    };
                    bool deep = !straight || j % 4 == 0;
                    float low = deep ? 14.f : 23.93f;
                    float outset = deep ? .137f : .115f;
                    fold(p(.0f, low, -.015f), p(.202f, low, -.015f), p(.202f, 26.61f, -.015f),
                         p(.0f, 26.61f, -.015f), p(.0f, low, outset), p(.202f, low, outset),
                         p(.202f, 26.61f, outset), p(.0f, 26.61f, outset), deep ? 0xe2c196 : 0xb69771, Brass,
                         0x5c4431);
                }
            };
            for (int i = 0; i < steps; ++i)
            {
                float a = float(i) / steps, b = float(i + 1) / steps;
                float m = turn + (a + b) * tau / 8;
                auto cornerPoint = arc(a, 14);
                pier.ring.push_back(cornerPoint);
                bay(cornerPoint, arc(b, 14), std::cos(m), std::sin(m), side * 9.f + a * 3.f, 3.f / steps,
                    false);
            }
            auto first = arc(1, 14);
            pier.ring.push_back(first);
            float nx = -std::sin(turn), nz = std::cos(turn);
            Point last{first.x - nz * 2.f * (spread - corner), first.z + nx * 2.f * (spread - corner), 14};
            bay(first, last, nx, nz, side * 9.f + 3.f, 6.f, true);
        }
        pier.x0 = cx - spread;
        pier.x1 = cx + spread;
        pier.z0 = cz - spread;
        pier.z1 = cz + spread;
        tile.buildings.push_back(std::move(pier));
    }
    // Individually cut strokes on the entrance fascia spell 잠실. Read
    // from outside, with no dependency on the installed font or locale.
    void sign(float nx, float nz) const
    {
        auto p = [&](float u, float h, float d) { return Point{x + nx * d + nz * u, z + nz * d - nx * u, h}; };
        skin(p(-5.3f, 24.22f, 37.2f), p(5.3f, 24.22f, 37.2f), p(5.3f, 26.49f, 37.2f), p(-5.3f, 26.49f, 37.2f),
             0x1a2a3b, Recess);
        auto stroke = [&](float a, float b, float c, float d) {
            float scale = .046f / std::hypot(d - b, c - a), dx = (d - b) * scale, dy = (a - c) * scale;
            auto point = [&](float u, float v, float depth) {
                return p((u - 1.32f) * 1.41f, 24.56f + v * 1.36f, depth);
            };
            auto run = [&](float q, float r, float side, float h) {
                return point(q + side * dx, r + side * dy, h);
            };
            fold(run(a, b, -1, 37.21f), run(c, d, -1, 37.21f), run(c, d, 1, 37.21f), run(a, b, 1, 37.21f),
                 run(a, b, -1, 37.31f), run(c, d, -1, 37.31f), run(c, d, 1, 37.31f), run(a, b, 1, 37.31f),
                 0xffdfad, Guide, 0xac8e68);
        };
        stroke(.02f, 1.13f, .72f, 1.13f);
        stroke(.44f, 1.11f, .07f, .54f);
        stroke(.29f, .88f, .70f, .55f);
        stroke(.90f, .47f, .90f, 1.24f);
        stroke(.91f, .86f, 1.15f, .86f);
        stroke(.17f, .36f, .94f, .36f);
        stroke(.22f, .36f, .22f, .0f);
        stroke(.90f, .36f, .90f, .0f);
        stroke(.17f, .0f, .94f, .0f);
        stroke(1.97f, 1.19f, 1.59f, .63f);
        stroke(1.87f, .98f, 2.26f, .64f);
        stroke(2.48f, .54f, 2.48f, 1.24f);
        stroke(1.76f, .432f, 2.52f, .432f);
        stroke(2.48f, .432f, 2.48f, .218f);
        stroke(1.76f, .218f, 2.52f, .218f);
        stroke(1.80f, .218f, 1.80f, .0f);
        stroke(1.76f, .0f, 2.55f, .0f);
    }
    // Three suspended folded bands over the central crossing. End the
    // suspensions at the underside of the deck, well above any foot route.
    void pendant(Tile& tile) const
    {
        for (int band = 0; band < 3; ++band)
        {
            auto curve = [&](int i, float w, float h) {
                float t = i * tau / 144, phase = t + band * tau / 3;
                float d = 3.08f + band * 1.41f + .29f * std::sin(phase * 3.f) + w;
                return Point{x + d * std::cos(t), z + d * std::sin(t),
                             23.14f + band * .64f + .45f * std::sin(t * 2 + phase) + h};
            };
            for (int i = 0; i < 144; ++i)
            {
                auto a = curve(i, -.14f, .0f), b = curve(i + 1, -.14f, .0f);
                auto c = curve(i + 1, .14f, .0f), d = curve(i, .14f, .0f);
                skin(a, b, c, d, 0xffd691, Guide);
                for (float s : {-.14f, .14f})
                {
                    skin(curve(i, s, 0), curve(i + 1, s, 0), curve(i + 1, s, .065f), curve(i, s, .065f),
                         0xfff2b9, Guide);
                    skin(curve(i, s, .065f), curve(i + 1, s, .065f), curve(i + 1, s, .26f), curve(i, s, .26f),
                         0xba955e, Brass);
                }
                if (i % 9)
                    continue;
                Point e = curve(i, .0f, .16f);
                skin({e.x - .015f, e.z, e.h}, {e.x + .015f, e.z, e.h}, {e.x + .015f, e.z, 26.6f},
                     {e.x - .015f, e.z, 26.6f}, 0x937955, Brass);
                if (!band && i % 36 == 0)
                    tile.bulbs.push_back(e);
            }
        }
    }
    void build(Tile& tile) const
    {
        for (float a : {-1.f, 1.f})
            for (float b : {-1.f, 1.f})
                quarter(tile, x + a * 16.8f, z + b * 16.8f);
        auto p = [&](float e, float s, float h) { return Point{x + e, z + s, h}; };
        skin(p(-37, -37, 27), p(37, -37, 27), p(37, 37, 27), p(-37, 37, 27), 0x45404a, Recess);
        skin(p(-37, -37, 26.52f), p(37, -37, 26.52f), p(37, 37, 26.52f), p(-37, 37, 26.52f), 0x433a34, Recess);
        for (int edge = 0; edge < 4; ++edge)
        {
            float nx = edge == 0 ? 1.f : edge == 2 ? -1.f : .0f, nz = edge == 1 ? 1.f : edge == 3 ? -1.f : .0f;
            auto face = [&](float a, float d, float h) { return p(nx * d + nz * a, nz * d - nx * a, h); };
            auto strip = [&](float a, float b, float low, float high, float depth, uint32_t color,
                             Surface trim) {
                skin(face(a, depth, low), face(b, depth, low), face(b, depth, high), face(a, depth, high),
                     color, trim);
            };
            strip(-37, 37, 24.18f, 27, 37, 0x31323b, Recess);
            strip(-37, 37, 26.71f, 27.02f, 37.04f, 0xf2dfc2, Aluminium);
            strip(-37, 37, 24.32f, 24.42f, 37.06f, 0xffdba5, Guide);
            for (int i = -73; i <= 73; ++i)
            {
                float d = i * .5f;
                strip(d - .061f, d + .061f, 24.55f, 26.59f, 37.091f, 0xcbac84, Brass);
                if (std::abs(d) < 5.1f)
                    continue;
                if (i % 8 == 0)
                    strip(d - .055f, d + .055f, 24.62f, 26.24f, 37.13f, 0xffe7b7, Guide);
            }
            for (float s : {-1.f, 1.f})
                skin(face(s * 5.3f, 37.2f, 24.22f), face(s * 5.3f, 37.2f, 26.49f), face(s * 5.3f, 37, 26.49f),
                     face(s * 5.3f, 37, 24.22f), 0xe2c69f, Brass);
            skin(face(-37, 37, 24.18f), face(37, 37, 24.18f), face(37, 36.6f, 24.18f), face(-37, 36.6f, 24.18f),
                 0xe7d7c0, Porcelain);
            strip(-36.6f, 36.6f, 24.18f, 26.53f, 36.6f, 0xa68762, Brass);
            sign(nx, nz);
            for (float u : {-4.96f, 4.96f})
            {
                skin(face(u - .063f, 6.4f, 26.07f), face(u + .063f, 6.4f, 26.07f),
                     face(u + .063f, 36.62f, 26.07f), face(u - .063f, 36.62f, 26.07f), 0xffcf83, Guide);
                for (float d : {12.f, 22.f, 32.f})
                    tile.bulbs.push_back(face(u, d, 26.07f));
            }
        }
        // Sawn oak ribs. The short return provides a real shadow on the ceiling.
        for (int j = -45; j <= 45; ++j)
        {
            float v = j * .8f;
            skin(p(-36.6f, v, 26.14f), p(36.6f, v, 26.14f), p(36.6f, v + .18f, 26.14f),
                 p(-36.6f, v + .18f, 26.14f), 0xb4926d, Porcelain);
            for (float d : {v, v + .18f})
                skin(p(-36.6f, d, 26.14f), p(36.6f, d, 26.14f), p(36.6f, d, 26.56f), p(-36.6f, d, 26.56f),
                     0x74513a, Porcelain);
        }
        pendant(tile);
    }
};

struct Spire : Envelope
{
    static constexpr Key cell{21, 11};
    static constexpr int bays = 96, levels = 130;
    static constexpr float top = 496.f;
    // The lower six levels share a public lobby. The observation gallery
    // aligns with the light band of the distant model at 472–496 m.
    static constexpr float height(int i)
    {
        return i < 6 ? 27.f + (22.f / 6) * i : 49.f + (447.f / 124) * (i - 6);
    }
    struct Rim
    {
        float radius, power, height;
    };
    static Rim profile(float h)
    {
        float t = std::clamp((h - 49.f) / 447.f, 0.f, 1.f);
        return {32.8f - t * (17.42f + .73f * t) + std::max(0.f, 49.f - h) * .096f,
                2.08f + 1.56f * (1 - t) * (1 - t), h};
    }
    // The bottom is a rounded square. Above the refuge floors the curved
    // curtain wall becomes nearly circular. All trim follows the same profile.
    Point shell(const Rim& r, float bay, float out = 0.f) const
    {
        float angle = bay * tau / bays;
        float c = std::cos(angle), s = std::sin(angle);
        float d = std::pow(std::pow(std::abs(c), r.power) + std::pow(std::abs(s), r.power), -1.f / r.power);
        return {x + (r.radius * d + out) * c, z + (r.radius * d + out) * s, r.height};
    }
    using Ring = std::array<Point, bays>;
    Ring floorRing(float h, float out) const
    {
        Ring r;
        auto shape = profile(h);
        for (int i = 0; i < bays; ++i)
            r[i] = shell(shape, float(i), out);
        return r;
    }
    void belt(const Ring& lower, const Ring& upper, uint32_t color, Surface finish) const
    {
        for (int i = 0; i < bays; ++i)
        {
            int j = (i + 1) % bays;
            skin(lower[i], lower[j], upper[j], upper[i], color, finish);
        }
    }
    void floors() const
    {
        auto ring = floorRing(height(0), 0);
        for (int f = 0; f < levels; ++f)
        {
            float high = height(f + 1);
            bool refuge = f == 5 || f == 44 || f == 83 || f == 121 || f == 129;
            float rise = refuge ? 1.03f : .147f;
            float reveal = refuge ? .42f : .125f;
            auto next = floorRing(high, 0);
            auto rebate = floorRing(high - rise, 0);
            for (int i = 0; i < bays; ++i)
            {
                int j = (i + 1) % bays;
                auto tint = f >= 123 ? 0xd5def0u : f < 6 ? 0xb5d2dbu : 0x9cb8cdu;
                window(ring[i], ring[j], rebate[j], rebate[i], float(i), float(i + 1), float(f), 1, tint);
            }
            auto soffit = floorRing(high - rise, reveal);
            auto lip = floorRing(high, reveal);
            belt(rebate, soffit, 0x253341, Recess);
            belt(soffit, lip, refuge ? 0x445261 : 0x546678, Recess);
            belt(lip, next, 0xabbcc9, Aluminium);
            if (refuge)
            {
                for (int i = 0; i < 4; ++i)
                {
                    float h = high - .92f + .22f * i;
                    bool line = i == 2 && (f == 121 || f == 129 || f == 5);
                    belt(floorRing(h, reveal + .04f), floorRing(h + .082f, reveal + .076f),
                         line ? 0xfbe2ab : 0xb1bac7, line ? Guide : Aluminium);
                }
            }
            ring = next;
        }
        // A cap wraps each second bay. Broader jambs flank the two
        // longitudinal slots; subdivide at each change in curvature.
        for (int i = 0; i < bays; i += 2)
        {
            bool edge = i % 24 == 0;
            for (int f = 0; f < levels; f += f == 0 ? 6 : 8)
            {
                auto a = profile(height(f)), b = profile(height(std::min(f + (f == 0 ? 6 : 8), levels)));
                float width = edge ? .63f : .082f;
                float l = width * bays / (a.radius * tau), u = width * bays / (b.radius * tau);
                float stand = edge ? .58f : .31f;
                fold(shell(a, i - l, -.066f), shell(a, i + l, -.066f), shell(b, i + u, -.066f),
                     shell(b, i - u, -.066f), shell(a, i - l * .72f, stand), shell(a, i + l * .72f, stand),
                     shell(b, i + u * .72f, stand), shell(b, i - u * .72f, stand), edge ? 0x3e515f : 0xbcc9ce,
                     edge ? Recess : Aluminium);
                if (!edge)
                    continue;
                for (float side : {-1.f, 1.f})
                    skin(shell(a, i + (side - .105f) * l * .59f, stand + .054f),
                         shell(a, i + (side + .105f) * l * .59f, stand + .054f),
                         shell(b, i + (side + .105f) * u * .59f, stand + .054f),
                         shell(b, i + (side - .105f) * u * .59f, stand + .054f), 0xdbe4ec, Guide);
            }
        }
    }
    // Two folded sails part above the gallery. A real opening through
    // the crown leaves the sky visible between the two return faces.
    Point sail(int side, float lane, float t, float out = 0.f) const
    {
        float cut = .025f + .231f * t;
        float angle = (lane / 48.f - .5f) * (tau * .5f - 2.f * cut) + tau * .5f * side;
        float c = std::cos(angle), s = std::sin(angle);
        float radius = 14.67f - 9.85f * t + .47f * std::sin(t * 3.14159265f) + out;
        float peak = top + t * (82.6f - 6.9f * s * s);
        return {x + radius * c, z + radius * s, peak};
    }
    void crown() const
    {
        auto rim = floorRing(top, .03f);
        Point hub{x, z, top};
        for (int i = 0; i < bays; ++i)
        {
            auto a = frame.add(hub, site | 0x334351, Recess, 0);
            frame.add(rim[i], site | 0x334351, Recess, 0);
            frame.add(rim[(i + 1) % bays], site | 0x334351, Recess, 0);
            frame.tri(a, a + 1, a + 2);
        }
        constexpr int rows = 18;
        for (int side = 0; side < 2; ++side)
        {
            for (int j = 0; j < rows; ++j)
            {
                float t0 = float(j) / rows, t1 = float(j + 1) / rows;
                for (int i = 0; i < 48; ++i)
                {
                    auto a = sail(side, i, t0), b = sail(side, i + 1, t0);
                    auto d = sail(side, i, t1), c = sail(side, i + 1, t1);
                    window(a, b, c, d, float(i), float(i + 1), float(j), 1, 0x66849a);
                    // Backing visible through the slot and the open top.
                    skin(sail(side, i, t0, -.67f), sail(side, i, t1, -.67f), sail(side, i + 1, t1, -.67f),
                         sail(side, i + 1, t0, -.67f), 0x304053, Recess);
                    skin(sail(side, i, t1 - .002f, .029f), sail(side, i + 1, t1 - .002f, .029f),
                         sail(side, i + 1, t1, .044f), sail(side, i, t1, .044f),
                         j % 6 == 5 ? 0xd8c292 : 0x5a707d, j % 6 == 5 ? Brass : Recess);
                    if (j == rows - 1)
                        skin(d, c, sail(side, i + 1, t1, -.67f), sail(side, i, t1, -.67f), 0xdbceb3, Brass);
                }
                for (float i : {0.f, 48.f})
                    skin(sail(side, i, t0, -.67f), sail(side, i, t0, .16f), sail(side, i, t1, .16f),
                         sail(side, i, t1, -.67f), 0xe2d9ce, Guide);
                for (int i = 0; i <= 48; i += 2)
                {
                    float v = i;
                    auto left = v - .138f, right = v + .138f;
                    fold(sail(side, left, t0, -.095f), sail(side, right, t0, -.095f),
                         sail(side, right, t1, -.095f), sail(side, left, t1, -.095f),
                         sail(side, left, t0, .28f), sail(side, right, t0, .28f), sail(side, right, t1, .28f),
                         sail(side, left, t1, .28f), 0xc4d1da, i % 12 == 0 ? Guide : Aluminium);
                }
            }
            // Clocks of the two navigation lights agree with the lower-LOD mesh.
            for (int i = 0; i < 12; ++i)
            {
                auto cap = [&](int j, float h) {
                    float a = tau * j / 12;
                    return Point{x + (side ? -4.55f : 4.55f) + .23f * std::cos(a), z + .23f * std::sin(a), h};
                };
                skin(cap(i, 578.45f), cap(i + 1, 578.45f), cap(i + 1, 580.f), cap(i, 580.f), 0xff453a, Beacon);
            }
        }
    }
    void build(Tile& tile) const
    {
        Court{{frame, glass, site, x, z}}.build(tile);
        floors();
        crown();
    }
};

// Preserve the surveyed streets and parcel loops. Only the four court
// supports need new collision. Validate the pack before emitting the shell.
inline bool install(Tile& tile, const uint8_t* data, size_t n)
{
    if (tile.key != Spire::cell)
        return tile.landmark(data, n);
    if (!Landmarks::decode({data, n}, tile.key, [](Layer, const Vertex&) {}))
        return false;
    Spire spire{{tile.meshes[Solid], tile.meshes[Office], Landmarks::facadeLight(tile.key),
                 10985.55f - tile.east, 5991.30f - tile.south}};
    spire.build(tile);
    return true;
}
} // namespace Metro::Architecture
