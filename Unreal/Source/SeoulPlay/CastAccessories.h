#pragma once
#include "CastGeometry.h"

// Equipment.bin record order. The appearance keys are shared across the two
// renderers and never used to index a profile or change a resident's story.
namespace SeoulCast
{
enum class Prop : unsigned
{
    Specs,
    Round,
    Lens,
    Phones,
    Helmet,
    SlimHelmet,
    Backpack,
    HikingPack,
    BotHead,
    BotBody,
    BotID03,
    BotID07,
    BotCargo,
    BotHipL,
    BotKneeL,
    BotBootL,
    BotArmL,
    BotHandL,
    BotHipR,
    BotKneeR,
    BotBootR,
    BotArmR,
    BotHandR,
    Canopy,
    MarketBag,
    Case,
    Satchel,
    Survey,
    Handset,
    None
};

// The same rest-space transform holds the frames, pads, ear cups and
// their shadows. Measure the actual fitted face once, before any expressions.
struct HeadgearFit
{
    Point axis{1, 0, 0}, up{0, 0, 1}, origin{};
    float width = 1, height = 1;
    Point place(Point v) const { return origin + axis * v.x + Point{0, v.y * width, 0} + up * (v.z * height); }
    Point normal(Point v) const { return (axis * v.x + Point{0, v.y / width, 0} + up * (v.z / height)).unit(); }

    static HeadgearFit measure(const Surface& surface, const Actor& actor, Prop item)
    {
        if (actor.head.size() != surface.corners.size() || actor.head.empty())
            return {};

        // Probe the sides just forward of the ears, then the left and right
        // sides of the bridge at pad height. Ray and query coordinates are
        // interchanged on the second pass. Units are metres in both planes.
        const auto profile = Contours::forPerson(actor.look.id);
        auto probe = [&](bool bridge, float across, float level) {
            std::array<float, 2> depth{};
            auto vertex = [&](uint16_t i) {
                auto p = actor.head[i].point();
                // The ears stay at their packed anchors. Probe the new
                // bridge profile so both pads retain light compression.
                if (bridge)
                    profile.sculpt(p.x, p.y, p.z);
                return bridge ? p : Point{p.y, p.x, p.z};
            };
            for (size_t i = 0; i < surface.detail.size(); i += 3)
            {
                if (surface.corners[surface.detail[i]].kind != Skin)
                    continue;
                auto a = vertex(surface.detail[i]);
                auto b = vertex(surface.detail[i + 1]);
                auto c = vertex(surface.detail[i + 2]);
                if (level > std::max({a.z, b.z, c.z}) || level < std::min({a.z, b.z, c.z}))
                    continue;
                auto d = b - a, e = c - a;
                const float area = d.y * e.z - d.z * e.y;
                if (std::abs(area) < 1.e-11f)
                    continue;
                for (int side = 0; side < 2; ++side)
                {
                    const float sign = side ? 1.f : -1.f;
                    const float y = (bridge ? sign * across : across) - a.y;
                    const float z = level - a.z;
                    const float u = (y * e.z - z * e.y) / area, v = (d.y * z - d.z * y) / area;
                    if (u < 0 || v < 0 || u + v > 1)
                        continue;
                    const float x = a.x + u * d.x + v * e.x;
                    depth[side] = std::max(depth[side], bridge ? x : sign * x);
                }
            }
            return depth;
        };
        HeadgearFit fit;
        if (item == Prop::Phones)
        {
            // Seat the front of each cushion against the temple. Sample
            // the cut only under the band, leaving rear knots out of it.
            const auto sides = probe(false, .034f, .017f);
            fit.width = std::clamp((sides[0] + sides[1]) * .5f / .076f, .93f, 1.06f);
            float crown = .154f;
            for (const auto& strand : actor.hair)
            {
                auto p = strand.point();
                if (std::abs(p.x + .008f) < .012f && std::abs(p.y) < .024f)
                    crown = std::max(crown, p.z);
            }
            // Scale around the ear, with two millimetres of compression.
            fit.height = std::clamp((crown - .020f) / .149f, .91f, 1.08f);
            fit.origin.z = .018f * (1.f - fit.height);
            return fit;
        }

        const auto ears = probe(false, .018f, .0415f);
        fit.width = std::clamp((std::max(ears[0], ears[1]) + .00135f) / .0795f, .95f, 1.081f);
        // The contact lies on the lower, inner quadrant of each silicone
        // pad. At this pitch its surface is 10.1 mm behind the lens rim.
        const auto pads = probe(true, .00828f * fit.width, .02776f);
        const float rim = std::clamp(.5f * (pads[0] + pads[1]) + .00961f, .1005f, .114f);
        // A slight pantoscopic tilt keeps the lower lens toward the cheek.
        const float pitch = .044f;
        const float c = std::cos(pitch), s = std::sin(pitch);
        fit.axis = {c, 0, -s};
        fit.up = {s, 0, c};
        fit.origin = Point{rim, 0, .0326f} - fit.axis * .110f - fit.up * .0345f;
        return fit;
    }
};

constexpr Prop headgear(unsigned key)
{
    switch (key)
    {
    case 52:
    case 59:
    case 71:
    case 9:
    case 30:
    case Client + 2:
    case 74:
    case 85:
    case 89:
        return Prop::Specs;
    case 54:
    case 62:
    case 13:
    case 16:
    case 32:
    case Client:
    case 79:
    case 82:
    case 88:
    case 94:
        return Prop::Round;
    case 53:
    case 64:
    case 11:
    case 23:
    case Shelter + 1:
    case 77:
    case 81:
    case 86:
        return Prop::Lens;
    case 50:
    case 57:
    case 70:
    case 19:
    case 28:
    case Client + 3:
    case Client + 5:
    case 76:
    case 92:
        return Prop::Phones;
    case 26:
        return Prop::Helmet;
    case 33:
        return Prop::SlimHelmet;
    default:
        return Prop::None;
    }
}
} // namespace SeoulCast
