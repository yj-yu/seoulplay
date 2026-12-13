#pragma once
// Portable SeoulPlay terrain, street and building kernel. Metres east, south, up.
// The Unreal adapter transforms each tile into north/east/up centimetres.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <map>
#include <memory>
#include <string>
#include "StreetSim.h"

namespace Metro
{
using AfterRain::Pos;
constexpr int Size = 500;
constexpr double Kx = 88237.38064104556, Kz = 110950;
inline Pos position(double lat, double lon)
{
    return {(lon - 126.978) * Kx, (lat - 37.5665) * Kz};
}
inline double latitude(Pos p)
{
    return 37.5665 + p.y / Kz;
}
inline double longitude(Pos p)
{
    return 126.978 + p.x / Kx;
}
struct Site
{
    const char* name;
    double lat, lon;
};
constexpr Site sites[] = {
    {"Gwanghwamun", 37.57235, 126.97693},   {"Euljiro 3-ga", 37.56626, 126.99225},
    {"Hannam Bridge", 37.52674, 127.01328}, {"Gangnam", 37.49796, 127.02760},
    {"Yeouido", 37.52155, 126.92408},       {"Hongdae", 37.55722, 126.92416},
    {"Jamsil", 37.51330, 127.10036},        {"Seongsu", 37.54454, 127.05609},
    {"Dongdaemun", 37.57127, 127.00915},
#include "Districts.inl"
};
constexpr int DistrictStart = 9, SiteCount = sizeof(sites) / sizeof(sites[0]);
static_assert(SiteCount - DistrictStart == 25);
using Key = std::pair<int, int>;
inline Key tileOf(Pos p)
{
    return {int(std::floor(p.x / Size)), int(std::floor(-p.y / Size))};
}
inline int group(int n)
{
    return int(std::floor(n / 8.0));
}
inline int index(Key k)
{
    return k.first - 8 * group(k.first) + 8 * (k.second - 8 * group(k.second));
}
inline std::string filename(Key k)
{
    return "m_" + std::to_string(group(k.first)) + "_" + std::to_string(group(k.second)) + ".bin";
}
struct Point
{
    float x, z, h;
};
struct Vertex
{
    Point p;
    float u, v;
    uint32_t rgb;
};
enum Layer
{
    Ground,
    Wall,
    Office,
    Solid,
    Asphalt,
    Water,
    Count
};
struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    uint32_t add(Point p, uint32_t color, float u = 0, float v = 0)
    {
        vertices.push_back({p, u, v, color});
        return uint32_t(vertices.size() - 1);
    }
    void tri(uint32_t a, uint32_t b, uint32_t c)
    {
        indices.insert(indices.end(), {a, b, c});
    }
    void quad(Point a, Point b, Point c, Point d, uint32_t color, float u = 1, float v = 1)
    {
        auto k = add(a, color, 0, v);
        add(b, color, u, v);
        add(c, color, u, 0);
        add(d, color, 0, 0);
        tri(k, k + 1, k + 2);
        tri(k, k + 2, k + 3);
    }
};
struct Reader
{
    const uint8_t* b;
    size_t n, i = 0;
    bool ok = true;
    uint32_t byte()
    {
        if (i >= n)
        {
            ok = false;
            return 0;
        }
        return b[i++];
    }
    uint32_t word()
    {
        auto lo = byte();
        return lo + 256 * byte();
    }
    uint32_t dword()
    {
        auto lo = word();
        return lo + 65536 * word();
    }
    int signedWord()
    {
        return int(int16_t(word()));
    }
    float dm()
    {
        return signedWord() * .1f;
    }
};
struct Parcel
{
    int id;
    float x0 = 1e6f, z0 = 1e6f, x1 = -1e6f, z1 = -1e6f;
    uint32_t kind, flags;
    float h, base;
    std::vector<Point> ring;
};
struct Segment
{
    Point a, b;
    float half;
    int kind, flags;
};
inline float dist2(float x, float z, Point a, Point b, float& t)
{
    const float dx = b.x - a.x, dz = b.z - a.z;
    t = std::clamp(((x - a.x) * dx + (z - a.z) * dz) / std::max(.00001f, dx * dx + dz * dz), 0.f, 1.f);
    const float ax = a.x + dx * t - x, az = a.z + dz * t - z;
    return ax * ax + az * az;
}
struct Tile
{
    Key key;
    float east = 0, south = 0;
    std::array<float, 2601> height{};
    std::array<uint8_t, 2601> cover{};
    std::array<Mesh, Count> meshes;
    std::vector<Parcel> buildings;
    std::vector<Segment> roads;
    float sample(float x, float z) const
    {
        float u = std::clamp(x * .1f, 0.f, 50.f), v = std::clamp(z * .1f, 0.f, 50.f);
        int i = std::min(49, int(u)), j = std::min(49, int(v)), k = j * 51 + i;
        u -= i;
        v -= j;
        return u + v <= 1 ? height[k] * (1 - u - v) + height[k + 1] * u + height[k + 51] * v
                          : height[k + 52] * (u + v - 1) + height[k + 51] * (1 - u) + height[k + 1] * (1 - v);
    }
    bool wet(float x, float z) const
    {
        return cover[std::clamp(int(x * .1f + .5f), 0, 50) + 51 * std::clamp(int(z * .1f + .5f), 0, 50)] == 3;
    }
    void landscape()
    {
        const uint32_t colors[] = {0xada9a0, 0x466643, 0x7e9d56, 0x2b798d, 0xad8265, 0x788e5a,
                                   0x989587, 0x769558, 0xbfb595, 0x837465, 0x859164, 0x948c53,
                                   0x9f937b, 0x995b49, 0x606465, 0x526e3e};
        auto& m = meshes[Ground];
        for (int k = 0; k < 2601; k++)
        {
            float x = float(k % 51) * 10, z = float(k / 51) * 10;
            m.add({x, z, height[k]}, colors[cover[k] < 16 ? cover[k] : 14], x / 25, z / 25);
        }
        for (int j = 0; j < 50; j++)
            for (int i = 0; i < 50; i++)
            {
                int k = j * 51 + i;
                if (cover[k] == 3 && cover[k + 1] == 3 && cover[k + 51] == 3 && cover[k + 52] == 3)
                {
                    auto& w = meshes[Water];
                    w.quad(m.vertices[k].p, m.vertices[k + 1].p, m.vertices[k + 52].p, m.vertices[k + 51].p,
                           0x287990);
                }
                else
                {
                    m.tri(k, k + 1, k + 51);
                    m.tri(k + 1, k + 52, k + 51);
                }
            }
    }
    bool building(Reader& r)
    {
        Parcel b{};
        b.id = int(r.word());
        b.h = r.word() * .1f;
        b.base = r.dm();
        b.kind = r.byte();
        b.flags = r.byte();
        const unsigned n = r.word(), nt = r.word();
        if (n < 3 || n > 4096 || nt < 3 || nt % 3 || nt > n * 3 || !r.ok)
            return false;
        b.ring.reserve(n);
        const bool glazed = (b.flags & 2) || (b.kind & 127) == 3 || b.h > 60;
        auto& roof = meshes[Solid];
        auto& wall = meshes[glazed ? Office : Wall];
        const uint32_t roofId = uint32_t(roof.vertices.size());
        const uint32_t roofs[] = {0xacaea8, 0x68937e, 0x87a598, 0x959697, 0xa1998e, 0x666a68,
                                  0xa26452, 0x806150, 0x484852, 0x849397, 0x484e56, 0x3c648d,
                                  0x6e8963, 0x766e61, 0xcdcdca, 0x523f39};
        const uint32_t tints[] = {0xe9e4d8, 0xece8e0, 0xcca892, 0xdbecf5,
                                  0xdfc9b5, 0xd6b695, 0xb7bdbe, 0xefe5d6};
        const auto tint = tints[b.kind & 7];
        for (unsigned j = 0; j < n; j++)
        {
            Point p{r.dm(), r.dm(), b.h + b.base};
            b.x0 = std::min(p.x, b.x0);
            b.x1 = std::max(p.x, b.x1);
            b.z0 = std::min(p.z, b.z0);
            b.z1 = std::max(p.z, b.z1);
            b.ring.push_back(p);
            roof.add(p, roofs[(b.flags >> 2) & 15], p.x / 5, p.z / 5);
        }
        for (unsigned j = 0; j < nt; j++)
        {
            auto u = n > 256 ? r.word() : r.byte();
            if (u >= n)
                return false;
            roof.indices.push_back(roofId + u);
        }
        const size_t roofEnd = roof.indices.size();
        const float bottom =
            std::min({b.base, sample(b.x0, b.z0), sample(b.x1, b.z1), sample(b.x0, b.z1), sample(b.x1, b.z0)}) -
            1.8f;
        for (unsigned j = 0; j < n; j++)
        {
            Point a = b.ring[j], c = b.ring[(j + 1) % n];
            float len = std::hypot(c.x - a.x, c.z - a.z);
            if (len < .05f)
                continue;
            wall.quad({a.x, a.z, bottom}, {c.x, c.z, bottom}, c, a, tint,
                      std::max(.25f, std::round(len / 2.75f) * .25f), (a.h - bottom) / 13.2f);
            if (b.h > 9 && len > 2)
                roof.quad(a, c, {c.x, c.z, c.h + .49f}, {a.x, a.z, a.h + .49f}, 0x969793);
        }
        // Place a mechanical penthouse inside the widest roof triangle.
        if (b.h >= 13 && b.x1 - b.x0 > 10 && b.z1 - b.z0 > 10)
        {
            float best = 0;
            Point mid{};
            for (size_t i = roofEnd - nt; i < roofEnd; i += 3)
            {
                auto a = roof.vertices[roof.indices[i]].p, c = roof.vertices[roof.indices[i + 1]].p,
                     d = roof.vertices[roof.indices[i + 2]].p;
                auto len = [](Point j, Point k) { return std::hypot(j.x - k.x, j.z - k.z); };
                float u = len(c, d), v = len(d, a), w = len(a, c), sum = u + v + w;
                if (sum < .1f)
                    continue;
                float radius = std::abs((c.x - a.x) * (d.z - a.z) - (c.z - a.z) * (d.x - a.x)) / sum;
                if (radius > best)
                {
                    best = radius;
                    mid = {(a.x * u + c.x * v + d.x * w) / sum, (a.z * u + c.z * v + d.z * w) / sum, a.h};
                }
            }
            if (best > 1.7f)
            {
                float x = mid.x, z = mid.z, w = std::min(6.f, best * .7f), h = mid.h + std::min(4.5f, w * .92f);
                Point top[] = {{x - w, z - w * .7f, h},
                               {x + w, z - w * .7f, h},
                               {x + w, z + w * .7f, h},
                               {x - w, z + w * .7f, h}};
                roof.quad(top[0], top[1], top[2], top[3], 0xd0cdc4);
                for (int k = 0; k < 4; k++)
                {
                    Point a = top[k], d = top[(k + 1) % 4];
                    roof.quad({a.x, a.z, mid.h}, {d.x, d.z, mid.h}, d, a, 0x919696);
                }
            }
        }
        buildings.push_back(std::move(b));
        return r.ok;
    }
    void street(Point a, Point b, int kind, int flags, float half, float run)
    {
        const float dx = b.x - a.x, dz = b.z - a.z, d = std::hypot(dx, dz);
        if (d < .05f)
            return;
        const bool deck = kind >= 16, drive = kind < 5 || kind == 16 || kind == 18;
        const float shift = deck ? .25f : .14f - kind * .008f;
        a.h += shift;
        b.h += shift;
        if (drive)
            roads.push_back({a, b, half, kind, flags});
        auto pos = [&](Point p, float side, float rise = 0.f, float along = 0.f) {
            return Point{p.x + (dx * along - dz * side) / d, p.z + (dz * along + dx * side) / d, p.h + rise};
        };
        const float extend = std::min(half * .13f, .45f);
        Point l = pos(a, -half, 0, -extend), r = pos(a, half, 0, -extend), L = pos(b, -half, 0, extend),
              R = pos(b, half, 0, extend);
        auto& asphalt = meshes[Asphalt];
        auto& solid = meshes[Solid];
        asphalt.quad(l, L, R, r, drive ? 0x545963 : 0xaaa190, d / 6, half / 3);
        if (drive && half > 3)
        {
            auto stripe = [&](float side, uint32_t tint) {
                solid.quad(pos(a, side - .065f, .028f), pos(b, side - .065f, .028f),
                           pos(b, side + .065f, .028f), pos(a, side + .065f, .028f), tint);
            };
            if (deck || !(flags & 2))
                stripe(0, 0xefbd57);
            const int lanes = int(half / 3.35f);
            for (int lane = 1; lane < lanes; lane++)
                for (int side : {-1, 1})
                {
                    const float x = side * half * lane / lanes;
                    for (float step = std::floor(run / 9.f) * 9.f; step < run + d; step += 9.f)
                    {
                        float lo = std::max(0.f, step - run), hi = std::min(d, step + 4.f - run);
                        if (hi <= lo)
                            continue;
                        auto paint = [&](float t, float offset) {
                            return pos(a, x + offset, .045f + (b.h - a.h) * t / d, t);
                        };
                        solid.quad(paint(lo, -.075f), paint(hi, -.075f), paint(hi, .075f), paint(lo, .075f),
                                   0xf4f0d6);
                    }
                }
            for (float side : {-half + .24f, half - .24f})
                stripe(side, 0xdbdbce);
        }
        if (deck)
        {
            for (float side : {-half, half})
            {
                solid.quad(pos(a, side, -1.6f), pos(b, side, -1.6f), pos(b, side, .8f), pos(a, side, .8f),
                           0x969da1);
            }
            if (int(run / 56) != int((run + d) / 56))
            {
                for (float side : {-half * .53f, half * .53f})
                {
                    Point m = pos(a, side);
                    for (int k = 0; k < 8; k++)
                    {
                        auto p = [&](int j, float h) {
                            return Point{m.x + 2.2f * std::cos(.78539816f * j),
                                         m.z + 2.2f * std::sin(.78539816f * j), h};
                        };
                        solid.quad(p(k, -3), p(k + 1, -3), p(k + 1, a.h), p(k, a.h), 0xafaca4);
                    }
                }
            }
        }
    }
    // Add arterial and bridge lighting on the outside of each carriageway.
    void lighting()
    {
        auto& m = meshes[Solid];
        std::vector<Point> placed;
        for (auto& s : roads)
        {
            bool deck = s.kind >= 16;
            if (!deck && (s.kind > 2 || s.half < 5.4f || (s.flags & 1)))
                continue;
            float dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, len = std::hypot(dx, dz);
            if (len < 2)
                continue;
            for (float side : {-1.f, 1.f})
            {
                if (side < 0 && !deck && (s.flags & 2))
                    continue;
                float nx = side * dz / len, nz = -side * dx / len;
                float edge = s.half + (deck ? -.15f : .83f);
                float x = s.a.x - nx * edge, z = s.a.z - nz * edge;
                if (x < 0 || z < 0 || x >= 500 || z >= 500)
                    continue;
                bool blocked = false;
                for (auto p : placed)
                    if ((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z) < 32 * 32)
                    {
                        blocked = true;
                        break;
                    }
                if (blocked)
                    continue;
                if (!deck)
                    for (auto& road : roads)
                    {
                        if (std::abs(road.a.x - x) > road.half + 12 || std::abs(road.a.z - z) > road.half + 12)
                            continue;
                        float u;
                        if (dist2(x, z, road.a, road.b, u) < road.half * road.half)
                        {
                            blocked = true;
                            break;
                        }
                    }
                if (blocked)
                    continue;
                placed.push_back({x, z, 0});
                float base = deck ? s.a.h : sample(x, z);
                auto p = [&](float into, float cross, float h) {
                    return Point{x + into * nx - nz * cross, z + into * nz + nx * cross, base + h};
                };
                auto box = [&](float a, float b, float w, float h, float top, float raise, uint32_t color) {
                    Point corners[] = {p(a, -w, h),          p(a, w, h),           p(b, w, h + raise),
                                       p(b, -w, h + raise),  p(a, -w, top),        p(a, w, top),
                                       p(b, w, top + raise), p(b, -w, top + raise)};
                    for (int j = 0; j < 4; j++)
                    {
                        int k = (j + 1) % 4;
                        m.quad(corners[j], corners[k], corners[k + 4], corners[j + 4], color);
                    }
                    m.quad(corners[4], corners[5], corners[6], corners[7], color);
                    m.quad(corners[3], corners[2], corners[1], corners[0], color);
                };
                box(-.12f, .12f, .12f, -.22f, 1.15f, 0, 0x485461);
                box(-.081f, .081f, .081f, 1.15f, 8.9f, 0, 0x657380);
                box(0, 2.36f, .072f, 8.74f, 8.9f, .64f, 0x657380);
                box(2.21f, 3.32f, .21f, 9.29f, 9.49f, 0, 0x394451);
                box(2.3f, 3.22f, .16f, 9.23f, 9.29f, 0, 0xffffcc);
                if (!deck)
                    box(-.091f, .091f, .091f, 1.54f, 2.38f, 0, 0x28709e);
            }
        }
    }
    bool landmark(const uint8_t* bytes, size_t n)
    {
        Reader r{bytes, n};
        if (r.dword() != 0x31485053)
            return false;
        while (r.i < n)
        {
            const auto count = r.dword(), layer = r.byte();
            if ((layer != Solid && layer != Office) || !count || count % 3 || count > 1500000 ||
                r.i + count * (layer == Office ? 13 : 9) > n)
                return false;
            Mesh& m = meshes[layer];
            for (unsigned i = 0; i < count; i++)
            {
                Point p{r.signedWord() * .04f, r.signedWord() * .04f, r.signedWord() * .04f};
                const auto red = r.byte(), green = r.byte(), blue = r.byte();
                const float u = layer == Office ? r.signedWord() / 64.f : 0,
                            v = layer == Office ? r.signedWord() / 64.f : 0;
                auto idx = m.add(p, (red << 16) | (green << 8) | blue, u, v);
                m.indices.push_back(idx);
            }
        }
        return r.ok;
    }
    // Species cells are measured. Locations within them and within parks are procedural.
    void greenery(const uint8_t* bytes, size_t n, Mesh* canopy = nullptr)
    {
        if (n != 20 + 780 * 720 / 4)
            return;
        uint32_t seed = unsigned(key.first) * 271829u + unsigned(key.second) * 31337u + 8831u;
        auto draw = [&]() {
            seed = seed * 1664525u + 1013904223u;
            return float(seed >> 8) / 16777216.f;
        };
        auto species = [&](float x, float z) {
            int col = int(std::floor((east + x + 19000) / 50)), row = int(std::floor((south + z + 18000) / 50));
            int i = col + 780 * row;
            return col < 0 || col >= 780 || row < 0 || row >= 720 ? 0
                                                                  : (bytes[20 + i / 4] >> (2 * (i % 4))) & 3;
        };
        auto& m = meshes[Solid];
        std::array<bool, 2500> used{};
        auto tree = [&](float x, float z, int kind, float h) {
            if (x < 2 || z < 2 || x >= 498 || z >= 498 || wet(x, z))
                return;
            int slot = int(x / 10) + int(z / 10) * 50;
            if (used[slot])
                return;
            for (const auto& b : buildings)
                if (x > b.x0 - 1.5 && x < b.x1 + 1.5 && z > b.z0 - 1.5 && z < b.z1 + 1.5)
                    return;
            for (const auto& s : roads)
            {
                if (std::abs(x - s.a.x) > s.half + 12 || std::abs(z - s.a.z) > s.half + 12)
                    continue;
                float t;
                if (dist2(x, z, s.a, s.b, t) < (s.half + 1.1f) * (s.half + 1.1f))
                    return;
            }
            float y = sample(x, z);
            used[slot] = true;
            uint32_t shade = kind == 1 ? 0x819d41 : kind == 3 ? 0x285441 : draw() < .5 ? 0x557635 : 0x406b39;
            float radius = h * (kind == 3 ? .24f : .37f);
            if (canopy)
            {
                float phase = draw() * 3.14f;
                float u = (int(draw() * 4)) * .25f;
                for (int plane = 0; plane < 2; ++plane)
                {
                    float angle = phase + plane * 1.5707963f;
                    float dx = std::cos(angle) * h * .34f, dz = std::sin(angle) * h * .34f;
                    uint32_t id = canopy->add({x - dx, z - dz, y - .24f}, 0xffffff, u + .001f, 1);
                    canopy->add({x + dx, z + dz, y - .24f}, 0xffffff, u + .249f, 1);
                    canopy->add({x + dx, z + dz, y + h}, 0xffffff, u + .249f, 0);
                    canopy->add({x - dx, z - dz, y + h}, 0xffffff, u + .001f, 0);
                    canopy->tri(id, id + 1, id + 2);
                    canopy->tri(id, id + 2, id + 3);
                }
                return;
            }
            const auto bottom = m.add({x, z, y + h * .34f}, 0x244225);
            auto peak = m.add({x + .21f, z, y + h}, shade + 0x142009);
            const auto ring = peak + 1;
            for (int j = 0; j < 7; j++)
            {
                float a = j * .8975979f, length = radius * (.82f + draw() * .34f);
                m.add({x + std::cos(a) * length, z + std::sin(a) * length, y + h * (.48f + .16f * draw())},
                      shade);
            }
            for (int j = 0; j < 7; j++)
            {
                auto k = ring + j, l = ring + (j + 1) % 7;
                m.tri(k, l, peak);
                m.tri(l, k, bottom);
            }
            m.quad({x - .2f, z, y - .5f}, {x + .2f, z, y - .5f}, {x + .12f, z, y + h * .6f},
                   {x - .12f, z, y + h * .6f}, 0x65564a);
            m.quad({x, z - .2f, y - .5f}, {x, z + .2f, y - .5f}, {x, z + .12f, y + h * .6f},
                   {x, z - .12f, y + h * .6f}, 0x65564a);
        };
        for (const auto& s : roads)
        {
            if (s.kind < 1 || s.kind > 4 || (s.flags & 1) || draw() > .43f)
                continue;
            const float dx = s.b.x - s.a.x, dz = s.b.z - s.a.z, len = std::hypot(dx, dz);
            for (float sign : {-1.f, 1.f})
            {
                float x = s.a.x - sign * dz * (s.half + 2.4f) / len,
                      z = s.a.z + sign * dx * (s.half + 2.4f) / len;
                int k = species(x, z);
                if (k)
                    tree(x, z, k, 6.5f + draw() * 4.5f);
            }
        }
        for (int j = 0; j < 50; j++)
            for (int i = 0; i < 50; i++)
            {
                int c = cover[j * 51 + i];
                if ((c == 1 || c == 2 || c == 15 || c == 7) && draw() < (c == 1 ? .53f : c == 15 ? .44f : .09f))
                {
                    float x = i * 10 + draw() * 9, z = j * 10 + draw() * 9;
                    int k = draw() < .13f ? 3 : 2;
                    tree(x, z, k, 8 + draw() * 7);
                }
            }
    }
    bool read(Key k, const uint8_t* bytes, size_t n)
    {
        key = k;
        east = k.first * 500.f;
        south = k.second * 500.f;
        Reader r{bytes, n};
        if (r.dword() != 0x314d5053)
            return false;
        r.i = 4 + 4 * index(k);
        const auto from = r.dword(), to = r.dword();
        if (!r.ok || from < 264 || to > n || to <= from)
            return false;
        r.i = from;
        r.n = to;
        if (r.signedWord() != k.first || r.signedWord() != k.second)
            return false;
        const auto nb = r.word(), nl = r.word();
        for (int i = 0; i < 2601; i++)
        {
            height[i] = r.dm();
            cover[i] = uint8_t(r.byte());
        }
        if (!r.ok)
            return false;
        landscape();
        for (unsigned j = 0; j < nb; j++)
            if (!building(r))
                return false;
        for (unsigned j = 0; j < nl; j++)
        {
            int c = int(r.byte()), f = int(r.byte());
            float half = r.word() * .05f;
            unsigned count = r.word();
            if (count < 2 || r.i + 6 * count > r.n)
                return false;
            Point a{};
            float run = 0;
            for (unsigned i = 0; i < count; i++)
            {
                Point b{r.dm(), r.dm(), r.dm()};
                if (i)
                {
                    street(a, b, c, f, half, run);
                    run += std::hypot(a.x - b.x, a.z - b.z);
                }
                a = b;
            }
        }
        if (r.ok && r.i == r.n)
            lighting();
        return r.ok && r.i == r.n;
    }
};
} // namespace Metro

