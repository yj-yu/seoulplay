#pragma once
#include "CastGeometry.h"

namespace SeoulCast
{
// One bind pose for tinted garments, shoes and hands in both renderers.
constexpr unsigned Tailored = 8;
constexpr unsigned Outfits = Tailored + 8;

// Four 128-pixel silk swatches below the first shoe. Pick once per
// wearer so the pattern follows the character between shots and LODs.
constexpr unsigned tieSilk(unsigned person)
{
    switch (person)
    {
    case 11:
    case 41:
    case 77:
    case 89:
        return 0;
    case 24:
    case 35:
    case 59:
    case 87:
        return 1;
    case 16:
    case 34:
    case 63:
    case 81:
        return 2;
    default:
        return 3;
    }
}

// Keep the denim folds and the twill seams while changing the wash. The
// shaders use the two patterns' measured neutral reflectance.
constexpr unsigned trouserColor(unsigned person)
{
    constexpr unsigned indigo = 0x3d5973, slate = 0x363e48, ash = 0x666565, russet = 0x6b5240;
    constexpr unsigned khaki = 0x877a63, ink = 0x262a30, faded = 0x5b7183, olive = 0x414938;
    constexpr unsigned wash[] = {slate, 0,      ink,   olive,  faded, russet, ink,    slate, olive, khaki,
                                 0,     indigo, ink,   slate,  0,     ash,    russet, 0,     slate, indigo,
                                 ink,   0,      khaki, faded,  ink,   slate,  ash,    faded, 0,     slate,
                                 olive, 0,      0,     russet, 0,     olive,  0,      0,     0,     0,
                                 0,     indigo, 0,     khaki,  ink,   indigo, olive};
    static_assert(std::size(wash) == Last - Commuter + 1);
    return person >= Commuter && person <= Last ? wash[person - Commuter] : 0;
}
enum class Kit : unsigned
{
    None,
    Pass,
    Camera,
    Apron,
    Pack,
    Sling,
    Guide
};
constexpr unsigned Sections = Outfits * (1 + unsigned(Kit::Guide));

constexpr unsigned section(unsigned base, Kit item)
{
    return base + Outfits * unsigned(item);
}

constexpr Kit serviceFor(unsigned person)
{
    switch (person)
    {
    case 64:
    case 12:
    case 16:
    case Client + 1:
    case 73:
    case 91:
        return Kit::Camera;
    case 15:
    case 18:
    case 21:
    case 27:
    case 32:
    case Client + 4:
    case 74:
    case 82:
    case 83:
        return Kit::Apron;
    case 50:
    case 56:
    case 59:
    case 66:
    case 10:
    case 11:
    case 14:
    case 22:
    case 23:
    case 24:
    case 26:
    case 30:
    case 31:
    case Client + 2:
    case Client + 7:
    case Shelter:
    case 77:
    case 80:
    case 81:
    case 85:
    case 87:
    case 88:
    case 94:
        return Kit::Pass;
    case 49:
    case 55:
    case 62:
    case 68:
    case 72:
    case 29:
    case 78:
    case 90:
        return Kit::Pack;
    case 51:
    case 54:
    case 60:
    case 63:
    case 70:
    case 76:
    case 86:
    case 92:
    case 95:
        return Kit::Sling;
    case 93:
        return Kit::Guide;
    default:
        return Kit::None;
    }
}
constexpr unsigned streetColor(unsigned seed)
{
    // Charcoal coats and stone, denim, olive and rust accents.
    constexpr unsigned palette[] = {0x393940, 0x273542, 0x444e46, 0xbdada1, 0x557578, 0x394e70,
                                    0xa77547, 0xb4babb, 0x6a5044, 0x604756, 0x883944, 0x202730,
                                    0x53647b, 0x28272f, 0x565f5b, 0x666871, 0x905134, 0x353942};
    return palette[(seed >> 9) % std::size(palette)];
}
constexpr unsigned JointCount = 12;
constexpr std::array<Point, JointCount> pivots = {{{},
                                                   {0, 0, .994f},
                                                   {0, -.092f, .946f},
                                                   {.012f, -.092f, .514f},
                                                   {-.007f, -.092f, .099f},
                                                   {.01f, -.211f, 1.39f},
                                                   {.006f, -.216f, 1.128f},
                                                   {0, .092f, .946f},
                                                   {.012f, .092f, .514f},
                                                   {-.007f, .092f, .099f},
                                                   {.01f, .211f, 1.39f},
                                                   {.006f, .216f, 1.128f}}};

// A stable silhouette per contact. Include the selected cut for the player,
// as the original five cuts also select a different facial sculpt.
constexpr unsigned outfitFor(unsigned person, int equipped = 0)
{
    constexpr unsigned byKey[] = {0, 3,  6,  1,  2, 4,  5,  7,  4,  2, 1,  2,  3,  5,  0, 7,  1,  2,
                                  5, 1,  4,  3,  6, 5,  2,  0,  1,  1, 1,  0,  4,  1,  7, 0,  4,  3,
                                  0, 3,  3,  2,  8, 7,  11, 12, 14, 9, 12, 15, 10, 13, 6, 15, 8,  13,
                                  7, 14, 11, 2,  9, 10, 12, 3,  15, 9, 13, 14, 11, 9,  6, 12, 15, 4,
                                  7, 15, 5,  10, 2, 7,  6,  5,  6,  9, 3,  8,  13, 14, 11};
    static_assert(std::size(byKey) == Last - 8);
    if (person < 9 || person > Last)
        return 0;
    unsigned base = byKey[person - 9];
    if (person >= Player && person < Client)
    {
        constexpr unsigned coats[] = {0, 2, 4, 6};
        return coats[std::clamp(equipped, 0, 3)] + base;
    }
    return base;
}

struct Transform
{
    Point axisX{1, 0, 0}, axisY{0, 1, 0}, axisZ{0, 0, 1}, offset;
    Point dir(Point v) const
    {
        Point p = axisX * v.x;
        p += axisY * v.y;
        p += axisZ * v.z;
        return p;
    }
    Point apply(Point v) const
    {
        v = dir(v);
        v += offset;
        return v;
    }
};
// The palm and five independent three-segment chains on each side.
// Keep the twelve body pivots first for garments, attachments and robots.
constexpr unsigned HandJoints = 16;
constexpr unsigned SkinJoints = JointCount + 2 * HandJoints;
constexpr unsigned wrist(unsigned side)
{
    return JointCount + HandJoints * side;
}
using Palette = std::array<Transform, SkinJoints>;
struct HandRig
{
    std::array<Point, HandJoints> pivot[2];
    bool read(Art::Cursor& c)
    {
        for (unsigned side = 0; side < 2; ++side)
            for (auto& point : pivot[side])
            {
                std::array<int16_t, 3> p;
                if (!c.take(p))
                    return false;
                point = Point{float(p[0]), float(p[1]), float(p[2])} * (1.f / 16000.f);
                float outward = side ? point.y : -point.y;
                if (std::abs(point.x) > .1f || outward < .12f || outward > .30f || point.z < .65f ||
                    point.z > .9f)
                    return false;
            }
        return true;
    }
};

struct ClothVertex
{
    int16_t p[3], n[3];
    uint16_t u, v;
    uint8_t joints[4], weights[4], type, occlusion, dye, reserved;
    Point position() const { return Point{float(p[0]), float(p[1]), float(p[2])} * (1.f / 16000.f); }
    Point normal() const { return Point{float(n[0]), float(n[1]), float(n[2])} * (1.f / 32767.f); }
    Vertex skin(const Palette& bones) const
    {
        Vertex out;
        const auto rest = position(), face = normal();
        for (int i = 0; i < 4 && weights[i]; ++i)
        {
            const auto& bone = bones[joints[i]];
            float w = weights[i] / 255.f;
            out.p += bone.apply(rest) * w;
            out.normal += bone.dir(face) * w;
        }
        out.u = u / 65535.f;
        out.v = v / 65535.f;
        out.normal = out.normal.unit();
        out.kind = type;
        out.ambient = occlusion / 255.f;
        return out;
    }
};
static_assert(sizeof(ClothVertex) == 28);

struct Outfit
{
    std::vector<ClothVertex> vertices;
    std::vector<uint16_t> detail, street;
};

struct Wardrobe
{
    std::array<Outfit, Sections> sets;
    std::array<HandRig, 2> hands;
    bool load(std::span<const uint8_t> bytes)
    {
        Art::Cursor c{bytes};
        uint32_t id{}, count{};
        if (!c.take(id) || id != 0x33575053u || !c.take(count) || count != Sections)
            return false;
        Wardrobe next;
        for (unsigned i = 0; i < count; ++i)
        {
            struct Counts
            {
                uint32_t key, verts, detail, street;
            } header{};
            if (!c.take(header) || header.key != i || header.verts < 3 || header.verts > 65535 ||
                !header.detail || header.detail > 9 * header.verts || header.detail % 3 || !header.street ||
                header.street > header.detail || header.street % 3)
                return false;
            auto& item = next.sets[i];
            if (!c.read(item.vertices, header.verts) || !c.read(item.detail, header.detail) ||
                !c.read(item.street, header.street))
                return false;
            for (const auto& v : item.vertices)
            {
                int weight = 0;
                const bool trim = i >= Tailored && (v.type == 5 || v.type == 7);
                const bool garment = v.type <= 3 || v.type == 8 || trim;
                const bool accessory = v.type >= 4 && v.type <= 7;
                if (v.reserved || !(i < Outfits ? garment : accessory))
                    return false;
                for (int k = 0; k < 4; ++k)
                {
                    const unsigned side = v.p[1] > 0;
                    const unsigned joint = v.joints[k];
                    if (joint >= SkinJoints || (k > 0 && !v.weights[k - 1] && v.weights[k]))
                        return false;
                    if (joint >= JointCount &&
                        (v.type != 2 || joint < wrist(side) || joint >= wrist(side) + HandJoints))
                        return false;
                    weight += v.weights[k];
                }
                if (weight != 255)
                    return false;
            }
            for (auto indices : {&item.detail, &item.street})
                for (auto index : *indices)
                    if (index >= header.verts)
                        return false;
        }
        for (auto& hand : next.hands)
            if (!hand.read(c))
                return false;
        if (!c.data.empty())
            return false;
        *this = std::move(next);
        return true;
    }
};
} // namespace SeoulCast
