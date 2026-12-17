// Traverse both sides of the streaming seam from the natural bank,
// walk up to each reader, then return on the same controller as the player.
#include "HanStage.h"
#include "road_plan.h"
#include <cassert>
#include <iostream>
#include <iterator>

using namespace Metro;

int main()
{
    using namespace HanStage;
    Surface world;
    StreetType::Collection signs;
    size_t triangles = 0;
    for (Key key : {shore, stage})
    {
        auto t = std::make_shared<Tile>();
        std::ifstream f("Content/Seoul/Metro/" + filename(key), std::ios::binary);
        std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(f), {}};
        assert(t->read(key, bytes.data(), bytes.size(), roadPlan()));
        world.tiles[key] = t;
        Mesh& mesh = t->meshes[Solid];
        size_t first = mesh.indices.size(), offset = mesh.vertices.size(), rails = t->barriers.size();
        assert(!t->promenade);
        HanStage::install(*t, signs);
        auto count = mesh.indices.size(), walls = t->barriers.size();
        assert(t->promenade && count > first + 30000 && walls > rails + 120);
        HanStage::install(*t, signs);
        assert(mesh.indices.size() == count && t->barriers.size() == walls);
        for (size_t i = first; i < count; ++i)
        {
            auto index = mesh.indices[i];
            assert(index >= offset && index < mesh.vertices.size());
            auto v = mesh.vertices[index].p;
            assert(std::isfinite(v.x + v.z + v.h) && v.h > -10 && v.h < level + 18.);
            Pos q = local({t->east + v.x, -t->south - v.z});
            assert(q.x >= start - 3 && q.x < end + 3 && q.y >= -5 && q.y < 43);
        }
        triangles += (count - first) / 3;
    }
    assert(triangles > 90000 && triangles < 130000);
    int slices = 0;
    for (double t = start + .02; t < end - .68; t += .13)
    {
        for (double d : {-2.4, 0., 2.4})
        {
            double u = spine(t) + d;
            Pos p = place(t, u);
            auto f = world.floorAt(p);
            assert(!f.water && !f.road && std::abs(f.h - height(t, u)) < .001);
            assert(world.freeAt(p, .34, f.h));
        }
        for (int side : {-1, 1})
        {
            double u = rim(t, side) - side * .118;
            assert(!world.freeAt(place(t, u), .32, height(t, u)));
        }
        ++slices;
    }
    for (double u : {33.6, 36., 38.4})
        assert(std::abs(height(start, u) - world.elevation(place(start - .001, u))) < .013);
    for (double x : {-8., 0., 8.})
        assert(!world.freeAt(place(x, 17.62), .32, level));
    for (double x : {-6.58, 6.58})
        assert(!world.freeAt(place(x, 6.5), .32, level));
    assert(!world.freeAt(place(end, 0), .32, level));
    AfterRain::Run sim;
    sim.buses.clear();
    sim.map.surface = &world;
    sim.walker = place(-330, 36.);
    sim.walkerZ = world.elevation(sim.walker);
    int samples = 0;
    auto walk = [&](Pos target) {
        for (int i = 0; i < 620; i++)
        {
            auto d = target - sim.walker;
            if (d.length() < .024)
                return;
            auto z = sim.walkerZ;
            sim.advance({1, 0, std::atan2(d.x, d.y)}, 1. / 60.);
            assert(std::abs(z - sim.walkerZ) < .037);
            assert(world.freeAt(sim.walker, .32, sim.walkerZ));
            double floor;
            if (support(sim.walker, floor))
            {
                assert(std::abs(sim.walkerZ - floor) < .0001);
                assert(std::abs(world.foothold(sim.walker, sim.walkerZ) - floor) < .0001);
            }
            samples++;
        }
        auto p = local(sim.walker);
        std::cerr << "Blocked " << p.x << " " << p.y << " toward " << local(target).x << " " << local(target).y
                  << "\n";
        std::abort();
    };

    auto approach = [&](int x) { walk(place(x, spine(x))); };
    for (int x = -326; x <= -10; x += 4)
        approach(x);
    for (auto v : {Pos{.0, 2.3}, Pos{.0, 14.9}, Pos{-8., 16.34}, Pos{0., 16.3}, Pos{8., 16.34}, Pos{4., 16.4},
                   Pos{4., 19.2}, Pos{-4., 19.2}, Pos{-4., 15.8}, Pos{0., 12.6}, Pos{0., 1.1}})
        walk(place(v));
    for (int x = -10; x >= -330; x -= 4)
        approach(x);
    std::cout << "Han River theatre: " << triangles << " triangles, " << slices << " cross sections, "
              << samples << " walk frames\n";
}
