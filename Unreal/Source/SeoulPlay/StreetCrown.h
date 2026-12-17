#pragma once
#include "Metro.h"

// A near-field crown. Each tree has its own deterministic stream, so
// approaching a tree from another tile cannot change its neighbours.
// Positions below are metres in the tile's local east, south, up frame.
namespace Metro::Arbor
{
struct Crown
{
    struct Tip
    {
        float x, z, h;
        Tip operator+(Tip a) const { return {x + a.x, z + a.z, h + a.h}; }
        Tip operator-(Tip a) const { return {x - a.x, z - a.z, h - a.h}; }
        Tip operator*(float k) const { return {x * k, z * k, h * k}; }
        Tip cross(Tip a) const { return {z * a.h - h * a.z, h * a.x - x * a.h, x * a.z - z * a.x}; }
        Tip unit() const { return *this * (1.f / std::sqrt(std::max(x * x + z * z + h * h, 1.e-12f))); }
        static Tip from(Point p) { return {p.x, p.z, p.h}; }
    };
    struct Node
    {
        Tip at;
        float flex;
    };
    const Tree& tree;
    Mesh& blades;
    uint32_t state;
    const int species;
    float scale;
    static constexpr Tip up{0, 0, 1};
    static constexpr float grain = 2.f, lamina = 4.f;
    static constexpr int leaders = 4, laterals = 3, shoots = 4;

    Crown(const Tree& t, Mesh& m)
        : tree(t), blades(m), state(uint32_t(t.phase * 567301.f) ^ uint32_t(t.height * 19731.f)),
          species(int(t.atlas * 4)), scale(t.height)
    {
    }

    float draw(float lo, float hi)
    {
        state = state * 747796405u + 2891336453u;
        uint32_t x = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
        return lo + (hi - lo) * (float(((x >> 22u) ^ x) >> 8) / 16777216.f);
    }
    float jitter() { return draw(-1.f, 1.f); }
    static Tip axis(float azimuth) { return {std::cos(azimuth), std::sin(azimuth), 0.f}; }
    static Node along(Node a, Node b, float amount)
    {
        return {a.at + (b.at - a.at) * amount, a.flex + (b.flex - a.flex) * amount};
    }

