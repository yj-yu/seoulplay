// Included inside Metro, after Parcel. Keep the surveyed ring and collision
// volume intact. These are cladding and rooftop plant screens.
namespace Elevation
{
enum Finish
{
    Tide,
    Bronze,
    Graphite,
    Porcelain,
    Foundry,
    Clay,
    Maison
};

struct Plan
{
    Finish finish;
    unsigned variant;

    static Plan choose(Key key, const Parcel& plot, bool glass)
    {
        // IDs restart at tile edges. A plan must survive streaming in either order.
        uint32_t s = uint32_t(key.first) * 0x1f1f1f1fu ^ uint32_t(key.second) * 0x37f9abcdu ^
                     uint32_t(plot.id) * 0x9e3779b9u;
        s = (s ^ (s >> 16)) * 0x7feb352du;
        s ^= s >> 15;
        const bool residential = (plot.kind & 127) == 1;
        Finish f = Maison;
        if (!residential)
        {
            if (!glass)
                f = plot.h < 14 && s % 4 ? Clay : Maison;
            else if (plot.h >= 23)
                f = Finish(s % (plot.h >= 80 ? 4 : 5));
            else
            {
                constexpr Finish retail[] = {Bronze, Porcelain, Foundry, Foundry};
                f = retail[s % 4];
            }
        }
        // The public art building and the adjoining hotel at Exit 11.
        if (key == Key{8, 15} && plot.id == 97)
            f = Tide;
        if (key == Key{8, 15} && plot.id == 98)
            f = Bronze;
        return {f, (s >> 6) & 31u};
    }

    // Tags 0..15 belong to unmarked surfaces, inlay and the surveyed
    // landmarks. Each finish has 32 independent tenancy and light schedules.
    unsigned tag() const { return 16u + 32u * unsigned(finish) + variant; }
    uint32_t paint() const
    {
        constexpr uint32_t colors[][2] = {{0x9ac6c6, 0x99b4c6}, {0xd9b08b, 0xd9bb9d}, {0x96a6bb, 0x97a3ab},
                                          {0xf1ede2, 0xdce6ef}, {0xd79678, 0xd99b7d}, {0xcc8463, 0x944e41},
                                          {0xe9e3d2, 0xcfcfc5}};
        return (tag() << 24) | colors[finish][variant & 1u];
    }

    void crown(Mesh& m, Point a, Point b, float length, float out, float height, int bays) const
    {
        if (height < 31 || length < 8 || length > 115 || finish > Foundry)
            return;
        const float dx = (b.x - a.x) / length, dz = (b.z - a.z) / length;
        auto at = [&](float u, float offset, float rise) {
            return Point{a.x + dx * u - dz * offset * out, a.z + dz * u + dx * offset * out, a.h + rise};
        };
        auto front = [&](float l, float r, float offset, float low, float high, uint32_t color,
                         bool light = false) {
            m.quad(at(l, offset, low), at(r, offset, low), at(r, offset, high), at(l, offset, high), color, 1,
                   1, light ? -8.f : 0.f);
        };
        constexpr uint32_t trim[] = {0x85afa9, 0xbc9467, 0x687681, 0xd3cfc1, 0x964e38};
        constexpr uint32_t led[] = {0x71bdb5, 0xffc783, 0xafcadf, 0xffe4b8, 0xfeb482};
        // Cap the wind screen with a shaded metal return. The light is
        // recessed below it, hidden from the roof and visible at street level.
        const float lip = finish == Bronze ? 1.15f : finish == Graphite ? 1.85f : .68f;
        const uint32_t alloy = trim[finish];
        front(0, length, .07f, -.13f, lip, 0x293642);
        front(0, length, .34f, lip - .18f, lip + .076f, alloy);
        m.quad(at(0, .07f, lip + .076f), at(length, .07f, lip + .076f), at(length, .34f, lip + .076f),
               at(0, .34f, lip + .076f), alloy);
        if (finish < Porcelain && height > 39)
            front(0, length, .126f, lip - .39f, lip - .215f, led[finish], true);
        if (bays < 4 || finish == Porcelain || finish == Foundry)
            return;
        // Vertical solar baffles at actual bay joints. On taller towers
        // reserve the edges for the existing folded corner vanes.
        const int stride = finish == Bronze ? 2 : finish == Tide ? 3 : 4;
        const int count = std::min(7, 1 + (bays - 4) / stride);
        for (int i = 0; i < count; i++)
        {
            int slot = (bays - (count - 1) * stride) / 2 + i * stride;
            float x = length * float(slot) / bays;
            float taper = count > 1 ? 1.f - std::abs(float(i * 2) / float(count - 1) - 1.f) : 1.f;
            float extent = finish == Bronze ? .56f : .79f + .43f * taper;
            float width = finish == Graphite ? .39f : finish == Bronze ? .18f : .122f;
            float foot = std::max(9.9f - height, -3.3f * std::floor((height - 8.4f) / 3.3f));
            float top = lip + (finish == Bronze ? .26f : (.6f + 3.1f * taper) * std::min(1.f, height / 85.f));
            for (float u : {x - width, x + width})
                m.quad(at(u, 0, foot - 1.6f), at(u, extent, foot), at(u, extent, top), at(u, 0, top - .31f),
                       0x38444b);
            front(x - width, x + width, extent, foot, top, alloy);
            m.quad(at(x - width, 0, top - .31f), at(x + width, 0, top - .31f), at(x + width, extent, top),
                   at(x - width, extent, top), alloy);
            if (height > 49 && finish != Bronze)
                front(x - width * .53f, x + width * .53f, extent + .028f, top - 4.5f - taper * 6.6f, top,
                      led[finish], true);
        }
    }
};
} // namespace Elevation
