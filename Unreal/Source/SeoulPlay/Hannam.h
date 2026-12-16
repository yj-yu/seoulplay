#pragma once
#include "Spire.h"

// 2035 addition to the existing Hannam crossing. The deck survey gives
// the alignment and the level of the unmodified racing surface.
// Keep all the bearings and cable shoes outside both existing parapets.
// A whole arch belongs to its midpoint tile, including the two end cuts.
namespace Metro::Hannam
{
struct Station
{
    float t, u, h; // chainage northbound, distance to the right, above deck
    Station operator+(Station b) const { return {t + b.t, u + b.u, h + b.h}; }
    Station operator-(Station b) const { return {t - b.t, u - b.u, h - b.h}; }
    Station operator*(float v) const { return {t * v, u * v, h * v}; }
    Station cross(Station b) const { return {u * b.h - h * b.u, h * b.t - t * b.h, t * b.u - u * b.t}; }
    Station unit() const { return *this * (1.f / std::sqrt(t * t + u * u + h * h)); }
    Point world() const
    {
        float y = u - 6.018f + .00169f * t;
        return {3266.80f - .59579375f * t + .80313748f * y, 4595.70f - .80313748f * t - .59579375f * y,
                17.85f + h};
    }
};
struct Span
{
    float begin, end, rise;
    int bays;
    Key owner() const
    {
        auto p = Station{(begin + end) * .5f, 0, 0}.world();
        return tileOf({p.x, -p.z});
    }
    Station spring(float s, float side) const
    {
        // The feet stand almost vertical in section. Roll the two ribs
        // together at the crown, leaving an open strip of sky between.
        float lift = 4 * s * (1 - s);
        return {begin + (end - begin) * s, side * (21.35f - 10.2f * lift * lift), 1.7f + rise * lift};
    }
};
constexpr Span spans[] = {{12, 194, 39, 20}, {194, 426, 53, 26}, {426, 608, 39, 20}};

struct Steel
{
    using Trim = Architecture::Envelope;
    static constexpr uint32_t tag = 14u << 24;
    static constexpr uint32_t chalk = 0xedece1, shade = 0x95a6b4, inside = 0x445368, gold = 0xeaa462,
                              lamp = 0xffdfaa;
    Tile& tile;
    Point local(Station s) const
    {
        auto p = s.world();
        return {p.x - tile.east, p.z - tile.south, p.h};
    }
    void plate(Station a, Station b, Station c, Station d, uint32_t paint,
               Trim::Surface trim = Trim::Aluminium) const
    {
        tile.meshes[Solid].quad(local(a), local(b), local(c), local(d), tag | paint, 0, 0, float(trim));
    }
    void block(Station p, float length, float width, float height, uint32_t paint, Trim::Surface trim) const
    {
        Station x{length * .5f, 0, 0}, y{0, width * .5f, 0}, z{0, 0, height * .5f};
        auto a = p - x - y - z, b = a + x * 2, c = b + y * 2, d = a + y * 2;
        z = z * 2;
        plate(d, c, b, a, paint, trim);
        plate(a + z, b + z, c + z, d + z, paint, trim);
        for (auto end : {std::pair{a, b}, std::pair{b, c}, std::pair{c, d}, std::pair{d, a}})
            plate(end.first, end.second, end.second + z, end.first + z, paint, trim);
    }
    // Octagonal locked-coil hangers with larger swaged ends. The joints
    // end inside the plates, so there is no cap under another metal face.
    void tendon(Station a, Station b, float radius, uint32_t tint, bool socket = false) const
    {
        auto axis = (b - a).unit();
        Station x = axis.cross({1, 0, 0}).unit(), y = axis.cross(x);
        auto extrude = [&](Station from, Station to, float r, float end, uint32_t paint, Trim::Surface trim) {
            Station left = x;
            for (int i = 1; i <= 8; ++i)
            {
                float angle = i * Trim::tau / 8;
                Station right = x * std::cos(angle) + y * std::sin(angle);
                plate(from + left * r, from + right * r, to + right * end, to + left * end, paint, trim);
                left = right;
            }
        };
        extrude(a, b, radius, radius, tint, Trim::Aluminium);
        if (socket)
        {
            extrude(a, a + axis * 1.21f, .26f, radius, inside, Trim::Recess);
            extrude(b - axis * 1.32f, b, radius, .24f, gold, Trim::Brass);
        }
    }
    void rib(const Span& span, float side) const
    {
        // Swept folded steel box. Faceted arrises catch a thin glint at
        // sunset. The light is let into the soffit between the two lips.
        struct Fold
        {
            float u, h;
            uint32_t color;
            Trim::Surface finish;
        };
        constexpr Fold profile[] = {
            {-.80f, -1.20f, shade, Trim::Aluminium}, {-.56f, -1.38f, gold, Trim::Brass},
            {-.34f, -1.38f, inside, Trim::Recess},   {-.25f, -1.27f, lamp, Trim::Guide},
            {.25f, -1.27f, inside, Trim::Recess},    {.34f, -1.38f, gold, Trim::Brass},
            {.56f, -1.38f, shade, Trim::Aluminium},  {.80f, -1.20f, chalk, Trim::Porcelain},
            {.94f, -.58f, gold, Trim::Brass},        {.94f, -.41f, inside, Trim::Recess},
            {.81f, -.34f, shade, Trim::Enamel},      {.81f, .58f, shade, Trim::Aluminium},
            {1.02f, .75f, chalk, Trim::Porcelain},   {1.02f, 1.16f, chalk, Trim::Aluminium},
            {.79f, 1.35f, chalk, Trim::Porcelain},   {-.79f, 1.35f, chalk, Trim::Aluminium},
            {-1.02f, 1.16f, chalk, Trim::Porcelain}, {-1.02f, .75f, shade, Trim::Aluminium},
            {-.81f, .58f, shade, Trim::Enamel},      {-.81f, -.34f, inside, Trim::Recess},
            {-.94f, -.41f, gold, Trim::Brass},       {-.94f, -.58f, chalk, Trim::Porcelain}};
        std::array<Station, std::size(profile)> last{}, ring{};
        int slices = span.bays * 5;
        for (int i = 0; i <= slices; ++i)
        {
            float s = float(i) / slices;
            auto p = span.spring(s, side);
            float slope = 4 * span.rise * (1 - 2 * s) / (span.end - span.begin);
            auto up = Station{-slope, 0, 1}.unit();
            float scale = 1.24f - .35f * s * (1 - s) * 4;
            for (size_t j = 0; j < ring.size(); ++j)
            {
                auto& k = profile[j];
                ring[j] = p + (up * k.h + Station{0, k.u, 0}) * scale;
            }
            if (i)
                for (size_t j = 0; j < ring.size(); ++j)
                {
                    auto k = (j + 1) % ring.size();
                    plate(last[j], last[k], ring[k], ring[j], profile[j].color, profile[j].finish);
                }
            if (!i || i == slices)
            {
                auto& m = tile.meshes[Solid];
                auto hub = m.add(local(p), tag | shade, float(Trim::Enamel));
                for (auto v : ring)
                    m.add(local(v), tag | shade, float(Trim::Enamel));
                for (uint32_t j = 0; j < ring.size(); ++j)
                {
                    auto l = hub + 1 + j, r = hub + 1 + uint32_t((j + 1) % ring.size());
                    m.tri(hub, i ? l : r, i ? r : l);
                }
            }
            last = ring;
        }
    }
    void hang(const Span& span, float side) const
    {
        float length = span.end - span.begin;
        // One continuous side girder. The lower lip laps the deck slab.
        float mid = (span.begin + span.end) * .5f;
        block({mid, side * 20.72f, -.84f}, length, 3.94f, 1.48f, shade, Trim::Enamel);
        block({mid, side * 21.03f, .04f}, length, 3.56f, .37f, inside, Trim::Recess);
        block({mid, side * 22.67f, -.39f}, length, .18f, .28f, lamp, Trim::Guide);
        for (int i = 0; i < 2; ++i)
        {
            if (i && span.end != spans[2].end)
                continue;
            float t = i ? span.end : span.begin;
            block({t, side * 21.36f, -1.43f}, 9, 4.65f, 2.12f, shade, Trim::Porcelain);
            block({t, side * 21.36f, .34f}, 7.8f, 4, 1.54f, inside, Trim::Recess);
            block({t, side * 21.36f, 1.24f}, 6.8f, 3.69f, .26f, gold, Trim::Brass);
            block({t, side * 21.36f, 1.83f}, 6.17f, 3.28f, .92f, shade, Trim::Aluminium);
        }
        for (int i = 1; i < span.bays; ++i)
        {
            auto root = Station{span.begin + length * i / span.bays, side * 21.965f, .61f};
            block(root, 1.62f, 1.36f, .86f, shade, Trim::Aluminium);
            block(root + Station{0, 0, .49f}, 1.43f, 1.22f, .21f, gold, Trim::Brass);
            // Two offset planes let the crossed cables pass in elevation.
            for (float hand : {-1.f, 1.f})
            {
                float offset = .69f * std::min({1.f, i * .5f, (span.bays - i) * .5f});
                Station eye = span.spring((i + hand * offset) / span.bays, side);
                auto gap = Station{.26f * hand, .31f * hand, 0};
                tendon(root + gap, eye + gap, .083f, 0xcdd6de, true);
            }
        }
    }
    void tie(const Span& span, float s) const
    {
        Station a = span.spring(s, -1), b = span.spring(s, 1);
        // A bowed transverse tie is supported by four raking struts.
        auto at = [&](float u) { return a + (b - a) * u + Station{0, 0, 2.57f * 4 * u * (1 - u)}; };
        for (float side : {-1.f, 1.f})
            for (float delta : {-.061f, .061f})
                tendon(span.spring(s + delta, side), at(.5f + side * .22f), .26f, 0xcadbdf);
        for (int j = 0; j < 24; ++j)
        {
            auto p = at(j / 24.f), q = at((j + 1) / 24.f);
            Station x{.47f, 0, 0}, z{0, 0, .49f};
            plate(p + x + z, q + x + z, q - x + z, p - x + z, chalk);
            for (float hand : {-1.f, 1.f})
            {
                auto edge = x * hand;
                auto from = hand > 0 ? p : q, to = hand > 0 ? q : p;
                plate(from + edge - z, to + edge - z, to + edge + z, from + edge + z, chalk, Trim::Porcelain);
                plate(to + edge - z, from + edge - z, from + edge * .63f - z * 1.38f,
                      to + edge * .63f - z * 1.38f, gold, Trim::Brass);
            }
            plate(p - x * .63f - z * 1.38f, q - x * .63f - z * 1.38f, q + x * .63f - z * 1.38f,
                  p + x * .63f - z * 1.38f, lamp, Trim::Guide);
        }
        for (float u : {.19f, .81f})
            tile.bulbs.push_back(local(at(u) - Station{0, 0, .76f}));
    }
};
inline void finish(Tile& tile)
{
    for (auto span : spans)
        if (tile.key == span.owner())
        {
            Steel shop{tile};
            for (float side : {-1.f, 1.f})
            {
                shop.rib(span, side);
                shop.hang(span, side);
            }
            for (float s : {.136f, .32f, .5f, .68f, .864f})
                shop.tie(span, s);
        }
}
// Horizon pass uses absolute metres and the same tile ownership rule.
// At kilometre scale one soffit and two side faces replace the folded
// profile. The shared spring line keeps the crown still on a tile swap.
inline void silhouette(Key key, Mesh& horizon, float& top)
{
    for (const auto& span : spans)
    {
        if (key != span.owner())
            continue;
        auto skin = [&](Station a, Station b, Station c, Station d, uint32_t paint) {
            horizon.quad(a.world(), b.world(), c.world(), d.world(), Steel::tag | paint, 0, 0, -10.f);
            top = std::max({top, a.world().h, b.world().h, c.world().h, d.world().h});
        };
        for (float side : {-1.f, 1.f})
        {
            constexpr Station z{0, 0, 1.2f}, y{0, .89f, 0};
            for (int i = 0; i < span.bays; ++i)
            {
                auto a = span.spring(float(i) / span.bays, side),
                     b = span.spring(float(i + 1) / span.bays, side);
                skin(a - y - z, b - y - z, b - y + z, a - y + z, Steel::chalk);
                skin(a + y + z, b + y + z, b + y - z, a + y - z, Steel::chalk);
                skin(a - y + z, b - y + z, b + y + z, a + y + z, Steel::chalk);
                skin(a + y - z, b + y - z, b - y - z, a - y - z, Steel::lamp);
                if (i && i % 2 == 0)
                {
                    Station dx{.195f, 0, 0}, anchor{a.t, side * 21.965f, .16f};
                    skin(anchor - dx, anchor + dx, a + dx, a - dx, Steel::shade);
                }
            }
            Station edge{span.begin, side * 22.67f, -.39f}, other{span.end, edge.u, edge.h};
            Station lip{0, 0, .42f};
            skin(edge - lip, other - lip, other + lip, edge + lip, Steel::lamp);
        }
        for (float s : {.136f, .32f, .5f, .68f, .864f})
        {
            auto a = span.spring(s, -1), b = span.spring(s, 1);
            auto m = (a + b) * .5f + Station{0, 0, 2.57f};
            Station height{0, 0, .59f};
            skin(a - height, m - height, m + height, a + height, Steel::lamp);
            skin(m - height, b - height, b + height, m + height, Steel::lamp);
        }
    }
}
} // namespace Metro::Hannam
