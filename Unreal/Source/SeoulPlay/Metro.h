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
    // Road paint and flush lighting use a small drawing offset. They
    // receive shadows but are not raised solids. RGB is always the low
    // 24 bits, so this flag is ignored by the UE colour conversion too.
    static constexpr uint32_t Inlay = 0x01000000u;
    size_t orderCasters()
    {
        std::vector<uint32_t> flat;
        size_t write = 0;
        for (size_t i = 0; i < indices.size(); i += 3)
        {
            if ((vertices[indices[i]].rgb & 0xff000000u) == Inlay)
                flat.insert(flat.end(), indices.begin() + i, indices.begin() + i + 3);
            else
            {
                if (write != i)
                    std::copy_n(indices.begin() + i, 3, indices.begin() + write);
                write += 3;
            }
        }
        std::copy(flat.begin(), flat.end(), indices.begin() + write);
        return write;
    }
    uint32_t add(Point p, uint32_t color, float u = 0, float v = 0)
    {
        vertices.push_back({p, u, v, color});
        return uint32_t(vertices.size() - 1);
    }
    void tri(uint32_t a, uint32_t b, uint32_t c)
    {
        indices.insert(indices.end(), {a, b, c});
    }
    void quad(Point a, Point b, Point c, Point d, uint32_t color, float u = 1, float v = 1, float phase = 0)
    {
        auto k = add(a, color, phase, v);
        add(b, color, phase + u, v);
        add(c, color, phase + u, 0);
        add(d, color, phase, 0);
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
namespace Landmarks
{
// The 38 surveyed landmark cells have distinct architectural lighting.
// Mark their faces once while decoding, before they reach either render
// path. This keeps a neighbouring roof or a passing character dark.
inline constexpr uint32_t facadeLight(Key cell)
{
    auto [x, z] = cell;
    if (x == 1 && z == 3)
        return 2u << 24; // Namsan
    if (x == 21 && z == 11)
        return 3u << 24; // Jamsil
    if (x == -7 && z == 10)
        return 4u << 24; // 63
    if (x == -9 && z == 9)
        return 5u << 24; // Parc 1
    if (x == -10 && z == 9)
        return 6u << 24; // IFC
    if (x == 14 && z == 12)
        return 7u << 24; // Trade Tower
    if (cell == Key{13, 17} || cell == Key{-19, 8} || cell == Key{11, 4})
        return 8u << 24;
    if (cell == Key{-1, -3} || cell == Key{-1, -5} || cell == Key{2, -3} || cell == Key{1, -1} ||
        cell == Key{17, 3} || cell == Key{-1, 1} || cell == Key{5, -2} || cell == Key{-7, -17})
        return 9u << 24;
    if (cell == Key{26, 10} || cell == Key{16, 11} || cell == Key{-15, -1} || cell == Key{-20, 15})
        return 10u << 24;
    if (cell == Key{5, 0} || cell == Key{3, 12} || cell == Key{-4, 10} || cell == Key{-26, -1})
        return 11u << 24;
    if (cell == Key{-1, 0} || cell == Key{1, 0} || cell == Key{-2, 2} || cell == Key{-4, -2} ||
        cell == Key{-12, 7})
        return 12u << 24;
    if (cell == Key{0, 9} || cell == Key{-1, 6} || cell == Key{24, 10} || cell == Key{5, 19} ||
        cell == Key{-16, -4} || cell == Key{10, -12} || cell == Key{10, 1} || cell == Key{10, 4})
        return 13u << 24;
    return 0;
}

// The old models filled the two single-arch passages with a floating
// stone plinth. The terrain under each one is already the walking surface.
// Discard only the sill footprint, leaving both jambs and the arch intact.
inline bool raisedSill(Key key, const Vertex (&face)[3])
{
    const bool south = key == Key{-1, 1};
    if (!south && key != Key{5, -2})
        return false;
    for (const auto& v : face)
    {
        const auto& p = v.p;
        float across = south ? p.x - 261.76f : p.z - 483.75f;
        float along = south ? p.z - 223.39f : p.x - 291.74f;
        float level = south ? 45.88f : 28.18f;
        if (std::abs(across) > 2.82f || std::abs(along) > 6.9f || std::abs(p.h - level) > .52f)
            return false;
    }
    return true;
}

// SPH1 holds individual triangles. Both the near and distant paths must
// agree which faces are glazed. Caps with a single repeated UV (e.g. at
// Seoul Station) have no texture gradient. Feeding them to anisotropic
// filtering can produce NaNs which spread across the whole lens pyramid.
template <class Emit> bool decode(Reader r, Key key, Emit put)
{
    const auto lights = facadeLight(key);
    if (r.dword() != 0x31485053)
        return false;
    while (r.i < r.n)
    {
        const auto count = r.dword(), layer = r.byte();
        if ((layer != Solid && layer != Office) || !count || count % 3 || count > 1500000 ||
            r.i + count * (layer == Office ? 13 : 9) > r.n)
            return false;
        for (unsigned i = 0; i < count; i += 3)
        {
            Vertex face[3]{};
            for (auto& v : face)
            {
                v.p = {r.signedWord() * .04f, r.signedWord() * .04f, r.signedWord() * .04f};
                const auto red = r.byte(), green = r.byte(), blue = r.byte();
                v.rgb = lights | (red << 16) | (green << 8) | blue;
                if (layer == Office)
                {
                    v.u = r.signedWord() / 64.f;
                    v.v = r.signedWord() / 64.f;
                }
            }
            if (layer == Solid && raisedSill(key, face))
                continue;
            bool glass = layer == Office;
            const auto& a = face[0];
            const auto& b = face[1];
            const auto& c = face[2];
            if ((a.u == b.u && b.u == c.u && a.v == b.v && b.v == c.v) || (a.p.h == b.p.h && b.p.h == c.p.h))
                glass = false;
            for (auto& v : face)
            {
                if (!glass)
                    v.u = v.v = 0.f;
                // Wrapped setbacks start at the same UV every few floors.
                // Register floors by elevation to avoid stacked clone offices.
                else if (lights >= (3u << 24) && lights <= (8u << 24))
                {
                    const float interval = lights == (3u << 24) ? 3.60f : lights == (4u << 24) ? 4.f : 3.42f;
                    v.v = (428.f - v.p.h) / (interval * 4.f);
                }
                put(glass ? Office : Solid, v);
            }
        }
    }
    return r.ok;
}
} // namespace Landmarks
struct Junction
{
    Point center;
    float dx, dz, width, depth;
    bool arterial;
};
struct RoadPlan
{
    struct Change
    {
        int segment;
        float start, end;
        bool replaced;
    };
    std::map<Key, std::vector<std::pair<int, float>>> cuts;
    std::map<Key, std::vector<Change>> grades;
    std::map<Key, std::vector<Junction>> junctions;
    bool read(const uint8_t* data, size_t n)
    {
        Reader r{data, n};
        grades.clear();
        cuts.clear();
        junctions.clear();
        if (r.dword() != 0x33525053)
            return false;
        unsigned vertices = r.dword();
        if (vertices > 1000000 || r.i + 6 * vertices > n)
            return false;
        // Lattice nodes on an edge belong to both cells (four cells at a corner).
        for (unsigned i = 0; i < vertices; ++i)
        {
            int x = r.signedWord(), z = r.signedWord();
            float cap = r.signedWord() * .01f;
            for (int tx = int(std::floor((x - 1) / 50.)); tx <= int(std::floor(x / 50.)); ++tx)
                for (int tz = int(std::floor((z - 1) / 50.)); tz <= int(std::floor(z / 50.)); ++tz)
                    cuts[{tx, tz}].push_back({x - tx * 50 + 51 * (z - tz * 50), cap});
        }
        unsigned intersections = r.dword();
        if (!intersections || intersections > 100000 || r.i + 19 * intersections > n)
            return false;
        for (unsigned i = 0; i < intersections; ++i)
        {
            float cx = int32_t(r.dword()) * .01f, cz = int32_t(r.dword()) * .01f, cy = r.dm();
            float dx = r.signedWord() / 30000.f, dz = r.signedWord() / 30000.f;
            float width = r.word() * .01f, depth = r.word() * .01f;
            bool arterial = r.byte() != 0;
            if (width > 44 || depth > 44 || std::abs(cx) > 30000 || std::abs(cz) > 30000)
                return false;
            for (int tx = int(std::floor((cx - 86) / 500)); tx <= int(std::floor((cx + 86) / 500)); ++tx)
                for (int tz = int(std::floor((cz - 86) / 500)); tz <= int(std::floor((cz + 86) / 500)); ++tz)
                    junctions[{tx, tz}].push_back(
                        {{cx - 500 * tx, cz - 500 * tz, cy}, dx, dz, width, depth, arterial});
        }
        while (r.i < n && r.ok)
        {
            Key k{r.signedWord(), r.signedWord()};
            unsigned count = r.word();
            if (!count || r.i + count * 7 > n || grades.count(k))
                return false;
            auto& group = grades[k];
            for (unsigned i = 0; i < count; ++i)
            {
                Change edit{int(r.word()), r.signedWord() * .01f, r.signedWord() * .01f, r.byte() != 0};
                if (i && edit.segment <= group.back().segment)
                    return false;
                group.push_back(edit);
            }
        }
        return r.ok && !grades.empty();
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
#include "Elevations.inl"
#include "HaeonSite.inl"
#include "HanStageSite.inl"
inline int laneCount(float half, bool one)
{
    return one ? std::clamp(int(std::round(half * 2 / 3.55f)), 1, 8)
               : 2 * std::clamp(int(std::round(half / 3.55f)), 1, 6);
}
inline bool transitLane(int kind, bool divided, int lanes)
{
    return divided && kind <= 2 && lanes >= 4;
}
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
struct Signal
{
    Pos p, axis;
    double half, h;
    bool eastWest;
    int offset = 0;
    bool busLane = false;
    // A 50 km/h eastbound progression. Both axes use the same world-space
    // junction origin even when the ribbons are in different streaming tiles.
    static int stagger(double x, double z)
    {
        const int delay = int(std::round(((x - 4377.) + .35 * (z - 7605.)) / 13.89));
        return ((-delay % 36) + 36) % 36;
    }
    static int startFor(bool horizontal, int delay)
    {
        return (delay + (horizontal ? 0 : 18)) % 36;
    }
    int start() const
    {
        return startFor(eastWest, offset);
    }
    int lens(double time) const
    {
        double phase = std::fmod(time + start(), 36.);
        return phase < 13.5 ? 2 : phase < 16.5 ? 1 : 0;
    }
};
#include "Pavement.inl"
#include "StreetTree.inl"
struct Tile
{
    Pavement paving;
    Key key;
    float east = 0, south = 0;
    std::array<float, 2601> height{};
    std::array<uint8_t, 2601> cover{};
    std::array<Mesh, Count> meshes;
    std::vector<Parcel> buildings;
    std::vector<Segment> roads;
    std::vector<Signal> signals;
    std::vector<Point> bulbs;
    struct Trunk
    {
        float x, z, base, radius;
        bool roadside{};
    };
    std::vector<Trunk> trunks;
    // Freestanding street furniture has a smaller collision footprint
    // than its canopy. Keep the public aisle below the roof walkable.
    struct Barrier
    {
        Pos center, axis;
        double halfWidth, halfDepth, height;
        bool covers(Pos p, double r, double level) const
        {
            if (level != AfterRain::NoLevel && std::abs(height - level) > 2.2)
                return false;
            Pos d = p - center;
            double x = std::max(0., std::abs(d.x * axis.x + d.y * axis.y) - halfWidth);
            double y = std::max(0., std::abs(d.x * axis.y - d.y * axis.x) - halfDepth);
            return x * x + y * y <= r * r;
        }
    };
    std::vector<Barrier> barriers;
    bool clinic = false, promenade = false;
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
    // The elevation raster picked up the top of the forecourt wall as a
    // mound, cutting into the three openings. Ease back into the survey on
    // all four sides of the plaza. No edge samples or road caps are raised.
    void gradeCourt()
    {
        if (key != Key{-1, -3})
            return;
        for (int j = 41; j < 50; ++j)
            for (int i = 35; i <= 44; ++i)
            {
                float x = i * 10 - 395.67f, z = j * 10 - 453.93f;
                float t = std::clamp((44.f - std::hypot(x, z)) / 22.f, 0.f, 1.f);
                auto& p = height[j * 51 + i];
                p += (36.19f + .031f * z - p) * t * t * (3 - 2 * t);
            }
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
        const bool retrofit = b.h > 18 && (b.kind & 127) != 1 && b.id % 3 != 0;
        const bool glazed = retrofit || (b.flags & 2) || (b.kind & 127) == 3 || b.h > 60;
        auto& roof = meshes[Solid];
        auto& wall = meshes[glazed ? Office : Wall];
        const uint32_t roofId = uint32_t(roof.vertices.size());
        const uint32_t roofs[] = {0xacaea8, 0x68937e, 0x87a598, 0x959697, 0xa1998e, 0x666a68,
                                  0xa26452, 0x806150, 0x484852, 0x849397, 0x484e56, 0x3c648d,
                                  0x6e8963, 0x766e61, 0xcdcdca, 0x523f39};
        const auto plan = Elevation::Plan::choose(key, b, glazed);
        const auto tint = plan.paint();
        for (unsigned j = 0; j < n; j++)
        {
            Point p{r.dm(), r.dm(), b.h + b.base};
            // Set back ten footprints along the new ramp alignments. Use the
            // same affine transform for the roof, facades and collision ring.
            if (key == Key{-17, 3} && b.id == 26)
                p.x = -25 + (p.x + 25) * .80f;
            if (key == Key{-17, 3} && b.id == 17)
                p.x += 10;
            if (key == Key{2, 10} && (b.id == 101 || b.id == 102 || b.id == 105))
                p.x -= 11;
            if (key == Key{15, 10} && b.id == 1)
                p.z += 10;
            if (key == Key{15, 10} && (b.id == 2 || b.id == 3))
                p.z -= 6;
            if (key == Key{32, -2} && b.id == 8)
                p.x -= 12;
            if (key == Key{7, 5} && b.id == 26)
            {
                float across = (p.x + 2.3f) * .63f + (p.z - 442.5f) * .7766f;
                p.x -= .63f * across * .68f;
                p.z -= .7766f * across * .68f;
            }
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
        float winding = 0;
        for (unsigned j = 0; j < n; ++j)
        {
            Point p = b.ring[j], q = b.ring[(j + 1) % n];
            winding += p.x * q.z - p.z * q.x;
        }
        const float bottom =
            std::min({b.base, sample(b.x0, b.z0), sample(b.x1, b.z1), sample(b.x0, b.z1), sample(b.x1, b.z0)}) -
            1.8f;
        // A continuous strip around the footprint, including rounded corners.
        int firstBay = int(plan.variant) * 4;
        for (unsigned j = 0; j < n; j++)
        {
            Point a = b.ring[j], c = b.ring[(j + 1) % n];
            float len = std::hypot(c.x - a.x, c.z - a.z);
            if (len < .05f)
                continue;
            const int bays = std::max(1, int(std::round(len / 2.75f)));
            // Keep the existing upper storeys and roof. The clinic fits
            // its own open ground floor in this frontage after streaming.
            const float sill = j == 2 && Haeon::owns(key, b.id) ? Haeon::level + Haeon::eave : bottom;
            wall.quad({a.x, a.z, sill}, {c.x, c.z, sill}, c, a, tint, bays * .25f,
                      (a.h - sill) / 13.2f, firstBay * .25f);
            firstBay += bays;
            plan.crown(roof, a, c, len, winding > 0 ? -1.f : 1.f, b.h, bays);
            // External brise-soleil over upper floors. Offset away from either winding.
            if (retrofit && plan.finish >= Elevation::Porcelain && len > 8 && len < 90)
            {
                float dx = (c.x - a.x) / len, dz = (c.z - a.z) / len;
                float w = b.id % 2 ? .54f : .34f;
                auto ledge = [&](Point p, float side, float y) {
                    return Point{p.x - dz * side, p.z + dx * side, y};
                };
                for (float y = a.h - .28f; y > b.base + 6; y -= b.id % 2 ? 9.9f : 13.2f)
                {
                    roof.quad(ledge(a, -w, y), ledge(c, -w, y), ledge(c, w, y), ledge(a, w, y), 0xc1bbae);
                    for (float side : {-w, w})
                        roof.quad(ledge(a, side, y - .24f), ledge(c, side, y - .24f), ledge(c, side, y),
                                  ledge(a, side, y), 0x87939a);
                }
            }
            // Folded solar screens shade the corners of selected towers.
            // Follow the facade winding so the fins project out of the glass.
            if (b.h > 42 && b.id % 3 != 0 && plan.finish != Elevation::Foundry && len > 9 && len < 95)
            {
                float dx = (c.x - a.x) / len, dz = (c.z - a.z) / len;
                float out = winding > 0 ? -1.f : 1.f;
                auto blade = [&](float t, float w, float y) {
                    return Point{a.x + dx * t - dz * w * out, a.z + dz * t + dx * w * out, y};
                };
                uint32_t alloy = b.id % 2 ? 0xb09270 : 0xa8bebe;
                for (float end : {-1.f, 1.f})
                    for (int k = 0; k < 3; ++k)
                    {
                        float u = (end < 0 ? len : 0.f) + end * (.38f + k * .63f);
                        float v = u + end * .21f;
                        float y0 = b.base + 6.8f + 2.15f * k;
                        float y1 = a.h + (3 - k) * (b.id % 2 ? 1.25f : .72f);
                        float projection = 1.32f - .22f * k;
                        for (float side : {u, v})
                            roof.quad(blade(side, 0, y0), blade(side, projection, y0 + 2.4f),
                                      blade(side, projection, y1), blade(side, 0, y1 - 1.4f), 0x45555c);
                        roof.quad(blade(u, projection, y0 + 2.4f), blade(v, projection, y0 + 2.4f),
                                  blade(v, projection, y1), blade(u, projection, y1), alloy);
                        roof.quad(blade(u, 0, y1 - 1.4f), blade(v, 0, y1 - 1.4f),
                                  blade(v, projection, y1), blade(u, projection, y1), alloy);
                        if (k == 0)
                            roof.quad(blade(u, projection + .02f, y1 - 7), blade(v, projection + .02f, y1 - 7),
                                      blade(v, projection + .02f, y1), blade(u, projection + .02f, y1),
                                      b.id % 2 ? 0xe9bb86 : 0xa2ced4, 1, 1, -8);
                    }
            }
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
                // South-facing rooftop PV rows over the mechanical enclosure.
                if (best > 3 && b.id % 4 != 0)
                {
                    for (int col = -2; col < 2; col++)
                        for (int row = -1; row < 1; row++)
                        {
                            float l = x + w * .48f * col, eastEdge = l + w * .46f;
                            float back = z + w * .66f * row, front = back + w * .63f;
                            roof.quad({l, back, h + w * .12f}, {eastEdge, back, h + w * .12f},
                                      {eastEdge, front, h + .04f}, {l, front, h + .04f}, 0x253a50);
                        }
                }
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
#include "Roads.inl"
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
                bulbs.push_back(p(2.76f, 0, 9.23f));
                box(2.3f, 3.22f, .16f, 9.23f, 9.29f, 0, 0xffffcc);
                if (!deck)
                    box(-.091f, .091f, .091f, 1.54f, 2.38f, 0, 0x28709e);
            }
        }
    }
    bool landmark(const uint8_t* bytes, size_t n)
    {
        return Landmarks::decode({bytes, n}, key, [&](Layer layer, const Vertex& v) {
            auto& m = meshes[layer];
            auto idx = m.add(v.p, v.rgb, v.u, v.v);
            m.indices.push_back(idx);
        });
    }
    void grow(const Arbor::Tree& tree, Mesh& wood, Mesh& leaves) const
    {
        tree.grow(wood, leaves);
        if (tree.street)
            Arbor::inlet(wood, tree.foot, tree.roadX, tree.roadZ, [&](float x, float z) {
                double ground = sample(x, z), high = ground;
                paving.support(x, z, ground, high);
                return high;
            });
    }
    // Species cells are measured. Locations within them and within parks are procedural.
    void greenery(const uint8_t* bytes, size_t n, Mesh* canopy = nullptr,
                  std::vector<Arbor::Tree>* deferred = nullptr)
    {
        if (n != 20 + 780 * 720 / 4)
            return;
        trunks.clear();
        if (deferred)
            deferred->clear();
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
        auto tree = [&](float x, float z, int kind, float h, bool roadside, float dx = 1.f, float dz = 0.f) {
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
            trunks.push_back({x, z, y, canopy ? .019f * h : .20f, roadside});
            uint32_t shade = kind == 1 ? 0x819d41 : kind == 3 ? 0x285441 : draw() < .5 ? 0x557635 : 0x406b39;
            float radius = h * (kind == 3 ? .24f : .37f);
            if (canopy)
            {
                float phase = draw() * 3.14f;
                float u = (int(draw() * 4)) * .25f;
                Arbor::Tree seedling{{x, z, y}, h, phase, u, roadside, dx, dz};
                if (deferred)
                {
                    deferred->push_back(seedling);
                    seedling.skyline(*canopy);
                }
                else
                    grow(seedling, m, *canopy);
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
                    tree(x, z, k, 6.5f + draw() * 4.5f, true, dx / len, dz / len);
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
                    tree(x, z, k, 8 + draw() * 7, false);
                }
            }
    }
    bool read(Key k, const uint8_t* bytes, size_t n, const RoadPlan& plan = {})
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
        gradeCourt();
        if (auto it = plan.cuts.find(k); it != plan.cuts.end())
            for (auto [node, cap] : it->second)
                height[node] = std::min(height[node], cap);
        std::vector<Strip> strips;
        approaches(strips);
        landscape();
        for (unsigned j = 0; j < nb; j++)
            if (!building(r))
                return false;
        auto patches = plan.grades.find(k);
        const std::vector<RoadPlan::Change>* edits = patches == plan.grades.end() ? nullptr : &patches->second;
        size_t edit = 0;
        int serial = 0;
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
                    Point first = a, last = b;
                    bool keep = true;
                    if (edits && edit < edits->size() && (*edits)[edit].segment == serial)
                    {
                        const auto& change = (*edits)[edit++];
                        if (c >= 5 || !(f & 1))
                            return false;
                        first.h = change.start;
                        last.h = change.end;
                        keep = !change.replaced;
                    }
                    ++serial;
                    if (keep && std::hypot(first.x - last.x, first.z - last.z) > .05f)
                        strips.push_back({first, last, half, c, f, run});
                    run += std::hypot(a.x - b.x, a.z - b.z);
                }
                a = b;
            }
        }
        if (edits && edit != edits->size())
            return false;
        if (r.ok && r.i == r.n)
        {
            auto group = plan.junctions.find(k);
            static const std::vector<Junction> empty{};
            pave(strips, group == plan.junctions.end() ? empty : group->second);
            lighting();
        }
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
    // The crossed leaf cards carry a narrow trunk. Only its base can
    // obstruct an eye-height ray. A tree on a different deck is irrelevant.
    double obstruction(Pos from, Pos to, double floor, double half) const override
    {
        auto span = to - from;
        const double squared = span.x * span.x + span.y * span.y;
        if (squared < .00001)
            return 0.;
        const double region = .5 * std::sqrt(squared) + 1.;
        double result = 0.;
        nearby((from + to) * .5, region, [&](const Tile& tile, float midX, float midZ) {
            for (const auto& tree : tile.trunks)
            {
                if (std::abs(tree.x - midX) > region || std::abs(tree.z - midZ) > region ||
                    floor - tree.base > 2.2 || tree.base - floor > 1.85)
                    continue;
                const auto local = Pos{tile.east + tree.x, -tile.south - tree.z} - from;
                const double t = (local.x * span.x + local.y * span.y) / squared;
                if (t < 0. || t > 1.)
                    continue;
                const double radius = tree.radius + .082 + t * half;
                const double miss = std::abs(local.x * span.y - local.y * span.x);
                double amount = 1. - miss * miss / (squared * radius * radius);
                result = std::max(result, amount);
            }
        });
        return result;
    }

    // Visual foot planting only. Stay on the caller's level at bridges.
    double foothold(Pos p, double floor) const
    {
        const auto* t = find(tileOf(p));
        if (!t)
            return floor;
        double support;
        if (t->promenade && HanStage::support(p, support) && std::abs(floor - support) < .45)
            return support;
        if (t->clinic && Haeon::support(p, support) && std::abs(floor - support) < .3)
            return support;
        double terrain = t->sample(float(p.x - t->east), float(-p.y - t->south));
        double high = std::abs(floor - terrain) < .30 ? terrain : floor;
        nearby(p, 28., [&](const Tile& tile, float x, float z) { tile.paving.support(x, z, floor, high); });
        return high;
    }

    struct Floor
    {
        double h = 0;
        bool road = false, water = false;
    };
    Floor floorAt(Pos p, double level = AfterRain::NoLevel) const
    {
        const Tile* tile = find(tileOf(p));
        if (!tile)
            return {0, false, true};
        const float x = float(p.x - tile->east), z = float(-p.y - tile->south);
        double support;
        if (tile->promenade && HanStage::support(p, support))
            return {support, false, false};
        if (tile->clinic && Haeon::support(p, support))
            return {support, false, false};
        Floor out{tile->sample(x, z), false, tile->wet(x, z)};
        const double terrain = out.h;
        const bool tracking = level != AfterRain::NoLevel;
        double best = 1e9;
        // Dry land remains available underneath an elevated crossing.
        if (tracking && !out.water)
            best = 2.4 + 2.7 * std::abs(level - terrain);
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
                double h = s.a.h + (s.b.h - s.a.h) * w;
                if (!deck && !(s.flags & 1))
                    h = std::max(h, terrain + .09);
                double score = d2 / (s.half * s.half);
                if (tracking)
                {
                    double dz = std::abs(level - h);
                    score += 2.7 * std::max(0., dz - 0.21);
                    // Prefer a close match on a sloping approach with parallel lanes.
                    if ((s.flags >= 256 || deck) && dz < .035)
                        score -= .85 * (1. - dz / .035);
                    // Downweight the round caps of segments already passed. On a grade
                    // the old deck must not pin the car to its previous elevation.
                    if (w == 0 || w == 1)
                    {
                        double dx = s.b.x - s.a.x, dy = s.b.z - s.a.z;
                        double past = std::abs((u - s.a.x - w * dx) * dx + (v - s.a.z - w * dy) * dy) /
                                      std::max(.01, std::hypot(dx, dy));
                        score += std::min(4., past * 2);
                    }
                }
                else if (deck)
                    score -= 2.;
                if (score < best)
                {
                    best = score;
                    out.road = true;
                    out.h = h;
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
    double heightAt(Pos p, double level) const override
    {
        return floorAt(p, level).h;
    }
    bool offRoadAt(Pos p, double level) const override
    {
        return !floorAt(p, level).road;
    }
    bool freeAt(Pos p, double radius, double level) const override
    {
        return allowed(p, radius, false, level);
    }
    bool clear(Pos p, double r, bool buildingsOnly = false) const override
    {
        return allowed(p, r, buildingsOnly, AfterRain::NoLevel);
    }
    bool allowed(Pos p, double r, bool buildingsOnly, double level) const
    {
        if (!find(tileOf(p)))
            return false;
        if (!buildingsOnly)
        {
            auto surface = floorAt(p, level);
            if (level != AfterRain::NoLevel && std::abs(surface.h - level) > 1.15)
                return false;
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
            for (const auto& box : t.barriers)
                if(box.covers(p, r, level))
                {
                    hit = true;
                    return;
                }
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
                          -tile.south - s.a.z - along * (s.b.z - s.a.z)};
                int lanes = laneCount(s.half, one);
                double offset =
                    one ? (lanes % 2 ? 0. : s.half / lanes) : (lanes >= 6 ? 3. : 1.) * s.half / lanes;
                point = point + AfterRain::right(yaw) * offset;
                double level = s.a.h + (s.b.h - s.a.h) * along;
                if (!sim.freeForCar(point, yaw, level) ||
                    !sim.freeForCar(point + f * 5, yaw, heightAt(point + f * 5, level)))
                    continue;
                sim.car = point;
                sim.carZ = heightAt(point, level);
                sim.yaw = sim.heading = yaw;
                best = cost;
            }
        });
        if (best >= 1e9)
            return false;
        // Prefer a centred, straight lane upstream of a stop line to the middle
        // of a multi-way junction. Never move a bridge spawn onto a local street.
        const auto initial = sim.car;
        const auto heading = AfterRain::forward(sim.yaw);
        double nearest = 65;
        nearby(initial, 85, [&](const Tile& t, float, float) {
            for (auto& light : t.signals)
            {
                double distance = (light.p - initial).length();
                if (distance >= nearest || std::abs(light.h - sim.carZ) > 3 ||
                    heading.x * light.axis.x + heading.y * light.axis.y < .92)
                    continue;
                double angle = std::atan2(light.axis.x, light.axis.y);
                int n = std::max(1, int(std::round(light.half * 2 / 3.55)));
                auto p = light.p - light.axis * 21 + AfterRain::right(angle) * (n % 2 ? 0 : light.half / n);
                auto surface = floorAt(p, light.h);
                if (!surface.road || !sim.freeForCar(p, angle, surface.h) || offRoad(p + light.axis * 10) ||
                    !clear(p - light.axis * 8, 1., true))
                    continue;
                nearest = distance;
                sim.car = p;
                sim.carZ = surface.h;
                sim.yaw = sim.heading = angle;
            }
        });
        sim.driving = true;
        sim.boosting = false;
        sim.step = 0;
        sim.velocity = sim.steer = sim.roll = sim.slip = 0;
        sim.energy = 1;
        return true;
    }
};
} // namespace Metro
