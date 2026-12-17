// Included inside Metro, after Mesh. Canopies use the four measured atlas
// ranges. The branch and collar shapes do not use the placement RNG.
namespace Arbor
{
constexpr float Tau = 6.283185307f;
constexpr float Bark = 71.f;
constexpr int StreetArms = 6, ParkArms = 4;

// A rain inlet set flush with the existing pavement. Nine support
// samples keep it on a sloping footpath. Never bridge a kerb or a step.
template <class Floor>
inline bool tray(Mesh& mesh, Point foot, float dx, float dz, const Floor& floor, float half)
{
    std::array<Point, 9> pads;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i)
        {
            float x = foot.x + half * (i * dx - j * dz), z = foot.z + half * (i * dz + j * dx);
            pads[size_t((j + 1) * 3 + i + 1)] = {x, z, float(floor(x, z)) + .012f};
        }
    for (int i = 0; i < 3; ++i)
    {
        float across = pads[3 * i].h + pads[3 * i + 2].h - 2 * pads[3 * i + 1].h;
        float along = pads[i].h + pads[i + 6].h - 2 * pads[i + 3].h;
        if (std::max(std::abs(across), std::abs(along)) > .029f)
            return false;
    }
    for (auto& p : pads)
        if (std::abs(p.h - pads[4].h) > .16f)
            return false;
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i)
        {
            auto k = mesh.add(pads[size_t(j * 3 + i)], Mesh::Inlay | 0x666762, 79.f + i, float(j - 1));
            if (i && j)
            {
                mesh.tri(k - 4, k - 3, k - 1);
                mesh.tri(k - 3, k, k - 1);
            }
        }
    return true;
}

template <class Floor> inline bool inlet(Mesh& mesh, Point foot, float dx, float dz, const Floor& floor)
{
    // A compact casting fits beside narrow service lanes. If both
    // would cross a step, let the ground meet the roots directly.
    return tray(mesh, foot, dx, dz, floor, .704f) || tray(mesh, foot, dx, dz, floor, .522f);
}

struct Tree
{
    Point foot;
    float height, phase, atlas;
    bool street;
    float roadX = 1.f, roadZ = 0.f;
    static constexpr int SkylineIndices = 12;
    void skyline(Mesh& leaves) const
    {
        // A far tree occupies only a few pixels across the trunk. It also
        // supplies the stable overhead outline used by the street sky map.
        for (int j = 0; j < 2; ++j)
        {
            float a = phase + Tau * .25f * j;
            Point p = at(-.45f * height, a, -.24f), q = at(.45f * height, a, -.24f);
            auto i = leaves.add(p, 0xffffff, atlas + .001f, .998f);
            leaves.add(q, 0xffffff, atlas + .249f, .998f);
            q.h = p.h = foot.h + height;
            leaves.add(q, 0xffffff, atlas + .249f, .502f);
            leaves.add(p, 0xffffff, atlas + .001f, .502f);
            leaves.tri(i, i + 1, i + 2);
            leaves.tri(i, i + 2, i + 3);
        }
    }

