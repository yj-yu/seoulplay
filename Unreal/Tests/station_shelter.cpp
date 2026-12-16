#include "StationShelter.h"
#include "road_plan.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <set>

int main()
{
    using namespace Metro;
    const auto id = tileOf(ShelterDoor);
    Tile other;
    other.key = {id.first + 1, id.second};
    Mesh boards, leaves;
    pavilion(other, boards, leaves);
    assert(other.buildings.empty() && other.bulbs.empty() && other.meshes[Solid].vertices.empty());
    assert(boards.vertices.empty() && leaves.vertices.empty());

    Surface world;
    auto tile = std::make_shared<Tile>();
    std::ifstream file("Content/Seoul/Metro/" + filename(id), std::ios::binary);
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(file), {});
    assert(tile->read(id, data.data(), data.size(), roadPlan()));
    world.tiles[id] = tile;
    auto open = [&](double x, double y) { return world.clear(ShelterDoor + Pos{x, y}, .35); };
    assert(open(0, 5.1) && open(-3, .1) && open(3, .1));
    const auto& solid = tile->meshes[Solid];
    auto start = solid.vertices.size();
    auto lights = tile->bulbs.size();
    pavilion(*tile, boards, leaves);
    assert(!leaves.vertices.empty() && start < solid.vertices.size() && lights < tile->bulbs.size());
    for (size_t i = start; i < solid.vertices.size(); ++i)
    {
        const auto& v = solid.vertices[i];
        assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
    }
    for (int i = -65; i <= 41; ++i)
        for (double offset : {-.9, 0., .9})
            assert(open(offset, i * .1));
    assert(!open(0, 5.1) && !open(-3, .1) && !open(3, .1));
    for (int side : {-1, 1})
        assert(open(side * 2.6, 2.4) && !open(side * 3., 3.45));

    std::set<int> charts;
    assert(boards.vertices.size() == 24 && boards.indices.size() == 36);
    for (size_t i = 0; i < boards.vertices.size(); ++i)
    {
        const auto& v = boards.vertices[i];
        int chart = int(v.u);
        assert(v.u > chart && v.u < chart + 1 && v.v > 0 && v.v < 1);
        charts.insert(chart);
        assert(chart == int(boards.vertices[i / 4 * 4].u));
        if (chart == Civic::Forecast)
            assert(v.v > 3776.f / 4096.f && v.v + 3 * 80.f / 4096.f < 1);
        if (chart == Civic::Station)
            assert(v.v > 3584.f / 4096.f && v.v < 3712.f / 4096.f);
    }
    assert(charts == std::set<int>({Civic::Notice, Civic::Print, Civic::Audit, Civic::Forecast, Civic::Station,
                                    Civic::Name}));
    std::cout << "Gangnam shelter: " << solid.vertices.size() - start
              << " vertices, six displays and walkable paths through the lobby\n";
}