    // Alpha is a bend coefficient. Zero at the wood joint, strongest at
    // the free edge of the lamina. Both sides share the same vertices.
    unsigned vertex(Tip p, float flex, uint32_t color, float u, float v)
    {
        unsigned stiffness = unsigned(std::clamp(flex, 0.f, 1.f) * 255.f + .5f);
        return blades.add({p.x, p.z, p.h}, color | (stiffness << 24), u, v);
    }
    void twig(Node a, Node b, float gauge)
    {
        const Tip direction = (b.at - a.at).unit();
        Tip side = direction.cross(std::abs(direction.h) < .95f ? up : Tip{1, 0, 0}).unit() * gauge;
        Tip slope = direction.cross(side) * .8660254f;
        unsigned base = unsigned(blades.vertices.size());
        const Tip offsets[] = {side, slope - side * .5f, slope * -1.f - side * .5f};
        for (const Tip d : offsets)
        {
            vertex(a.at + d, a.flex, 0x655140, grain, 0.f);
            vertex(b.at + d * .59f, b.flex, 0x82623d, grain, 1.f);
        }
        for (unsigned j = 0; j < 6; j += 2)
        {
            auto i = base + j, k = base + (j + 2) % 6;
            blades.tri(i, k, i + 1);
            blades.tri(i + 1, k, k + 1);
        }
    }
    uint32_t color(float light, float shuffle) const
    {
        // Lime spring growth, zelkova, blue-green shade and ginkgo.
        static constexpr Tip colors[] = {{163, 171, 65}, {106, 141, 49}, {52, 121, 66}, {233, 172, 42}};
        Tip tint = colors[species] + Tip{31, 11, -6} * shuffle;
        auto band = [=](float v) { return uint32_t(std::clamp(v * light, 0.f, 255.f)); };
        return (band(tint.x) << 16) | (band(tint.z) << 8) | band(tint.h);
    }
    void leaf(Node bud, Tip line, float exposed)
    {
        const bool fan = species == 3;
        const float size = scale * draw(.0165f, .0284f) * (fan ? .87f : 1.f);
        const float width = size * (fan ? .546f : species == 0 ? .311f : .271f);
        Tip rib = line.unit(), across = up.cross(rib).unit();
        Tip n = rib.cross(across);
        const float bank = jitter() * .74f;
        Tip edge = (across + n * bank).unit() * width;
        n = rib.cross(edge).unit();
        const Tip base = bud.at;
        const Tip mid = base + rib * (size * (fan ? .729f : .403f));
        const Tip fold = n * (size * draw(.039f, .138f));
        Tip tip = base + rib * size - up * (size * draw(.036f, .236f));
        const float twist = jitter() * .18f;
        const float stage = draw(.76f, 1.15f) * exposed;
        const uint32_t tone = color(stage, jitter());
        float bend = .86f + .14f * bud.flex;
        auto i = vertex(base, bud.flex, tone, lamina + .5f, 0);
        vertex(mid + edge + fold, bend, tone, lamina + 1.f, .51f);
        vertex(mid, bend, tone, lamina + .5f, .51f);
        vertex(mid - edge + fold * .73f, bend, tone, lamina, .51f);
        const Tip peak = tip + edge * twist;
        vertex(peak, 1.f, tone, lamina + .5f, fan ? .796f : 1.f);
        blades.tri(i, i + 2, i + 1);
        blades.tri(i, i + 3, i + 2);
        if (fan)
        {
            blades.tri(i + 1, i + 2, i + 4);
            blades.tri(i + 2, i + 3, i + 4);
            // The notch separates two slightly dished ginkgo lobes.
            vertex(peak + edge * .59f + fold * .38f + rib * (size * .15f), 1.f, tone, lamina + .831f, 1.f);
            vertex(peak - edge * .67f + fold * .22f + rib * (size * .156f), 1.f, tone, lamina + .169f, 1.f);
            blades.tri(i + 1, i + 4, i + 5);
            blades.tri(i + 4, i + 3, i + 6);
        }
        else
        {
            // A curved margin tapers into a drip tip rather than a straight
            // diagonal. The two halves curl towards the vein independently.
            Tip end = base + (peak - base) * .737f;
            vertex(end + edge * .711f + fold * .83f, .963f, tone, lamina + .855f, .742f);
            vertex(end - edge * .664f + fold * .71f, .963f, tone, lamina + .168f, .742f);
            blades.tri(i + 1, i + 2, i + 5);
            blades.tri(i + 2, i + 4, i + 5);
            blades.tri(i + 2, i + 3, i + 6);
            blades.tri(i + 2, i + 6, i + 4);
        }
    }
    void spray(Node base, Tip forward, float exposed)
    {
        Tip side = up.cross(forward);
        Tip along = forward + up * draw(-.38f, .67f);
        Node tip{base.at + along * (scale * draw(.042f, .083f)), .76f};
        twig(base, tip, scale * .00074f);
        int count = 10 + int(draw(0, 7));
        const float tilt = jitter() * .69f;
        for (int j = 0; j < count; j++)
        {
            float t = .11f + .89f * (j + .37f) / count;
            Tip dir = forward * (.36f + .52f * t) + side * ((j & 1 ? -1.f : 1.f) * draw(.51f, 1.26f));
            dir.h = tilt + jitter() * .49f + .41f * t;
            leaf(Crown::along(base, tip, t), dir, exposed * (.76f + .28f * t));
        }
    }
    void bough(Point joint, float bearing, bool high, float reach)
    {
        const Node root{Tip::from(joint), 0.f};
        const float spread = high ? 1.4f : 1.f;
        for (int i = 0; i < leaders; i++)
        {
            const float a = bearing + spread * ((i - 1.5f) * .72f + jitter() * .28f);
            const float slope = high ? draw(.107f, .19f) : draw(-.035f, .164f);
            const float run = (high ? .054f : reach) * draw(.64f, 1.23f);
            Node fork{root.at + (axis(a) * run + up * slope) * scale, .213f};
            twig(root, fork, scale * .0032f);
            for (int j = 0; j < laterals; j++)
            {
                float b = a + (j - 1) * .978f + jitter() * .35f;
                float rise = high ? draw(.048f, .115f) : draw(-.057f, .102f);
                Node p = along(root, fork, j == 1 ? .99f : draw(.625f, .936f));
                Node end{p.at + (axis(b) * draw(.059f, .108f) + up * rise) * scale, .495f};
                twig(p, end, scale * .00162f);
                float altitude = (end.at.h - tree.foot.h) / scale;
                float sun = std::clamp(.83f + (altitude - .58f) * .67f + jitter() * .119f, .54f, 1.145f);
                for (int k = 0; k < shoots; k++)
                {
                    auto bud = along(p, end, .413f + .195f * k);
                    spray(bud, axis(b + (k - 1.5f) * 1.19f + jitter() * .295f), sun);
                }
            }
        }
    }
    void grow()
    {
        const int arms = tree.street ? StreetArms : ParkArms;
        const auto size = (arms + 2) * leaders * laterals * shoots;
        blades.vertices.reserve(blades.vertices.size() + size * 102);
        blades.indices.reserve(blades.indices.size() + size * 255);
        for (int j = 0; j < arms; j++)
        {
            auto limb = tree.fork(j);
            bough(limb.end, limb.angle, false, species == 3 ? .08f : .112f);
        }
        bough(tree.spine(.62f * tree.height), tree.phase + 1.98f, true, .072f);
        bough(tree.spine(.62f * tree.height), tree.phase + 5.12f, true, .072f);
    }
};
} // namespace Metro::Arbor
