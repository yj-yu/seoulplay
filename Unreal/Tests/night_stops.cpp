#include "road_plan.h"
#include "RiverStops.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <set>
using namespace Metro;
using namespace Metro::RiverStops;

static auto bytes(const std::string& file)
{
    std::ifstream f("Content/Seoul/Metro/" + file, std::ios::binary);
    assert(f.good());
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}

int main()
{
    Surface world;
    auto seeds = bytes("trees.grid");
    std::set<Key> keys;
    int checked = 0, triangles = 0, print = 0;
    for (const auto& s : stops)
    {
        for (int i : {-1, 1})
            for (int j : {-1, 1})
                keys.insert(tileOf(s.at(i * 33., j * 65.)));
        keys.insert(s.tile());
    }
    for (auto k : keys)
    {
        auto data = bytes(filename(k));
        auto ptr = std::make_shared<Tile>();
        auto& t = *ptr;
        assert(t.read(k, data.data(), data.size(), roadPlan()));
        // Both clients request canopy geometry. The collision-only
        // greenery mode uses a different sequence of procedural saplings.
        Mesh leaves;
        std::vector<Arbor::Tree> trees;
        t.greenery(seeds.data(), seeds.size(), &leaves, &trees);
        auto& m = t.meshes[Solid];
        const size_t begin = m.indices.size();
        auto roads = t.roads.size();
        StreetType::Collection art;
        install(t, art);
        assert(t.roads.size() == roads);
        for (size_t k = begin; k < m.indices.size(); k += 3)
        {
            auto a = m.vertices.at(m.indices[k]).p;
            auto b = m.vertices.at(m.indices[k + 1]).p;
            auto c = m.vertices.at(m.indices[k + 2]).p;
            auto x = (b.z - a.z) * (c.h - a.h) - (b.h - a.h) * (c.z - a.z);
            auto y = (b.h - a.h) * (c.x - a.x) - (b.x - a.x) * (c.h - a.h);
            auto z = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
            assert(x * x + y * y + z * z > 1.e-13f);
            triangles++;
        }
        for (auto& v : art.paint.vertices)
        {
            assert(v.u >= 16.f && v.u <= 17.f && v.rgb >> 16 < 24 && (v.rgb >> 8 & 255) < 8);
            ++print;
        }
        world.tiles[k] = ptr;
    }
    assert(print == 8 * 12 * 4);
    for (const auto& s : stops)
    {
        assert((s.id < 4) == (s.sign() == 1));
        assert(closest(s.landing(), 3.) == s.id);
        assert(!world.clear(s.at(0, 3.37), .31));
        assert(!world.clear(s.kiosk(), .31));
        assert(world.clear(s.landing(), .41));
        assert(!world.freeAt(s.kiosk(), .31, world.elevation(s.kiosk())));
        auto& tile = *world.find(s.tile());
        for (auto& box : tile.barriers)
            assert(!box.covers(s.kiosk(), .3, box.height + 4.));
        for (double x = -4.2; x < 4.26; x += .14)
        {
            for (double y : {1., 1.45, 1.95})
            {
                auto p = s.at(x, y);
                assert(world.clear(p, .39) && world.offRoad(p));
                for (auto& trunk : tile.trunks)
                {
                    auto point = Pos{tile.east + trunk.x, -tile.south - trunk.z};
                    assert((point - p).length() > .41 + trunk.radius);
                }
                checked++;
            }
            for (double y : {-3., -1.65, -.4})
            {
                auto p = s.at(x, y);
                assert(world.clear(p, .36) && !world.offRoad(p));
            }
        }
        for (double t = 0; t <= 1; t += .05)
        {
            auto p = s.landing() + (s.at(3.47, 1.95) - s.landing()) * t;
            assert(world.clear(p, .37));
        }
    }
    // Follow the open end of the bay, avoiding the map and bench on
    // the back wall, then step up to the button from the side.
    const Pos path[] = {{4412, -7570}, stops[0].at(5.38, 4.5), stops[0].at(4.42, 2.42)};
    for (int i = 0; i < 2; i++)
        for (double t = 0; t <= 1.; t += .004)
        {
            auto p = path[i] * (1. - t) + path[i + 1] * t;
            assert(world.clear(p, .41));
            if (i == 1 && t > .34)
                assert(closest(p, 2.42) == 0);
        }
    std::cout << triangles << " shelter triangles, " << print / 4
              << " double-sided route and information faces, " << checked
              << " aisle positions and all eight curb clearances verified.\n";
}