namespace Metro
{
struct Surface : AfterRain::Surface
{
    struct Vehicle
    {
        Pos p, axis;
        double h, half;
    };
    std::vector<Vehicle> traffic;
    std::map<Key, std::shared_ptr<Tile>> tiles;
    const Tile* find(Key k) const
    {
        const auto it = tiles.find(k);
        return it == tiles.end() ? nullptr : it->second.get();
    }
    template <typename Fn> void nearby(Pos p, double margin, Fn fn) const
    {
        const auto lo = tileOf({p.x - margin, p.y + margin}), hi = tileOf({p.x + margin, p.y - margin});
        for (int i = lo.first; i <= hi.first; ++i)
            for (int j = lo.second; j <= hi.second; ++j)
                if (auto t = find({i, j}))
                    fn(*t, float(p.x - t->east), float(-p.y - t->south));
    }
    struct Floor
    {
        double h = 0;
        bool road = false, water = false;
    };
    Floor floorAt(Pos p) const
    {
        const Tile* tile = find(tileOf(p));
        if (!tile)
            return {0, false, true};
        const float x = float(p.x - tile->east), z = float(-p.y - tile->south);
        Floor out{tile->sample(x, z), false, tile->wet(x, z)};
        float best = 1e6f;
        nearby(p, 40, [&](const Tile& t, float u, float v) {
            for (const auto& s : t.roads)
            {
                if (std::abs(u - s.a.x) > s.half + 10 || std::abs(v - s.a.z) > s.half + 10)
                    continue;
                float w, d2 = dist2(u, v, s.a, s.b, w);
                if (d2 > s.half * s.half)
                    continue;
                const bool deck = s.kind >= 16;
                if (out.water && !deck && !(s.flags & 1))
                    continue;
                float score = d2 / (s.half * s.half) - (deck ? 2.f : 0.f);
                if (score < best)
                {
                    best = score;
                    out.road = true;
                    out.h = s.a.h + (s.b.h - s.a.h) * w;
                }
            }
        });
        return out;
    }
    double elevation(Pos p) const override
    {
        return floorAt(p).h;
    }
    bool offRoad(Pos p) const override
    {
        return !floorAt(p).road;
    }
    bool clear(Pos p, double r, bool buildingsOnly = false) const override
    {
        if (!find(tileOf(p)))
            return false;
        if (!buildingsOnly)
        {
            auto surface = floorAt(p);
            if (surface.water && !surface.road)
                return false;
            for (const auto& v : traffic)
            {
                Pos d = p - v.p;
                if (std::abs(d.x) > 8 || std::abs(d.y) > 8 || std::abs(surface.h - v.h) > 3)
                    continue;
                if (std::abs(d.x * v.axis.x + d.y * v.axis.y) < v.half + r &&
                    std::abs(d.x * v.axis.y - d.y * v.axis.x) < 1. + r)
                    return false;
            }
        }
        bool hit = false;
        nearby(p, 130 + r, [&](const Tile& t, float x, float z) {
            for (const auto& b : t.buildings)
            {
                if (hit)
                    return;
                if (x < b.x0 - r || x > b.x1 + r || z < b.z0 - r || z > b.z1 + r)
                    continue;
                bool inside = false;
                auto prev = b.ring.back();
                for (auto v : b.ring)
                {
                    float along;
                    if (dist2(x, z, prev, v, along) < r * r)
                    {
                        hit = true;
                        return;
                    }
                    if ((prev.z > z) != (v.z > z) &&
                        x < (v.x - prev.x) * (z - prev.z) / (v.z - prev.z) + prev.x)
                        inside = !inside;
                    prev = v;
                }
                hit = inside;
            }
        });
        return !hit;
    }
    // Only accept a clear, forward-facing lane. Prefer arterials over service alleys.
    bool spawn(Pos target, AfterRain::Run& sim) const
    {
        double best = 1e9;
        sim.buses.clear();
        sim.map.surface = this;
        nearby(target, 220, [&](const Tile& tile, float x, float z) {
            for (auto& s : tile.roads)
            {
                float d = std::hypot(s.b.x - s.a.x, s.b.z - s.a.z);
                if (d < .5f || s.half < 1.6f)
                    continue;
                float along;
                double cost = std::sqrt(dist2(x, z, s.a, s.b, along)) + (s.kind < 5 ? s.kind * 9 : 0) -
                              std::min(14.f, s.half);
                if (cost >= best)
                    continue;
                Pos f{(s.b.x - s.a.x) / d, -(s.b.z - s.a.z) / d};
                bool one = s.kind < 5 && (s.flags & 2);
                if (!one && f.y < 0)
                    f = f * (-1);
                double yaw = std::atan2(f.x, f.y);
                Pos point{tile.east + s.a.x + along * (s.b.x - s.a.x),
                          -tile.south - s.a.z - along * (s.a.z - s.b.z)};
                point = point + AfterRain::right(yaw) * (one ? 0 : std::min(4.f, s.half * .5f));
                if (!sim.freeForCar(point, yaw) || !sim.freeForCar(point + f * 5, yaw))
                    continue;
                sim.car = point;
                sim.yaw = sim.heading = yaw;
                best = cost;
            }
        });
        if (best >= 1e9)
            return false;
        sim.driving = true;
        sim.boosting = false;
        sim.step = 0;
        sim.velocity = sim.steer = sim.roll = sim.slip = 0;
        sim.energy = 1;
        return true;
    }
};
} // namespace Metro
