#include "Hannam.h"
#include "road_plan.h"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace Metro;

// Check the actual pack, not the ideal arch line. Check both sides of
// each triangle at lamp height too: a sloping stay can cross the road
// long before either of its endpoints is in the clearance envelope.
static Hannam::Station station(const Tile& tile, Point p)
{
    float dx = tile.east + p.x - 3266.80f, dz = tile.south + p.z - 4595.70f;
    float t = -.59579375f * dx - .80313748f * dz;
    return {t, .80313748f * dx - .59579375f * dz + 6.018f - .00169f * t, p.h - 17.85f};
}
static void clear(Hannam::Station a, Hannam::Station b)
{
    auto check = [](Hannam::Station p) {
        if (p.h >= -.045f && p.h <= 9.3f)
            assert(std::abs(p.u) > 19.13f);
    };
    check(a);
    for (float h : {0.f, 9.3f})
        if ((a.h < h) != (b.h < h))
        {
            auto p = a + (b - a) * ((h - a.h) / (b.h - a.h));
            p.h = h;
            check(p);
        }
}
int main()
{
    Surface world;
    size_t total = 0;
    int owners = 0;
    for (int x = 5; x <= 6; ++x)
        for (int z = 8; z <= 9; ++z)
        {
            Key cell{x, z};
            auto t = std::make_shared<Tile>();
            std::ifstream input("Content/Seoul/Metro/" + filename(cell), std::ios::binary);
            assert(input);
            std::vector<uint8_t> data{std::istreambuf_iterator<char>(input), {}};
            assert(t->read(cell, data.data(), data.size(), roadPlan()));
            world.tiles[cell] = t;
            auto roads = t->roads.size(), trees = t->trunks.size(), lights = t->bulbs.size();
            const auto& m = t->meshes[Solid];
            auto first = m.indices.size(), start = m.vertices.size();
            Hannam::finish(*t);
            assert(t->roads.size() == roads && t->trunks.size() == trees);
            if (cell == Key{5, 9})
            {
                assert(m.indices.size() == first && m.vertices.size() == start && lights == t->bulbs.size());
                continue;
            }
            ++owners;
            auto triangles = (m.indices.size() - first) / 3;
            assert(triangles > 13000 && triangles < 30000);
            assert(t->bulbs.size() == lights + 10);
            size_t guides = 0;
            float crown = 0;
            auto point = [&](size_t i) {
                auto j = m.indices.at(i);
                assert(j >= start);
                auto& v = m.vertices.at(j);
                assert((v.rgb & 0xff000000u) == Hannam::Steel::tag);
                assert(v.u >= 120 && v.u <= 126);
                guides += v.u == 123;
                auto p = station(*t, v.p);
                assert(p.t >= 7 && p.t <= 613 && std::abs(p.u) < 24 && p.h > -3 && p.h < 60);
                crown = std::max(crown, p.h);
                return p;
            };
            for (size_t i = first; i < m.indices.size(); i += 3)
            {
                auto a = point(i), b = point(i + 1), c = point(i + 2);
                auto n = (b - a).cross(c - a);
                assert(n.t * n.t + n.u * n.u + n.h * n.h > 1.e-10f);
                clear(a, b);
                clear(b, c);
                clear(c, a);
            }
            assert(crown > (cell == Key{6, 8} ? 57.f : 43.f) && guides > 1000);
            total += triangles;
            std::printf("Arch %d,%d: %zu triangles, rise %.2f m\n", x, z, triangles, crown);
        }
    assert(owners == 3);
    for (int t = 12; t <= 608; ++t)
        for (float u : {-18.5f, 0.f, 18.5f})
        {
            auto p = Hannam::Station{float(t), u, 0.f}.world();
            auto level = world.floorAt({p.x, -p.z}, p.h);
            assert(level.road && std::abs(level.h - p.h) < .16);
        }
    std::printf("%zu triangles over 596 m, 1791 deck samples verified\n", total);
}
