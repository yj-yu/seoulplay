#include "StationShelter.h"
#include "TidalBench.h"
#include "../Desktop/soundings.h"
#include "road_plan.h"
#include <cassert>
#include <iterator>
#include <iostream>

int main()
{
    using namespace Metro;
    auto key = tileOf(TidalBench::location);
    Surface world;
    auto tile = std::make_shared<Tile>();
    std::ifstream file("Content/Seoul/Metro/" + filename(key), std::ios::binary);
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(file), {});
    assert(tile->read(key, data.data(), data.size(), roadPlan()));
    world.tiles[key] = tile;
    Mesh signs, trees;
    pavilion(*tile, signs, trees, false);
    auto& m = tile->meshes[Solid];
    auto base = m.vertices.size(), indices = m.indices.size(), footprints = tile->buildings.size();
    auto h = world.elevation(TidalBench::location);
    assert(world.clear(TidalBench::location, .24, true));
    TidalBench::install(*tile);
    assert(!world.clear(TidalBench::location, .24, true));
    assert(world.clear(Soundings::artist, .39, true));
    assert(world.clear(Soundings::mark, .39, true));
    assert(tile->buildings.size() == footprints + 1);
    auto passage = [&](Pos first, Pos last) {
        for (int i = 0; i <= 500; ++i)
        {
            auto p = first + (last - first) * (.002 * i);
            if (!world.clear(p, .32, true))
                std::cerr << "Obstruction at " << p.x << ", " << p.y << "\n";
            assert(world.clear(p, .32, true));
        }
    };
    passage(ShelterDoor + Pos{0, -7}, Soundings::mark);
    passage(Soundings::mark, Soundings::artist);
    passage(ShelterDoor + Pos{-8, -4}, ShelterDoor + Pos{-21, 10});
    passage(ShelterDoor + Pos{-21, 10}, ShelterDoor + Pos{12, 10});
    int lcd = 0, light = 0, wood = 0;
    for (size_t i = base; i < m.vertices.size(); ++i)
    {
        auto v = m.vertices[i];
        assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
        assert(v.p.h >= h - .27 && v.p.h < h + 2.85);
        assert(std::hypot(v.p.x + tile->east - TidalBench::location.x,
                          v.p.z + tile->south + TidalBench::location.y) < 3.5);
        if (v.u >= 116.f)
            assert(v.u < 118.f);
        else if (v.u >= 114.f)
            ++lcd;
        else if (v.u >= 112.f)
            ++light;
        if (v.u >= 90.f && v.u < 92.f)
            ++wood;
    }
    for (size_t i = indices; i < m.indices.size(); ++i)
        assert(m.indices[i] >= base && m.indices[i] < m.vertices.size());
    assert(lcd == 4 && light > 750 && wood > 12400);
    std::cout << "Clear path from the station to the hydrophones, shelter, Maru and guest. "
              << (m.indices.size() - indices) / 3 << " faces. Bench base v. station "
              << h - world.elevation(ShelterDoor) << " m.\n";
}
