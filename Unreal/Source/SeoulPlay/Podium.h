#pragma once
#include "Shopfront.h"

// Fill the unoccupied stretches on a long commercial frontage after the
// original shops and the Exit 11 arcade have claimed their openings. Keep
// original addresses stable for the staff, planar mirrors and photo quests.
namespace Metro::Podium
{
using StreetType::Collection;
using StreetType::Frame;
constexpr float approach = 42.f;
constexpr float foyer = 5.94f;
constexpr unsigned black = 0x243041;
constexpr unsigned alloys[] = {0xb89462, 0x488c93, 0xad874f, 0x9d6256, 0x7c9061, 0xa6acb4, 0xcb774f, 0x987055};
constexpr unsigned lights[] = {0xffda9b, 0xcdeaf4, 0xffedbd, 0xffdcbb, 0xfde2bd, 0xf2fffa, 0xffba80, 0xffe3b2};

struct Address
{
    Point a, b;
    unsigned type;
};

inline void lobby(Mesh& m, Collection& street, const Frame& f, float span, unsigned id, uint32_t seed,
                  float roof, bool poster)
{
    float edge = .5f * span;
    auto color = alloys[id];
    auto lit = lights[id];
    auto data = (unsigned(std::round(span * 16)) << 16) | (id << 8) | (seed & 255);
    auto face = [&](float l, float r, float distance, float bottom, float top, unsigned dye, float tag) {
        m.quad(f.at(l, distance, bottom), f.at(r, distance, bottom), f.at(r, distance, top),
               f.at(l, distance, top), dye, 1, 1, tag);
    };
    street.paint.quad(f.at(-edge, .104f, 0), f.at(edge, .104f, 0), f.at(edge, .104f, foyer),
                      f.at(-edge, .104f, foyer), data, 1, 1, float(StreetType::Lobby));
    // Paired folded columns. The kick plates are sunk into the low side of sloping streets.
    for (float sign : {-1.f, 1.f})
    {
        float u = sign * (edge - .108f);
        f.sleeve(m, u - .159f, u + .159f, -.031f, .294f, -.28f, foyer + .19f, black, Furniture::Stone);
        for (int k : {-1, 0, 1})
        {
            float x = u + k * .081f;
            face(x - .022f, x + .022f, .314f, -.22f, foyer + .144f, k ? color : lit,
                 k ? float(Furniture::Metal) : -5.f);
        }
        // The pull bars occupy the same plane as the brushed door rails.
        f.sleeve(m, sign * .137f - .016f, sign * .137f + .016f, .113f, .182f, .783f, 1.638f, color);
        f.sleeve(m, sign * 1.188f - .042f, sign * 1.188f + .042f, .083f, .167f, -.12f, 3.06f, black);
    }
    // A return above the door, copper drip edge and a suspended flush light.
    float projection = 1.19f + .16f * float(seed % 4);
    f.sleeve(m, -edge - .036f, edge + .036f, -.049f, projection, 3.052f, 3.168f, black);
    f.sleeve(m, -edge - .051f, edge + .051f, projection - .071f, projection + .036f, 3.093f, 3.211f, color);
    face(-edge, edge, projection + .048f, 3.109f, 3.123f, lit, -5);
    for (float d : {.277f, projection - .214f})
        m.quad(f.at(-edge + .173f, d, 3.041f), f.at(edge - .173f, d, 3.041f),
               f.at(edge - .173f, d + .074f, 3.041f), f.at(-edge + .173f, d + .074f, 3.041f), lit, 1, 1, -5);
    for (int j = -3; j <= 3; j++)
    {
        float x = j * (span - .47f) / 6.f;
        m.quad(f.at(x, .153f, 4.416f), f.at(x, projection - .252f, 3.162f), f.at(x, projection - .252f, 3.248f),
               f.at(x, .153f, 4.518f), color, 1, 1, float(Furniture::Metal));
    }
    float size = std::min(span * .697f, 5.78f);
    f.sleeve(m, -size * .5f - .04f, size * .5f + .04f, projection - .214f, projection - .11f, 3.23f,
             3.31f + size * .25f, black);
    street.print(f.at(-size * .5f, projection - .093f, 3.27f), f.at(size * .5f, projection - .093f, 3.27f),
                 size * .25f, StreetType::Tenant, id, seed);
    f.sleeve(m, -edge, edge, .02f, .388f, foyer - .055f, foyer + .169f, color);
    face(-edge + .053f, edge - .053f, .39f, foyer - .025f, foyer + .021f, lit, -5);
    // The limited-run street print sits above the cornice. Suppress it
    // on any edge that already carries a legacy billboard.
    if (poster && roof > 15.66f)
    {
        float width = std::min({3.14f, (roof - 6.72f) * .25f, span * .338f});
        float x = (seed & 32u ? -1 : 1) * (edge - width * .5f - .129f);
        float l = x - width * .5f, r = x + width * .5f;
        // Solar screens project up to 1.32 m. Hang this light box outside
        // the deepest blade, with a shaded return and recessed picture.
        constexpr float rail = 1.418f;
        f.sleeve(m, l - .056f, r + .056f, rail - .061f, rail, 6.256f, 6.368f + 4 * width, black);
        for (float y : {6.309f, 6.32f + 4 * width})
            f.sleeve(m, l - .056f, r + .056f, -.027f, rail - .043f, y - .057f, y + .057f, black);
        street.print(f.at(l, rail + .041f, 6.312f), f.at(r, rail + .041f, 6.312f), 4.f * width,
                     StreetType::Poster, id, seed);
        for (float u : {l - .037f, r + .037f})
            f.sleeve(m, u - .017f, u + .017f, rail - .013f, rail + .065f, 6.284f, 6.345f + 4 * width, color);
    }
}

struct Row
{
    Tile& tile;
    Mesh& rooms;
    Collection& street;
    Shopfront::Frontage map;
    std::vector<Address> doors;

