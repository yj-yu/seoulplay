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
    auto firstIndex = solid.indices.size();
    auto lights = tile->bulbs.size();
    pavilion(*tile, boards, leaves);
    assert(!leaves.vertices.empty() && start < solid.vertices.size() && lights < tile->bulbs.size());
    std::set<int> finishes;
    for (size_t i = start; i < solid.vertices.size(); ++i)
    {
        const auto& v = solid.vertices[i];
        assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
        if (v.u >= float(Furniture::Timber) && v.u <= Furniture::Foliage + 1)
            finishes.insert((int(v.u) / 2) * 2);
    }
    using namespace Furniture;
    assert(finishes == std::set<int>({Timber, Metal, Glazing, Stone, Weave, Enamel, Paper, Foliage}));
    for (size_t i = firstIndex; i < solid.indices.size(); i += 3)
    {
        const auto& a = solid.vertices.at(solid.indices[i]);
        if (a.u < 90.f)
            continue;
        auto b = solid.vertices.at(solid.indices.at(i + 1)).p;
        auto c = solid.vertices.at(solid.indices.at(i + 2)).p;
        float u = (b.z - a.p.z) * (c.h - a.p.h) - (b.h - a.p.h) * (c.z - a.p.z);
        float v = (b.h - a.p.h) * (c.x - a.p.x) - (b.x - a.p.x) * (c.h - a.p.h);
        float w = (b.x - a.p.x) * (c.z - a.p.z) - (b.z - a.p.z) * (c.x - a.p.x);
        assert(u * u + v * v + w * w > 1.e-14f);
    }
    assert(!open(-5.42, -.4) && open(-6.5, -.4) && open(-5.42, -1.6));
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
    // The baked desktop path uses the identical mesh and no proxy street lamps.
    Tile pc;
    pc.key = id;
    pc.east = tile->east;
    pc.south = tile->south;
    pc.height = tile->height;
    Mesh panels, crowns;
    pavilion(pc, panels, crowns, false);
    assert(pc.bulbs.empty() && pc.meshes[Solid].vertices.size() == solid.vertices.size() - start);
    assert(pc.meshes[Solid].indices.size() == solid.indices.size() - firstIndex);
    assert(panels.vertices.size() == boards.vertices.size() &&
           crowns.vertices.size() == leaves.vertices.size());
    std::cout << "Gangnam shelter: " << solid.vertices.size() - start
              << " vertices, six displays and walkable paths through the lobby\n";
}
