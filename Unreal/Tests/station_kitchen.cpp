#include "StationKitchen.h"
#include "road_plan.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <set>

int main()
{
    using namespace Metro;
    auto key = tileOf(KitchenDoor);
    Surface world;
    auto tile = std::make_shared<Tile>();
    std::ifstream file("Content/Seoul/Metro/" + filename(key), std::ios::binary);
    std::vector<uint8_t> data(std::istreambuf_iterator<char>(file), {});
    assert(tile->read(key, data.data(), data.size(), roadPlan()));
    auto& solid = tile->meshes[Solid];
    world.tiles[key] = tile;
    auto open = [&](double x, double v) { return world.clear(KitchenDoor + Pos{x, v}, .34); };
    const auto lights = tile->bulbs.size(), first = solid.vertices.size(), index0 = solid.indices.size();
    Mesh signs;
    stationKitchen(*tile, signs, true);
    assert(tile->bulbs.size() == lights);
    assert(signs.vertices.size() == 20 && signs.indices.size() == 30);
    std::set<int> rows;
    for (const auto& v : signs.vertices)
    {
        assert(v.u > 18.f && v.u < 19.f && v.v > .84375f && v.v < 1.f);
        rows.insert(int(v.v * 4096.f) / 128);
    }
    assert(rows == std::set<int>({27, 28, 29, 30, 31}));
    for (int step = -56; step <= 11; ++step)
        assert(open(0, step * .1));
    for (int side : {-1, 1})
    {
        assert(open(side * 1.93, 2.) && open(side * 2.58, 2.));
        assert(!open(side * 3.24, 2.) && !open(side * 1.93, 4.));
    }
    assert(!open(0, 1.91) && !open(0, 2.84));
    std::array<int, 3> items{};
    for (size_t i = first; i < solid.vertices.size(); ++i)
    {
        const auto& v = solid.vertices[i];
        assert(std::isfinite(v.p.x + v.p.z + v.p.h + v.u + v.v));
        if (v.u >= 106.f)
        {
            int course = (int(v.u) - 106) / 2;
            assert(course >= 0 && course < 3);
            ++items[course];
        }
    }
    assert(items[0] > 50 && items[1] > 1000 && items[2] > 200);
    for (size_t i = index0; i < solid.indices.size(); i += 3)
    {
        auto point = [&](int j) { return solid.vertices.at(solid.indices.at(i + j)).p; };
        auto a = point(0), b = point(1), c = point(2);
        float u = (b.z - a.z) * (c.h - a.h) - (b.h - a.h) * (c.z - a.z);
        float v = (b.h - a.h) * (c.x - a.x) - (b.x - a.x) * (c.h - a.h);
        float w = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
        assert(u * u + v * v + w * w > 1.e-16f);
    }
    Tile baked;
    baked.key = key;
    baked.east = tile->east;
    baked.south = tile->south;
    baked.height = tile->height;
    Mesh panels;
    stationKitchen(baked, panels);
    assert(baked.bulbs.size() == 1 && panels.vertices.size() == signs.vertices.size());
    assert(baked.meshes[Solid].indices.size() == solid.indices.size() - index0);
    Tile neighbour;
    neighbour.key = {key.first, key.second - 1};
    stationKitchen(neighbour, panels);
    assert(neighbour.buildings.empty() && neighbour.meshes[Solid].vertices.empty());
    assert(panels.vertices.size() == signs.vertices.size());
    std::cout << "Two bowls, five signs, walkable aisles, three courses, "
              << (solid.indices.size() - index0) / 3 << " triangles\n";
}