    Row(Tile& t, Mesh& windows, Collection& paint)
        : tile(t), rooms(windows), street(paint), map(t, nullptr, approach)
    {
        doors.reserve(windows.vertices.size() / 8 + 64);
        for (size_t j = 0; j + 7 < windows.vertices.size(); j += 8)
        {
            const auto& a = windows.vertices[j];
            doors.push_back({a.p, windows.vertices[j + 1].p, (a.rgb >> 8) & 255});
        }
    }
    // Claim the full bay plus the space below its awning. Avoid entrances
    // on concave corners and grades that would bury a door handle.
    bool site(Frame& f, float span)
    {
        float lo = 1.e6f, hi = -1.e6f;
        for (float q : {-.5f, -.25f, 0.f, .25f, .5f})
        {
            auto p = f.at(q * span, .109f, 0);
            auto h = tile.sample(p.x, p.z);
            lo = std::min(lo, h);
            hi = std::max(hi, h);
        }
        if (hi - lo > .76f)
            return false;
        f.origin.h = lo - .046f;
        if (!map.approach(f, approach))
            return false;
        for (float q : {-.487f, 0.f, .487f})
            for (float d : {.675f, 1.76f})
            {
                auto p = f.at(q * span, d, 0);
                if (!map.pavement(p) || tile.sample(p.x, p.z) - lo > .83f)
                    return false;
            }
        return true;
    }
    unsigned vacancy(const Frame& f, unsigned start, unsigned count)
    {
        // Favour names that are not already in view across this crossroads.
        float furthest = -1.f;
        unsigned choice = start;
        std::array<float, 16> nearest{};
        nearest.fill(count == 8 ? 71.f * 71.f : 32.f * 32.f);
        for (const auto& address : doors)
        {
            unsigned code = address.type;
            if ((count == 8) != (code >= 16))
                continue;
            unsigned id = code % count;
            float x = f.origin.x - (address.a.x + address.b.x) * .5f;
            float z = f.origin.z - (address.a.z + address.b.z) * .5f;
            nearest[id] = std::min(nearest[id], x * x + z * z);
        }
        for (unsigned j = 0; j < count; j++)
        {
            unsigned id = (start + j * 5u) % count;
            if (nearest[id] > furthest)
            {
                furthest = nearest[id];
                choice = id;
            }
        }
        return choice;
    }
    void units(Frame wall, float l, float r, float top, unsigned sequence, bool billboard, bool& flagship)
    {
        const float width = r - l;
        if (width < 5.51f || width > 120.f)
            return;
        int bays = std::clamp(int(std::ceil(width / 9.32f)), 1, 13);
        while (bays > 1 && width / bays < 5.62f)
            --bays;
        float span = width / bays - .21f;
        if (span > 10.f)
            return;
        const unsigned focus = bays / 2;
        for (int i = 0; i < bays; i++)
        {
            unsigned part = (i + focus) % bays;
            auto seed = Collection::variation(tile.key, sequence, part + 37u);
            auto f = wall;
            f.origin = wall.at(l + (part + .5f) * width / bays, 0, 0);
            if (!site(f, span))
                continue;
            float rise = top - f.origin.h;
            if (rise < 5.38f)
                continue;
            Point a = f.at(-span * .5f, .117f, 3.12f), b = f.at(span * .5f, .117f, 3.12f);
            auto& m = tile.meshes[Solid];
            bool headquarters = rise >= 7.06f && !flagship;
            unsigned type = vacancy(f, seed, headquarters ? 8 : 16);
            if (headquarters)
            {
                lobby(m, street, f, span, type, seed, rise, !billboard && seed % 5u != 0u);
                flagship = true;
                type += 16;
            }
            else
            {
                Shopfront::append(rooms, m, a, b, span * .195f, type, seed);
                if (!billboard && rise > 7.18f && (part % 2 == 0))
                {
                    float x = (seed & 64 ? -1.f : 1.f) * (.5f * span - .4f);
                    street.project(m, f, x, 3.946f, .803f, seed % 3u != 2u || rise < 7.55f, type, seed);
                }
                if (rise > 6.12f)
                    f.sleeve(m, -span * .5f, span * .5f, .052f, .245f, 5.011f, 5.165f, alloys[(seed >> 12) & 7],
                             Furniture::Metal);
            }
            doors.push_back({a, b, type});
        }
    }
    void install(const Parcel& b)
    {
        if (Haeon::owns(tile.key, b.id) || (b.kind & 127) == 1 || b.h < 5.51f || b.h > 217.f || b.ring.size() < 3)
            return;
        double area = 0.;
        Point prev = b.ring.back();
        for (auto p : b.ring)
        {
            area += double(prev.x) * p.z - double(prev.z) * p.x;
            prev = p;
        }
        bool flagship = false;
        unsigned seq = b.id;
        std::vector<std::pair<float, float>> reserved;
        for (auto p : b.ring)
        {
            Point a = area > 0 ? p : prev, c = area > 0 ? prev : p;
            prev = p;
            ++seq;
            float length = std::hypot(a.x - c.x, a.z - c.z);
            if (length < 6.03f || length > 121.f)
                continue;
            auto wall = Frame::from(a, c, length);
            bool ad = length > 13.f && b.h > 19.f && seq % 4 && seq % 5 == 0;
            reserved.clear();
            for (auto& door : doors)
            {
                auto along = [&](Point q) { return (q.x - a.x) * wall.x + (q.z - a.z) * wall.z; };
                auto depth = [&](Point q) { return (q.z - a.z) * wall.x - (q.x - a.x) * wall.z; };
                float d = depth(door.a), e = depth(door.b);
                if (std::min(d, e) > 1.9f || std::max(d, e) < -.33f)
                    continue;
                float x = along(door.a), y = along(door.b);
                float l = std::min(x, y) - .46f, r = std::max(x, y) + .46f;
                if (l < length && r > 0)
                    reserved.emplace_back(l, r);
            }
            std::sort(reserved.begin(), reserved.end());
            float start = .262f;
            for (auto [l, r] : reserved)
            {
                units(wall, start, std::min(l, length - .262f), b.base + b.h, seq, ad, flagship);
                start = std::max(start, r);
            }
            units(wall, start, length - .262f, b.base + b.h, seq, ad, flagship);
        }
    }
};
inline void install(Tile& tile, Mesh& windows, Collection& street)
{
    bool arterial = std::any_of(tile.roads.begin(), tile.roads.end(), [](const Segment& road) {
        return road.kind < 16 && !(road.flags & 1) && road.half >= 4.8f;
    });
    if (!arterial)
        return;
    Row row(tile, windows, street);
    for (const auto& parcel : tile.buildings)
        row.install(parcel);
}
} // namespace Metro::Podium