    Point at(float reach, float angle, float rise) const
    {
        return {foot.x + reach * std::cos(angle), foot.z + reach * std::sin(angle), foot.h + rise};
    }
    Point spine(float rise) const
    {
        // A gentle sweep above the pedestrian clearance. At eye height
        // the centre remains the same as the camera obstruction cylinder.
        float bend = std::max(0.f, rise - 1.85f);
        return at(bend * .069f, phase + .46f * bend, rise);
    }
    void band(Mesh& wood, Point center, float radius, int sides, float azimuth, float slope, bool previous,
              uint32_t tint, float flare = 0.f) const
    {
        // Rotate the ring about its horizontal tangent for ascending branches.
        const float dx = std::cos(azimuth), dz = std::sin(azimuth);
        const float up = std::cos(slope), out = std::sin(slope);
        for (int j = 0; j <= sides; ++j)
        {
            float f = float(j) / sides;
            float a = f * Tau;
            float r = radius * (1.f + (.034f + flare) * std::cos(3.f * a + phase));
            float u = std::cos(a) * r, v = std::sin(a) * r;
            Point p{center.x + dx * u * up - dz * v, center.z + dz * u * up + dx * v, center.h - u * out};
            auto i = wood.add(p, tint, Bark + f, p.h - foot.h);
            if (j && previous)
            {
                auto k = i - unsigned(sides) - 1;
                wood.tri(k - 1, k, i);
                wood.tri(k - 1, i, i - 1);
            }
        }
    }
    struct Fork
    {
        float angle, seed, rise, reach, top;
        Point elbow, end;
    };
    // The street mesh and the fine twigs meet at this same joint. The
    // local wind weight is zero where they attach to the rigid stem.
    Fork fork(int j) const
    {
        const int arms = street ? StreetArms : ParkArms;
        const float h = height;
        float a = phase + Tau * j / arms + .136f * std::sin(phase + j * 3.72f);
        float seed = .5f + .5f * std::cos(a * 3.f + j * .33f);
        float rise = h * (.294f + .096f * j / arms);
        float reach = h * (.122f + .048f * seed);
        float top = h * (.77f + .091f * seed + .048f * j / arms);
        return {a, seed, rise, reach, top, at(.53f * reach, a + .188f, rise + .096f * h),
                at(reach, a, top - .224f * h)};
    }
    void grow(Mesh& wood, Mesh& leaves) const
    {
        const float h = height, radius = .019f * h;
        const int sides = street ? 8 : 5;
        const int arms = street ? StreetArms : ParkArms;
        const uint32_t bark = atlas < .25f   ? 0x8c7964
                              : atlas < .5f  ? 0x786958
                              : atlas < .75f ? 0x63584b
                                             : 0x84715f;
        // Below grade, buttress, shaft and two gradual reductions in girth.
        band(wood, spine(-.45f), 1.54f * radius, sides, phase, 0, false, 0x362c26, .17f);
        band(wood, foot, 1.42f * radius, sides, phase, 0, true, 0x47392f, .18f);
        band(wood, spine(.38f), radius * 1.07f, sides, phase, 0, true, bark, .044f);
        band(wood, spine(.25f * h), radius * .92f, sides, phase, 0, true, bark);
        band(wood, spine(.44f * h), radius * .68f, sides, phase, 0, true, 0x645345);
        band(wood, spine(.62f * h), radius * .17f, sides, phase, 0, true, 0x493e35);

        for (int j = 0; j < arms; ++j)
        {
            auto [a, seed, rise, reach, top, elbow, end] = fork(j);
            const int ribs = street ? 6 : 4;
            band(wood, spine(rise), radius * .53f, ribs, a, .68f, false, bark);
            if (street)
                band(wood, elbow, radius * .38f, ribs, a, .54f, true, 0x665547);
            band(wood, end, radius * .114f, ribs, a, .38f, true, 0x504337);

            // Give each rising limb its own inclined spray and an occluded
            // underside. The mesh below carries the exposed trunk.
            float half = h * (.161f + .054f * seed);
            Point lower = at(reach * .78f, a, rise + .097f * h);
            Point upper = at(reach * 1.12f, a, top);
            spray(leaves, lower, upper, half, a + 1.31f + .43f * seed);
        }
        // Include the terminal leader, so the shape reads from above too.
        spray(leaves, spine(.484f * h), at(.081f * h, phase + .65f, h), .224f * h, phase + 1.12f);
        spray(leaves, spine(.54f * h), at(-.062f * h, phase + .65f, .983f * h), .193f * h, phase + 2.67f);
    }
    void spray(Mesh& leaves, Point lower, Point upper, float half, float a) const
    {
        float x = half * std::cos(a), z = half * std::sin(a);
        auto i = leaves.add({lower.x - x, lower.z - z, lower.h}, 0xaaac9c, atlas + .001f, .498f);
        leaves.add({lower.x + x, lower.z + z, lower.h}, 0xb5b3a5, atlas + .249f, .498f);
        leaves.add({upper.x + x, upper.z + z, upper.h}, 0xfffdf5, atlas + .249f, .002f);
        leaves.add({upper.x - x, upper.z - z, upper.h}, 0xfffef4, atlas + .001f, .002f);
        leaves.tri(i, i + 1, i + 2);
        leaves.tri(i, i + 2, i + 3);
    }
};
} // namespace Arbor
