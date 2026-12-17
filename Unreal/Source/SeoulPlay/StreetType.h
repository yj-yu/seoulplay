#pragma once
#include "StreetFurniture.h"

// An extra UV pair selects each of the three print formats in QuarterSigns.png.
// Only lettered faces use the window material. Their casings receive sunlight
// and cast shadows like the rest of the building.
namespace Metro::StreetType
{
enum Form
{
    Blade = 4,
    Stamp = 6,
    Fascia = 8,
    Tenant = 10,
    Poster = 12,
    Lobby = 14,
    Stop = 16
};

struct Frame
{
    Point origin;
    float x, z;

    static Frame from(Point a, Point b, float width) { return {a, (b.x - a.x) / width, (b.z - a.z) / width}; }
    Point at(float along, float out, float up) const
    {
        return {origin.x + along * x - out * z, origin.z + along * z + out * x, origin.h + up};
    }

    // A closed sleeve, with two end caps. The unbroken front still reads
    // correctly between the shop and street streaming radii.
    void sleeve(Mesh& m, float l, float r, float back, float face, float lo, float hi, unsigned dye,
                Furniture::Finish finish = Furniture::Metal) const
    {
        Point bottom[4] = {at(l, face, lo), at(r, face, lo), at(r, back, lo), at(l, back, lo)};
        Point top[4];
        for (int i = 0; i < 4; ++i)
            top[i] = {bottom[i].x, bottom[i].z, origin.h + hi};
        auto panel = [&](Point a, Point b, Point c, Point d) { m.quad(a, b, c, d, dye, 1, 1, float(finish)); };
        for (int i = 0; i < 4; ++i)
            panel(bottom[i], bottom[(i + 1) % 4], top[(i + 1) % 4], top[i]);
        panel(bottom[0], bottom[3], bottom[2], bottom[1]);
        panel(top[0], top[1], top[2], top[3]);
    }
};

struct Collection
{
    Mesh paint;
    static uint32_t variation(Key cell, unsigned sequence, unsigned style)
    {
        uint32_t n = uint32_t(cell.first) * 0x622218e5u ^ uint32_t(cell.second) * 0x84d332bdu ^
                     sequence * 0x38ac5f81u ^ style * 0x9e3779b9u;
        n = (n ^ (n >> 16)) * 0x7feb352du;
        return n ^ (n >> 15);
    }

    // Keep the eight-vertex opening records contiguous until the shopkeepers
    // and planar mirrors have recorded their display windows.
    void merge(Mesh& rooms) const
    {
        auto base = uint32_t(rooms.vertices.size());
        rooms.vertices.insert(rooms.vertices.end(), paint.vertices.begin(), paint.vertices.end());
        rooms.indices.reserve(rooms.indices.size() + paint.indices.size());
        for (auto i : paint.indices)
            rooms.indices.push_back(base + i);
    }
    void print(Point a, Point b, float height, Form format, unsigned index, uint32_t seed)
    {
        Point d = a, c = b;
        c.h += height;
        d.h += height;
        const auto ink = (index << 16) | (seed & 65535u);
        paint.quad(a, b, c, d, ink, 1, 1, float(format));
    }
    void plate(Mesh& metal, const Frame& f, float center, float out, float width, float lo, unsigned index,
               uint32_t seed)
    {
        const float l = center - .5f * width, r = center + .5f * width;
        const float rise = .25f * width;
        f.sleeve(metal, l - .049f, r + .049f, out - .16f, out, lo - .049f, lo + rise + .049f, 0x3c4143);
        print(f.at(l, out + .011f, lo), f.at(r, out + .011f, lo), rise, Fascia, index, seed);
    }
    void project(Mesh& metal, const Frame& f, float center, float lo, float width, bool logo, unsigned index,
                 uint32_t seed)
    {
        const float back = .71f, face = back + width, rise = width * (logo ? 1.f : 4.f);
        const float half = logo ? .089f : .109f;
        const unsigned dye = (seed & 2u) ? 0x67513f : 0x30414b;
        for (float level : {lo + .15f, lo + rise - .15f})
            f.sleeve(metal, center - .042f, center + .042f, -.14f, back, level - .044f, level + .044f,
                     0x394147);
        f.sleeve(metal, center - half, center + half, back - .04f, face + .04f, lo - .04f, lo + rise + .04f,
                 dye, Furniture::Enamel);
        // Both directions are typeset left-to-right. A mirrored back face
        // would reverse Hangul when approaching from the other end of the street.
        for (int side : {-1, 1})
        {
            float x = center + side * (half + .011f);
            print(f.at(x, side > 0 ? face : back, lo), f.at(x, side > 0 ? back : face, lo), rise,
                  logo ? Stamp : Blade, index, seed);
        }
        // A thin folded edge and a recessed white downlight.
        metal.quad(f.at(center - .024f, face + .045f, lo), f.at(center + .024f, face + .045f, lo),
                   f.at(center + .024f, face + .045f, lo + rise), f.at(center - .024f, face + .045f, lo + rise),
                   0xb7a780, 1, 1, float(Furniture::Metal));
        metal.quad(f.at(center - .051f, back + .047f, lo - .046f),
                   f.at(center + .051f, back + .047f, lo - .046f),
                   f.at(center + .051f, face - .047f, lo - .046f),
                   f.at(center - .051f, face - .047f, lo - .046f), 0xf7dcb3, 1, 1, -5);
    }
    template <typename Clear>
    bool tenant(Mesh& metal, Point a, Point b, float roof, unsigned type, uint32_t seed, bool space,
                Clear clear)
    {
        const float width = std::hypot(b.x - a.x, b.z - a.z);
        const float available = std::min(5.7f, roof - a.h - .37f);
        if (width < 4.16f || available < 1.13f)
            return false;
        const auto f = Frame::from(a, b, width);
        float plateWidth = std::min(width * .77f, 5.7f);
        const float above = .195f * width + .45f + .41f * ((seed >> 8) & 3);
        const bool secondary = space && (seed % 7u < 3u) && available > above + .25f * plateWidth + .11f;
        const unsigned tenant = (seed >> 17) & 15u;
        if (secondary)
            plate(metal, f, width * .5f, .15f, plateWidth, above, tenant, seed);
        if (!space || seed % 11u > 7u)
            return secondary;

        float depth = .76f + .07f * ((seed >> 20) & 3u);
        bool logo = (seed >> 12) % 5u == 0 || available < 4.f * depth + .45f;
        float lo = .36f + .23f * float((seed >> 2) & 3u);
        if (logo)
            depth = std::min(depth, available - .38f);
        lo = std::min(lo, available - depth * (logo ? 1.f : 4.f) - .05f);
        for (unsigned side : {0u, 1u})
        {
            float x = (((seed >> 10) ^ side) & 1u) ? .31f : width - .31f;
            bool room = true;
            for (float d : {.59f, 1.13f, .77f + depth})
            {
                Point p = f.at(x, d, 0);
                if (!clear(p))
                    room = false;
            }
            if (!room)
                continue;
            project(metal, f, x, lo, depth, logo, secondary && (seed & 128u) ? 16u + tenant : type, seed);
            return true;
        }
        return secondary;
    }
};
} // namespace Metro::StreetType
